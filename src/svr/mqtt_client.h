/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * mqtt_client.h - 任务事件推送（尽力而为，失败降级）
 */
#ifndef GEOS_MQTT_CLIENT_H
#define GEOS_MQTT_CLIENT_H

#include "config.h"

int  mqtt_init(const GeosConfig *cfg);
void mqtt_close(void);

/* 发布事件到 mqtt.cfg 配置的 topic：{"event":"..","detail":{..},"ts":..} */
void mqtt_event(const char *event, const char *detail_json);

#endif
