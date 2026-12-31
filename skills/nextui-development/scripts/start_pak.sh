#!/bin/sh
# Starts a tool pak on a NextUI handheld the way its menu does, so it gets NextUI's environment, log folder and loop:
#   ssh root@HOST "sh -s -- 'Pak Name'" < start_pak.sh
# Refuses when a pak or game is already open: ending someone's game loses it. BusyBox sh.
[ $# = 1 ] && [ -n "$1" ] || { echo "usage: ssh root@HOST \"sh -s -- 'Pak Name'\" < start_pak.sh" >&2; exit 2; }   # two words: the quotes got lost on the way
case "$1" in */*|*\'*) echo "start_pak: just the pak's name, without .pak, slashes or quotes" >&2; exit 2 ;; esac
pid=$(pidof nextui.elf | awk '{print $1}')
if [ -z "$pid" ]; then
  echo "start_pak: NextUI's menu isn't on screen: $(sed -E 's#.*/([^/]+)\.pak/launch\.sh.*#\1#' /tmp/next 2>/dev/null) is open. Close it on the device first" >&2; exit 1
fi
platform=$(tr '\000' '\n' < "/proc/$pid/environ" | sed -n 's/^PLATFORM=//p')
launch="/mnt/SDCARD/Tools/$platform/$1.pak/launch.sh"
[ -f "$launch" ] || { echo "start_pak: no $launch" >&2; exit 1; }
# NextUI's loop runs what's in /tmp/next when its menu ends
echo "'$launch'" > /tmp/next && killall -9 nextui.elf
i=0
while [ $i -lt 10 ]; do
  sleep 1; i=$((i + 1))
  # back in the menu: it ended at once
  if pidof nextui.elf >/dev/null; then echo "start_pak: $1 ended at once. Its log is in /mnt/SDCARD/.userdata/$platform/logs" >&2; exit 1; fi
  [ $i -ge 3 ] && [ -f /tmp/next ] && { echo "$1 is running"; exit 0; }
done
echo "start_pak: can't tell whether $1 started" >&2; exit 1
