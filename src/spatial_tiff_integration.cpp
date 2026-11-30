/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#include "spatial_tiff_integration.h"
#include <gdal.h>
#include <gdal_alg.h>
#include <ogr_srs_api.h>
#include <ogrsf_frmts.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <sys/time.h>
#include <cctype>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static double get_time_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

spatial_data_type_t detect_spatial_format(const char* file_path) {
    if (!file_path) return SPATIAL_SHAPEFILE;
    
    const char* ext = strrchr(file_path, '.');
    if (!ext) return SPATIAL_SHAPEFILE;
    
    ext++;
    
    if (strcasecmp(ext, "shp") == 0) return SPATIAL_SHAPEFILE;
    if (strcasecmp(ext, "kml") == 0 || strcasecmp(ext, "kmz") == 0) return SPATIAL_KML;
    if (strcasecmp(ext, "geojson") == 0 || strcasecmp(ext, "json") == 0) return SPATIAL_GEOJSON;
    if (strcasecmp(ext, "obj") == 0) return SPATIAL_OBJ;
    if (strcasecmp(ext, "gml") == 0) return SPATIAL_CITYGML;
    
    FILE* fp = fopen(file_path, "r");
    if (fp) {
        char header[256];
        if (fgets(header, sizeof(header), fp)) {
            if (strstr(header, "KML") || strstr(header, "kml")) {
                fclose(fp);
                return SPATIAL_KML;
            }
            if (strstr(header, "FeatureCollection") || strstr(header, "geometry")) {
                fclose(fp);
                return SPATIAL_GEOJSON;
            }
            if (strstr(header, "CityGML") || strstr(header, "citygml")) {
                fclose(fp);
                return SPATIAL_CITYGML;
            }
        }
        fclose(fp);
    }
    
    return SPATIAL_SHAPEFILE;
}

int read_tiff_metadata(const char* tiff_path, tiff_config_t* config) {
    if (!tiff_path || !config) return -1;
    
    memset(config, 0, sizeof(tiff_config_t));
    strncpy(config->tiff_path, tiff_path, sizeof(config->tiff_path) - 1);
    
    GDALAllRegister();
    
    GDALDatasetH hDS = GDALOpen(tiff_path, GA_ReadOnly);
    if (!hDS) {
        fprintf(stderr, "无法打开 TIFF 文件：%s\n", tiff_path);
        return -1;
    }
    
    config->width = GDALGetRasterXSize(hDS);
    config->height = GDALGetRasterYSize(hDS);
    config->bands = GDALGetRasterCount(hDS);
    /* 需求 106（三次修复）：记录源像素类型，融合输出保持一致
     * （此前输出硬编码 GDT_Byte，16 位源被截断为 8 位导致文件缩小） */
    config->data_type = (int)GDALGetRasterDataType(GDALGetRasterBand(hDS, 1));

    double adfGeoTransform[6];
    if (GDALGetGeoTransform(hDS, adfGeoTransform) == CE_None) {
        config->min_lon = adfGeoTransform[0];
        config->max_lat = adfGeoTransform[3];
        config->max_lon = adfGeoTransform[0] + adfGeoTransform[1] * config->width;
        config->min_lat = adfGeoTransform[3] + adfGeoTransform[5] * config->height;
        memcpy(config->geotransform, adfGeoTransform, sizeof(adfGeoTransform));
        config->has_geotransform = 1;
    }
    
    const char* pszProjection = GDALGetProjectionRef(hDS);
    if (pszProjection && strlen(pszProjection) > 0) {
        strncpy(config->projection, pszProjection, sizeof(config->projection) - 1);
    } else {
        strncpy(config->projection, "EPSG:4326", sizeof(config->projection) - 1);
    }
    
    GDALClose(hDS);
    return 0;
}

