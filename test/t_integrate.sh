#!/bin/bash
# 测试 POST /api/geos/integrate（数据融合任务）：负例必测，正例依赖现成文件
set -u
cd "$(dirname "$0")" && source ./lib.sh

echo "== 负例 =="
http POST /api/geos/integrate '{}'
check "缺参返回 400" 400 "$CODE"

http POST /api/geos/integrate '{"spatial_path":"/tmp/no_such.xyz"}'
check "缺 tiff_path 返回 400" 400 "$CODE"

echo "== 正例（依赖现成文件） =="
ROOT=$(cd .. && pwd)
SP=$(ls "$ROOT"/data/spatial/*.* 2>/dev/null | head -1)
TF=$(ls "$ROOT"/data/*.tif "$ROOT"/data/dem/*.tif 2>/dev/null | head -1)
if [ -n "$SP" ] && [ -n "$TF" ]; then
    http POST /api/geos/integrate "{\"spatial_path\":\"$SP\",\"tiff_path\":\"$TF\"}"
    check "integrate 提交返回 200" 200 "$CODE"
    TID=$(jsonget "['task_id']")
    [ -n "$TID" ] && poll_task "$TID" 120
    check "integrate 任务完成" done "$(jsonget "['status']")"
else
    skip "无现成 spatial/tiff 文件，跳过正例"
fi

summary "$0"
