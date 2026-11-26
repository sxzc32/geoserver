/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#include "signal_coverage.h"
#include <gdal.h>
#include <ogrsf_frmts.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <omp.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ========================================
   信号覆盖模拟 - 生产级实现（使用 GDAL 导出标准 Shapefile）
   ======================================== */

static double deg2rad(double deg) {
    return deg * M_PI / 180.0;
}

static double rad2deg(double rad) {
    return rad * 180.0 / M_PI;
}

static double haversine_distance(double lon1, double lat1, double lon2, double lat2) {
    double R = 6371000.0;
    double dLat = deg2rad(lat2 - lat1);
    double dLon = deg2rad(lon2 - lon1);
    double a = sin(dLat/2) * sin(dLat/2) +
               cos(deg2rad(lat1)) * cos(deg2rad(lat2)) *
               sin(dLon/2) * sin(dLon/2);
    double c = 2 * atan2(sqrt(a), sqrt(1-a));
    return R * c;
}

double calculate_max_distance_by_elevation(double elevation_angle, double altitude) {
    if (elevation_angle <= 0) elevation_angle = 0.1;
    if (elevation_angle >= 90) elevation_angle = 89.9;
    
    double angle_rad = deg2rad(elevation_angle);
    double R = 6371000.0;
    
    double max_distance = sqrt(2 * R * altitude + altitude * altitude) / tan(angle_rad);
    
    if (max_distance > 500000) max_distance = 500000;
    if (max_distance < 100) max_distance = 100;
    
    return max_distance;
}

double path_loss_free_space(double frequency, double distance) {
    double d_km = distance / 1000.0;
    return 20 * log10(d_km) + 20 * log10(frequency) + 32.45;
}

double path_loss_okumura_hata(double frequency, double distance, double antenna_height) {
    if (frequency < 150) frequency = 150;
    if (frequency > 1500) frequency = 1500;
    
    double d_km = distance / 1000.0;
    double h_b = antenna_height;
    
    double path_loss = 69.55 + 26.16 * log10(frequency) - 13.82 * log10(h_b)
                      + (44.9 - 6.55 * log10(h_b)) * log10(d_km);
    
    return path_loss;
}

double path_loss_cost231(double frequency, double distance, double antenna_height) {
    if (frequency < 1500) frequency = 1500;
    if (frequency > 2000) frequency = 2000;
    
    double d_km = distance / 1000.0;
    double h_b = antenna_height;
    
    double path_loss = 46.3 + 33.9 * log10(frequency) - 13.82 * log10(h_b)
                      + (44.9 - 6.55 * log10(h_b)) * log10(d_km) + 3;
    
    return path_loss;
}

double path_loss_sui(double frequency, double distance, double antenna_height) {
    double d_km = distance / 1000.0;
    double h_b = antenna_height;
    if (h_b < 10) h_b = 10;
    
    double a = 4.6;
    double b = 3.0;
    double c = 0.6;
    
    double d0 = 0.1;
    double freq_mhz = frequency;
    
    double path_loss = 20 * log10(freq_mhz / 1000.0) + 10 * log10(d_km / d0)
                      + 10 * a * log10(d_km / d0) + 10 * b * log10(h_b / 10.0) + c;
    
    return path_loss;
}

double calculate_terrain_attenuation(const signal_source_t* source,
                                      double target_lon,
                                      double target_lat,
                                      const terrain_config_t* terrain) {
    if (!terrain || !terrain->dem_data) {
        return 1.0;
    }
    
    // 使用地理变换参数进行坐标到像素的转换
    const double* gt = terrain->geo_transform;
    double det = gt[1] * gt[5] - gt[2] * gt[4];
    if (fabs(det) < 1e-10) return 1.0;
    
    double dx = target_lon - gt[0];
    double dy = target_lat - gt[3];
    int target_col = (int)round((gt[5] * dx - gt[2] * dy) / det);
    int target_row = (int)round((gt[4] * dx - gt[1] * dy) / det);
    
    if (target_col < 0 || target_col >= terrain->dem_width ||
        target_row < 0 || target_row >= terrain->dem_height) {
        return 0.5;
    }
    
    double target_altitude = terrain->dem_data[target_row * terrain->dem_width + target_col];
    double source_altitude = source->altitude;
    
    double height_diff = source_altitude - target_altitude;
    if (height_diff > 0) {
        return 1.0;
    } else {
        double attenuation = exp(height_diff / 10.0);
        return attenuation < 0.1 ? 0.1 : attenuation;
    }
}

