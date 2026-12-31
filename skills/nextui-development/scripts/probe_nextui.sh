#!/bin/sh
# Read-only report of a NextUI handheld, to stdout. Run it from the computer:
#   ssh root@HOST sh -s < probe_nextui.sh
# Leaves out network names and addresses, Bluetooth device names and serials, so the output can be shared.
# Changes nothing. BusyBox sh.
[ "${1:-}" = --help ] && { echo "usage: ssh root@HOST sh -s < probe_nextui.sh"; exit 0; }

section() { printf '\n[%s]\n' "$1"; }
show() { [ -r "$2" ] && printf '%s=%s\n' "$1" "$(tr '\000' ' ' < "$2" 2>/dev/null | head -n "${3:-1}")"; }
have() { p=$(PATH="$NEXTPATH:$PATH" command -v "$1" 2>/dev/null) && echo "$1=$p" || echo "$1=missing"; }

SD=/mnt/SDCARD
section nextui
[ -d "$SD/.system" ] || echo "no $SD/.system: is this NextUI?"
show version "$SD/.system/version.txt" 3
# the platform is the one whose launcher runs; without it, the folders on the card
env_of() {   # a variable from the environment NextUI gave its own programs
  for name in keymon.elf nextui.elf batmon.elf; do
    pid=$(pidof "$name" 2>/dev/null | awk '{print $1}')
    [ -n "$pid" ] && [ -r "/proc/$pid/environ" ] && { tr '\000' '\n' < "/proc/$pid/environ" | sed -n "s/^$1=//p"; return; }
  done
}
P=$(env_of PLATFORM)
NEXTPATH="$(env_of PATH):$SD/.system/$P/bin:/usr/trimui/bin"   # an SSH shell doesn't have NextUI's PATH
for v in PLATFORM DEVICE TRIMUI_MODEL RGXX_MODEL LD_LIBRARY_PATH PATH SDL_VIDEODRIVER SDL_AUDIODRIVER SDL_VIDEO_EGL_DRIVER SDL_VIDEO_GL_DRIVER SDL_ROTATION; do
  x=$(env_of "$v"); [ -n "$x" ] && echo "$v=$x"
done
echo "platform folders on the card: $(cd "$SD/.system" 2>/dev/null && for d in */; do printf '%s ' "${d%/}"; done)"
if pidof nextui.elf >/dev/null; then echo "on screen: NextUI's menu"
elif [ -f /tmp/next ]; then echo "on screen: $(sed -E 's#.*/([^/]+)\.pak/launch\.sh.*#\1#' /tmp/next)"; else echo "on screen: unknown"; fi

section system
echo "kernel=$(uname -r) $(uname -m)"
show firmware /etc/version
sed -n '/^\(ID\|PRETTY_NAME\|VERSION\)=/p' /etc/os-release 2>/dev/null
show compatible /proc/device-tree/compatible
for f in /lib/libc.so.6 /lib64/libc.so.6 /lib/aarch64-linux-gnu/libc.so.6 /usr/lib/aarch64-linux-gnu/libc.so.6; do
  [ -r "$f" ] && { echo "glibc $(grep -a -o 'release version [0-9.]*[0-9]' "$f" | head -n 1)"; break; }
done
sed -n '/^CPU part/p;/^Features/p' /proc/cpuinfo | sort -u
show cpu_online /sys/devices/system/cpu/online
for p in /sys/devices/system/cpu/cpufreq/policy*; do
  [ -d "$p" ] && echo "${p##*/}: $(cat "$p/scaling_governor") $(cat "$p/scaling_min_freq")-$(cat "$p/scaling_max_freq") kHz, steps: $(cat "$p/scaling_available_frequencies" 2>/dev/null)"
done
for g in /sys/class/devfreq/*gpu*; do [ -d "$g" ] && echo "gpu ${g##*/}: $(cat "$g/governor") $(cat "$g/min_freq")-$(cat "$g/max_freq") Hz"; done
sed -n '/^\(MemTotal\|MemAvailable\|SwapTotal\):/p' /proc/meminfo

section card
awk '$1 ~ /mmcblk/ {print $2 " " $3 " " substr($4, 1, 60)}' /proc/mounts
df -k "$SD" 2>/dev/null | awk 'END {print "free MB: " int($(NF - 2) / 1024)}'

section display
for f in name modes virtual_size bits_per_pixel stride pan rotate; do show "fb0/$f" "/sys/class/graphics/fb0/$f"; done
ls -d /dev/fb0 /dev/disp /dev/dri/card0 /dev/mali0 /dev/pvrsrvkm /dev/cedar_dev /dev/ion 2>/dev/null

section libraries
for l in libSDL2-2.0.so.0 libSDL2_ttf-2.0.so.0 libSDL2_image-2.0.so.0 libSDL2_mixer-2.0.so.0 libEGL.so libGLESv2.so libGL.so.1 libasound.so.2 \
  libstdc++.so.6 libgcc_s.so.1 libz.so.1 libcurl.so.4 libssl.so.1.1 libssl.so.3 libdrm.so.2 libncurses.so.5 libtinfo.so.6 libvdecoder.so; do
  for d in "$SD/.system/$P/lib" /usr/trimui/lib /usr/lib /usr/lib/aarch64-linux-gnu /lib /lib/aarch64-linux-gnu; do
    [ -e "$d/$l" ] && { echo "$l=$(readlink -f "$d/$l") ($d)"; continue 2; }
  done
  echo "$l=missing"
done

section input
awk '/^I:/ {bt = /Bus=0005/} /^N:/ {n = bt ? "(a Bluetooth device)" : substr($0, 9)} /^H:/ {sub(/^H: Handlers=/, ""); print n ": " $0}' /proc/bus/input/devices
[ -e /dev/uinput ] && echo "/dev/uinput" || echo "/dev/uinput=missing"

section audio
cat /proc/asound/cards 2>/dev/null
grep -vE '^[[:space:]]*(#|$)' /etc/asound.conf 2>/dev/null | head -n 40

section leds
ls /sys/class/led_anim 2>/dev/null | tr '\n' ' '; echo

section tools
for t in bash python3 perl curl wget unzip tar gzip md5sum sha256sum strings timeout killall pgrep nohup scp sftp-server rsync iw amixer alsactl aplay evtest strace gdb \
  ldd readelf minui-presenter minui-list minui-keyboard show2.elf nextval.elf syncsettings.elf minarch.elf fbscreencap; do have "$t"; done
ls "$SD/.system/$P/bin" /usr/trimui/bin 2>/dev/null | tr '\n' ' '; echo
