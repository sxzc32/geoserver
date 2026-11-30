/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * db.h - PostgreSQL 任务留档（尽力而为，失败降级不影响服务）
 */
#ifndef GEOS_DB_H
#define GEOS_DB_H

#include "config.h"
#include "tasks.h"

int  db_init(const GeosConfig *cfg);   /* 0 成功；非 0 失败（调用方降级继续） */
void db_close(void);

/* 任务记录 upsert（按 task_id） */
int  db_task_upsert(const GeoTask *t);
char *db_task_list_json(void);   /* 任务历史列表（DB 全量，created_at 倒序，malloc），PG 不可用返回 NULL */
int  db_task_delete(const char *task_id);   /* 0 成功, 1 不存在, -1 失败 */
int  db_task_clear_all(void);               /* 0 成功, -1 失败 */


/* ---------------- 空间对象留档（geos_features 表，CRUD 强制可用） ---------------- */

typedef struct {
    long   id;
    char   name[128];
    char   fclass[32];
    char  *wkt;          /* 动态分配，调用者 free */
    double minx, miny, maxx, maxy;   /* 服务端由 WKT 计算的包围盒 */
    char  *properties;   /* JSON 文本动态分配，可为 NULL */
    long   created_at;   /* epoch 秒 */
    long   updated_at;   /* epoch 秒 */
} GeoFeature;

void db_feature_free(GeoFeature *f);     /* 释放单个（含内部指针） */
int  db_features_ready(void);            /* PG 可用且表就绪返回 1 */

/* 返回值约定：0 成功；1 目标不存在；-1 失败（含 PG 不可用） */
int  db_feature_insert(const char *name, const char *fclass, const char *wkt,
                       double minx, double miny, double maxx, double maxy,
                       const char *properties, long *out_id);
int  db_feature_update(long id, const char *name, const char *fclass,
                       const char *wkt,
                       double minx, double miny, double maxx, double maxy,
                       const char *properties);
int  db_feature_delete(long id);
int  db_feature_get(long id, GeoFeature *out);
/* 列表：fclass/q 可为 NULL/""（q 按名称子串 ILIKE），bbox 可为 NULL；
 * out_arr 由调用者对每项 db_feature_free 后 free 数组本身 */
int  db_feature_list(const char *fclass, const char *q, const double bbox[4],
                     int limit, int offset,
                     GeoFeature **out_arr, int *out_n, long *out_total);

#endif
