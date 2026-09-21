# geoserver 空间计算库 API 使用说明

> 库名：`libgeosfun.so` ｜ 头文件：`inc/geosfun.h`、`inc/signal_coverage.h`、`inc/spatial_tiff_integration.h`
>
> 链接：`-I$(PREFIX)/inc -L$(PREFIX)/lib -lgeosfun`，并链接 `-lgeos_c -lgdal`（并行计算加 `-fopenmp`）
>
> 文中 `GEOSGeometry*` 为 GEOS C API 原生几何对象；`GeometryResult` / `DistanceResult` 为本库统一结果结构（含 `status` 错误码与输出几何/坐标），用完需调用 `geometry_destroy()` / `geos_free()` 释放。

## 库结构总览

| 模块头文件 | 功能定位 | 函数规模 |
|---|---|---|
| geosfun.h | 空间几何通用计算（GEOS 封装） | 13 个功能组、96 个函数 |
| signal_coverage.h | 通信信号覆盖模拟（DEM 地形 + 传播模型） | 15 个函数 |
| spatial_tiff_integration.h | 空间数据（SHP/KML/GeoJSON/白模）与 GeoTIFF 整合 | 11 个函数 |

典型调用顺序：`geos_init()` → 构建几何/读数据 → 计算分析 → 导出结果 → `geometry_destroy()` → `geos_cleanup()`。

---

# 模块一：geosfun.h 空间几何通用计算

## 1. initialization 库初始化（2 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `int geos_init(void)` | 初始化 GEOS 库（进程级全局上下文） | 程序启动时调用一次，返回 0 表示成功 |
| `void geos_cleanup(void)` | 清理 GEOS 库资源 | 程序退出前调用，防止内存泄漏检测误报 |

## 2. coordinates 坐标序列（1 结构体 + 6 个函数）

统一坐标序列 `CoordinateSequence`（支持 2D/3D/XYZM），屏蔽 GEOS 版本差异。

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `CoordinateSequence* coordinate_sequence_create(unsigned int size, int dims)` | 创建指定点数/维度的坐标序列 | 构建线串/多边形前的顶点容器 |
| `void coordinate_sequence_free(CoordinateSequence *cs)` | 释放坐标序列 | 配对 create 使用 |
| `int coordinate_sequence_set(CoordinateSequence *cs, unsigned int idx, double x, double y, double z, double m)` | 设置第 idx 个坐标点 | 逐点填充航线、边界顶点 |
| `int coordinate_sequence_get(const CoordinateSequence *cs, unsigned int idx, double *x, double *y, double *z, double *m)` | 读取第 idx 个坐标点 | 遍历几何顶点做自定义计算 |
| `GEOSCoordSequence* to_geos_coordinate_sequence(const CoordinateSequence *cs)` | 转为 GEOS 原生坐标序列 | 需要直接调 GEOS C API 时 |
| `CoordinateSequence* from_geos_coordinate_sequence(const GEOSCoordSequence *geos_cs)` | 从 GEOS 原生坐标序列转回 | 从 GEOS 几何取出顶点后统一处理 |

## 3. geometry_creation 几何创建（7 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `GeometryResult geometry_create_point(double x, double y)` | 创建点 | 站点、目标点、传感器位置 |
| `GeometryResult geometry_create_linestring(const CoordinateSequence *coords)` | 创建线串 | 航线、道路、边界线 |
| `GeometryResult geometry_create_linearring(const CoordinateSequence *coords)` | 创建线性环 | 多边形的内外环构件 |
| `GeometryResult geometry_create_polygon(const CoordinateSequence *exterior, ...)` | 创建多边形（外环+内环） | 行政区、电子围栏、覆盖区 |
| `GeometryResult geometry_from_wkt(const char *wkt, CoordinateDimension dim)` | 从 WKT 文本创建 | 解析数据库/配置文件中的几何文本 |
| `char* geometry_to_wkt(const GEOSGeometry *geom, int include_srid)` | 导出 WKT 文本 | 结果落库、日志输出、前端展示 |
| `GeometryResult geometry_from_wkb(const unsigned char *wkb, size_t size)` | 从 WKB 二进制创建 | 读取数据库 BLOB、网络传输反序列化 |

## 4. spatial_relations 空间关系判断（14 个函数）

