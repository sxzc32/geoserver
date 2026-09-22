#!/bin/bash
# 测试 POST /api/geos/coverage（异步覆盖计算全流程：提交→轮询→产物）
set -u
cd "$(dirname "$0")" && source ./lib.sh

echo "== 负例 =="
http POST /api/geos/coverage '{}'
check "缺 lon/lat 返回 400" 400 "$CODE"

http POST /api/geos/coverage '{"lon":116.3}'
check "缺 lat 返回 400" 400 "$CODE"

echo "== 正例（小半径快速任务） =="
http POST /api/geos/coverage '{"lon":116.3,"lat":39.9,"altitude":100,"frequency":3500,"power":40,"antenna_gain":0,"elevation_angle":5,"min_elevation":1,"model":0,"max_distance":1000,"step_distance":200}'
check "coverage 提交返回 200" 200 "$CODE"
TID=$(jsonget "['task_id']")
check "返回 task_id" 1 "$([ -n "$TID" ] && echo 1 || echo 0)"

if [ -n "$TID" ]; then
    poll_task "$TID" 120
    ST=$(jsonget "['status']")
    check "coverage 任务完成(done)" done "$ST"
    if [ "$ST" = done ]; then
        check "输出目录存在" 1 "$(jsonget "['output_dir']" | grep -q . && echo 1 || echo 0)"
        http GET "/api/geos/task/$TID/file?name=coverage.shp"
        check "下载 coverage.shp" 200 "$CODE"
        http GET "/api/geos/task/$TID/zip"
        check "下载任务 zip" 200 "$CODE"
        check "zip 非空" 1 "$([ "${#RESP}" -gt 100 ] && echo 1 || echo 0)"
    else
        echo "  任务未完成，跳过产物检查: $(echo "$RESP" | head -c 200)"
    fi
fi

summary "$0"
