/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (c) 2026 sxzc (xzc@example.com)
 */

-- geos_svr 建表 SQL（schema: public）
--
-- 与 src/svr/db.c 中 SCHEMA_SQL / FEATURES_SCHEMA_SQL 保持一致：
-- 服务启动与断线重连时会以 CREATE TABLE IF NOT EXISTS 自动建表（未限定 schema，
-- 依赖 libpq 默认 search_path = "$user", public 命中 public）；
-- 本文件供手工初始化 / 存档审计使用。
--
-- 权限说明：库 geosserver 的 owner 为 app；PG15 起 public schema 默认收回
-- PUBLIC 的 CREATE，业务账号 dbapp 需由 owner 执行：
--   GRANT CREATE ON SCHEMA public TO dbapp;

CREATE TABLE IF NOT EXISTS public.geos_tasks (
  task_id VARCHAR(64) PRIMARY KEY,
  task_type VARCHAR(32) NOT NULL DEFAULT '',
  status VARCHAR(16) NOT NULL DEFAULT 'pending',
  result TEXT NOT NULL DEFAULT '',
  output_dir VARCHAR(512) NOT NULL DEFAULT '',
  zip_path VARCHAR(512) NOT NULL DEFAULT '',
  elapsed_ms DOUBLE PRECISION NOT NULL DEFAULT 0,
  created_at TIMESTAMPTZ NOT NULL DEFAULT now(),
  finished_at TIMESTAMPTZ
);

CREATE TABLE IF NOT EXISTS public.geos_features (
  id BIGSERIAL PRIMARY KEY,
  name VARCHAR(128) NOT NULL DEFAULT '',
  fclass VARCHAR(32) NOT NULL DEFAULT '',
  wkt TEXT NOT NULL,
  minx DOUBLE PRECISION NOT NULL DEFAULT 0,
  miny DOUBLE PRECISION NOT NULL DEFAULT 0,
  maxx DOUBLE PRECISION NOT NULL DEFAULT 0,
  maxy DOUBLE PRECISION NOT NULL DEFAULT 0,
  properties JSONB,
  created_at TIMESTAMPTZ NOT NULL DEFAULT now(),
  updated_at TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE INDEX IF NOT EXISTS geos_features_bbox_idx
  ON public.geos_features (minx, miny, maxx, maxy);
CREATE INDEX IF NOT EXISTS geos_features_fclass_idx
  ON public.geos_features (fclass);