DE-9IM 拓扑关系判断，返回 1（是）/0（否）/-1（错误）。

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `int spatial_intersects(geom1, geom2)` | 是否相交 | 目标是否进入警戒区 |
| `int spatial_disjoint(geom1, geom2)` | 是否相离 | 判断目标与禁飞区完全无关，快速过滤 |
| `int spatial_touches(geom1, geom2)` | 是否触碰（仅边界接触） | 行政区相邻判断 |
| `int spatial_crosses(geom1, geom2)` | 是否穿越 | 航线是否穿越边界线 |
| `int spatial_within(geom1, geom2)` | geom1 是否在 geom2 内 | 目标是否在辖区范围内 |
| `int spatial_contains(geom1, geom2)` | geom1 是否包含 geom2 | 辖区是否包含某点位 |
| `int spatial_overlaps(geom1, geom2)` | 是否重叠（部分交叠） | 两覆盖区部分重叠检测 |
| `int spatial_equals(geom1, geom2)` | 拓扑相等 | 边界数据版本比对 |
| `int spatial_covers(geom1, geom2)` | geom1 是否覆盖 geom2 | 比 contains 宽（允许边界接触） |
| `int spatial_covered_by(geom1, geom2)` | geom1 是否被 geom2 覆盖 | 图斑是否完全落在地块内 |
| `int spatial_relation_check(geom1, geom2, rel_type)` | 通用关系判断（枚举 REL_*） | 关系类型运行时可配置的场景 |
| `char* spatial_relate(geom1, geom2)` | 计算 DE-9IM 矩阵字符串 | 需要保存/比对完整拓扑关系时 |
| `int spatial_relate_pattern(geom1, geom2, pattern)` | DE-9IM 模式匹配（如 `"T*T***T**"`） | 复合关系的一次性判断 |

## 5. spatial_analysis 空间分析（8 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `GeometryResult spatial_buffer(geom, distance, params...)` | 高级缓冲区（端帽/连接/象限/单边可配） | 精确控制的多边形扩展，如单侧缓冲生成航路走廊 |
| `GeometryResult spatial_buffer_simple(geom, distance)` | 简化缓冲区 | 点/线/面外扩：雷达覆盖圈、警戒带生成 |
| `GeometryResult spatial_convex_hull(geom)` | 凸包 | 多目标外接范围、轨迹包络 |
| `GeometryResult spatial_concave_hull(geom, tolerance)` | 凹包 | 贴合散点实际分布的区域圈选（非凸） |
| `GeometryResult spatial_envelope(geom)` | 外接矩形框 | 快速范围检索、地图初始视野 |
| `GeometryResult spatial_centroid(geom)` | 质心 | 区域代表点、标签定位 |
| `GeometryResult spatial_delaunay_triangulation(geom, tolerance, only_edges)` | Delaunay 三角网 | 地形建模、散点连网 |
| `GeometryResult spatial_voronoi_diagram(geom, tolerance, only_edges)` | Voronoi 图（泰森多边形） | 站点服务范围划分、就近分配 |

## 6. overlay 叠加运算（6 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `GeometryResult spatial_intersection(geom1, geom2)` | 交集 | 航线与辖区的公共段、两覆盖区重叠部分 |
| `GeometryResult spatial_union(geom1, geom2)` | 并集 | 合并相邻行政区、多覆盖区合并 |
| `GeometryResult spatial_unary_union(geoms, count)` | 级联并集（多几何体） | 大批量图斑一次性合并（性能优于两两 union） |
| `GeometryResult spatial_difference(geom1, geom2)` | 差集 geom1-geom2 | 辖区挖除禁飞区 |
| `GeometryResult spatial_sym_difference(geom1, geom2)` | 对称差集 | 两期数据变化部分提取 |
| `GeometryResult spatial_overlay_op(geom1, geom2, op)` | OverlayNG 精确叠加 | 浮点边界抖动场景的稳健叠加 |

