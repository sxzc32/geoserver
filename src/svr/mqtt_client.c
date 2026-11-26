/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * mqtt_client.c - 任务状态事件推送（mosquitto，fire-and-forget）
 */
#include "mqtt_client.h"
#include "mosq_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>

/* mosquitto 错误码（稳定 ABI 常量）*/
#define MOSQ_ERR_SUCCESS 0

static struct mosquitto *g_mosq = NULL;
static char g_topic[128];
static int  g_keepalive = 30;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

int mqtt_init(const GeosConfig *cfg)
{
    snprintf(g_topic, sizeof(g_topic), "%s", cfg->mqtt_topic);
    g_keepalive = cfg->mqtt_timeout > 0 ? cfg->mqtt_timeout : 30;

    if (mosquitto_lib_init() != MOSQ_ERR_SUCCESS) return -1;
    char cid[64];
    snprintf(cid, sizeof(cid), "geos_svr-%d", (int)getpid());
    g_mosq = mosquitto_new(cid, 1, NULL);
    if (!g_mosq) { mosquitto_lib_cleanup(); return -1; }
    if (cfg->mqtt_user[0])
        mosquitto_username_pw_set(g_mosq, cfg->mqtt_user, cfg->mqtt_pswd);
    if (mosquitto_connect(g_mosq, cfg->mqtt_host, cfg->mqtt_port, g_keepalive)
            != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "[mqtt] 连接 %s:%d 失败（事件推送不可用）\n",
                cfg->mqtt_host, cfg->mqtt_port);
        mosquitto_destroy(g_mosq);
        g_mosq = NULL;
        mosquitto_lib_cleanup();
        return -1;
    }
    mosquitto_loop_start(g_mosq);
    printf("[mqtt] 已连接 %s:%d topic=%s\n", cfg->mqtt_host, cfg->mqtt_port, g_topic);
    return 0;
}

void mqtt_close(void)
{
    pthread_mutex_lock(&g_lock);
    if (g_mosq) {
        mosquitto_loop_stop(g_mosq, 1);
        mosquitto_disconnect(g_mosq);
        mosquitto_destroy(g_mosq);
        g_mosq = NULL;
    }
    pthread_mutex_unlock(&g_lock);
    mosquitto_lib_cleanup();
}

void mqtt_event(const char *event, const char *detail_json)
{
    pthread_mutex_lock(&g_lock);
    if (!g_mosq) { pthread_mutex_unlock(&g_lock); return; }

    time_t now = time(NULL);
    char payload[1024];
    int n = snprintf(payload, sizeof(payload),
                     "{\"event\":\"%s\",\"detail\":%s,\"ts\":%ld}",
                     event, detail_json ? detail_json : "null", (long)now);
    int rc = mosquitto_publish(g_mosq, NULL, g_topic, n, payload, 0, 0);
    if (rc != MOSQ_ERR_SUCCESS) {
        /* 重连一次再试 */
        mosquitto_reconnect(g_mosq);
        rc = mosquitto_publish(g_mosq, NULL, g_topic, n, payload, 0, 0);
        if (rc != MOSQ_ERR_SUCCESS)
            fprintf(stderr, "[mqtt] 事件发布失败(%d): %s\n", rc, event);
    }
    pthread_mutex_unlock(&g_lock);
}
