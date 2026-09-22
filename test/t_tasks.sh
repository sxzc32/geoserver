#!/bin/bash
# 测试任务查询接口：GET tasks / task/<id> / file / zip（含负例与防目录逃逸）
set -u
cd "$(dirname "$0")" && source ./lib.sh

echo "== 任务列表 =="
http GET /api/geos/tasks
check "tasks 返回 200" 200 "$CODE"
check "tasks 为数组" 1 "$(jsonget "['tasks'].__class__.__name__ == 'list' and 1 or 0")"

echo "== 负例 =="
http GET /api/geos/task/nonexistent-id
check "不存在任务返回 404" 404 "$CODE"

http GET "/api/geos/task/..%2Fetc%2F/file?name=svr.cfg"
check "路径逃逸被拒(400/404)" "$CODE" "$(echo "$CODE" | grep -E '^(400|404)$' >/dev/null && echo "$CODE" || echo NO)"

http GET "/api/geos/task/whatever/file?name=../../etc/svr.cfg"
check "file name 含 .. 被拒 400" 400 "$CODE"

http GET "/api/geos/task/whatever/zip"
check "无 zip 返回 404" 404 "$CODE"

summary "$0"