static GEOSGeometry* ogr_geom_to_geos(OGRGeometryH ogr_geom) {
    if (!ogr_geom) return NULL;
    
    OGRwkbGeometryType geom_type = OGR_G_GetGeometryType(ogr_geom);
    
    if (geom_type == wkbPolygon) {
        int num_rings = OGR_G_GetGeometryCount(ogr_geom);
        if (num_rings == 0) return NULL;
        
        OGRGeometryH outer_ring = OGR_G_GetGeometryRef(ogr_geom, 0);
        int num_points = OGR_G_GetPointCount(outer_ring);
        
        GEOSCoordSequence* coords = GEOSCoordSeq_create(num_points, 2);
        for (int i = 0; i < num_points; i++) {
            double x, y, z;
            OGR_G_GetPoint(outer_ring, i, &x, &y, &z);
            GEOSCoordSeq_setX(coords, i, x);
            GEOSCoordSeq_setY(coords, i, y);
        }
        
        GEOSGeometry* ring = GEOSGeom_createLinearRing(coords);
        GEOSGeometry** holes = NULL;
        int num_holes = num_rings - 1;
        
        if (num_holes > 0) {
            holes = (GEOSGeometry**)malloc(sizeof(GEOSGeometry*) * num_holes);
            for (int i = 0; i < num_holes; i++) {
                OGRGeometryH hole_ring = OGR_G_GetGeometryRef(ogr_geom, i + 1);
                int hole_points = OGR_G_GetPointCount(hole_ring);
                GEOSCoordSequence* hole_coords = GEOSCoordSeq_create(hole_points, 2);
                for (int j = 0; j < hole_points; j++) {
                    double x, y, z;
                    OGR_G_GetPoint(hole_ring, j, &x, &y, &z);
                    GEOSCoordSeq_setX(hole_coords, j, x);
                    GEOSCoordSeq_setY(hole_coords, j, y);
                }
                holes[i] = GEOSGeom_createLinearRing(hole_coords);
            }
        }
        
        GEOSGeometry* polygon = GEOSGeom_createPolygon(ring, holes, num_holes);
        if (holes) free(holes);
        return polygon;
    }
    else if (geom_type == wkbPoint) {
        double x, y, z;
        OGR_G_GetPoint(ogr_geom, 0, &x, &y, &z);
        return GEOSGeom_createPointFromXY(x, y);
    }
    else if (geom_type == wkbLineString) {
        int num_points = OGR_G_GetPointCount(ogr_geom);
        GEOSCoordSequence* coords = GEOSCoordSeq_create(num_points, 2);
        for (int i = 0; i < num_points; i++) {
            double x, y, z;
            OGR_G_GetPoint(ogr_geom, i, &x, &y, &z);
            GEOSCoordSeq_setX(coords, i, x);
            GEOSCoordSeq_setY(coords, i, y);
        }
        return GEOSGeom_createLineString(coords);
    }
    else if (geom_type == wkbMultiPolygon || geom_type == wkbMultiPoint || geom_type == wkbMultiLineString) {
        int num_geoms = OGR_G_GetGeometryCount(ogr_geom);
        if (num_geoms == 0) return NULL;
        
        GEOSGeometry** geos_geoms = (GEOSGeometry**)malloc(sizeof(GEOSGeometry*) * num_geoms);
        int valid_count = 0;
        
        for (int i = 0; i < num_geoms; i++) {
            OGRGeometryH sub_ogr = OGR_G_GetGeometryRef(ogr_geom, i);
            geos_geoms[valid_count] = ogr_geom_to_geos(sub_ogr);
            if (geos_geoms[valid_count]) valid_count++;
        }
        
        GEOSGeometry* collection = GEOSGeom_createCollection(
            geom_type == wkbMultiPolygon ? GEOS_MULTIPOLYGON :
            geom_type == wkbMultiPoint ? GEOS_MULTIPOINT : GEOS_MULTILINESTRING,
            geos_geoms, valid_count);
        
        free(geos_geoms);
        return collection;
    }
    
    return NULL;
}

int read_shapefile_geometries(const char* shp_path,
                               GEOSGeometry** geometries,
                               int max_geometries) {
    if (!shp_path || !geometries) return 0;
    
    GDALAllRegister();
    
    GDALDatasetH hDS = OGROpen(shp_path, FALSE, NULL);
    if (!hDS) {
        fprintf(stderr, "无法打开 Shapefile：%s\n", shp_path);
        return 0;
    }
    
    OGRLayerH hLayer = GDALDatasetGetLayer(hDS, 0);
    if (!hLayer) {
        fprintf(stderr, "无法获取 Shapefile 图层：%s\n", shp_path);
        GDALClose(hDS);
        return 0;
    }
    
    OGR_L_ResetReading(hLayer);
    
    int count = 0;
    OGRFeatureH hFeature;
    
    while ((hFeature = OGR_L_GetNextFeature(hLayer)) != NULL && count < max_geometries) {
        OGRGeometryH hGeom = OGR_F_GetGeometryRef(hFeature);
        if (hGeom) {
            geometries[count] = ogr_geom_to_geos(hGeom);
            if (geometries[count]) {
                count++;
            }
        }
        OGR_F_Destroy(hFeature);
    }
    
    GDALClose(hDS);
    return count;
}

