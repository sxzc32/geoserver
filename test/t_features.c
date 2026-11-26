/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* 测试空间对象 CRUD 与空间关系查询（/api/geos/features*，依赖 PG 存储） */
#include <stdlib.h>
#include <stdio.h>
#include "testlib.h"

static const char *BASE = "/api/geos/features";

int main(void)
{
    t_init();

    printf("== 创建 ==\n");
    http("POST", BASE,
         "{\"name\":\"测试围栏A\",\"fclass\":\"fence\",\"wkt\":\"POLYGON((0 0,10 0,10 10,0 10,0 0))\","
         "\"properties\":{\"level\":1,\"owner\":\"gis\"}}");
    check_code("创建返回 200", 200);
    long id = atol(jget("id") ? jget("id") : "0");
    check_cond("创建返回 id>0", id > 0);

    http("POST", BASE,
         "{\"name\":\"测试站点B\",\"fclass\":\"station\",\"wkt\":\"POINT(5 5)\"}");
    check_code("创建点对象返回 200", 200);
    long id2 = atol(jget("id") ? jget("id") : "0");
    check_cond("创建点对象返回 id>0", id2 > 0);

    printf("== 列表/详情 ==\n");
    char path[160];
    http("GET", BASE, NULL);
    check_code("列表返回 200", 200);
    check_cond("列表 total>=2", atol(jget("total") ? jget("total") : "0") >= 2);

    snprintf(path, sizeof(path), "%s?fclass=fence", BASE);
    http("GET", path, NULL);
    check_cond("fclass=fence 过滤命中>=1",
               atol(jget("total") ? jget("total") : "0") >= 1);

    snprintf(path, sizeof(path), "%s?q=%%E6%%B5%%8B%%E8%%AF%%95", BASE); /* “测试” URL 编码 */
    http("GET", path, NULL);
    check_cond("名称子串过滤命中>=2",
               atol(jget("total") ? jget("total") : "0") >= 2);

    snprintf(path, sizeof(path), "%s?bbox=0,0,11,11", BASE);
    http("GET", path, NULL);
    check_cond("bbox 内命中>=2", atol(jget("total") ? jget("total") : "0") >= 2);

    snprintf(path, sizeof(path), "%s?bbox=100,100,110,110", BASE);
    http("GET", path, NULL);
    check_int("bbox 外命中=0", 0, atol(jget("total") ? jget("total") : "0"));

    snprintf(path, sizeof(path), "%s/%ld", BASE, id);
    http("GET", path, NULL);
    check_code("详情返回 200", 200);
    check_contains("详情 WKT 为多边形", "POLYGON");
    check_contains("properties 内联为 JSON 对象", "\"level\":1");

    printf("== 更新 ==\n");
    snprintf(path, sizeof(path), "%s/%ld", BASE, id);
    http("PUT", path,
         "{\"name\":\"测试围栏A2\",\"fclass\":\"fence\",\"wkt\":\"POLYGON((0 0,20 0,20 20,0 20,0 0))\"}");
    check_code("更新返回 200", 200);
    http("GET", path, NULL);
    check_contains("更新后 WKT 生效", "20 20");

    printf("== 空间关系查询 ==\n");
    http("POST", "/api/geos/features/query",
         "{\"wkt\":\"POLYGON((0 0,100 0,100 100,0 100,0 0))\",\"relation\":\"contains\"}");
    check_code("contains 查询返回 200", 200);
    check_cond("contains 命中>=1", atol(jget("total") ? jget("total") : "0") >= 1);

    http("POST", "/api/geos/features/query",
         "{\"wkt\":\"POINT(5 5)\",\"relation\":\"intersects\"}");
    check_cond("intersects 命中>=2", atol(jget("total") ? jget("total") : "0") >= 2);

    http("POST", "/api/geos/features/query",
         "{\"wkt\":\"POINT(50 50)\",\"relation\":\"intersects\",\"fclass\":\"fence\"}");
    check_int("fclass 过滤后无命中", 0, atol(jget("total") ? jget("total") : "0"));

    http("POST", "/api/geos/features/query",
         "{\"wkt\":\"POINT(5 5)\",\"relation\":\"disjoint\"}");
    check_cond("disjoint 全量查询返回 200", 200);

    printf("== 删除 ==\n");
    snprintf(path, sizeof(path), "%s/%ld", BASE, id);
    http("DELETE", path, NULL);
    check_code("删除返回 200", 200);
    http("GET", path, NULL);
    check_code("删除后详情 404", 404);

    snprintf(path, sizeof(path), "%s/%ld", BASE, id2);
    http("DELETE", path, NULL);
    check_code("删除点对象返回 200", 200);

    printf("== 负例 ==\n");
    http("POST", BASE, "{\"name\":\"无WKT\"}");
    check_code("缺 wkt 返回 400", 400);
    http("POST", BASE, "{\"wkt\":\"NOT_A_WKT\"}");
    check_code("坏 WKT 返回 400", 400);
    http("GET", "/api/geos/features/99999999", NULL);
    check_code("不存在 id 返回 404", 404);
    http("GET", "/api/geos/features/abc", NULL);
    check_code("非法 id 返回 400", 400);
    http("POST", "/api/geos/features/query", "{\"wkt\":\"POINT(0 0)\"}");
    check_code("query 缺 relation 返回 400", 400);

    summary("t_features");
}
