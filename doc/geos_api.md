# geos_svr 空间计算 API 参考

geos_svr 的地理空间功能接口文档，覆盖 `/api/geos/geometry`（58 个算子）与
`/api/geos/features*`（空间对象 CRUD 与关系查询）。

- 服务地址：`http://<host>:8690`（geosview 前端经 `:8691` 反代访问）
- 源码：`src/svr/http_api.c`（HTTP 层）、`src/geosfun.c`（GEOS 封装层）
- 测试：`test/run_all.sh`（API 回归 8 套件）、`test/t_unit_geosfun.c`（libgeosfun 函数级单测）

## 端点总览

| 方法 | 路径 | 说明 |
|---|---|---|
| POST | `/api/geos/geometry` | 同步几何算子（58 个 op，单入口分发） |
| POST | `/api/geos/features` | 新建空间对象 |
| GET | `/api/geos/features` | 列表/过滤/分页 |
| GET | `/api/geos/features/<id>` | 单个对象 |
| PUT | `/api/geos/features/<id>` | 更新（wkt 必填，其余全量覆盖） |
| DELETE | `/api/geos/features/<id>` | 删除 |
| POST | `/api/geos/features/query` | 空间关系查询（bbox 粗筛 + GEOS 精查） |

## 通用约定

### 请求

- `Content-Type: application/json`（GET 用 query string）。
- WKT 字段一律为字符串，支持 `POINT/LINESTRING/POLYGON/MULTIPOINT/MULTILINESTRING/
  MULTIPOLYGON/GEOMETRYCOLLECTION` 及 `Z` 维度（如 `POINT Z (1 2 3)`）。
- 仿射/距离类数值参数缺省有合理默认值，可省略。

### 响应

按 op 返回类型分四类：

| 返回类别 | 字段 | 适用 op |
|---|---|---|
| 几何构造 | `ok, op, result`(WKT 字符串) | buffer、convex_hull、intersection、translate 等 |
| 数值量算 | `ok, value`(浮点) | area、length、distance、distance_3d、hausdorff 等 |
| 布尔谓词 | `ok, bool` | intersects、contains、is_valid 等 |
| 最近点对 | `ok, distance, nearest{x1,y1,x2,y2[,z1,z2]}` | distance_nearest(_3d) |

特殊字段：`relate` 返回 `text`（9 字符 DE-9IM 矩阵）；`to_wkb` 返回 `result`
（大写 hex 字符串），`from_wkb` 用 `wkb_hex` 字段接收。

### 错误码

| 码 | 含义 |
|---|---|
| 400 | JSON 解析失败 / 缺参 / WKT 非法 / 未知 op |
| 404 | feature 不存在 |
| 500 | GEOS 计算失败 |
| 503 | 计算忙（`compute busy, retry later`）或存储不可用（数据库连接失败） |

---

## POST /api/geos/geometry

请求体：`{"op": "<算子名>", "wkt": "<WKT>", ...参数}`。
双几何算子另加 `"wkt2"`；`from_wkb` 用 `"wkb_hex"` 代替 `wkt`。

### 类型与量值

| op | 参数 | 返回 |
|---|---|---|
| `type` | — | `text`=几何类型名（Point/LineString/Polygon…） |
| `num_points` | — | value |
| `area` | — | value |
| `length` | — | value（线长度） |
| `perimeter` | — | value（面周长 = 外环 + 内环；线返回其长度） |
| `length_3d` | — | value（按顶点 Z 折算的真 3D 长度；面类型返回 -1） |
| `distance` | wkt2 | value（2D 最小距离） |

### 构造变换

| op | 参数（默认值） | 说明 |
|---|---|---|
| `buffer` | `distance`=1.0, `quadsegs`=8, `cap`(`round|flat|square`), `join`(`round|mitre|bevel`), `mitre_limit`=5.0 | 缓冲区 |
| `convex_hull` | — | 凸包 |
| `concave_hull` | `ratio`=0.3, `allow_holes`=0 | 凹包 |
| `envelope` | — | 外接矩形 |
| `centroid` | — | 质心 |
| `simplify` | `tolerance` | 抽稀简化（Douglas-Peucker） |
| `make_valid` | — | 修复无效几何 |

### 扩展分析

| op | 参数（默认值） | 说明 |
|---|---|---|
| `voronoi` | `only_edges`=0 | 泰森多边形（站点服务划分） |
| `delaunay` | `only_edges`=0 | 德劳内三角网 |
| `triangulate` | — | 多边形三角化 |
| `skeleton` | — | 骨架线/中心线（道路河流中心线提取） |

### 扩展处理

| op | 参数（默认值） | 说明 |
|---|---|---|
| `densify` | `tolerance` | 密化插点 |
| `boundary` | — | 面转线（提取边界） |
| `intersection_precise` | wkt2 | 精确交集 |
| `extract_unique_points` | — | 提取唯一顶点（去重，返回 MULTIPOINT） |
| `normalize` | — | 顶点规范排序 |

### 仿射变换

| op | 参数（默认值） | 说明 |
|---|---|---|
| `affine` | `a,b,d,e`（线性部分）、`xoff,yoff`（平移） | 通用 2D 仿射矩阵，缺省单位阵 |
| `translate` | `dx,dy` | 平移 |
| `scale` | `sx,sy` | 缩放 |
| `rotate` | `angle`(度), `cx`,`cy` 可选旋转中心 | 旋转 |