## 7. measurement 距离与量算（11 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `double spatial_distance_2d(geom1, geom2)` | 2D 最小距离 | 目标间平面间隔 |
| `double spatial_distance_3d(geom1, geom2)` | 3D 最小距离 | 含高度的三维间隔（需 Z 值几何） |
| `double spatial_hausdorff_distance(geom1, geom2)` | Hausdorff 距离 | 两条轨迹整体差异度量 |
| `double spatial_frechet_distance(geom1, geom2)` | Fréchet 距离 | 考虑走向顺序的轨迹相似度 |
| `DistanceResult spatial_nearest_points_2d(geom1, geom2)` | 2D 最近点对 | 预警点位输出 |
| `DistanceResult spatial_nearest_points_3d(geom1, geom2)` | 3D 最近点对 | 三维最近点定位 |
| `double spatial_length_2d(geom)` | 2D 长度 | 航线/管线平面长度 |
| `double spatial_length_3d(geom)` | 3D 长度 | 含爬升段的实际长度 |
| `double spatial_area_2d(geom)` | 面积 | 覆盖面积、地块面积统计 |
| `double spatial_perimeter_2d(geom)` | 周长 | 围栏周长 |

> 注意：单位与输入坐标系一致（经纬度下为度）；米制需先投影或自行换算（1 度纬度≈111.32km，见 signal_coverage 中 haversine 参考）。

## 8. processing 几何处理（7 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `GeometryResult spatial_simplify(geom, tolerance)` | 简化（Douglas-Peucker） | 边界抽稀降数据量、前端渲染提速 |
| `GeometryResult spatial_densify(geom, tolerance)` | 密化插点 | 长直线段插值后做逐点地形分析 |
| `GeometryResult spatial_boundary(geom)` | 提取边界 | 面转线 |
| `GeometryResult spatial_intersection_precise(geom1, geom2)` | 精确交集 | OverlayNG 精度优先的交集 |
| `GeometryResult spatial_triangulate(geom, only_edges)` | 多边形三角化 | 三维白模铺面 |
| `GeometryResult spatial_extract_unique_points(geom)` | 提取唯一顶点 | 去重后的顶点集 |
| `GeometryResult spatial_skeleton(geom, tolerance)` | 骨架线（Medial Axis） | 道路/河流中心线提取 |

## 9. transformation 仿射变换（7 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `AffineMatrix2D affine_translate_2d(dx, dy)` | 构造平移矩阵 | 目标位置平移推演 |
| `AffineMatrix2D affine_rotate_2d(angle, cx, cy)` | 构造旋转矩阵（绕 cx,cy） | 设备朝向旋转、扇区旋转 |
| `AffineMatrix2D affine_scale_2d(sx, sy, cx, cy)` | 构造缩放矩阵 | 图形缩放对齐 |
| `GeometryResult spatial_affine_transform_2d(geom, matrix)` | 应用仿射变换 | 组合矩阵一次变换整幅几何 |
| `CoordinateSequence* geometry_get_coordinates(geom)` | 取几何全部坐标 | 变换前取点、序列化 |
| `GeometryResult geometry_create_from_coordinates(cs, dim, type)` | 由坐标序列构建指定类型几何 | 变换后重建几何 |

## 10. validity 有效性检查与修复（8 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `int geometry_is_valid(geom)` | 有效性检查 | 外部数据入库前校验 |
| `char* geometry_validity_reason(geom)` | 无效原因描述 | 数据质检报告 |
| `GeometryResult geometry_make_valid(geom)` | 修复无效几何 | 自相交多边形自动修复后再参与叠加 |
| `GeometryResult geometry_normalize(geom)` | 规范化（环序/顶点序） | 数据标准化、相等比对前处理 |
| `int geometry_is_simple(geom)` | 无自交检查 | 线要素质检 |
| `int geometry_is_empty(geom)` | 空几何检查 | 计算结果防呆 |
| `int geometry_is_closed(geom)` | 线串闭合检查 | 环构造前校验 |
| `int geometry_is_ring(geom)` | 有效线环检查 | 多边形环合法性 |

## 11. query 几何查询（11 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `const char* geometry_type_name(geom)` | 类型名称（Point/Polygon...） | 日志、类型分发 |
| `int geometry_dimension(geom)` | 拓扑维度 | 图层类型统计 |
| `int geometry_coordinate_dimension(geom)` | 坐标维度（2/3/4） | 数据规格检查 |
| `int geometry_num_points(geom)` | 顶点数 | 数据量评估 |
| `int geometry_num_geometries(geom)` | 子几何数（集合） | Multi* 遍历前准备 |
| `const GEOSGeometry* geometry_get_geometry_n(geom, n)` | 取第 n 个子几何 | 逐子几何处理 |
| `int geometry_num_interior_rings(geom)` | 内环（洞）数量 | 带洞多边形处理 |
| `const GEOSGeometry* geometry_exterior_ring(geom)` | 外环 | 面转轮廓线 |
| `const GEOSGeometry* geometry_interior_ring_n(geom, n)` | 第 n 个内环 | 洞遍历 |
| `int geometry_get_srid(geom)` | 读取 SRID | 坐标系核查 |
| `void geometry_set_srid(geom, srid)` | 设置 SRID | 入库前标注坐标系 |

