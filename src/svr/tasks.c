/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

/**
 * tasks.c - 慢任务引擎：任务表 + 队列 + worker 线程池 + 全局计算锁
 *
 * 并发设计（服务并发安全的核心）：
 *  - libgeosfun 基于 GEOS 全局上下文（非 _r 接口），非线程安全；
 *  - g_geo_lock 串行化所有触碰 GEOS/GDAL 上下文的库调用；
 *  - MHD 每连接一线程接收请求（并发收包），计算段统一持锁执行；
 *  - 慢任务（coverage/integrate）经任务队列由 worker 线程池执行，
 *    执行期间同样持锁，同步几何接口可能等待或超时 503，属预期行为；
 *  - 任务表/队列各自互斥锁保护；任务状态流转即时经 DB/Redis/MQTT 广播。
 */
#include "tasks.h"
#include "db.h"
#include "redis_client.h"
#include "mqtt_client.h"

#include "geosfun.h"
#include "signal_coverage.h"
#include "spatial_tiff_integration.h"
#include "dem_merge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <libgen.h>
#include <sys/stat.h>
#include <errno.h>
#include <pthread.h>
#include <cjson/cJSON.h>

/* ---------------- 全局状态 ---------------- */
static GeosConfig g_cfg;
static volatile int g_run = 0;

/* 任务表（环形复用，线性检索） */
static GeoTask *g_tbl = NULL;
static int g_tbl_cap = 0;
static pthread_mutex_t g_tbl_lock = PTHREAD_MUTEX_INITIALIZER;

/* 任务队列（存任务号，worker 消费） */
static char (*g_q)[64] = NULL;
static int g_q_cap = 0, g_q_len = 0, g_q_head = 0;
static pthread_mutex_t g_q_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  g_q_cond = PTHREAD_COND_INITIALIZER;

/* 全局计算锁：保护 GEOS 全局上下文 */
static pthread_mutex_t g_geo_lock = PTHREAD_MUTEX_INITIALIZER;

static pthread_t *g_workers = NULL;
static int g_worker_cnt = 0;

int geo_lock_trywait(int timeout_sec)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += timeout_sec > 0 ? timeout_sec : 10;
    return pthread_mutex_timedlock(&g_geo_lock, &ts);
}

void geo_lock_release(void)
{
    pthread_mutex_unlock(&g_geo_lock);
}

/* ---------------- 小工具 ---------------- */
static long now_s(void) { return (long)time(NULL); }

static double mono_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

const char *task_status_str(int st)
{
    switch (st) {
    case TASK_PENDING: return "pending";
    case TASK_RUNNING: return "running";
    case TASK_DONE:    return "done";
    default:           return "error";
    }
}

static const char *jstr(const cJSON *obj, const char *key)
{
    const cJSON *v = cJSON_GetObjectItemCaseSensitive(obj, key);
    return (v && cJSON_IsString(v) && v->valuestring) ? v->valuestring : "";
}

static double jnum(const cJSON *obj, const char *key, double def)
{
    const cJSON *v = cJSON_GetObjectItemCaseSensitive(obj, key);
    return (v && cJSON_IsNumber(v)) ? v->valuedouble : def;
}

/* 状态变化广播（DB/Redis/MQTT 尽力而为，失败不影响任务） */
static void notify_status(const GeoTask *t)
{
    char mini[768];
    snprintf(mini, sizeof(mini),
             "{\"task_id\":\"%.63s\",\"type\":\"%.15s\",\"status\":\"%s\"}",
             t->id, t->type, task_status_str(t->status));
    db_task_upsert(t);
    redis_task_set(t->id, mini);
    mqtt_event("task.status", mini);
}

