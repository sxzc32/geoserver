/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * dem_merge.c - DEM 高程融合：把矢量多边形区域的自定义高程写入栅格
 *
 * 依赖 GDAL（栅格读写）与 GEOS（多边形包含判定）。
 * 仅支持 EPSG:4326 经纬度 DEM 与多边形坐标；逐像素中心点判定归属，
 * 包围盒预筛减少无效判定；输出为新的 GeoTIFF，不修改输入文件。
 */
#include "dem_merge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <gdal.h>
#include <cpl_conv.h>
#include <cpl_error.h>
#include <ogr_srs_api.h>

/* 多边形条目：prepared 实例 + 包围盒（像素级快速预筛） */
typedef struct {
    const GEOSPreparedGeometry *prep;
    double xmin, ymin, xmax, ymax;
} poly_entry_t;

static int proj_is_4326(GDALDatasetH ds, char *errmsg, size_t errsz)
{
    const char *wkt = GDALGetProjectionRef(ds);
    if (!wkt || !wkt[0]) {
        snprintf(errmsg, errsz, "DEM 无投影信息，仅支持 EPSG:4326");
        return -1;
    }
    OGRSpatialReferenceH srs = OSRNewSpatialReference(wkt);
    if (!srs) {
        snprintf(errmsg, errsz, "DEM 投影解析失败");
        return -1;
    }
    const char *auth = OSRGetAuthorityName(srs, "GEOGCS");
    const char *code = OSRGetAuthorityCode(srs, "GEOGCS");
    int ok = (auth && code && !strcmp(auth, "EPSG") && !strcmp(code, "4326"));
    if (!ok && OSRIsGeographic(srs) && strstr(wkt, "WGS"))
        ok = 1; /* 无权威码的 WGS84 地理坐标系兜底 */
    OSRDestroySpatialReference(srs);
    if (!ok) {
        snprintf(errmsg, errsz, "DEM 投影非 EPSG:4326，暂不支持");
        return -1;
    }
    return 0;
}

