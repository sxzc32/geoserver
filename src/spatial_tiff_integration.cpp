/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#include "spatial_tiff_integration.h"
#include <gdal.h>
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
    if (has_nd && dem == (float)nodata) return true; /* nodata 直接填 */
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

int project_geometries_to_tiff(GEOSGeometry** geometries,
                                int num_geometries,
                                const tiff_config_t* tiff,
                                const char* output_image_path) {
    /* 历史行为：默认填充值 255（geosview 数据融合高度需求 89 保持兼容） */
    return project_geometries_to_tiff_fill(geometries, num_geometries, tiff,
                                           output_image_path, 255.0);
}

/* 带 fill_value 版本：矢量范围内像素以指定值填充（单波段；多波段仍为高亮 RGB） */
int project_geometries_to_tiff_fill(GEOSGeometry** geometries,
                                int num_geometries,
                                const tiff_config_t* tiff,
                                const char* output_image_path,
                                double fill_value) {
    if (!geometries || !tiff || !output_image_path) return -1;
    
    if (tiff->width <= 0 || tiff->height <= 0 || tiff->bands <= 0) {
        fprintf(stderr, "TIFF 参数无效：%dx%d, bands=%d\n", tiff->width, tiff->height, tiff->bands);
        return -1;
    }
    
    GDALDataType out_type = (tiff->data_type >= GDT_Byte && tiff->data_type <= GDT_Float64)
                                ? (GDALDataType)tiff->data_type : GDT_Byte;
    size_t type_sz = ((size_t)GDALGetDataTypeSize(out_type) + 7) / 8;

    size_t buffer_size = (size_t)tiff->width * tiff->height * tiff->bands * type_sz;
    if (buffer_size > (size_t)2 * 1024 * 1024 * 1024) {
        fprintf(stderr, "TIFF 缓冲区过大 (%zu MB)，超过 2GB 限制\n", buffer_size / (1024 * 1024));
        return -1;
    }
    
    GDALAllRegister();
    
    const char* driver_name = "GTiff";
    GDALDriverH hDriver = GDALGetDriverByName(driver_name);
    if (!hDriver) {
        fprintf(stderr, "GDAL GTiff 驱动不可用\n");
        return -1;
    }
    
    char** papszOptions = NULL;
    papszOptions = CSLSetNameValue(papszOptions, "INTERLEAVE", "PIXEL");
    
    GDALDatasetH hOutDS = GDALCreate(hDriver, output_image_path,
                                      tiff->width, tiff->height, tiff->bands,
                                      out_type, papszOptions);
    CSLDestroy(papszOptions);
    
    if (!hOutDS) {
        fprintf(stderr, "无法创建输出 TIFF：%s\n", output_image_path);
        return -1;
    }
    
    double adfGeoTransform[6];
    if (tiff->has_geotransform) {
        memcpy(adfGeoTransform, tiff->geotransform, sizeof(adfGeoTransform));
    } else {
        adfGeoTransform[0] = tiff->min_lon;
        adfGeoTransform[1] = (tiff->max_lon - tiff->min_lon) / tiff->width;
        adfGeoTransform[2] = 0;
        adfGeoTransform[3] = tiff->max_lat;
        adfGeoTransform[4] = 0;
        adfGeoTransform[5] = (tiff->min_lat - tiff->max_lat) / tiff->height;
    }
    GDALSetGeoTransform(hOutDS, adfGeoTransform);
    GDALSetProjection(hOutDS, tiff->projection);
    
    unsigned char* buffer = (unsigned char*)CPLMalloc(buffer_size);
    memset(buffer, 0, buffer_size);

    /* LIFT 模式 (zcgeos tif_shp_fuse 默认) 的原始 DEM 高度缓冲：
     * 用 Float32 存 band 1 的原始值，写 fill_value 前做 max(DEM, fill) 比较
     * NULL 时退化为强制覆盖（兼容旧行为） */
    float* orig_h   = NULL;
    int    has_nodata = 0;
    double orig_nodata = 0.0;

    /* 需求 106（二次修复）：融合后矢量与 TIFF 非重叠区域高度异常——
     * 原实现底图全零，矢量仅覆盖重叠像素，非重叠区域丢失原 TIFF 数值。
     * 现先把原 TIFF 各波段读入缓冲作为底图，再在其上叠加矢量填充；
     * 原 TIFF 读取失败时退化为原有的全零底图行为 */
    {
        GDALDatasetH hSrcDS = tiff->tiff_path[0] ? GDALOpen(tiff->tiff_path, GA_ReadOnly) : NULL;
        if (hSrcDS) {
            for (int band = 0; band < tiff->bands; band++) {
                GDALRasterBandH hSrcBand = GDALGetRasterBand(hSrcDS, band + 1);
                if (!hSrcBand) continue;
                if (GDALRasterIO(hSrcBand, GF_Read, 0, 0, tiff->width, tiff->height,
                                 buffer + band * type_sz, tiff->width, tiff->height, out_type,
                                 (GSpacing)tiff->bands * type_sz,
                                 (GSpacing)tiff->width * tiff->bands * type_sz) != CE_None) {
                    fprintf(stderr, "读取原 TIFF 第 %d 波段失败，该波段底图保持 0\n", band + 1);
                }
                {
                    int has_nd = 0;
                    double nd = GDALGetRasterNoDataValue(hSrcBand, &has_nd);
                    if (has_nd) {
                        GDALSetRasterNoDataValue(GDALGetRasterBand(hOutDS, band + 1), nd);
                    }
                }
            }
            /* LIFT 模式：额外读 band 1 的 Float32 版本供 max(DEM, fill) 比较 */
            orig_h = (float*)CPLMalloc((size_t)tiff->width * tiff->height * sizeof(float));
            if (orig_h) {
                GDALRasterBandH hB1 = GDALGetRasterBand(hSrcDS, 1);
                if (hB1 && GDALRasterIO(hB1, GF_Read, 0, 0,
                    tiff->width, tiff->height, orig_h,
                    tiff->width, tiff->height, GDT_Float32, 0, 0) == CE_None) {
                    has_nodata = 0;
                    orig_nodata = GDALGetRasterNoDataValue(hB1, &has_nodata);
                    fprintf(stderr, "LIFT 模式已载入 DEM 原始高度 Float32 (%dx%d, nodata=%d)\n",
                            tiff->width, tiff->height, has_nodata);
                } else {
                    CPLFree(orig_h); orig_h = NULL;
                    fprintf(stderr, "WARN: LIFT 模式 DEM Float32 读取失败，退化为强制覆盖\n");
                }
            } else {
                fprintf(stderr, "WARN: LIFT 模式 orig_h 分配失败，退化为强制覆盖\n");
            }
            GDALClose(hSrcDS);
            fprintf(stderr, "已载入原 TIFF 底图数据（%dx%d, %d 波段），非重叠区域保持原值\n",
                    tiff->width, tiff->height, tiff->bands);
        } else {
            fprintf(stderr, "无法打开原 TIFF（%s）读取底图数据，非重叠区域将保持 0\n",
                    tiff->tiff_path[0] ? tiff->tiff_path : "(空路径)");
        }
    }

    /* 需求 89/106：填充值钳制到输出像素类型可表示范围（超限取模会得到无意义值） */
    fill_value = clamp_fill_value(fill_value, out_type);
    
    /* 需求 106：统计实际填充像素数与范围外要素数，防止静默产出全零图 */
    long filled_total = 0;
    int out_of_extent = 0;

    for (int i = 0; i < num_geometries; i++) {
        if (!geometries[i]) continue;

        const GEOSGeometry* geom = geometries[i];
        GEOSGeometry* envelope = GEOSEnvelope(geom);

        /* GEOSEnvelope 返回的是 Polygon，GEOSGeom_getCoordSeq 仅对点/线
         * 合法（对 Polygon 返回 NULL → getSize 段错误，曾致整个服务崩溃）；
         * 必须先取外环再取坐标序列。 */
        const GEOSGeometry* env_ring = GEOSGetExteriorRing(envelope);
        const GEOSCoordSequence* env_seq = env_ring ? GEOSGeom_getCoordSeq(env_ring) : NULL;
        unsigned int env_size = 0;
        if (env_seq) GEOSCoordSeq_getSize(env_seq, &env_size);
        
        double min_x, min_y, max_x, max_y;
        min_x = max_x = min_y = max_y = 0;
        
        if (env_size >= 4) {
            GEOSCoordSeq_getX(env_seq, 0, &min_x);
            GEOSCoordSeq_getY(env_seq, 0, &min_y);
            for (unsigned int k = 1; k < env_size; k++) {
                double x, y;
                GEOSCoordSeq_getX(env_seq, k, &x);
                GEOSCoordSeq_getY(env_seq, k, &y);
                if (x < min_x) min_x = x;
                if (x > max_x) max_x = x;
                if (y < min_y) min_y = y;
                if (y > max_y) max_y = y;
            }
        }
        
        GEOSGeom_destroy(envelope);

        /* 需求 106：几何与 TIFF 地理范围完全不相交时跳过并计数，
         * 避免静默产出全零图还报成功。
         * 注意点要素的 GEOSEnvelope 返回 POINT（无外环，env_size<4），
         * 此时不能据此判范围外，由下方点路径逐点做边界判定 */
        if (env_size >= 4 &&
            (max_x < tiff->min_lon || min_x > tiff->max_lon ||
             max_y < tiff->min_lat || min_y > tiff->max_lat)) {
            out_of_extent++;
            continue;
        }

        int filled_this = 0;

        /* 需求 106：点/多点按坐标直接反算像素填充。
         * 原逐像素判定用「像素左上角点 vs 几何」，点要素必须与某像素
         * 角点坐标完全一致才命中——实际上几乎永远无法命中（全零图） */
        int gtype = GEOSGeomTypeId(geom);
        if (gtype == GEOS_POINT || gtype == GEOS_MULTIPOINT) {
            int npts = (gtype == GEOS_POINT) ? 1
                       : GEOSGetNumGeometries(geom);
            for (int p = 0; p < npts; p++) {
                const GEOSGeometry* pt = (gtype == GEOS_POINT)
                    ? geom : GEOSGetGeometryN(geom, p);
                if (!pt) continue;
                const GEOSCoordSequence* pcs = GEOSGeom_getCoordSeq(pt);
                if (!pcs) continue;
                double lon, lat;
                GEOSCoordSeq_getX(pcs, 0, &lon);
                GEOSCoordSeq_getY(pcs, 0, &lat);
                int col = (int)floor((lon - tiff->min_lon) / adfGeoTransform[1]);
                int row = (int)floor((tiff->max_lat - lat) / (-adfGeoTransform[5]));
                if (col >= 0 && col < tiff->width && row >= 0 && row < tiff->height) {
                    int idx = (row * tiff->width + col) * tiff->bands;
                    int hk = row * tiff->width + col;
                    if (should_lift(orig_h, hk, has_nodata, orig_nodata, fill_value)) {
                        store_pixel_value(buffer, idx, fill_value, out_type);
                        if (tiff->bands >= 3) {
                            store_pixel_value(buffer, idx + 1, 128, out_type);
                            store_pixel_value(buffer, idx + 2, 64, out_type);
                        }
                        filled_this++;
                    }
                }
            }
        } else {
        int x_min = (int)((min_x - tiff->min_lon) / adfGeoTransform[1]);
        int y_min = (int)((max_y - tiff->max_lat) / adfGeoTransform[5]);
        int x_max = (int)((max_x - tiff->min_lon) / adfGeoTransform[1]);
        int y_max = (int)((min_y - tiff->max_lat) / adfGeoTransform[5]);

        x_min = std::max(0, x_min);
        y_min = std::max(0, y_min);
        x_max = std::min(tiff->width - 1, x_max);
        y_max = std::min(tiff->height - 1, y_max);

        for (int y = y_min; y <= y_max; y++) {
            int inside_count = 0;
            for (int x = x_min; x <= x_max; x++) {
                /* 需求 106：测试点改用像素中心（原为左上角，整体偏移半个像素） */
                double lon = tiff->min_lon + (x + 0.5) * adfGeoTransform[1];
                double lat = tiff->max_lat + (y + 0.5) * adfGeoTransform[5];

                GEOSGeometry* point = GEOSGeom_createPointFromXY(lon, lat);
                if (!point) continue;

                char is_inside = GEOSContains(geom, point) || GEOSWithin(point, geom);
                GEOSGeom_destroy(point);

                if (is_inside) {
                    int idx = (y * tiff->width + x) * tiff->bands;
                    int hk = y * tiff->width + x;
                    if (should_lift(orig_h, hk, has_nodata, orig_nodata, fill_value)) {
                        store_pixel_value(buffer, idx, fill_value, out_type);
                        if (tiff->bands >= 3) {
                            store_pixel_value(buffer, idx + 1, 128, out_type);
                            store_pixel_value(buffer, idx + 2, 64, out_type);
                        }
                        filled_this++;
                    }
                    inside_count++;
                }
            }

            if (inside_count == 0 && x_max - x_min > 2) {
                int step = (x_max - x_min) / 4;
                if (step < 1) step = 1;
                for (int x = x_min; x <= x_max; x += step) {
                    double lon = tiff->min_lon + (x + 0.5) * adfGeoTransform[1];
                    double lat = tiff->max_lat + (y + 0.5) * adfGeoTransform[5];

                    GEOSGeometry* point = GEOSGeom_createPointFromXY(lon, lat);
                    if (!point) continue;

                    char is_inside = GEOSContains(geom, point) || GEOSWithin(point, geom);
                    GEOSGeom_destroy(point);

                    if (is_inside) {
                        int idx = (y * tiff->width + x) * tiff->bands;
                        int hk = y * tiff->width + x;
                        if (should_lift(orig_h, hk, has_nodata, orig_nodata, fill_value)) {
                            store_pixel_value(buffer, idx, fill_value, out_type);
                            if (tiff->bands >= 3) {
                                store_pixel_value(buffer, idx + 1, 128, out_type);
                                store_pixel_value(buffer, idx + 2, 64, out_type);
                            }
                        }
                    }
                }
            }
        }
        }

        /* 需求 106：范围相交但逐像素判定零命中（如亚像素小面/细线）时，
         * 以包络中心所在像素兜底，保证范围内要素至少落到一个像素 */
        if (filled_this == 0) {
            double cx = 0.5 * (min_x + max_x);
            double cy = 0.5 * (min_y + max_y);
            int col = (int)floor((cx - tiff->min_lon) / adfGeoTransform[1]);
            int row = (int)floor((tiff->max_lat - cy) / (-adfGeoTransform[5]));
            if (col >= 0 && col < tiff->width && row >= 0 && row < tiff->height) {
                int idx = (row * tiff->width + col) * tiff->bands;
                int hk = row * tiff->width + col;
                if (should_lift(orig_h, hk, has_nodata, orig_nodata, fill_value)) {
                    store_pixel_value(buffer, idx, fill_value, out_type);
                    if (tiff->bands >= 3) {
                        store_pixel_value(buffer, idx + 1, 128, out_type);
                        store_pixel_value(buffer, idx + 2, 64, out_type);
                    }
                    filled_this++;
                }
            }
        }

        if (filled_this > 0) {
            filled_total += filled_this;
        } else {
            out_of_extent++;
        }
    }

    /* 需求 106：所有要素均未覆盖任何像素（典型为矢量整体位于 TIFF
     * 地理范围之外）时判定整合失败，不再静默输出全零图 */
    if (filled_total == 0) {
        CPLFree(orig_h);
        CPLFree(buffer);
        GDALClose(hOutDS);
        remove(output_image_path);
        fprintf(stderr, "矢量几何均未落在 TIFF 地理范围内（范围外要素 %d 个），未生成融合数据\n",
                out_of_extent);
        return -2;
    }

    fprintf(stderr, "填充像素 %ld 个，范围外要素 %d 个\n", filled_total, out_of_extent);
    
    for (int band = 0; band < tiff->bands; band++) {
        GDALRasterBandH hBand = GDALGetRasterBand(hOutDS, band + 1);
        GDALRasterIO(hBand, GF_Write, 0, 0, tiff->width, tiff->height,
                     buffer + band * type_sz, tiff->width, tiff->height, out_type,
                     (GSpacing)tiff->bands * type_sz,
                     (GSpacing)tiff->width * tiff->bands * type_sz);
    }
    
    CPLFree(orig_h);
    CPLFree(buffer);
    GDALClose(hOutDS);
    
    fprintf(stderr, "整合结果已导出到：%s (%dx%d, %d bands, %s, 不压缩)\n",
            output_image_path, tiff->width, tiff->height, tiff->bands,
            GDALGetDataTypeName(out_type));
    return 0;
}

