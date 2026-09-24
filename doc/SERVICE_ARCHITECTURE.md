# geoserver 服务化架构改造说明

> 现状：geoserver 是纯函数库（libgeosfun.so），无网络、无常驻进程、无并发管理。本文给出以服务形式对外提供能力的架构改造方案。

## 一、现状分析

| 维度 | 现状 | 服务化差距 |
|---|---|---|
| 形态 | C/C++ 函数库，调用方链接使用 | 需要常驻进程 + 进程间接口 |
| 并发 | signal_coverage 用 OpenMP 并行（单进程内多线程）；geosfun 多数接口依赖 `geos_init()` 全局 GEOS 上下文，非线程安全 | 多请求并发需每请求/每线程 GEOS 上下文隔离 |
| 任务模型 | 同步阻塞，DEM 覆盖计算单次可达秒~分钟级 | 长任务需异步化，避免 HTTP 超时 |
| 资源 | 输入 DEM/OBJ 文件路径，输出 Shapefile/zip 到目录 | 需要文件上传、产物管理与生命周期 |
| 依赖 | GEOS、GDAL、OpenMP（运行时已安装于 /usr/local/geos、系统路径） | 部署环境固化，适合容器化 |

## 二、服务形态选型

| 方案 | 优点 | 缺点 | 结论 |
|---|---|---|---|
| HTTP REST（FastAPI 网关 + C 库） | 与项目内 dtapp/tools 架构一致（Python 网关 + ctypes 调 .so）；开发快；前端/脚本接入容易 | Python 层有 GIL，重计算在 C 层不受影响 | **推荐（阶段一）** |
| C 常驻服务（libmicrohttpd，参照 mifusvr） | 纯 C、无 Python 依赖 | HTTP/JSON 开发效率低，扩展接口费工 | 备选 |
| gRPC | 强类型、多语言 | 生态门槛高，内网前端接入不便 | 不推荐现阶段 |
| 消息队列（MQTT 任务下发） | 项目已有 MQTT broker（192.168.12.254:1883） | 仅适合异步通知，不擅长传大文件回执 | 作为阶段二异步通知通道 |

**结论**：采用与 dtapp/tools 相同的 **FastAPI 单进程网关 + 动态库** 模式，REST 对外，MQTT 可选做状态推送。

## 三、目标架构

```
┌────────────────────────────────────────────────────┐
│  接入层  FastAPI (uvicorn)  端口建议 8690            │
│  /api/geos/*   鉴权(可选) / 参数校验 / 任务编排       │
└──────────────┬─────────────────────────────────────┘
               │ ctypes / cffi 调用 libgeosfun.so
┌──────────────▼─────────────────────────────────────┐
│  计算层（worker 进程池, 每进程单线程串行或 OpenMP）    │
│  geosfun 几何计算（快, 同步接口直接返回）             │
│  signal_coverage / tiff 整合（慢, 异步任务）          │
└──────────────┬─────────────────────────────────────┘
┌──────────────▼─────────────────────────────────────┐
│  存储层                                             │
│  上传区 data/upload/   产物区 data/output/           │
│  任务表（SQLite/Redis）  MQTT 192.168.12.254:1883    │
└─────────────────────────────────────────────────────┘
```

分层要点：

1. **快慢分离**：几何关系判断/量算/变换（毫秒级）走同步接口；覆盖计算、DEM 加载、TIFF 整合（秒~分钟级）走异步任务接口。
2. **worker 隔离**：Python 网关不直接调 C 库的重计算入口，交给 `multiprocessing`/`ProcessPoolExecutor` 进程池，每个 worker 进程内部 `geos_init()` 一次，进程内串行处理，天然规避 GEOS 全局上下文线程安全问题。
3. **OpenMP 控制**：单任务并行由 `-fopenmp` 内部线程承担；进程池并发 × OpenMP 线程数需限制（`OMP_NUM_THREADS` 环境变量按 worker 数均分），防止 CPU 过载。

## 四、线程安全改造（库侧必须项）

| 问题 | 改造 |
|---|---|
| geosfun 非 `_r` 接口依赖全局 GEOS 上下文 | 增加每线程上下文封装：库内提供 `geos_context_acquire()/release()`（内部 `GEOS_context_create_r`），或约定"worker 进程隔离"规避（阶段一推荐，零代码改动） |
| signal_coverage 无锁全局状态 | 确认模块内无 static 可写缓冲（现状检查为局部结构，安全）；GDAL 读写加 `GDALAllRegister` 幂等与 `GDALDestroyDriverManager` 时机控制 |
| 输出文件冲突 | 任务级独立输出子目录（`data/output/<task_id>/`），完成后打包 zip |

## 五、REST 接口设计（示例）

| 方法 | 路径 | 说明 | 模式 |
|---|---|---|---|
| POST | /api/geos/coverage | 上传 DEM + 信号源参数，创建覆盖计算任务 | 异步 |
| GET | /api/geos/tasks/{task_id} | 查询任务状态/进度/结果下载地址 | 同步 |
| POST | /api/geos/integrate | 矢量数据与 TIFF 自动整合（auto_integrate） | 异步 |
| POST | /api/geos/geometry/{op} | 通用几何运算：buffer/intersection/union/distance/within 等 | 同步 |
| POST | /api/geos/dem/elevation | 单点高程查询 | 同步 |
| GET | /api/geos/output/{task_id}/result.zip | 覆盖结果/整合成果下载 | 同步 |

异步任务回执：`{task_id, status: pending|running|done|failed, progress, output_path, error}`，可选用 MQTT 主题 `geos/task/#` 推送状态变更（复用现有 broker，参照 tools 项目主题规范）。

## 六、部署与运维

| 项 | 建议 |
|---|---|
| 端口 | 8690（沿用内网规划：tools=8688、dtapp=8689 之后） |
| 进程管理 | sbin/start.sh + pidfile run/geoserver.pid + logs/（与 tools/dtapp 一致） |
| 目录 | data/upload（上传，保留 7 天清理）、data/output（产物，随任务清理）、etc/server.cfg（端口/路径/MQTT 配置） |
| 容器化 | 基于 GDAL/GEOS 基础镜像（ghcr.io/osgeo/gdal），构建产物仅 libgeosfun.so + 网关代码，避免环境漂移 |
| 监控 | 任务队列深度、单任务耗时、失败率；耗时任务打点（signal_coverage 已有 get_time_ms 可复用） |

## 七、实施路线

| 阶段 | 内容 | 产出 |
|---|---|---|
| 阶段一（最小可用） | FastAPI 网关 + ctypes 绑定：coverage（异步）、integrate（异步）、geometry/{op}（同步）、任务查询；进程池 worker | 可部署的单机服务，替代手工跑 sig_deploy |
| 阶段二 | MQTT 状态推送、产物生命周期清理、任务持久化（SQLite）、参数模板（信号源预设） | 生产可运维 |
| 阶段三 | 库侧线程安全接口（`_r` 系列）+ 多 worker 水平扩展、Docker 化分发 | 多用户并发规模服务 |

## 八、工作量评估

| 部分 | 内容 | 规模 |
|---|---|---|
| 网关 | FastAPI 骨架 + 配置 + 启停脚本（复制 dtapp 模式） | 小 |
| ctypes 绑定 | 三个头文件中服务化所需子集（覆盖计算 ~15 函数、整合 ~5 函数、常用几何 ~20 函数）的结构体映射与包装 | 中 |
| 异步任务 | 任务表 + 进程池 + 状态查询/推送 | 中 |
| 测试 | 用 bj30.tif 等既有 DEM 回归 sig_deploy 流程，比对 Shapefile 输出一致性 | 小 |
