/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* libgeosfun 函数级单元测试（不经 HTTP，直接链接动态库）
 * 覆盖：真 3D 距离/长度/最近点、仿射变换（含段错误回归）、WKB 转换、
 *       frechet/hausdorff、周长等核心纯函数 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <geos_c.h>
#include "geosfun.h"

static int g_pass = 0, g_fail = 0;

#define OK(desc, cond) do { \
    if (cond) { g_pass++; printf("  PASS: %s\n", desc); } \
    else      { g_fail++; printf("  FAIL: %s\n", desc); } } while (0)

#define NEAR(a, b) (fabs((a) - (b)) < 1e-6)

static GEOSGeometry *G(const char *wkt)
{
    GEOSWKTReader *r = GEOSWKTReader_create();
    GEOSGeometry *g = r ? GEOSWKTReader_read(r, wkt) : NULL;
    GEOSWKTReader_destroy(r);
    return g;
}

/* 取点几何坐标（输出 x/y/z，2D 时 z=0） */
static int P(const GEOSGeometry *g, double *x, double *y, double *z)
{
    const GEOSCoordSequence *cs = GEOSGeom_getCoordSeq(g);
    if (!cs) return 0;
    if (GEOSGeom_getCoordinateDimension(g) >= 3)
        return GEOSCoordSeq_getXYZ(cs, 0, x, y, z) == 1;
    *z = 0.0;
    return GEOSCoordSeq_getXY(cs, 0, x, y) == 1;
}

static void test_distance_3d(void)
{
    printf("== spatial_distance_3d ==\n");
    GEOSGeometry *a = G("POINT Z (0 0 0)");
    GEOSGeometry *b = G("POINT Z (3 4 12)");
    OK("POINT Z 对 POINT Z 距离=13", NEAR(spatial_distance_3d(a, b), 13.0));
    OK("对称性一致", NEAR(spatial_distance_3d(b, a), 13.0));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    a = G("POINT (0 0)");
    b = G("POINT (3 4)");
    OK("2D 输入退化为 2D 距离=5", NEAR(spatial_distance_3d(a, b), 5.0));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    a = G("LINESTRING Z (0 0 0, 10 0 0)");
    b = G("POINT Z (5 0 7)");
    OK("线-点最近处取 Z，距离=7", NEAR(spatial_distance_3d(a, b), 7.0));
    OK("空指针返回 -1", spatial_distance_3d(NULL, b) < 0);
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    /* 线段中点 Z 插值（旧实现取最近顶点 Z 会得 92） */
    a = G("LINESTRING Z (0 0 0, 8 0 8)");
    b = G("POINT Z (5 0 100)");
    OK("线段中点 Z 插值，距离=95", NEAR(spatial_distance_3d(a, b), 95.0));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    /* 面边界中点 Z 插值：最近点 (5,0) 落在底边 (0 0 0)-(10 0 10) 上 z=5 */
    a = G("POLYGON Z ((0 0 0, 10 0 10, 10 10 10, 0 10 0, 0 0 0))");
    b = G("POINT Z (5 -5 20)");
    OK("面边界中点 Z 插值，距离=√250", NEAR(spatial_distance_3d(a, b), 15.811388300841896));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);
}

static void test_length_3d(void)
{
    printf("== spatial_length_3d ==\n");
    GEOSGeometry *g = G("LINESTRING Z (0 0 0, 3 4 12)");
    OK("LINESTRING Z 长度=13", NEAR(spatial_length_3d(g), 13.0));
    GEOSGeom_destroy(g);

    g = G("LINESTRING (0 0, 3 4)");
    OK("2D 线长度=5", NEAR(spatial_length_3d(g), 5.0));
    GEOSGeom_destroy(g);

    g = G("MULTILINESTRING Z ((0 0 0, 1 0 0), (0 0 0, 0 1 0))");
    OK("MULTILINESTRING Z 长度求和=2", NEAR(spatial_length_3d(g), 2.0));
    GEOSGeom_destroy(g);

    g = G("POLYGON ((0 0, 1 0, 1 1, 0 1, 0 0))");
    OK("面类型返回 -1", spatial_length_3d(g) < 0);
    GEOSGeom_destroy(g);
}