/* 更新任务表中该任务的动态字段（status/message/zip/耗时/时间） */
static void task_update_fields(const GeoTask *t)
{
    pthread_mutex_lock(&g_tbl_lock);
    for (int i = 0; i < g_tbl_cap; i++) {
        if (g_tbl[i].id[0] && !strcmp(g_tbl[i].id, t->id)) {
            g_tbl[i].status      = t->status;
            snprintf(g_tbl[i].message, sizeof(g_tbl[i].message), "%s", t->message);
            snprintf(g_tbl[i].zip_path, sizeof(g_tbl[i].zip_path), "%s", t->zip_path);
            g_tbl[i].elapsed_ms  = t->elapsed_ms;
            g_tbl[i].started_at  = t->started_at;
            g_tbl[i].finished_at = t->finished_at;
            break;
        }
    }
    pthread_mutex_unlock(&g_tbl_lock);
}

int task_snapshot(const char *id, GeoTask *out)
{
    int found = -1;
    pthread_mutex_lock(&g_tbl_lock);
    for (int i = 0; i < g_tbl_cap; i++) {
        if (g_tbl[i].id[0] && !strcmp(g_tbl[i].id, id)) {
            *out = g_tbl[i];
            found = 0;
            break;
        }
    }
    pthread_mutex_unlock(&g_tbl_lock);
    return found;
}

/* ---------------- 产物处理 ---------------- */
/* 打包任务目录为 output_dir/<id>.zip（参照 sig_deploy 的 zip 方式） */
static void pack_zip(GeoTask *t)
{
    char cmd[1400];
    snprintf(cmd, sizeof(cmd),
             "cd '%s' && zip -q -r '../%s.zip' . >/dev/null 2>&1", t->out_dir, t->id);
    if (system(cmd) == 0) {
        char zip[512];
        char *dup = strdup(t->out_dir);
        char *dir  = dirname(dup);
        snprintf(zip, sizeof(zip), "%s/%s.zip", dir, t->id);
        snprintf(t->zip_path, sizeof(t->zip_path), "%s", zip);
        free(dup);
    }
}

/* 列出任务目录内文件，返回 JSON 数组字符串（malloc） */
static char *list_files_json(const char *dir)
{
    cJSON *arr = cJSON_CreateArray();
    DIR *d = opendir(dir);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (e->d_name[0] == '.') continue;
            char p[1024];
            snprintf(p, sizeof(p), "%s/%s", dir, e->d_name);
            struct stat st;
            if (stat(p, &st) == 0 && S_ISREG(st.st_mode))
                cJSON_AddItemToArray(arr, cJSON_CreateString(e->d_name));
        }
        closedir(d);
    }
    char *s = cJSON_PrintUnformatted(arr);
    cJSON_Delete(arr);
    return s ? s : strdup("[]");
}

/* ---------------- 任务执行体 ---------------- */
static void run_coverage(GeoTask *t, const char *params_json)
{
    cJSON *p = cJSON_Parse(params_json);
    int rc = -1;
    char msg[384] = "";
    double t0 = mono_ms();

    if (!p) {
        snprintf(msg, sizeof(msg), "参数 JSON 解析失败");
    } else if (!cJSON_HasObjectItem(p, "lon") || !cJSON_HasObjectItem(p, "lat")) {
        snprintf(msg, sizeof(msg), "缺少 lon/lat 参数");
        cJSON_Delete(p);
        p = NULL;
    }

    if (p) {
        signal_source_t src;
        memset(&src, 0, sizeof(src));
        src.longitude      = jnum(p, "lon", 0);
        src.latitude       = jnum(p, "lat", 0);
        src.altitude       = jnum(p, "altitude", 100);
        src.frequency      = jnum(p, "frequency", 3500);
        src.power          = jnum(p, "power", 40);
        src.antenna_gain   = jnum(p, "antenna_gain", 0);
        src.elevation_angle = jnum(p, "elevation_angle", 5);
        src.min_elevation  = jnum(p, "min_elevation", 1);
        int model          = (int)jnum(p, "model", 0);
        double max_distance = jnum(p, "max_distance", 0);
        double step        = jnum(p, "step_distance", 100);
        const char *dem    = jstr(p, "dem_path");

        terrain_config_t terrain;
        memset(&terrain, 0, sizeof(terrain));
        int has_terrain = 0;
        coverage_result_t cres;
        memset(&cres, 0, sizeof(cres));

        /* ---- 计算段：持全局计算锁 ---- */
        pthread_mutex_lock(&g_geo_lock);
        if (dem[0] && load_dem_from_file(dem, &terrain) != 0) {
            snprintf(msg, sizeof(msg), "DEM 加载失败: %.200s", dem);
        } else {
            has_terrain = dem[0] ? 1 : 0;
            if (max_distance <= 0)
                max_distance = calculate_max_distance_by_elevation(
                    src.elevation_angle, src.altitude);
            rc = calculate_signal_coverage(&src, has_terrain ? &terrain : NULL,
                                           (propagation_model_t)model,
                                           max_distance, step, &cres);
            if (rc == 0) {
                char shp[600];
                snprintf(shp, sizeof(shp), "%s/coverage.shp", t->out_dir);
                if (export_coverage_to_shapefile(&cres, shp) != 0)
                    snprintf(msg, sizeof(msg), "覆盖计算完成（%d 层），但 Shapefile 导出失败",
                             cres.num_levels);
            }
        }
        pthread_mutex_unlock(&g_geo_lock);
        /* ---- 计算段结束 ---- */

        if (rc == 0 && !msg[0])
            snprintf(msg, sizeof(msg), "信号覆盖计算完成：%d 个高度层，最大距离 %.0f 米",
                     cres.num_levels, max_distance);
        if (rc == 0)
            free_coverage_result(&cres);
        if (has_terrain)
            free_terrain_config(&terrain);
        cJSON_Delete(p);
    }

    t->elapsed_ms  = mono_ms() - t0;
    t->finished_at = now_s();
    snprintf(t->message, sizeof(t->message), "%s", msg);
    t->status = (rc == 0 && !strstr(msg, "失败")) ? TASK_DONE : TASK_ERROR;
    if (t->status == TASK_DONE)
        pack_zip(t);
}