int read_kml_geometries(const char* kml_path,
                         GEOSGeometry** geometries,
                         int max_geometries) {
    if (!kml_path || !geometries) return 0;
    
    GDALAllRegister();
    
    GDALDatasetH hDS = OGROpen(kml_path, FALSE, NULL);
    if (!hDS) {
        fprintf(stderr, "无法打开 KML 文件：%s\n", kml_path);
        return 0;
    }
    
    int count = 0;
    int num_layers = GDALDatasetGetLayerCount(hDS);
    
    for (int i = 0; i < num_layers && count < max_geometries; i++) {
        OGRLayerH hLayer = GDALDatasetGetLayer(hDS, i);
        if (!hLayer) continue;
        
        OGR_L_ResetReading(hLayer);
        OGRFeatureH hFeature;
        
        while ((hFeature = OGR_L_GetNextFeature(hLayer)) != NULL && count < max_geometries) {
            OGRGeometryH hGeom = OGR_F_GetGeometryRef(hFeature);
            if (hGeom) {
                geometries[count] = ogr_geom_to_geos(hGeom);
                if (geometries[count]) {
                    count++;
                }
            }
            OGR_F_Destroy(hFeature);
        }
    }
    
    GDALClose(hDS);
    return count;
}

int read_geojson_geometries(const char* geojson_path,
                             GEOSGeometry** geometries,
                             int max_geometries) {
    if (!geojson_path || !geometries) return 0;
    
    GDALAllRegister();
    
    GDALDatasetH hDS = OGROpen(geojson_path, FALSE, NULL);
    if (!hDS) {
        fprintf(stderr, "无法打开 GeoJSON 文件：%s\n", geojson_path);
        return 0;
    }
    
    int count = 0;
    int num_layers = GDALDatasetGetLayerCount(hDS);
    
    for (int i = 0; i < num_layers && count < max_geometries; i++) {
        OGRLayerH hLayer = GDALDatasetGetLayer(hDS, i);
        if (!hLayer) continue;
        
        OGR_L_ResetReading(hLayer);
        OGRFeatureH hFeature;
        
        while ((hFeature = OGR_L_GetNextFeature(hLayer)) != NULL && count < max_geometries) {
            OGRGeometryH hGeom = OGR_F_GetGeometryRef(hFeature);
            if (hGeom) {
                geometries[count] = ogr_geom_to_geos(hGeom);
                if (geometries[count]) {
                    count++;
                }
            }
            OGR_F_Destroy(hFeature);
        }
    }
    
    GDALClose(hDS);
    return count;
}

int read_whitemodel_geometries(const white_model_config_t* model_config,
                                GEOSGeometry** geometries,
                                int max_geometries) {
    if (!model_config || !geometries) return 0;
    
    FILE* fp = fopen(model_config->obj_path, "r");
    if (!fp) {
        fprintf(stderr, "无法打开 OBJ 文件：%s\n", model_config->obj_path);
        return 0;
    }
    
    double vertices[10000][3];
    int num_vertices = 0;
    int count = 0;
    char line[1024];
    
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == 'v' && line[1] == ' ' && num_vertices < 10000) {
            sscanf(line, "v %lf %lf %lf", &vertices[num_vertices][0],
                   &vertices[num_vertices][1], &vertices[num_vertices][2]);
            num_vertices++;
        }
        else if (line[0] == 'f' && line[1] == ' ' && count < max_geometries) {
            int v1, v2, v3;
            if (sscanf(line, "f %d %d %d", &v1, &v2, &v3) == 3) {
                if (v1 > 0 && v1 <= num_vertices &&
                    v2 > 0 && v2 <= num_vertices &&
                    v3 > 0 && v3 <= num_vertices) {
                    
                    GEOSCoordSequence* coords = GEOSCoordSeq_create(4, 2);
                    GEOSCoordSeq_setX(coords, 0, vertices[v1-1][0] * model_config->scale_factor);
                    GEOSCoordSeq_setY(coords, 0, vertices[v1-1][1] * model_config->scale_factor + model_config->base_height);
                    GEOSCoordSeq_setX(coords, 1, vertices[v2-1][0] * model_config->scale_factor);
                    GEOSCoordSeq_setY(coords, 1, vertices[v2-1][1] * model_config->scale_factor + model_config->base_height);
                    GEOSCoordSeq_setX(coords, 2, vertices[v3-1][0] * model_config->scale_factor);
                    GEOSCoordSeq_setY(coords, 2, vertices[v3-1][1] * model_config->scale_factor + model_config->base_height);
                    GEOSCoordSeq_setX(coords, 3, vertices[v1-1][0] * model_config->scale_factor);
                    GEOSCoordSeq_setY(coords, 3, vertices[v1-1][1] * model_config->scale_factor + model_config->base_height);
                    
                    GEOSGeometry* ring = GEOSGeom_createLinearRing(coords);
                    geometries[count] = GEOSGeom_createPolygon(ring, NULL, 0);
                    count++;
                }
            }
        }
    }
    
    fclose(fp);
    return count;
}

