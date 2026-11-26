/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#ifndef __DEM_MERGE_H__
#define __DEM_MERGE_H__

#include <geos_c.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 高程融合模式 */
#define DEM_MERGE_REPLACE 0  /* 替换：多边形内高程置为自定义高度 */
#define DEM_MERGE_LIFT    1  /* 抬升：多边形内高程 = 原高程 + 自定义高度（nodata 像素跳过） */

/**
 * @brief 将矢量多边形覆盖区域的自定义高程融合进 DEM 栅格
 *
 * 仅支持 EPSG:4326（经纬度）DEM 与多边形坐标；逐像素中心点判定归属，
 * 输出为新的 GeoTIFF，不修改输入文件。
 *
 * @param dem_path 输入 DEM 文件路径（GDAL 可读栅格，需 EPSG:4326、北上无旋转）
 * @param polys    多边形几何数组（GEOS，EPSG:4326 坐标，调用方持有与销毁）
 * @param heights  各多边形对应高程值（米），长度为 n
 * @param n        多边形数量
 * @param mode     融合模式：DEM_MERGE_REPLACE / DEM_MERGE_LIFT
 * @param out_path 输出 GeoTIFF 路径（不能与 dem_path 相同）
 * @param errmsg   错误信息缓冲；成功时写入统计（如 "OK：N 像素已融合"）
 * @param errsz    错误信息缓冲大小
 * @return 0 成功，-1 失败（errmsg 填充原因）
 */
int merge_elevation(const char *dem_path, GEOSGeometry **polys,
                    const double *heights, int n, int mode,
                    const char *out_path, char *errmsg, size_t errsz);

#ifdef __cplusplus
}
#endif

#endif /* __DEM_MERGE_H__ */
