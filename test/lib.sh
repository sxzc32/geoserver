#!/bin/bash
# geos_svr REST API 测试公共库：被各 t_*.sh source 使用
# 环境变量：GEOS_URL 覆盖服务地址（默认 http://127.0.0.1:8690）

GEOS_URL="${GEOS_URL:-http://127.0.0.1:8690}"
PASS=0
FAIL=0
SKIP=0

# http METHOD URL [json-body] -> 全局 RESP(响应体) CODE(HTTP 状态码)
http() {
    local method="$1" url="$2" body="${3:-}"
    local opts=(-s -X "$method" --max-time 120)
    [ -n "$body" ] && opts+=(-H 'Content-Type: application/json' -d "$body")
    eval "$(curl "${opts[@]}" -o /tmp/ges_resp.$$ -w 'CODE=%{http_code}' "$GEOS_URL$url")"
    RESP=$(cat /tmp/ges_resp.$$ 2>/dev/null | tr -d "\000")
    rm -f /tmp/ges_resp.$$
}

# 从 RESP 按 python 表达式取字段：jsonget "['ok']"
jsonget() {
    echo "$RESP" | python3 -c "import sys,json;d=json.load(sys.stdin);print(d$1)" 2>/dev/null
}

# check 描述 期望值 实际值
check() {
    if [ "$3" = "$2" ]; then
        PASS=$((PASS + 1)); echo "  PASS: $1"
    else
        FAIL=$((FAIL + 1)); echo "  FAIL: $1 (期望 $2, 实际 $3)"
        echo "        RESP: $(echo "$RESP" | head -c 300)"
    fi
}

check_contains() {
    case "$RESP" in
        *"$2"*) PASS=$((PASS + 1)); echo "  PASS: $1" ;;
        *) FAIL=$((FAIL + 1)); echo "  FAIL: $1 (响应不含 [$2])"; echo "        RESP: $(echo "$RESP" | head -c 300)" ;;
    esac
}

skip() { SKIP=$((SKIP + 1)); echo "  SKIP: $1"; }

# 轮询任务直至终态：poll_task <task_id> [超时秒]
poll_task() {
    local id="$1" t="${2:-90}" waited=0
    while [ $waited -lt "$t" ]; do
        sleep 1; waited=$((waited + 1))
        http GET "/api/geos/task/$id"
        local st; st=$(jsonget "['status']")
        case "$st" in
            done|error|failed) return 0 ;;
        esac
    done
    return 0
}

summary() {
    echo "----"
    echo "$1 汇总: PASS=$PASS FAIL=$FAIL SKIP=$SKIP"
    [ "$FAIL" -eq 0 ]
}