int integrate_shp_with_tiff(const char* shp_path,
                             const tiff_config_t* tiff,
                             const char* output_path,
                             integration_result_t* result) {
    if (!shp_path || !tiff || !output_path || !result) return -1;
    
    double start_time = get_time_ms();
    memset(result, 0, sizeof(integration_result_t));
    
    fprintf(stderr, "开始整合 Shapefile 与 TIFF...\n");
    fprintf(stderr, "  Shapefile: %s\n", shp_path);
    fprintf(stderr, "  TIFF: %s\n", tiff->tiff_path);
    
    GEOSGeometry* geometries[1024];
    memset(geometries, 0, sizeof(geometries));
    
    int num_geometries = read_shapefile_geometries(shp_path, geometries, 1024);
    if (num_geometries == 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                "Shapefile 中未找到几何对象");
        return -1;
    }
    
    fprintf(stderr, "  读取到 %d 个几何对象\n", num_geometries);
    
    int ret = project_geometries_to_tiff(geometries, num_geometries, tiff, output_path);
    
    for (int i = 0; i < num_geometries; i++) {
        if (geometries[i]) {
            GEOSGeom_destroy(geometries[i]);
        }
    }
    
    double end_time = get_time_ms();
    result->processing_time_ms = end_time - start_time;
    result->num_features = num_geometries;
    strncpy(result->output_path, output_path, sizeof(result->output_path) - 1);
    
    if (ret == 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                "整合成功，处理 %d 个要素", num_geometries);
        fprintf(stderr, "整合完成，耗时：%.2f ms\n", result->processing_time_ms);
    } else if (ret == -2) {
        snprintf(result->status_message, sizeof(result->status_message),
                "矢量几何均位于 TIFF 地理范围之外，无法融合");
    } else {
        snprintf(result->status_message, sizeof(result->status_message),
                "整合失败");
    }
    
    return ret;
}

