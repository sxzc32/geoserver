/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#include</usr/include/geos_c.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <stdarg.h>


/* 前置函数声明 */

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

/* ============================================================================
 * 结构体定义
 * ============================================================================*/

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

/* 前置函数声明 */
CoordinateSequence* geometry_get_coordinates(const GEOSGeometry *geom);
GeometryResult geometry_create_from_coordinates(const CoordinateSequence *cs, int type);
/** @details 包含距离值和最近点坐标信息，支持 2D/3D 空间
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
 * @brief 初始化GEOS库
 * @description 在使用任何GEOS函数前必须调用，设置错误处理回调和消息处理
 * @return int 成功返回0，失败返回-1
 */
int geos_init(void) {
    initGEOS(
        (GEOSMessageHandler)fprintf,
        (GEOSMessageHandler)fprintf
    );
    
    const char *version = GEOSversion();
    int major, minor;
    sscanf(version, "%d.%d", &major, &minor);
    
    if (major < GEOS_VERSION_MAJOR_MIN || 
        (major == GEOS_VERSION_MAJOR_MIN && minor < GEOS_VERSION_MINOR_MIN)) {
        fprintf(stderr, "警告: GEOS版本 %s 低于推荐版本 %d.%d\n", 
                version, GEOS_VERSION_MAJOR_MIN, GEOS_VERSION_MINOR_MIN);
    }
    
    return 0;
}


/**
 * @brief 清理GEOS库资源
 * @description 程序结束前调用，释放GEOS全局资源
 */
void geos_cleanup(void) {
    finishGEOS();
}


/**
 * @brief 创建几何结果对象
 * @param geom GEOS几何对象指针，可为NULL
 * @param error_code 错误码
 * @param fmt 错误信息格式字符串
 * @return GeometryResult 结果结构体
 */
static GeometryResult create_result(GEOSGeometry *geom, int error_code, const char *fmt, ...) {
    GeometryResult result;
    result.geom = geom;
    result.error_code = error_code;
    
    if (fmt != NULL && error_code != 0) {
        va_list args;
        va_start(args, fmt);
        vsnprintf(result.error_msg, sizeof(result.error_msg), fmt, args);
        va_end(args);
    } else {
        result.error_msg[0] = '\0';
    }
    
    return result;
}

/**
 * @brief 创建坐标序列
 * @param size 坐标点数量
 * @param dim 坐标维度 (DIM_2D, DIM_3D, DIM_4D)
 * @return CoordinateSequence* 坐标序列指针，失败返回NULL
 * 
 * @note 使用完毕后必须调用 coordinate_sequence_free 释放内存
 */
CoordinateSequence* coordinate_sequence_create(unsigned int size, CoordinateDimension dim) {
    if (size == 0 || dim < DIM_2D || dim > DIM_4D) {
        return NULL;
    }
    
    CoordinateSequence *cs = (CoordinateSequence*)malloc(sizeof(CoordinateSequence));
    if (!cs) return NULL;
    
    cs->x = (double*)calloc(size, sizeof(double));
    cs->y = (double*)calloc(size, sizeof(double));
    cs->z = (dim >= DIM_3D) ? (double*)calloc(size, sizeof(double)) : NULL;
    cs->m = (dim == DIM_4D) ? (double*)calloc(size, sizeof(double)) : NULL;
    cs->size = size;
    cs->dim = dim;
    
    // 检查内存分配
    if (!cs->x || !cs->y || (dim >= DIM_3D && !cs->z) || (dim == DIM_4D && !cs->m)) {
        coordinate_sequence_free(cs);
        return NULL;
    }
    
    return cs;
}

/**
 * @brief 释放坐标序列内存
 * @param cs 坐标序列指针
 */
void coordinate_sequence_free(CoordinateSequence *cs) {
    if (!cs) return;
    
    free(cs->x);
    free(cs->y);
    free(cs->z);
    free(cs->m);
    free(cs);
}

/**
 * @brief 设置坐标点值
 * @param cs 坐标序列
 * @param index 点索引 (0-based)
 * @param x X坐标
 * @param y Y坐标
 * @param z Z坐标 (3D/4D时有效)
 * @param m M测量值 (4D时有效)
 * @return int 成功返回0，失败返回-1
 */
int coordinate_sequence_set(CoordinateSequence *cs, unsigned int index,
                           double x, double y, double z, double m) {
    if (!cs || index >= cs->size) return -1;
    
    cs->x[index] = x;
    cs->y[index] = y;
    
    if (cs->dim >= DIM_3D) {
        cs->z[index] = z;
    }
    if (cs->dim == DIM_4D) {
        cs->m[index] = m;
    }
    
    return 0;
}

/**
 * @brief 获取坐标点值
 * @param cs 坐标序列
 * @param index 点索引
 * @param x 输出X坐标
 * @param y 输出Y坐标
 * @param z 输出Z坐标 (可为NULL)
 * @param m 输出M测量值 (可为NULL)
 * @return int 成功返回0，失败返回-1
 */
int coordinate_sequence_get(const CoordinateSequence *cs, unsigned int index,
                           double *x, double *y, double *z, double *m) {
    if (!cs || !x || !y || index >= cs->size) return -1;
    
    *x = cs->x[index];
    *y = cs->y[index];
    
    if (z && cs->dim >= DIM_3D) {
        *z = cs->z[index];
    }
    if (m && cs->dim == DIM_4D) {
        *m = cs->m[index];
    }
    
    return 0;
}

static GEOSCoordSequence* to_geos_coordinate_sequence_internal(const CoordinateSequence *cs) {
    if (!cs) return NULL;
    
    GEOSCoordSequence *geos_cs = GEOSCoordSeq_create(cs->size, cs->dim);
    if (!geos_cs) return NULL;
    
    for (unsigned int i = 0; i < cs->size; i++) {
        if (!GEOSCoordSeq_setX(geos_cs, i, cs->x[i]) ||
            !GEOSCoordSeq_setY(geos_cs, i, cs->y[i])) {
            GEOSCoordSeq_destroy(geos_cs);
            return NULL;
        }
        
        if (cs->dim >= DIM_3D) {
            GEOSCoordSeq_setZ(geos_cs, i, cs->z[i]);
        }
        if (cs->dim == DIM_4D) {
            GEOSCoordSeq_setOrdinate(geos_cs, i, 3, cs->m[i]);
        }
    }
    
    return geos_cs;
}

/**
 * @brief 将CoordinateSequence转换为GEOSCoordSequence
 * @param cs 自定义坐标序列
 * @return GEOSCoordSequence* GEOS坐标序列，失败返回NULL
 */
GEOSCoordSequence* to_geos_coordinate_sequence(const CoordinateSequence *cs) {
    return to_geos_coordinate_sequence_internal(cs);
}


/**
 * @brief 从GEOSCoordSequence提取到CoordinateSequence
 * @param geos_cs GEOS坐标序列
 * @return CoordinateSequence* 自定义坐标序列，失败返回NULL
 */
CoordinateSequence* from_geos_coordinate_sequence(const GEOSCoordSequence *geos_cs) {
    if (!geos_cs) return NULL;
    
    unsigned int size;
    unsigned int dims;
    
    if (!GEOSCoordSeq_getSize(geos_cs, &size) || 
        !GEOSCoordSeq_getDimensions(geos_cs, &dims)) {
        return NULL;
    }
    
    CoordinateDimension dim = (dims >= 4) ? DIM_4D : 
                              (dims == 3) ? DIM_3D : DIM_2D;
    
    CoordinateSequence *cs = coordinate_sequence_create(size, dim);
    if (!cs) return NULL;
    
    for (unsigned int i = 0; i < size; i++) {
        double x, y, z, m;
        GEOSCoordSeq_getX(geos_cs, i, &x);
        GEOSCoordSeq_getY(geos_cs, i, &y);
        cs->x[i] = x;
        cs->y[i] = y;
        
        if (dim >= DIM_3D) {
            GEOSCoordSeq_getZ(geos_cs, i, &z);
            cs->z[i] = z;
        }
        if (dim == DIM_4D) {
            GEOSCoordSeq_getOrdinate(geos_cs, i, 3, &m);
            cs->m[i] = m;
        }
    }
    
    return cs;
}


/**
 * @brief 创建点几何对象
 * @param x X坐标
 * @param y Y坐标
 * @param z Z坐标 (3D/4D)
 * @param m M测量值 (4D)
 * @param dim 坐标维度
 * @return GeometryResult 包含点几何对象的结果
 * 
 * @example
 *   // 创建4D点
 *   GeometryResult res = geometry_create_point(116.4074, 39.9042, 100.0, 10.5, DIM_4D);
 *   if (res.error_code == 0) {
 *       // 使用 res.geom
 *       GEOSGeom_destroy(res.geom);
 *   }
 */
GeometryResult geometry_create_point(double x, double y, double z, double m, 
                                     CoordinateDimension dim) {
    GEOSCoordSequence *cs = GEOSCoordSeq_create(1, dim);
    if (!cs) {
        return create_result(NULL, -1, "创建坐标序列失败");
    }
    
    GEOSCoordSeq_setX(cs, 0, x);
    GEOSCoordSeq_setY(cs, 0, y);
    if (dim >= DIM_3D) GEOSCoordSeq_setZ(cs, 0, z);
    if (dim == DIM_4D) GEOSCoordSeq_setOrdinate(cs, 0, 3, m);
    
    GEOSGeometry *point = GEOSGeom_createPoint(cs);
    if (!point) {
        GEOSCoordSeq_destroy(cs);
        return create_result(NULL, -1, "创建点几何对象失败");
    }
    
    return create_result(point, 0, NULL);
}


/**
 * @brief 创建线串几何对象
 * @param coords 坐标序列
 * @return GeometryResult 包含线串几何对象的结果
 */
GeometryResult geometry_create_linestring(const CoordinateSequence *coords) {
    if (!coords || coords->size < 2) {
        return create_result(NULL, -1, "线串至少需要2个坐标点");
    }
    
    GEOSCoordSequence *cs = to_geos_coordinate_sequence_internal(coords);
    if (!cs) {
        return create_result(NULL, -1, "转换坐标序列失败");
    }
    
    GEOSGeometry *line = GEOSGeom_createLineString(cs);
    if (!line) {
        GEOSCoordSeq_destroy(cs);
        return create_result(NULL, -1, "创建线串失败");
    }
    
    return create_result(line, 0, NULL);
}