## 12. utilities 通用工具（5 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `void geometry_destroy(GEOSGeometry *geom)` | 销毁几何对象 | 所有 GEOSGeometry 的统一释放入口 |
| `GEOSGeometry* geometry_clone(geom)` | 克隆几何 | 结果保留 + 继续加工的副本 |
| `size_t geometry_wkb_size(geom, include_srid)` | 估算 WKB 字节数 | 传输缓冲区预分配 |
| `unsigned char* geometry_to_wkb(geom, include_srid, size_t *size)` | 序列化 WKB | 二进制落库/网络传输 |
| `void geos_free(void *ptr)` | 释放 GEOS 分配内存 | 释放 WKT/WKB 等返回指针 |

## 13. kml_geojson_conversion KML/GeoJSON 转换辅助（3 个函数，线程安全版）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `GEOSGeometry* createGEOSGeometry(GEOSContextHandle_t ctx, void *kmlGeom)` | 由 KML 几何结构创建 GEOS 几何 | 多线程服务中按上下文创建 |
| `int checkGEOSIntersection(ctx, geom1, geom2)` | 相交判断（线程安全版） | 服务端并发关系判断 |
| `void printGEOSIntersectionPoints(ctx, geom1, geom2)` | 输出相交点坐标 | 交点调试与可视化辅助 |

> 线程安全版使用调用方传入的 `GEOSContextHandle_t`（每线程一个），适合服务化并发场景；其余非 `_r` 接口依赖 `geos_init()` 的全局上下文，多线程环境请参考 doc/SERVICE_ARCHITECTURE.md 的并发改造建议。

---

# 模块二：signal_coverage.h 信号覆盖模拟

## 1. 数据结构

| 结构体 | 字段要点 | 用途 |
|---|---|---|
| `signal_source_t` | 经纬度/海拔/频率(MHz)/功率(dBm)/天线增益(dBi)/仰角/最小仰角 | 信号源（基站/电台）配置 |
| `terrain_config_t` | DEM 数组+宽高+分辨率+中心经纬度+地理变换参数 | 地形高程模型 |
| `coverage_result_t` | 最多 32 个高度层的覆盖多边形 + Shapefile 输出路径 | 覆盖计算结果 |
| `propagation_model_t` | 自由空间 / Okumura-Hata / COST-231 / SUI / 自定义 | 传播模型选择 |

## 2. DEM 地形加载（5 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `int load_dem_from_file(path, terrain)` | 按 GDAL 支持格式自动读取 DEM | 统一入口，不关心格式 |
| `int load_dem_from_tiff(path, terrain)` | 读取 GeoTIFF DEM | 标准地形数据（如 30m SRTM TIFF） |
| `int load_dem_from_hgt(path, terrain)` | 读取 SRTM HGT | SRTM 原始高程数据 |
| `int get_dem_elevation(terrain, lon, lat, *elev)` | 查询指定坐标高程 | 任意点位海拔查询 |
| `void free_terrain_config(terrain)` | 释放地形资源 | 配对释放 |

## 3. 传播模型与衰减（5 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `double path_loss_free_space(freq, dist)` | 自由空间路径损耗(dB) | 视距链路估算（无人机图传、卫通） |
| `double path_loss_okumura_hata(freq, dist, h_ant)` | Okumura-Hata 模型 | 150~1500MHz 宏蜂窝城区/郊区 |
| `double path_loss_cost231(freq, dist, h_ant)` | COST-231 模型 | 1500~2000MHz（4G 频段） |
| `double path_loss_sui(freq, dist, h_ant)` | SUI 模型 | WiMAX/固定无线接入 |
| `double calculate_terrain_attenuation(source, lon, lat, terrain)` | 地形遮挡衰减因子(0~1) | 山体遮挡链路判定 |

