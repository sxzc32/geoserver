/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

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
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <cjson/cJSON.h>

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

static int ensure_conn_locked(void);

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
    if (ensure_conn_locked() != 0) {
        pthread_mutex_unlock(&g_lock);
        return -1;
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

/* 任务历史列表（geos_tasks 全量，created_at 倒序）→ JSON 数组字符串（malloc）。
 * PG 不可用返回 NULL，调用方降级为仅内存任务表。 */
char *db_task_list_json(void)
{
    pthread_mutex_lock(&g_lock);
    if (ensure_conn_locked() != 0) {
        pthread_mutex_unlock(&g_lock);
        return NULL;
    }
    const char *sql =
        "SELECT task_id, task_type, status, elapsed_ms,"
        " EXTRACT(EPOCH FROM created_at)::bigint"
        " FROM geos_tasks ORDER BY created_at DESC";
    PGresult *r = PQexec(g_conn, sql);
    if (PQresultStatus(r) != PGRES_TUPLES_OK) {
        fprintf(stderr, "[db] 任务历史查询失败: %s\n", PQresultErrorMessage(r));
        PQclear(r);
        pthread_mutex_unlock(&g_lock);
        return NULL;
    }
    cJSON *arr = cJSON_CreateArray();
    int n = PQntuples(r);
    for (int i = 0; i < n; i++) {
        cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "task_id", PQgetvalue(r, i, 0));
        cJSON_AddStringToObject(o, "type", PQgetvalue(r, i, 1));
        cJSON_AddStringToObject(o, "status", PQgetvalue(r, i, 2));        cJSON_AddNumberToObject(o, "elapsed_ms", strtod(PQgetvalue(r, i, 3), NULL));
        cJSON_AddNumberToObject(o, "created_at",
                                (double)strtoll(PQgetvalue(r, i, 4), NULL, 10));
        cJSON_AddItemToArray(arr, o);
    }
    PQclear(r);
    pthread_mutex_unlock(&g_lock);
    char *s = cJSON_PrintUnformatted(arr);
    cJSON_Delete(arr);
    return s ? s : strdup("[]");
}

/* 删除单个任务记录（按 task_id）。返回: 0 成功, 1 不存在, -1 失败 */
int db_task_delete(const char *task_id)
{
    pthread_mutex_lock(&g_lock);
    if (ensure_conn_locked() != 0) { pthread_mutex_unlock(&g_lock); return -1; }
    const char *sql = "DELETE FROM geos_tasks WHERE task_id = $1";
    const char *pv[1] = { task_id };
    PGresult *r = PQexecParams(g_conn, sql, 1, NULL, pv, NULL, NULL, 0);
    if (PQresultStatus(r) != PGRES_COMMAND_OK) {
        fprintf(stderr, "[db] 任务删除失败: %s\n", PQresultErrorMessage(r));
        PQclear(r); pthread_mutex_unlock(&g_lock); return -1;
    }
    int affected = atoi(PQcmdTuples(r));
    PQclear(r); pthread_mutex_unlock(&g_lock);
    return affected > 0 ? 0 : 1;
}

/* 清空所有任务记录。返回: 0 成功, -1 失败 */
int db_task_clear_all(void)
{
    pthread_mutex_lock(&g_lock);
    if (ensure_conn_locked() != 0) { pthread_mutex_unlock(&g_lock); return -1; }
    const char *sql = "DELETE FROM geos_tasks";
    PGresult *r = PQexec(g_conn, sql);
    int rc = (PQresultStatus(r) == PGRES_COMMAND_OK) ? 0 : -1;
    if (rc != 0) fprintf(stderr, "[db] 任务清空失败: %s\n", PQresultErrorMessage(r));
    PQclear(r); pthread_mutex_unlock(&g_lock);
    return rc;
}

/* ================= 空间对象留档（geos_features） ================= */

static const char *FEATURES_SCHEMA_SQL =
    "CREATE TABLE IF NOT EXISTS geos_features ("
    "  id BIGSERIAL PRIMARY KEY,"
    "  name VARCHAR(128) NOT NULL DEFAULT '',"
    "  fclass VARCHAR(32) NOT NULL DEFAULT '',"
    "  wkt TEXT NOT NULL,"
    "  minx DOUBLE PRECISION NOT NULL DEFAULT 0,"
    "  miny DOUBLE PRECISION NOT NULL DEFAULT 0,"
    "  maxx DOUBLE PRECISION NOT NULL DEFAULT 0,"
    "  maxy DOUBLE PRECISION NOT NULL DEFAULT 0,"
    "  properties JSONB,"
    "  created_at TIMESTAMPTZ NOT NULL DEFAULT now(),"
    "  updated_at TIMESTAMPTZ NOT NULL DEFAULT now()"
    ");"
    "CREATE INDEX IF NOT EXISTS geos_features_bbox_idx"
    "  ON geos_features (minx, miny, maxx, maxy);"
    "CREATE INDEX IF NOT EXISTS geos_features_fclass_idx"
    "  ON geos_features (fclass);";

