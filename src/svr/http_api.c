/**
 * http_api.c - REST API（libmicrohttpd，参照 mifusvr）
 *
 * 路由：
 *   GET  /api/geos/ping                 健康检查
 *   POST /api/geos/coverage             信号覆盖计算（异步任务）
 *   POST /api/geos/integrate            空间数据-TIFF 整合（异步任务）
 *   POST /api/geos/dem_merge            DEM 高程融合（异步任务）
 *   POST /api/geos/geometry             同步几何运算（见 handle_geometry）
 *   GET  /api/geos/tasks                最近任务列表
 *   GET  /api/geos/task/<id>            任务详情（状态/产物/耗时）
 *   GET  /api/geos/task/<id>/file?name= 任务产物下载（防目录逃逸）
 *   GET  /api/geos/task/<id>/zip        任务产物打包 zip 下载
 *
 * 并发说明：
 *   - MHD 每连接一线程（MHD_USE_THREAD_PER_CONNECTION），并发接收请求；
 *   - 涉及 GEOS 全局上下文的同步几何运算经 geo_lock_trywait() 抢锁，
 *     超时回 503，避免与慢任务争锁时请求无限堆积。
 */
#include "http_api.h"
#include "tasks.h"

#include <microhttpd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cjson/cJSON.h>
#include "geosfun.h"

#define GEOS_SVR_VERSION "1.0.0"

static GeosConfig g_cfg;
static struct MHD_Daemon *g_daemon = NULL;

/* ---------------- 响应工具 ---------------- */
static enum MHD_Result send_json(struct MHD_Connection *conn, int status,
                                 const char *json, int must_free)
{
    struct MHD_Response *resp = MHD_create_response_from_buffer(
        strlen(json), (void *)json,
        must_free ? MHD_RESPMEM_MUST_FREE : MHD_RESPMEM_PERSISTENT);
    if (!resp) {
        if (must_free) free((void *)json);
        return MHD_NO;
    }
    MHD_add_response_header(resp, "Content-Type", "application/json; charset=utf-8");
    MHD_add_response_header(resp, "Cache-Control", "no-store");
    enum MHD_Result ret = MHD_queue_response(conn, (unsigned int)status, resp);
    MHD_destroy_response(resp);
    return ret;
}

/* MHD_RESPMEM_PERSISTENT 会引用调用方缓冲直至异步发送完成，栈缓冲在 route
 * 返回后即失效（UB，表现为偶发乱码响应）——栈上小响应须复制到堆后再发送 */
static enum MHD_Result send_json_copy(struct MHD_Connection *conn, int status,
                                      const char *json)
{
    char *copy = json ? strdup(json) : NULL;
    if (!copy) return MHD_NO;
    return send_json(conn, status, copy, 1);
}

static enum MHD_Result send_error(struct MHD_Connection *conn, int status, const char *msg)
{
    char buf[256];
    snprintf(buf, sizeof(buf), "{\"error\":\"%s\"}", msg ? msg : "internal error");
    return send_json_copy(conn, status, buf);
}

/* ---------------- 请求体累积 ---------------- */
typedef struct { char *body; size_t len, cap; } ConnCtx;

static int body_append(ConnCtx *c, const char *data, size_t n)
{
    if (c->len + n + 1 > c->cap) {
        size_t nc = c->cap ? c->cap * 2 : 1024;
        while (nc < c->len + n + 1) nc *= 2;
        char *nb = realloc(c->body, nc);
        if (!nb) return -1;
        c->body = nb; c->cap = nc;
    }
    memcpy(c->body + c->len, data, n);
    c->len += n;
    c->body[c->len] = '\0';
    return 0;
}

/* ---------------- JSON 小工具 ---------------- */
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

/* {"ok":0,"op":"..","error":".."} 错误响应对象 */
static cJSON *jerr(const char *op, const char *msg)
{
    cJSON *o = cJSON_CreateObject();
    cJSON_AddNumberToObject(o, "ok", 0);
    if (op && *op) cJSON_AddStringToObject(o, "op", op);
    cJSON_AddStringToObject(o, "error", msg);
    return o;
}

/* 发送 cJSON 对象（内部打印后销毁，字符串交 MHD 释放） */
static enum MHD_Result send_cjson(struct MHD_Connection *conn, int status, cJSON *obj)
{
    char *s = cJSON_PrintUnformatted(obj);
    cJSON_Delete(obj);
    if (!s) return send_error(conn, 500, "out of memory");
    return send_json(conn, status, s, 1);
}

