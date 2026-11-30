#!/bin/bash
# geos_svr 启动脚本（参照 mifusvr：nohup + pidfile + 日志）
#
# ★ 关键点：用 env -i 清空环境后重新注入必需变量
#   TRAE/IDE 会在 LD_LIBRARY_PATH 里注入 modules/ai-agent/，
#   其中 libstdc++ 版本过旧（GLIBCXX < 3.4.26），
#   而 GEOS/GDAL 3.6 需要 GLIBCXX_3.4.32+。
#   清空环境是最干净的解法。

cd "$(dirname "$0")/.." || exit 1
ROOT=$(pwd)
BIN=$ROOT/bin/geos_svr
PIDFILE=$ROOT/run/geoserver.pid
LOGDIR=$ROOT/logs

[ -x "$BIN" ] || { echo "二进制不存在: $BIN （请先在 src/ 下执行 make svr）"; exit 1; }

if [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
    echo "geos_svr 已在运行 pid=$(cat "$PIDFILE")"
    exit 0
fi

mkdir -p run "$LOGDIR" data/output

CLEAN_LD="/usr/lib/x86_64-linux-gnu:/lib/x86_64-linux-gnu:$ROOT/lib:$ROOT/../zcgeos/lib:/usr/local/mosquitto/lib:/usr/local/geos/lib64"

env -i \
    HOME="$HOME" \
    PATH=/usr/local/bin:/usr/bin:/bin \
    LD_LIBRARY_PATH="$CLEAN_LD" \
    setsid nohup "$BIN" -c etc >> "$LOGDIR/geoserver.log" 2>&1 < /dev/null &

echo $! > "$PIDFILE"
sleep 1

if kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
    echo "geos_svr 已启动 pid=$(cat "$PIDFILE")，日志 $LOGDIR/geoserver.log"
else
    echo "启动失败，最近日志："
    tail -10 "$LOGDIR/geoserver.log"
    rm -f "$PIDFILE"
    exit 1
fi
