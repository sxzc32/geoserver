# Changelog

本文件记录 GeoServer 的重要变更，遵循 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/) 规范，
版本号遵循 [语义化版本](https://semver.org/lang/zh-CN/)。

---

## [Unreleased]

### Added

- 无

### Changed

- 无

### Fixed

- 无

### Removed

- 无

---

## [1.0.0] - 2026-11-26

### Added

- 初始开源版本（内部已稳定运行数月）
- **几何运算**：50+ op，覆盖一元/二元、谓词/量值、分析/处理/仿射/转换
- **信号覆盖模拟**：LOS 射线 + Okumura-Hata / COST-231 + DEM 绕射
- **DEM 高程融合**：矢量多边形区域替换/抬升高程
- **矢量-TIFF 整合**：Shapefile/KML/GeoJSON × TIFF 栅格填充融合
- **空间对象 CRUD**：bbox 粗筛 + GEOS 精查 + 11 种关系谓词
- **异步任务引擎**：环形任务表 + worker 线程池 + DB/Redis/MQTT 三通道状态广播
- 完整 API 文档（doc/API_REFERENCE.md）
- 架构设计文档（doc/SERVICE_ARCHITECTURE.md）
- 算法深度分析文档（doc/ALGORITHM_ANALYSIS.md）
- CUnit 风格测试（test/）
- PostgreSQL 建表 SQL（sql/geos_tables.sql）

### Security

- etc/*.cfg 加入 .gitignore，新增 etc/*.cfg.example 模板
- 源代码添加 SPDX-License-Identifier: MIT 版权头
- 新增 LICENSE (MIT)、CONTRIBUTING.md、SECURITY.md、AUTHORS.md
