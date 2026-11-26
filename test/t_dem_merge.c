/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* 测试 POST /api/geos/dem_merge（DEM 高程融合）：对象/字符串两种 geojson 形式 + 负例 */
#include "testlib.h"
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define GEO_COORDS "[[[116.02,39.92],[116.05,39.92],[116.05,39.95],[116.02,39.95],[116.02,39.92]]]"

static int find_tif(char *out, size_t n)
{
    char root[512], dir[600];
    if (!getcwd(root, sizeof(root))) return -1;
    snprintf(dir, sizeof(dir), "%s/../data/dem", root);
    DIR *d = opendir(dir);
    struct dirent *e;
    if (!d) return -1;
    while ((e = readdir(d))) {
        size_t el = strlen(e->d_name);
        if (e->d_name[0] == '.') continue;
        if (el > 4 && !strcmp(e->d_name + el - 4, ".tif")) {
            snprintf(out, n, "%s/%s", dir, e->d_name); /* 绝对路径：服务端按自身 cwd 解析 */
            closedir(d);
            return 0;
        }
    }
    closedir(d);
    return -1;
}

/* 提交并轮询到终态；task_id 拷贝到 tid（poll 内部会覆盖公共取值缓冲） */
static void submit_and_poll(const char *payload, char *tid, size_t tn)
{
    tid[0] = '\0';
    http("POST", "/api/geos/dem_merge", payload);
    if (jget("task_id"))
        snprintf(tid, tn, "%s", jget("task_id"));
    if (tid[0])
        poll_task(tid, 120);
}

int main(void)
{
    char dem[512];
    t_init();
    printf("== 负例 ==\n");
    http("POST", "/api/geos/dem_merge", "{}");
    check_code("缺 dem_path 返回 400", 400);

    http("POST", "/api/geos/dem_merge", "{\"dem_path\":\"/tmp/no_such.tif\"}");
    check_code("缺 geojson 返回 400", 400);

    printf("== 正例（依赖 data/dem 下 DEM 文件） ==\n");
    if (find_tif(dem, sizeof(dem)) == 0) {
        char tid[64], path[160];
        char payload[1024];

        /* 形式一：geojson 内联 JSON 对象（替换模式） */
        snprintf(payload, sizeof(payload),
                 "{\"dem_path\":\"%s\",\"geojson\":{\"type\":\"Polygon\","
                 "\"coordinates\":%s},\"height\":500,\"mode\":0}",
                 dem, GEO_COORDS);
        submit_and_poll(payload, tid, sizeof(tid));
        check_code("对象形式提交返回 200", 200);
        check("对象形式任务完成(done)", "done", jget("status"));
        check_contains("统计消息", "像素");
        if (tid[0]) {
            snprintf(path, sizeof(path), "/api/geos/task/%s/file?name=dem_merged.tif", tid);
            http("GET", path, NULL);
            check_code("下载融合产物 dem_merged.tif", 200);
        }

        /* 形式二：geojson 字符串（抬升模式），内层双引号转义 */
        snprintf(payload, sizeof(payload),
                 "{\"dem_path\":\"%s\",\"geojson\":\"{\\\"type\\\":\\\"Polygon\\\","
                 "\\\"coordinates\\\":%s}\",\"height\":50,\"mode\":1}",
                 dem, GEO_COORDS);
        submit_and_poll(payload, tid, sizeof(tid));
        check_code("字符串形式提交 200", 200);
        check("字符串形式任务完成", "done", jget("status"));
    } else {
        skip_case("无 DEM 文件，跳过正例");
    }

    summary("t_dem_merge");
}