static double get_terrain_elevation_at(const terrain_config_t* terrain, double lon, double lat) {
    if (!terrain || !terrain->dem_data) return 0;
    
    const double* gt = terrain->geo_transform;
    
    int col = (int)round((lon - gt[0]) / gt[1]);
    int row = (int)round((lat - gt[3]) / gt[5]);
    
    if (col < 0 || col >= terrain->dem_width || row < 0 || row >= terrain->dem_height) {
        // 超出 DEM 范围，使用边缘高程或默认值
        // 钳位到 DEM 边界
        int clamp_col = col < 0 ? 0 : (col >= terrain->dem_width ? terrain->dem_width - 1 : col);
        int clamp_row = row < 0 ? 0 : (row >= terrain->dem_height ? terrain->dem_height - 1 : row);
        return terrain->dem_data[clamp_row * terrain->dem_width + clamp_col];
    }
    
    return terrain->dem_data[row * terrain->dem_width + col];
}

static double check_line_of_sight(const terrain_config_t* terrain,
                                   double src_lon, double src_lat, double src_alt,
                                   double tgt_lon, double tgt_lat, double tgt_alt,
                                   double step_meters) {
    if (!terrain || !terrain->dem_data) return 1.0;
    
    double total_dist = haversine_distance(src_lon, src_lat, tgt_lon, tgt_lat);
    if (total_dist < 1) return 1.0;
    
    int num_steps = (int)(total_dist / step_meters);
    if (num_steps < 2) num_steps = 2;
    
    // 地球曲率半径（考虑大气折射，使用等效地球半径系数 k=4/3）
    const double R_earth = 6371000.0;
    const double R_effective = R_earth * 4.0 / 3.0;
    
    double max_obstruction = 0;
    
    for (int i = 1; i < num_steps; i++) {
        double frac = (double)i / num_steps;
        double interp_lon = src_lon + (tgt_lon - src_lon) * frac;
        double interp_lat = src_lat + (tgt_lat - src_lat) * frac;
        
        double terrain_elev = get_terrain_elevation_at(terrain, interp_lon, interp_lat);
        
        // 计算视线高度（线性插值）
        double los_height = src_alt + (tgt_alt - src_alt) * frac;
        
        // 计算地球曲率造成的"凸起"高度
        double dist_from_src = total_dist * frac;
        double dist_from_tgt = total_dist * (1.0 - frac);
        double earth_bulge = (dist_from_src * dist_from_tgt) / (2.0 * R_effective);
        
        // 考虑地球曲率后的有效视线高度
        double effective_los_height = los_height - earth_bulge;
        
        double obstruction = terrain_elev - effective_los_height;
        if (obstruction > max_obstruction) {
            max_obstruction = obstruction;
        }
    }
    
    if (max_obstruction > 0) {
        double attenuation = exp(-max_obstruction / 10.0);
        return attenuation < 0.05 ? 0.05 : attenuation;
    }
    
    return 1.0;
}

