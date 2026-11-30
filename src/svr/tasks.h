/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * tasks.h - 慢任务引擎（异步）与全局计算锁
 *
 * 异步任务：coverage（信号覆盖）/ integrate（空间-TIFF 整合）/
 *          dem_merge（DEM 高程融合）
 * 由 worker 线程池串行执行，产物落 output_dir/<task_id>/ 并打包 zip
 */
#ifndef GEOS_TASKS_H
#define GEOS_TASKS_H

#include "config.h"
#include <stddef.h>

enum {
    TASK_PENDING = 0,
    TASK_RUNNING = 1,
    TASK_DONE    = 2,
    TASK_ERROR   = 3
};

typedef struct {
    char   id[64];          /* 任务号：g<秒>_<序号> */
    char   type[16];        /* coverage / integrate / dem_merge */
    int    status;          /* TASK_* */
    char   message[512];    /* 结果描述或错误原因 */
    char   params[8192];    /* 原始请求 JSON（留档；可容纳手绘 GeoJSON） */
    char   out_dir[512];    /* 产物目录 output_dir/<id>/ */
    char   zip_path[512];   /* 打包 zip（完成后生成） */
    double elapsed_ms;      /* 计算耗时（毫秒） */
    long   created_at;      /* epoch 秒 */
    long   started_at;
    long   finished_at;
} GeoTask;

int  tasks_init(const GeosConfig *cfg);
void tasks_shutdown(void);

/* 提交异步任务；成功返回 0 并回写任务号，非 0 表示任务表/队列已满 */
int  task_submit(const char *type, const char *params_json, char *id_out, size_t id_len);

/* 任务快照；取到返回 0 */
int  task_snapshot(const char *id, GeoTask *out);

/* 任务状态字符串（pending/running/done/error），db/mqtt 共用 */
const char *task_status_str(int status);

/* 任务详情 JSON（malloc，调用者 free）；任务不存在返回 NULL */
char *task_detail_json(const char *id);

/* 最近任务列表 JSON（malloc，调用者 free），形如 {"tasks":[...]} */
char *task_list_json(void);

/* 删除/清空任务记录（DB + 内存表双重清理），同时删除磁盘产物
 * 返回: 0 成功, 1 不存在, -1 失败 */
int  task_delete(const char *task_id);
int  task_clear_all(void);

/*
 * 全局计算锁：libgeosfun 基于 GEOS 全局上下文（非可重入），
 * 所有触碰该上下文的库调用必须持锁，保证并发安全。
 * - 慢任务在 worker 内阻塞持锁；
 * - 同步几何接口用 geo_lock_trywait()，超时返回非 0（调用方回 503）。
 */
int  geo_lock_trywait(int timeout_sec); /* 0=获得锁 */
void geo_lock_release(void);

#endif
