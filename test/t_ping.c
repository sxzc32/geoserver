/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* 测试 GET /api/geos/ping */
#include <stdio.h>
#include <stdlib.h>
#include "testlib.h"

int main(void)
{
    t_init();
    printf("== ping ==\n");
    http("GET", "/api/geos/ping", NULL);
    check_code("ping 返回 200", 200);
    check_int("ok=1", 1, atol(jget("ok") ? jget("ok") : "-1"));
    check_contains("service 字段", "\"service\":\"geos_svr\"");
    summary("t_ping");
}