/* 需求 106（三次修复）：融合输出保持源 TIFF 像素类型的辅助函数。
 * 此前输出硬编码 GDT_Byte，16 位源 TIFF 被截断为 8 位——高程>255 削顶、
 * 文件缩小为 1/n，且压缩方式也与输入不一致 */
static double clamp_fill_value(double v, GDALDataType t) {
    switch (t) {
        case GDT_Byte:   return v < 0 ? 0 : (v > 255 ? 255 : v);
        case GDT_UInt16: return v < 0 ? 0 : (v > 65535 ? 65535 : v);
        case GDT_Int16:  return v < -32768 ? -32768 : (v > 32767 ? 32767 : v);
        case GDT_UInt32: return v < 0 ? 0 : (v > 4294967295.0 ? 4294967295.0 : v);
        case GDT_Int32:  return v < -2147483648.0 ? -2147483648.0
                              : (v > 2147483647.0 ? 2147483647.0 : v);
        default:         return v; /* 浮点类型无需钳制 */
    }
}

/* LIFT 模式判定（zcgeos tif_shp_fuse 默认策略）:
 *   DEM nodata  →  直接用 fill_value
 *   DEM < fill  →  抬升（用 fill_value）
 *   DEM >= fill →  保留 DEM 原值（不写）
 * orig_h==NULL 时退化为强制覆盖（兼容旧行为） */
static bool should_lift(float* orig_h, int idx,
                        int has_nd, double nodata,
                        double fill_value) {
    if (!orig_h) return true;                        /* 兜底：无脑覆盖 */
    float dem = orig_h[idx];
    if (has_nd && dem == (float)nodata) return false; /* ★ nodata=地图外, 禁止写入 (方案 B) */
    if (fill_value > (double)dem) return true;       /* DEM 低 → 抬升 */
    return false;                                    /* DEM 高 → 保留 */
}

static void store_pixel_value(unsigned char* base, size_t idx, double v, GDALDataType t) {
    switch (t) {
        case GDT_Byte:    ((unsigned char*)base)[idx] = (unsigned char)v; break;
        case GDT_UInt16:  ((unsigned short*)base)[idx] = (unsigned short)v; break;
        case GDT_Int16:   ((short*)base)[idx] = (short)v; break;
        case GDT_UInt32:  ((unsigned int*)base)[idx] = (unsigned int)v; break;
        case GDT_Int32:   ((int*)base)[idx] = (int)v; break;
        case GDT_Float32: ((float*)base)[idx] = (float)v; break;
        default:          ((double*)base)[idx] = v; break;
    }
}

/* ==========================================================================
 * GDAL 栅格化融合（替代旧的逐像素 GEOSContains 路径）
 *
 * 设计思路:
 *   旧路径：OGR → GEOSGeometry[] → 逐像素 GEOSContains → 合成（慢 + 全局锁）
 *   新路径：OGR → OGRLayer → GDALRasterizeLayersBuf 生成 mask → 合成
 *
 * 新路径的优势:
 *   1. 0 次 GEOS 调用 — 直接干掉全局 g_geo_lock
 *   2. 多任务完全并行（GDALRasterizeLayersBuf 进程级安全）
 *   3. GDAL 自动按 SRS 对齐坐标系（旧路径不做 transform）
 *   4. GDAL 内部已有 OpenMP 栅格化
 *   5. 点/线/面/多点统一处理（旧路径要分 POINT 专门路径）
 *   6. 代码量从 ~650 行减少到 ~180 行
 * ========================================================================== */

/* 把 OGR layer 栅格化成二值 mask（polygon 内像素 = 1.0f，外 = 0） */
static int rasterize_layer_to_mask(OGRLayerH layer,
                                   int W, int H,
                                   const char* tif_proj,
                                   const double gt_const[6],
                                   float* mask, const char* label) {
    /* GDAL 期望非 const — 拷贝一份 */
    double gt[6]; memcpy(gt, gt_const, sizeof(gt));
    char *opts[] = { (char*)"ALL_TOUCHED=TRUE", NULL };
    CPLErr err = GDALRasterizeLayersBuf(
        mask, W, H, GDT_Float32,
        (int)sizeof(float), (int)(W * sizeof(float)),
        1, &layer,
        tif_proj, gt,
        NULL, NULL,
        1.0,
        opts, NULL, NULL);
    if (err != CE_None) {
        fprintf(stderr, "ERROR: %s GDALRasterizeLayersBuf 失败 (err=%d, %s)\n",
                label, err, CPLGetLastErrorMsg());
        return -1;
    }
    return 0;
}

