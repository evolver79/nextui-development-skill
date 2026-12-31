#!/bin/sh
# Builds the core in core.conf into the pak, and says when it won't run on the devices.
set -e
cd "$(dirname "$0")"
. ./core.conf
docker build -q -t libretro-core-build build >/dev/null
mkdir -p build/src
docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -v "$PWD:/w" -w /w/build/src libretro-core-build sh -c '
set -e
[ -d "$1/.git" ] || git clone -q "$2" "$1"
cd "$1"; git -c advice.detachedHead=false checkout -q "$3"; git submodule -q update --init --recursive
cd "$5"; make -s -f "$4" clean >/dev/null 2>&1 || true
make -s -j"$(nproc)" -f "$4" CC=aarch64-linux-gnu-gcc CXX=aarch64-linux-gnu-g++ AR=aarch64-linux-gnu-ar $6
so=$(ls ./*_libretro.so); aarch64-linux-gnu-strip -o "/w/$7.pak/$1_libretro.so" "$so"
cd "/w/$7.pak"; so="$1_libretro.so"
file "$so" | grep -q aarch64 || { echo "$so is not for arm64: its Makefile ignores CC" >&2; exit 1; }
need=$(aarch64-linux-gnu-readelf -d "$so" | sed -n "s/.*NEEDED.*\[\(.*\)\]/\1/p"); echo "$so needs:" $need
for l in $need; do case "$l" in libc.so.6|libm.so.6|libdl.so.2|libpthread.so.0|librt.so.1|libz.so.1|libgcc_s.so.1|libstdc++.so.6|ld-linux-aarch64.so.1) ;;
  *) echo "$l is not on every device: build the core without it" >&2; exit 1 ;; esac; done
' sh "$CORE" "$REPO" "$COMMIT" "$MAKEFILE" "$SUBDIR" "$MAKEFLAGS_CORE" "$TAG"