static void run_integrate(GeoTask *t, const char *params_json)
{
    cJSON *p = cJSON_Parse(params_json);
    int rc = -1;
    char msg[384] = "";
    double t0 = mono_ms();

    if (!p) {
        snprintf(msg, sizeof(msg), "参数 JSON 解析失败");
    } else {
        const char *spatial = jstr(p, "spatial_path");
        const char *tiff    = jstr(p, "tiff_path");
        if (!spatial[0] || !tiff[0]) {
            snprintf(msg, sizeof(msg), "缺少 spatial_path/tiff_path 参数");
        } else {
            char out[600];
            snprintf(out, sizeof(out), "%s/integrated.tif", t->out_dir);
            integration_result_t r;
            memset(&r, 0, sizeof(r));

            /* 需求 89（geosview 数据融合高度）：可选 height，矢量范围以该值填充 */
            cJSON *hitem = cJSON_GetObjectItem(p, "height");
            double fill = (hitem && cJSON_IsNumber(hitem)) ? hitem->valuedouble : 255.0;

            /* 2026-11 重构: auto_integrate 内部已改用 GDALRasterizeLayersBuf，
             * 不再直接触碰 GEOS 全局上下文，无需持 g_geo_lock */
            rc = auto_integrate_spatial_with_tiff_fill(spatial, tiff, out, fill, &r);

            if (rc == 0)
                snprintf(msg, sizeof(msg), "整合完成：%s", r.status_message);
            else if (r.status_message[0])
                snprintf(msg, sizeof(msg), "空间数据与 TIFF 整合失败：%s", r.status_message);
            else
                snprintf(msg, sizeof(msg), "空间数据与 TIFF 整合失败");
        }
        cJSON_Delete(p);
    }

    t->elapsed_ms  = mono_ms() - t0;
    t->finished_at = now_s();
    snprintf(t->message, sizeof(t->message), "%s", msg);
    t->status = rc == 0 ? TASK_DONE : TASK_ERROR;
    if (t->status == TASK_DONE)
        pack_zip(t);
}

/* ---------------- DEM 高程融合任务 ---------------- */

/* 读取整个文本文件到 malloc 缓冲（调用方 free）；失败返回 NULL */
static char *read_text_file(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
    long sz = ftell(fp);
    if (sz < 0 || sz > 32 * 1024 * 1024) { fclose(fp); return NULL; }
    rewind(fp);
    char *buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(fp); return NULL; }
    size_t rd = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    buf[rd] = '\0';
    return buf;
}

