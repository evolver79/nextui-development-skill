#!/bin/sh
# Builds the core when it's missing, then dist/TAG.pak.zip with the pak's files at the zip's root as Pak Store expects.
# To install by hand, unzip it into Emus/<platform>/TAG.pak/ on the card.
set -e
cd "$(dirname "$0")"
. ./core.conf
[ -f "$TAG.pak/${CORE}_libretro.so" ] || ./build-core.sh
grep -q "^EMU_EXE=$CORE\b" "$TAG.pak/launch.sh" || { echo "EMU_EXE in $TAG.pak/launch.sh isn't $CORE" >&2; exit 1; }
chmod +x "$TAG.pak/launch.sh"
mkdir -p dist && rm -f "dist/$TAG.pak.zip"
docker build -q -t libretro-core-build build >/dev/null
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/w" -w "/w/$TAG.pak" libretro-core-build sh -c "zip -q -X -r ../dist/$TAG.pak.zip . -x '*/.*' '.*' && unzip -l ../dist/$TAG.pak.zip"