int integrate_kml_with_tiff(const char* kml_path,
                             const tiff_config_t* tiff,
                             const char* output_path,
                             integration_result_t* result) {
    if (!kml_path || !tiff || !output_path || !result) return -1;
    
    double start_time = get_time_ms();
    memset(result, 0, sizeof(integration_result_t));
    
    fprintf(stderr, "开始整合 KML 与 TIFF...\n");
    fprintf(stderr, "  KML: %s\n", kml_path);
    fprintf(stderr, "  TIFF: %s\n", tiff->tiff_path);
    
    GEOSGeometry* geometries[1024];
    memset(geometries, 0, sizeof(geometries));
    
    int num_geometries = read_kml_geometries(kml_path, geometries, 1024);
    if (num_geometries == 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                "KML 中未找到几何对象");
        return -1;
    }
    
    fprintf(stderr, "  读取到 %d 个几何对象\n", num_geometries);
    
    int ret = project_geometries_to_tiff(geometries, num_geometries, tiff, output_path);
    
    for (int i = 0; i < num_geometries; i++) {
        if (geometries[i]) {
            GEOSGeom_destroy(geometries[i]);
        }
    }
    
    double end_time = get_time_ms();
    result->processing_time_ms = end_time - start_time;
    result->num_features = num_geometries;
    strncpy(result->output_path, output_path, sizeof(result->output_path) - 1);
    
    if (ret == 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                "KML 整合成功，处理 %d 个要素", num_geometries);
    } else if (ret == -2) {
        snprintf(result->status_message, sizeof(result->status_message),
                "矢量几何均位于 TIFF 地理范围之外，无法融合");
    } else {
        snprintf(result->status_message, sizeof(result->status_message),
                "KML 整合失败");
    }
    
    return ret;
}