/* 核心：用 GDALRasterizeLayersBuf 做空间数据与 TIFF 的栅格化融合
 *
 * 流程:
 *   OGROpen(spatial) → GDALRasterizeLayersBuf 生成二值 mask
 *   → GDALOpen(tiff) 读原始像素（保留 nodata、原始 dtype、原始投影）
 *   → 逐像素合成（LIFT/FORCE 模式，保留旧逻辑的 nodata 跳过）
 *   → CreateCopy 输出（保持原始 tiff 所有属性）
 *
 * 参数:
 *   layer        : 栅格化用的 OGR layer（GDAL 自动处理 shp/kml/geojson 等格式）
 *   tiff         : tiff_config，包含 tiff_path 等元信息
 *   output_path  : 输出 tiff 路径
 *   fill_value   : polygon 内要设的高度值（LIFT=max(orig,fill)，FORCE=fill）
 *   force_mode   : 0=LIFT（只抬不压，默认），1=FORCE（强制覆盖）
 *   result       : 输出状态
 * 返回: 0 成功, -1 参数/IO 错误, -2 mask 全零（范围外）
 */
static int fuse_ogr_layer_with_tiff_fill(OGRLayerH layer,
                                        const tiff_config_t* tiff,
                                        const char* output_path,
                                        double fill_value,
                                        int force_mode,
                                        integration_result_t* result) {
    double start_ms = get_time_ms();
    memset(result, 0, sizeof(*result));
    snprintf(result->output_path, sizeof(result->output_path), "%s", output_path);

    if (!layer || !tiff || !output_path || !result) return -1;

    GDALAllRegister();

    /* --- 1. 打开原始 tiff --- */
    GDALDatasetH ds = GDALOpen(tiff->tiff_path, GA_ReadOnly);
    if (!ds) {
        fprintf(stderr, "ERROR: GDALOpen %s 失败 (%s)\n", tiff->tiff_path, CPLGetLastErrorMsg());
        return -3;
    }
    int W = GDALGetRasterXSize(ds);
    int H = GDALGetRasterYSize(ds);
    double gt[6]; GDALGetGeoTransform(ds, gt);
    const char *tif_proj = GDALGetProjectionRef(ds);
    GDALRasterBandH hBand = GDALGetRasterBand(ds, 1);
    GDALDataType dtype = GDALGetRasterDataType(hBand);
    int noflag = 0;
    double nodata = GDALGetRasterNoDataValue(hBand, &noflag);

    GDALDataType out_type = (dtype >= GDT_Byte && dtype <= GDT_Float64) ? dtype : GDT_Float32;
    fill_value = clamp_fill_value(fill_value, out_type);

    size_t npix = (size_t)W * (size_t)H;
    size_t float_bytes = npix * sizeof(float);

    /* --- 2. 栅格化 layer → 二值 mask --- */
    float *mask = (float*)calloc(npix, sizeof(float));
    if (!mask) { GDALClose(ds); return -4; }

    OGREnvelope env;
    OGR_L_GetExtent(layer, &env, TRUE);
    fprintf(stderr, "[fuse] layer bbox: (%.6f, %.6f) - (%.6f, %.6f)\n",
            env.MinX, env.MinY, env.MaxX, env.MaxY);
    fprintf(stderr, "[fuse] tiff bbox:  (%.6f, %.6f) - (%.6f, %.6f)\n",
            gt[0], gt[3] + gt[5] * H, gt[0] + gt[1] * W, gt[3]);

    if (rasterize_layer_to_mask(layer, W, H, tif_proj, gt, mask, "layer") != 0) {
        free(mask); GDALClose(ds);
        return -5;
    }

    /* 统计 mask 命中 */
    size_t burned = 0;
    for (size_t k = 0; k < npix; k++) if (mask[k] != 0) burned++;
    fprintf(stderr, "[mask] burned pixels=%zu (%.3f%%)\n", burned, 100.0 * burned / npix);

    /* mask 全零 → 范围外，失败返回 */
    if (burned == 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                 "矢量几何均未落在 TIFF 地理范围内（GDAL mask 全零）");
        free(mask); GDALClose(ds);
        return -2;
    }

    /* --- 3. 读原始像素（Float32） --- */
    float *orig = (float*)malloc(float_bytes);
    float *out  = (float*)malloc(float_bytes);
    if (!orig || !out) { free(mask); free(orig); free(out); GDALClose(ds); return -4; }

    if (GDALRasterIO(hBand, GF_Read, 0, 0, W, H, orig, W, H, GDT_Float32, 0, 0) != CE_None) {
        fprintf(stderr, "ERROR: GDALRasterIO read 失败 (%s)\n", CPLGetLastErrorMsg());
        free(mask); free(orig); free(out); GDALClose(ds);
        return -6;
    }

    /* --- 4. 逐像素合成（保留旧逻辑的 LIFT/FORCE/nodata 跳过） --- */
    size_t cnt_poly = 0, cnt_lifted = 0, cnt_kept = 0, cnt_skip = 0;

    if (force_mode) {
        for (size_t k = 0; k < npix; k++) {
            if (mask[k] != 0) {
                if (noflag && orig[k] == nodata) {
                    out[k] = orig[k];   /* nodata=地图外, 不填 */
                    cnt_skip++;
                } else {
                    out[k] = (float)fill_value;
                    cnt_poly++;
                }
            } else {
                out[k] = orig[k];
            }
        }
        fprintf(stderr, "[fuse] FORCE: polygon 内强制 fill=%g, 命中=%zu, nodata 跳过=%zu\n",
                fill_value, cnt_poly, cnt_skip);
    } else {
        for (size_t k = 0; k < npix; k++) {
            if (mask[k] != 0) {
                cnt_poly++;
                if (noflag && orig[k] == nodata) {
                    out[k] = orig[k];   /* nodata 跳过 */
                    cnt_skip++;
                } else if (orig[k] < (float)fill_value) {
                    out[k] = (float)fill_value;   /* 抬升 */
                    cnt_lifted++;
                } else {
                    out[k] = orig[k];              /* 保留原始 */
                    cnt_kept++;
                }
            } else {
                out[k] = orig[k];
            }
        }
        fprintf(stderr, "[fuse] LIFT: polygon=%zu  抬升=%zu  保留原始=%zu  nodata跳过=%zu\n",
                cnt_poly, cnt_lifted, cnt_kept, cnt_skip);
    }

    /* --- 5. ConvertCopy 保持原始 dtype/压缩/GT/SRS，覆写 band 1 --- */
    GDALDriverH drv = GDALGetDriverByName("GTiff");
    if (!drv) { free(mask); free(orig); free(out); GDALClose(ds); return -7; }

    GDALDatasetH dso = GDALCreateCopy(drv, output_path, ds, FALSE, NULL, NULL, NULL);
    if (!dso) {
        fprintf(stderr, "ERROR: GDALCreateCopy %s 失败 (%s)\n", output_path, CPLGetLastErrorMsg());
        free(mask); free(orig); free(out); GDALClose(ds);
        return -8;
    }

    /* dtype 转换（整型 round + 饱和） */
    void *out_raw = NULL;
    if (out_type == GDT_Float32) {
        out_raw = out;
    } else if (out_type == GDT_Float64) {
        out_raw = malloc(npix * sizeof(double));
        if (out_raw) for (size_t k = 0; k < npix; k++) ((double*)out_raw)[k] = (double)out[k];
    } else {
        out_raw = malloc(npix * GDALGetDataTypeSizeBytes(out_type));
        if (out_raw) {
            for (size_t k = 0; k < npix; k++) {
                double v = (double)out[k];
                switch (out_type) {
                    case GDT_Byte:     ((uint8_t*)out_raw)[k]  = (uint8_t)(v > 255 ? 255 : (v < 0 ? 0 : v)); break;
                    case GDT_UInt16:  ((uint16_t*)out_raw)[k] = (uint16_t)(v > 65535 ? 65535 : (v < 0 ? 0 : v)); break;
                    case GDT_Int16:   ((int16_t*)out_raw)[k]  = (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : (v >= 0 ? v + 0.5 : v - 0.5))); break;
                    case GDT_UInt32:  ((uint32_t*)out_raw)[k] = (uint32_t)(v < 0 ? 0 : v); break;
                    case GDT_Int32:   ((int32_t*)out_raw)[k]  = (int32_t)v; break;
                    default: break;
                }
            }
        }
    }

    if (!out_raw) { GDALClose(dso); GDALClose(ds); free(mask); free(orig); free(out); return -4; }

    GDALRasterBandH hBando = GDALGetRasterBand(dso, 1);
    if (GDALRasterIO(hBando, GF_Write, 0, 0, W, H, out_raw, W, H, out_type, 0, 0) != CE_None) {
        fprintf(stderr, "ERROR: GDALRasterIO write 失败 (%s)\n", CPLGetLastErrorMsg());
        GDALClose(dso); GDALClose(ds); free(mask); free(orig); free(out);
        if (out_raw != out) free(out_raw);
        return -9;
    }

    /* 保持原始 tif 的 Nodata flag */
    if (noflag) GDALSetRasterNoDataValue(GDALGetRasterBand(dso, 1), nodata);

    GDALClose(dso);
    GDALClose(ds);
    free(mask); free(orig); free(out);
    if (out_raw != out && out_raw != (void*)orig) free(out_raw);

    result->processing_time_ms = get_time_ms() - start_ms;
    result->num_features = (int)OGR_L_GetFeatureCount(layer, TRUE);
    snprintf(result->status_message, sizeof(result->status_message),
             "整合成功：GDALRasterizeLayersBuf burn=%zu 像素, 耗时 %.1f ms",
             burned, result->processing_time_ms);

    fprintf(stderr, "[DONE] 融合完毕: %s (burn=%zu, feat=%d, dt=%s, %.1f ms)\n",
            output_path, burned, result->num_features,
            GDALGetDataTypeName(out_type), result->processing_time_ms);
    return 0;
}

