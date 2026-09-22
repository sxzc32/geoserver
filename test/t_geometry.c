/* 测试 POST /api/geos/geometry（同步几何：量值/构造/谓词/双几何 + 负例） */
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
