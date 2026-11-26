/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#ifndef __SIGNAL_COVERAGE_H__
#define __SIGNAL_COVERAGE_H__

#include <geos_c.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================
   信号覆盖模拟 - 数据结构
   ======================================== */

// 信号源配置
typedef struct {
    double longitude;       // 经度
    double latitude;        // 纬度
    double altitude;        // 海拔高度（米）
    double frequency;       // 频率（MHz）
    double power;           // 发射功率（dBm）
    double antenna_gain;    // 天线增益（dBi）
    double elevation_angle; // 仰角（度），影响最大覆盖距离
    double min_elevation;   // 最小仰角（度）
} signal_source_t;

// 地形配置
typedef struct {
    double* dem_data;       // 高程数据（二维数组）
    int dem_width;          // 高程数据宽度
    int dem_height;         // 高程数据高度
    double resolution;      // 分辨率（米/像素）
    double center_lon;      // 中心经度
    double center_lat;      // 中心纬度
    int is_latlon;          // 是否为经纬度坐标系
    double geo_transform[6];// 地理变换参数
} terrain_config_t;

// 覆盖区域结果
typedef struct {
    int num_levels;                     // 高度层数
    double heights[32];                 // 各层高度（米）
    GEOSGeometry* polygons[32];         // 各高度对应的覆盖多边形
    char shp_output_path[512];          // 输出 Shapefile 路径
} coverage_result_t;

// 传播模型类型
typedef enum {
    PROPAGATION_FREE_SPACE = 0,     // 自由空间传播
    PROPAGATION_OKUMURA_HATA = 1,   // Okumura-Hata 模型
    PROPAGATION_COST231 = 2,        // COST-231 模型
    PROPAGATION_SUI = 3,            // SUI 模型
    PROPAGATION_CUSTOM = 4          // 自定义衰减模型
} propagation_model_t;

/* ========================================
   信号覆盖模拟 - API 函数
   ======================================== */

/**
 * @brief 计算信号覆盖范围
 * @param source 信号源配置
 * @param terrain 地形配置（可为 NULL，使用平坦地形）
 * @param model 传播模型
 * @param max_distance 最大计算距离（米）
 * @param step_distance 计算步长（米）
 * @param result 输出结果
 * @return 0 成功，-1 失败
 */
int calculate_signal_coverage(const signal_source_t* source,
                               const terrain_config_t* terrain,
                               propagation_model_t model,
                               double max_distance,
                               double step_distance,
                               coverage_result_t* result);

/**
 * @brief 根据仰角计算最大覆盖距离
 * @param elevation_angle 仰角（度）
 * @param altitude 天线高度（米）
 * @return 最大覆盖距离（米）
 */
double calculate_max_distance_by_elevation(double elevation_angle, double altitude);

/**
 * @brief 计算路径损耗（自由空间模型）
 * @param frequency 频率（MHz）
 * @param distance 距离（米）
 * @return 路径损耗（dB）
 */
double path_loss_free_space(double frequency, double distance);

/**
 * @brief 计算路径损耗（Okumura-Hata 模型）
 * @param frequency 频率（MHz）
 * @param distance 距离（米）
 * @param antenna_height 天线高度（米）
 * @return 路径损耗（dB）
 */
double path_loss_okumura_hata(double frequency, double distance, double antenna_height);

/**
 * @brief 计算路径损耗（COST-231 模型）
 * @param frequency 频率（MHz）
 * @param distance 距离（米）
 * @param antenna_height 天线高度（米）
 * @return 路径损耗（dB）
 */
double path_loss_cost231(double frequency, double distance, double antenna_height);

/**
 * @brief 计算路径损耗（SUI 模型）
 * @param frequency 频率（MHz）
 * @param distance 距离（米）
 * @param antenna_height 天线高度（米）
 * @return 路径损耗（dB）
 */
double path_loss_sui(double frequency, double distance, double antenna_height);

/**
 * @brief 考虑地形遮挡计算信号衰减
 * @param source 信号源
 * @param target_lon 目标经度
 * @param target_lat 目标纬度
 * @param terrain 地形配置
 * @return 衰减因子（0-1，1 表示无衰减）
 */
double calculate_terrain_attenuation(const signal_source_t* source,
                                      double target_lon,
                                      double target_lat,
                                      const terrain_config_t* terrain);

/**
 * @brief 将覆盖结果导出为 Shapefile
 * @param result 覆盖结果
 * @param output_path 输出路径
 * @return 0 成功，-1 失败
 */
int export_coverage_to_shapefile(const coverage_result_t* result,
                                  const char* output_path);

/**
 * @brief 创建多边形覆盖区域
 * @param center_lon 中心经度
 * @param center_lat 中心纬度
 * @param radius 半径（米）
 * @param num_points 多边形点数
 * @return GEOS 多边形几何对象
 */
GEOSGeometry* create_coverage_polygon(double center_lon, double center_lat,
                                       double radius, int num_points);

/**
 * @brief 释放覆盖结果资源
 * @param result 覆盖结果
 */
void free_coverage_result(coverage_result_t* result);

/**
 * @brief 从 GDAL 支持的栅格文件读取 DEM 数据（GeoTIFF/ASCII Grid/HGT 等）
 * @param file_path DEM 文件路径
 * @param terrain 输出地形配置
 * @return 0 成功，-1 失败
 */
int load_dem_from_file(const char* file_path, terrain_config_t* terrain);

/**
 * @brief 从 GeoTIFF 文件读取 DEM 数据
 * @param tiff_path GeoTIFF 文件路径
 * @param terrain 输出地形配置
 * @return 0 成功，-1 失败
 */
int load_dem_from_tiff(const char* tiff_path, terrain_config_t* terrain);

/**
 * @brief 从 SRTM HGT 文件读取 DEM 数据
 * @param hgt_path HGT 文件路径
 * @param terrain 输出地形配置
 * @return 0 成功，-1 失败
 */
int load_dem_from_hgt(const char* hgt_path, terrain_config_t* terrain);

/**
 * @brief 从 DEM 数据中获取指定坐标的高程值
 * @param terrain 地形配置
 * @param lon 经度
 * @param lat 纬度
 * @param elevation 输出高程值（米）
 * @return 0 成功，-1 失败（坐标超出范围）
 */
int get_dem_elevation(const terrain_config_t* terrain, double lon, double lat, double* elevation);

/**
 * @brief 释放地形配置资源
 * @param terrain 地形配置
 */
void free_terrain_config(terrain_config_t* terrain);

#ifdef __cplusplus
}
#endif

#endif /* __SIGNAL_COVERAGE_H__ */
