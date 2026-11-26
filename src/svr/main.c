/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * main.c - geos_svr 入口
 *
 * C 常驻服务：REST(libmicrohttpd) + 慢任务 worker 线程池
 * + PostgreSQL(任务留档) + Redis(状态镜像) + MQTT(事件推送)，均降级可用
 * 计算层以全局计算锁串行化 GEOS 全局上下文访问（并发安全核心）
 */
#include "config.h"
#include "tasks.h"
#include "db.h"
#include "redis_client.h"
#include "mqtt_client.h"
#include "http_api.h"

#include "geosfun.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>

static volatile int g_run = 1;
static void on_signal(int sig) { (void)sig; g_run = 0; }

int main(int argc, char **argv)
{
    const char *conf_dir = "etc";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-c") && i + 1 < argc) conf_dir = argv[++i];
    }

    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("geos_svr 启动 (conf=%s, pid=%d)\n", conf_dir, (int)getpid());

    GeosConfig cfg;
    config_load(&cfg, conf_dir);

    if (geos_init() != 0) {
        fprintf(stderr, "GEOS 库初始化失败\n");
        return 1;
    }

    if (tasks_init(&cfg) != 0) {
        fprintf(stderr, "任务引擎初始化失败\n");
        return 1;
    }
    db_init(&cfg);     /* 失败降级：任务留档不可用 */
    redis_init(&cfg);  /* 失败降级：状态镜像不可用 */
    mqtt_init(&cfg);   /* 失败降级：事件推送不可用 */

    if (http_server_start(&cfg) != 0) return 1;

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    signal(SIGPIPE, SIG_IGN);

    printf("geos_svr 就绪: http://0.0.0.0:%d/api/geos/ping\n", cfg.http_port);

    while (g_run) sleep(1);

    printf("geos_svr 退出中...\n");
    http_server_stop();
    tasks_shutdown();
    mqtt_close();
    redis_close();
    db_close();
    geos_cleanup();
    return 0;
}