/* GeoJSON（FeatureCollection / 单 Feature / 裸几何）→ 多边形数组与对应高度。
 * Feature 的 properties.height 优先于 def_height；只接受 Polygon/MultiPolygon。
 * 成功返回 0，polys/heights/n 回填（调用方销毁几何并 free 数组）。 */
static int geojson_to_polygons(const char *text, double def_height,
                               GEOSGeometry ***polys_out, double **heights_out,
                               int *n_out, char *msg, size_t msgsz)
{
    cJSON *root = cJSON_Parse(text);
    if (!root) {
        snprintf(msg, msgsz, "GeoJSON 解析失败");
        return -1;
    }

    cJSON *feats = cJSON_GetObjectItemCaseSensitive(root, "features");
    int is_fc = (feats && cJSON_IsArray(feats));
    int n_total = is_fc ? cJSON_GetArraySize(feats) : 1;
    if (n_total <= 0) {
        snprintf(msg, msgsz, "GeoJSON 中没有要素");
        cJSON_Delete(root);
        return -1;
    }

    GEOSGeoJSONReader *reader = GEOSGeoJSONReader_create();
    GEOSGeometry **polys = calloc((size_t)n_total, sizeof(GEOSGeometry *));
    double *heights = calloc((size_t)n_total, sizeof(double));
    if (!reader || !polys || !heights) {
        snprintf(msg, msgsz, "内存分配失败");
        if (reader) GEOSGeoJSONReader_destroy(reader);
        free(polys);
        free(heights);
        cJSON_Delete(root);
        return -1;
    }

    int n = 0, rc = 0;
    for (int i = 0; i < n_total; i++) {
        cJSON *item = is_fc ? cJSON_GetArrayItem(feats, i) : root;
        cJSON *geom = cJSON_GetObjectItemCaseSensitive(item, "geometry");
        if (!geom && !is_fc) geom = item; /* 裸几何 */
        if (!geom) {
            snprintf(msg, msgsz, "第 %d 个要素缺少 geometry", i + 1);
            rc = -1;
            break;
        }
        double h = def_height;
        cJSON *props = cJSON_GetObjectItemCaseSensitive(item, "properties");
        cJSON *ph = props ? cJSON_GetObjectItemCaseSensitive(props, "height") : NULL;
        if (ph && cJSON_IsNumber(ph)) h = ph->valuedouble;

        char *gj = cJSON_PrintUnformatted(geom);
        GEOSGeometry *g = gj ? GEOSGeoJSONReader_readGeometry(reader, gj) : NULL;
        free(gj);
        if (!g) {
            snprintf(msg, msgsz, "第 %d 个几何解析失败", i + 1);
            rc = -1;
            break;
        }
        int tid = GEOSGeomTypeId(g);
        if (tid != GEOS_POLYGON && tid != GEOS_MULTIPOLYGON) {
            snprintf(msg, msgsz, "第 %d 个几何非 Polygon/MultiPolygon", i + 1);
            GEOSGeom_destroy(g);
            rc = -1;
            break;
        }
        polys[n] = g;
        heights[n] = h;
        n++;
    }
    GEOSGeoJSONReader_destroy(reader);
    cJSON_Delete(root);

    if (rc != 0) {
        for (int i = 0; i < n; i++) GEOSGeom_destroy(polys[i]);
        free(polys);
        free(heights);
        return -1;
    }
    *polys_out = polys;
    *heights_out = heights;
    *n_out = n;
    return 0;
}

