#!/bin/bash
# 测试 GET /api/geos/ping
set -u
cd "$(dirname "$0")" && source ./lib.sh

echo "== ping =="
http GET /api/geos/ping
check "ping 返回 200" 200 "$CODE"
check "ok=1" 1 "$(jsonget "['ok']")"
check_contains "service 字段" '"service":"geos_svr"'

summary "$0"