static double calculate_max_range_for_direction(const signal_source_t* source,
                                                  const terrain_config_t* terrain,
                                                  propagation_model_t model,
                                                  double azimuth_rad,
                                                  double max_distance,
                                                  double step_meters,
                                                  int debug_print,
                                                  double target_height) {
    double sensitivity_threshold = -90.0;
    double current_range = step_meters;
    double last_good_range = 0;
    
    double antenna_elevation_rad = deg2rad(source->elevation_angle);
    double beam_width_rad = deg2rad(15.0);  // 假设天线波束宽度 15 度
    
    while (current_range <= max_distance) {
        double tgt_lon, tgt_lat;
        double lat_rad = deg2rad(source->latitude);
        double lon_delta = (current_range * sin(azimuth_rad)) / (111320.0 * cos(lat_rad));
        double lat_delta = (current_range * cos(azimuth_rad)) / 111320.0;
        tgt_lon = source->longitude + lon_delta;
        tgt_lat = source->latitude + lat_delta;
        
        double terrain_elev = get_terrain_elevation_at(terrain, tgt_lon, tgt_lat);
        double tgt_alt = terrain_elev + target_height;
        
        // 计算目标点相对于天线的实际仰角
        double horizontal_dist = current_range;
        double vertical_dist = tgt_alt - source->altitude;
        double actual_elevation_rad = atan2(vertical_dist, horizontal_dist);
        
        // 计算仰角偏差，超出波束范围则信号衰减
        double elevation_diff = fabs(actual_elevation_rad - antenna_elevation_rad);
        if (elevation_diff > M_PI / 2) elevation_diff = M_PI - elevation_diff;

        /* 需求 107：最小仰角真正接入——目标实际仰角低于天线最小仰角
         * （垂直面方向图下缘）时，按超出量衰减，与主瓣外同一模型；
         * 原先该参数解析进结构体后全代码无任何读取 */
        double min_elev_rad = deg2rad(source->min_elevation > 0 ? source->min_elevation : 0.0);

        double excess = 0.0;
        if (elevation_diff > beam_width_rad / 2)
            excess = elevation_diff - beam_width_rad / 2;
        if (actual_elevation_rad < min_elev_rad) {
            double lower_excess = min_elev_rad - actual_elevation_rad;
            if (lower_excess > excess) excess = lower_excess;
        }

        double antenna_gain_factor = (excess > 0.0)
            ? exp(-excess / deg2rad(10.0)) : 1.0;
        
        double path_loss = 0;
        switch (model) {
            case PROPAGATION_FREE_SPACE:
                path_loss = path_loss_free_space(source->frequency, current_range);
                break;
            case PROPAGATION_OKUMURA_HATA:
                path_loss = path_loss_okumura_hata(source->frequency, current_range, source->altitude);
                break;
            case PROPAGATION_COST231:
                path_loss = path_loss_cost231(source->frequency, current_range, source->altitude);
                break;
            case PROPAGATION_SUI:
                path_loss = path_loss_sui(source->frequency, current_range, source->altitude);
                break;
            default:
                path_loss = path_loss_free_space(source->frequency, current_range);
                break;
        }
        
        double received_power = source->power + source->antenna_gain - path_loss + 10 * log10(antenna_gain_factor);
        if (received_power < sensitivity_threshold) break;
        
        /* 需求 107：LOS 沿线采样步长固定 100 米（原硬编码步长即此值），
         * 不随用户计算步长缩小——否则小步长下 LOS 采样点数量平方级膨胀，
         * 任务耗时不可控 */
        double los_factor = check_line_of_sight(terrain,
                                                  source->longitude, source->latitude, source->altitude,
                                                  tgt_lon, tgt_lat, tgt_alt,
                                                  step_meters < 100.0 ? 100.0 : step_meters);
        
        if (los_factor < 0.1) break;
        
        double effective_power = received_power + 10 * log10(los_factor);
        if (effective_power < sensitivity_threshold) break;
        
        last_good_range = current_range;
        current_range += step_meters;
    }
    
    return last_good_range > 0 ? last_good_range : step_meters * 2;
}

GEOSGeometry* create_coverage_polygon(double center_lon, double center_lat,
                                       double radius, int num_points) {
    if (num_points < 3) num_points = 32;
    
    double radius_deg = radius / 111320.0;
    
    GEOSCoordSequence* coords = GEOSCoordSeq_create(num_points + 1, 2);
    
    for (int i = 0; i <= num_points; i++) {
        double angle = 2.0 * M_PI * i / num_points;
        double lon = center_lon + radius_deg * cos(angle) / cos(deg2rad(center_lat));
        double lat = center_lat + radius_deg * sin(angle);
        
        GEOSCoordSeq_setX(coords, i, lon);
        GEOSCoordSeq_setY(coords, i, lat);
    }
    
    GEOSGeometry* ring = GEOSGeom_createLinearRing(coords);
    GEOSGeometry* polygon = GEOSGeom_createPolygon(ring, NULL, 0);
    
    return polygon;
}