/* ---------------- 同步几何运算 ---------------- */
static int cap_style_of(const char *s)
{
    if (!strcmp(s, "flat"))   return CAP_FLAT;
    if (!strcmp(s, "square")) return CAP_SQUARE;
    return CAP_ROUND;
}

static int join_style_of(const char *s)
{
    if (!strcmp(s, "mitre") || !strcmp(s, "miter")) return JOIN_MITRE;
    if (!strcmp(s, "bevel")) return JOIN_BEVEL;
    return JOIN_ROUND;
}

/* 几何结果 → {"ok":1,"op":op,"result":"WKT"} */
static cJSON *geom_ok(const char *op, GeometryResult *r)
{
    if (r->error_code != 0)
        return jerr(op, r->error_msg);
    char *w = geometry_to_wkt(r->geom, DIM_2D, 8);
    cJSON *o = cJSON_CreateObject();
    cJSON_AddNumberToObject(o, "ok", 1);
    cJSON_AddStringToObject(o, "op", op);
    cJSON_AddStringToObject(o, "result", w ? w : "");
    if (w) geos_free(w);
    GEOSGeom_destroy(r->geom);
    return o;
}

/* 双几何谓词/量值运算的统一入口 */
static enum MHD_Result handle_geometry(struct MHD_Connection *conn, const char *body)
{
    cJSON *root = cJSON_Parse(body ? body : "");
    if (!root) return send_error(conn, 400, "JSON 解析失败");
    const char *op = jstr(root, "op");
    if (!*op) { cJSON_Delete(root); return send_error(conn, 400, "缺少 op"); }

    /* 抢计算锁：与慢任务互斥，超时快速失败 */
    if (geo_lock_trywait(g_cfg.geo_wait) != 0) {
        cJSON_Delete(root);
        return send_error(conn, 503, "compute busy, retry later");
    }

    int status = 200;
    cJSON *resp = NULL;
    GEOSGeometry *g1 = NULL, *g2 = NULL;
    const char *wkt1 = jstr(root, "wkt");
    const char *wkt2 = jstr(root, "wkt2");

    GeometryResult gr = geometry_from_wkt(wkt1, DIM_2D);
    if (gr.error_code != 0) {
        resp = jerr(op, "wkt 解析失败（或未提供）");
        status = 400;
        goto out;
    }
    g1 = gr.geom;