int integrate_geojson_with_tiff(const char* geojson_path,
                                 const tiff_config_t* tiff,
                                 const char* output_path,
                                 integration_result_t* result) {
    /* 历史行为：默认填充值 255 */
    return integrate_geojson_with_tiff_fill(geojson_path, tiff, output_path,
                                            255.0, result);
}

/* 带 fill_value 版本（需求 89：geosview 数据融合矢量高度填充） */
int integrate_geojson_with_tiff_fill(const char* geojson_path,
                                 const tiff_config_t* tiff,
                                 const char* output_path,
                                 double fill_value,
                                 integration_result_t* result) {
    if (!geojson_path || !tiff || !output_path || !result) return -1;
    
    double start_time = get_time_ms();
    memset(result, 0, sizeof(integration_result_t));
    
    fprintf(stderr, "开始整合 GeoJSON 与 TIFF...\n");
    fprintf(stderr, "  GeoJSON: %s\n", geojson_path);
    fprintf(stderr, "  TIFF: %s\n", tiff->tiff_path);
    
    GEOSGeometry* geometries[1024];
    memset(geometries, 0, sizeof(geometries));
    
    int num_geometries = read_geojson_geometries(geojson_path, geometries, 1024);
    if (num_geometries == 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                "GeoJSON 中未找到几何对象");
        return -1;
    }
    
    fprintf(stderr, "  读取到 %d 个几何对象\n", num_geometries);

    /* 需求 N: 矢量超出 DEM 边界时，以 DEM bbox 做 clip，
     * 避免几何在 rasterize 时越界（buffer 截断虽已生效，但
     * clip 可减少无意义计算并保证结果严格处于 DEM 范围内） */
    {
        GEOSCoordSequence* bbox_seq = GEOSCoordSeq_create(5, 2);
        if (bbox_seq) {
            GEOSCoordSeq_setX(bbox_seq, 0, tiff->min_lon);
            GEOSCoordSeq_setY(bbox_seq, 0, tiff->min_lat);
            GEOSCoordSeq_setX(bbox_seq, 1, tiff->max_lon);
            GEOSCoordSeq_setY(bbox_seq, 1, tiff->min_lat);
            GEOSCoordSeq_setX(bbox_seq, 2, tiff->max_lon);
            GEOSCoordSeq_setY(bbox_seq, 2, tiff->max_lat);
            GEOSCoordSeq_setX(bbox_seq, 3, tiff->min_lon);
            GEOSCoordSeq_setY(bbox_seq, 3, tiff->max_lat);
            GEOSCoordSeq_setX(bbox_seq, 4, tiff->min_lon);
            GEOSCoordSeq_setY(bbox_seq, 4, tiff->min_lat);

            GEOSGeometry* ring = GEOSGeom_createLinearRing(bbox_seq);
            GEOSCoordSeq_destroy(bbox_seq);

            if (ring) {
                GEOSGeometry* bbox_poly = GEOSGeom_createPolygon(ring, NULL, 0);
                /* ring 被 GEOSGeom_createPolygon 接管所有权，无需再 destroy */

                if (bbox_poly) {
                    int clipped_cnt = 0, out_cnt = 0;
                    for (int i = 0; i < num_geometries; i++) {
                        if (!geometries[i]) continue;

                        /* 先做 Envelope 粗筛：完全在 bbox 内则无需 clip */
                        GEOSGeometry* env = GEOSEnvelope(geometries[i]);
                        int inside = 0;
                        if (env) {
                            inside = GEOSCovers(bbox_poly, env);
                            GEOSGeom_destroy(env);
                        }
                        if (inside) continue;   /* 完全在 TIFF 范围内，保持原样 */

                        GEOSGeometry* clipped = GEOSIntersection(geometries[i], bbox_poly);
                        if (clipped && !GEOSisEmpty(clipped)) {
                            GEOSGeom_destroy(geometries[i]);
                            geometries[i] = clipped;
                            clipped_cnt++;
                        } else {
                            /* 完全在 TIFF 范围外 → 丢弃 */
                            if (clipped) GEOSGeom_destroy(clipped);
                            GEOSGeom_destroy(geometries[i]);
                            geometries[i] = NULL;
                            out_cnt++;
                        }
                    }
                    fprintf(stderr, "  已按 DEM 边界裁剪：clip=%d, out-of-extent=%d\n",
                            clipped_cnt, out_cnt);
                    GEOSGeom_destroy(bbox_poly);
                }
            }
        }
    }

    /* 统计 clip 后仍存活的要素数，为 -2 返回值提供依据 */
    int clipped_num = 0;
    for (int i = 0; i < num_geometries; i++) {
        if (geometries[i]) clipped_num++;
    }
    fprintf(stderr, "  裁剪后剩余 %d 个几何对象\n", clipped_num);

    int ret = project_geometries_to_tiff_fill(geometries, num_geometries, tiff,
                                              output_path, fill_value);
    
    for (int i = 0; i < num_geometries; i++) {
        if (geometries[i]) {
            GEOSGeom_destroy(geometries[i]);
        }
    }
    
    double end_time = get_time_ms();
    result->processing_time_ms = end_time - start_time;
    result->num_features = clipped_num;
    strncpy(result->output_path, output_path, sizeof(result->output_path) - 1);
    
    if (ret == 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                "GeoJSON 整合成功，处理 %d 个要素", clipped_num);
    } else if (ret == -2) {
        snprintf(result->status_message, sizeof(result->status_message),
                "矢量几何均位于 TIFF 地理范围之外，无法融合");
    } else {
        snprintf(result->status_message, sizeof(result->status_message),
                "GeoJSON 整合失败");
    }
    
    return ret;
}

