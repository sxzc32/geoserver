/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#include "testlib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

const char *GEOS_BASE = "http://127.0.0.1:8690";
Resp G_RESP;

static int PASS = 0, FAIL = 0, SKIP = 0;
static char jbuf[8192];

void t_init(void)
{
    const char *e = getenv("GEOS_URL");
    if (e && *e) GEOS_BASE = e;
}

void http(const char *method, const char *path, const char *json_body)
{
    HttpResp r;
    free(G_RESP.body);
    G_RESP.body = NULL;
    G_RESP.len = 0;
    G_RESP.code = -1;
    if (http_request(GEOS_BASE, method, path, json_body, &r) == 0) {
        G_RESP.code = r.code;
        G_RESP.len = r.len;
        G_RESP.body = r.body; /* 接管缓冲 */
    }
}

/* --- 轻量顶层 JSON 取值 --- */
static const char *json_skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return p;
}

const char *jget(const char *key)
{
    const char *p = G_RESP.body;
    size_t klen;
    char pat[128];
    if (!p || !key) return NULL;
    klen = strlen(key);
    if (klen + 4 >= sizeof(pat)) return NULL;
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    p = strstr(p, pat); /* 顶层键先于嵌套键出现（服务端响应均如此） */
    if (!p) return NULL;
    p = json_skip_ws(p + strlen(pat));
    if (*p != ':') return NULL;
    p = json_skip_ws(p + 1);
    if (*p == '"') {
        /* 字符串：去引号，处理常见转义 */
        char *o = jbuf, *end = jbuf + sizeof(jbuf) - 1;
        p++;
        while (*p && *p != '"' && o < end) {
            if (*p == '\\' && p[1]) {
                p++;
                switch (*p) {
                case 'n': *o++ = '\n'; break;
                case 't': *o++ = '\t'; break;
                case 'r': *o++ = '\r'; break;
                default:  *o++ = *p;   break; /* \" \\ \/ 等 */
                }
                p++;
            } else {
                *o++ = *p++;
            }
        }
        *o = '\0';
        return jbuf;
    }
    if (!strncmp(p, "true", 4))  return "true";
    if (!strncmp(p, "false", 5)) return "false";
    if (!strncmp(p, "null", 4))  return "null";
    if (*p == '[' || *p == '{') {
        /* 数组/对象：原样截取剩余部分（仅用于判断类型/包含检查） */
        size_t n = strlen(p);
        if (n >= sizeof(jbuf)) n = sizeof(jbuf) - 1;
        memcpy(jbuf, p, n);
        jbuf[n] = '\0';
        return jbuf;
    }
    /* 数字 */
    {
        char *o = jbuf, *end = jbuf + sizeof(jbuf) - 1;
        while ((*p == '-' || *p == '+' || *p == '.' || (*p >= '0' && *p <= '9') ||
                *p == 'e' || *p == 'E') && o < end)
            *o++ = *p++;
        *o = '\0';
        return *jbuf ? jbuf : NULL;
    }
}

/* --- 断言 --- */
static void fail_info(const char *desc, const char *expect, const char *actual)
{
    printf("  FAIL: %s (期望 %s, 实际 %s)\n", desc, expect ? expect : "-", actual ? actual : "-");
    if (G_RESP.body && G_RESP.len) {
        char head[301];
        size_t n = G_RESP.len < 300 ? G_RESP.len : 300;
        memcpy(head, G_RESP.body, n);
        head[n] = '\0';
        printf("        RESP: %s\n", head);
    }
}

void check(const char *desc, const char *expect, const char *actual)
{
    if (expect && actual && !strcmp(expect, actual)) {
        PASS++; printf("  PASS: %s\n", desc);
    } else {
        FAIL++; fail_info(desc, expect, actual);
    }
}

void check_int(const char *desc, long expect, long actual)
{
    char e[32], a[32];
    snprintf(e, sizeof(e), "%ld", expect);
    snprintf(a, sizeof(a), "%ld", actual);
    check(desc, e, a);
}

void check_code(const char *desc, long expect)
{
    check_int(desc, expect, G_RESP.code);
}

void check_cond(const char *desc, int cond)
{
    if (cond) { PASS++; printf("  PASS: %s\n", desc); }
    else      { FAIL++; fail_info(desc, "条件成立", "否"); }
}

void check_contains(const char *desc, const char *sub)
{
    if (G_RESP.body && strstr(G_RESP.body, sub)) {
        PASS++; printf("  PASS: %s\n", desc);
    } else {
        FAIL++; fail_info(desc, sub, "未包含");
    }
}

void skip_case(const char *desc)
{
    SKIP++; printf("  SKIP: %s\n", desc);
}

void poll_task(const char *task_id, int timeout_s)
{
    char path[160];
    int waited = 0;
    snprintf(path, sizeof(path), "/api/geos/task/%s", task_id);
    while (waited < timeout_s) {
        const char *st;
        sleep(1);
        waited++;
        http("GET", path, NULL);
        st = jget("status");
        if (st && (!strcmp(st, "done") || !strcmp(st, "error") || !strcmp(st, "failed")))
            return;
    }
}

void summary(const char *prog)
{
    printf("----\n%s 汇总: PASS=%d FAIL=%d SKIP=%d\n", prog, PASS, FAIL, SKIP);
    exit(FAIL > 0 ? 1 : 0);
}