/**
 * @brief 创建线性环几何对象
 * @param coords 坐标序列 (首末点应相同以闭合)
 * @return GeometryResult 包含线性环几何对象的结果
 */
GeometryResult geometry_create_linearring(const CoordinateSequence *coords) {
    if (!coords || coords->size < 4) {
        return create_result(NULL, -1, "线性环至少需要4个坐标点(闭合)");
    }
    
    GEOSCoordSequence *cs = to_geos_coordinate_sequence_internal(coords);
    if (!cs) {
        return create_result(NULL, -1, "转换坐标序列失败");
    }
    
    GEOSGeometry *ring = GEOSGeom_createLinearRing(cs);
    if (!ring) {
        GEOSCoordSeq_destroy(cs);
        return create_result(NULL, -1, "创建线性环失败");
    }
    
    return create_result(ring, 0, NULL);
}

/**
 * @brief 创建多边形几何对象
 * @param exterior 外环坐标序列
 * @param holes 内环数组 (可为NULL)
 * @param num_holes 内环数量
 * @return GeometryResult 包含多边形几何对象的结果
 */
GeometryResult geometry_create_polygon(const CoordinateSequence *exterior,
                                      CoordinateSequence **holes,
                                      unsigned int num_holes) {
    if (!exterior) {
        return create_result(NULL, -1, "外环不能为空");
    }
    
    GeometryResult shell_res = geometry_create_linearring(exterior);
    if (shell_res.error_code != 0) {
        return shell_res;
    }
    
    GEOSGeometry **geos_holes = NULL;
    if (num_holes > 0 && holes) {
        geos_holes = (GEOSGeometry**)malloc(num_holes * sizeof(GEOSGeometry*));
        if (!geos_holes) {
            GEOSGeom_destroy(shell_res.geom);
            return create_result(NULL, -1, "内存分配失败");
        }
        
        for (unsigned int i = 0; i < num_holes; i++) {
            GeometryResult hole_res = geometry_create_linearring(holes[i]);
            if (hole_res.error_code != 0) {
                GEOSGeom_destroy(shell_res.geom);
                for (unsigned int j = 0; j < i; j++) {
                    GEOSGeom_destroy(geos_holes[j]);
                }
                free(geos_holes);
                return hole_res;
            }
            geos_holes[i] = hole_res.geom;
        }
    }
    
    GEOSGeometry *polygon = GEOSGeom_createPolygon(shell_res.geom, geos_holes, num_holes);
    
    if (geos_holes) free(geos_holes);
    
    if (!polygon) {
        GEOSGeom_destroy(shell_res.geom);
        return create_result(NULL, -1, "创建多边形失败");
    }
    
    return create_result(polygon, 0, NULL);
}


/**
 * @brief 从WKT字符串创建几何对象
 * @param wkt WKT格式字符串
 * @param dim 期望的坐标维度 (用于验证)
 * @return GeometryResult 包含几何对象的结果
 */
GeometryResult geometry_from_wkt(const char *wkt, CoordinateDimension dim) {
    if (!wkt) {
        return create_result(NULL, -1, "WKT字符串不能为空");
    }
    
    GEOSWKTReader *reader = GEOSWKTReader_create();
    if (!reader) {
        return create_result(NULL, -1, "创建WKT读取器失败");
    }
    
    GEOSGeometry *geom = GEOSWKTReader_read(reader, wkt);
    GEOSWKTReader_destroy(reader);
    
    if (!geom) {
        return create_result(NULL, -1, "解析WKT失败: %s", wkt);
    }
    
    int actual_dim = GEOSGeom_getCoordinateDimension(geom);
    if (actual_dim < dim) {
        GEOSGeom_destroy(geom);
        return create_result(NULL, -1, "几何维度%d不符合要求的%d", actual_dim, dim);
    }
    
    return create_result(geom, 0, NULL);
}

/**
 * @brief 将几何对象导出为WKT字符串
 * @param geom 几何对象
 * @param dim 输出维度
 * @param precision 坐标精度(小数位数)
 * @return char* WKT字符串(需调用者释放)，失败返回NULL
 */
char* geometry_to_wkt(const GEOSGeometry *geom, CoordinateDimension dim, int precision) {
    if (!geom) return NULL;
    
    GEOSWKTWriter *writer = GEOSWKTWriter_create();
    if (!writer) return NULL;
    
    GEOSWKTWriter_setRoundingPrecision(writer, precision);
    GEOSWKTWriter_setOutputDimension(writer, dim);
    GEOSWKTWriter_setTrim(writer, 1);
    
    char *wkt = GEOSWKTWriter_write(writer, geom);
    GEOSWKTWriter_destroy(writer);
    
    return wkt;
}

/**
 * @brief 从WKB字节数组创建几何对象
 * @param wkb WKB字节数组
 * @param size 数组大小
 * @return GeometryResult 包含几何对象的结果
 */
GeometryResult geometry_from_wkb(const unsigned char *wkb, size_t size) {
    if (!wkb || size == 0) {
        return create_result(NULL, -1, "WKB数据无效");
    }
    
    GEOSWKBReader *reader = GEOSWKBReader_create();
    if (!reader) {
        return create_result(NULL, -1, "创建WKB读取器失败");
    }
    
    GEOSGeometry *geom = GEOSWKBReader_read(reader, wkb, size);
    GEOSWKBReader_destroy(reader);
    
    if (!geom) {
        return create_result(NULL, -1, "解析WKB失败");
    }
    
    return create_result(geom, 0, NULL);
}


/**
 * @brief 判断两个几何对象是否相交
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-相交, 0-不相交, -1-错误
 */