static int g_features_ready = 0;

/* 持锁状态下确保连接可用（断线自动重连并重建任务表） */
static int ensure_conn_locked(void)
{
    /* 旧连接可能已失效（PG 重启/网络中断）：先探活，坏连接丢弃重连 */
    if (g_conn) {
        PGresult *ping = PQexec(g_conn, "SELECT 1");
        if (!ping || PQresultStatus(ping) != PGRES_TUPLES_OK) {
            PQclear(ping);
            PQfinish(g_conn);
            g_conn = NULL;
            g_features_ready = 0; /* 新连接上需重建 features 表 */
        } else {
            PQclear(ping);
        }
    }
    if (g_conn) return 0;
    g_conn = PQconnectdb(g_conninfo);
    if (PQstatus(g_conn) != CONNECTION_OK) {
        fprintf(stderr, "[db] 连接失败（留档降级为不可用）: %s\n",
                PQerrorMessage(g_conn));
        PQfinish(g_conn);
        g_conn = NULL;
        return -1;
    }
    PGresult *r = PQexec(g_conn, SCHEMA_SQL);
    if (PQresultStatus(r) != PGRES_COMMAND_OK) {
        fprintf(stderr, "[db] 建表失败: %s\n", PQresultErrorMessage(r));
        PQclear(r);
        PQfinish(g_conn);
        g_conn = NULL;
        return -1;
    }
    PQclear(r);
    return 0;
}

/* 持锁状态下确保连接 + features 表就绪（CRUD 强制可用，失败直接报错） */
static int features_ensure_locked(void)
{
    /* 每次都经 ensure_conn_locked 探活重连：连接可能被 PG 重启/网络中断悄悄杀掉，
     * 若仅凭 ready 标志跳过探活，死连接上 PQexec 返回 NULL（错误信息为空），
     * 且无人复位 g_features_ready，导致 features 接口永久 503 直至进程重启 */
    if (ensure_conn_locked() != 0) {
        g_features_ready = 0;
        return -1;
    }
    if (g_features_ready) return 0;
    PGresult *r = PQexec(g_conn, FEATURES_SCHEMA_SQL);
    if (PQresultStatus(r) != PGRES_COMMAND_OK) {
        fprintf(stderr, "[db] geos_features 建表失败: %s\n",
                PQresultErrorMessage(r));
        PQclear(r);
        return -1;
    }
    PQclear(r);
    g_features_ready = 1;
    return 0;
}

int db_features_ready(void)
{
    pthread_mutex_lock(&g_lock);
    int ok = features_ensure_locked() == 0;
    pthread_mutex_unlock(&g_lock);
    return ok;
}

void db_feature_free(GeoFeature *f)
{
    if (!f) return;
    free(f->wkt);
    free(f->properties);
    memset(f, 0, sizeof(*f));
}

/* SELECT 列序：id,name,fclass,wkt,minx,miny,maxx,maxy,props,created,updated */
static int feature_from_row(PGresult *r, int row, GeoFeature *f)
{
    memset(f, 0, sizeof(*f));
    f->id = atol(PQgetvalue(r, row, 0));
    snprintf(f->name, sizeof(f->name), "%s", PQgetvalue(r, row, 1));
    snprintf(f->fclass, sizeof(f->fclass), "%s", PQgetvalue(r, row, 2));
    f->wkt = strdup(PQgetvalue(r, row, 3));
    if (!f->wkt) return -1;
    f->minx = atof(PQgetvalue(r, row, 4));
    f->miny = atof(PQgetvalue(r, row, 5));
    f->maxx = atof(PQgetvalue(r, row, 6));
    f->maxy = atof(PQgetvalue(r, row, 7));
    const char *props = PQgetvalue(r, row, 8);
    if (props && *props) {
        f->properties = strdup(props);
        if (!f->properties) { free(f->wkt); f->wkt = NULL; return -1; }
    }
    f->created_at = atol(PQgetvalue(r, row, 9));
    f->updated_at = atol(PQgetvalue(r, row, 10));
    return 0;
}

#define FEAT_COLS \
    "id,name,fclass,wkt,minx,miny,maxx,maxy,COALESCE(properties::text,'')," \
    "EXTRACT(EPOCH FROM created_at)::bigint,EXTRACT(EPOCH FROM updated_at)::bigint"

static const char *FEATURES_UPDATES_SQL =
    "UPDATE geos_features SET name=$2, fclass=$3, wkt=$4,"
    " minx=$5, miny=$6, maxx=$7, maxy=$8,"
    " properties=CASE WHEN $9='' THEN NULL ELSE $9::jsonb END, updated_at=now()"
    " WHERE id=$1";

