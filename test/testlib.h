/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* geos_svr REST API 测试公共库：断言计数 + 轻量 JSON 取值 + 任务轮询
 * 环境变量 GEOS_URL 覆盖服务地址（默认 http://127.0.0.1:8690） */
#ifndef TESTLIB_H
#define TESTLIB_H

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include "httpc.h"

typedef struct {
    long   code;
    char  *body; /* 指向 G_RESP 缓冲，\0 结尾 */
    size_t len;
} Resp;

extern const char *GEOS_BASE;
extern Resp G_RESP; /* 每次 http() 覆盖 */

void  t_init(void); /* 读取 GEOS_URL 环境变量 */

/* 发请求并写入 G_RESP；连接失败时 code=-1、body=NULL */
void http(const char *method, const char *path, const char *json_body);

/* 从 G_RESP.body 提取顶层 key 的值：
 * 字符串去引号、数字原样、true/false/null 原样；找不到返回 NULL。
 * 返回静态缓冲，下次调用覆盖。 */
const char *jget(const char *key);

/* 断言（G_RESP.code / 值比较 / 包含 / 通用条件） */
void check(const char *desc, const char *expect, const char *actual);
void check_int(const char *desc, long expect, long actual);
void check_code(const char *desc, long expect);
void check_contains(const char *desc, const char *sub);
void check_cond(const char *desc, int cond);
void skip_case(const char *desc);

/* 轮询任务至终态（done/error/failed）或超时；G_RESP 留为最后一次响应 */
void poll_task(const char *task_id, int timeout_s);

/* 打印汇总；FAIL>0 时 exit(1) */
void summary(const char *prog);

#endif
