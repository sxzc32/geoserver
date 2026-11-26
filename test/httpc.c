/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

#include "httpc.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define RCV_TIMEOUT_SEC 120

/* 解析 http://host[:port] → host/port；返回 0 成功 */
static int parse_base(const char *base, char *host, size_t hn, int *port)
{
    const char *p = base, *slash;
    if (!strncmp(p, "http://", 7)) p += 7;
    slash = strchr(p, '/');
    if (slash) {
        size_t n = (size_t)(slash - p);
        if (n >= hn) return -1;
        memcpy(host, p, n);
        host[n] = '\0';
    } else {
        snprintf(host, hn, "%s", p);
    }
    *port = 80;
    {
        char *colon = strrchr(host, ':');
        if (colon) {
            *colon = '\0';
            *port = atoi(colon + 1);
            if (*port <= 0 || *port > 65535) return -1;
        }
    }
    if (!host[0]) return -1;
    return 0;
}

/* 从响应头块中不区分大小写查找头，返回值起始指针（未找到返回 NULL） */
static const char *find_header(const char *hdr, size_t hlen, const char *name)
{
    size_t nlen = strlen(name);
    const char *p = hdr, *end = hdr + hlen;
    while (p < end) {
        const char *eol = memchr(p, '\n', (size_t)(end - p));
        size_t linelen = eol ? (size_t)(eol - p) : (size_t)(end - p);
        if (linelen > nlen && !strncasecmp(p, name, nlen) && p[nlen] == ':') {
            const char *v = p + nlen + 1;
            while (v < eol && (*v == ' ' || *v == '\t')) v++;
            return v;
        }
        if (!eol) break;
        p = eol + 1;
    }
    return NULL;
}

static int connect_host(const char *host, int port)
{
    char portstr[8];
    struct addrinfo hints, *res = NULL, *ai;
    int fd = -1;
    struct timeval tv = { RCV_TIMEOUT_SEC, 0 };

    snprintf(portstr, sizeof(portstr), "%d", port);
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, portstr, &hints, &res) != 0) return -1;
    for (ai = res; ai; ai = ai->ai_next) {
        fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) continue;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
        if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0) break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    return fd;
}

int http_request(const char *base_url, const char *method, const char *path,
                 const char *json_body, HttpResp *out)
{
    char host[256];
    int port = 80, fd;
    char *req = NULL, *buf = NULL;
    size_t blen = 0, cap = 0;
    size_t body_off = 0, want_len = 0;
    int have_len = 0;
    long code = -1;
    int ret = -1;

    memset(out, 0, sizeof(*out));
    if (parse_base(base_url, host, sizeof(host), &port) != 0) return -1;

    fd = connect_host(host, port);
    if (fd < 0) return -1;

    /* 构造并发送请求 */
    {
        size_t bl = json_body ? strlen(json_body) : 0;
        size_t rn = 512 + strlen(method) + strlen(path) + strlen(host) + bl;
        size_t reqlen;
        req = malloc(rn);
        if (!req) goto done;
        if (json_body)
            snprintf(req, rn,
                     "%s %s HTTP/1.1\r\n"
                     "Host: %s:%d\r\n"
                     "Accept: */*\r\n"
                     "Content-Type: application/json\r\n"
                     "Content-Length: %zu\r\n"
                     "Connection: close\r\n"
                     "\r\n",
                     method, path, host, port, bl);
        else
            snprintf(req, rn,
                     "%s %s HTTP/1.1\r\n"
                     "Host: %s:%d\r\n"
                     "Accept: */*\r\n"
                     "Connection: close\r\n"
                     "\r\n",
                     method, path, host, port);
        reqlen = strlen(req);
        if (json_body) {
            if (rn - reqlen < bl + 1) goto done;
            memcpy(req + reqlen, json_body, bl);
            reqlen += bl; /* body 为纯 JSON，按字节发送 */
        }
        if (write(fd, req, reqlen) != (ssize_t)reqlen) goto done;
    }

    /* 读全部响应（Connection: close，读到 EOF；动态扩容，二进制安全） */
    cap = 8192;
    buf = malloc(cap);
    if (!buf) goto done;
    for (;;) {
        ssize_t n;
        if (blen + 4096 > cap) {
            char *nb;
            cap *= 2;
            nb = realloc(buf, cap);
            if (!nb) goto done;
            buf = nb;
        }
        n = read(fd, buf + blen, cap - blen - 1);
        if (n > 0) {
            blen += (size_t)n;
            continue;
        }
        break;
    }
    buf[blen] = '\0';

    /* 解析状态行 */
    if (blen < 12 || strncmp(buf, "HTTP/", 5) != 0) goto done;
    {
        const char *sp = strchr(buf, ' ');
        code = sp ? atol(sp + 1) : -1;
    }

    /* 定位头/体边界，按 Content-Length 截取 body（缺省读到 EOF） */
    {
        const char *sep = strstr(buf, "\r\n\r\n");
        size_t hdrlen = sep ? (size_t)(sep + 4 - buf) : blen;
        const char *cl = find_header(buf, hdrlen, "Content-Length");
        body_off = hdrlen;
        if (cl) {
            want_len = (size_t)strtoul(cl, NULL, 10);
            have_len = 1;
        }
    }
    if (have_len) {
        if (body_off + want_len > blen) goto done; /* 响应不完整 */
        out->len = want_len;
    } else {
        out->len = blen - body_off;
    }

    out->body = malloc(out->len + 1);
    if (!out->body) goto done;
    memcpy(out->body, buf + body_off, out->len);
    out->body[out->len] = '\0';
    out->code = code;
    ret = 0;

done:
    free(buf);
    free(req);
    close(fd);
    if (ret != 0) http_resp_free(out);
    return ret;
}

void http_resp_free(HttpResp *r)
{
    if (!r) return;
    free(r->body);
    r->body = NULL;
    r->len = 0;
    r->code = -1;
}
