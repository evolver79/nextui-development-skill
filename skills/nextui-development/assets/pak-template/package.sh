#!/bin/sh
# Builds dist/MyTool.pak.zip, with the pak's files at the zip's root as Pak Store expects.
# To install by hand, unzip it into Tools/<platform>/MyTool.pak/ on the card.
set -e
cd "$(dirname "$0")"
docker build -q -t mytool-build build >/dev/null
mkdir -p dist && rm -f dist/MyTool.pak.zip
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/w" -w /w mytool-build sh -c "make && cp build/mytool 'MyTool.pak/' && chmod +x 'MyTool.pak/launch.sh' &&
  cd 'MyTool.pak' && zip -q -X -r ../dist/MyTool.pak.zip . -x '*/.*' '.*' && unzip -l ../dist/MyTool.pak.zip"
