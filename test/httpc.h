/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/* 极简 HTTP/1.1 客户端（POSIX socket，无外部依赖）：geos_svr API 测试用
 * 仅支持 http://host:port 形式；响应按 Content-Length 或连接关闭读取（二进制安全） */
#ifndef HTTPC_H
#define HTTPC_H

#include <stddef.h>

typedef struct {
    long   code;   /* HTTP 状态码，-1 = 连接/解析失败 */
    char  *body;   /* malloc 响应体（二进制安全，追加 '\0'），失败为 NULL */
    size_t len;    /* body 字节数（不含追加的 '\0'） */
} HttpResp;

/* 发送请求；成功返回 0 并填充 out（调用方 http_resp_free），失败返回 -1 */
int http_request(const char *base_url, const char *method, const char *path,
                 const char *json_body, HttpResp *out);

void http_resp_free(HttpResp *r);

#endif