int spatial_intersects(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    char result = GEOSIntersects(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}


/**
 * @brief 判断两个几何对象是否相离
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-相离, 0-不相离, -1-错误
 */
int spatial_disjoint(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    char result = GEOSDisjoint(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}


/**
 * @brief 判断geom1是否触碰geom2(边界相交但内部不相交)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-触碰, 0-不触碰, -1-错误
 */
int spatial_touches(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    char result = GEOSTouches(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 判断geom1是否穿越geom2(维度交叉)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-穿越, 0-不穿越, -1-错误
 */
int spatial_crosses(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    char result = GEOSCrosses(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 判断geom1是否在geom2内部
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-在内部, 0-不在内部, -1-错误
 */
int spatial_within(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    char result = GEOSWithin(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 判断geom1是否包含geom2
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-包含, 0-不包含, -1-错误
 */
int spatial_contains(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    char result = GEOSContains(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 判断两个几何对象是否重叠(同维度且交集同维度)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-重叠, 0-不重叠, -1-错误
 */
int spatial_overlaps(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    char result = GEOSOverlaps(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 判断两个几何对象是否相等(拓扑相等)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-相等, 0-不相等, -1-错误
 */
int spatial_equals(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    
    char result = GEOSEquals(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 判断geom1是否覆盖geom2(包含或相等)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-覆盖, 0-不覆盖, -1-错误
 */
int spatial_covers(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    
    char result = GEOSCovers(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 判断geom1是否被geom2覆盖
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return int 1-被覆盖, 0-不被覆盖, -1-错误
 */
int spatial_covered_by(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1;
    
    char result = GEOSCoveredBy(geom1, geom2);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 通用空间关系判断函数
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @param relation 空间关系类型
 * @return int 1-满足关系, 0-不满足, -1-错误
 */
int spatial_relation_check(const GEOSGeometry *geom1, const GEOSGeometry *geom2, 
                          SpatialRelation relation) {
    switch (relation) {
        case REL_INTERSECTS:   return spatial_intersects(geom1, geom2);
        case REL_DISJOINT:     return spatial_disjoint(geom1, geom2);
        case REL_TOUCHES:      return spatial_touches(geom1, geom2);
        case REL_CROSSES:      return spatial_crosses(geom1, geom2);
        case REL_WITHIN:       return spatial_within(geom1, geom2);
        case REL_CONTAINS:     return spatial_contains(geom1, geom2);
        case REL_OVERLAPS:     return spatial_overlaps(geom1, geom2);
        case REL_EQUALS:       return spatial_equals(geom1, geom2);
        case REL_COVERS:       return spatial_covers(geom1, geom2);
        case REL_COVERED_BY:   return spatial_covered_by(geom1, geom2);
        default: return -1;
    }
}

/**
 * @brief 计算两个几何对象的关系矩阵(DE-9IM)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return char* 关系矩阵字符串(如"FF2F11212")，调用者需释放，失败返回NULL
 */
char* spatial_relate(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return NULL;
    
    char *matrix = GEOSRelate(geom1, geom2);
    return matrix; // 调用者需使用 GEOSFree 释放
}

/**
 * @brief 根据DE-9IM模式匹配空间关系
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @param pattern DE-9IM模式字符串(如"T*F**FFF*")
 * @return int 1-匹配, 0-不匹配, -1-错误
 */
int spatial_relate_pattern(const GEOSGeometry *geom1, const GEOSGeometry *geom2, 
                          const char *pattern) {
    if (!geom1 || !geom2 || !pattern) return -1;
    
    char result = GEOSRelatePattern(geom1, geom2, pattern);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 创建几何对象的缓冲区
 * @param geom 输入几何对象
 * @param distance 缓冲距离(负值表示内缓冲)
 * @param quad_segs 四分之一圆弧的线段数(默认8，值越大越圆滑)
 * @param cap_style 端帽样式
 * @param join_style 连接样式
 * @param mitre_limit 斜接限制(仅JOIN_MITRE有效，默认5.0)
 * @return GeometryResult 包含缓冲区几何对象的结果
 * 
 * @example
 *   // 创建圆角缓冲区
 *   GeometryResult buf = spatial_buffer(geom, 10.0, 16, CAP_ROUND, JOIN_ROUND, 5.0);
 */
GeometryResult spatial_buffer(const GEOSGeometry *geom, double distance,
                             int quad_segs, BufferCapStyle cap_style,
                             BufferJoinStyle join_style, double mitre_limit) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSBufferParams *params = GEOSBufferParams_create();
    if (!params) {
        return create_result(NULL, -1, "创建缓冲区参数失败");
    }
    
    GEOSBufferParams_setQuadrantSegments(params, quad_segs);
    GEOSBufferParams_setEndCapStyle(params, cap_style);
    GEOSBufferParams_setJoinStyle(params, join_style);
    GEOSBufferParams_setMitreLimit(params, mitre_limit);
    GEOSBufferParams_setSingleSided(params, 0); // 双侧缓冲
    
    GEOSGeometry *buffer = GEOSBufferWithParams(geom, params, distance);
    GEOSBufferParams_destroy(params);
    
    if (!buffer) {
        return create_result(NULL, -1, "创建缓冲区失败");
    }
    
    return create_result(buffer, 0, NULL);
}

/**
 * @brief 创建简化缓冲区(性能优先)
 * @param geom 输入几何对象
 * @param distance 缓冲距离
 * @return GeometryResult 包含缓冲区几何对象的结果
 */
GeometryResult spatial_buffer_simple(const GEOSGeometry *geom, double distance) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *buffer = GEOSBuffer(geom, distance, 8);
    if (!buffer) {
        return create_result(NULL, -1, "创建缓冲区失败");
    }
    
    return create_result(buffer, 0, NULL);
}

/**
 * @brief 计算几何对象的凸包(Convex Hull)
 * @param geom 输入几何对象
 * @return GeometryResult 包含凸包几何对象的结果
 */
GeometryResult spatial_convex_hull(const GEOSGeometry *geom) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *hull = GEOSConvexHull(geom);
    if (!hull) {
        return create_result(NULL, -1, "计算凸包失败");
    }
    
    return create_result(hull, 0, NULL);
}

/**
 * @brief 计算几何对象的凹包(Concave Hull)
 * @param geom 输入几何对象
 * @param ratio 凹度比率(0.0-1.0, 0.0为最凹, 1.0为凸包)
 * @param allow_holes 是否允许结果包含孔洞
 * @return GeometryResult 包含凹包几何对象的结果
 */
GeometryResult spatial_concave_hull(const GEOSGeometry *geom, double ratio, 
                                   int allow_holes) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *hull = GEOSConcaveHull(geom, ratio, allow_holes);
    if (!hull) {
        return create_result(NULL, -1, "计算凹包失败");
    }
    
    return create_result(hull, 0, NULL);
}

/**
 * @brief 计算几何对象的边界框(Envelope)
 * @param geom 输入几何对象
 * @return GeometryResult 包含边界框(多边形)的结果
 */
GeometryResult spatial_envelope(const GEOSGeometry *geom) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *env = GEOSEnvelope(geom);
    if (!env) {
        return create_result(NULL, -1, "计算边界框失败");
    }
    
    return create_result(env, 0, NULL);
}

/**
 * @brief 计算几何对象的质心
 * @param geom 输入几何对象
 * @return GeometryResult 包含质心点(总是2D)的结果
 */
GeometryResult spatial_centroid(const GEOSGeometry *geom) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *centroid = GEOSGetCentroid(geom);
    if (!centroid) {
        return create_result(NULL, -1, "计算质心失败");
    }
    
    return create_result(centroid, 0, NULL);
}

/**
 * @brief 计算几何对象的Delaunay三角网
 * @param geom 输入几何对象(多点或多线)
 * @param tolerance 容差值
 * @param only_edges 1-只返回边线, 0-返回多边形
 * @return GeometryResult 包含三角网的结果
 */
GeometryResult spatial_delaunay_triangulation(const GEOSGeometry *geom, 
                                             double tolerance, int only_edges) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *tri = GEOSDelaunayTriangulation(geom, tolerance, only_edges);
    if (!tri) {
        return create_result(NULL, -1, "Delaunay三角网生成失败");
    }
    
    return create_result(tri, 0, NULL);
}

/**
 * @brief 计算几何对象的Voronoi图
 * @param geom 输入几何对象(多点)
 * @param tolerance 容差值
 * @param only_edges 1-只返回边线, 0-返回多边形
 * @param extent 裁剪范围(可为NULL)
 * @return GeometryResult 包含Voronoi图的结果
 */
GeometryResult spatial_voronoi_diagram(const GEOSGeometry *geom, double tolerance,
                                      int only_edges, const GEOSGeometry *extent) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *voronoi = GEOSVoronoiDiagram(geom, extent, tolerance, only_edges);
    if (!voronoi) {
        return create_result(NULL, -1, "Voronoi图生成失败");
    }
    
    return create_result(voronoi, 0, NULL);
}

/**
 * @brief 计算两个几何对象的交集
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return GeometryResult 包含交集几何对象的结果
 */
GeometryResult spatial_intersection(const GEOSGeometry *geom1, 
                                   const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *inter = GEOSIntersection(geom1, geom2);
    if (!inter) {
        return create_result(NULL, -1, "计算交集失败");
    }
    
    return create_result(inter, 0, NULL);
}

/**
 * @brief 计算两个几何对象的并集
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return GeometryResult 包含并集几何对象的结果
 */
GeometryResult spatial_union(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *un = GEOSUnion(geom1, geom2);
    if (!un) {
        return create_result(NULL, -1, "计算并集失败");
    }
    
    return create_result(un, 0, NULL);
}

/**
 * @brief 计算多个几何对象的级联并集(性能优化)
 * @param geoms 几何对象数组
 * @param count 几何对象数量
 * @return GeometryResult 包含并集几何对象的结果
 */
GeometryResult spatial_unary_union(const GEOSGeometry **geoms, unsigned int count) {
    if (!geoms || count == 0) {
        return create_result(NULL, -1, "输入几何数组为空");
    }
    
    // 创建几何集合
    GEOSGeometry *collection = GEOSGeom_createCollection(GEOS_GEOMETRYCOLLECTION, 
                                                         (GEOSGeometry**)geoms, count);
    if (!collection) {
        return create_result(NULL, -1, "创建几何集合失败");
    }
    
    GEOSGeometry *un = GEOSUnaryUnion(collection);
    GEOSGeom_destroy(collection);
    
    if (!un) {
        return create_result(NULL, -1, "计算级联并集失败");
    }
    
    return create_result(un, 0, NULL);
}

/**
 * @brief 计算geom1与geom2的差集
 * @param geom1 被减几何对象
 * @param geom2 减去的几何对象
 * @return GeometryResult 包含差集几何对象的结果
 */
GeometryResult spatial_difference(const GEOSGeometry *geom1, 
                                 const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *diff = GEOSDifference(geom1, geom2);
    if (!diff) {
        return create_result(NULL, -1, "计算差集失败");
    }
    
    return create_result(diff, 0, NULL);
}

/**
 * @brief 计算两个几何对象的对称差集(XOR)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return GeometryResult 包含对称差集几何对象的结果
 */
GeometryResult spatial_sym_difference(const GEOSGeometry *geom1, 
                                     const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *symdiff = GEOSSymDifference(geom1, geom2);
    if (!symdiff) {
        return create_result(NULL, -1, "计算对称差集失败");
    }
    
    return create_result(symdiff, 0, NULL);
}

/**
 * @brief 使用指定容差进行叠加分析(Snap Overlay)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @param operation 操作类型: 'INTERSECTION', 'UNION', 'DIFFERENCE', 'SYM_DIFFERENCE'
 * @param tolerance 容差值
 * @return GeometryResult 包含结果几何对象
 */
GeometryResult spatial_overlay_op(const GEOSGeometry *geom1, 
                                 const GEOSGeometry *geom2,
                                 const char *operation,
                                 double tolerance) {
    if (!geom1 || !geom2 || !operation) {
        return create_result(NULL, -1, "参数无效");
    }
    
    GEOSGeometry *result = NULL;
    if (strcmp(operation, "INTERSECTION") == 0) {
        result = GEOSIntersection(geom1, geom2);
    } else if (strcmp(operation, "UNION") == 0) {
        result = GEOSUnion(geom1, geom2);
    } else if (strcmp(operation, "DIFFERENCE") == 0) {
        result = GEOSDifference(geom1, geom2);
    } else if (strcmp(operation, "SYMDIFFERENCE") == 0) {
        result = GEOSSymDifference(geom1, geom2);
    } else {
        return create_result(NULL, -1, "不支持的叠加操作");
    }
    
    if (!result) {
        return create_result(NULL, -1, "叠加分析失败: %s", operation);
    }
    
    return create_result(result, 0, NULL);
}


/**
 * @brief 计算两个几何对象的最小距离(2D)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return double 距离值，错误返回-1.0
 */
double spatial_distance_2d(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1.0;
    
    double dist;
    if (!GEOSDistance(geom1, geom2, &dist)) {
        return -1.0;
    }
    return dist;
}

/**
 * @brief 计算两个几何对象的最小距离(3D)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return double 3D距离值，错误返回-1.0
 */

/* ---------------- 真 3D 辅助（GEOS 仅支持 2D 计算，Z 按最近线段插值） ---------------- */

/* 在 (px,py) 附近取 Z：对线/面边界按 2D 投影找到所在线段并线性插值高程
 * （POINT 输入直接取自身 Z；无 Z 视为 0）。
 * 相比"取最近顶点 Z"，线/面输入的 3D 距离不再因最近点偏离顶点而偏大。 */
static int z_interp_recurse(const GEOSGeometry *g, double px, double py,
                            double *best_d2, double *best_z)
{
    int t = GEOSGeomTypeId(g);
    if (t == GEOS_POINT) {
        const GEOSCoordSequence *cs = GEOSGeom_getCoordSeq(g);
        if (!cs) return 0;
        double x, y, z = 0.0;
        int hasz = (GEOSGeom_getCoordinateDimension(g) >= 3);
        int ok = hasz ? GEOSCoordSeq_getXYZ(cs, 0, &x, &y, &z)
                      : GEOSCoordSeq_getXY(cs, 0, &x, &y);
        if (!ok) return 0;
        double dx = x - px, dy = y - py, d2 = dx * dx + dy * dy;
        if (d2 < *best_d2) { *best_d2 = d2; *best_z = z; }
        return 1;
    }
    if (t == GEOS_LINESTRING || t == GEOS_LINEARRING) {
        const GEOSCoordSequence *cs = GEOSGeom_getCoordSeq(g);
        if (!cs) return 0;
        unsigned int n = 0;
        if (!GEOSCoordSeq_getSize(cs, &n)) return 0;
        int hasz = (GEOSGeom_getCoordinateDimension(g) >= 3);
        double x0 = 0, y0 = 0, z0 = 0;
        for (unsigned int i = 0; i < n; i++) {
            double x, y, z = 0.0;
            int ok = hasz ? GEOSCoordSeq_getXYZ(cs, i, &x, &y, &z)
                          : GEOSCoordSeq_getXY(cs, i, &x, &y);
            if (!ok) return 0;
            if (i > 0) {
                double dx = x - x0, dy = y - y0, l2 = dx * dx + dy * dy;
                double s = l2 > 0 ? ((px - x0) * dx + (py - y0) * dy) / l2 : 0.0;
                if (s < 0.0) s = 0.0;
                if (s > 1.0) s = 1.0;
                double qx = x0 + s * dx, qy = y0 + s * dy;
                double ex = px - qx, ey = py - qy, d2 = ex * ex + ey * ey;
                if (d2 < *best_d2) {
                    *best_d2 = d2;
                    *best_z = z0 + s * (z - z0);
                }
            }
            x0 = x; y0 = y; z0 = z;
        }
        return 1;
    }
    if (t == GEOS_POLYGON) {
        const GEOSGeometry *ext = GEOSGetExteriorRing(g);
        if (ext && !z_interp_recurse(ext, px, py, best_d2, best_z)) return 0;
        int nr = GEOSGetNumInteriorRings(g);
        for (int i = 0; i < nr; i++) {
            const GEOSGeometry *hole = GEOSGetInteriorRingN(g, i);
            if (hole && !z_interp_recurse(hole, px, py, best_d2, best_z)) return 0;
        }
        return 1;
    }
    int n = GEOSGetNumGeometries(g);
    for (int i = 0; i < n; i++) {
        const GEOSGeometry *sub = GEOSGetGeometryN(g, i);
        if (sub && !z_interp_recurse(sub, px, py, best_d2, best_z)) return 0;
    }
    return 1;
}

static double geom_z_at(const GEOSGeometry *g, double px, double py)
{
    double best_d2 = 1e308, best_z = 0.0;
    if (!z_interp_recurse(g, px, py, &best_d2, &best_z)) return 0.0;
    return best_z;
}

/* 线类型 3D 长度累加（Z 缺失按 0），集合类型递归 */
static int length3d_recurse(const GEOSGeometry *g, double *acc)
{
    int t = GEOSGeomTypeId(g);
    if (t == GEOS_LINESTRING || t == GEOS_LINEARRING) {
        const GEOSCoordSequence *cs = GEOSGeom_getCoordSeq(g);
        if (!cs) return 0;
        unsigned int n = 0;
        if (!GEOSCoordSeq_getSize(cs, &n)) return 0;
        int hasz = (GEOSGeom_getCoordinateDimension(g) >= 3);
        double px = 0, py = 0, pz = 0;
        for (unsigned int i = 0; i < n; i++) {
            double x, y, z = 0.0;
            int ok = hasz ? GEOSCoordSeq_getXYZ(cs, i, &x, &y, &z)
                          : GEOSCoordSeq_getXY(cs, i, &x, &y);
            if (!ok) return 0;
            if (i > 0) {
                double dx = x - px, dy = y - py, dz = z - pz;
                *acc += sqrt(dx * dx + dy * dy + dz * dz);
            }
            px = x; py = y; pz = z;
        }
        return 1;
    }
    int n = GEOSGetNumGeometries(g);
    for (int i = 0; i < n; i++) {
        const GEOSGeometry *sub = GEOSGetGeometryN(g, i);
        if (sub && !length3d_recurse(sub, acc)) return 0;
    }
    return 1;
}

/* 仿射变换递归实现：逐顶点应用矩阵，保留类型与维度 */
static GEOSGeometry *affine_apply(const GEOSGeometry *g, const AffineMatrix2D *mat)
{
    int t = GEOSGeomTypeId(g);

    if (t == GEOS_POINT || t == GEOS_LINESTRING || t == GEOS_LINEARRING) {
        const GEOSCoordSequence *src = GEOSGeom_getCoordSeq(g);
        if (!src) return NULL;
        unsigned int n = 0;
        if (!GEOSCoordSeq_getSize(src, &n)) return NULL;
        int hasz = (GEOSGeom_getCoordinateDimension(g) >= 3);
        GEOSCoordSequence *cs = GEOSCoordSeq_create(n, hasz ? 3 : 2);
        if (!cs) return NULL;
        for (unsigned int i = 0; i < n; i++) {
            double x, y, z = 0.0;
            int ok = hasz ? GEOSCoordSeq_getXYZ(src, i, &x, &y, &z)
                          : GEOSCoordSeq_getXY(src, i, &x, &y);
            if (!ok) { GEOSCoordSeq_destroy(cs); return NULL; }
            double nx = mat->m[0] * x + mat->m[1] * y + mat->m[4];
            double ny = mat->m[2] * x + mat->m[3] * y + mat->m[5];
            ok = hasz ? GEOSCoordSeq_setXYZ(cs, i, nx, ny, z)
                      : GEOSCoordSeq_setXY(cs, i, nx, ny);
            if (!ok) { GEOSCoordSeq_destroy(cs); return NULL; }
        }
        GEOSGeometry *out =
            t == GEOS_POINT      ? GEOSGeom_createPoint(cs) :
            t == GEOS_LINESTRING ? GEOSGeom_createLineString(cs) :
                                   GEOSGeom_createLinearRing(cs);
        if (!out) { GEOSCoordSeq_destroy(cs); return NULL; }
        return out;
    }

    if (t == GEOS_POLYGON) {
        const GEOSGeometry *ext = GEOSGetExteriorRing(g);
        if (!ext) return NULL;
        GEOSGeometry *ext2 = affine_apply(ext, mat);
        if (!ext2) return NULL;
        int nr = GEOSGetNumInteriorRings(g);
        GEOSGeometry **holes = NULL;
        if (nr > 0) {
            holes = calloc((size_t)nr, sizeof(*holes));
            if (!holes) { GEOSGeom_destroy(ext2); return NULL; }
        }
        for (int i = 0; i < nr; i++) {
            const GEOSGeometry *hole = GEOSGetInteriorRingN(g, i);
            GEOSGeometry *hole2 = hole ? affine_apply(hole, mat) : NULL;
            if (!hole2) {
                GEOSGeom_destroy(ext2);
                for (int j = 0; j < i; j++) GEOSGeom_destroy(holes[j]);
                free(holes);
                return NULL;
            }
            holes[i] = hole2;
        }
        GEOSGeometry *out = GEOSGeom_createPolygon(ext2, holes, (unsigned int)nr);
        if (!out) {
            GEOSGeom_destroy(ext2);
            if (holes) {
                for (int j = 0; j < nr; j++) GEOSGeom_destroy(holes[j]);
                free(holes);
            }
            return NULL;
        }
        free(holes);
        return out;
    }

    if (t == GEOS_MULTIPOINT || t == GEOS_MULTILINESTRING || t == GEOS_MULTIPOLYGON ||
        t == GEOS_GEOMETRYCOLLECTION) {
        int n = GEOSGetNumGeometries(g);
        GEOSGeometry **parts = n > 0 ? calloc((size_t)n, sizeof(*parts)) : NULL;
        if (n > 0 && !parts) return NULL;
        for (int i = 0; i < n; i++) {
            const GEOSGeometry *sub = GEOSGetGeometryN(g, i);
            GEOSGeometry *sub2 = sub ? affine_apply(sub, mat) : NULL;
            if (!sub2) {
                for (int j = 0; j < i; j++) GEOSGeom_destroy(parts[j]);
                free(parts);
                return NULL;
            }
            parts[i] = sub2;
        }
        GEOSGeometry *out = GEOSGeom_createCollection(t, parts, (unsigned int)n);
        if (!out) {
            if (parts) {
                for (int j = 0; j < n; j++) GEOSGeom_destroy(parts[j]);
                free(parts);
            }
            return NULL;
        }
        free(parts);
        return out;
    }

    return NULL;
}

double spatial_distance_3d(const GEOSGeometry *geom1, const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) return -1.0;

    /* GEOSNearestPoints 为 2D 结果，Z 按最近点所在线段插值（POINT 输入精确） */
    GEOSCoordSequence *cs = GEOSNearestPoints(geom1, geom2);
    if (!cs) return -1.0;
    double x1, y1, x2, y2;
    int ok = GEOSCoordSeq_getXY(cs, 0, &x1, &y1) &&
             GEOSCoordSeq_getXY(cs, 1, &x2, &y2);
    GEOSCoordSeq_destroy(cs);
    if (!ok) return -1.0;

    double z1 = geom_z_at(geom1, x1, y1);
    double z2 = geom_z_at(geom2, x2, y2);
    double dx = x2 - x1, dy = y2 - y1, dz = z2 - z1;
    return sqrt(dx * dx + dy * dy + dz * dz);
}

/**
 * @brief 计算两个几何对象的Hausdorff距离
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @param densify_frac 密化分数(0.0-1.0, 0表示不密化)
 * @return double Hausdorff距离，错误返回-1.0
 */
double spatial_hausdorff_distance(const GEOSGeometry *geom1, 
                                  const GEOSGeometry *geom2,
                                  double densify_frac) {
    if (!geom1 || !geom2) return -1.0;
    
    double dist;
    int success;
    
    if (densify_frac > 0.0) {
        success = GEOSHausdorffDistanceDensify(geom1, geom2, densify_frac, &dist);
    } else {
        success = GEOSHausdorffDistance(geom1, geom2, &dist);
    }
    
    return success ? dist : -1.0;
}

/**
 * @brief 计算两个几何对象的Frechet距离
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @param densify_frac 密化分数
 * @return double Frechet距离，错误返回-1.0
 */
double spatial_frechet_distance(const GEOSGeometry *geom1,
                               const GEOSGeometry *geom2,
                               double densify_frac) {
    if (!geom1 || !geom2) return -1.0;

    double dist;
    int success = (densify_frac > 0.0)
        ? GEOSFrechetDistanceDensify(geom1, geom2, densify_frac, &dist)
        : GEOSFrechetDistance(geom1, geom2, &dist);

    return success ? dist : -1.0;
}

/**
 * @brief 计算两个几何对象间的最近点(2D)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return DistanceResult 包含距离和最近点坐标的结果
 */
DistanceResult spatial_nearest_points_2d(const GEOSGeometry *geom1, 
                                        const GEOSGeometry *geom2) {
    DistanceResult result = {0};
    
    if (!geom1 || !geom2) {
        result.error_code = -1;
        strcpy(result.error_msg, "输入几何对象为空");
        return result;
    }
    
    GEOSCoordSequence *cs = GEOSNearestPoints(geom1, geom2);
    if (!cs) {
        result.error_code = -1;
        strcpy(result.error_msg, "计算最近点失败");
        return result;
    }
    
    GEOSCoordSeq_getXY(cs, 0, &result.x1, &result.y1);
    GEOSCoordSeq_getXY(cs, 1, &result.x2, &result.y2);
    
    // 计算2D距离
    double dx = result.x2 - result.x1;
    double dy = result.y2 - result.y1;
    result.distance = sqrt(dx*dx + dy*dy);
    
    GEOSCoordSeq_destroy(cs);
    result.error_code = 0;
    
    return result;
}

/**
 * @brief 计算两个几何对象间的最近点(3D)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return DistanceResult 包含3D距离和最近点坐标的结果
 */
DistanceResult spatial_nearest_points_3d(const GEOSGeometry *geom1,
                                        const GEOSGeometry *geom2) {
    DistanceResult result = {0};

    if (!geom1 || !geom2) {
        result.error_code = -1;
        strcpy(result.error_msg, "输入几何对象为空");
        return result;
    }

    /* GEOSNearestPoints 返回 2D 最近点对；Z 按最近点所在线段插值（POINT 输入精确） */
    GEOSCoordSequence *cs = GEOSNearestPoints(geom1, geom2);
    if (!cs) {
        result.error_code = -1;
        strcpy(result.error_msg, "计算最近点失败");
        return result;
    }
    GEOSCoordSeq_getXY(cs, 0, &result.x1, &result.y1);
    GEOSCoordSeq_getXY(cs, 1, &result.x2, &result.y2);
    GEOSCoordSeq_destroy(cs);

    result.z1 = geom_z_at(geom1, result.x1, result.y1);
    result.z2 = geom_z_at(geom2, result.x2, result.y2);
    double dx = result.x2 - result.x1;
    double dy = result.y2 - result.y1;
    double dz = result.z2 - result.z1;
    result.distance = sqrt(dx * dx + dy * dy + dz * dz);
    result.error_code = 0;

    return result;
}

/**
 * @brief 几何对象转 hex WKB 字符串
 * @param geom 几何对象
 * @return char* 大写十六进制 WKB（调用者 geos_free 释放），失败返回 NULL
 */
char* spatial_to_wkb_hex(const GEOSGeometry *geom) {
    if (!geom) return NULL;

    GEOSWKBWriter *writer = GEOSWKBWriter_create();
    if (!writer) return NULL;

    size_t size = 0;
    unsigned char *buf = GEOSWKBWriter_write(writer, geom, &size);
    GEOSWKBWriter_destroy(writer);
    if (!buf || size == 0) {
        if (buf) GEOSFree(buf);
        return NULL;
    }

    char *hex = malloc((size_t)size * 2 + 1);
    if (!hex) {
        GEOSFree(buf);
        return NULL;
    }
    static const char HEXC[] = "0123456789ABCDEF";
    for (size_t i = 0; i < size; i++) {
        hex[i * 2]     = HEXC[buf[i] >> 4];
        hex[i * 2 + 1] = HEXC[buf[i] & 0x0F];
    }
    hex[size * 2] = '\0';
    GEOSFree(buf);
    return hex;
}

/**
 * @brief 计算几何对象的长度(2D)
 * @param geom 几何对象(线或多线)
 * @return double 长度值，错误返回-1.0
 */
double spatial_length_2d(const GEOSGeometry *geom) {
    if (!geom) return -1.0;
    
    double len;
    if (!GEOSLength(geom, &len)) {
        return -1.0;
    }
    return len;
}

/**
 * @brief 计算几何对象的长度(3D)
 * @param geom 几何对象(线或多线)
 * @return double 3D长度值，错误返回-1.0
 */
double spatial_length_3d(const GEOSGeometry *geom) {
    if (!geom) return -1.0;

    int t = GEOSGeomTypeId(geom);
    if (t != GEOS_LINESTRING && t != GEOS_LINEARRING &&
        t != GEOS_MULTILINESTRING && t != GEOS_GEOMETRYCOLLECTION)
        return -1.0;   /* 非线类型不支持长度 */
    double acc = 0.0;
    if (!length3d_recurse(geom, &acc)) return -1.0;
    return acc;
}

/**
 * @brief 计算几何对象的面积(2D)
 * @param geom 几何对象(面或多面)
 * @return double 面积值，错误返回-1.0
 */
double spatial_area_2d(const GEOSGeometry *geom) {
    if (!geom) return -1.0;
    
    double area;
    if (!GEOSArea(geom, &area)) {
        return -1.0;
    }
    return area;
}

/**
 * @brief 计算几何对象的周长(2D)
 * @param geom 几何对象
 * @return double 周长值，错误返回-1.0
 */
double spatial_perimeter_2d(const GEOSGeometry *geom) {
    if (!geom) return -1.0;

    /* GEOSGeomGetLength 仅支持线几何。运行库未导出 GEOSGeom_perimeter(3.10+)，
       故手动实现标准周长语义：Polygon=外环+内环，集合类型递归求和，线返回其长度 */
    int t = GEOSGeomTypeId(geom);
    double len;

    if (t == GEOS_POLYGON) {
        double total;
        const GEOSGeometry *ext = GEOSGetExteriorRing(geom);
        int n, i;
        if (!ext || !GEOSGeomGetLength(ext, &len)) return -1.0;
        total = len;
        n = GEOSGetNumInteriorRings(geom);
        for (i = 0; i < n; i++) {
            const GEOSGeometry *hole = GEOSGetInteriorRingN(geom, i);
            if (!hole || !GEOSGeomGetLength(hole, &len)) return -1.0;
            total += len;
        }
        return total;
    }

    if (t == GEOS_MULTIPOLYGON || t == GEOS_GEOMETRYCOLLECTION) {
        int n = GEOSGetNumGeometries(geom);
        double total = 0.0;
        int i;
        for (i = 0; i < n; i++) {
            double sub = spatial_perimeter_2d(GEOSGetGeometryN(geom, i));
            if (sub < 0) return -1.0;
            total += sub;
        }
        return total;
    }

    /* 线性/点类型：周长即其长度 */
    if (!GEOSGeomGetLength(geom, &len)) {
        return -1.0;
    }
    return len;
}

/**
 * @brief 简化几何对象(Douglas-Peucker算法)
 * @param geom 输入几何对象
 * @param tolerance 简化容差(距离阈值)
 * @param preserve_topology 1-保持拓扑, 0-不保持(更快但可能自交)
 * @return GeometryResult 包含简化后几何对象的结果
 */
GeometryResult spatial_simplify(const GEOSGeometry *geom, double tolerance, 
                               int preserve_topology) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *simplified;
    if (preserve_topology) {
        simplified = GEOSTopologyPreserveSimplify(geom, tolerance);
    } else {
        simplified = GEOSSimplify(geom, tolerance);
    }
    
    if (!simplified) {
        return create_result(NULL, -1, "简化几何对象失败");
    }
    
    return create_result(simplified, 0, NULL);
}

/**
 * @brief 密化几何对象(增加节点)
 * @param geom 输入几何对象
 * @param tolerance 密化容差
 * @return GeometryResult 包含密化后几何对象的结果
 */
GeometryResult spatial_densify(const GEOSGeometry *geom, double tolerance) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *densified = GEOSDensify(geom, tolerance);
    if (!densified) {
        return create_result(NULL, -1, "密化几何对象失败");
    }
    
    return create_result(densified, 0, NULL);
}

/**
 * @brief 提取几何对象的边界
 * @param geom 输入几何对象
 * @return GeometryResult 包含边界几何对象的结果
 */
GeometryResult spatial_boundary(const GEOSGeometry *geom) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *boundary = GEOSBoundary(geom);
    if (!boundary) {
        return create_result(NULL, -1, "提取边界失败");
    }
    
    return create_result(boundary, 0, NULL);
}

/**
 * @brief 计算几何对象的点集交集(Ponitwise intersection)
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return GeometryResult 包含结果几何对象
 */
GeometryResult spatial_intersection_precise(const GEOSGeometry *geom1, 
                                           const GEOSGeometry *geom2) {
    if (!geom1 || !geom2) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *inter = GEOSIntersection(geom1, geom2);
    if (!inter) {
        return create_result(NULL, -1, "精确交集计算失败");
    }
    
    return create_result(inter, 0, NULL);
}

/**
 * @brief 将几何对象分割为三角形
 * @param geom 输入几何对象
 * @param only_edges 1-只返回边, 0-返回三角形面
 * @return GeometryResult 包含三角化的结果
 */
GeometryResult spatial_triangulate(const GEOSGeometry *geom, int only_edges) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *tri = GEOSConstrainedDelaunayTriangulation(geom);
    if (!tri) {
        return create_result(NULL, -1, "三角化失败(输入须为面/多面)");
    }

    if (only_edges) {
        int n = GEOSGetNumGeometries(tri);
        if (n < 1) {
            GEOSGeom_destroy(tri);
            return create_result(NULL, -1, "三角化失败");
        }
        GEOSGeometry **edges = calloc((size_t)n, sizeof(*edges));
        if (!edges) {
            GEOSGeom_destroy(tri);
            return create_result(NULL, -1, "内存分配失败");
        }
        for (int i = 0; i < n; i++) {
            edges[i] = GEOSBoundary(GEOSGetGeometryN(tri, i));
            if (!edges[i]) {
                for (int j = 0; j < i; j++) GEOSGeom_destroy(edges[j]);
                free(edges);
                GEOSGeom_destroy(tri);
                return create_result(NULL, -1, "三角化失败");
            }
        }
        GEOSGeom_destroy(tri);
        GEOSGeometry *out = GEOSGeom_createCollection(GEOS_MULTILINESTRING,
                                                      edges, (unsigned int)n);
        if (!out) {
            for (int j = 0; j < n; j++) GEOSGeom_destroy(edges[j]);
            free(edges);
            return create_result(NULL, -1, "三角化失败");
        }
        free(edges);
        return create_result(out, 0, NULL);
    }

    return create_result(tri, 0, NULL);
}

/**
 * @brief 提取几何对象的唯一顶点
 * @param geom 输入几何对象
 * @return GeometryResult 包含多点几何对象的结果
 */
GeometryResult spatial_extract_unique_points(const GEOSGeometry *geom) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *points = GEOSGeom_extractUniquePoints(geom);
    if (!points) {
        return create_result(NULL, -1, "提取顶点失败");
    }
    
    return create_result(points, 0, NULL);
}

/* ---------------- 骨架线剪枝（Voronoi 近似结果的后处理） ---------------- */

typedef struct { double x, y; } SkelNode;
typedef struct { int a, b; double len; int alive; } SkelEdge;

/* 按坐标（1e-7 网格量化）查找/创建节点下标 */
static int skel_node(SkelNode **nodes, int *nn, int *cap, double x, double y)
{
    long long kx = llround(x * 1e7), ky = llround(y * 1e7);
    for (int i = 0; i < *nn; i++) {
        if (llround((*nodes)[i].x * 1e7) == kx && llround((*nodes)[i].y * 1e7) == ky)
            return i;
    }
    if (*nn >= *cap) {
        int ncap2 = *cap ? *cap * 2 : 64;
        SkelNode *p = realloc(*nodes, (size_t)ncap2 * sizeof(SkelNode));
        if (!p) return -1;
        *nodes = p; *cap = ncap2;
    }
    (*nodes)[*nn].x = x; (*nodes)[*nn].y = y;
    return (*nn)++;
}

static int skel_push_edge(SkelEdge **edges, int *ne, int *cap,
                          int a, int b, const SkelNode *nodes)
{
    if (*ne >= *cap) {
        int ncap2 = *cap ? *cap * 2 : 64;
        SkelEdge *p = realloc(*edges, (size_t)ncap2 * sizeof(SkelEdge));
        if (!p) return 0;
        *edges = p; *cap = ncap2;
    }
    double dx = nodes[b].x - nodes[a].x, dy = nodes[b].y - nodes[a].y;
    (*edges)[*ne].a = a;
    (*edges)[*ne].b = b;
    (*edges)[*ne].len = sqrt(dx * dx + dy * dy);
    (*edges)[*ne].alive = 1;
    (*ne)++;
    return 1;
}

/* 递归展开线状集合，把每条线段的相邻顶点对登记为图的节点/边 */
static int skel_collect(const GEOSGeometry *g, SkelNode **nodes, int *nn, int *ncap,
                        SkelEdge **edges, int *ne, int *ecap)
{
    int t = GEOSGeomTypeId(g);
    if (t == GEOS_LINESTRING || t == GEOS_LINEARRING) {
        const GEOSCoordSequence *cs = GEOSGeom_getCoordSeq(g);
        if (!cs) return 0;
        unsigned int n = 0;
        if (!GEOSCoordSeq_getSize(cs, &n)) return 0;
        int prev = -1;
        for (unsigned int i = 0; i < n; i++) {
            double x, y;
            if (!GEOSCoordSeq_getXY(cs, i, &x, &y)) return 0;
            int cur = skel_node(nodes, nn, ncap, x, y);
            if (cur < 0) return 0;
            if (prev >= 0 && prev != cur &&
                !skel_push_edge(edges, ne, ecap, prev, cur, *nodes)) return 0;
            prev = cur;
        }
        return 1;
    }
    int n = GEOSGetNumGeometries(g);
    for (int i = 0; i < n; i++) {
        const GEOSGeometry *sub = GEOSGetGeometryN(g, i);
        if (sub && !skel_collect(sub, nodes, nn, ncap, edges, ne, ecap)) return 0;
    }
    return 1;
}

/* 迭代去除悬挂短枝：反复删除"存在度 1 端点且长度 < 阈值"的边，
 * 直到稳定（长枝主干与交叉处长边保留，交叉处毛刺被清除） */
static void skel_prune(SkelEdge *edges, int ne, const SkelNode *nodes,
                       int nn, double thresh)
{
    if (thresh <= 0.0 || ne == 0 || nn == 0) return;
    int changed = 1;
    while (changed) {
        changed = 0;
        int *deg = calloc((size_t)nn, sizeof(int));
        if (!deg) return;
        for (int i = 0; i < ne; i++)
            if (edges[i].alive) { deg[edges[i].a]++; deg[edges[i].b]++; }
        for (int i = 0; i < ne; i++) {
            if (!edges[i].alive || edges[i].len >= thresh) continue;
            int leaf = deg[edges[i].a] == 1 ? edges[i].a
                     : deg[edges[i].b] == 1 ? edges[i].b : -1;
            if (leaf >= 0) { edges[i].alive = 0; changed = 1; }
        }
        free(deg);
    }
}

/* 幸存边重建为 MultiLineString 后 GEOSLineMerge 合并共线段，全空返回 NULL */
static GEOSGeometry *skel_rebuild(const SkelEdge *edges, int ne,
                                  const SkelNode *nodes)
{
    int kept = 0;
    for (int i = 0; i < ne; i++)
        if (edges[i].alive) kept++;
    if (kept == 0) return NULL;
    GEOSGeometry **parts = calloc((size_t)kept, sizeof(GEOSGeometry *));
    if (!parts) return NULL;
    int k = 0, bad = 0;
    for (int i = 0; i < ne && !bad; i++) {
        if (!edges[i].alive) continue;
        GEOSCoordSequence *cs = GEOSCoordSeq_create(2, 2);
        if (!cs || !GEOSCoordSeq_setXY(cs, 0, nodes[edges[i].a].x, nodes[edges[i].a].y) ||
            !GEOSCoordSeq_setXY(cs, 1, nodes[edges[i].b].x, nodes[edges[i].b].y)) {
            if (cs) GEOSCoordSeq_destroy(cs);
            bad = 1;
            break;
        }
        parts[k] = GEOSGeom_createLineString(cs);
        if (!parts[k]) { bad = 1; break; }
        k++;
    }
    GEOSGeometry *out = NULL;
    if (!bad) {
        GEOSGeometry *ml = GEOSGeom_createCollection(GEOS_MULTILINESTRING,
                                                     parts, (unsigned int)kept);
        if (ml) {
            out = GEOSLineMerge(ml);
            GEOSGeom_destroy(ml);
        } else {
            bad = 1;
        }
    }
    if (bad) {
        for (int i = 0; i < k; i++) GEOSGeom_destroy(parts[i]);
        return NULL;
    }
    free(parts);
    return out;
}

/* 对 Voronoi 近似骨架做剪枝平滑：去悬挂短枝 + 合并共线段。
 * 失败或剪空时返回 NULL（调用方退回未剪枝结果）。 */
static GEOSGeometry *skeleton_prune(const GEOSGeometry *geom, double thresh)
{
    SkelNode *nodes = NULL;
    SkelEdge *edges = NULL;
    int nn = 0, ncap = 0, ne = 0, ecap = 0;
    GEOSGeometry *out = NULL;
    if (skel_collect(geom, &nodes, &nn, &ncap, &edges, &ne, &ecap)) {
        skel_prune(edges, ne, nodes, nn, thresh);
        out = skel_rebuild(edges, ne, nodes);
    }
    free(nodes);
    free(edges);
    return out;
}

/* 剪枝阈值：显式 tolerance > 0 直接采用；否则默认取输入面包围盒对角线的
 * 2%（经验值：只清除交叉处/顶点簇生成的毛刺，不动主干长枝） */
static double skeleton_prune_threshold(const GEOSGeometry *geom, double tolerance)
{
    if (tolerance > 0.0) return tolerance;
    double xmin = 0, xmax = 0, ymin = 0, ymax = 0;
    if (GEOSGeom_getXMin(geom, &xmin) && GEOSGeom_getXMax(geom, &xmax) &&
        GEOSGeom_getYMin(geom, &ymin) && GEOSGeom_getYMax(geom, &ymax)) {
        double dx = xmax - xmin, dy = ymax - ymin;
        return 0.02 * sqrt(dx * dx + dy * dy);
    }
    return 0.0;
}

/**
 * @brief 计算几何对象的骨架线(Medial Axis/Straight Skeleton)
 * @param geom 输入几何对象(多边形)
 * @param tolerance 容差(>0 时同时作为悬挂短枝剪枝阈值；0 用内置默认)
 * @return GeometryResult 包含骨架线的结果
 */
GeometryResult spatial_skeleton(const GEOSGeometry *geom, double tolerance) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }

    // 使用Voronoi图近似骨架线
    GeometryResult points = spatial_extract_unique_points(geom);
    if (points.error_code != 0) {
        return points;
    }

    GeometryResult voronoi = spatial_voronoi_diagram(points.geom, tolerance, 1, geom);
    GEOSGeom_destroy(points.geom);

    // 裁剪到多边形内部，再剪枝平滑（去悬挂短枝 + 合并共线段）
    if (voronoi.error_code == 0) {
        GeometryResult inter = spatial_intersection(voronoi.geom, geom);
        GEOSGeom_destroy(voronoi.geom);
        if (inter.error_code == 0 && inter.geom) {
            GEOSGeometry *pruned = skeleton_prune(
                inter.geom, skeleton_prune_threshold(geom, tolerance));
            if (pruned) {
                GEOSGeom_destroy(inter.geom);
                return create_result(pruned, 0, NULL);
            }
            /* 剪枝异常时退回未剪枝结果 */
        }
        return inter;
    }

    return voronoi;
}

/**
 * @brief 创建2D平移变换矩阵
 * @param dx X方向平移量
 * @param dy Y方向平移量
 * @return AffineMatrix2D 变换矩阵
 */
AffineMatrix2D affine_translate_2d(double dx, double dy) {
    AffineMatrix2D mat = {{
        1.0, 0.0,   // a, b
        0.0, 1.0,   // d, e
        dx,  dy    // xoff, yoff
    }};
    return mat;
}

/**
 * @brief 创建2D旋转变换矩阵
 * @param angle 旋转角度(弧度)
 * @param cx 旋转中心X
 * @param cy 旋转中心Y
 * @return AffineMatrix2D 变换矩阵
 */
AffineMatrix2D affine_rotate_2d(double angle, double cx, double cy) {
    double cos_a = cos(angle);
    double sin_a = sin(angle);
    
    AffineMatrix2D mat = {{
        cos_a, -sin_a,
        sin_a,  cos_a,
        cx - cx*cos_a + cy*sin_a, cy - cx*sin_a - cy*cos_a
    }};
    return mat;
}

/**
 * @brief 创建2D缩放变换矩阵
 * @param sx X方向缩放因子
 * @param sy Y方向缩放因子
 * @param cx 缩放中心X
 * @param cy 缩放中心Y
 * @return AffineMatrix2D 变换矩阵
 */
AffineMatrix2D affine_scale_2d(double sx, double sy, double cx, double cy) {
    AffineMatrix2D mat = {{
        sx,  0.0,
        0.0, sy,
        cx - cx*sx, cy - cy*sy
    }};
    return mat;
}

/**
 * @brief 应用2D仿射变换到几何对象
 * @param geom 输入几何对象
 * @param mat 变换矩阵
 * @return GeometryResult 包含变换后几何对象的结果
 */
GeometryResult spatial_affine_transform_2d(const GEOSGeometry *geom,
                                          const AffineMatrix2D *mat) {
    if (!geom || !mat) {
        return create_result(NULL, -1, "参数无效");
    }

    /* 递归遍历几何逐顶点应用矩阵，保留类型/维度（Z 分量不参与矩阵） */
    GEOSGeometry *out = affine_apply(geom, mat);
    if (!out) {
        return create_result(NULL, -1, "仿射变换失败");
    }
    return create_result(out, 0, NULL);
}

/**
 * @brief 获取几何对象的坐标序列
 * @param geom 输入几何对象
 * @return CoordinateSequence* 坐标序列，失败返回NULL
 */
CoordinateSequence* geometry_get_coordinates(const GEOSGeometry *geom) {
    if (!geom) return NULL;
    
    const GEOSCoordSequence *geos_cs = GEOSGeom_getCoordSeq(geom);
    if (!geos_cs) {
        // 对于复杂几何，需要递归提取
        return NULL; // 简化处理
    }
    
    return from_geos_coordinate_sequence(geos_cs);
}

/**
 * @brief 从坐标序列创建几何对象
 * @param cs 坐标序列
 * @param type 几何类型ID
 * @return GeometryResult 包含几何对象的结果
 */
GeometryResult geometry_create_from_coordinates(const CoordinateSequence *cs, 
                                               int type) {
    if (!cs) {
        return create_result(NULL, -1, "坐标序列为空");
    }
    
    switch (type) {
        case GEOS_POINT:
            if (cs->size != 1) {
                return create_result(NULL, -1, "点几何必须只有1个坐标");
            }
            return geometry_create_point(cs->x[0], cs->y[0], 
                                        (cs->dim>=3)?cs->z[0]:0.0,
                                        (cs->dim==4)?cs->m[0]:0.0, cs->dim);
            
        case GEOS_LINESTRING:
            return geometry_create_linestring(cs);
            
        case GEOS_LINEARRING:
            return geometry_create_linearring(cs);
            
        default:
            return create_result(NULL, -1, "不支持的几何类型");
    }
}

/**
 * @brief 检查几何对象是否有效
 * @param geom 几何对象
 * @return int 1-有效, 0-无效, -1-错误
 */
int geometry_is_valid(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    char result = GEOSisValid(geom);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 获取几何对象无效原因
 * @param geom 几何对象
 * @return char* 无效原因字符串，调用者需释放，有效或错误返回NULL
 */
char* geometry_validity_reason(const GEOSGeometry *geom) {
    if (!geom) return NULL;
    
    char *reason = GEOSisValidReason(geom);
    if (!reason || strcmp(reason, "Valid Geometry") == 0) {
        GEOSFree(reason);
        return NULL;
    }
    
    return reason;
}

/**
 * @brief 修复无效几何对象
 * @param geom 输入几何对象
 * @return GeometryResult 包含修复后几何对象的结果
 */
GeometryResult geometry_make_valid(const GEOSGeometry *geom) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    GEOSGeometry *fixed = GEOSMakeValid(geom);
    if (!fixed) {
        return create_result(NULL, -1, "修复几何对象失败");
    }
    
    return create_result(fixed, 0, NULL);
}

/**
 * @brief 规范化几何对象(去除重复点等)
 * @param geom 输入几何对象
 * @return GeometryResult 包含规范化后几何对象的结果
 */
GeometryResult geometry_normalize(const GEOSGeometry *geom) {
    if (!geom) {
        return create_result(NULL, -1, "输入几何对象为空");
    }
    
    int ret = GEOSNormalize((GEOSGeometry*)geom); GEOSGeometry *norm = (ret == 0) ? GEOSGeom_clone(geom) : NULL;
    if (!norm) {
        return create_result(NULL, -1, "规范化失败");
    }
    
    return create_result(norm, 0, NULL);
}

/**
 * @brief 检查几何对象是否简单(无自交)
 * @param geom 几何对象
 * @return int 1-简单, 0-不简单, -1-错误
 */
int geometry_is_simple(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    char result = GEOSisSimple(geom);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 检查几何对象是否为空
 * @param geom 几何对象
 * @return int 1-空, 0-非空, -1-错误
 */
int geometry_is_empty(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    char result = GEOSisEmpty(geom);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 检查几何对象是否闭合(线串首尾相连)
 * @param geom 几何对象
 * @return int 1-闭合, 0-不闭合, -1-错误或非线串
 */
int geometry_is_closed(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    char result = GEOSisClosed(geom);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 检查几何对象是否为环
 * @param geom 几何对象
 * @return int 1-是环, 0-不是, -1-错误
 */
int geometry_is_ring(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    char result = GEOSisRing(geom);
    return (result == 2) ? -1 : (int)result;
}

/**
 * @brief 获取几何对象类型名称
 * @param geom 几何对象
 * @return const char* 类型名称(如"Point", "LineString")，不要释放
 */
const char* geometry_type_name(const GEOSGeometry *geom) {
    if (!geom) return "Unknown";
    
    return GEOSGeomType(geom);
}

/**
 * @brief 获取几何对象维度(点0,线1,面2)
 * @param geom 几何对象
 * @return int 维度值，错误返回-1
 */
int geometry_dimension(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    int dim = GEOSGeom_getDimensions(geom);
    return dim;
}

/**
 * @brief 获取几何对象坐标维度(2,3,4)
 * @param geom 几何对象
 * @return int 坐标维度，错误返回-1
 */
int geometry_coordinate_dimension(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    return GEOSGeom_getCoordinateDimension(geom);
}

/* 需求 108：面要素环的首尾坐标重复（WKT 闭合环多写一个点），
 * GEOSGetNumCoordinates 返回的是坐标总数，多边形顶点数会恰好多 1/环。
 * 逐环判定首尾重合并扣除，返回真实顶点数；点/线维持坐标数语义 */
static int count_ring_unique_points(const GEOSGeometry *ring) {
    const GEOSCoordSequence *seq = GEOSGeom_getCoordSeq(ring);
    if (!seq) return 0;
    unsigned int n = 0;
    if (!GEOSCoordSeq_getSize(seq, &n)) return 0;
    if (n > 1) {
        double x0, y0, x1, y1;
        if (GEOSCoordSeq_getX(seq, 0, &x0) && GEOSCoordSeq_getY(seq, 0, &y0) &&
            GEOSCoordSeq_getX(seq, n - 1, &x1) && GEOSCoordSeq_getY(seq, n - 1, &y1) &&
            x0 == x1 && y0 == y1)
            return (int)n - 1;
    }
    return (int)n;
}

static int count_unique_points_rec(const GEOSGeometry *geom) {
    if (!geom) return 0;
    int gid = GEOSGeomTypeId(geom);
    if (gid == GEOS_POLYGON) {
        int total = 0;
        const GEOSGeometry *er = GEOSGetExteriorRing(geom);
        if (er) total += count_ring_unique_points(er);
        int ni = GEOSGetNumInteriorRings(geom);
        for (int i = 0; i < ni; i++) {
            const GEOSGeometry *ir = GEOSGetInteriorRingN(geom, i);
            if (ir) total += count_ring_unique_points(ir);
        }
        return total;
    }
    if (gid == GEOS_MULTIPOLYGON || gid == GEOS_GEOMETRYCOLLECTION) {
        int n = GEOSGetNumGeometries(geom);
        int total = 0;
        for (int i = 0; i < n; i++)
            total += count_unique_points_rec(GEOSGetGeometryN(geom, i));
        return total;
    }
    return GEOSGetNumCoordinates(geom);
}

/**
 * @brief 获取几何对象内的点数
 * @param geom 几何对象
 * @return int 点数，错误返回-1
 */
int geometry_num_points(const GEOSGeometry *geom) {
    if (!geom) return -1;

    return count_unique_points_rec(geom);
}

/**
 * @brief 获取几何对象内的几何体数量(对于集合)
 * @param geom 几何对象
 * @return int 几何体数量，错误返回-1
 */
int geometry_num_geometries(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    return GEOSGetNumGeometries(geom);
}

/**
 * @brief 获取集合中的第n个几何体
 * @param geom 几何集合
 * @param n 索引(0-based)
 * @return GEOSGeometry* 几何体指针(不要释放)，失败返回NULL
 */
const GEOSGeometry* geometry_get_geometry_n(const GEOSGeometry *geom, int n) {
    if (!geom || n < 0) return NULL;
    
    return GEOSGetGeometryN(geom, n);
}

/**
 * @brief 获取多边形的内环数量
 * @param geom 多边形几何
 * @return int 内环数量，错误返回-1
 */
int geometry_num_interior_rings(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    return GEOSGetNumInteriorRings(geom);
}

/**
 * @brief 获取多边形的外环
 * @param geom 多边形几何
 * @return const GEOSGeometry* 外环线串，失败返回NULL
 */
const GEOSGeometry* geometry_exterior_ring(const GEOSGeometry *geom) {
    if (!geom) return NULL;
    
    return GEOSGetExteriorRing(geom);
}

/**
 * @brief 获取多边形的第n个内环
 * @param geom 多边形几何
 * @param n 索引(0-based)
 * @return const GEOSGeometry* 内环线串，失败返回NULL
 */
const GEOSGeometry* geometry_interior_ring_n(const GEOSGeometry *geom, int n) {
    if (!geom || n < 0) return NULL;
    
    return GEOSGetInteriorRingN(geom, n);
}

/**
 * @brief 获取几何对象的SRID(空间参考ID)
 * @param geom 几何对象
 * @return int SRID值，无SRID返回0，错误返回-1
 */
int geometry_get_srid(const GEOSGeometry *geom) {
    if (!geom) return -1;
    
    return GEOSGetSRID(geom);
}

/**
 * @brief 设置几何对象的SRID
 * @param geom 几何对象
 * @param srid SRID值
 */
void geometry_set_srid(GEOSGeometry *geom, int srid) {
    if (!geom) return;
    
    GEOSSetSRID(geom, srid);
}

/**
 * @brief 释放GEOS几何对象
 * @param geom 几何对象指针
 */
void geometry_destroy(GEOSGeometry *geom) {
    if (geom) {
        GEOSGeom_destroy(geom);
    }
}

/**
 * @brief 克隆几何对象
 * @param geom 源几何对象
 * @return GEOSGeometry* 克隆的几何对象，失败返回NULL
 */
GEOSGeometry* geometry_clone(const GEOSGeometry *geom) {
    if (!geom) return NULL;
    
    return GEOSGeom_clone(geom);
}

/**
 * @brief 计算几何对象的WKB表示大小
 * @param geom 几何对象
 * @param include_srid 是否包含SRID
 * @return size_t WKB大小(字节)，错误返回0
 */
size_t geometry_wkb_size(const GEOSGeometry *geom, int include_srid) {
    if (!geom) return 0;
    
    size_t size;
    
    GEOSWKBWriter *writer = GEOSWKBWriter_create();
    GEOSWKBWriter_setIncludeSRID(writer, include_srid);
    
    unsigned char *data = GEOSWKBWriter_write(writer, geom, &size);
    
    GEOSWKBWriter_destroy(writer);
    GEOSFree(data);
    
    return size;
}

/**
 * @brief 几何对象序列化到WKB
 * @param geom 几何对象
 * @param size 输出大小
 * @param include_srid 是否包含SRID
 * @return unsigned char* WKB字节数组，调用者需释放，失败返回NULL
 */
unsigned char* geometry_to_wkb(const GEOSGeometry *geom, size_t *size, 
                              int include_srid) {
    if (!geom || !size) return NULL;
    
    GEOSWKBWriter *writer = GEOSWKBWriter_create();
    if (!writer) return NULL;
    
    GEOSWKBWriter_setIncludeSRID(writer, include_srid);
    GEOSWKBWriter_setFlavor(writer, GEOS_WKB_EXTENDED); // 支持3D/4D
    
    unsigned char *wkb = GEOSWKBWriter_write(writer, geom, size);
    GEOSWKBWriter_destroy(writer);
    
    return wkb;
}

/**
 * @brief 释放GEOS分配的字符串内存
 * @param ptr 指针
 */
void geos_free(void *ptr) {
    GEOSFree(ptr);
}

/**
 * @brief 从KML几何对象创建GEOS几何对象（线程安全版本）
 * @param ctx GEOS上下文句柄
 * @param kmlGeom KML几何对象
 * @return GEOSGeometry* 成功返回GEOS几何对象，否则NULL
 */
GEOSGeometry* createGEOSGeometry(GEOSContextHandle_t ctx, void *kmlGeom)
{
    GEOSGeometry *geom = NULL;
    typedef struct {
        double x, y;
    } KMLCoord2D;
    typedef struct {
        KMLCoord2D *coords;
        int numCoords;
    } KMLRing;
    typedef struct {
        KMLCoord2D *coords;
        int numCoords;
        int geomType;
        KMLRing *rings;
        int numRings;
    } KMLGeometry;

    if (!kmlGeom) {
        return NULL;
    }

    KMLGeometry *kml = (KMLGeometry *)kmlGeom;

    if (kml->geomType == 0) {
        if (kml->numCoords < 1) return NULL;

        GEOSCoordSequence *seq = GEOSCoordSeq_create_r(ctx, 1, 2);
        if (!seq) return NULL;

        GEOSCoordSeq_setX_r(ctx, seq, 0, kml->coords[0].x);
        GEOSCoordSeq_setY_r(ctx, seq, 0, kml->coords[0].y);

        geom = GEOSGeom_createPoint_r(ctx, seq);
        if (!geom) {
            GEOSCoordSeq_destroy_r(ctx, seq);
            return NULL;
        }

    } else if (kml->geomType == 1) {
        if (kml->numCoords < 2) return NULL;

        GEOSCoordSequence *seq = GEOSCoordSeq_create_r(ctx, kml->numCoords, 2);
        if (!seq) return NULL;

        for (int i = 0; i < kml->numCoords; i++) {
            GEOSCoordSeq_setX_r(ctx, seq, i, kml->coords[i].x);
            GEOSCoordSeq_setY_r(ctx, seq, i, kml->coords[i].y);
        }

        geom = GEOSGeom_createLineString_r(ctx, seq);
        if (!geom) {
            GEOSCoordSeq_destroy_r(ctx, seq);
            return NULL;
        }

    } else if (kml->geomType == 2) {
        if (kml->numRings < 1) return NULL;

        KMLRing *outerRing = &kml->rings[0];
        GEOSCoordSequence *outerSeq = GEOSCoordSeq_create_r(ctx, outerRing->numCoords, 2);
        if (!outerSeq) return NULL;

        for (int i = 0; i < outerRing->numCoords; i++) {
            GEOSCoordSeq_setX_r(ctx, outerSeq, i, outerRing->coords[i].x);
            GEOSCoordSeq_setY_r(ctx, outerSeq, i, outerRing->coords[i].y);
        }

        GEOSGeometry *outerLinearRing = GEOSGeom_createLinearRing_r(ctx, outerSeq);
        if (!outerLinearRing) {
            GEOSCoordSeq_destroy_r(ctx, outerSeq);
            return NULL;
        }

        GEOSGeometry **holes = NULL;
        int numHoles = kml->numRings - 1;

        if (numHoles > 0) {
            holes = malloc(sizeof(GEOSGeometry*) * numHoles);
            if (!holes) {
                GEOSGeom_destroy_r(ctx, outerLinearRing);
                return NULL;
            }

            for (int i = 0; i < numHoles; i++) {
                KMLRing *holeRing = &kml->rings[i + 1];
                GEOSCoordSequence *holeSeq = GEOSCoordSeq_create_r(ctx, holeRing->numCoords, 2);
                if (!holeSeq) {
                    for (int j = 0; j < i; j++) {
                        GEOSGeom_destroy_r(ctx, holes[j]);
                    }
                    free(holes);
                    GEOSGeom_destroy_r(ctx, outerLinearRing);
                    return NULL;
                }

                for (int j = 0; j < holeRing->numCoords; j++) {
                    GEOSCoordSeq_setX_r(ctx, holeSeq, j, holeRing->coords[j].x);
                    GEOSCoordSeq_setY_r(ctx, holeSeq, j, holeRing->coords[j].y);
                }

                holes[i] = GEOSGeom_createLinearRing_r(ctx, holeSeq);
                if (!holes[i]) {
                    GEOSCoordSeq_destroy_r(ctx, holeSeq);
                    for (int k = 0; k <= i; k++) {
                        GEOSGeom_destroy_r(ctx, holes[k]);
                    }
                    free(holes);
                    GEOSGeom_destroy_r(ctx, outerLinearRing);
                    return NULL;
                }
            }

            geom = GEOSGeom_createPolygon_r(ctx, outerLinearRing, holes, numHoles);
            free(holes);
        } else {
            geom = GEOSGeom_createPolygon_r(ctx, outerLinearRing, NULL, 0);
        }

        if (!geom) {
            GEOSGeom_destroy_r(ctx, outerLinearRing);
            return NULL;
        }
    }

    return geom;
}

/**
 * @brief 检查两个GEOS几何对象是否相交（线程安全版本）
 * @param ctx GEOS上下文句柄
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 * @return 1-相交，0-不相交，-1-错误
 */
int checkGEOSIntersection(GEOSContextHandle_t ctx, GEOSGeometry *geom1, GEOSGeometry *geom2)
{
    if (!geom1 || !geom2) {
        return -1;
    }

    return GEOSIntersects_r(ctx, geom1, geom2);
}

/**
 * @brief 输出相交点坐标（线程安全版本）
 * @param ctx GEOS上下文句柄
 * @param geom1 第一个几何对象
 * @param geom2 第二个几何对象
 */
void printGEOSIntersectionPoints(GEOSContextHandle_t ctx, GEOSGeometry *geom1, GEOSGeometry *geom2)
{
    GEOSGeometry *intersection = NULL;
    const char *geomType;
    int i, numPoints;
    double x, y;

    intersection = GEOSIntersection_r(ctx, geom1, geom2);
    if (!intersection) {
        fprintf(stderr, "  计算相交失败\n");
        return;
    }

    if (GEOSisEmpty_r(ctx, intersection)) {
        fprintf(stderr, "  相交结果为空\n");
        GEOSGeom_destroy_r(ctx, intersection);
        return;
    }

    geomType = GEOSGeomType_r(ctx, intersection);
    fprintf(stderr, "  相交类型: %s\n", geomType);

    if (strcmp(geomType, "Point") == 0) {
        GEOSCoordSequence *seq = GEOSGeom_getCoordSeq_r(ctx, intersection);
        GEOSCoordSeq_getXY_r(ctx, seq, 0, &x, &y);
        fprintf(stderr, "  相交点: (%.6f, %.6f)\n", x, y);
    } else if (strcmp(geomType, "MultiPoint") == 0) {
        numPoints = GEOSGetNumGeometries_r(ctx, intersection);
        fprintf(stderr, "  相交点数量: %d\n", numPoints);
        for (i = 0; i < numPoints; i++) {
            GEOSGeometry *point = GEOSGetGeometryN_r(ctx, intersection, i);
            GEOSCoordSequence *seq = GEOSGeom_getCoordSeq_r(ctx, point);
            GEOSCoordSeq_getXY_r(ctx, seq, 0, &x, &y);
            fprintf(stderr, "  相交点 %d: (%.6f, %.6f)\n", i + 1, x, y);
        }
    } else if (strcmp(geomType, "LineString") == 0 || strcmp(geomType, "MultiLineString") == 0 ||
               strcmp(geomType, "Polygon") == 0 || strcmp(geomType, "MultiPolygon") == 0) {
        fprintf(stderr, "  相交区域类型: %s\n", geomType);
        double area = 0.0;
        GEOSArea_r(ctx, intersection, &area);
        fprintf(stderr, "  相交面积: %.6f\n", area);
    }

    GEOSGeom_destroy_r(ctx, intersection);
}






