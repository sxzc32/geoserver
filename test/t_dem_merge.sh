#!/bin/bash
# 测试 POST /api/geos/dem_merge（DEM 高程融合任务）
set -u
cd "$(dirname "$0")" && source ./lib.sh

echo "== 负例 =="
http POST /api/geos/dem_merge '{}'
check "缺 dem_path 返回 400" 400 "$CODE"

http POST /api/geos/dem_merge '{"dem_path":"/tmp/no_such.tif"}'
check "缺 geojson 返回 400" 400 "$CODE"

echo "== 正例（依赖 data/dem 下 DEM 文件） =="
ROOT=$(cd .. && pwd)
DEM=$(ls "$ROOT"/data/dem/*.tif 2>/dev/null | head -1)
GEO='{"type":"Polygon","coordinates":[[[116.02,39.92],[116.05,39.92],[116.05,39.95],[116.02,39.95],[116.02,39.92]]]}'
if [ -n "$DEM" ]; then
    # 形式一：geojson 内联 JSON 对象（替换模式）——外壳由 python 构造保证引号合法
    PAYLOAD=$(python3 -c "import json,sys;print(json.dumps({'dem_path':sys.argv[1],'geojson':json.loads(sys.argv[2]),'height':500,'mode':0}))" "$DEM" "$GEO")
    http POST /api/geos/dem_merge "$PAYLOAD"
    check "对象形式提交返回 200" 200 "$CODE"
    TID=$(jsonget "['task_id']")
    [ -n "$TID" ] && poll_task "$TID" 120
    check "对象形式任务完成(done)" done "$(jsonget "['status']")"
    check_contains "统计消息" "像素"
    http GET "/api/geos/task/$TID/file?name=dem_merged.tif"
    check "下载融合产物 dem_merged.tif" 200 "$CODE"

    # 形式二：geojson 字符串（抬升模式）——内层引号由 json.dumps 自动转义
    PAYLOAD=$(python3 -c "import json,sys;print(json.dumps({'dem_path':sys.argv[1],'geojson':sys.argv[2],'height':50,'mode':1}))" "$DEM" "$GEO")
    http POST /api/geos/dem_merge "$PAYLOAD"
    check "字符串形式提交 200" 200 "$CODE"
    TID2=$(jsonget "['task_id']")
    [ -n "$TID2" ] && poll_task "$TID2" 120
    check "字符串形式任务完成" done "$(jsonget "['status']")"
else
    skip "无 DEM 文件，跳过正例"
fi

summary "$0"