/* --- 公共入口: 按 OGR layer 融合（给 integrate_* 和 auto_integrate 调用） --- */

/* 打开任意支持的矢量文件（shp/kml/geojson/zip+shp 等），返回 layer+count
 * zip 自动用 /vsizip/ 扫描内部 .shp */
static OGRDataSourceH open_spatial(const char* path, OGRLayerH *out_layer, int *out_count) {
    if (!path) return NULL;
    OGRDataSourceH ods = NULL;

    const char *is_zip = strstr(path, ".zip");
    if (is_zip) {
        char *inner = NULL;
        char dir_path[PATH_MAX];
        snprintf(dir_path, sizeof(dir_path), "/vsizip/%s", path);
        VSIDIR *pDir = VSIOpenDir(dir_path, 1, NULL);
        if (pDir) {
            const VSIDIREntry *ent;
            while ((ent = VSIGetNextDirEntry(pDir)) != NULL) {
                if (ent->pszName && VSI_ISREG(ent->nMode)) {
                    const char *ext = strrchr(ent->pszName, '.');
                    if (ext && strcasecmp(ext, ".shp") == 0) {
                        inner = strdup(ent->pszName); break;
                    }
                }
            }
            VSICloseDir(pDir);
        }
        if (inner) {
            char vsipath[PATH_MAX];
            snprintf(vsipath, sizeof(vsipath), "/vsizip/%s/%s", path, inner);
            free(inner);
            ods = OGROpen(vsipath, FALSE, NULL);
        }
    } else {
        ods = OGROpen(path, FALSE, NULL);
    }

    if (!ods) return NULL;
    *out_layer = GDALDatasetGetLayer(ods, 0);
    if (!*out_layer) { OGR_DS_Destroy(ods); return NULL; }
    if (out_count) *out_count = (int)OGR_L_GetFeatureCount(*out_layer, TRUE);
    return ods;
}