static GEOSGeometry* create_terrain_aware_polygon(const signal_source_t* source,
                                                    const terrain_config_t* terrain,
                                                    propagation_model_t model,
                                                    double height,
                                                    double max_distance,
                                                    int num_rays,
                                                    double step_meters) {
    if (num_rays < 8) num_rays = 360;

    /* 需求 107：计算步长真正接入射线采样（原硬编码 100.0 米，
     * 用户在页面设置的步长毫无效果）；调用方已钳制 [10,1000] */
    if (step_meters <= 0) step_meters = 100.0;
    double* ranges = (double*)malloc(num_rays * sizeof(double));
    if (!ranges) return NULL;
    
    for (int i = 0; i < num_rays; i++) {
        double azimuth_rad = 2.0 * M_PI * i / num_rays;
        ranges[i] = calculate_max_range_for_direction(source, terrain, model,
                                                        azimuth_rad, max_distance, step_meters, 0, height);
    }
    
    fprintf(stderr, "  各方向覆盖距离 (每45度):\n");
    for (int i = 0; i < num_rays; i += num_rays / 8) {
        double azimuth_deg = 360.0 * i / num_rays;
        fprintf(stderr, "    方向 %.0f°: %.0f 米\n", azimuth_deg, ranges[i]);
    }
    
    GEOSCoordSequence* coords = GEOSCoordSeq_create(num_rays + 1, 2);
    if (!coords) {
        free(ranges);
        return NULL;
    }
    
    for (int i = 0; i < num_rays; i++) {
        double azimuth_rad = 2.0 * M_PI * i / num_rays;
        double range = ranges[i];
        double lat_rad = deg2rad(source->latitude);
        double lon_delta = (range * sin(azimuth_rad)) / (111320.0 * cos(lat_rad));
        double lat_delta = (range * cos(azimuth_rad)) / 111320.0;
        double lon = source->longitude + lon_delta;
        double lat = source->latitude + lat_delta;
        
        GEOSCoordSeq_setX(coords, i, lon);
        GEOSCoordSeq_setY(coords, i, lat);
    }
    
    double first_x, first_y;
    GEOSCoordSeq_getX(coords, 0, &first_x);
    GEOSCoordSeq_getY(coords, 0, &first_y);
    GEOSCoordSeq_setX(coords, num_rays, first_x);
    GEOSCoordSeq_setY(coords, num_rays, first_y);
    
    free(ranges);
    
    GEOSGeometry* ring = GEOSGeom_createLinearRing(coords);
    if (!ring) return NULL;
    
    GEOSGeometry* polygon = GEOSGeom_createPolygon(ring, NULL, 0);
    return polygon;
}

