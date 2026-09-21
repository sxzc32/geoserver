#!/bin/bash
# geos_svr 启动脚本（参照 mifusvr：nohup + pidfile + 日志）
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

# rpath 已内嵌，LD_LIBRARY_PATH 作为兜底（含 zcgeos 的 libhiredis）
export LD_LIBRARY_PATH="$ROOT/lib:$ROOT/../zcgeos/lib:/usr/local/mosquitto/lib:/usr/local/geos/lib64:${LD_LIBRARY_PATH}"
nohup "$BIN" -c etc >> "$LOGDIR/geoserver.log" 2>&1 &
echo $! > "$PIDFILE"
sleep 1

if kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
    echo "geos_svr 已启动 pid=$(cat "$PIDFILE")，日志 $LOGDIR/geoserver.log"
else
    echo "启动失败，最近日志："
    tail -5 "$LOGDIR/geoserver.log"
    rm -f "$PIDFILE"
    exit 1
fi