int integrate_whitemodel_with_tiff(const white_model_config_t* model_config,
                                    const tiff_config_t* tiff,
                                    const char* output_path,
                                    integration_result_t* result) {
    if (!model_config || !tiff || !output_path || !result) return -1;
    
    double start_time = get_time_ms();
    memset(result, 0, sizeof(integration_result_t));
    
    fprintf(stderr, "开始整合白模数据与 TIFF...\n");
    fprintf(stderr, "  OBJ: %s\n", model_config->obj_path);
    fprintf(stderr, "  TIFF: %s\n", tiff->tiff_path);
    
    GEOSGeometry* geometries[1024];
    memset(geometries, 0, sizeof(geometries));
    
    int num_geometries = read_whitemodel_geometries(model_config, geometries, 1024);
    if (num_geometries == 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                "白模数据中未找到几何对象");
        return -1;
    }
    
    fprintf(stderr, "  读取到 %d 个几何对象\n", num_geometries);
    
    int ret = project_geometries_to_tiff(geometries, num_geometries, tiff, output_path);
    
    for (int i = 0; i < num_geometries; i++) {
        if (geometries[i]) {
            GEOSGeom_destroy(geometries[i]);
        }
    }
    
    double end_time = get_time_ms();
    result->processing_time_ms = end_time - start_time;
    result->num_features = num_geometries;
    strncpy(result->output_path, output_path, sizeof(result->output_path) - 1);
    
    if (ret == 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                "白模数据整合成功，处理 %d 个要素", num_geometries);
    } else {
        snprintf(result->status_message, sizeof(result->status_message),
                "白模数据整合失败");
    }
    
    return ret;
}

