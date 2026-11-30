/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * dem_merge.c - DEM 高程融合：把矢量多边形区域的自定义高程写入栅格
 *
 * v2 改造 (2026-11):
 *   GDALRasterizeLayersBuf 替代原 GEOSPreparedIntersects 逐像素判定。
 *   - 0 次 GEOS 核心调用（仅 WKT 序列化一次）
 *   - 移除全局 g_geo_lock 依赖 → 多任务完全并行
 *   - 性能: GDAL 内部栅格化比 GEOSPreparedIntersects 快 1-2 个数量级
 *
 * 旧实现（已删除）:
 *   GEOSPrepare 每个 polygon → 逐像素中心点 GEOSPreparedIntersects
 *   依赖全局 GEOS 上下文 → 必须持锁串行
 */
#include "dem_merge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <gdal.h>
#include <gdal_alg.h>
#include <ogr_api.h>
#include <ogr_srs_api.h>
#include <cpl_conv.h>
#include <cpl_error.h>

static int proj_is_4326(GDALDatasetH ds, char *errmsg, size_t errsz)
{
    const char *wkt = GDALGetProjectionRef(ds);
    if (!wkt || !wkt[0]) {
        snprintf(errmsg, errsz, "DEM 无投影信息");
        return -1;
    }
    OGRSpatialReferenceH srs = OSRNewSpatialReference(wkt);
    if (!srs) { snprintf(errmsg, errsz, "DEM 投影解析失败"); return -1; }
    const char *auth = OSRGetAuthorityName(srs, "GEOGCS");
    const char *code = OSRGetAuthorityCode(srs, "GEOGCS");
    int ok = (auth && code && !strcmp(auth, "EPSG") && !strcmp(code, "4326"));
    if (!ok && OSRIsGeographic(srs) && strstr(wkt, "WGS")) ok = 1;
    OSRDestroySpatialReference(srs);
    if (!ok) { snprintf(errmsg, errsz, "DEM 投影非 EPSG:4326"); return -1; }
    return 0;
}