int integrate_shp_with_tiff(const char* shp_path, const tiff_config_t* tiff,
                             const char* output_path, integration_result_t* result) {
    OGRDataSourceH ods = NULL; OGRLayerH layer = NULL; int count = 0;
    ods = open_spatial(shp_path, &layer, &count);
    if (!ods) {
        snprintf(result->status_message, sizeof(result->status_message),
                 "Shapefile 打开失败: %s", shp_path);
        return -1;
    }
    fprintf(stderr, "[shp] featcnt=%d\n", count);
    int rc = fuse_ogr_layer_with_tiff_fill(layer, tiff, output_path, 255.0, 0, result);
    OGR_DS_Destroy(ods);
    return rc;
}

int integrate_kml_with_tiff(const char* kml_path, const tiff_config_t* tiff,
                             const char* output_path, integration_result_t* result) {
    OGRDataSourceH ods = OGROpen(kml_path, FALSE, NULL);
    if (!ods) {
        snprintf(result->status_message, sizeof(result->status_message), "KML 打开失败");
        return -1;
    }
    OGRLayerH layer = GDALDatasetGetLayer(ods, 0);
    int rc = fuse_ogr_layer_with_tiff_fill(layer, tiff, output_path, 255.0, 0, result);
    OGR_DS_Destroy(ods);
    return rc;
}

int integrate_geojson_with_tiff(const char* geojson_path, const tiff_config_t* tiff,
                                 const char* output_path, integration_result_t* result) {
    return integrate_geojson_with_tiff_fill(geojson_path, tiff, output_path, 255.0, result);
}

int integrate_geojson_with_tiff_fill(const char* geojson_path, const tiff_config_t* tiff,
                                 const char* output_path, double fill_value,
                                 integration_result_t* result) {
    OGRDataSourceH ods = OGROpen(geojson_path, FALSE, NULL);
    if (!ods) {
        snprintf(result->status_message, sizeof(result->status_message), "GeoJSON 打开失败");
        return -1;
    }
    OGRLayerH layer = GDALDatasetGetLayer(ods, 0);
    int rc = fuse_ogr_layer_with_tiff_fill(layer, tiff, output_path, fill_value, 0, result);
    OGR_DS_Destroy(ods);
    return rc;
}

