/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * config.h - geos_svr 配置
 *
 * 主配置：etc/svr.cfg（服务自身参数）
 * 中间件：etc/db.cfg（PostgreSQL）、etc/redis.cfg、etc/mqtt.cfg
 * 均为逐行 key=value，'#' 开头为注释
 */
#ifndef GEOS_CONFIG_H
#define GEOS_CONFIG_H

typedef struct {
    /* ---- 主配置 svr.cfg ---- */
    int  http_port;         /* HTTP 监听端口 */
    int  conn_limit;        /* 最大并发连接数 */
    int  workers;           /* 慢任务 worker 线程数 */
    int  task_max;          /* 内存任务表容量（环形复用） */
    int  geo_wait;          /* 同步几何接口等待计算锁超时（秒） */
    char output_dir[256];   /* 任务产物根目录（相对仓库根） */

    /* ---- 中间件配置 ---- */
    char db_conninfo[512];  /* libpq conninfo（由 db.cfg 拼接） */
    char redis_host[64];
    int  redis_port, redis_db, redis_timeout;
    char redis_pswd[64];
    char mqtt_host[64];
    int  mqtt_port, mqtt_timeout;
    char mqtt_user[64], mqtt_pswd[64], mqtt_topic[128];
} GeosConfig;

int config_load(GeosConfig *cfg, const char *conf_dir);

#endif
