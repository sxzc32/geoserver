/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * mosq_api.h - libmosquitto 最小 ABI 声明
 *
 * 本机仅安装了 libmosquitto.so 运行库（无 dev 头文件），
 * 以下原型为 mosquitto 1.x/2.x 稳定公开 API，直接声明使用。
 * （与 mifusvr 的处理方式一致）
 */
#ifndef GEOS_MOSQ_API_H
#define GEOS_MOSQ_API_H

struct mosquitto;

int  mosquitto_lib_init(void);
void mosquitto_lib_cleanup(void);
struct mosquitto *mosquitto_new(const char *id, int clean_session, void *obj);
void mosquitto_destroy(struct mosquitto *mosq);
int  mosquitto_username_pw_set(struct mosquitto *mosq, const char *username,
                               const char *password);
int  mosquitto_connect(struct mosquitto *mosq, const char *host, int port,
                       int keepalive);
int  mosquitto_disconnect(struct mosquitto *mosq);
int  mosquitto_reconnect(struct mosquitto *mosq);
int  mosquitto_publish(struct mosquitto *mosq, int *mid, const char *topic,
                       int payloadlen, const void *payload, int qos, int retain);
int  mosquitto_loop_start(struct mosquitto *mosq);
int  mosquitto_loop_stop(struct mosquitto *mosq, int force);

#endif