static void test_nearest_3d(void)
{
    printf("== spatial_nearest_points_3d ==\n");
    GEOSGeometry *a = G("LINESTRING Z (0 0 0, 10 0 0)");
    GEOSGeometry *b = G("POINT Z (5 3 4)");
    DistanceResult r = spatial_nearest_points_3d(a, b);
    OK("计算成功", r.error_code == 0);
    OK("距离=5", NEAR(r.distance, 5.0));
    OK("最近点 x1=5", NEAR(r.x1, 5.0));
    OK("z1=0（线顶点高程）", NEAR(r.z1, 0.0));
    OK("z2=4", NEAR(r.z2, 4.0));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    a = G("POINT (0 0)");
    b = G("POINT (3 4)");
    r = spatial_nearest_points_3d(a, b);
    OK("2D 点对距离=5", r.error_code == 0 && NEAR(r.distance, 5.0));
    OK("2D 输出 z=0", NEAR(r.z1, 0.0) && NEAR(r.z2, 0.0));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    /* 垂足 Z 按线段插值：垂足 (5,0) 在 (0 0 0)-(8 0 8) 上 z=5 */
    a = G("LINESTRING Z (0 0 0, 8 0 8)");
    b = G("POINT Z (5 3 4)");
    r = spatial_nearest_points_3d(a, b);
    OK("垂足 Z 插值 z1=5", r.error_code == 0 && NEAR(r.z1, 5.0));
    OK("插值后距离=√10", NEAR(r.distance, 3.1622776601683795));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);
}

static void test_skeleton(void)
{
    printf("== spatial_skeleton ==\n");
    /* T 形面：横杠 10x2 + 竖杆 2x6，验证剪枝平滑后仍有骨架 */
    GEOSGeometry *g = G("POLYGON ((0 0, 10 0, 10 2, 6 2, 6 8, 4 8, 4 2, 0 2, 0 0))");
    GeometryResult r = spatial_skeleton(g, 0.0);
    OK("T 形面骨架生成成功", r.error_code == 0 && r.geom != NULL);
    if (r.geom) {
        int t = GEOSGeomTypeId(r.geom);
        OK("结果为线类型", t == GEOS_LINESTRING || t == GEOS_MULTILINESTRING);
        double l1 = spatial_length_2d(r.geom);
        OK("骨架非空", l1 > 0.0);

        /* tolerance 极小 = 基本不剪枝；剪枝版总长不大于未剪枝版 */
        GeometryResult raw = spatial_skeleton(g, 1e-9);
        OK("未剪枝版本成功", raw.error_code == 0 && raw.geom != NULL);
        if (raw.geom) {
            OK("剪枝后总长 <= 未剪枝",
               spatial_length_2d(raw.geom) >= l1 - 1e-9);
            GEOSGeom_destroy(raw.geom);
        }
        GEOSGeom_destroy(r.geom);
    }
    GEOSGeom_destroy(g);

    OK("空输入报错", spatial_skeleton(NULL, 0.0).error_code != 0);
}