    if (!strcmp(op, "type")) {
        resp = cJSON_CreateObject();
        cJSON_AddNumberToObject(resp, "ok", 1);
        cJSON_AddStringToObject(resp, "op", op);
        cJSON_AddStringToObject(resp, "text", geometry_type_name(g1));
    } else if (!strcmp(op, "num_points")) {
        resp = cJSON_CreateObject();
        cJSON_AddNumberToObject(resp, "ok", 1);
        cJSON_AddNumberToObject(resp, "value", geometry_num_points(g1));
    } else if (!strcmp(op, "area")) {
        resp = cJSON_CreateObject();
        cJSON_AddNumberToObject(resp, "ok", 1);
        cJSON_AddNumberToObject(resp, "value", spatial_area_2d(g1));
    } else if (!strcmp(op, "length")) {
        resp = cJSON_CreateObject();
        cJSON_AddNumberToObject(resp, "ok", 1);
        cJSON_AddNumberToObject(resp, "value", spatial_length_2d(g1));
    } else if (!strcmp(op, "perimeter")) {
        resp = cJSON_CreateObject();
        cJSON_AddNumberToObject(resp, "ok", 1);
        cJSON_AddNumberToObject(resp, "value", spatial_perimeter_2d(g1));
    } else if (!strcmp(op, "buffer")) {
        GeometryResult r = spatial_buffer(g1, jnum(root, "distance", 1.0),
                                          (int)jnum(root, "quadsegs", 8),
                                          cap_style_of(jstr(root, "cap")),
                                          join_style_of(jstr(root, "join")),
                                          jnum(root, "mitre_limit", 5.0));
        resp = geom_ok(op, &r);
    } else if (!strcmp(op, "convex_hull")) {
        GeometryResult r = spatial_convex_hull(g1);
        resp = geom_ok(op, &r);
    } else if (!strcmp(op, "concave_hull")) {
        GeometryResult r = spatial_concave_hull(g1, jnum(root, "ratio", 0.3),
                                                (int)jnum(root, "allow_holes", 0));
        resp = geom_ok(op, &r);
    } else if (!strcmp(op, "envelope")) {
        GeometryResult r = spatial_envelope(g1);
        resp = geom_ok(op, &r);
    } else if (!strcmp(op, "centroid")) {
        GeometryResult r = spatial_centroid(g1);
        resp = geom_ok(op, &r);
    } else if (!strcmp(op, "simplify")) {
        GeometryResult r = spatial_simplify(g1, jnum(root, "tolerance", 0.01),
                                            (int)jnum(root, "preserve_topology", 1));
        resp = geom_ok(op, &r);
    } else if (!strcmp(op, "make_valid")) {
        GeometryResult r = geometry_make_valid(g1);
        resp = geom_ok(op, &r);
    } else if (!strcmp(op, "is_valid")) {
        int v = geometry_is_valid(g1);
        resp = cJSON_CreateObject();
        cJSON_AddNumberToObject(resp, "ok", 1);
        cJSON_AddBoolToObject(resp, "bool", v);
        if (!v) {
            char *reason = geometry_validity_reason(g1);
            if (reason) {
                cJSON_AddStringToObject(resp, "reason", reason);
                geos_free(reason);
            }
        }
    } else if (!strcmp(op, "is_simple") || !strcmp(op, "is_empty") ||
               !strcmp(op, "is_closed")) {
        int v = !strcmp(op, "is_simple") ? geometry_is_simple(g1)
              : !strcmp(op, "is_empty")  ? geometry_is_empty(g1)
                                         : geometry_is_closed(g1);
        resp = cJSON_CreateObject();
        cJSON_AddNumberToObject(resp, "ok", 1);
        cJSON_AddBoolToObject(resp, "bool", v);
    } else if (!strcmp(op, "intersection") || !strcmp(op, "union") ||
               !strcmp(op, "difference") || !strcmp(op, "sym_difference") ||
               !strcmp(op, "distance") ||
               !strcmp(op, "within") || !strcmp(op, "contains") ||
               !strcmp(op, "intersects") || !strcmp(op, "equals") ||
               !strcmp(op, "touches") || !strcmp(op, "crosses") ||
               !strcmp(op, "overlaps") || !strcmp(op, "disjoint") ||
               !strcmp(op, "covers") || !strcmp(op, "covered_by")) {
        GeometryResult g2r = geometry_from_wkt(wkt2, DIM_2D);
        if (g2r.error_code != 0) {
            resp = jerr(op, "wkt2 解析失败（或未提供）");
            status = 400;
            goto out;
        }
        g2 = g2r.geom;

        if (!strcmp(op, "distance")) {
            resp = cJSON_CreateObject();
            cJSON_AddNumberToObject(resp, "ok", 1);
            cJSON_AddNumberToObject(resp, "value", spatial_distance_2d(g1, g2));
        } else if (!strcmp(op, "intersection") || !strcmp(op, "union") ||
                   !strcmp(op, "difference") || !strcmp(op, "sym_difference")) {
            GeometryResult r = !strcmp(op, "intersection") ? spatial_intersection(g1, g2)
                             : !strcmp(op, "union")         ? spatial_union(g1, g2)
                             : !strcmp(op, "difference")    ? spatial_difference(g1, g2)
                                                            : spatial_sym_difference(g1, g2);
            resp = geom_ok(op, &r);
        } else {
            int v = !strcmp(op, "within")      ? spatial_within(g1, g2)
                  : !strcmp(op, "contains")    ? spatial_contains(g1, g2)
                  : !strcmp(op, "intersects")  ? spatial_intersects(g1, g2)
                  : !strcmp(op, "equals")      ? spatial_equals(g1, g2)
                  : !strcmp(op, "touches")     ? spatial_touches(g1, g2)
                  : !strcmp(op, "crosses")     ? spatial_crosses(g1, g2)
                  : !strcmp(op, "overlaps")    ? spatial_overlaps(g1, g2)
                  : !strcmp(op, "disjoint")    ? spatial_disjoint(g1, g2)
                  : !strcmp(op, "covers")      ? spatial_covers(g1, g2)
                                               : spatial_covered_by(g1, g2);
            resp = cJSON_CreateObject();
            cJSON_AddNumberToObject(resp, "ok", 1);
            cJSON_AddBoolToObject(resp, "bool", v);
        }
    } else {
        resp = jerr(op, "不支持的 op");
        status = 400;
    }

out:
    if (g2) GEOSGeom_destroy(g2);
    if (g1) GEOSGeom_destroy(g1);
    geo_lock_release();
    cJSON_Delete(root);
    if (!resp) { resp = jerr(op, "internal error"); status = 500; }
    return send_cjson(conn, status, resp);
}