## 4. 覆盖计算与输出（5 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `double calculate_max_distance_by_elevation(elev, alt)` | 按仰角算最大覆盖距离 | 仰角约束下的几何覆盖半径 |
| `GEOSGeometry* create_coverage_polygon(lon, lat, radius, npts)` | 生成圆形覆盖多边形 | 简化覆盖圈绘制 |
| `int calculate_signal_coverage(source, terrain, model, max_dist, step, result)` | 完整覆盖计算（多层高度多边形） | 核心入口：设备选址/覆盖评估 |
| `int export_coverage_to_shapefile(result, path)` | 覆盖结果导出 Shapefile | GIS 平台加载展示、存档 |
| `void free_coverage_result(result)` | 释放覆盖结果 | 配对释放 |

**端到端流程**（sig_deploy 程序即此流程）：`load_dem_from_file()` → 填 `signal_source_t` → `calculate_signal_coverage()` → `export_coverage_to_shapefile()` → `free_coverage_result()` + `free_terrain_config()`。

---

# 模块三：spatial_tiff_integration.h 空间数据与 TIFF 整合

## 1. 数据结构

| 结构体/枚举 | 要点 | 用途 |
|---|---|---|
| `spatial_data_type_t` | SHP/KML/GEOJSON/OBJ白模/CityGML | 输入数据格式 |
| `tiff_config_t` | 路径/四至范围/宽高/波段/投影 | 影像底图配置 |
| `white_model_config_t` | OBJ 路径/纹理/基础高度/缩放 | 三维白模 |
| `integration_result_t` | 输出路径/要素数/耗时/状态 | 整合结果回执 |

## 2. 矢量读取（5 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `spatial_data_type_t detect_spatial_format(path)` | 按扩展名检测格式 | 上传数据自动分流 |
| `int read_shapefile_geometries(path, geoms, max)` | 读取 SHP 全部要素 | 辖区边界、图斑入库计算 |
| `int read_kml_geometries(path, geoms, max)` | 读取 KML 要素 | Google Earth 标绘导入 |
| `int read_geojson_geometries(path, geoms, max)` | 读取 GeoJSON 要素 | Web 前端数据导入 |
| `int read_whitemodel_geometries(cfg, geoms, max)` | 读取白模（OBJ）要素 | 三维模型 footprint 提取 |

## 3. TIFF 整合（6 个函数）

| 函数签名 | 说明 | 应用场景 |
|---|---|---|
| `int read_tiff_metadata(path, cfg)` | 读取影像元数据（范围/投影/尺寸） | 底图配准信息获取 |
| `int integrate_shp_with_tiff(shp, tiff, out, result)` | SHP 与影像叠加整合 | 边界叠加影像出图 |
| `int integrate_kml_with_tiff(kml, tiff, out, result)` | KML 与影像叠加 | 标绘叠加影像 |
| `int integrate_geojson_with_tiff(gj, tiff, out, result)` | GeoJSON 与影像叠加 | Web 数据叠加影像 |
| `int integrate_whitemodel_with_tiff(cfg, tiff, out, result)` | 白模与影像叠加 | 三维场景底图合成 |
| `int project_geometries_to_tiff(geoms, n, tiff, out)` | 几何投影到影像生成新图 | 矢量栅格化叠加渲染 |
| `int auto_integrate_spatial_with_tiff(data, tiff, out, result)` | 全自动整合（自动识别格式） | 一行代码完成端到端整合，服务接口首选入口 |

---

# 典型应用场景组合

1. **设备部署选址**（sig_deploy）：DEM 加载 → 覆盖计算 → Shapefile 导出，评估基站/电台可视覆盖。
2. **电子围栏告警**：`geometry_from_wkt` 加载围栏 → `spatial_within/intersects` 判定目标 → `spatial_distance_2d` 输出距离。
3. **辖区统计**：`read_shapefile_geometries` 读取边界 → `spatial_intersection` 裁剪 → `spatial_area_2d` 面积汇总。
4. **轨迹比对**：`spatial_hausdorff_distance` / `spatial_frechet_distance` 评估计划与实际航迹偏差。
5. **站点服务划分**：`spatial_voronoi_diagram` 生成泰森多边形，配合 `spatial_buffer_simple` 做服务半径约束。
6. **影像出图**：`auto_integrate_spatial_with_tiff` 一键把矢量数据叠加到 GeoTIFF 影像上输出成果图。
