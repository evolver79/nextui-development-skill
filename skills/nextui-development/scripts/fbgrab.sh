#!/bin/sh
# The frame a NextUI handheld is showing, to stdout, for fb2png.py. Read-only. Run it from the computer:
#   ssh root@HOST sh -s < fbgrab.sh > frame.fbgz
# The framebuffer holds several frames below each other; "pan" says which one is on screen.
cd /sys/class/graphics/fb0 || exit 1
mode=$(cut -d: -f2 modes | cut -dp -f1); stride=$(cat stride); y=$(cut -d, -f2 pan)
[ -n "$mode" ] && [ -n "$stride" ] || { echo "fbgrab: no mode or stride" >&2; exit 1; }
echo "$mode $stride $(cat bits_per_pixel)"
dd if=/dev/fb0 bs="$stride" skip="$y" count="${mode#*x}" 2>/dev/null | gzip -1
