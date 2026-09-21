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

#endif