支持点/线/面/集合递归变换，输入带 Z 时输出保持 3D 维度。

### 扩展量算

| op | 参数（默认值） | 返回 |
|---|---|---|
| `hausdorff` | `densify_fraction`=0.0 | value，轨迹整体差异度量 |
| `frechet` | `densify`=0.0 | value，考虑走向顺序的相似度 |
| `distance_3d` | wkt2 | value，真 3D 最小距离（按顶点 Z 插补） |
| `distance_nearest` | wkt2 | `distance` + `nearest{x1,y1,x2,y2}` |
| `distance_nearest_3d` | wkt2 | 同上且 `nearest` 含 `z1,z2` |

### 有效性

`is_valid`、`is_simple`、`is_empty`、`is_closed`，均返回 `bool`。

### 叠置分析

`intersection`、`union`、`difference`、`sym_difference`（另见扩展处理中
`intersection_precise`），返回构造类 `result`（WKT）。

### 关系判断（DE-9IM）

| op | 说明 |
|---|---|
| `intersects` / `disjoint` | 相交 / 相离 |
| `contains` / `within` | 包含 / 在内 |
| `covers` / `covered_by` | 覆盖 / 被覆盖（允许边界接触） |
| `equals` | 相等 |
| `touches` / `crosses` / `overlaps` | 接触 / 穿越 / 部分重叠 |
| `relate` | 返回 9 字符 DE-9IM 矩阵（`text`） |
| `relate_pattern` | 参数 `pattern`（如 contains 用 `T*****FF*`），返回 `bool` |

### 几何属性

`dimension`（0/1/2）、`coordinate_dimension`（2/3）、`num_geometries`、
`num_interior_rings`，返回 `value`。

### 转换辅助

| op | 参数 | 说明 |
|---|---|---|
| `to_wkb` | — | `result` = 大写 hex WKB |
| `from_wkb` | `wkb_hex` | `result` = 还原的 WKT（此 op 不需要 `wkt` 字段） |

---

## 空间对象 features

空间对象存储于 PostgreSQL `geos_features` 表（WKT + bbox 四列 + 索引），
查询时先按 bbox 索引粗筛，再用 GEOS 做精确关系判断。属性以 JSON 存取。

### POST /api/geos/features — 新建

```json
{"name": "围栏A", "fclass": "fence", "wkt": "POLYGON((0 0,10 0,10 10,0 10,0 0))",
 "properties": {"level": 1, "owner": "gis"}}
```

- `name`、`wkt` 必填；`fclass`（类别标签）、`properties`（任意 JSON）可选。
- 成功返回 `{"ok":1, "id": <新id>}`。

### GET /api/geos/features — 列表

Query 参数（均可选）：

| 参数 | 说明 |
|---|---|
| `fclass` | 按类别过滤 |
| `q` | 名称模糊匹配 |
| `bbox` | `minx,miny,maxx,maxy` 相交粗筛 |
| `limit` / `offset` | 分页（默认 limit=50） |

返回 `{"ok":1, "total": <总数>, "features": [...]}`，`total` 为过滤后总数
（与分页无关）。

### GET / PUT / DELETE /api/geos/features/<id>

- GET 成功返回 `{"ok":1, "feature": {...}}`；不存在返回 404。
- PUT 请求体同新建，`wkt` 必填，`name/fclass/properties` 全量覆盖。
- DELETE 成功返回 `{"ok":1}`。

### POST /api/geos/features/query — 空间关系查询

```json
{"wkt": "POLYGON((0 0,100 0,100 100,0 100,0 0))", "relation": "contains", "fclass": "fence"}
```

- `wkt`、`relation` 必填；`relation` ∈ `intersects | contains | within |
  touches | crosses | overlaps | disjoint | equals | covers | covered_by`。
- `fclass` 可选过滤。
- 返回 `{"ok":1, "total": n, "features": [...]}`。
- 缺 `relation` 返回 400。

---

## 示例

```bash
# 面积
curl -s localhost:8690/api/geos/geometry \
  -d '{"op":"area","wkt":"POLYGON((0 0,4 0,4 4,0 4,0 0))"}'
# {"ok":1,"value":16}

# 真 3D 距离
curl -s localhost:8690/api/geos/geometry \
  -d '{"op":"distance_3d","wkt":"POINT Z (0 0 0)","wkt2":"POINT Z (3 4 12)"}'
# {"ok":1,"value":13}

# 泰森多边形（站点服务划分）
curl -s localhost:8690/api/geos/geometry \
  -d '{"op":"voronoi","wkt":"MULTIPOINT((0 0),(10 0),(5 10))"}'

# 新建电子围栏并查询点是否落入围栏
curl -s localhost:8690/api/geos/features \
  -d '{"name":"围栏A","fclass":"fence","wkt":"POLYGON((0 0,10 0,10 10,0 10,0 0))"}'
curl -s localhost:8690/api/geos/features/query \
  -d '{"wkt":"POINT(5 5)","relation":"contains","fclass":"fence"}'
```

## 测试

```bash
# C 版 API 回归（8 套件，t_unit_geosfun 不依赖服务可直接跑）
cd test && ./run_all.sh

# 前端 wkt.js 单测（geosview 仓库）
cd ../geosview/frontend && npm test
```