static void run_dem_merge(GeoTask *t, const char *params_json)
{
    cJSON *p = cJSON_Parse(params_json);
    int rc = -1;
    char msg[512] = "";
    double t0 = mono_ms();

    if (!p) {
        snprintf(msg, sizeof(msg), "参数 JSON 解析失败");
    } else {
        const char *dem   = jstr(p, "dem_path");
        const char *gjf   = jstr(p, "geojson_path");
        double height     = jnum(p, "height", 0);
        int mode          = (int)jnum(p, "mode", 0);

        /* geojson 允许字符串或内联对象，统一展开为文本 */
        const cJSON *gjobj = cJSON_GetObjectItemCaseSensitive(p, "geojson");
        char *gj_text = NULL;
        if (gjobj && !cJSON_IsString(gjobj))
            gj_text = cJSON_PrintUnformatted(gjobj);
        const char *gj = (gjobj && cJSON_IsString(gjobj) && gjobj->valuestring)
                             ? gjobj->valuestring : gj_text;

        const char *text = NULL;   /* GeoJSON 文本 */
        char *heap_text  = NULL;   /* 文件方式读取的缓冲（结束时 free） */
        if (!dem[0]) {
            snprintf(msg, sizeof(msg), "缺少 dem_path 参数");
        } else if (gj && gj[0]) {
            text = gj;
            /* 手绘 GeoJSON 留档到产物目录（尽力而为） */
            char draw[700];
            snprintf(draw, sizeof(draw), "%s/draw.geojson", t->out_dir);
            FILE *fp = fopen(draw, "wb");
            if (fp) {
                fwrite(gj, 1, strlen(gj), fp);
                fclose(fp);
            }
        } else if (gjf[0]) {
            heap_text = read_text_file(gjf);
            if (!heap_text)
                snprintf(msg, sizeof(msg), "GeoJSON 文件读取失败: %.200s", gjf);
            text = heap_text ? heap_text : "";
        } else {
            snprintf(msg, sizeof(msg), "缺少 geojson/geojson_path 参数");
        }

        if (text && text[0]) {
            GEOSGeometry **polys = NULL;
            double *heights = NULL;
            int n = 0;

            /* ---- 锁覆盖整个 GEOS 段：geojson_to_polygons 用 GEOSGeoJSONReader（无 _r 版）
             * 和 GEOSGeom_destroy 都依赖全局 GEOS 上下文；merge_elevation 内部已改用 GDAL 栅格化
             * （只在 WKT 序列化 polygon 名时触碰 GEOSWKTWriter，也需加锁） */
            pthread_mutex_lock(&g_geo_lock);

            if (geojson_to_polygons(text, height, &polys, &heights, &n,
                                    msg, sizeof(msg)) == 0) {
                char out[600];
                snprintf(out, sizeof(out), "%s/dem_merged.tif", t->out_dir);
                char stat[512] = "";
                rc = merge_elevation(dem, polys, heights, n, mode, out,
                                     stat, sizeof(stat));
                if (rc == 0)
                    snprintf(msg, sizeof(msg), "DEM 高程融合完成：%d 个多边形，%s",
                             n, stat);
                else
                    snprintf(msg, sizeof(msg), "DEM 高程融合失败: %.200s", stat);
                for (int i = 0; i < n; i++) GEOSGeom_destroy(polys[i]);
                free(polys);
                free(heights);
            }

            pthread_mutex_unlock(&g_geo_lock);
        }
        free(heap_text);
        free(gj_text);
        cJSON_Delete(p);
    }

    t->elapsed_ms  = mono_ms() - t0;
    t->finished_at = now_s();
    snprintf(t->message, sizeof(t->message), "%s", msg);
    t->status = rc == 0 ? TASK_DONE : TASK_ERROR;
    if (t->status == TASK_DONE)
        pack_zip(t);
}

static void execute(GeoTask *t)
{
    t->started_at = now_s();
    t->status     = TASK_RUNNING;
    snprintf(t->message, sizeof(t->message), "");
    task_update_fields(t);
    notify_status(t);

    if (!strcmp(t->type, "coverage"))       run_coverage(t, t->params);
    else if (!strcmp(t->type, "integrate")) run_integrate(t, t->params);
    else if (!strcmp(t->type, "dem_merge")) run_dem_merge(t, t->params);
    else {
        t->status = TASK_ERROR;
        snprintf(t->message, sizeof(t->message), "未知任务类型: %s", t->type);
        t->elapsed_ms  = 0;
        t->finished_at = now_s();
    }

    task_update_fields(t);
    notify_status(t);
    printf("[task] %s %s -> %s (%.1f ms) %s\n",
           t->id, t->type, task_status_str(t->status), t->elapsed_ms, t->message);
}