/* 白模 (OBJ) 特殊：先把 OBJ 三角化坐标投到平面生成 GEOS 多边形数组，
 * 再包装成临时 OGR Memory layer 栅格化 */
int integrate_whitemodel_with_tiff(const white_model_config_t* model_config,
                                    const tiff_config_t* tiff,
                                    const char* output_path,
                                    integration_result_t* result) {
    double start_ms = get_time_ms();
    memset(result, 0, sizeof(*result));

    GEOSGeometry* polys[1024];
    int n = read_whitemodel_geometries(model_config, polys, 1024);
    if (n == 0) {
        snprintf(result->status_message, sizeof(result->status_message), "白模几何为空");
        return -1;
    }
    fprintf(stderr, "[whitemodel] 生成 %d 个 polygon\n", n);

    /* GEOSGeometry → 临时 OGR Memory layer */
        GDALDatasetH ods_m = GDALGetDriverByName("Memory");
    if (!ods_m) {
        for (int i = 0; i < n; i++) GEOSGeom_destroy(polys[i]);
        return -1;
    }
    OGRDataSourceH ods = OGR_Dr_CreateDataSource(ods_m, "", NULL);
    OGRLayerH layer = OGR_DS_CreateLayer(ods, "polys", NULL, wkbPolygon, NULL);
    for (int i = 0; i < n; i++) {
        GEOSWKTWriter *w = GEOSWKTWriter_create();
        char *wkt = GEOSWKTWriter_write(w, polys[i]);
        void *ogr = NULL;
        OGR_G_CreateFromWkt(&wkt, NULL, &ogr);
        OGRFeatureH f = OGR_F_Create(OGR_L_GetLayerDefn(layer));
        OGR_F_SetGeometryDirectly(f, (OGRGeometryH)ogr);
        OGR_L_CreateFeature(layer, f);
        OGR_F_Destroy(f);
        GEOSWKTWriter_destroy(w); GEOSGeom_destroy(polys[i]);
        free(wkt);
    }

    int rc = fuse_ogr_layer_with_tiff_fill(layer, tiff, output_path, 255.0, 0, result);
    OGR_DS_Destroy(ods);
    result->processing_time_ms = get_time_ms() - start_ms;
    return rc;
}

int auto_integrate_spatial_with_tiff(const char* spatial_data_path,
                                      const char* tiff_path,
                                      const char* output_path,
                                      integration_result_t* result) {
    return auto_integrate_spatial_with_tiff_fill(spatial_data_path, tiff_path,
                                                 output_path, 255.0, result);
}

int auto_integrate_spatial_with_tiff_fill(const char* spatial_data_path,
                                      const char* tiff_path,
                                      const char* output_path,
                                      double fill_value,
                                      integration_result_t* result) {
    if (!spatial_data_path || !tiff_path || !output_path || !result) return -1;

    fprintf(stderr, "自动整合 (GDALRasterizeLayersBuf 路径)...\n");
    fprintf(stderr, "  空间数据：%s\n  TIFF：%s\n  fill=%.4f\n",
            spatial_data_path, tiff_path, fill_value);

    tiff_config_t tiff;
    if (read_tiff_metadata(tiff_path, &tiff) != 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                 "TIFF 元数据读取失败");
        return -1;
    }

    spatial_data_type_t format = detect_spatial_format(spatial_data_path);
    fprintf(stderr, "  检测格式：%d\n", format);

    if (format == SPATIAL_OBJ) {
        white_model_config_t mc = {0};
        strncpy(mc.obj_path, spatial_data_path, sizeof(mc.obj_path) - 1);
        mc.base_height = 0; mc.scale_factor = 1.0;
        return integrate_whitemodel_with_tiff(&mc, &tiff, output_path, result);
    }

    /* shp/kml/geojson 统一路径：OGROpen → layer → fuse */
    OGRDataSourceH ods = NULL; OGRLayerH layer = NULL; int count = 0;
    ods = open_spatial(spatial_data_path, &layer, &count);
    if (!ods) ods = OGROpen(spatial_data_path, FALSE, NULL);
    if (!ods) {
        snprintf(result->status_message, sizeof(result->status_message),
                 "空间数据打开失败: %s", spatial_data_path);
        return -3;
    }
    if (!layer) layer = GDALDatasetGetLayer(ods, 0);

    int rc = fuse_ogr_layer_with_tiff_fill(layer, &tiff, output_path, fill_value, 0, result);
    OGR_DS_Destroy(ods);
    return rc;
}
