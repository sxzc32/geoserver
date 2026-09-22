#!/bin/bash
# 测试 POST /api/geos/geometry（同步几何运算：量值/构造/谓词/双几何 + 负例）
set -u
cd "$(dirname "$0")" && source ./lib.sh

geo() { http POST /api/geos/geometry "$1"; }

echo "== 量值 =="
geo '{"op":"type","wkt":"POINT(1 2)"}'
check "type 返回 200" 200 "$CODE"
check "type=Point" "Point" "$(jsonget "['text']")"

geo '{"op":"num_points","wkt":"LINESTRING(0 0,1 1,2 2)"}'
check "num_points=3" 3 "$(jsonget "['value']")"

geo '{"op":"area","wkt":"POLYGON((0 0,4 0,4 4,0 4,0 0))"}'
check "area=16" 16 "$(jsonget "['value']")"

geo '{"op":"length","wkt":"LINESTRING(0 0,3 4)"}'
check "length=5" 5 "$(jsonget "['value']")"

geo '{"op":"perimeter","wkt":"POLYGON((0 0,4 0,4 4,0 4,0 0))"}'
check "perimeter=16" 16 "$(jsonget "['value']")"

geo '{"op":"perimeter","wkt":"POLYGON((0 0,6 0,6 6,0 6,0 0),(2 2,4 2,4 4,2 4,2 2))"}'
check "带内环 perimeter=24+8=32" 32 "$(jsonget "['value']")"

geo '{"op":"perimeter","wkt":"MULTIPOLYGON(((0 0,1 0,1 1,0 1,0 0)),((5 5,8 5,8 8,5 8,5 5)))"}'
check "multipolygon perimeter=4+12=16" 16 "$(jsonget "['value']")"

geo '{"op":"perimeter","wkt":"LINESTRING(0 0,3 4)"}'
check "线 perimeter=5" 5 "$(jsonget "['value']")"

echo "== 构造 =="
geo '{"op":"buffer","wkt":"POINT(0 0)","distance":1,"quadsegs":8}'
check "buffer 返回 200" 200 "$CODE"
check_contains "buffer 生成 POLYGON" "POLYGON"

geo '{"op":"buffer","wkt":"LINESTRING(0 0,10 0)","distance":2,"cap":"flat"}'
check_contains "buffer cap=flat 生成矩形" "POLYGON"

geo '{"op":"envelope","wkt":"LINESTRING(0 0,5 3)"}'
check_contains "envelope 生成 POLYGON" "POLYGON"

geo '{"op":"centroid","wkt":"POLYGON((0 0,10 0,10 10,0 10,0 0))"}'
check_contains "centroid 为 (5 5)" "5 5"

geo '{"op":"convex_hull","wkt":"MULTIPOINT((0 0),(4 0),(2 3),(2 1))"}'
check_contains "convex_hull 生成面" "POLYGON"

geo '{"op":"simplify","wkt":"LINESTRING(0 0,0.5 0.01,1 0,1.5 0.01,2 0)","tolerance":0.1}'
check "simplify 返回 200" 200 "$CODE"

geo '{"op":"make_valid","wkt":"POLYGON((0 0,2 2,2 0,0 2,0 0))"}'
check "make_valid 返回 200" 200 "$CODE"

echo "== 谓词 =="
geo '{"op":"intersects","wkt":"POLYGON((0 0,2 0,2 2,0 2,0 0))","wkt2":"POINT(1 1)"}'
check "intersects=true" True "$(jsonget '["bool"]')"

geo '{"op":"contains","wkt":"POLYGON((0 0,2 0,2 2,0 2,0 0))","wkt2":"POINT(5 5)"}'
check "contains=false" False "$(jsonget "['bool']")"

geo '{"op":"within","wkt":"POINT(1 1)","wkt2":"POLYGON((0 0,2 0,2 2,0 2,0 0))"}'
check "within=true" True "$(jsonget "['bool']")"

geo '{"op":"is_valid","wkt":"POLYGON((0 0,2 2,2 0,0 2,0 0))"}'
check "自交多边形 is_valid=false" False "$(jsonget "['bool']")"

echo "== 双几何 =="
geo '{"op":"distance","wkt":"POINT(0 0)","wkt2":"POINT(3 4)"}'
check "distance=5" 5 "$(jsonget "['value']")"

geo '{"op":"intersection","wkt":"POLYGON((0 0,2 0,2 2,0 2,0 0))","wkt2":"POLYGON((1 1,3 1,3 3,1 3,1 1))"}'
check_contains "intersection 为面" "POLYGON"

geo '{"op":"union","wkt":"POLYGON((0 0,1 0,1 1,0 1,0 0))","wkt2":"POLYGON((1 0,2 0,2 1,1 1,1 0))"}'
check "union 返回 200" 200 "$CODE"

geo '{"op":"difference","wkt":"POLYGON((0 0,2 0,2 2,0 2,0 0))","wkt2":"POLYGON((1 0,3 0,3 1,1 1,1 0))"}'
check "difference 返回 200" 200 "$CODE"

geo '{"op":"sym_difference","wkt":"POLYGON((0 0,1 0,1 1,0 1,0 0))","wkt2":"POLYGON((1 0,2 0,2 1,1 1,1 0))"}'
check "sym_difference 返回 200" 200 "$CODE"

echo "== 负例 =="
geo '{"op":"area","wkt":"NOT_A_WKT"}'
check "坏 WKT 返回 400" 400 "$CODE"

geo '{"wkt":"POINT(0 0)"}'
check "缺 op 返回 400" 400 "$CODE"

http POST /api/geos/geometry 'not-json'
check "坏 JSON 返回 400" 400 "$CODE"

geo '{"op":"no_such_op","wkt":"POINT(0 0)"}'
check "未知 op 返回 400" 400 "$CODE"

summary "$0"
