/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* 测试 POST /api/geos/integrate（数据融合任务）：负例必测，正例依赖 data/spatial 现成文件 */
#include "testlib.h"
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define PROJ_ROOT ".."

static char root_abs[512];

/* 在 dir 下找第一个含后缀的普通文件，写入 out（含 PROJECT_ROOT 前缀）；返回 0 找到 */
static int find_file(const char *dir, const char *suffix, char *out, size_t n)
{
    char abs[600];
    snprintf(abs, sizeof(abs), "%s/%s", root_abs, dir); /* 绝对路径：服务端按自身 cwd 解析 */
    DIR *d = opendir(abs);
    struct dirent *e;
    size_t slen = strlen(suffix);
    if (!d) return -1;
    while ((e = readdir(d))) {
        size_t el = strlen(e->d_name);
        if (e->d_name[0] == '.') continue;
        if (el > slen && !strcmp(e->d_name + el - slen, suffix)) {
            snprintf(out, n, "%s/%s", abs, e->d_name);
            closedir(d);
            return 0;
        }
    }
    closedir(d);
    return -1;
}

int main(void)
{
    char sp[512], tf[512];
    t_init();
    getcwd(root_abs, sizeof(root_abs));
    printf("== 负例 ==\n");
    http("POST", "/api/geos/integrate", "{}");
    check_code("缺参返回 400", 400);

    http("POST", "/api/geos/integrate", "{\"spatial_path\":\"/tmp/no_such.xyz\"}");
    check_code("缺 tiff_path 返回 400", 400);

    printf("== 正例（依赖现成文件） ==\n");
    if (find_file(PROJ_ROOT "/data/spatial", ".", sp, sizeof(sp)) == 0 &&
        (find_file(PROJ_ROOT "/data", ".tif", tf, sizeof(tf)) == 0 ||
         find_file(PROJ_ROOT "/data/dem", ".tif", tf, sizeof(tf)) == 0)) {
        char payload[1200];
        snprintf(payload, sizeof(payload),
                 "{\"spatial_path\":\"%s\",\"tiff_path\":\"%s\"}", sp, tf);
        http("POST", "/api/geos/integrate", payload);
        check_code("integrate 提交返回 200", 200);
        if (jget("task_id")) {
            poll_task(jget("task_id"), 120);
            check("integrate 任务完成", "done", jget("status"));
        }
    } else {
        skip_case("无现成 spatial/tiff 文件，跳过正例");
    }

    summary("t_integrate");
}