/* ---------------- worker 线程 ---------------- */
static void *worker_main(void *arg)
{
    (void)arg;
    for (;;) {
        char id[64];
        pthread_mutex_lock(&g_q_lock);
        while (g_q_len == 0 && g_run)
            pthread_cond_wait(&g_q_cond, &g_q_lock);
        if (!g_run && g_q_len == 0) {
            pthread_mutex_unlock(&g_q_lock);
            break;
        }
        snprintf(id, sizeof(id), "%s", g_q[g_q_head]);
        g_q_head = (g_q_head + 1) % g_q_cap;
        g_q_len--;
        pthread_mutex_unlock(&g_q_lock);

        GeoTask t;
        if (task_snapshot(id, &t) != 0) continue;   /* 可能已被复用覆盖 */
        execute(&t);
    }
    return NULL;
}

/* ---------------- 引擎生命周期 ---------------- */
int tasks_init(const GeosConfig *cfg)
{
    g_cfg = *cfg;
    g_tbl_cap = cfg->task_max > 8 ? cfg->task_max : 8;
    g_q_cap   = g_tbl_cap;
    g_tbl = calloc((size_t)g_tbl_cap, sizeof(GeoTask));
    g_q   = calloc((size_t)g_q_cap, 64);
    if (!g_tbl || !g_q) return -1;

    if (mkdir(cfg->output_dir, 0755) != 0 && errno != EEXIST) {
        fprintf(stderr, "[task] 产物目录创建失败: %s\n", cfg->output_dir);
        return -1;
    }

    g_run = 1;
    g_worker_cnt = cfg->workers > 0 ? cfg->workers : 1;
    g_workers = calloc((size_t)g_worker_cnt, sizeof(pthread_t));
    for (int i = 0; i < g_worker_cnt; i++)
        pthread_create(&g_workers[i], NULL, worker_main, NULL);
    printf("[task] 引擎就绪: workers=%d task_max=%d output=%s\n",
           g_worker_cnt, g_tbl_cap, cfg->output_dir);
    return 0;
}

void tasks_shutdown(void)
{
    pthread_mutex_lock(&g_q_lock);
    g_run = 0;
    pthread_cond_broadcast(&g_q_cond);
    pthread_mutex_unlock(&g_q_lock);
    for (int i = 0; i < g_worker_cnt; i++)
        pthread_join(g_workers[i], NULL);
    free(g_workers);
    free(g_tbl);
    free(g_q);
    g_workers = NULL;
    g_tbl = NULL;
    g_q = NULL;
    g_worker_cnt = 0;
    g_tbl_cap = g_q_cap = 0;
}

/* ---------------- 对外接口 ---------------- */
int task_submit(const char *type, const char *params_json, char *id_out, size_t id_len)
{
    pthread_mutex_lock(&g_tbl_lock);

    /* 找可复用槽位（已完成/失败）；全被占用则拒绝，避免覆盖在途任务 */
    int slot = -1;
    for (int i = 0; i < g_tbl_cap; i++) {
        if (g_tbl[i].id[0] == '\0' ||
            g_tbl[i].status == TASK_DONE || g_tbl[i].status == TASK_ERROR) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        pthread_mutex_unlock(&g_tbl_lock);
        return -1;
    }

    GeoTask *t = &g_tbl[slot];
    memset(t, 0, sizeof(*t));
    static int seq = 0;
    snprintf(t->id, sizeof(t->id), "g%ld_%d", now_s(), ++seq);
    snprintf(t->type, sizeof(t->type), "%s", type);
    snprintf(t->params, sizeof(t->params), "%s", params_json ? params_json : "{}");
    snprintf(t->out_dir, sizeof(t->out_dir), "%s/%s", g_cfg.output_dir, t->id);
    t->status     = TASK_PENDING;
    t->created_at = now_s();
    pthread_mutex_unlock(&g_tbl_lock);

    /* 独立产物目录，避免并发任务互踩 */
    if (mkdir(t->out_dir, 0755) != 0 && errno != EEXIST) {
        t->status = TASK_ERROR;
        snprintf(t->message, sizeof(t->message), "产物目录创建失败");
        return -1;
    }

    pthread_mutex_lock(&g_q_lock);
    int full = (g_q_len >= g_q_cap);
    if (!full) {
        int tail = (g_q_head + g_q_len) % g_q_cap;
        snprintf(g_q[tail], 64, "%s", t->id);
        g_q_len++;
        pthread_cond_signal(&g_q_cond);
    }
    pthread_mutex_unlock(&g_q_lock);
    if (full) {
        t->id[0] = '\0';
        return -1;
    }

    if (id_out && id_len > 0)
        snprintf(id_out, id_len, "%s", t->id);
    return 0;
}

