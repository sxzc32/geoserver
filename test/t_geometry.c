/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* 测试 POST /api/geos/geometry（同步几何：量值/构造/谓词/双几何 + 负例） */
#include <string.h>
#include "testlib.h"

static void geo(const char *payload) { http("POST", "/api/geos/geometry", payload); }

int main(void)
{
    t_init();
    printf("== 量值 ==\n");
    geo("{\"op\":\"type\",\"wkt\":\"POINT(1 2)\"}");
    check_code("type 返回 200", 200);
    check("type=Point", "Point", jget("text"));

    geo("{\"op\":\"num_points\",\"wkt\":\"LINESTRING(0 0,1 1,2 2)\"}");
    check_int("num_points=3", 3, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"area\",\"wkt\":\"POLYGON((0 0,4 0,4 4,0 4,0 0))\"}");
    check_int("area=16", 16, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"length\",\"wkt\":\"LINESTRING(0 0,3 4)\"}");
    check_int("length=5", 5, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"perimeter\",\"wkt\":\"POLYGON((0 0,4 0,4 4,0 4,0 0))\"}");
    check_int("perimeter=16", 16, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"perimeter\",\"wkt\":\"POLYGON((0 0,6 0,6 6,0 6,0 0),(2 2,4 2,4 4,2 4,2 2))\"}");
    check_int("带内环 perimeter=24+8=32", 32, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"perimeter\",\"wkt\":\"MULTIPOLYGON(((0 0,1 0,1 1,0 1,0 0)),((5 5,8 5,8 8,5 8,5 5)))\"}");
    check_int("multipolygon perimeter=4+12=16", 16, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"perimeter\",\"wkt\":\"LINESTRING(0 0,3 4)\"}");
    check_int("线 perimeter=5", 5, atol(jget("value") ? jget("value") : "-1"));

    printf("== 构造 ==\n");
    geo("{\"op\":\"buffer\",\"wkt\":\"POINT(0 0)\",\"distance\":1,\"quadsegs\":8}");
    check_code("buffer 返回 200", 200);
    check_contains("buffer 生成 POLYGON", "POLYGON");

    geo("{\"op\":\"buffer\",\"wkt\":\"LINESTRING(0 0,10 0)\",\"distance\":2,\"cap\":\"flat\"}");
    check_contains("buffer cap=flat 生成矩形", "POLYGON");

    geo("{\"op\":\"envelope\",\"wkt\":\"LINESTRING(0 0,5 3)\"}");
    check_contains("envelope 生成 POLYGON", "POLYGON");

    geo("{\"op\":\"centroid\",\"wkt\":\"POLYGON((0 0,10 0,10 10,0 10,0 0))\"}");
    check_contains("centroid 为 (5 5)", "5 5");

    geo("{\"op\":\"convex_hull\",\"wkt\":\"MULTIPOINT((0 0),(4 0),(2 3),(2 1))\"}");
    check_contains("convex_hull 生成面", "POLYGON");

    geo("{\"op\":\"simplify\",\"wkt\":\"LINESTRING(0 0,0.5 0.01,1 0,1.5 0.01,2 0)\",\"tolerance\":0.1}");
    check_code("simplify 返回 200", 200);

    geo("{\"op\":\"make_valid\",\"wkt\":\"POLYGON((0 0,2 2,2 0,0 2,0 0))\"}");
    check_code("make_valid 返回 200", 200);

    printf("== 谓词 ==\n");
    geo("{\"op\":\"intersects\",\"wkt\":\"POLYGON((0 0,2 0,2 2,0 2,0 0))\",\"wkt2\":\"POINT(1 1)\"}");
    check("intersects=true", "true", jget("bool"));

    geo("{\"op\":\"contains\",\"wkt\":\"POLYGON((0 0,2 0,2 2,0 2,0 0))\",\"wkt2\":\"POINT(5 5)\"}");
    check("contains=false", "false", jget("bool"));

    geo("{\"op\":\"within\",\"wkt\":\"POINT(1 1)\",\"wkt2\":\"POLYGON((0 0,2 0,2 2,0 2,0 0))\"}");
    check("within=true", "true", jget("bool"));

    geo("{\"op\":\"is_valid\",\"wkt\":\"POLYGON((0 0,2 2,2 0,0 2,0 0))\"}");
    check("自交多边形 is_valid=false", "false", jget("bool"));

    printf("== 双几何 ==\n");
    geo("{\"op\":\"distance\",\"wkt\":\"POINT(0 0)\",\"wkt2\":\"POINT(3 4)\"}");
    check_int("distance=5", 5, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"intersection\",\"wkt\":\"POLYGON((0 0,2 0,2 2,0 2,0 0))\",\"wkt2\":\"POLYGON((1 1,3 1,3 3,1 3,1 1))\"}");
    check_contains("intersection 为面", "POLYGON");

    geo("{\"op\":\"union\",\"wkt\":\"POLYGON((0 0,1 0,1 1,0 1,0 0))\",\"wkt2\":\"POLYGON((1 0,2 0,2 1,1 1,1 0))\"}");
    check_code("union 返回 200", 200);

    geo("{\"op\":\"difference\",\"wkt\":\"POLYGON((0 0,2 0,2 2,0 2,0 0))\",\"wkt2\":\"POLYGON((1 0,3 0,3 1,1 1,1 0))\"}");
    check_code("difference 返回 200", 200);

    geo("{\"op\":\"sym_difference\",\"wkt\":\"POLYGON((0 0,1 0,1 1,0 1,0 0))\",\"wkt2\":\"POLYGON((1 0,2 0,2 1,1 1,1 0))\"}");
    check_code("sym_difference 返回 200", 200);

    printf("== 扩展量算 ==\n");
    geo("{\"op\":\"hausdorff\",\"wkt\":\"LINESTRING(0 0,2 0)\",\"wkt2\":\"LINESTRING(0 0,2 2)\"}");
    check_int("hausdorff=2", 2, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"frechet\",\"wkt\":\"POINT(0 0)\",\"wkt2\":\"POINT(3 4)\"}");
    check_int("frechet=5", 5, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"distance_3d\",\"wkt\":\"POINT Z (0 0 0)\",\"wkt2\":\"POINT Z (3 4 12)\"}");
    check_int("distance_3d=13", 13, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"distance_nearest\",\"wkt\":\"LINESTRING(0 0,10 0)\",\"wkt2\":\"POINT(5 3)\"}");
    check_int("distance_nearest=3", 3, atol(jget("distance") ? jget("distance") : "-1"));
    check_contains("nearest 输出坐标", "nearest");

    geo("{\"op\":\"distance_nearest_3d\",\"wkt\":\"POINT Z (0 0 0)\",\"wkt2\":\"POINT Z (3 4 12)\"}");
    check_int("distance_nearest_3d=13", 13, atol(jget("distance") ? jget("distance") : "-1"));
    check_contains("nearest 输出 z1", "z1");

    geo("{\"op\":\"length_3d\",\"wkt\":\"LINESTRING Z (0 0 0, 3 4 12)\"}");
    check_int("length_3d=13", 13, atol(jget("value") ? jget("value") : "-1"));

    printf("== 扩展分析 ==\n");
    geo("{\"op\":\"voronoi\",\"wkt\":\"MULTIPOINT((0 0),(10 0),(5 10))\"}");
    check_code("voronoi 返回 200", 200);
    check_contains("voronoi 生成多边形", "POLYGON");

    geo("{\"op\":\"delaunay\",\"wkt\":\"MULTIPOINT((0 0),(10 0),(5 10))\"}");
    check_code("delaunay 返回 200", 200);
    check_contains("delaunay 生成三角面", "POLYGON");

    geo("{\"op\":\"triangulate\",\"wkt\":\"POLYGON((0 0,4 0,4 4,0 4,0 0))\"}");
    check_code("triangulate 返回 200", 200);
    check_contains("triangulate 输出三角面", "POLYGON");

    geo("{\"op\":\"triangulate\",\"wkt\":\"POLYGON((0 0,4 0,4 4,0 4,0 0))\",\"only_edges\":1}");
    check_contains("triangulate only_edges 输出边线", "MULTILINESTRING");

    geo("{\"op\":\"skeleton\",\"wkt\":\"POLYGON((0 0,10 0,10 4,0 4,0 0))\"}");
    check_code("skeleton 返回 200", 200);
    check_contains("skeleton 输出线类型", "LINESTRING");

    /* 剪枝平滑：T 形面 + 显式剪枝阈值，仍输出线状骨架 */
    geo("{\"op\":\"skeleton\",\"wkt\":\"POLYGON((0 0,10 0,10 2,6 2,6 8,4 8,4 2,0 2,0 0))\",\"tolerance\":0.2}");
    check_code("skeleton T 形返回 200", 200);
    check_contains("skeleton T 形输出线类型", "LINESTRING");

    printf("== 扩展处理 ==\n");
    geo("{\"op\":\"densify\",\"wkt\":\"LINESTRING(0 0,10 0)\",\"tolerance\":2}");
    check_contains("densify 保持线", "LINESTRING");

    geo("{\"op\":\"boundary\",\"wkt\":\"POLYGON((0 0,4 0,4 4,0 4,0 0))\"}");
    check_contains("boundary 面转线", "LINESTRING");

    geo("{\"op\":\"intersection_precise\",\"wkt\":\"POLYGON((0 0,2 0,2 2,0 2,0 0))\",\"wkt2\":\"POLYGON((1 1,3 1,3 3,1 3,1 1))\"}");
    check_contains("intersection_precise 为面", "POLYGON");

    geo("{\"op\":\"extract_unique_points\",\"wkt\":\"LINESTRING(0 0,1 1,1 1,2 2)\"}");
    check_contains("extract_unique_points 去重", "MULTIPOINT");

    printf("== 仿射变换 ==\n");
    geo("{\"op\":\"translate\",\"wkt\":\"POINT(1 2)\",\"dx\":10,\"dy\":20}");
    check_contains("translate 平移至 (11 22)", "11 22");

    geo("{\"op\":\"scale\",\"wkt\":\"POLYGON((0 0,1 0,1 1,0 1,0 0))\",\"sx\":2,\"sy\":3}");
    check_contains("scale 缩放至 (2 3)", "2 3");

    geo("{\"op\":\"rotate\",\"wkt\":\"POINT(1 2)\",\"angle\":180}");
    check_contains("rotate 180 度对折", "-1 -2");

    geo("{\"op\":\"affine\",\"wkt\":\"POINT(0 0)\",\"a\":1,\"e\":1,\"xoff\":5,\"yoff\":7}");
    check_contains("affine 矩阵平移 (5 7)", "5 7");

    printf("== DE-9IM 与属性 ==\n");
    geo("{\"op\":\"relate\",\"wkt\":\"POLYGON((0 0,2 0,2 2,0 2,0 0))\",\"wkt2\":\"POLYGON((1 1,3 1,3 3,1 3,1 1))\"}");
    check_code("relate 返回 200", 200);
    const char *im = jget("text");
    check_cond("relate 输出 9 字符矩阵", im && strlen(im) == 9);

    geo("{\"op\":\"relate_pattern\",\"wkt\":\"POLYGON((0 0,2 0,2 2,0 2,0 0))\",\"wkt2\":\"POINT(1 1)\",\"pattern\":\"T*****FF*\"}");
    check("relate_pattern contains=true", "true", jget("bool"));

    geo("{\"op\":\"normalize\",\"wkt\":\"LINESTRING(1 1,0 0)\"}");
    check_contains("normalize 顶点重排", "0 0, 1 1");

    geo("{\"op\":\"dimension\",\"wkt\":\"POLYGON((0 0,1 0,1 1,0 1,0 0))\"}");
    check_int("dimension(面)=2", 2, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"coordinate_dimension\",\"wkt\":\"POINT Z (1 2 3)\"}");
    check_int("coordinate_dimension(Z)=3", 3, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"num_geometries\",\"wkt\":\"MULTIPOINT((0 0),(1 1))\"}");
    check_int("num_geometries=2", 2, atol(jget("value") ? jget("value") : "-1"));

    geo("{\"op\":\"num_interior_rings\",\"wkt\":\"POLYGON((0 0,6 0,6 6,0 6,0 0),(2 2,4 2,4 4,2 4,2 2))\"}");
    check_int("num_interior_rings=1", 1, atol(jget("value") ? jget("value") : "-1"));

    printf("== WKB 转换 ==\n");
    geo("{\"op\":\"to_wkb\",\"wkt\":\"POINT(1 2)\"}");
    check_code("to_wkb 返回 200", 200);
    const char *hex = jget("result");
    check_cond("to_wkb 产出 hex", hex && strlen(hex) >= 40);
    static char hexbuf[4096];
    hexbuf[0] = '\0';
    if (hex) snprintf(hexbuf, sizeof(hexbuf), "%s", hex);
    char wkb_payload[4400];
    snprintf(wkb_payload, sizeof(wkb_payload),
             "{\"op\":\"from_wkb\",\"wkb_hex\":\"%s\"}", hexbuf);
    geo(wkb_payload);
    check_code("from_wkb 返回 200", 200);
    check_contains("from_wkb 还原 POINT", "POINT");

    printf("== 负例 ==\n");
    geo("{\"op\":\"area\",\"wkt\":\"NOT_A_WKT\"}");
    check_code("坏 WKT 返回 400", 400);

    geo("{\"wkt\":\"POINT(0 0)\"}");
    check_code("缺 op 返回 400", 400);

    geo("not-json");
    check_code("坏 JSON 返回 400", 400);

    geo("{\"op\":\"no_such_op\",\"wkt\":\"POINT(0 0)\"}");
    check_code("未知 op 返回 400", 400);

    summary("t_geometry");
}