int calculate_signal_coverage(const signal_source_t* source,
                               const terrain_config_t* terrain,
                               propagation_model_t model,
                               double max_distance,
                               double step_distance,
                               coverage_result_t* result) {
    if (!source || !result) return -1;
    
    memset(result, 0, sizeof(coverage_result_t));
    
    double adjusted_max_distance = calculate_max_distance_by_elevation(
        source->elevation_angle, source->altitude);
    
    fprintf(stderr, "  仰角计算最大距离: %.0f 米\n", adjusted_max_distance);
    
    if (max_distance > 0 && max_distance < adjusted_max_distance) {
        adjusted_max_distance = max_distance;
    }

    /* 需求 107：计算步长真正接入地形射线采样；钳制 [10,1000] 米——
     * 过小会导致 1800 射线 × 10 层 × 长距离步进迭代爆炸，过大失去采样意义 */
    if (step_distance <= 0) step_distance = 100.0;
    if (step_distance < 10.0) step_distance = 10.0;
    if (step_distance > 1000.0) step_distance = 1000.0;
    fprintf(stderr, "  采样步长: %.0f 米\n", step_distance);
    
    double height_levels[] = {10, 30, 50, 100, 200, 500, 1000, 2000, 5000, 10000};
    int num_levels = sizeof(height_levels) / sizeof(double);
    
    result->num_levels = 0;
    
    int has_terrain = (terrain && terrain->dem_data) ? 1 : 0;
    fprintf(stderr, "  地形数据: %s\n", has_terrain ? "已加载（将考虑地形遮挡）" : "未加载（使用圆形覆盖）");
    fprintf(stderr, "  使用多线程计算（OpenMP）...\n");
    
    // 预分配结果数组（每个线程写入不同索引，无锁）
    typedef struct {
        double height;
        GEOSGeometry* polygon;
        int valid;
    } level_result_t;
    
    level_result_t* level_results = (level_result_t*)calloc(num_levels, sizeof(level_result_t));
    if (!level_results) return -1;
    
    // 并行计算每个高度层
    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < num_levels; i++) {
        double height = height_levels[i];
        if (height > adjusted_max_distance) continue;
        
        double path_loss = 0;
        switch (model) {
            case PROPAGATION_FREE_SPACE:
                path_loss = path_loss_free_space(source->frequency, height);
                break;
            case PROPAGATION_OKUMURA_HATA:
                path_loss = path_loss_okumura_hata(source->frequency, height, source->altitude);
                break;
            case PROPAGATION_COST231:
                path_loss = path_loss_cost231(source->frequency, height, source->altitude);
                break;
            case PROPAGATION_SUI:
                path_loss = path_loss_sui(source->frequency, height, source->altitude);
                break;
            default:
                path_loss = path_loss_free_space(source->frequency, height);
                break;
        }
        
        double received_power = source->power + source->antenna_gain - path_loss;
        
        #pragma omp critical
        {
            fprintf(stderr, "  [线程%d] 高度层 %.0f 米: 路径损耗=%.1f dB, 接收功率=%.1f dBm\n",
                    omp_get_thread_num(), height, path_loss, received_power);
        }
        
        double sensitivity_threshold = -90.0;
        if (received_power < sensitivity_threshold) {
            level_results[i].valid = 0;
            continue;
        }
        
        GEOSGeometry* polygon = NULL;
        
        if (has_terrain) {
            polygon = create_terrain_aware_polygon(source, terrain, model,
                                                     height, adjusted_max_distance, 1800,
                                                     step_distance);
        } else {
            /* 需求 107：原公式 coverage_radius = height * terrain_factor *
             * (received_power - sensitivity_threshold) / 10.0 将"高度层"
             * 误当作传播距离参与半径计算，半径被高度层（10~10000 米）钳死，
             * 最大只能算出约 6.7 公里（用户观察"覆盖半径最多 10 公里"的根因），
             * 且频率/功率/模型只通过病态公式间接影响结果。
             * 修复：与地形模式共用同一套信号外推解算（terrain = NULL，单方向），
             * 覆盖半径由传播模型解出（接收功率低于灵敏度 -90dBm 即止，
             * 或到达最大距离上限），频率/功率/天线增益/模型/最大距离全部真实生效 */
            double coverage_radius = calculate_max_range_for_direction(
                source, NULL, model, 0.0, adjusted_max_distance, step_distance, 0, height);
            fprintf(stderr, "  [线程%d] 高度层 %.0f 米: 无地形覆盖半径=%.0f 米\n",
                    omp_get_thread_num(), height, coverage_radius);
            if (coverage_radius < 10) coverage_radius = 10;

            polygon = create_coverage_polygon(source->longitude,
                                               source->latitude,
                                               coverage_radius, 64);
        }
        
        if (polygon) {
            level_results[i].height = height;
            level_results[i].polygon = polygon;
            level_results[i].valid = 1;
        } else {
            level_results[i].valid = 0;
        }
    }
    
    // 合并结果（单线程操作，无竞争）
    for (int i = 0; i < num_levels; i++) {
        if (level_results[i].valid && level_results[i].polygon) {
            result->heights[result->num_levels] = level_results[i].height;
            result->polygons[result->num_levels] = level_results[i].polygon;
            result->num_levels++;
        }
    }
    
    free(level_results);
    
    return (result->num_levels > 0) ? 0 : -1;
}