/* ---------------- 异步任务接口 ---------------- */
static enum MHD_Result handle_submit(struct MHD_Connection *conn,
                                     const char *body, const char *type)
{
    cJSON *root = cJSON_Parse(body ? body : "");
    if (!root) return send_error(conn, 400, "JSON 解析失败");
    int bad = 0;
    if (!strcmp(type, "coverage")) {
        const cJSON *lon = cJSON_GetObjectItemCaseSensitive(root, "lon");
        const cJSON *lat = cJSON_GetObjectItemCaseSensitive(root, "lat");
        if (!cJSON_IsNumber(lon) || !cJSON_IsNumber(lat)) bad = 1;
    } else if (!strcmp(type, "dem_merge")) {
        const cJSON *gj = cJSON_GetObjectItemCaseSensitive(root, "geojson");
        if (!jstr(root, "dem_path")[0]) bad = 1;
        /* geojson 允许字符串（内联文本）或对象（内联 JSON），亦可走 geojson_path */
        if (!jstr(root, "geojson_path")[0] &&
            !(gj && (cJSON_IsString(gj) || cJSON_IsObject(gj) || cJSON_IsArray(gj))))
            bad = 1;
    } else {
        if (!jstr(root, "spatial_path")[0] || !jstr(root, "tiff_path")[0]) bad = 1;
    }
    cJSON_Delete(root);
    if (bad) {
        const char *why = !strcmp(type, "coverage")
                              ? "缺少 lon/lat 数值参数"
                              : !strcmp(type, "dem_merge")
                                    ? "缺少 dem_path 或 geojson/geojson_path"
                                    : "缺少 spatial_path/tiff_path";
        return send_error(conn, 400, why);
    }

    char id[64];
    if (task_submit(type, body ? body : "{}", id, sizeof(id)) != 0)
        return send_error(conn, 503, "task table full");

    cJSON *o = cJSON_CreateObject();
    cJSON_AddNumberToObject(o, "ok", 1);
    cJSON_AddStringToObject(o, "task_id", id);
    cJSON_AddStringToObject(o, "status", "pending");
    return send_cjson(conn, 200, o);
}

static enum MHD_Result handle_task_get(struct MHD_Connection *conn, const char *id)
{
    char *s = task_detail_json(id);
    if (!s) return send_error(conn, 404, "task not found");
    return send_json(conn, 200, s, 1);
}

static enum MHD_Result send_file(struct MHD_Connection *conn,
                                 const char *path, const char *name)
{
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode))
        return send_error(conn, 404, "file not found");
    int fd = open(path, O_RDONLY);
    if (fd < 0) return send_error(conn, 404, "file not found");
    /* MHD 拥有 fd 生命周期，发送完成后自行关闭 */
    struct MHD_Response *resp = MHD_create_response_from_fd((uint64_t)st.st_size, fd);
    if (!resp) { close(fd); return send_error(conn, 500, "response create failed"); }
    MHD_add_response_header(resp, "Content-Type", "application/octet-stream");
    char disp[512];
    snprintf(disp, sizeof(disp), "attachment; filename=\"%s\"", name);
    MHD_add_response_header(resp, "Content-Disposition", disp);
    enum MHD_Result ret = MHD_queue_response(conn, MHD_HTTP_OK, resp);
    MHD_destroy_response(resp);
    return ret;
}

static enum MHD_Result handle_task_file(struct MHD_Connection *conn,
                                        const char *id)
{
    const char *name = MHD_lookup_connection_value(conn, MHD_GET_ARGUMENT_KIND, "name");
    if (!name || !*name || strstr(name, "..") || name[0] == '/')
        return send_error(conn, 400, "bad file name");
    GeoTask t;
    if (task_snapshot(id, &t) != 0) return send_error(conn, 404, "task not found");
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", t.out_dir, name);
    return send_file(conn, path, name);
}

