# Security Policy

## 报告安全漏洞

如在 GeoServer 中发现安全漏洞（包括但不限于路径穿越、SQL 注入、反序列化、
DoS、敏感信息泄露等），请**不要**在 Issue 或公开 PR 中披露。

**请通过以下方式安全报告：**

- 邮件：xzc@example.com（请使用 PGP 加密，指纹后段 6B8C A5D2）
- 提交中请提供：漏洞描述、复现步骤、影响范围、建议修复方向

我们会在 72 小时内回复，并在完成修复后 7 天内发布安全公告（附 CVE 申请状态）。

## 已知风险与防护

| 风险 | 现状 | 缓解措施 |
|------|------|---------|
| etc/*.cfg 泄露 | .gitignore 忽略真实配置，提供 .example 模板 | 生产部署用环境变量注入敏感值 |
| SQLite 不可用 | 当前存储层依赖 PostgreSQL | 关闭 DB 连接时服务降级，返回 503 |
| GEOS 全局上下文竞态 | 全局互斥锁保护 | 详见 `g_geo_lock`（src/svr/tasks.c:49） |
| 上传文件路径穿越 | `/api/geos/task/<id>/file` 已做 `name` 检查 | 禁止 `..` 和绝对路径 |

## 合规

- MIT License，使用本项目 **不需要** 额外授权
- 第三方依赖许可证：GEOS (LGPL)、GDAL (MIT)、libmicrohttpd (LGPL)、cJSON (MIT)

## 更新

本文档版本 `v1.0`，最后更新 2026-11-26。
