/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#include <geos_c.h>
#include <stdarg.h>

/** GEOS版本兼容性检查 */
#define GEOS_VERSION_MAJOR_MIN 3
#define GEOS_VERSION_MINOR_MIN 8

/** 坐标维度枚举 */
typedef enum {
    DIM_2D = 2,     /**< 二维 XY */
    DIM_3D = 3,     /**< 三维 XYZ */
    DIM_4D = 4      /**< 四维 XYZM (M为测量值) */
} CoordinateDimension;

/**
 * @ingroup spatial_relations
 * @brief 空间关系类型枚举
 * @details 用于 spatial_relation_check() 函数的通用关系判断
 * @see spatial_relation_check()
 */
typedef enum {
    REL_INTERSECTS = 0,   /**< 相交：两几何体有公共点 */
    REL_DISJOINT,         /**< 相离：两几何体无公共点 */
    REL_TOUCHES,          /**< 触碰：边界相交但内部不相交 */
    REL_CROSSES,          /**< 穿越：维度交叉关系 */
    REL_WITHIN,           /**< 在内：geom1 完全在 geom2 内部 */
    REL_CONTAINS,           /**< 包含：geom1 完全包含 geom2 */
    REL_OVERLAPS,         /**< 重叠：同维度且交集同维度 */
    REL_EQUALS,           /**< 相等：拓扑结构完全相同 */
    REL_COVERS,           /**< 覆盖：包含或相等 */
    REL_COVERED_BY        /**< 被覆盖：被包含或相等 */
} SpatialRelation;

/**
 * @ingroup spatial_analysis
 * @brief 缓冲区端帽样式枚举
 * @details 控制缓冲区在线段端点处的形状
 * @see spatial_buffer()
 */
typedef enum {
    CAP_ROUND = 1,   /**< 圆形端帽(默认)，形成半圆端点 */
    CAP_FLAT = 2,    /**< 平端帽，与线段方向垂直 */
    CAP_SQUARE = 3   /**< 方形端帽，向外延伸距离宽度 */
} BufferCapStyle;

/**
 * @ingroup spatial_analysis
 * @brief 缓冲区连接样式枚举
 * @details 控制缓冲区在折线拐角处的连接方式
 * @see spatial_buffer()
 */
typedef enum {
    JOIN_ROUND = 1,  /**< 圆角连接(默认)，形成圆弧 */
    JOIN_MITRE = 2,  /**< 斜接连接，形成尖角 */
    JOIN_BEVEL = 3   /**< 斜切连接，形成平切角 */
} BufferJoinStyle;

/**
 * @ingroup coordinates
 * @brief 统一坐标序列结构体
 * @details 支持 2D/3D/4D 坐标的动态数组结构，所有坐标分量独立存储
 * 
 * @par 内存布局
 * - 2D: x[], y[] 有效，z=NULL, m=NULL
 * - 3D: x[], y[], z[] 有效，m=NULL  
 * - 4D: 所有数组均有效
 * 
 * @note 使用 coordinate_sequence_create() 创建，coordinate_sequence_free() 释放
 */
typedef struct {
    double *x;                  /**< X 坐标数组(经度/东向) */
    double *y;                  /**< Y 坐标数组(纬度/北向) */
    double *z;                  /**< Z 坐标数组(高程)，3D/4D 时非 NULL */
    double *m;                  /**< M 测量值数组(线性参考)，4D 时非 NULL */
    unsigned int size;          /**< 坐标点数量 */
    CoordinateDimension dim;    /**< 坐标维度标识 */
} CoordinateSequence;

/**
 * @ingroup utilities
 * @brief 几何处理结果结构体
 * @details 统一封装 GEOS 几何操作的结果，包含错误处理信息
 * 
 * @par 使用规范
 * @code
 *   GeometryResult res = geometry_create_point(...);
 *   if (res.error_code == 0) {
 *       // 成功使用 res.geom
 *       GEOSGeom_destroy(res.geom);
 *   } else {
 *       fprintf(stderr, "错误: %s\n", res.error_msg);
 *   }
 * @endcode
 */
typedef struct {
    GEOSGeometry *geom;         /**< 结果几何对象指针，失败时为 NULL */
    int error_code;             /**< 错误码：0 成功，非 0 失败 */
    char error_msg[256];        /**< 错误描述信息，错误时有效 */
} GeometryResult;

/**
 * @ingroup measurement
 * @brief 距离计算结果结构体
 * @details 包含距离值和最近点坐标信息，支持 2D/3D 空间
 */
typedef struct {
    double distance;            /**< 计算得到的距离值 */
    double x1, y1, z1;          /**< 第一个几何体最近点坐标 */
    double x2, y2, z2;          /**< 第二个几何体最近点坐标 */
    int error_code;             /**< 错误码：0 成功，非 0 失败 */
    char error_msg[256];        /**< 错误描述信息 */
} DistanceResult;

/**
 * @ingroup transformation
 * @brief 2D 仿射变换矩阵
 * @details 6 参数仿射变换矩阵，支持平移、旋转、缩放、错切
 * 
 * 数学表示：
 * @code
 *   [ x']   [ a  b  xoff ] [ x ]
 *   [ y'] = [ d  e  yoff ] [ y ]
 *   [ 1 ]   [ 0  0   1   ] [ 1 ]
 * @endcode
 * 
 * @note 矩阵参数顺序：[a, b, d, e, xoff, yoff]
 */
typedef struct {
    double m[6];    /**< 变换矩阵参数 [a, b, d, e, xoff, yoff] */
} AffineMatrix2D;

/**
 * @ingroup initialization
 * @brief 初始化 GEOS 库
 * @details 在使用任何 GEOS 函数前必须调用，设置错误处理回调和消息处理器
 * 
 * @return int 
 *   - 0：初始化成功
 *   - -1：初始化失败
 * 
 * @par 示例
 * @code
 *   if (geos_init() != 0) {
 *       fprintf(stderr, "GEOS 初始化失败\n");
 *       return EXIT_FAILURE;
 *   }
 *   // ... 使用 GEOS 函数 ...
 *   geos_cleanup();
 * @endcode
 * 
 * @see geos_cleanup()
 * @note 线程安全：非线程安全，建议在主线程调用一次
 */