static void test_affine(void)
{
    printf("== spatial_affine_transform_2d ==\n");
    GEOSGeometry *g, *out;
    AffineMatrix2D m;
    double x, y, z;

    /* 平移（历史段错误回归用例） */
    g = G("POINT (1 2)");
    memset(&m, 0, sizeof(m));
    m.m[0] = m.m[3] = 1.0; m.m[4] = 10; m.m[5] = 20;
    out = spatial_affine_transform_2d(g, &m).geom;
    OK("translate 点变换成功", out != NULL);
    if (out) {
        P(out, &x, &y, &z);
        OK("translate 结果 (11 22)", NEAR(x, 11) && NEAR(y, 22));
        GEOSGeom_destroy(out);
    }
    GEOSGeom_destroy(g);

    /* 旋转 180 度 */
    g = G("POINT (1 2)");
    memset(&m, 0, sizeof(m));
    m.m[0] = -1.0; m.m[3] = -1.0;
    out = spatial_affine_transform_2d(g, &m).geom;
    if (out) {
        P(out, &x, &y, &z);
        OK("rotate 180 对折 (-1 -2)", NEAR(x, -1) && NEAR(y, -2));
        GEOSGeom_destroy(out);
    } else OK("rotate 180 对折 (-1 -2)", 0);
    GEOSGeom_destroy(g);

    /* 旋转 90 度（cos90 有浮点误差，用 1e-6 容差） */
    g = G("POINT (1 0)");
    {
        const double rad = 90.0 * 3.14159265358979323846 / 180.0;
        memset(&m, 0, sizeof(m));
        m.m[0] = cos(rad); m.m[1] = -sin(rad);
        m.m[2] = sin(rad); m.m[3] = cos(rad);
    }
    out = spatial_affine_transform_2d(g, &m).geom;
    if (out) {
        P(out, &x, &y, &z);
        OK("rotate 90 (1 0)->(0 1)", NEAR(x, 0) && NEAR(y, 1));
        GEOSGeom_destroy(out);
    } else OK("rotate 90 (1 0)->(0 1)", 0);
    GEOSGeom_destroy(g);

    /* 缩放绕参考点 + 保持有效性 */
    g = G("POLYGON ((0 0, 1 0, 1 1, 0 1, 0 0))");
    memset(&m, 0, sizeof(m));
    m.m[0] = 2; m.m[3] = 3;
    m.m[4] = 1 - 1 * 2; m.m[5] = 1 - 1 * 3;   /* 绕 (1,1) 缩放 */
    out = spatial_affine_transform_2d(g, &m).geom;
    if (out) {
        double area = 0, cx = 0, cy = 0;
        OK("缩放后面有效", geometry_is_valid(out) == 1);
        char *wkt = geometry_to_wkt(out, DIM_2D, 8);
        GEOSGeometry *chk = G(wkt ? wkt : "POINT EMPTY");
        if (chk) {
            area = spatial_area_2d(chk);
            GeometryResult c = spatial_centroid(chk);
            if (c.geom) {
                P(c.geom, &cx, &cy, &z);
                GEOSGeom_destroy(c.geom);
            }
            GEOSGeom_destroy(chk);
        }
        geos_free(wkt);
        OK("绕参考点缩放面积=6", NEAR(area, 6.0));
        /* 质心 (0.5,0.5) 按映射 x'=2x-1, y'=3y-2 移至 (0,-0.5) */
        OK("质心按仿射映射至 (0 -0.5)", NEAR(cx, 0.0) && NEAR(cy, -0.5));
        GEOSGeom_destroy(out);
    } else OK("绕参考点缩放（面积/质心）", 0);
    GEOSGeom_destroy(g);

    /* 带孔多边形旋转：面积不变（刚体变换不变量） */
    g = G("POLYGON ((0 0, 8 0, 8 8, 0 8, 0 0), (2 2, 4 2, 4 4, 2 4, 2 2))");
    memset(&m, 0, sizeof(m));
    {
        const double rad = 45.0 * 3.14159265358979323846 / 180.0;
        m.m[0] = cos(rad); m.m[1] = -sin(rad);
        m.m[2] = sin(rad); m.m[3] = cos(rad);
    }
    out = spatial_affine_transform_2d(g, &m).geom;
    if (out) {
        double area = spatial_area_2d(out);
        OK("带孔面旋转后有效", geometry_is_valid(out) == 1);
        OK("刚体旋转面积不变=60", NEAR(area, 60.0));
        OK("旋转后维度保持 2D", GEOSGeom_getCoordinateDimension(out) == 2);
        GEOSGeom_destroy(out);
    } else OK("带孔面旋转", 0);
    GEOSGeom_destroy(g);

    /* MULTIPOINT 与 3D 维度保持 */
    g = G("MULTIPOINT ((1 1), (3 1))");
    memset(&m, 0, sizeof(m));
    m.m[0] = m.m[3] = 1.0; m.m[4] = 1; m.m[5] = 0;
    out = spatial_affine_transform_2d(g, &m).geom;
    if (out) {
        OK("MULTIPOINT 子几何数=2", geometry_num_geometries(out) == 2);
        GEOSGeom_destroy(out);
    } else OK("MULTIPOINT 子几何数=2", 0);
    GEOSGeom_destroy(g);

    g = G("LINESTRING Z (0 0 5, 1 1 6)");
    memset(&m, 0, sizeof(m));
    m.m[0] = m.m[3] = 1.0; m.m[4] = 1; m.m[5] = 1;
    out = spatial_affine_transform_2d(g, &m).geom;
    if (out) {
        OK("3D 线变换后保持 Z 维度", GEOSGeom_getCoordinateDimension(out) == 3);
        GEOSGeom_destroy(out);
    } else OK("3D 线变换后保持 Z 维度", 0);
    GEOSGeom_destroy(g);

    /* 参数校验 */
    g = G("POINT (0 0)");
    OK("NULL 矩阵返回错误", spatial_affine_transform_2d(g, NULL).error_code != 0);
    GEOSGeom_destroy(g);
}