int db_feature_insert(const char *name, const char *fclass, const char *wkt,
                      double minx, double miny, double maxx, double maxy,
                      const char *properties, long *out_id)
{
    pthread_mutex_lock(&g_lock);
    int rc = -1;
    if (features_ensure_locked() != 0) goto out;

    const char *sql =
        "INSERT INTO geos_features(name,fclass,wkt,minx,miny,maxx,maxy,properties)"
        " VALUES ($1,$2,$3,$4,$5,$6,$7, CASE WHEN $8='' THEN NULL ELSE $8::jsonb END)"
        " RETURNING id";
    char mn[32], my[32], mx[32], my2[32];
    snprintf(mn, sizeof(mn), "%.9f", minx);
    snprintf(my, sizeof(my), "%.9f", miny);
    snprintf(mx, sizeof(mx), "%.9f", maxx);
    snprintf(my2, sizeof(my2), "%.9f", maxy);
    const char *pv[8] = { name, fclass, wkt, mn, my, mx, my2,
                          properties ? properties : "" };
    PGresult *r = PQexecParams(g_conn, sql, 8, NULL, pv, NULL, NULL, 0);
    if (PQresultStatus(r) != PGRES_TUPLES_OK || PQntuples(r) < 1) {
        fprintf(stderr, "[db] feature insert 失败: %s\n", PQresultErrorMessage(r));
    } else {
        if (out_id) *out_id = atol(PQgetvalue(r, 0, 0));
        rc = 0;
    }
    PQclear(r);
out:
    pthread_mutex_unlock(&g_lock);
    return rc;
}

int db_feature_update(long id, const char *name, const char *fclass,
                      const char *wkt,
                      double minx, double miny, double maxx, double maxy,
                      const char *properties)
{
    pthread_mutex_lock(&g_lock);
    int rc = -1;
    if (features_ensure_locked() != 0) goto out;

    char cid[24], mn[32], my[32], mx[32], my2[32];
    snprintf(cid, sizeof(cid), "%ld", id);
    snprintf(mn, sizeof(mn), "%.9f", minx);
    snprintf(my, sizeof(my), "%.9f", miny);
    snprintf(mx, sizeof(mx), "%.9f", maxx);
    snprintf(my2, sizeof(my2), "%.9f", maxy);
    const char *pv[9] = { cid, name, fclass, wkt, mn, my, mx, my2,
                          properties ? properties : "" };
    PGresult *r = PQexecParams(g_conn, FEATURES_UPDATES_SQL, 9, NULL, pv,
                               NULL, NULL, 0);
    if (PQresultStatus(r) != PGRES_COMMAND_OK) {
        fprintf(stderr, "[db] feature update 失败: %s\n", PQresultErrorMessage(r));
    } else {
        rc = strcmp(PQcmdTuples(r), "0") == 0 ? 1 : 0;   /* 1 = 未找到 */
    }
    PQclear(r);
out:
    pthread_mutex_unlock(&g_lock);
    return rc;
}

int db_feature_delete(long id)
{
    pthread_mutex_lock(&g_lock);
    int rc = -1;
    if (features_ensure_locked() != 0) goto out;

    char cid[24];
    snprintf(cid, sizeof(cid), "%ld", id);
    const char *pv[1] = { cid };
    PGresult *r = PQexecParams(g_conn,
        "DELETE FROM geos_features WHERE id=$1", 1, NULL, pv, NULL, NULL, 0);
    if (PQresultStatus(r) != PGRES_COMMAND_OK) {
        fprintf(stderr, "[db] feature delete 失败: %s\n", PQresultErrorMessage(r));
    } else {
        rc = strcmp(PQcmdTuples(r), "0") == 0 ? 1 : 0;
    }
    PQclear(r);
out:
    pthread_mutex_unlock(&g_lock);
    return rc;
}

int db_feature_get(long id, GeoFeature *out)
{
    pthread_mutex_lock(&g_lock);
    int rc = -1;
    if (features_ensure_locked() != 0) goto out;

    char cid[24];
    snprintf(cid, sizeof(cid), "%ld", id);
    char sql[512];
    snprintf(sql, sizeof(sql), "SELECT " FEAT_COLS " FROM geos_features WHERE id=$1");
    const char *pv[1] = { cid };
    PGresult *r = PQexecParams(g_conn, sql, 1, NULL, pv, NULL, NULL, 0);
    if (PQresultStatus(r) != PGRES_TUPLES_OK) {
        fprintf(stderr, "[db] feature get 失败: %s\n", PQresultErrorMessage(r));
    } else if (PQntuples(r) < 1) {
        rc = 1;   /* 未找到 */
    } else {
        rc = feature_from_row(r, 0, out);
    }
    PQclear(r);
out:
    pthread_mutex_unlock(&g_lock);
    return rc;
}