int auto_integrate_spatial_with_tiff(const char* spatial_data_path,
                                      const char* tiff_path,
                                      const char* output_path,
                                      integration_result_t* result) {
    /* 历史行为：默认填充值 255 */
    return auto_integrate_spatial_with_tiff_fill(spatial_data_path, tiff_path,
                                                 output_path, 255.0, result);
}

/* 带 fill_value 版本：GeoJSON 通道矢量范围内像素以该值填充（需求 89） */
int auto_integrate_spatial_with_tiff_fill(const char* spatial_data_path,
                                      const char* tiff_path,
                                      const char* output_path,
                                      double fill_value,
                                      integration_result_t* result) {
    if (!spatial_data_path || !tiff_path || !output_path || !result) return -1;
    
    fprintf(stderr, "自动整合空间数据与 TIFF...\n");
    fprintf(stderr, "  空间数据：%s（默认确认所有选项）\n", spatial_data_path);
    fprintf(stderr, "  TIFF：%s\n", tiff_path);
    
    spatial_data_type_t format = detect_spatial_format(spatial_data_path);
    fprintf(stderr, "  检测到格式：%d\n", format);
    
    tiff_config_t tiff;
    int ret = read_tiff_metadata(tiff_path, &tiff);
    if (ret != 0) {
        snprintf(result->status_message, sizeof(result->status_message),
                "TIFF 元数据读取失败");
        return -1;
    }
    
    switch (format) {
        case SPATIAL_SHAPEFILE:
            return integrate_shp_with_tiff(spatial_data_path, &tiff, output_path, result);
        case SPATIAL_KML:
            return integrate_kml_with_tiff(spatial_data_path, &tiff, output_path, result);
        case SPATIAL_GEOJSON:
            return integrate_geojson_with_tiff_fill(spatial_data_path, &tiff,
                                                    output_path, fill_value, result);
        case SPATIAL_OBJ:
        {
            white_model_config_t model_config;
            memset(&model_config, 0, sizeof(model_config));
            strncpy(model_config.obj_path, spatial_data_path, sizeof(model_config.obj_path) - 1);
            model_config.base_height = 0;
            model_config.scale_factor = 1.0;
            return integrate_whitemodel_with_tiff(&model_config, &tiff, output_path, result);
        }
        default:
            snprintf(result->status_message, sizeof(result->status_message),
                    "不支持的空间数据格式");
            return -1;
    }
}
