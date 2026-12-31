#!/bin/sh
# Turns the CRASH lines of a log into file names and line numbers:   ./crash.sh MyTool.txt
# build/mytool.debug must be from the same build as the program that crashed.
set -e
log="$(cat "${1:?usage: crash.sh LOG}")"
cd "$(dirname "$0")"
# a call is mytool(+0xOFFSET), or mytool(NAME+0xOFFSET) for the few functions whose names are kept
printf '%s\n' "$log" | grep -A 33 '^CRASH' | sed -n '/^CRASH/p; s/.*mytool(\([^+]*\)+\(0x[0-9a-f]*\)).*/\2 \1/p' | docker run --rm -i -v "$PWD:/w:ro" -w /w mytool-build sh -c '
  while read -r at name; do case "$at" in CRASH*) echo "$at $name"; continue ;; esac
    [ -z "$name" ] || at=$(printf "0x%x" $(($at + 0x$(aarch64-linux-gnu-nm build/mytool.debug | sed -n "s/ [Tt] $name\$//p"))))
    aarch64-linux-gnu-addr2line -e build/mytool.debug -f -p -s "$at" | sed "s/ (discriminator.*//" | grep -v "??\|^crashed"
  done'