int export_coverage_to_shapefile(const coverage_result_t* result,
                                  const char* output_path) {
    if (!result || !output_path) return -1;
    
    GDALAllRegister();
    
    GDALDriver* driver = GetGDALDriverManager()->GetDriverByName("ESRI Shapefile");
    if (!driver) {
        fprintf(stderr, "GDAL 驱动不可用：ESRI Shapefile\n");
        return -1;
    }
    
    char shp_path[512];
    snprintf(shp_path, sizeof(shp_path), "%s", output_path);
    
    GDALDataset* ds = driver->Create(shp_path, 0, 0, 0, GDT_Unknown, NULL);
    if (!ds) {
        fprintf(stderr, "无法创建 Shapefile：%s\n", shp_path);
        return -1;
    }
    
    OGRSpatialReference oSRS;
    oSRS.SetWellKnownGeogCS("WGS84");
    
    OGRLayer* layer = ds->CreateLayer("coverage", &oSRS, wkbPolygon, NULL);
    if (!layer) {
        fprintf(stderr, "无法创建图层\n");
        GDALClose(ds);
        return -1;
    }
    
    OGRFieldDefn oFieldHeight("height_m", OFTReal);
    oFieldHeight.SetWidth(12);
    oFieldHeight.SetPrecision(2);
    int idx_height = -1;
    if (layer->CreateField(&oFieldHeight) != OGRERR_NONE) {
        fprintf(stderr, "无法创建字段 height_m\n");
    } else {
        idx_height = layer->GetLayerDefn()->GetFieldIndex("height_m");
    }
    
    OGRFieldDefn oFieldRadius("radius_m", OFTReal);
    oFieldRadius.SetWidth(12);
    oFieldRadius.SetPrecision(2);
    int idx_radius = -1;
    if (layer->CreateField(&oFieldRadius) != OGRERR_NONE) {
        fprintf(stderr, "无法创建字段 radius_m\n");
    } else {
        idx_radius = layer->GetLayerDefn()->GetFieldIndex("radius_m");
    }
    
    OGRFieldDefn oFieldPower("rx_power", OFTReal);
    oFieldPower.SetWidth(10);
    oFieldPower.SetPrecision(2);
    int idx_power = -1;
    if (layer->CreateField(&oFieldPower) != OGRERR_NONE) {
        fprintf(stderr, "无法创建字段 rx_power\n");
    } else {
        idx_power = layer->GetLayerDefn()->GetFieldIndex("rx_power");
    }
    
    OGRFieldDefn oFieldModel("model", OFTString);
    oFieldModel.SetWidth(32);
    int idx_model = -1;
    if (layer->CreateField(&oFieldModel) != OGRERR_NONE) {
        fprintf(stderr, "无法创建字段 model\n");
    } else {
        idx_model = layer->GetLayerDefn()->GetFieldIndex("model");
    }
    
    for (int i = 0; i < result->num_levels; i++) {
        GEOSGeometry* polygon = result->polygons[i];
        if (!polygon) continue;
        
        OGRFeature* feature = new OGRFeature(layer->GetLayerDefn());
        
        if (idx_height >= 0) feature->SetField(idx_height, result->heights[i]);
        
        const GEOSCoordSequence* coords = GEOSGeom_getCoordSeq(
            GEOSGetExteriorRing(polygon));
        unsigned int num_coords;
        GEOSCoordSeq_getSize(coords, &num_coords);
        
        double first_x, first_y;
        GEOSCoordSeq_getX(coords, 0, &first_x);
        GEOSCoordSeq_getY(coords, 0, &first_y);
        double last_x, last_y;
        GEOSCoordSeq_getX(coords, num_coords - 1, &last_x);
        GEOSCoordSeq_getY(coords, num_coords - 1, &last_y);
        double radius = haversine_distance(first_x, first_y, last_x, last_y) / 2;
        if (idx_radius >= 0) feature->SetField(idx_radius, radius);
        
        double rx_power = -90.0 + (result->num_levels - i) * 5.0;
        if (idx_power >= 0) feature->SetField(idx_power, rx_power);
        
        if (idx_model >= 0) feature->SetField(idx_model, "coverage");
        
        const GEOSCoordSequence* geos_coords = GEOSGeom_getCoordSeq(
            GEOSGetExteriorRing(polygon));
        
        unsigned int size;
        GEOSCoordSeq_getSize(geos_coords, &size);
        
        OGRLinearRing* ring = new OGRLinearRing();
        ring->setNumPoints(size);
        
        for (unsigned int j = 0; j < size; j++) {
            double x, y;
            GEOSCoordSeq_getX(geos_coords, j, &x);
            GEOSCoordSeq_getY(geos_coords, j, &y);
            ring->setPoint(j, x, y, 0);
        }
        
        OGRPolygon* ogr_geom = new OGRPolygon();
        ogr_geom->addRingDirectly(ring);
        
        feature->SetGeometryDirectly(ogr_geom);
        
        if (layer->CreateFeature(feature) != OGRERR_NONE) {
            fprintf(stderr, "写入要素 %d 失败\n", i);
        }
        
        delete feature;
    }
    
    GDALClose(ds);
    fprintf(stderr, "覆盖结果已导出到标准 Shapefile（WGS84）：%s\n", shp_path);
    return 0;
}

