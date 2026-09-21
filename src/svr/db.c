/**
 * db.c - PostgreSQL 任务留档实现（PQexecParams 全参数化，防注入）
 *
 * 并发说明：libpq 连接非线程安全，全局单连接 + 互斥锁；
 * 写入均为毫秒级短语句，worker/HTTP 线程争用代价可忽略。
 * 尽力而为策略：启动连不上只告警降级，后续 upsert 时自动重连。
 */
#include "db.h"
#include <libpq-fe.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

static PGconn *g_conn = NULL;
static char g_conninfo[512];
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static const char *SCHEMA_SQL =
    "CREATE TABLE IF NOT EXISTS geos_tasks ("
    "  task_id VARCHAR(64) PRIMARY KEY,"
    "  task_type VARCHAR(32) NOT NULL DEFAULT '',"
    "  status VARCHAR(16) NOT NULL DEFAULT 'pending',"
    "  result TEXT NOT NULL DEFAULT '',"
    "  output_dir VARCHAR(512) NOT NULL DEFAULT '',"
    "  zip_path VARCHAR(512) NOT NULL DEFAULT '',"
    "  elapsed_ms DOUBLE PRECISION NOT NULL DEFAULT 0,"
    "  created_at TIMESTAMPTZ NOT NULL DEFAULT now(),"
    "  finished_at TIMESTAMPTZ"
    ");";

int db_init(const GeosConfig *cfg)
{
    snprintf(g_conninfo, sizeof(g_conninfo), "%s", cfg->db_conninfo);

    pthread_mutex_lock(&g_lock);
    g_conn = PQconnectdb(g_conninfo);
    if (PQstatus(g_conn) != CONNECTION_OK) {
        fprintf(stderr, "[db] 连接失败（任务留档降级为不可用）: %s\n",
                PQerrorMessage(g_conn));
        PQfinish(g_conn);
        g_conn = NULL;
        pthread_mutex_unlock(&g_lock);
        return -1;
    }
    PGresult *r = PQexec(g_conn, SCHEMA_SQL);
    if (PQresultStatus(r) != PGRES_COMMAND_OK) {
        fprintf(stderr, "[db] 建表失败: %s\n", PQresultErrorMessage(r));
        PQclear(r);
        PQfinish(g_conn);
        g_conn = NULL;
        pthread_mutex_unlock(&g_lock);
        return -1;
    }
    PQclear(r);
    pthread_mutex_unlock(&g_lock);
    printf("[db] 已连接并确保 geos_tasks 表就绪\n");
    return 0;
}

void db_close(void)
{
    pthread_mutex_lock(&g_lock);
    if (g_conn) { PQfinish(g_conn); g_conn = NULL; }
    pthread_mutex_unlock(&g_lock);
}

int db_task_upsert(const GeoTask *t)
{
    pthread_mutex_lock(&g_lock);
    if (!g_conn) {
        g_conn = PQconnectdb(g_conninfo);
        if (PQstatus(g_conn) != CONNECTION_OK) {
            PQfinish(g_conn);
            g_conn = NULL;
            pthread_mutex_unlock(&g_lock);
            return -1;
        }
        PGresult *rs = PQexec(g_conn, SCHEMA_SQL);
        PQclear(rs);
    }

    /* finished_at 以 epoch 秒字符串传入，'0' 表示尚未结束置 NULL */
    const char *sql =
        "INSERT INTO geos_tasks(task_id, task_type, status, result, output_dir,"
        " zip_path, elapsed_ms, finished_at)"
        " VALUES ($1,$2,$3,$4,$5,$6,$7, CASE WHEN $8='0' THEN NULL"
        " ELSE to_timestamp($8::bigint) END)"
        " ON CONFLICT (task_id) DO UPDATE SET"
        " status=EXCLUDED.status, result=EXCLUDED.result,"
        " zip_path=EXCLUDED.zip_path, elapsed_ms=EXCLUDED.elapsed_ms,"
        " finished_at=COALESCE(CASE WHEN $8='0' THEN NULL"
        " ELSE to_timestamp($8::bigint) END, geos_tasks.finished_at)";

    char elapsed[32], finished[32];
    snprintf(elapsed, sizeof(elapsed), "%.3f", t->elapsed_ms);
    snprintf(finished, sizeof(finished), "%ld", t->finished_at);
    const char *pv[8] = { t->id, t->type, task_status_str(t->status),
                          t->message, t->out_dir, t->zip_path, elapsed, finished };
    PGresult *r = PQexecParams(g_conn, sql, 8, NULL, pv, NULL, NULL, 0);
    int rc = 0;
    if (PQresultStatus(r) != PGRES_COMMAND_OK) {
        fprintf(stderr, "[db] 任务留档失败: %s\n", PQresultErrorMessage(r));
        rc = -1;
    }
    PQclear(r);
    pthread_mutex_unlock(&g_lock);
    return rc;
}