int merge_elevation(const char *dem_path, GEOSGeometry **polys,
                    const double *heights, int n, int mode,
                    const char *out_path, char *errmsg, size_t errsz)
{
    if (errmsg && errsz) errmsg[0] = '\0';

    if (!dem_path || !dem_path[0] || !out_path || !out_path[0] ||
        !polys || !heights || n <= 0) {
        snprintf(errmsg, errsz, "参数无效");
        return -1;
    }
    if (mode != DEM_MERGE_REPLACE && mode != DEM_MERGE_LIFT) {
        snprintf(errmsg, errsz, "mode 取值无效: %d（0=替换 1=抬升）", mode);
        return -1;
    }
    if (!strcmp(dem_path, out_path)) {
        snprintf(errmsg, errsz, "输出路径不能与输入相同");
        return -1;
    }

    int rc = -1;
    GDALDatasetH src = NULL, dst = NULL;
    poly_entry_t *pe = NULL;
    double *rowbuf = NULL;
    int n_prepared = 0;

    GDALAllRegister();

    src = GDALOpen(dem_path, GA_ReadOnly);
    if (!src) {
        snprintf(errmsg, errsz, "DEM 打开失败: %s", CPLGetLastErrorMsg());
        return -1;
    }
    if (proj_is_4326(src, errmsg, errsz) != 0)
        goto out;

    GDALRasterBandH band = GDALGetRasterBand(src, 1);
    int nx = GDALGetRasterXSize(src);
    int ny = GDALGetRasterYSize(src);
    double gt[6];
    if (GDALGetGeoTransform(src, gt) != CE_None ||
        gt[2] != 0.0 || gt[4] != 0.0 || gt[1] == 0.0 || gt[5] >= 0.0) {
        snprintf(errmsg, errsz, "DEM 地理变换不支持（需北上无旋转栅格）");
        goto out;
    }

    int has_nodata = 0;
    double nodata = GDALGetRasterNoDataValue(band, &has_nodata);
    GDALDataType dtype = GDALGetRasterDataType(band);

    pe = calloc((size_t)n, sizeof(poly_entry_t));
    rowbuf = malloc(sizeof(double) * (size_t)nx);
    if (!pe || !rowbuf) {
        snprintf(errmsg, errsz, "内存分配失败");
        goto out;
    }

    /* 准备多边形：prepared 实例化 + 总包围盒 */
    double bx0 = 1e300, by0 = 1e300, bx1 = -1e300, by1 = -1e300;
    for (int i = 0; i < n; i++) {
        if (!polys[i]) {
            snprintf(errmsg, errsz, "第 %d 个多边形为空", i + 1);
            goto out;
        }
        pe[i].prep = GEOSPrepare(polys[i]);
        if (!pe[i].prep) {
            snprintf(errmsg, errsz, "第 %d 个多边形 prepare 失败", i + 1);
            goto out;
        }
        n_prepared = i + 1;
        GEOSGeom_getXMin(polys[i], &pe[i].xmin);
        GEOSGeom_getYMin(polys[i], &pe[i].ymin);
        GEOSGeom_getXMax(polys[i], &pe[i].xmax);
        GEOSGeom_getYMax(polys[i], &pe[i].ymax);
        if (pe[i].xmin < bx0) bx0 = pe[i].xmin;
        if (pe[i].ymin < by0) by0 = pe[i].ymin;
        if (pe[i].xmax > bx1) bx1 = pe[i].xmax;
        if (pe[i].ymax > by1) by1 = pe[i].ymax;
    }

    /* 由包围盒推像素行列范围（外扩 1 像素兜底），裁剪到栅格范围 */
    int col0 = (int)floor((bx0 - gt[0]) / gt[1] - 0.5) - 1;
    int col1 = (int)ceil((bx1 - gt[0]) / gt[1] - 0.5) + 1;
    int row0 = (int)floor((by1 - gt[3]) / gt[5] - 0.5) - 1;
    int row1 = (int)ceil((by0 - gt[3]) / gt[5] - 0.5) + 1;
    if (col0 < 0) col0 = 0;
    if (row0 < 0) row0 = 0;
    if (col1 > nx - 1) col1 = nx - 1;
    if (row1 > ny - 1) row1 = ny - 1;
    if (col0 > col1 || row0 > row1) {
        snprintf(errmsg, errsz, "多边形范围与 DEM 无交集");
        goto out;
    }

    /* 输出栅格：同尺寸/变换/投影/数据类型/nodata */
    GDALDriverH drv = GDALGetDriverByName("GTiff");
    if (!drv) {
        snprintf(errmsg, errsz, "GTiff 驱动不可用");
        goto out;
    }
    dst = GDALCreate(drv, out_path, nx, ny, 1, dtype, NULL);
    if (!dst) {
        snprintf(errmsg, errsz, "输出文件创建失败: %s", CPLGetLastErrorMsg());
        goto out;
    }
    GDALSetGeoTransform(dst, gt);
    GDALSetProjection(dst, GDALGetProjectionRef(src));
    if (has_nodata)
        GDALSetRasterNoDataValue(GDALGetRasterBand(dst, 1), nodata);

    /* 逐行处理：包围盒行外直接拷贝，盒内逐像素中心点判定多边形归属 */
    GDALRasterBandH oband = GDALGetRasterBand(dst, 1);
    long hit_pixels = 0;
    for (int row = 0; row < ny; row++) {
        if (GDALRasterIO(band, GF_Read, 0, row, nx, 1, rowbuf, nx, 1,
                         GDT_Float64, 0, 0) != CE_None) {
            snprintf(errmsg, errsz, "第 %d 行读取失败: %s", row,
                     CPLGetLastErrorMsg());
            goto out;
        }
        if (row >= row0 && row <= row1) {
            double lat = gt[3] + (row + 0.5) * gt[5];
            for (int col = col0; col <= col1; col++) {
                double lon = gt[0] + (col + 0.5) * gt[1];
                GEOSGeometry *pt = GEOSGeom_createPointFromXY(lon, lat);
                if (!pt) continue;
                int hit = -1;
                for (int i = 0; i < n; i++) {
                    if (lon < pe[i].xmin || lon > pe[i].xmax ||
                        lat < pe[i].ymin || lat > pe[i].ymax)
                        continue;
                    if (GEOSPreparedIntersects(pe[i].prep, pt) == 1) {
                        hit = i;
                        break;
                    }
                }
                GEOSGeom_destroy(pt);
                if (hit < 0) continue;
                double v = rowbuf[col];
                if (mode == DEM_MERGE_LIFT) {
                    if (has_nodata && v == nodata) continue; /* nodata 不抬升 */
                    rowbuf[col] = v + heights[hit];
                } else {
                    rowbuf[col] = heights[hit]; /* 替换 */
                }
                hit_pixels++;
            }
        }
        if (GDALRasterIO(oband, GF_Write, 0, row, nx, 1, rowbuf, nx, 1,
                         GDT_Float64, 0, 0) != CE_None) {
            snprintf(errmsg, errsz, "第 %d 行写入失败: %s", row,
                     CPLGetLastErrorMsg());
            goto out;
        }
    }

    GDALClose(dst);
    dst = NULL;
    snprintf(errmsg, errsz, "OK：%ld 像素已按模式 %d 融合", hit_pixels, mode);
    rc = 0;

out:
    for (int i = 0; i < n_prepared; i++)
        if (pe && pe[i].prep) GEOSPreparedGeom_destroy(pe[i].prep);
    free(pe);
    free(rowbuf);
    if (dst) GDALClose(dst);
    if (src) GDALClose(src);
    return rc;
}
