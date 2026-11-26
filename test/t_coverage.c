/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* 测试 POST /api/geos/coverage（异步覆盖计算全流程：提交→轮询→产物下载） */
#include "testlib.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    char tid[64];
    t_init();
    printf("== 负例 ==\n");
    http("POST", "/api/geos/coverage", "{}");
    check_code("缺 lon/lat 返回 400", 400);

    http("POST", "/api/geos/coverage", "{\"lon\":116.3}");
    check_code("缺 lat 返回 400", 400);

    printf("== 正例（小半径快速任务） ==\n");
    tid[0] = '\0';
    http("POST", "/api/geos/coverage",
         "{\"lon\":116.3,\"lat\":39.9,\"altitude\":100,\"frequency\":3500,\"power\":40,"
         "\"antenna_gain\":0,\"elevation_angle\":5,\"min_elevation\":1,\"model\":0,"
         "\"max_distance\":1000,\"step_distance\":200}");
    check_code("coverage 提交返回 200", 200);
    if (jget("task_id"))
        snprintf(tid, sizeof(tid), "%s", jget("task_id"));
    check_cond("返回 task_id", tid[0] != '\0');

    if (tid[0]) {
        char path[160];
        poll_task(tid, 120);
        if (!strcmp(jget("status") ? jget("status") : "", "done")) {
            check("coverage 任务完成(done)", "done", jget("status"));
            check_cond("输出目录存在", jget("output_dir") && jget("output_dir")[0]);
            snprintf(path, sizeof(path), "/api/geos/task/%s/file?name=coverage.shp", tid);
            http("GET", path, NULL);
            check_code("下载 coverage.shp", 200);
            snprintf(path, sizeof(path), "/api/geos/task/%s/zip", tid);
            http("GET", path, NULL);
            check_code("下载任务 zip", 200);
            check_cond("zip 非空", G_RESP.len > 100);
        } else {
            check("coverage 任务完成(done)", "done", jget("status"));
            printf("  任务未完成，跳过产物检查\n");
        }
    }

    summary("t_coverage");
}
