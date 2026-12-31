#!/bin/sh
# Turns a NextUI handheld off the way its menu does, so the card is written out and unmounted:
#   ssh root@HOST sh -s < power_off.sh
# Refuses while a pak or game is open. It can't be turned on again over the network. BusyBox sh.
open=
pidof nextui.elf >/dev/null || open=$(sed -E 's#.*/([^/]+)\.pak/launch\.sh.*#\1#' /tmp/next 2>/dev/null)
case "$open" in
  ""|Developer|"SSH Server") ;;   # these only show a message
  *) echo "power_off: $open is open. Close it on the device first" >&2; exit 1 ;;
esac
platform=$(tr '\000' '\n' < "/proc/$(pidof keymon.elf | cut -d' ' -f1)/environ" | sed -n 's/^PLATFORM=//p')
off="/mnt/SDCARD/.system/$platform/bin/poweroff_next"
[ -x "$off" ] || { echo "power_off: no $off" >&2; exit 1; }
# Syncthing writes to the card all the time: give it time to stop
killall syncthing 2>/dev/null
i=0; while pidof syncthing >/dev/null && [ $i -lt 10 ]; do sleep 1; i=$((i + 1)); done
sync; rm -f /tmp/next; touch /tmp/poweroff
# NextUI's loop turns it off when its menu ends. Still on after 8 s: NextUI's own program for it, directly
(trap '' HUP; killall nextui.elf minui-presenter minui-list; sleep 8; exec "$off") >/dev/null 2>&1 </dev/null &
echo "Turning off. Take the card out only when the screen and lights are dark"