static enum MHD_Result handle_task_zip(struct MHD_Connection *conn, const char *id)
{
    GeoTask t;
    if (task_snapshot(id, &t) != 0) return send_error(conn, 404, "task not found");
    if (!t.zip_path[0]) return send_error(conn, 404, "zip not ready");
    char name[128];
    snprintf(name, sizeof(name), "%s.zip", id);
    return send_file(conn, t.zip_path, name);
}

/* ---------------- 主分发 ---------------- */
static enum MHD_Result route(struct MHD_Connection *conn, const char *url,
                             const char *method, const char *body)
{
    int is_get  = !strcmp(method, "GET") || !strcmp(method, "HEAD");
    int is_post = !strcmp(method, "POST");

    if (!strncmp(url, "/api/geos/", 10)) {
        if (is_get && !strcmp(url, "/api/geos/ping")) {
            char buf[256];
            snprintf(buf, sizeof(buf),
                     "{\"ok\":1,\"service\":\"geos_svr\",\"version\":\"%s\","
                     "\"workers\":%d}", GEOS_SVR_VERSION, g_cfg.workers);
            return send_json_copy(conn, 200, buf);
        }
        if (is_get && !strcmp(url, "/api/geos/tasks")) {
            char *s = task_list_json();
            if (!s) return send_error(conn, 500, "out of memory");
            return send_json(conn, 200, s, 1);
        }
        if (is_post && !strcmp(url, "/api/geos/coverage"))
            return handle_submit(conn, body, "coverage");
        if (is_post && !strcmp(url, "/api/geos/integrate"))
            return handle_submit(conn, body, "integrate");
        if (is_post && !strcmp(url, "/api/geos/dem_merge"))
            return handle_submit(conn, body, "dem_merge");
        if (is_post && !strcmp(url, "/api/geos/geometry"))
            return handle_geometry(conn, body);
        if (is_get && !strncmp(url, "/api/geos/task/", 15)) {
            const char *tid = url + 15;
            const char *slash = strchr(tid, '/');
            char id[64];
            size_t n = slash ? (size_t)(slash - tid) : strlen(tid);
            if (n >= sizeof(id)) n = sizeof(id) - 1;
            memcpy(id, tid, n);
            id[n] = '\0';
            if (!slash) return handle_task_get(conn, id);
            if (!strcmp(slash, "/zip")) return handle_task_zip(conn, id);
            if (!strncmp(slash, "/file", 5)) return handle_task_file(conn, id);
        }
        return send_error(conn, 404, "unknown api");
    }
    return send_error(conn, 404, "not found");
}

/* ---------------- MHD 回调 ---------------- */
static enum MHD_Result ahc(void *cls, struct MHD_Connection *conn,
                           const char *url, const char *method,
                           const char *version, const char *upload_data,
                           size_t *upload_data_size, void **con_cls)
{
    (void)cls; (void)version;
    if (!*con_cls) {
        ConnCtx *c = calloc(1, sizeof(ConnCtx));
        if (!c) return MHD_NO;
        *con_cls = c;
        return MHD_YES;
    }
    ConnCtx *c = *con_cls;

    if (*upload_data_size != 0) {
        if (body_append(c, upload_data, *upload_data_size) != 0) return MHD_NO;
        *upload_data_size = 0;
        return MHD_YES;
    }
    enum MHD_Result ret = route(conn, url, method, c->body);
    free(c->body);
    free(c);
    *con_cls = NULL;
    return ret;
}

int http_server_start(const GeosConfig *cfg)
{
    g_cfg = *cfg;
    g_daemon = MHD_start_daemon(
        MHD_USE_INTERNAL_POLLING_THREAD | MHD_USE_THREAD_PER_CONNECTION,
        (uint16_t)cfg->http_port, NULL, NULL, &ahc, NULL,
        MHD_OPTION_CONNECTION_LIMIT, (unsigned int)(cfg->conn_limit > 0 ? cfg->conn_limit : 64),
        MHD_OPTION_CONNECTION_TIMEOUT, (unsigned int)30,
        MHD_OPTION_END);
    if (!g_daemon) {
        fprintf(stderr, "[http] %d 端口启动失败\n", cfg->http_port);
        return -1;
    }
    printf("[http] REST 服务已启动: http://0.0.0.0:%d\n", cfg->http_port);
    return 0;
}

void http_server_stop(void)
{
    if (g_daemon) { MHD_stop_daemon(g_daemon); g_daemon = NULL; }
}