int geos_init(void);

/**
 * @ingroup initialization
 * @brief 清理 GEOS 库资源
 * @details 释放 GEOS 全局资源，应在程序结束前调用
 * 
 * @par 注意
 * - 调用后不可再使用 GEOS 函数，除非重新初始化
 * - 确保所有 GEOSGeometry 对象已销毁
 * 
 * @see geos_init()
 */
void geos_cleanup(void);

/* ============================================================================
 * 坐标序列操作函数
 * @defgroup coordinates
 * ============================================================================*/

/**
 * @ingroup coordinates
 * @brief 创建坐标序列
 * @details 分配指定大小和维度的坐标序列内存
 * 
 * @param[in] size 坐标点数量，必须 > 0
 * @param[in] dim 坐标维度(DIM_2D/DIM_3D/DIM_4D)
 * 
 * @return CoordinateSequence* 
 *   - 成功：指向新分配坐标序列的指针
 *   - 失败：NULL(内存不足或参数无效)
 * 
 * @par 示例
 * @code
 *   // 创建 10 个点的 3D 坐标序列
 *   CoordinateSequence *cs = coordinate_sequence_create(10, DIM_3D);
 *   if (cs) {
 *       coordinate_sequence_set(cs, 0, 116.4, 39.9, 100.0, 0.0);
 *       // ...
 *       coordinate_sequence_free(cs);
 *   }
 * @endcode
 * 
 * @see coordinate_sequence_free(), coordinate_sequence_set()
 * @warning 必须使用 coordinate_sequence_free() 释放，不可直接 free()
 */
CoordinateSequence* coordinate_sequence_create(unsigned int size, 
                                               CoordinateDimension dim);

/**
 * @ingroup coordinates
 * @brief 释放坐标序列内存
 * @details 释放坐标序列及其所有内部数组内存
 * 
 * @param[in] cs 坐标序列指针，可为 NULL(安全操作)
 * 
 * @see coordinate_sequence_create()
 */
void coordinate_sequence_free(CoordinateSequence *cs);

/**
 * @ingroup coordinates
 * @brief 设置坐标点值
 * @details 设置指定索引位置的坐标值，Z 和 M 根据维度自动处理
 * 
 * @param[in,out] cs 坐标序列
 * @param[in] index 点索引(0-based)，必须 < cs->size
 * @param[in] x X 坐标值
 * @param[in] y Y 坐标值
 * @param[in] z Z 坐标值(3D/4D 时写入，否则忽略)
 * @param[in] m M 测量值(4D 时写入，否则忽略)
 * 
 * @return int 
 *   - 0：设置成功
 *   - -1：参数无效(空指针或索引越界)
 */
int coordinate_sequence_set(CoordinateSequence *cs, 
                            unsigned int index,
                            double x, 
                            double y, 
                            double z, 
                            double m);

/**
 * @ingroup coordinates
 * @brief 获取坐标点值
 * @details 获取指定索引位置的坐标值，输出参数可为 NULL 表示不需要该值
 * 
 * @param[in] cs 坐标序列
 * @param[in] index 点索引(0-based)
 * @param[out] x X 坐标输出指针，可为 NULL
 * @param[out] y Y 坐标输出指针，可为 NULL
 * @param[out] z Z 坐标输出指针，可为 NULL(2D 时写入 0)
 * @param[out] m M 测量值输出指针，可为 NULL(非 4D 时写入 0)
 * 
 * @return int 
 *   - 0：获取成功
 *   - -1：参数无效
 */
int coordinate_sequence_get(const CoordinateSequence *cs,
                            unsigned int index,
                            double *x, 
                            double *y, 
                            double *z, 
                            double *m);

/**
 * @ingroup coordinates
 * @brief 转换为 GEOS 坐标序列
 * @details 将自定义 CoordinateSequence 转换为 GEOSCoordSequence
 * 
 * @param[in] cs 源坐标序列
 * 
 * @return GEOSCoordSequence* 
 *   - 成功：GEOS 坐标序列(需 GEOSCoordSeq_destroy 释放)
 *   - 失败：NULL
 * 
 * @note 返回的 GEOSCoordSequence 需调用者使用 GEOSCoordSeq_destroy() 释放
 */
GEOSCoordSequence* to_geos_coordinate_sequence(const CoordinateSequence *cs);

/**
 * @ingroup coordinates
 * @brief 从 GEOS 坐标序列转换
 * @details 从 GEOSCoordSequence 提取数据到自定义 CoordinateSequence
 * 
 * @param[in] geos_cs GEOS 坐标序列
 * 
 * @return CoordinateSequence* 
 *   - 成功：新坐标序列(需 coordinate_sequence_free 释放)
 *   - 失败：NULL
 */
CoordinateSequence* from_geos_coordinate_sequence(const GEOSCoordSequence *geos_cs);

/* ============================================================================
 * 几何对象创建函数
 * @defgroup geometry_creation
 * ============================================================================*/

/**
 * @ingroup geometry_creation
 * @brief 创建点几何对象
 * @details 创建指定维度的点几何，Z/M 值在低维度时忽略
 * 
 * @param[in] x X 坐标
 * @param[in] y Y 坐标
 * @param[in] z Z 坐标(3D/4D 有效)
 * @param[in] m M 测量值(4D 有效)
 * @param[in] dim 目标维度
 * 
 * @return GeometryResult 结果结构体
 * @retval error_code 0 表示成功
 * @retval geom 成功时为有效 GEOSGeometry，需 geometry_destroy 释放
 * 
 * @par 示例
 * @code
 *   // 创建 4D 点(带高程和测量值)
 *   GeometryResult res = geometry_create_point(116.4074, 39.9042, 100.0, 10.5, DIM_4D);
 *   if (res.error_code == 0) {
 *       // 使用 res.geom ...
 *       geometry_destroy(res.geom);
 *   }
 * @endcode
 */
GeometryResult geometry_create_point(double x, 
                                     double y, 
                                     double z, 
                                     double m, 
                                     CoordinateDimension dim);

