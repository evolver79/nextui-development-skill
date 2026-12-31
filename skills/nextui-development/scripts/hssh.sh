#!/bin/sh
# ssh to a handheld with its password and no prompt, for scripts and agents. Runs on the computer; needs OpenSSH 8.4 or newer, not sshpass.
#   hssh.sh HOST [COMMAND]              TrimUI's default password (tina)
#   HANDHELD_PW=root hssh.sh HOST ...   Anbernic h700's default, or one the user has set
# Standard input goes to the command as with ssh:  hssh.sh HOST sh -s < probe_nextui.sh
if [ -n "${HSSH_ASK:-}" ]; then printf '%s\n' "$HANDHELD_PW"; exit 0; fi   # ssh asks this script for the password
[ -n "${1:-}" ] || { echo "usage: [HANDHELD_PW=...] hssh.sh HOST [COMMAND]" >&2; exit 2; }
host="$1"; shift
self="$(cd "$(dirname "$0")" && pwd)/$(basename "$0")"
export HSSH_ASK=1 HANDHELD_PW="${HANDHELD_PW:-tina}" SSH_ASKPASS="$self" SSH_ASKPASS_REQUIRE=force DISPLAY="${DISPLAY:-x}"
exec ssh -o ConnectTimeout=8 -o NumberOfPasswordPrompts=1 -o StrictHostKeyChecking=accept-new -o LogLevel=ERROR "root@$host" "$@"
