#!/bin/bash
# 顺序运行全部 C 版 API 测试并汇总（先 make 编译）
# 用法：./run_all.sh [GEOS_URL]  默认 http://127.0.0.1:8690
cd "$(dirname "$0")"
export GEOS_URL="${1:-${GEOS_URL:-http://127.0.0.1:8690}}"
echo "目标服务: $GEOS_URL"
make >/dev/null || { echo "编译失败"; exit 2; }
rc=0
for t in t_unit_geosfun t_ping t_geometry t_features t_tasks t_integrate t_dem_merge t_coverage; do
    echo
    echo "======= $t ======="
    bin/$t || rc=1
done
echo
[ $rc -eq 0 ] && echo "全部通过" || echo "存在失败用例"
exit $rc
