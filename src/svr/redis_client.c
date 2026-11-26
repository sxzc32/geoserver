/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * redis_client.c - Redis 访问实现（任务状态镜像，互斥保护同步连接）
 */
#include "redis_client.h"
#include <hiredis.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

static redisContext *g_ctx = NULL;
static char g_host[64];
static int  g_port, g_db, g_timeout;
static char g_pswd[64];
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static redisContext *connect_locked(void)
{
    struct timeval tv = { g_timeout, 0 };
    redisContext *c = redisConnectWithTimeout(g_host, g_port, tv);
    if (!c || c->err) {
        if (c) { fprintf(stderr, "[redis] 连接失败: %s\n", c->errstr); redisFree(c); }
        return NULL;
    }
    redisReply *r = NULL;
    if (g_pswd[0]) {
        r = redisCommand(c, "AUTH %s", g_pswd);
        if (!r) { redisFree(c); return NULL; }
        freeReplyObject(r);
    }
    r = redisCommand(c, "SELECT %d", g_db);
    if (!r) { redisFree(c); return NULL; }
    freeReplyObject(r);
    return c;
}

int redis_init(const GeosConfig *cfg)
{
    snprintf(g_host, sizeof(g_host), "%s", cfg->redis_host);
    g_port = cfg->redis_port;
    g_db = cfg->redis_db;
    snprintf(g_pswd, sizeof(g_pswd), "%s", cfg->redis_pswd);
    g_timeout = cfg->redis_timeout > 0 ? cfg->redis_timeout : 3;

    pthread_mutex_lock(&g_lock);
    g_ctx = connect_locked();
    pthread_mutex_unlock(&g_lock);
    if (!g_ctx) fprintf(stderr, "[redis] 初始连接失败（状态镜像降级为不可用）\n");
    else printf("[redis] 已连接 %s:%d db=%d\n", g_host, g_port, g_db);
    return 0;
}

void redis_close(void)
{
    pthread_mutex_lock(&g_lock);
    if (g_ctx) { redisFree(g_ctx); g_ctx = NULL; }
    pthread_mutex_unlock(&g_lock);
}

/* 执行命令：断线自动重连一次；成功返回 reply（调用者 freeReplyObject） */
static redisReply *cmd(const char *fmt, ...)
{
    pthread_mutex_lock(&g_lock);
    if (!g_ctx) g_ctx = connect_locked();
    if (!g_ctx) { pthread_mutex_unlock(&g_lock); return NULL; }

    va_list ap;
    va_start(ap, fmt);
    redisReply *r = redisvCommand(g_ctx, fmt, ap);
    va_end(ap);
    if (!r && g_ctx->err) {
        redisFree(g_ctx);
        g_ctx = connect_locked();
        if (g_ctx) {
            va_start(ap, fmt);
            r = redisvCommand(g_ctx, fmt, ap);
            va_end(ap);
        }
    }
    pthread_mutex_unlock(&g_lock);
    return r;
}

int redis_task_set(const char *id, const char *json)
{
    redisReply *r = cmd("SET geoserver:task:%s %s EX 86400", id, json);
    if (!r) return -1;
    freeReplyObject(r);
    return 0;
}
