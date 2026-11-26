/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * redis_client.h - Redis 任务状态镜像（尽力而为，失败降级）
 */
#ifndef GEOS_REDIS_CLIENT_H
#define GEOS_REDIS_CLIENT_H

#include "config.h"

int  redis_init(const GeosConfig *cfg);
void redis_close(void);

/* 任务状态 JSON 写入 geoserver:task:<id>，TTL 24h */
int  redis_task_set(const char *id, const char *json);

#endif
