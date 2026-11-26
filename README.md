# GeoServer

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](./LICENSE)
[![C](https://img.shields.io/badge/language-C-blue.svg)](https://en.wikipedia.org/wiki/C_(programming_language))
[![GEOS](https://img.shields.io/badge/GEOS-3.x-2ea44f.svg)](https://libgeos.org/)
[![GDAL](https://img.shields.io/badge/GDAL-3.x-4dabf7.svg)](https://gdal.org/)

> C 实现的零重型依赖空间服务，提供 REST API 风格的几何运算、信号覆盖模拟、
> DEM 高程融合、矢量-TIFF 空间数据整合与空间对象 CRUD。依赖 GEOS + GDAL +
> libmicrohttpd，PostgreSQL/Redis/MQTT 可选接入。

---

## 功能一览

| 模块 | 说明 |
|------|------|
| 几何运算 | 50+ op：buffer/convex_hull/simplify/intersection/union/relate/Hausdorff/Frechet/affine transform/Voronoi/Delaunay ... |
| 信号覆盖模拟 | LOS 射线 + Okumura-Hata / COST-231 路径损耗 + DEM 地形绕射 → 输出 Shapefile |
| DEM 高程融合 | 矢量多边形区域内替换/抬升高程 → 输出 GeoTIFF |
| 矢量-TIFF 整合 | Shapefile/KML/GeoJSON 与 TIFF 栅格按几何关系融合填充 → 输出 GeoTIFF |
| 空间对象 CRUD | PostgreSQL 持久化，bbox 粗筛 + GEOS 精查，11 种空间关系谓词查询 |
| 异步任务引擎 | Worker 线程池 + 环形任务表 + 任务队列，DB/Redis/MQTT 三通道状态广播 |

## 目录结构

```
geoserver/
├── src/              # C/C++ 源码
│   ├── svr/          # HTTP 服务 + 任务引擎（main/http_api/tasks/db/redis/mqtt）
│   ├── geosfun.c     # GEOS 几何运算库（50+ op）
│   ├── signal_coverage.cpp     # 信号覆盖模拟
│   ├── spatial_tiff_integration.cpp  # 矢量-TIFF 融合
│   ├── dem_merge.c   # DEM 高程融合
│   └── makefile
├── inc/              # 头文件
├── etc/              # 运行时配置（db/mqtt/redis/svr）
├── sql/              # PostgreSQL 建表 SQL
├── doc/              # 设计与 API 文档
├── test/             # CUnit 风格测试
├── bin/              # 编译产物 + 启停脚本
├── lib/              # 动态库（libgeosfun.so）
└── build/            # 构建中间产物
```

## 快速开始

### 依赖

| 库 | 作用 | Debian/Ubuntu | 源码 |
|----|------|--------------|------|
| GEOS ≥ 3.11 | 几何运算核心 | `libgeos-dev` | [libgeos.org](https://libgeos.org/) |
| GDAL ≥ 3.0 | 栅格/矢量 I/O | `libgdal-dev` | [gdal.org](https://gdal.org/) |
| libmicrohttpd ≥ 0.9 | HTTP 服务 | `libmicrohttpd-dev` | [gnu.org/software/libmicrohttpd](https://www.gnu.org/software/libmicrohttpd/) |
| cJSON | JSON 解析 | `libcjson-dev` | [github.com/DaveGamble/cJSON](https://github.com/DaveGamble/cJSON) |
| PostgreSQL ≥ 12 | 空间对象存储 | `libpq-dev` | [postgresql.org](https://www.postgresql.org/) |
| hiredis | Redis 客户端 | `libhiredis-dev` | [github.com/redis/hiredis](https://github.com/redis/hiredis) |
| libmosquitto | MQTT 客户端 | `libmosquitto-dev` | [mosquitto.org](https://mosquitto.org/) |

### 编译

```bash
# 准备
mkdir -p build bin lib run logs output
cd src && make all -j$(nproc)
```

产物：
- `bin/geos_svr`         主程序
- `lib/libgeosfun.so`    动态库
- `lib/libgeosfun.a`     静态库

### 配置

```bash
cp etc/svr.cfg.example   etc/svr.cfg
cp etc/db.cfg.example    etc/db.cfg
cp etc/redis.cfg.example etc/redis.cfg   # 可选
cp etc/mqtt.cfg.example  etc/mqtt.cfg    # 可选
# 按需修改地址、端口、账号密码
```

PostgreSQL 初始化：

```bash
# 1. 建库
createdb geosserver

# 2. 导入 schema（服务也会自启动时 CREATE TABLE IF NOT EXISTS 自动建）
psql -d geosserver -f sql/geos_tables.sql

# 3. 业务账号授权（PG15+ 需额外授权 public schema CREATE）
psql -d geosserver -c "GRANT CREATE ON SCHEMA public TO dbapp;"
```

### 启动

```bash
bash bin/start.sh   # 后台启动，监听 http://0.0.0.0:8690
bash bin/stop.sh    # 停止

# 或直接运行
export LD_LIBRARY_PATH="$(pwd)/lib:/home/app/packet/source/gitee/zcgeos/lib:/usr/local/mosquitto/lib:/usr/local/geos/lib64"
bin/geos_svr -c etc
```

### 测试

```bash
# 单元测试（需要服务在跑）
cd test && make && bash run_all.sh

# 或直接 curl
curl http://127.0.0.1:8690/api/geos/ping
curl -X POST http://127.0.0.1:8690/api/geos/geometry \
  -d '{"op":"buffer","wkt":"POLYGON((0 0,10 0,10 10,0 10,0 0))","distance":1.5}'
```

## API 速览

```
GET    /api/geos/ping                     健康检查
POST   /api/geos/geometry                 同步几何运算（op + wkt + wkt2）
POST   /api/geos/coverage                 信号覆盖模拟（异步任务）
POST   /api/geos/integrate                矢量-TIFF 融合（异步任务）
POST   /api/geos/dem_merge                DEM 高程融合（异步任务）
GET    /api/geos/features                 空间对象列表（bbox/fclass/q 过滤）
POST   /api/geos/features                 创建空间对象
POST   /api/geos/features/query           空间关系查询（bbox 粗筛 + GEOS 精查）
GET    /api/geos/features/<id>            对象详情
PUT    /api/geos/features/<id>            更新对象
DELETE /api/geos/features/<id>            删除对象
GET    /api/geos/tasks                    最近任务列表
GET    /api/geos/task/<id>                任务详情
GET    /api/geos/task/<id>/file?name=     产物下载
GET    /api/geos/task/<id>/zip            产物 zip 下载
```

完整几何运算 op 列表与示例见 [doc/API_REFERENCE.md](./doc/API_REFERENCE.md)。

## 并发模型

libgeosfun 基于 GEOS 全局上下文（非线程安全），服务采用「每请求一线程 + 全局计算锁」设计：

- **HTTP 层**：libmicrohttpd `MHD_USE_THREAD_PER_CONNECTION`，并发接收请求
- **计算层**：全局互斥锁 `g_geo_lock` 串行化所有 GEOS/GDAL 调用
- **慢任务**：异步提交后由 worker 线程池执行，执行期间持锁
- **同步几何运算**：`geo_lock_trywait(timeout)` 抢锁，超时返回 503

这样做简化了实现代价，但锁粒度粗、worker 利用率低。详细瓶颈分析与优化建议见 [doc/ALGORITHM_ANALYSIS.md](./doc/ALGORITHM_ANALYSIS.md)。

## 文档

| 文档 | 内容 |
|------|------|
| [SERVICE_ARCHITECTURE.md](./doc/SERVICE_ARCHITECTURE.md) | 架构设计、并发模型、模块交互 |
| [API_REFERENCE.md](./doc/API_REFERENCE.md) | 完整 API 端点 + 请求响应示例 |
| [ALGORITHM_ANALYSIS.md](./doc/ALGORITHM_ANALYSIS.md) | 算法瓶颈深度分析 + 优化建议 |

## 贡献

见 [CONTRIBUTING.md](./CONTRIBUTING.md)。

## 安全

见 [SECURITY.md](./SECURITY.md)。

## 变更日志

见 [CHANGELOG.md](./CHANGELOG.md)。

## 作者

见 [AUTHORS.md](./AUTHORS.md)。

## License

[MIT](./LICENSE) © sxzc
