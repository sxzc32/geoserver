#!/bin/bash
# 顺序运行全部 API 测试并汇总
# 用法：./run_all.sh [GEOS_URL]  默认 http://127.0.0.1:8690
cd "$(dirname "$0")"
export GEOS_URL="${1:-${GEOS_URL:-http://127.0.0.1:8690}}"
echo "目标服务: $GEOS_URL"
rc=0
for t in t_ping.sh t_geometry.sh t_tasks.sh t_integrate.sh t_dem_merge.sh t_coverage.sh; do
    echo
    echo "======= $t ======="
    bash "$t" || rc=1
done
echo
[ $rc -eq 0 ] && echo "全部通过" || echo "存在失败用例"
exit $rc