static void test_wkb(void)
{
    printf("== spatial_to_wkb_hex / geometry_from_wkb ==\n");
    GEOSGeometry *g = G("POINT (1 2)");
    char *hex = spatial_to_wkb_hex(g);
    OK("WKB hex 生成", hex && strlen(hex) >= 40);
    OK("WKB hex 为大写十六进制", hex && strspn(hex, "0123456789ABCDEF") == strlen(hex));

    if (hex) {
        size_t blen = strlen(hex) / 2;
        unsigned char *buf = malloc(blen);
        for (size_t i = 0; i < blen; i++) {
            unsigned v;
            sscanf(hex + i * 2, "%2x", &v);
            buf[i] = (unsigned char)v;
        }
        GeometryResult r = geometry_from_wkb(buf, blen);
        OK("WKB 还原成功", r.error_code == 0);
        if (r.error_code == 0) {
            char *wkt = geometry_to_wkt(r.geom, DIM_2D, 8);
            OK("还原为 POINT (1 2)", wkt && strstr(wkt, "POINT") && strstr(wkt, "1") && strstr(wkt, "2"));
            if (wkt) geos_free(wkt);
            GEOSGeom_destroy(r.geom);
        }
        free(buf);
        geos_free(hex);
    } else OK("WKB 还原成功", 0);
    GEOSGeom_destroy(g);

    OK("空几何 WKB 返回 NULL", spatial_to_wkb_hex(NULL) == NULL);
}

static void test_others(void)
{
    printf("== frechet / hausdorff / perimeter ==\n");
    GEOSGeometry *a = G("POINT (0 0)");
    GEOSGeometry *b = G("POINT (3 4)");
    OK("frechet 点对=5", NEAR(spatial_frechet_distance(a, b, 0.0), 5.0));
    OK("frechet 密化=5", NEAR(spatial_frechet_distance(a, b, 0.5), 5.0));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    a = G("LINESTRING (0 0, 2 0)");
    b = G("LINESTRING (0 0, 2 2)");
    OK("hausdorff=2", NEAR(spatial_hausdorff_distance(a, b, 0.0), 2.0));
    OK("hausdorff 密化=2", NEAR(spatial_hausdorff_distance(a, b, 0.5), 2.0));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    /* 轨迹差异：整体偏离（ hausdorff 不考虑走向顺序） */
    a = G("LINESTRING (0 0, 10 0)");
    b = G("LINESTRING (0 0, 5 5, 10 0)");
    OK("轨迹偏离弧 hausdorff=5", NEAR(spatial_hausdorff_distance(a, b, 0.0), 5.0));
    OK("轨迹偏离弧 frechet=√50", NEAR(spatial_frechet_distance(a, b, 0.0), 7.0710678118654755));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    /* 走向顺序语义：反向轨迹 hausdorff=0（点集相同）但 frechet=10（顺序敏感） */
    a = G("LINESTRING (0 0, 10 0)");
    b = G("LINESTRING (10 0, 0 0)");
    OK("反向轨迹 hausdorff=0", NEAR(spatial_hausdorff_distance(a, b, 0.0), 0.0));
    OK("反向轨迹 frechet=10", NEAR(spatial_frechet_distance(a, b, 0.0), 10.0));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    a = G("POLYGON ((0 0, 6 0, 6 6, 0 6, 0 0), (2 2, 4 2, 4 4, 2 4, 2 2))");
    OK("带内环周长=32", NEAR(spatial_perimeter_2d(a), 32.0));
    GEOSGeom_destroy(a);
}

