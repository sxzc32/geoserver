# Contributing to GeoServer

欢迎贡献！以下是参与方式和代码规范。

## 开发环境准备

```bash
# Debian/Ubuntu
sudo apt install -y build-essential libgeos-dev libgdal-dev \
  libmicrohttpd-dev libcjson-dev libpq-dev libhiredis-dev libmosquitto-dev

# 编译测试
cd src && make -j$(nproc) && make test
```

## 提交流程

1. **Fork** 本仓库
2. **创建分支**：`git checkout -b feat/xxx` 或 `git checkout -b fix/xxx`
3. **编写代码**：遵循下方规范
4. **本地测试**：`cd test && make && bash run_all.sh` 全部通过
5. **提交**：`git commit -m "feat/fix: 简洁描述"`
6. **推送**：`git push origin feat/xxx`
7. **创建 Pull Request** 到 `master`

## 代码规范

### C/C++

- **C11 / C++11** 标准编译（`-std=c11` / `-std=c++11`）
- 缩进 **4 空格**，不用 Tab
- 大括号 **K&R 风格**，`if (...) {` 左大括号同行
- 函数命名：`snake_case`，全局变量加 `g_` 前缀
- 所有新文件顶部加版权头：

```c
/*
 * SPDX-License-Identifier: MIT
 *
 * 文件说明（1-2 行）
 */
```

### 并发安全

- **GEOS/GDAL 调用必须在 `g_geo_lock` 保护下进行**（见 `src/svr/tasks.c`）
- 新增慢任务类型：在 `tasks.c` 里注册 `run_xxx` 并在 `execute()` 分发表加入
- 同步几何运算走 `geo_lock_trywait(timeout)`，**不要** 用 `pthread_mutex_lock` 死等

### 测试

- 每个新功能在 `test/` 目录下添加对应 `t_xxx.c` 测试
- 修改几何库 `geosfun.c` 必须运行 `t_unit_geosfun`
- 所有测试脚本无参数直接运行时 **必须返回 0**

### Commit Message

```
feat: 新增 xxx 功能
fix: 修复 xxx 问题（关闭 #123）
docs: 更新 xxx 文档
refactor: 重构 xxx，无功能变化
perf: xxx 场景提速 10×
chore: 构建/配置调整
```

## Pull Request 要求

- 单 PR 改动量 ≤ 500 行，大功能拆分为多个小 PR
- 附测试代码（bug 修复附复现场景）
- 附 API 变更说明（如有）
- `make clean && make all` 无 warning（新 warning 需说明）

## 禁止事项

- 不要提交 `etc/*.cfg` 中的真实账号密码（用 `etc/*.cfg.example` 替代）
- 不要提交 `bin/` 下编译产物（已 `.gitignore`）
- 不要在代码中硬编码内网 IP / 端口
- 不要删除现有 `.gitignore` 规则
