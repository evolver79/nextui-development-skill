#!/bin/sh
# Copies a pak to a NextUI handheld, also while it's running there. Runs on the computer, next to hssh.sh.
#   put_pak.sh HOST Name.pak                 all of it, to Tools/<platform>/
#   put_pak.sh HOST Name.pak launch.sh app   only these files of it
#   put_pak.sh -e HOST TAG.pak               an emulator, to Emus/<platform>/
# Files arrive in a folder beside the old ones, are checked by md5, and take their places only when all are right. Files in the pak
# on the device that aren't in yours stay. HANDHELD_PW is the password, as for hssh.sh.
# It says what is open on the device, and stops when that's another pak or a game, or when the device is busy: somebody is using it.
# -f: copy anyway.
set -e
kind=Tools; force=
while :; do case "${1:-}" in -e) kind=Emus; shift ;; -f) force=1; shift ;; *) break ;; esac; done
[ $# -ge 2 ] || { echo "usage: put_pak.sh [-e] [-f] HOST Name.pak [FILE...]" >&2; exit 2; }
hssh="$(cd "$(dirname "$0")" && pwd)/hssh.sh"
host="$1"; pak="${2%/}"; shift 2
[ -f "$pak/launch.sh" ] || { echo "put_pak: no $pak/launch.sh" >&2; exit 1; }
name="$(basename "$pak")"
case "$name" in *\'*) echo "put_pak: no quotes in the pak's name, please" >&2; exit 2 ;; *.pak) ;; *) echo "put_pak: the folder's name must end in .pak" >&2; exit 2 ;; esac
cd "$pak"
[ $# -gt 0 ] || set -- .
sums=$(mktemp); trap 'rm -f "$sums"' EXIT
find "$@" -type f ! -name '._*' ! -name .DS_Store | sed 's#^\./##' | while IFS= read -r f; do
  printf '%s  %s\n' "$({ md5sum < "$f" 2>/dev/null || md5 -q "$f"; } | cut -d' ' -f1)" "$f"
done > "$sums"
[ -s "$sums" ] || { echo "put_pak: nothing to copy" >&2; exit 1; }
# the platform NextUI itself runs as; keymon.elf is always there
dest=$("$hssh" "$host" 'p=$(tr "\000" "\n" < "/proc/$(pidof keymon.elf | cut -d" " -f1)/environ" | sed -n "s/^PLATFORM=//p"); [ -n "$p" ] && echo "/mnt/SDCARD/'"$kind"'/$p"' </dev/null)
[ -n "$dest" ] || { echo "put_pak: NextUI isn't running there" >&2; exit 1; }
open=$("$hssh" "$host" 'pidof nextui.elf >/dev/null || sed -E "s#.*/([^/]+\.pak)/launch\.sh.*#\1#" /tmp/next 2>/dev/null' </dev/null) || true
case "$open" in
  "") echo "On the device's screen: NextUI's menu" ;;
  "$name") echo "On the device's screen: $name itself. It goes on with the old files until it's started again" ;;
  Developer.pak|"SSH Server.pak") echo "On the device's screen: $open"
    # tests run over SSH behind these. Idle time over two seconds, of all cores, from /proc/stat
    idle=$("$hssh" "$host" 's() { awk "/^cpu / {t = 0; for (i = 2; i <= NF; i++) t += \$i; print \$5, t}" /proc/stat; }; a=$(s); sleep 2; echo "$a $(s)" | awk "{print int(100 * (\$3 - \$1) / (\$4 - \$2))}"' </dev/null)
    if [ "${idle:-100}" -lt 80 ] && [ -z "$force" ]; then echo "put_pak: but something is running: the CPU is only $idle % idle. Is somebody testing over SSH? -f copies anyway" >&2; exit 1; fi ;;
  *) [ -n "$force" ] || { echo "put_pak: $open is open on the device. Ask first, then use -f" >&2; exit 1; }; echo "On the device's screen: $open" ;;
esac
dest="$dest/$name"
cut -c35- "$sums" | COPYFILE_DISABLE=1 tar -cf - -T - |
  "$hssh" "$host" "rm -rf '$dest/.incoming' && mkdir -p '$dest/.incoming' && tar -xf - -C '$dest/.incoming'"
"$hssh" "$host" "cd '$dest/.incoming' && cat > /tmp/put_pak.md5 && md5sum -c /tmp/put_pak.md5 >/tmp/put_pak.out 2>&1 || { grep -v ': OK' /tmp/put_pak.out; cd /; rm -rf '$dest/.incoming'; echo 'put_pak: it did not arrive whole; the old files are untouched' >&2; exit 1; }
  cut -c35- /tmp/put_pak.md5 | while IFS= read -r f; do
    case \"\$f\" in */*) mkdir -p \"../\${f%/*}\" ;; esac
    chmod +x \"\$f\"; mv \"\$f\" \"../\$f\" || exit 1
  done && cd / && rm -rf '$dest/.incoming' /tmp/put_pak.md5 /tmp/put_pak.out && sync" < "$sums"
echo "$(wc -l < "$sums" | tr -d ' ') files -> $dest"