static void test_measure_2d(void)
{
    printf("== 2D 距离/最近点/长度/面积/周长 ==\n");
    GEOSGeometry *a = G("POINT (0 0)");
    GEOSGeometry *b = G("POINT (3 4)");
    OK("2D 点对距离=5", NEAR(spatial_distance_2d(a, b), 5.0));
    OK("2D 距离对称性", NEAR(spatial_distance_2d(b, a), 5.0));
    OK("2D 距离空指针=-1", spatial_distance_2d(NULL, b) < 0);
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    /* 最近点对：点到线段垂足落在线端 */
    a = G("POINT (10 10)");
    b = G("LINESTRING (0 0, 10 0)");
    DistanceResult r = spatial_nearest_points_2d(a, b);
    OK("线-点最近点对距离=10", r.error_code == 0 && NEAR(r.distance, 10.0));
    OK("最近点对坐标命中 (10,0)", NEAR(r.x2, 10.0) && NEAR(r.y2, 0.0));
    r = spatial_nearest_points_2d(a, NULL);
    OK("最近点对空指针报错", r.error_code != 0);
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    /* nearest_3d 线-点 Z：垂足取线上 Z */
    a = G("LINESTRING Z (0 0 0, 3 4 12)");
    b = G("POINT Z (3 4 19)");
    r = spatial_nearest_points_3d(a, b);
    OK("3D 线-点最近距离=7", r.error_code == 0 && NEAR(r.distance, 7.0));
    OK("3D 最近点取线上 Z=12", NEAR(r.z1, 12.0));
    GEOSGeom_destroy(a); GEOSGeom_destroy(b);

    a = G("LINESTRING (0 0, 3 4, 3 10)");
    OK("2D 折线长度=11", NEAR(spatial_length_2d(a), 11.0));
    OK("线周长=长度 11", NEAR(spatial_perimeter_2d(a), 11.0));
    OK("线面积=0", NEAR(spatial_area_2d(a), 0.0));
    OK("长度空指针=-1", spatial_length_2d(NULL) < 0);
    GEOSGeom_destroy(a);

    a = G("POLYGON ((0 0, 6 0, 6 6, 0 6, 0 0), (2 2, 4 2, 4 4, 2 4, 2 2))");
    OK("带内环面积=32", NEAR(spatial_area_2d(a), 32.0));
    OK("带内环周长=32", NEAR(spatial_perimeter_2d(a), 32.0));
    GEOSGeom_destroy(a);

    a = G("MULTIPOLYGON (((0 0, 1 0, 1 1, 0 1, 0 0)), ((0 0, 2 0, 2 2, 0 2, 0 0)))");
    OK("MultiPolygon 面积求和=5", NEAR(spatial_area_2d(a), 5.0));
    OK("MultiPolygon 周长求和=12", NEAR(spatial_perimeter_2d(a), 12.0));
    GEOSGeom_destroy(a);
}

int main(void)
{
    if (geos_init() != 0) {
        fprintf(stderr, "GEOS 初始化失败\n");
        return 2;
    }
    printf("== libgeosfun 单元测试 ==\n");
    test_distance_3d();
    test_length_3d();
    test_nearest_3d();
    test_affine();
    test_wkb();
    test_others();
    test_measure_2d();
    test_skeleton();
    geos_cleanup();

    printf("----\n");
    printf("t_unit_geosfun 汇总: PASS=%d FAIL=%d\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
