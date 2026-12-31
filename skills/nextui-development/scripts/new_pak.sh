#!/bin/sh
# Makes a new tool pak from the template, with your name in place of MyTool everywhere. Runs on the computer.
#   new_pak.sh "Battery Check" [FOLDER]      the name as NextUI's menu shows it; FOLDER is where to put it (./battery-check)
set -e
name="${1:-}"
case "$name" in ''|*[!A-Za-z0-9\ .-]*|' '*|.*|-*|*' ') echo 'usage: new_pak.sh "Pak Name" [FOLDER]      (letters, digits, spaces, dots and dashes)' >&2; exit 2 ;; esac
low=$(printf %s "$name" | tr 'A-Z' 'a-z'); dir="${2:-$(printf %s "$low" | tr ' ' '-')}"
prog=$(printf %s "$low" | tr -cd 'a-z0-9'); zip=$(printf %s "$name" | tr -d ' ')   # the program and the zip have no spaces
[ -n "$prog" ] || { echo "new_pak: the name needs a letter or a digit" >&2; exit 2; }
[ ! -e "$dir" ] || { echo "new_pak: $dir exists already" >&2; exit 1; }
cp -R "$(dirname "$0")/../assets/pak-template" "$dir"
find "$dir" -type f | while IFS= read -r f; do
  sed "s/MyTool\.pak\.zip/@ZIP@/g; s/MyTool/$name/g; s/mytool/$prog/g; s/MYTOOL/$(printf %s "$prog" | tr 'a-z' 'A-Z')/g; s/@ZIP@/$zip.pak.zip/g" "$f" > "$dir/.new"
  cat "$dir/.new" > "$f"   # keeps the file's mode
done
rm "$dir/.new"; mv "$dir/MyTool.pak" "$dir/$name.pak"
echo "$dir: put your list in src/main.c, then ./shots.sh and ./package.sh. Fill in author, repo_url and description in pak.json"