/* 构造 WHERE 子句与参数（fclass/q/bbox），返回拼接后的参数个数 */
static int features_build_where(const char *fclass, const char *q,
                                const double bbox[4],
                                char *where, size_t where_len,
                                const char *pv[], char bufs[][64])
{
    int n = 0;
    where[0] = '\0';
    if (fclass && *fclass) {
        strncat(where, " AND fclass=$1", where_len - strlen(where) - 1);
        pv[n] = fclass;
        n++;
    }
    if (q && *q) {
        char pat[128];
        snprintf(pat, sizeof(pat), "%%%s%%", q);
        int idx = n + 1;
        snprintf(where + strlen(where), where_len - strlen(where),
                 " AND name ILIKE $%d", idx);
        snprintf(bufs[n], 64, "%s", pat);
        pv[n] = bufs[n];
        n++;
    }
    if (bbox) {
        int i1 = n + 1, i2 = n + 2, i3 = n + 3, i4 = n + 4;
        /* 参数顺序为 (qminx,qminy,qmaxx,qmaxy)=(i1,i2,i3,i4)：
           相交条件 feature.minx<=qmaxx && feature.maxx>=qminx &&
                    feature.miny<=qmaxy && feature.maxy>=qminy */
        snprintf(where + strlen(where), where_len - strlen(where),
                 " AND minx <= $%d AND maxx >= $%d AND miny <= $%d AND maxy >= $%d",
                 i3, i1, i4, i2);
        snprintf(bufs[n],     64, "%.9f", bbox[0]);
        snprintf(bufs[n + 1], 64, "%.9f", bbox[1]);
        snprintf(bufs[n + 2], 64, "%.9f", bbox[2]);
        snprintf(bufs[n + 3], 64, "%.9f", bbox[3]);
        pv[n]     = bufs[n];
        pv[n + 1] = bufs[n + 1];
        pv[n + 2] = bufs[n + 2];
        pv[n + 3] = bufs[n + 3];
        n += 4;
    }
    return n;
}

int db_feature_list(const char *fclass, const char *q, const double bbox[4],
                    int limit, int offset,
                    GeoFeature **out_arr, int *out_n, long *out_total)
{
    if (limit <= 0) limit = 50;
    if (limit > 500) limit = 500;
    if (offset < 0) offset = 0;

    pthread_mutex_lock(&g_lock);
    int rc = -1;
    if (features_ensure_locked() != 0) goto out;

    char where[512];
    const char *pv[8];
    char bufs[8][64];
    int np = features_build_where(fclass, q, bbox, where, sizeof(where), pv, bufs);

    char sql[1024];
    if (out_total) {
        snprintf(sql, sizeof(sql), "SELECT count(*) FROM geos_features WHERE 1=1%s",
                 where);
        PGresult *r = PQexecParams(g_conn, sql, np, NULL, pv, NULL, NULL, 0);
        if (PQresultStatus(r) == PGRES_TUPLES_OK && PQntuples(r) >= 1)
            *out_total = atol(PQgetvalue(r, 0, 0));
        else {
            fprintf(stderr, "[db] feature count 失败: %s\n",
                    PQresultErrorMessage(r));
            PQclear(r);
            goto out;
        }
        PQclear(r);
    }

    char lim[24], off[24];
    snprintf(lim, sizeof(lim), "%d", limit);
    snprintf(off, sizeof(off), "%d", offset);
    snprintf(sql, sizeof(sql),
             "SELECT " FEAT_COLS " FROM geos_features WHERE 1=1%s"
             " ORDER BY id DESC LIMIT $%d OFFSET $%d",
             where, np + 1, np + 2);
    const char *pv2[10];
    for (int i = 0; i < np; i++) pv2[i] = pv[i];
    pv2[np]     = lim;
    pv2[np + 1] = off;

    PGresult *r = PQexecParams(g_conn, sql, np + 2, NULL, pv2, NULL, NULL, 0);
    if (PQresultStatus(r) != PGRES_TUPLES_OK) {
        fprintf(stderr, "[db] feature list 失败: %s\n", PQresultErrorMessage(r));
        PQclear(r);
        goto out;
    }
    int nt = PQntuples(r);
    GeoFeature *arr = nt > 0 ? calloc((size_t)nt, sizeof(GeoFeature)) : NULL;
    if (nt > 0 && !arr) { PQclear(r); goto out; }
    for (int i = 0; i < nt; i++) {
        if (feature_from_row(r, i, &arr[i]) != 0) {
            for (int j = 0; j < i; j++) db_feature_free(&arr[j]);
            free(arr);
            PQclear(r);
            goto out;
        }
    }
    PQclear(r);
    *out_arr = arr;
    *out_n = nt;
    rc = 0;
out:
    pthread_mutex_unlock(&g_lock);
    return rc;
}
