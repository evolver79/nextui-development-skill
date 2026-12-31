#!/bin/sh
cd "$(dirname "$0")" || exit 1
mkdir -p "$USERDATA_PATH/MyTool"
# NextUI starts paks at full speed; let the CPU follow the work (NextUI sets its own again afterwards)
[ -f "$SYSTEM_PATH/bin/governor.sh" ] && sh "$SYSTEM_PATH/bin/governor.sh" auto
LOG="$LOGS_PATH/MyTool.txt"
[ -f "$LOG" ] && mv "$LOG" "$LOGS_PATH/MyTool.prev.txt"
./mytool "$USERDATA_PATH/MyTool" "$PWD" > "$LOG" 2>&1
