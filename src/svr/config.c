/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * config.c - 配置加载实现（逐行 key=value，参照 mifusvr）
 */
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 去首尾空白，就地截断 */
static char *trim(char *s)
{
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (!*s) return s;
    char *end = s + strlen(s) - 1;
    while (end > s && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n'))
        *end-- = '\0';
    return s;
}

/* 逐行读 key=value；cb(key,val) 回调 */
static void parse_file(const char *path, int (*cb)(const char *, const char *, void *), void *ud)
{
    FILE *fp = fopen(path, "r");
    if (!fp) return;    /* 缺文件按默认值走 */
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        char *p = trim(line);
        if (*p == '\0' || *p == '#') continue;
        char *eq = strchr(p, '=');
        if (!eq) continue;
        *eq = '\0';
        char *k = trim(p), *v = trim(eq + 1);
        cb(k, v, ud);
    }
    fclose(fp);
}

static int on_svr(const char *k, const char *v, void *ud)
{
    GeosConfig *c = ud;
    if (!strcmp(k, "http_port"))       c->http_port = atoi(v);
    else if (!strcmp(k, "conn_limit")) c->conn_limit = atoi(v);
    else if (!strcmp(k, "workers"))    c->workers = atoi(v);
    else if (!strcmp(k, "task_max"))   c->task_max = atoi(v);
    else if (!strcmp(k, "geo_wait"))   c->geo_wait = atoi(v);
    else if (!strcmp(k, "output_dir")) snprintf(c->output_dir, sizeof(c->output_dir), "%s", v);
    return 0;
}

static int on_db(const char *k, const char *v, void *ud)
{
    GeosConfig *c = ud;
    /* db.cfg 即 libpq conninfo 词法；pswd 转成 libpq 的 password */
    const char *name = !strcmp(k, "pswd") ? "password" : k;
    if (!strcmp(name, "timeout")) name = "connect_timeout";
    size_t len = strlen(c->db_conninfo);
    snprintf(c->db_conninfo + len, sizeof(c->db_conninfo) - len, " %s='%s'", name, v);
    return 0;
}

static int on_redis(const char *k, const char *v, void *ud)
{
    GeosConfig *c = ud;
    if (!strcmp(k, "host")) snprintf(c->redis_host, sizeof(c->redis_host), "%s", v);
    else if (!strcmp(k, "port")) c->redis_port = atoi(v);
    else if (!strcmp(k, "db")) c->redis_db = atoi(v);
    else if (!strcmp(k, "pswd")) snprintf(c->redis_pswd, sizeof(c->redis_pswd), "%s", v);
    else if (!strcmp(k, "timeout")) c->redis_timeout = atoi(v);
    return 0;
}

static int on_mqtt(const char *k, const char *v, void *ud)
{
    GeosConfig *c = ud;
    if (!strcmp(k, "host")) snprintf(c->mqtt_host, sizeof(c->mqtt_host), "%s", v);
    else if (!strcmp(k, "port")) c->mqtt_port = atoi(v);
    else if (!strcmp(k, "user")) snprintf(c->mqtt_user, sizeof(c->mqtt_user), "%s", v);
    else if (!strcmp(k, "pswd")) snprintf(c->mqtt_pswd, sizeof(c->mqtt_pswd), "%s", v);
    else if (!strcmp(k, "topic")) snprintf(c->mqtt_topic, sizeof(c->mqtt_topic), "%s", v);
    else if (!strcmp(k, "timeout")) c->mqtt_timeout = atoi(v);
    return 0;
}

int config_load(GeosConfig *cfg, const char *conf_dir)
{
    memset(cfg, 0, sizeof(*cfg));
    /* 默认值 */
    cfg->http_port = 8690;
    cfg->conn_limit = 64;
    cfg->workers    = 2;
    cfg->task_max   = 256;
    cfg->geo_wait   = 10;
    snprintf(cfg->output_dir, sizeof(cfg->output_dir), "data/output");
    snprintf(cfg->mqtt_topic, sizeof(cfg->mqtt_topic), "geoserver/data");

    char path[512];
    snprintf(path, sizeof(path), "%s/svr.cfg", conf_dir);   parse_file(path, on_svr, cfg);
    snprintf(path, sizeof(path), "%s/db.cfg", conf_dir);    parse_file(path, on_db, cfg);
    snprintf(path, sizeof(path), "%s/redis.cfg", conf_dir); parse_file(path, on_redis, cfg);
    snprintf(path, sizeof(path), "%s/mqtt.cfg", conf_dir);  parse_file(path, on_mqtt, cfg);
    return 0;
}