char *task_detail_json(const char *id)
{
    GeoTask t;
    if (task_snapshot(id, &t) != 0) return NULL;

    cJSON *o = cJSON_CreateObject();
    cJSON_AddStringToObject(o, "task_id", t.id);
    cJSON_AddStringToObject(o, "type", t.type);
    cJSON_AddStringToObject(o, "status", task_status_str(t.status));
    cJSON_AddStringToObject(o, "message", t.message);
    cJSON_AddStringToObject(o, "output_dir", t.out_dir);
    if (t.zip_path[0])
        cJSON_AddStringToObject(o, "zip", t.zip_path);
    cJSON_AddNumberToObject(o, "elapsed_ms", t.elapsed_ms);
    cJSON_AddNumberToObject(o, "created_at", (double)t.created_at);
    cJSON_AddNumberToObject(o, "started_at", (double)t.started_at);
    cJSON_AddNumberToObject(o, "finished_at", (double)t.finished_at);

    cJSON *pj = cJSON_Parse(t.params);
    if (pj) cJSON_AddItemToObject(o, "params", pj);
    if (t.status == TASK_DONE || t.status == TASK_ERROR) {
        char *files = list_files_json(t.out_dir);
        if (files) {
            cJSON *fa = cJSON_Parse(files);
            if (fa) cJSON_AddItemToObject(o, "files", fa);
            free(files);
        }
    }
    char *s = cJSON_PrintUnformatted(o);
    cJSON_Delete(o);
    return s;
}

/* 内存任务条目 → JSON 对象 */
static cJSON *task_row_json(const GeoTask *t)
{
    cJSON *o = cJSON_CreateObject();
    cJSON_AddStringToObject(o, "task_id", t->id);
    cJSON_AddStringToObject(o, "type", t->type);
    cJSON_AddStringToObject(o, "status", task_status_str(t->status));
    cJSON_AddNumberToObject(o, "elapsed_ms", t->elapsed_ms);
    cJSON_AddNumberToObject(o, "created_at", (double)t->created_at);
    return o;
}

/* 按创建时间倒序比较（qsort 用） */
static int cmp_task_desc(const void *a, const void *b)
{
    const cJSON *ja = *(const cJSON *const *)a, *jb = *(const cJSON *const *)b;
    const cJSON *ca = cJSON_GetObjectItemCaseSensitive(ja, "created_at");
    const cJSON *cb = cJSON_GetObjectItemCaseSensitive(jb, "created_at");
    double va = (ca && cJSON_IsNumber(ca)) ? ca->valuedouble : 0;
    double vb = (cb && cJSON_IsNumber(cb)) ? cb->valuedouble : 0;
    return (vb > va) - (vb < va);
}

