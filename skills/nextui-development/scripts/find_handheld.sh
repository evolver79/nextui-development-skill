#!/bin/sh
# Lists the machines on this network that look like a NextUI handheld. Runs on the computer; needs nc.
#   find_handheld.sh [192.0.2]      the network's first three numbers; without it, the default route's
# It only reads the greeting on port 22 and shows those that say "dropbear", the small SSH server these devices use. No password
# is tried, so other machines are left in peace. A router can be on the list too: hssh.sh and probe_nextui.sh tell which is which.
net="${1:-$({ ip route 2>/dev/null | awk '/^default/ {print $3; exit}'; route -n get default 2>/dev/null | awk '/gateway:/ {print $2}'; } | head -n 1 | cut -d. -f1-3)}"
[ -n "$net" ] || { echo "usage: find_handheld.sh FIRST.THREE.NUMBERS" >&2; exit 2; }
found=$(mktemp); trap 'rm -f "$found"' EXIT
i=1
while [ $i -le 254 ]; do
  (nc -w 2 "$net.$i" 22 </dev/null 2>/dev/null | head -n 1 | grep -q dropbear && echo "$net.$i" >> "$found") &
  i=$((i + 1))
done
wait
[ -s "$found" ] || { echo "None on $net.*. Is the device awake, on Wi-Fi, with SSH on?" >&2; exit 1; }
sort -t. -k4 -n "$found"
