/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* 测试任务查询接口：GET tasks / task/<id> / file / zip（负例 + 防目录逃逸） */
#include "testlib.h"

int main(void)
{
    t_init();
    printf("== 任务列表 ==\n");
    http("GET", "/api/geos/tasks", NULL);
    check_code("tasks 返回 200", 200);
    check_cond("tasks 为数组", jget("tasks") && jget("tasks")[0] == '[');

    printf("== 负例 ==\n");
    http("GET", "/api/geos/task/nonexistent-id", NULL);
    check_code("不存在任务返回 404", 404);

    http("GET", "/api/geos/task/..%2Fetc%2F/file?name=svr.cfg", NULL);
    check_cond("路径逃逸被拒(400/404)", G_RESP.code == 400 || G_RESP.code == 404);

    http("GET", "/api/geos/task/whatever/file?name=../../etc/svr.cfg", NULL);
    check_code("file name 含 .. 被拒 400", 400);

    http("GET", "/api/geos/task/whatever/zip", NULL);
    check_code("无 zip 返回 404", 404);

    summary("t_tasks");
}
