#!/bin/bash
# geos_svr 停止脚本：SIGTERM 优雅退出，最长等待 15s，防止重启 EADDRINUSE 竞态
cd "$(dirname "$0")/.." || exit 1
PIDFILE=run/geoserver.pid

[ -f "$PIDFILE" ] || { echo "geos_svr 未运行"; exit 0; }
PID=$(cat "$PIDFILE")
kill -0 "$PID" 2>/dev/null || { echo "进程不存在，清理 pidfile"; rm -f "$PIDFILE"; exit 0; }

kill "$PID"
for i in $(seq 1 30); do
    kill -0 "$PID" 2>/dev/null || break
    sleep 0.5
done
if kill -0 "$PID" 2>/dev/null; then
    echo "超时未退出，强制终止 $PID"
    kill -9 "$PID"
fi
rm -f "$PIDFILE"
echo "geos_svr 已停止"