char *task_list_json(void)
{
    /* 历史全量：DB 留档（created_at 倒序）为基底；PG 不可用则降级为仅内存表 */
    cJSON *arr = cJSON_CreateArray();
    char *dbs = db_task_list_json();
    if (dbs) {
        cJSON *dbarr = cJSON_Parse(dbs);
        free(dbs);
        if (dbarr && cJSON_IsArray(dbarr)) {
            cJSON *it;
            cJSON_ArrayForEach(it, dbarr)
                cJSON_AddItemToArray(arr, cJSON_Duplicate(it, 1));
        }
        cJSON_Delete(dbarr);
    }

    /* 内存表覆盖 DB 中同 ID 条目（状态/耗时更新），不在 DB 的新任务追加 */
    pthread_mutex_lock(&g_tbl_lock);
    for (int i = 0; i < g_tbl_cap; i++) {
        if (!g_tbl[i].id[0]) continue;
        cJSON *found = NULL, *it;
        cJSON_ArrayForEach(it, arr) {
            cJSON *jid = cJSON_GetObjectItemCaseSensitive(it, "task_id");
            if (cJSON_IsString(jid) && jid->valuestring &&
                !strcmp(jid->valuestring, g_tbl[i].id)) {
                found = it;
                break;
            }
        }
        if (found)
            cJSON_Delete(cJSON_DetachItemViaPointer(arr, found));
        cJSON_AddItemToArray(arr, task_row_json(&g_tbl[i]));
    }
    pthread_mutex_unlock(&g_tbl_lock);

    /* 整体重排：created_at 倒序（DB 倒序 + 内存追加） */
    int n = cJSON_GetArraySize(arr);
    cJSON **items = malloc(sizeof(cJSON *) * (size_t)(n > 0 ? n : 1));
    if (!items) {
        cJSON_Delete(arr);
        return NULL;
    }
    int k = 0;
    cJSON *it;
    cJSON_ArrayForEach(it, arr) items[k++] = it;
    qsort(items, (size_t)k, sizeof(cJSON *), cmp_task_desc);
    cJSON *sorted = cJSON_CreateArray();
    for (int i = 0; i < k; i++)
        cJSON_AddItemToArray(sorted, cJSON_DetachItemViaPointer(arr, items[i]));
    free(items);
    cJSON_Delete(arr);

    char *arrs = cJSON_PrintUnformatted(sorted);
    cJSON_Delete(sorted);
    size_t cap = (arrs ? strlen(arrs) : 2) + 16;
    char *out = malloc(cap);
    if (out)
        snprintf(out, cap, "{\"tasks\":%s}", arrs ? arrs : "[]");
    free(arrs);
    return out;
}

/* 删除磁盘产物目录 */
static void rm_task_output(const char *out_dir)
{
    if (!out_dir || !out_dir[0]) return;
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "rm -rf \"%s\"", out_dir);
    int rc = system(cmd);
    (void)rc;
}

int task_delete(const char *task_id)
{
    if (!task_id || !task_id[0]) return -1;

    /* 1. 内存表里找 */
    char out_dir[512] = {0};
    pthread_mutex_lock(&g_tbl_lock);
    for (int i = 0; i < g_tbl_cap; i++) {
        if (g_tbl[i].id[0] && !strcmp(g_tbl[i].id, task_id)) {
            snprintf(out_dir, sizeof(out_dir), "%s", g_tbl[i].out_dir);
            g_tbl[i].id[0] = '\0';   /* 清空调用 */
            break;
        }
    }
    pthread_mutex_unlock(&g_tbl_lock);

    /* 2. DB 删除 */
    int db_rc = db_task_delete(task_id);

    /* 3. 磁盘产物也删掉（如果 out_dir 未知就猜默认路径） */
    if (!out_dir[0]) {
        snprintf(out_dir, sizeof(out_dir), "%s/%s", g_cfg.output_dir, task_id);
    }
    rm_task_output(out_dir);

    return db_rc;
}

int task_clear_all(void)
{
    /* 1. 清内存表 */
    pthread_mutex_lock(&g_tbl_lock);
    for (int i = 0; i < g_tbl_cap; i++) {
        if (g_tbl[i].id[0] && g_tbl[i].status != TASK_RUNNING &&
            g_tbl[i].status != TASK_PENDING) {
            rm_task_output(g_tbl[i].out_dir);
            g_tbl[i].id[0] = '\0';
        }
    }
    pthread_mutex_unlock(&g_tbl_lock);

    /* 2. DB 清空 */
    int rc = db_task_clear_all();

    /* 3. 兜底：删 output_dir 下所有子目录 */
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "rm -rf \"%s\"/*", g_cfg.output_dir);
    int s = system(cmd);
    (void)s;

    return rc;
}