/**
 * @ingroup geometry_creation
 * @brief 创建线串几何对象
 * @details 从坐标序列创建 LineString，至少需要 2 个点
 * 
 * @param[in] coords 坐标序列，size >= 2
 * 
 * @return GeometryResult 结果结构体
 * @retval error_code -1 表示点数量不足或内存错误
 */
GeometryResult geometry_create_linestring(const CoordinateSequence *coords);

/**
 * @ingroup geometry_creation
 * @brief 创建线性环几何对象
 * @details 创建闭合的线性环，首末点应相同或将被自动闭合，至少需要 4 个点
 * 
 * @param[in] coords 坐标序列，size >= 4，建议首末点相同
 * 
 * @return GeometryResult 结果结构体
 * @note 线性环是 Polygon 的组成部分，通常不单独使用
 */
GeometryResult geometry_create_linearring(const CoordinateSequence *coords);

/**
 * @ingroup geometry_creation
 * @brief 创建多边形几何对象
 * @details 创建带可选孔洞的多边形
 * 
 * @param[in] exterior 外环坐标序列，必须闭合
 * @param[in] holes 内环数组指针，可为 NULL 表示无孔洞
 * @param[in] num_holes 内环数量，holes 为 NULL 时应为 0
 * 
 * @return GeometryResult 结果结构体
 * @warning 内环必须完全在外环内部，且互不重叠
 */
GeometryResult geometry_create_polygon(const CoordinateSequence *exterior,
                                       CoordinateSequence **holes,
                                       unsigned int num_holes);

/**
 * @ingroup geometry_creation
 * @brief 从 WKT 字符串创建几何对象
 * @details 解析 Well-Known Text 格式创建几何对象
 * 
 * @param[in] wkt WKT 格式字符串，如 "POINT(1 2)" 或 "POLYGON((0 0,1 0,1 1,0 1,0 0))"
 * @param[in] dim 期望的最小维度(实际维度不足时报错)
 * 
 * @return GeometryResult 结果结构体
 * @retval error_code -1 表示解析失败或维度不匹配
 * 
 * @par 支持的 WKT 类型
 * - POINT, LINESTRING, POLYGON
 * - MULTIPOINT, MULTILINESTRING, MULTIPOLYGON
 * - GEOMETRYCOLLECTION
 * - 带 Z/M：POINT Z, POINT M, POINT ZM
 */
GeometryResult geometry_from_wkt(const char *wkt, CoordinateDimension dim);

/**
 * @ingroup geometry_creation
 * @brief 导出几何对象为 WKT 字符串
 * @details 将几何对象序列化为 WKT 格式
 * 
 * @param[in] geom 几何对象
 * @param[in] dim 输出维度(控制 Z/M 输出)
 * @param[in] precision 坐标精度(小数位数)
 * 
 * @return char* 
 *   - 成功：WKT 字符串(需 geos_free() 释放)
 *   - 失败：NULL
 * 
 * @note 返回的字符串必须使用 geos_free() 释放，不可使用 free()
 */
char* geometry_to_wkt(const GEOSGeometry *geom, 
                      CoordinateDimension dim, 
                      int precision);

/**
 * @ingroup geometry_creation
 * @brief 从 WKB 字节数组创建几何对象
 * @details 解析 Well-Known Binary 格式创建几何对象，支持 2D/3D/4D
 * 
 * @param[in] wkb WKB 字节数组
 * @param[in] size 数组大小(字节)
 * 
 * @return GeometryResult 结果结构体
 * @note 支持 EWKB(扩展 WKB，含 SRID)和 ISO WKB 标准
 */
GeometryResult geometry_from_wkb(const unsigned char *wkb, size_t size);

/* ============================================================================
 * 空间关系判断函数
 * @defgroup spatial_relations
 * ============================================================================*/

/**
 * @ingroup spatial_relations
 * @brief 判断两几何对象是否相交
 * @details 检查是否存在任何公共点(包括边界和内部)
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return int 
 *   - 1：相交(有公共点)
 *   - 0：不相交
 *   - -1：错误(空指针等)
 */