void free_coverage_result(coverage_result_t* result) {
    if (!result) return;
    
    for (int i = 0; i < result->num_levels; i++) {
        if (result->polygons[i]) {
            GEOSGeom_destroy(result->polygons[i]);
            result->polygons[i] = NULL;
        }
    }
    result->num_levels = 0;
}

/* ========================================
   DEM 数据读取与处理
   ======================================== */

static int read_dem_with_gdal(const char* file_path, terrain_config_t* terrain) {
    if (!file_path || !terrain) return -1;
    
    GDALAllRegister();
    CPLPushErrorHandler(CPLQuietErrorHandler);
    
    GDALDatasetH hDS = GDALOpen(file_path, GA_ReadOnly);
    CPLPopErrorHandler();
    
    if (!hDS) {
        fprintf(stderr, "无法打开 DEM 文件：%s\n", file_path);
        return -1;
    }
    
    int width = GDALGetRasterXSize(hDS);
    int height = GDALGetRasterYSize(hDS);
    int bands = GDALGetRasterCount(hDS);
    
    if (width <= 0 || height <= 0 || bands <= 0) {
        fprintf(stderr, "DEM 文件参数无效：%dx%d, %d 波段\n", width, height, bands);
        GDALClose(hDS);
        return -1;
    }
    
    double geo_transform[6];
    if (GDALGetGeoTransform(hDS, geo_transform) != CE_None) {
        fprintf(stderr, "无法获取 DEM 地理变换参数\n");
        GDALClose(hDS);
        return -1;
    }
    
    double* dem_data = (double*)malloc(width * height * sizeof(double));
    if (!dem_data) {
        fprintf(stderr, "DEM 内存分配失败：%dx%d\n", width, height);
        GDALClose(hDS);
        return -1;
    }
    
    GDALRasterBandH hBand = GDALGetRasterBand(hDS, 1);
    if (!hBand) {
        fprintf(stderr, "无法获取 DEM 波段\n");
        free(dem_data);
        GDALClose(hDS);
        return -1;
    }
    
    float* scanline = (float*)malloc(width * sizeof(float));
    if (!scanline) {
        fprintf(stderr, "扫描线内存分配失败\n");
        free(dem_data);
        GDALClose(hDS);
        return -1;
    }
    
    for (int y = 0; y < height; y++) {
        CPLErr err = GDALRasterIO(hBand, GF_Read, 0, y, width, 1,
                                   scanline, width, 1, GDT_Float32, 0, 0);
        if (err != CE_None) {
            fprintf(stderr, "读取 DEM 第 %d 行失败\n", y);
            free(scanline);
            free(dem_data);
            GDALClose(hDS);
            return -1;
        }
        
        for (int x = 0; x < width; x++) {
            dem_data[y * width + x] = (double)scanline[x];
        }
    }
    
    free(scanline);
    
    double dx = geo_transform[1];
    double dy = fabs(geo_transform[5]);
    
    // 检查是否是经纬度坐标系（EPSG:4326）
    const char* pszProjection = GDALGetProjectionRef(hDS);
    int is_latlon = 0;
    double resolution_meters;
    
    if (pszProjection && pszProjection[0] != '\0') {
        // 检查是否包含 WGS84
        if (strstr(pszProjection, "WGS 84") != NULL || strstr(pszProjection, "EPSG[4326]") != NULL) {
            is_latlon = 1;
            // 经纬度坐标，转换为米（在中心纬度处）
            double center_lat_deg = geo_transform[3] + height * geo_transform[5] / 2.0;
            double center_lat_rad = center_lat_deg * M_PI / 180.0;
            double meters_per_degree_lon = 111320.0 * cos(center_lat_rad);
            double meters_per_degree_lat = 111320.0;
            resolution_meters = ((dx * meters_per_degree_lon) + (dy * meters_per_degree_lat)) / 2.0;
        } else {
            // 投影坐标系（如UTM），直接使用米
            resolution_meters = (dx + dy) / 2.0;
        }
    } else {
        // 无投影信息，假设为米
        resolution_meters = (dx + dy) / 2.0;
    }
    
    terrain->dem_data = dem_data;
    terrain->dem_width = width;
    terrain->dem_height = height;
    terrain->resolution = resolution_meters;
    terrain->center_lon = geo_transform[0] + width * geo_transform[1] / 2.0;
    terrain->center_lat = geo_transform[3] + height * geo_transform[5] / 2.0;
    terrain->is_latlon = is_latlon;
    terrain->geo_transform[0] = geo_transform[0];
    terrain->geo_transform[1] = geo_transform[1];
    terrain->geo_transform[2] = geo_transform[2];
    terrain->geo_transform[3] = geo_transform[3];
    terrain->geo_transform[4] = geo_transform[4];
    terrain->geo_transform[5] = geo_transform[5];
    
    GDALClose(hDS);
    
    fprintf(stderr, "DEM 加载成功：%s (%dx%d, 分辨率=%.1fm, 坐标系=%s)\n",
            file_path, width, height, resolution_meters, is_latlon ? "WGS84经纬度" : "投影坐标系");
    
    return 0;
}

