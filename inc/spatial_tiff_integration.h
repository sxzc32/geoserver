/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#ifndef __SPATIAL_TIFF_INTEGRATION_H__
#define __SPATIAL_TIFF_INTEGRATION_H__

#include <geos_c.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================
   空间数据与 TIFF 整合 - 数据结构
   ======================================== */

// 空间数据类型
typedef enum {
    SPATIAL_SHAPEFILE = 0,
    SPATIAL_KML = 1,
    SPATIAL_GEOJSON = 2,
    SPATIAL_OBJ = 3,
    SPATIAL_CITYGML = 4
} spatial_data_type_t;

// TIFF 配置
typedef struct {
    char tiff_path[512];          // TIFF 文件路径
    double min_lon;               // 最小经度
    double min_lat;               // 最小纬度
    double max_lon;               // 最大经度
    double max_lat;               // 最大纬度
    int width;                    // 图像宽度
    int height;                   // 图像高度
    int bands;                    // 波段数
    char projection[2048];        // 投影信息（WKT 较长，128 会截断致 GeoKeys 丢失，需求 106）
    int data_type;                // 源 TIFF 像素数据类型（GDALDataType，需求 106 输出保持一致）
    double geotransform[6];       // 源 TIFF 仿射变换参数（需求 106 原样回写输出）
    int has_geotransform;         // 是否成功读取仿射变换参数
} tiff_config_t;

// 整合结果
typedef struct {
    char output_path[512];        // 输出文件路径
    int num_features;             // 要素数量
    double processing_time_ms;    // 处理耗时（毫秒）
    char status_message[256];     // 状态信息
} integration_result_t;

// 白模配置
typedef struct {
    char obj_path[512];           // OBJ 文件路径
    char texture_path[512];       // 纹理路径
    double base_height;           // 基础高度
    double scale_factor;          // 缩放因子
} white_model_config_t;

/* ========================================
   空间数据与 TIFF 整合 - API 函数
   ======================================== */

/**
 * @brief Shapefile 与 TIFF 整合
 * @param shp_path Shapefile 路径
 * @param tiff TIFF 配置
 * @param output_path 输出路径
 * @param result 输出结果
 * @return 0 成功，-1 失败
 */
int integrate_shp_with_tiff(const char* shp_path,
                             const tiff_config_t* tiff,
                             const char* output_path,
                             integration_result_t* result);

/**
 * @brief KML 与 TIFF 整合
 * @param kml_path KML 路径
 * @param tiff TIFF 配置
 * @param output_path 输出路径
 * @param result 输出结果
 * @return 0 成功，-1 失败
 */
int integrate_kml_with_tiff(const char* kml_path,
                             const tiff_config_t* tiff,
                             const char* output_path,
                             integration_result_t* result);

/**
 * @brief GeoJSON 与 TIFF 整合
 * @param geojson_path GeoJSON 路径
 * @param tiff TIFF 配置
 * @param output_path 输出路径
 * @param result 输出结果
 * @return 0 成功，-1 失败
 */
int integrate_geojson_with_tiff(const char* geojson_path,
                                 const tiff_config_t* tiff,
                                 const char* output_path,
                                 integration_result_t* result);

/**
 * @brief 白模数据与 TIFF 整合
 * @param model_config 白模配置
 * @param tiff TIFF 配置
 * @param output_path 输出路径
 * @param result 输出结果
 * @return 0 成功，-1 失败
 */
int integrate_whitemodel_with_tiff(const white_model_config_t* model_config,
                                    const tiff_config_t* tiff,
                                    const char* output_path,
                                    integration_result_t* result);

/**
 * @brief 读取 Shapefile 几何对象
 * @param shp_path Shapefile 路径
 * @param geometries 输出几何对象数组
 * @param max_geometries 最大几何对象数
 * @return 读取的几何对象数量
 */
int read_shapefile_geometries(const char* shp_path,
                               GEOSGeometry** geometries,
                               int max_geometries);

/**
 * @brief 读取 KML 几何对象
 * @param kml_path KML 路径
 * @param geometries 输出几何对象数组
 * @param max_geometries 最大几何对象数
 * @return 读取的几何对象数量
 */
int read_kml_geometries(const char* kml_path,
                         GEOSGeometry** geometries,
                         int max_geometries);

/**
 * @brief 读取 GeoJSON 几何对象
 * @param geojson_path GeoJSON 路径
 * @param geometries 输出几何对象数组
 * @param max_geometries 最大几何对象数
 * @return 读取的几何对象数量
 */
int read_geojson_geometries(const char* geojson_path,
                             GEOSGeometry** geometries,
                             int max_geometries);

/**
 * @brief 读取白模几何对象
 * @param model_config 白模配置
 * @param geometries 输出几何对象数组
 * @param max_geometries 最大几何对象数
 * @return 读取的几何对象数量
 */
int read_whitemodel_geometries(const white_model_config_t* model_config,
                                GEOSGeometry** geometries,
                                int max_geometries);

/**
 * @brief 读取 TIFF 元数据
 * @param tiff_path TIFF 路径
 * @param config 输出 TIFF 配置
 * @return 0 成功，-1 失败
 */
int read_tiff_metadata(const char* tiff_path, tiff_config_t* config);

/**
 * @brief 将几何对象投影到 TIFF 图像上
 * @param geometries 几何对象数组
 * @param num_geometries 几何对象数量
 * @param tiff TIFF 配置
 * @param output_image_path 输出图像路径
 * @return 0 成功，-1 失败
 */
int project_geometries_to_tiff(GEOSGeometry** geometries,
                                int num_geometries,
                                const tiff_config_t* tiff,
                                const char* output_image_path);

/**
 * @brief 自动处理：空间数据与 TIFF 整合（全自动，无需人工干预）
 * @param spatial_data_path 空间数据路径（自动识别格式）
 * @param tiff_path TIFF 路径
 * @param output_path 输出路径
 * @param result 输出结果
 * @return 0 成功，-1 失败
 */
int auto_integrate_spatial_with_tiff(const char* spatial_data_path,
                                      const char* tiff_path,
                                      const char* output_path,
                                      integration_result_t* result);

/**
 * @brief 自动整合（带矢量填充值）：GeoJSON 通道矢量范围内像素以 fill_value 填充
 *        （单波段 TIFF；多波段影像保持历史高亮色），其余通道同无填充版本
 */
int auto_integrate_spatial_with_tiff_fill(const char* spatial_data_path,
                                      const char* tiff_path,
                                      const char* output_path,
                                      double fill_value,
                                      integration_result_t* result);

/**
 * @brief GeoJSON 与 TIFF 整合（带矢量填充值），语义同上
 */
int integrate_geojson_with_tiff_fill(const char* geojson_path,
                                 const tiff_config_t* tiff,
                                 const char* output_path,
                                 double fill_value,
                                 integration_result_t* result);

/**
 * @brief 几何投影填充（带 fill_value），语义同 project_geometries_to_tiff
 */
int project_geometries_to_tiff_fill(GEOSGeometry** geometries,
                                int num_geometries,
                                const tiff_config_t* tiff,
                                const char* output_image_path,
                                double fill_value);

/**
 * @brief 检测空间数据格式
 * @param file_path 文件路径
 * @return 空间数据类型
 */
spatial_data_type_t detect_spatial_format(const char* file_path);

#ifdef __cplusplus
}
#endif

#endif /* __SPATIAL_TIFF_INTEGRATION_H__ */