int spatial_intersects(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 判断两几何对象是否相离
 * @details Disjoint 是 Intersects 的逻辑非
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return int 1-相离, 0-不相离, -1-错误
 */
int spatial_disjoint(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 判断 geom1 是否触碰 geom2
 * @details 边界相交但内部不相交，适用于线-线、线-面、面-面关系
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return int 1-触碰, 0-不触碰, -1-错误
 */
int spatial_touches(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 判断 geom1 是否穿越 geom2
 * @details 维度交叉关系，通常用于线-面或线-线关系
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return int 1-穿越, 0-不穿越, -1-错误
 */
int spatial_crosses(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 判断 geom1 是否在 geom2 内部
 * @details geom1 完全位于 geom2 内部，边界不接触
 * 
 * @param[in] geom1 第一个几何对象(被包含方)
 * @param[in] geom2 第二个几何对象(容器)
 * 
 * @return int 1-在内, 0-不在内, -1-错误
 */
int spatial_within(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 判断 geom1 是否包含 geom2
 * @details geom1 完全包含 geom2，是 Within 的逆关系
 * 
 * @param[in] geom1 第一个几何对象(容器)
 * @param[in] geom2 第二个几何对象(被包含方)
 * 
 * @return int 1-包含, 0-不包含, -1-错误
 */
int spatial_contains(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 判断两几何对象是否重叠
 * @details 同维度几何体，交集与两几何体同维度，且互不包含
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return int 1-重叠, 0-不重叠, -1-错误
 */
int spatial_overlaps(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 判断两几何对象是否相等(拓扑相等)
 * @details 拓扑结构相同，坐标可不同但空间位置一致
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return int 1-相等, 0-不相等, -1-错误
 */
int spatial_equals(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 判断 geom1 是否覆盖 geom2
 * @details 包含或相等关系，边界可接触
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return int 1-覆盖, 0-不覆盖, -1-错误
 */
int spatial_covers(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 判断 geom1 是否被 geom2 覆盖
 * @details CoveredBy 是 Covers 的逆关系
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return int 1-被覆盖, 0-不被覆盖, -1-错误
 */
int spatial_covered_by(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief 通用空间关系判断函数
 * @details 通过枚举参数统一调用各种空间关系判断
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * @param[in] relation 空间关系类型枚举
 * 
 * @return int 1-满足关系, 0-不满足, -1-错误
 * 
 * @par 示例
 * @code
 *   int result = spatial_relation_check(geom1, geom2, REL_INTERSECTS);
 *   // 等价于 spatial_intersects(geom1, geom2)
 * @endcode
 */
int spatial_relation_check(const GEOSGeometry *geom1, 
                          const GEOSGeometry *geom2, 
                          SpatialRelation relation);

/**
 * @ingroup spatial_relations
 * @brief 计算 DE-9IM 关系矩阵
 * @details 生成 Dimensionally Extended 9-Intersection Model 矩阵字符串
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return char* 
 *   - 成功：9 字符矩阵字符串(如 "FF2F11212")，需 geos_free() 释放
 *   - 失败：NULL
 * 
 * @par DE-9IM 矩阵含义
 * - F(0): 空集
 * - 0: 零维交集(点)
 * - 1: 一维交集(线)
 * - 2: 二维交集(面)
 * - T: 非空交集(任意维度)
 * - *: 任意值
 */
char* spatial_relate(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup spatial_relations
 * @brief DE-9IM 模式匹配
 * @details 根据指定模式匹配空间关系
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * @param[in] pattern DE-9IM 模式字符串，如 "T*F**FFF*"(Within 模式)
 * 
 * @return int 1-匹配, 0-不匹配, -1-错误
 */
int spatial_relate_pattern(const GEOSGeometry *geom1, 
                          const GEOSGeometry *geom2, 
                          const char *pattern);

/* ============================================================================
 * 空间分析函数
 * @defgroup spatial_analysis
 * ============================================================================*/

/**
 * @ingroup spatial_analysis
 * @brief 创建缓冲区(高级)
 * @details 创建可定制样式的缓冲区多边形
 * 
 * @param[in] geom 输入几何对象
 * @param[in] distance 缓冲距离(负值表示内缓冲收缩)
 * @param[in] quad_segs 四分之一圆弧的线段数(默认 8，越大越圆滑)
 * @param[in] cap_style 端帽样式(CAP_ROUND/CAP_FLAT/CAP_SQUARE)
 * @param[in] join_style 连接样式(JOIN_ROUND/JOIN_MITRE/JOIN_BEVEL)
 * @param[in] mitre_limit 斜接限制(仅 JOIN_MITRE 有效，默认 5.0)
 * 
 * @return GeometryResult 包含缓冲区多边形
 * 
 * @par 示例
 * @code
 *   // 创建圆角缓冲区，平滑度 16 段
 *   GeometryResult buf = spatial_buffer(geom, 10.0, 16, CAP_ROUND, JOIN_ROUND, 5.0);
 * @endcode
 */
GeometryResult spatial_buffer(const GEOSGeometry *geom,
                              double distance,
                              int quad_segs,
                              BufferCapStyle cap_style,
                              BufferJoinStyle join_style,
                              double mitre_limit);

/**
 * @ingroup spatial_analysis
 * @brief 创建简化缓冲区
 * @details 使用默认参数快速创建缓冲区
 * 
 * @param[in] geom 输入几何对象
 * @param[in] distance 缓冲距离
 * 
 * @return GeometryResult 包含缓冲区多边形
 * @note 性能优先，样式为默认圆角
 */
GeometryResult spatial_buffer_simple(const GEOSGeometry *geom, double distance);

/**
 * @ingroup spatial_analysis
 * @brief 计算凸包(Convex Hull)
 * @details 计算包含几何对象所有点的最小凸多边形
 * 
 * @param[in] geom 输入几何对象
 * 
 * @return GeometryResult 包含凸包多边形
 * @note 对于点集，结果为凸多边形；对于线/面，可能为线或面
 */
GeometryResult spatial_convex_hull(const GEOSGeometry *geom);

/**
 * @ingroup spatial_analysis
 * @brief 计算凹包(Concave Hull)
 * @details 创建更贴近原始形状的凹多边形
 * 
 * @param[in] geom 输入几何对象
 * @param[in] ratio 凹度比率 0.0-1.0(0.0 最凹，1.0 为凸包)
 * @param[in] allow_holes 是否允许结果包含孔洞(1-允许, 0-不允许)
 * 
 * @return GeometryResult 包含凹包多边形
 * @note 需要 GEOS 3.11+，低版本可能不支持
 */
GeometryResult spatial_concave_hull(const GEOSGeometry *geom, 
                                    double ratio, 
                                    int allow_holes);

/**
 * @ingroup spatial_analysis
 * @brief 计算边界框(Envelope)
 * @details 计算几何对象的最小轴对齐矩形(MBR)
 * 
 * @param[in] geom 输入几何对象
 * 
 * @return GeometryResult 包含边界框多边形(总是 2D)
 */
GeometryResult spatial_envelope(const GEOSGeometry *geom);

/**
 * @ingroup spatial_analysis
 * @brief 计算质心
 * @details 计算几何对象的质量中心点
 * 
 * @param[in] geom 输入几何对象
 * 
 * @return GeometryResult 包含质心点(总是 2D，位于几何内部或线上)
 */
GeometryResult spatial_centroid(const GEOSGeometry *geom);

/**
 * @ingroup spatial_analysis
 * @brief Delaunay 三角网
 * @details 对输入点集进行 Delaunay 三角化
 * 
 * @param[in] geom 输入几何(多点或多线)
 * @param[in] tolerance 容差值(0.0 表示精确)
 * @param[in] only_edges 1-只返回边线集合, 0-返回三角形多边形
 * 
 * @return GeometryResult 包含三角网结果
 */
GeometryResult spatial_delaunay_triangulation(const GEOSGeometry *geom,
                                              double tolerance,
                                              int only_edges);

/**
 * @ingroup spatial_analysis
 * @brief Voronoi 图(泰森多边形)
 * @details 根据输入点集生成 Voronoi 多边形
 * 
 * @param[in] geom 输入点集
 * @param[in] tolerance 容差值
 * @param[in] only_edges 1-只返回边线, 0-返回多边形
 * @param[in] extent 裁剪范围(可为 NULL，表示自动计算)
 * 
 * @return GeometryResult 包含 Voronoi 图结果
 */
GeometryResult spatial_voronoi_diagram(const GEOSGeometry *geom,
                                       double tolerance,
                                       int only_edges,
                                       const GEOSGeometry *extent);

/* ============================================================================
 * 叠加分析函数
 * @defgroup overlay
 * ============================================================================*/

/**
 * @ingroup overlay
 * @brief 计算交集
 * @details 计算两个几何对象的公共部分(Intersection)
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return GeometryResult 包含交集几何对象(可能为空几何)
 */
GeometryResult spatial_intersection(const GEOSGeometry *geom1, 
                                    const GEOSGeometry *geom2);

/**
 * @ingroup overlay
 * @brief 计算并集
 * @details 计算两个几何对象的合并结果(Union)
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return GeometryResult 包含并集几何对象
 */
GeometryResult spatial_union(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup overlay
 * @brief 级联并集(多几何体)
 * @details 对多个几何对象进行合并，优化性能
 * 
 * @param[in] geoms 几何对象指针数组
 * @param[in] count 几何对象数量
 * 
 * @return GeometryResult 包含合并后的几何对象
 * @note 适用于大量几何体的批量合并，比循环调用 spatial_union 更高效
 */
GeometryResult spatial_unary_union(const GEOSGeometry **geoms, 
                                   unsigned int count);

/**
 * @ingroup overlay
 * @brief 计算差集
 * @details 计算 geom1 减去 geom2 的部分(Difference)
 * 
 * @param[in] geom1 被减几何对象
 * @param[in] geom2 减去的几何对象
 * 
 * @return GeometryResult 包含差集几何对象
 */
GeometryResult spatial_difference(const GEOSGeometry *geom1, 
                                  const GEOSGeometry *geom2);

/**
 * @ingroup overlay
 * @brief 计算对称差集
 * @details 计算两几何对象非公共部分(Symmetric Difference，异或)
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return GeometryResult 包含对称差集几何对象
 * @note 等价于 (geom1 - geom2) ∪ (geom2 - geom1)
 */
GeometryResult spatial_sym_difference(const GEOSGeometry *geom1, 
                                      const GEOSGeometry *geom2);

/**
 * @ingroup overlay
 * @brief 精确叠加分析(OverlayNG)
 * @details 使用容差进行稳健的叠加分析，处理浮点精度问题
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * @param[in] operation 操作类型字符串："INTERSECTION"/"UNION"/"DIFFERENCE"/"SYM_DIFFERENCE"
 * @param[in] tolerance 容差值(如 1e-9)
 * 
 * @return GeometryResult 包含结果几何对象
 * @note 需要 GEOS 3.9+，推荐用于关键业务计算
 */
GeometryResult spatial_overlay_op(const GEOSGeometry *geom1,
                                  const GEOSGeometry *geom2,
                                  const char *operation,
                                  double tolerance);

/* ============================================================================
 * 距离与测量函数
 * @defgroup measurement
 * ============================================================================*/

/**
 * @ingroup measurement
 * @brief 计算 2D 最小距离
 * @details 计算两几何对象在二维平面的最短距离
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return double 
 *   - >= 0：距离值
 *   - -1.0：错误
 */
double spatial_distance_2d(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup measurement
 * @brief 计算 3D 最小距离
 * @details 计算两几何对象在三维空间的最短距离(考虑 Z 值)
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return double 距离值或 -1.0(错误)
 * @note 如果几何对象无 Z 值，Z 视为 0
 */
double spatial_distance_3d(const GEOSGeometry *geom1, const GEOSGeometry *geom2);

/**
 * @ingroup measurement
 * @brief 计算 Hausdorff 距离
 * @details 衡量两几何对象的相似度，对 outliers 敏感
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * @param[in] densify_frac 密化分数 0.0-1.0(0.0 表示不密化)
 * 
 * @return double Hausdorff 距离或 -1.0(错误)
 * @note 常用于几何匹配和相似度评估
 */
double spatial_hausdorff_distance(const GEOSGeometry *geom1,
                                    const GEOSGeometry *geom2,
                                    double densify_frac);

/**
 * @ingroup measurement
 * @brief 计算 Frechet 距离
 * @details 考虑几何形状的连续性差异，常用于曲线比较
 * 
 * @param[in] geom1 第一个几何对象(通常线串)
 * @param[in] geom2 第二个几何对象(通常线串)
 * @param[in] densify_frac 密化分数
 * 
 * @return double Frechet 距离或 -1.0(错误)
 * @note 计算复杂度较高，建议先简化几何
 */
double spatial_frechet_distance(const GEOSGeometry *geom1,
                                const GEOSGeometry *geom2,
                                double densify_frac);

/**
 * @ingroup measurement
 * @brief 计算最近点(2D)
 * @details 找到两几何对象间距离最近的点对
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return DistanceResult 包含距离和最近点坐标
 * @retval z1, z2 在 2D 模式下为 0
 */
DistanceResult spatial_nearest_points_2d(const GEOSGeometry *geom1,
                                         const GEOSGeometry *geom2);

/**
 * @ingroup measurement
 * @brief 计算最近点(3D)
 * @details 在三维空间中找到最近点对
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return DistanceResult 包含 3D 距离和坐标
 * @note 如果输入为 2D 几何，Z 值视为 0
 */
DistanceResult spatial_nearest_points_3d(const GEOSGeometry *geom1,
                                         const GEOSGeometry *geom2);

/**
 * @ingroup utilities
 * @brief 几何对象转 hex WKB 字符串
 *
 * @param[in] geom 几何对象
 *
 * @return char* 大写十六进制 WKB（NUL 结尾，调用者 geos_free 释放），失败返回 NULL
 */
char* spatial_to_wkb_hex(const GEOSGeometry *geom);

/**
 * @ingroup measurement
 * @brief 计算 2D 长度
 * @details 计算线或多线几何的二维长度
 * 
 * @param[in] geom 几何对象
 * 
 * @return double 长度值或 -1.0(错误/非线类型)
 */
double spatial_length_2d(const GEOSGeometry *geom);

/**
 * @ingroup measurement
 * @brief 计算 3D 长度
 * @details 计算线或多线几何的三维长度(考虑 Z 值)
 * 
 * @param[in] geom 几何对象
 * 
 * @return double 3D 长度或 -1.0(错误)
 */
double spatial_length_3d(const GEOSGeometry *geom);

/**
 * @ingroup measurement
 * @brief 计算 2D 面积
 * @details 计算面或多面几何的二维投影面积
 * 
 * @param[in] geom 几何对象
 * 
 * @return double 面积值或 -1.0(错误/非面类型)
 */
double spatial_area_2d(const GEOSGeometry *geom);

/**
 * @ingroup measurement
 * @brief 计算 2D 周长
 * @details 计算面几何的边界长度
 * 
 * @param[in] geom 几何对象
 * 
 * @return double 周长值或 -1.0(错误)
 */
double spatial_perimeter_2d(const GEOSGeometry *geom);

/* ============================================================================
 * 几何处理函数
 * @defgroup processing
 * ============================================================================*/

/**
 * @ingroup processing
 * @brief 简化几何对象
 * @details 使用 Douglas-Peucker 算法减少节点数
 * 
 * @param[in] geom 输入几何对象
 * @param[in] tolerance 简化容差(距离阈值)，越大简化越激进
 * @param[in] preserve_topology 1-保持拓扑(防止自交), 0-快速简化(可能自交)
 * 
 * @return GeometryResult 包含简化后的几何对象
 * 
 * @par 建议容差
 * - 高精度：0.1-1.0 米
 * - 中精度：1.0-10.0 米  
 * - 低精度/预览：> 10.0 米
 */
GeometryResult spatial_simplify(const GEOSGeometry *geom,
                                double tolerance,
                                int preserve_topology);

/**
 * @ingroup processing
 * @brief 密化几何对象
 * @details 在边上插入额外节点，使线段长度不超过指定阈值
 * 
 * @param[in] geom 输入几何对象
 * @param[in] tolerance 最大线段长度阈值
 * 
 * @return GeometryResult 包含密化后的几何对象
 * @note 常用于缓冲区前的预处理，确保曲线平滑
 */
GeometryResult spatial_densify(const GEOSGeometry *geom, double tolerance);

/**
 * @ingroup processing
 * @brief 提取边界
 * @details 提取几何对象的边界线(点→空, 线→多点, 面→线环)
 * 
 * @param[in] geom 输入几何对象
 * 
 * @return GeometryResult 包含边界几何对象
 */
GeometryResult spatial_boundary(const GEOSGeometry *geom);

/**
 * @ingroup processing
 * @brief 精确交集计算
 * @details 使用精确算术进行交集计算，避免浮点误差
 * 
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return GeometryResult 包含精确交集结果
 * @note 性能较慢，仅对精度要求极高时使用
 */
GeometryResult spatial_intersection_precise(const GEOSGeometry *geom1,
                                          const GEOSGeometry *geom2);

/**
 * @ingroup processing
 * @brief 多边形三角化
 * @details 将多边形分割为三角形集合
 * 
 * @param[in] geom 输入多边形
 * @param[in] only_edges 1-返回边线, 0-返回三角形面
 * 
 * @return GeometryResult 包含三角化结果
 */
GeometryResult spatial_triangulate(const GEOSGeometry *geom, int only_edges);

/**
 * @ingroup processing
 * @brief 提取唯一顶点
 * @details 提取几何对象所有不重复的顶点为多点几何
 * 
 * @param[in] geom 输入几何对象
 * 
 * @return GeometryResult 包含多点几何对象
 */
GeometryResult spatial_extract_unique_points(const GEOSGeometry *geom);

/**
 * @ingroup processing
 * @brief 计算骨架线(Medial Axis)
 * @details 计算多边形的骨架线/中轴线，可用于中心线提取
 *
 * @param[in] geom 输入多边形
 * @param[in] tolerance 容差值（>0 时同时作为悬挂短枝剪枝阈值；0 用内置默认：
 *            输入面包围盒对角线的 2%）
 *
 * @return GeometryResult 包含骨架线结果
 * @note Voronoi 图近似 + 剪枝平滑：去除悬挂短枝并合并共线段后输出，
 *       不保证严格中轴（复杂多分支面可能仍有残留分支）
 */
GeometryResult spatial_skeleton(const GEOSGeometry *geom, double tolerance);

/* ============================================================================
 * 仿射变换函数
 * @defgroup transformation
 * ============================================================================*/

/**
 * @ingroup transformation
 * @brief 创建 2D 平移变换矩阵
 * 
 * @param[in] dx X 方向平移量
 * @param[in] dy Y 方向平移量
 * 
 * @return AffineMatrix2D 变换矩阵
 * 
 * @par 矩阵形式
 * @code
 *   [ 1  0  dx ]
 *   [ 0  1  dy ]
 *   [ 0  0  1  ]
 * @endcode
 */
AffineMatrix2D affine_translate_2d(double dx, double dy);

/**
 * @ingroup transformation
 * @brief 创建 2D 旋转变换矩阵
 * 
 * @param[in] angle 旋转角度(弧度，逆时针为正)
 * @param[in] cx 旋转中心 X 坐标
 * @param[in] cy 旋转中心 Y 坐标
 * 
 * @return AffineMatrix2D 变换矩阵
 * 
 * @par 示例
 * @code
 *   // 绕原点旋转 90 度
 *   AffineMatrix2D rot = affine_rotate_2d(M_PI/2, 0, 0);
 * @endcode
 */
AffineMatrix2D affine_rotate_2d(double angle, double cx, double cy);

/**
 * @ingroup transformation
 * @brief 创建 2D 缩放变换矩阵
 * 
 * @param[in] sx X 方向缩放因子(1.0=原始, >1 放大, <1 缩小, 负值镜像)
 * @param[in] sy Y 方向缩放因子
 * @param[in] cx 缩放中心 X 坐标
 * @param[in] cy 缩放中心 Y 坐标
 * 
 * @return AffineMatrix2D 变换矩阵
 */
AffineMatrix2D affine_scale_2d(double sx, double sy, double cx, double cy);

/**
 * @ingroup transformation
 * @brief 应用 2D 仿射变换
 * @details 对几何对象应用仿射变换矩阵
 * 
 * @param[in] geom 输入几何对象
 * @param[in] mat 变换矩阵
 * 
 * @return GeometryResult 包含变换后的几何对象
 * @note Z 和 M 值保持不变(仅变换 X,Y)
 */
GeometryResult spatial_affine_transform_2d(const GEOSGeometry *geom,
                                          const AffineMatrix2D *mat);

/**
 * @ingroup transformation
 * @brief 获取几何坐标序列
 * @details 提取几何对象的坐标到自定义结构
 * 
 * @param[in] geom 输入几何对象
 * 
 * @return CoordinateSequence* 
 *   - 成功：坐标序列(需 coordinate_sequence_free 释放)
 *   - 失败：NULL
 * @note 当前仅支持简单几何(点、线)，复杂几何返回 NULL
 */
CoordinateSequence* geometry_get_coordinates(const GEOSGeometry *geom);

/**
 * @ingroup transformation
 * @brief 从坐标序列创建几何
 * @details 根据坐标序列和类型创建几何对象
 * 
 * @param[in] cs 坐标序列
 * @param[in] type GEOS 类型 ID(GEOS_POINT/GEOS_LINESTRING/GEOS_LINEARRING)
 * 
 * @return GeometryResult 包含创建的几何对象
 */
GeometryResult geometry_create_from_coordinates(const CoordinateSequence *cs,
                                               int type);

/* ============================================================================
 * 有效性检查函数
 * @defgroup validity
 * ============================================================================*/

/**
 * @ingroup validity
 * @brief 检查几何有效性
 * @details 验证几何对象是否符合 OGC Simple Features 规范
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 
 *   - 1：有效
 *   - 0：无效(如自交多边形)
 *   - -1：错误(空指针)
 * 
 * @par 常见无效原因
 * - 多边形自交(蝴蝶结)
 * - 环未闭合
 * - 内环超出外环
 * - 重复节点
 */
int geometry_is_valid(const GEOSGeometry *geom);

/**
 * @ingroup validity
 * @brief 获取无效原因
 * @details 返回几何无效的具体原因描述
 * 
 * @param[in] geom 几何对象
 * 
 * @return char* 
 *   - 有效或错误：NULL
 *   - 无效：原因字符串(需 geos_free 释放)
 * 
 * @par 示例输出
 * - "Self-intersection at or near point (1 1)"
 * - "Ring Self-intersection"
 */
char* geometry_validity_reason(const GEOSGeometry *geom);

/**
 * @ingroup validity
 * @brief 修复无效几何
 * @details 尝试将无效几何修复为有效几何(可能改变拓扑)
 * 
 * @param[in] geom 输入几何对象
 * 
 * @return GeometryResult 包含修复后的几何对象
 * @note 修复策略：节点捕捉、自交处理、多边形拆分等
 */
GeometryResult geometry_make_valid(const GEOSGeometry *geom);

/**
 * @ingroup validity
 * @brief 规范化几何
 * @details 去除重复点、调整环方向等，使几何符合规范
 * 
 * @param[in] geom 输入几何对象
 * 
 * @return GeometryResult 包含规范化后的几何对象
 */
GeometryResult geometry_normalize(const GEOSGeometry *geom);

/**
 * @ingroup validity
 * @brief 检查是否简单(无自交)
 * @details 检查线串是否存在自相交
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 1-简单, 0-不简单(自交), -1-错误
 */
int geometry_is_simple(const GEOSGeometry *geom);

/**
 * @ingroup validity
 * @brief 检查是否为空几何
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 1-空, 0-非空, -1-错误
 */
int geometry_is_empty(const GEOSGeometry *geom);

/**
 * @ingroup validity
 * @brief 检查线串是否闭合
 * @details 检查线串首末点是否重合
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 1-闭合, 0-不闭合, -1-错误或非线类型
 */
int geometry_is_closed(const GEOSGeometry *geom);

/**
 * @ingroup validity
 * @brief 检查是否为有效线环
 * @details 检查线串是否闭合且简单
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 1-是有效线环, 0-不是, -1-错误
 */
int geometry_is_ring(const GEOSGeometry *geom);

/* ============================================================================
 * 几何信息查询函数
 * @defgroup query
 * ============================================================================*/

/**
 * @ingroup query
 * @brief 获取几何类型名称
 * 
 * @param[in] geom 几何对象
 * 
 * @return const char* 类型名称(如 "Point", "LineString", "Polygon")
 * @note 返回静态字符串，不可释放
 */
const char* geometry_type_name(const GEOSGeometry *geom);

/**
 * @ingroup query
 * @brief 获取几何维度
 * @details 返回几何的拓扑维度(点=0, 线=1, 面=2)
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 维度值(0,1,2)，错误返回 -1
 */
int geometry_dimension(const GEOSGeometry *geom);

/**
 * @ingroup query
 * @brief 获取坐标维度
 * @details 返回坐标值的维度数(2,3,4)
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 坐标维度(2/3/4)，错误返回 -1
 */
int geometry_coordinate_dimension(const GEOSGeometry *geom);

/**
 * @ingroup query
 * @brief 获取坐标点数量
 * @details 返回几何对象所有部分的坐标点总数
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 点数，错误返回 -1
 */
int geometry_num_points(const GEOSGeometry *geom);

/**
 * @ingroup query
 * @brief 获取子几何数量
 * @details 对于集合类型(Multi*, GeometryCollection)返回子几何数
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 子几何数量，单几何返回 1，错误返回 -1
 */
int geometry_num_geometries(const GEOSGeometry *geom);

/**
 * @ingroup query
 * @brief 获取第 n 个子几何
 * @details 从几何集合中提取指定索引的子几何
 * 
 * @param[in] geom 几何集合
 * @param[in] n 索引(0-based)
 * 
 * @return const GEOSGeometry* 
 *   - 成功：子几何指针(属于原几何，不可释放)
 *   - 失败：NULL
 */
const GEOSGeometry* geometry_get_geometry_n(const GEOSGeometry *geom, int n);

/**
 * @ingroup query
 * @brief 获取多边形内环数量
 * 
 * @param[in] geom 多边形几何
 * 
 * @return int 内环数量(0 表示无孔洞)，错误返回 -1
 */
int geometry_num_interior_rings(const GEOSGeometry *geom);

/**
 * @ingroup query
 * @brief 获取多边形外环
 * 
 * @param[in] geom 多边形几何
 * 
 * @return const GEOSGeometry* 外环线串(属于原几何，不可释放)，失败返回 NULL
 */
const GEOSGeometry* geometry_exterior_ring(const GEOSGeometry *geom);

/**
 * @ingroup query
 * @brief 获取第 n 个内环
 * 
 * @param[in] geom 多边形几何
 * @param[in] n 索引(0-based)
 * 
 * @return const GEOSGeometry* 内环线串(属于原几何，不可释放)，失败返回 NULL
 */
const GEOSGeometry* geometry_interior_ring_n(const GEOSGeometry *geom, int n);

/**
 * @ingroup query
 * @brief 获取 SRID(空间参考标识符)
 * @details 返回几何关联的坐标系 EPSG 代码
 * 
 * @param[in] geom 几何对象
 * 
 * @return int 
 *   - >0：SRID 值(如 4326 表示 WGS84)
 *   - 0：未设置 SRID
 *   - -1：错误
 */
int geometry_get_srid(const GEOSGeometry *geom);

/**
 * @ingroup query
 * @brief 设置 SRID
 * @details 为几何对象关联空间参考系统
 * 
 * @param[in,out] geom 几何对象
 * @param[in] srid EPSG 代码(如 4326, 3857)
 */
void geometry_set_srid(GEOSGeometry *geom, int srid);

/* ============================================================================
 * 实用工具函数
 * @defgroup utilities
 * ============================================================================*/

/**
 * @ingroup utilities
 * @brief 销毁几何对象
 * @details 安全释放 GEOSGeometry 内存
 * 
 * @param[in] geom 几何对象指针，可为 NULL
 */
void geometry_destroy(GEOSGeometry *geom);

/**
 * @ingroup utilities
 * @brief 克隆几何对象
 * @details 创建几何对象的深拷贝
 * 
 * @param[in] geom 源几何对象
 * 
 * @return GEOSGeometry* 克隆的几何对象(需 geometry_destroy 释放)，失败返回 NULL
 */
GEOSGeometry* geometry_clone(const GEOSGeometry *geom);

/**
 * @ingroup utilities
 * @brief 估算 WKB 大小
 * @details 计算几何对象序列化为 WKB 后的字节数
 * 
 * @param[in] geom 几何对象
 * @param[in] include_srid 是否包含 SRID 头(1-包含, 0-不包含)
 * 
 * @return size_t WKB 大小(字节)，错误返回 0
 */
size_t geometry_wkb_size(const GEOSGeometry *geom, int include_srid);

/**
 * @ingroup utilities
 * @brief 序列化为 WKB
 * @details 将几何对象转换为 WKB 字节数组
 * 
 * @param[in] geom 几何对象
 * @param[out] size 输出字节数
 * @param[in] include_srid 是否包含 SRID
 * 
 * @return unsigned char* 
 *   - 成功：WKB 字节数组(需 geos_free 释放)
 *   - 失败：NULL
 * 
 * @par 字节序
 * - 第 1 字节：0x01(小端)或 0x00(大端)
 * - 第 2-5 字节：几何类型(含 Z/M 标志)
 * - 后续：坐标数据
 */
unsigned char* geometry_to_wkb(const GEOSGeometry *geom,
                               size_t *size,
                               int include_srid);

/**
 * @ingroup utilities
 * @brief 释放 GEOS 内存
 * @details 释放 GEOS 库分配的字符串/WKB 内存
 * 
 * @param[in] ptr 内存指针
 * @warning 必须使用此函数释放 GEOS 返回的内存，不可使用标准 free()
 */
void geos_free(void *ptr);

/* ============================================================================
 * KML/GeoJSON 几何对象转换函数
 * @defgroup kml_geojson_conversion
 * ============================================================================*/

/**
 * @ingroup kml_geojson_conversion
 * @brief 从KML几何对象创建GEOS几何对象（线程安全版本）
 * @details 将 KMLGeometry 结构体转换为 GEOSGeometry 对象
 * 
 * @param[in] ctx GEOS上下文句柄
 * @param[in] kmlGeom KML几何对象指针
 * 
 * @return GEOSGeometry* 
 *   - 成功：指向新创建的GEOS几何对象
 *   - 失败：NULL
 * 
 * @note 返回的 GEOSGeometry 需调用者使用 GEOSGeom_destroy_r() 释放
 * @warning 参数 kmlGeom 必须为有效的 KMLGeometry 结构体指针
 */
GEOSGeometry* createGEOSGeometry(GEOSContextHandle_t ctx, void *kmlGeom);

/**
 * @ingroup kml_geojson_conversion
 * @brief 检查两个GEOS几何对象是否相交（线程安全版本）
 * @details 使用 GEOSIntersects_r 判断两几何对象是否有公共点
 * 
 * @param[in] ctx GEOS上下文句柄
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @return int 
 *   - 1：相交（有公共点）
 *   - 0：不相交
 *   - -1：错误（空指针等）
 */
int checkGEOSIntersection(GEOSContextHandle_t ctx, GEOSGeometry *geom1, GEOSGeometry *geom2);

/**
 * @ingroup kml_geojson_conversion
 * @brief 输出相交点坐标信息（线程安全版本）
 * @details 计算并打印两个几何对象的相交结果，包括相交类型、点坐标或面积
 * 
 * @param[in] ctx GEOS上下文句柄
 * @param[in] geom1 第一个几何对象
 * @param[in] geom2 第二个几何对象
 * 
 * @par 输出内容
 * - 相交类型：Point/MultiPoint/LineString/Polygon 等
 * - 相交点坐标（点类型）
 * - 相交面积（面类型）
 * 
 * @note 结果输出到 stderr，相交几何对象在函数内部销毁
 */
void printGEOSIntersectionPoints(GEOSContextHandle_t ctx, GEOSGeometry *geom1, GEOSGeometry *geom2);

static GeometryResult create_result(GEOSGeometry *geom, int error_code, const char *fmt, ...);
static GEOSCoordSequence* to_geos_coordinate_sequence_internal(const CoordinateSequence *cs);