/* GEOSGeometry* → 临时 OGR Memory layer（1 个 feature），用于 GDALRasterizeLayersBuf */
static OGRDataSourceH geos_poly_to_ogr_layer(GEOSGeometry *poly) {
    GEOSWKTWriter *w = GEOSWKTWriter_create();
    if (!w) return NULL;
    char *wkt = GEOSWKTWriter_write(w, poly);
    GEOSWKTWriter_destroy(w);
    if (!wkt) return NULL;

    GDALDriverH drv_m = GDALGetDriverByName("Memory");
    if (!drv_m) { free(wkt); return NULL; }
    OGRDataSourceH ods = OGR_Dr_CreateDataSource(drv_m, "", NULL);
    if (!ods) { free(wkt); return NULL; }
    OGRLayerH layer = OGR_DS_CreateLayer(ods, "p", NULL, wkbPolygon, NULL);
    if (!layer) { OGR_DS_Destroy(ods); free(wkt); return NULL; }

    void *ogr_v = NULL;
    OGR_G_CreateFromWkt(&wkt, NULL, &ogr_v);
    OGRGeometryH ogr = (OGRGeometryH)ogr_v;
    free(wkt);
    if (!ogr) { OGR_DS_Destroy(ods); return NULL; }

    OGRFeatureH f = OGR_F_Create(OGR_L_GetLayerDefn(layer));
    OGR_F_SetGeometryDirectly(f, ogr);
    OGR_L_CreateFeature(layer, f);
    OGR_F_Destroy(f);
    return ods;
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
        snprintf(errmsg, errsz, "mode 无效: %d（0=替换 1=抬升）", mode);
        return -1;
    }
    if (!strcmp(dem_path, out_path)) {
        snprintf(errmsg, errsz, "输出不能与输入相同");
        return -1;
    }

    GDALAllRegister();
    GDALDatasetH src = GDALOpen(dem_path, GA_ReadOnly);
    if (!src) {
        snprintf(errmsg, errsz, "DEM 打开失败: %s", CPLGetLastErrorMsg());
        return -1;
    }
    if (proj_is_4326(src, errmsg, errsz) != 0) {
        GDALClose(src); return -1;
    }

    GDALRasterBandH band = GDALGetRasterBand(src, 1);
    int nx = GDALGetRasterXSize(src);
    int ny = GDALGetRasterYSize(src);
    double gt[6];
    if (GDALGetGeoTransform(src, gt) != CE_None ||
        gt[2] != 0.0 || gt[4] != 0.0 || gt[1] == 0.0 || gt[5] >= 0.0) {
        snprintf(errmsg, errsz, "DEM 地理变换不支持（需北上无旋转）");
        GDALClose(src); return -1;
    }

    int has_nodata = 0;
    double nodata = GDALGetRasterNoDataValue(band, &has_nodata);
    GDALDataType dtype = GDALGetRasterDataType(band);
    const char *dem_proj = GDALGetProjectionRef(src);

    size_t npix = (size_t)nx * (size_t)ny;
    float *mask = (float*)calloc(npix, sizeof(float));
    float *orig = (float*)malloc(npix * sizeof(float));
    if (!mask || !orig) {
        snprintf(errmsg, errsz, "内存分配失败");
        free(mask); free(orig); GDALClose(src); return -1;
    }

    /* --- 1. 读原始像素（Float32） --- */
    if (GDALRasterIO(band, GF_Read, 0, 0, nx, ny, orig, nx, ny, GDT_Float32, 0, 0) != CE_None) {
        snprintf(errmsg, errsz, "DEM 读取失败: %s", CPLGetLastErrorMsg());
        free(mask); free(orig); GDALClose(src); return -1;
    }

    /* --- 2. 逐 polygon 栅格化 + 合成 ---
     * 每个 polygon → 临时 OGR layer → GDALRasterizeLayersBuf(mask)
     * → mask[k] != 0 的像素应用 heights[i]
     * polygon 重叠时按数组顺序后写覆盖（LAST-WINS） */
    char *opts[] = { (char*)"ALL_TOUCHED=TRUE", NULL };
    long hit_pixels = 0;

    for (int i = 0; i < n; i++) {
        if (!polys[i]) continue;

        memset(mask, 0, npix * sizeof(float));

        OGRDataSourceH ods = geos_poly_to_ogr_layer(polys[i]);
        if (!ods) {
            fprintf(stderr, "[dem_merge] polygon %d WKT->OGR 失败\n", i + 1);
            continue;
        }
        OGRLayerH layer = OGR_DS_GetLayer(ods, 0);

        CPLErr rerr = GDALRasterizeLayersBuf(
            mask, nx, ny, GDT_Float32,
            (int)sizeof(float), (int)(nx * sizeof(float)), /* pixel/line stride */
            1, &layer,
            dem_proj, gt,
            NULL, NULL,
            1.0,
            opts, NULL, NULL);

        OGR_DS_Destroy(ods);

        if (rerr != CE_None) {
            fprintf(stderr, "[dem_merge] polygon %d 栅格化失败 (err=%d)\n", i + 1, rerr);
            continue;
        }

        float h = (float)heights[i];
        for (size_t k = 0; k < npix; k++) {
            if (mask[k] == 0.0f) continue;
            float v = orig[k];
            if (mode == DEM_MERGE_LIFT) {
                if (has_nodata && (double)v == nodata) continue;
                orig[k] = v + h;
            } else {
                orig[k] = h;
            }
            hit_pixels++;
        }
    }

    /* --- 3. CreateCopy 输出 --- */
    GDALDriverH drv = GDALGetDriverByName("GTiff");
    if (!drv) {
        snprintf(errmsg, errsz, "GTiff 驱动不可用");
        free(mask); free(orig); GDALClose(src); return -1;
    }
    GDALDatasetH dst = GDALCreateCopy(drv, out_path, src, FALSE, NULL, NULL, NULL);
    if (!dst) {
        snprintf(errmsg, errsz, "输出创建失败: %s", CPLGetLastErrorMsg());
        free(mask); free(orig); GDALClose(src); return -1;
    }

    GDALRasterBandH oband = GDALGetRasterBand(dst, 1);
    CPLErr werr = CE_None;
    if (dtype == GDT_Float32) {
        werr = GDALRasterIO(oband, GF_Write, 0, 0, nx, ny, orig, nx, ny, GDT_Float32, 0, 0);
    } else {
        void *buf = CPLMalloc(npix * GDALGetDataTypeSizeBytes(dtype));
        if (!buf) { GDALClose(dst); free(mask); free(orig); GDALClose(src); return -1; }
        for (size_t k = 0; k < npix; k++) {
            double v = (double)orig[k];
            switch (dtype) {
                case GDT_Byte:     ((uint8_t*)buf)[k] = (uint8_t)(v > 255 ? 255 : (v < 0 ? 0 : v)); break;
                case GDT_UInt16:  ((uint16_t*)buf)[k] = (uint16_t)(v > 65535 ? 65535 : (v < 0 ? 0 : v)); break;
                case GDT_Int16:   ((int16_t*)buf)[k]  = (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v)); break;
                case GDT_UInt32:  ((uint32_t*)buf)[k] = (uint32_t)(v < 0 ? 0 : v); break;
                case GDT_Int32:   ((int32_t*)buf)[k]  = (int32_t)v; break;
                case GDT_Float64: ((double*)buf)[k]   = v; break;
                default: break;
            }
        }
        werr = GDALRasterIO(oband, GF_Write, 0, 0, nx, ny, buf, nx, ny, dtype, 0, 0);
        CPLFree(buf);
    }

    if (has_nodata) GDALSetRasterNoDataValue(GDALGetRasterBand(dst, 1), nodata);
    GDALClose(dst);
    GDALClose(src);
    free(mask); free(orig);

    if (werr != CE_None) {
        snprintf(errmsg, errsz, "写回失败: %s", CPLGetLastErrorMsg());
        return -1;
    }
    snprintf(errmsg, errsz, "OK：%ld 像素已按模式 %d 融合 (%d polygons)", hit_pixels, mode, n);
    return 0;
}
