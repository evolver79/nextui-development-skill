#!/bin/sh
# Draws every page as a PNG in shots/, at the size of each device's screen (or the sizes given: ./shots.sh 1024x768). No device needed.
# With NextUI's own font in build/font1.ttf the pictures are as on the device; without it, another font with lower lines is used. Get it with
#   hssh.sh HOST 'cat /mnt/SDCARD/.system/res/font1.ttf' > build/font1.ttf
# (h700: HANDHELD_PW=root in front)
set -e
cd "$(dirname "$0")"
[ $# -gt 0 ] || set -- 1024x768 1280x720 640x480 720x480 720x720
font=build/font1.ttf
[ -s "$font" ] || { font=/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf; echo "shots: no build/font1.ttf, so not the device's font (see the top of this file)" >&2; }
docker build -q -t mytool-build build >/dev/null
mkdir -p shots; rm -f shots/*.png
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/w" -w /w -e SDL_VIDEODRIVER=dummy -e MYTOOL_FONT="$font" mytool-build \
  sh -c 'make -s && for s in "$@"; do qemu-aarch64 build/mytool --shots shots "$s" || exit 1; done' sh "$@"
