#!/bin/sh
# Draws every page as a PNG in shots/, at the size of each device's screen (or the sizes given: ./shots.sh 1024x768). No device needed.
set -e
cd "$(dirname "$0")"
docker build -q -t mytool-build build >/dev/null
[ $# -gt 0 ] || set -- 1024x768 1280x720 640x480 720x480 720x720
mkdir -p shots; rm -f shots/*.png
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/w" -w /w -e SDL_VIDEODRIVER=dummy -e MYTOOL_FONT=/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf mytool-build \
  sh -c 'make -s && for s in "$@"; do qemu-aarch64 MyTool.pak/mytool --shots shots "$s" 2>/dev/null || exit 1; done' sh "$@"