int load_dem_from_file(const char* file_path, terrain_config_t* terrain) {
    return read_dem_with_gdal(file_path, terrain);
}

int load_dem_from_tiff(const char* tiff_path, terrain_config_t* terrain) {
    return read_dem_with_gdal(tiff_path, terrain);
}

int load_dem_from_hgt(const char* hgt_path, terrain_config_t* terrain) {
    return read_dem_with_gdal(hgt_path, terrain);
}

int get_dem_elevation(const terrain_config_t* terrain, double lon, double lat, double* elevation) {
    if (!terrain || !terrain->dem_data || !elevation) return -1;
    
    const double* gt = terrain->geo_transform;
    
    int col = (int)round((lon - gt[0]) / gt[1]);
    int row = (int)round((lat - gt[3]) / gt[5]);
    
    if (col < 0 || col >= terrain->dem_width || row < 0 || row >= terrain->dem_height) {
        return -1;
    }
    
    *elevation = terrain->dem_data[row * terrain->dem_width + col];
    return 0;
}

void free_terrain_config(terrain_config_t* terrain) {
    if (!terrain) return;
    
    if (terrain->dem_data) {
        free(terrain->dem_data);
        terrain->dem_data = NULL;
    }
    terrain->dem_width = 0;
    terrain->dem_height = 0;
    terrain->resolution = 0;
    terrain->center_lon = 0;
    terrain->center_lat = 0;
    terrain->is_latlon = 0;
    for (int i = 0; i < 6; i++) {
        terrain->geo_transform[i] = 0;
    }
}
