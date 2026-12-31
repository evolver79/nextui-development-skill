# How NextUI works

From the source at b6ec134 and v6.15.0 (2026-10-13), checked on a Brick and an RG35XX H.

## The loop that starts everything

`.system/<platform>/paks/MinUI.pak/launch.sh` sets the environment, starts the background programs, runs `auto.sh` and boot hooks, then loops:

```
while /tmp/nextui_exec exists:
    nextui.elf                     the menu; it ends when something is picked, leaving a command in /tmp/next
    governor.sh performance
    if /tmp/next exists: pre-launch hooks, eval the command, post-launch hooks, delete /tmp/next
    if /tmp/poweroff or /tmp/reboot exists: do that
```

What follows from it:

- `/tmp/next` holds `'/path/to/launch.sh'` or `'/path/to/launch.sh' '/path/to/rom'`, in single quotes.
- **`/tmp/nextui_exec` is only a "keep going" flag.** Writing a ROM path to it does nothing; deleting it turns the device off.
- **A running pak can't queue a game in `/tmp/next`**: the file is deleted when the pak ends. See below.
- `nextui.elf` isn't running while a pak or game is. That's how to tell what has the screen.
- The menu's log is `logs/nextui.txt`. If the card is read-only, that write fails, the menu never starts and the screen stays black.

### Start a game from a pak

The emulator for `Roms/Game Boy (GB)/x.gb` is the tag in the last parentheses: `$SDCARD_PATH/Emus/$PLATFORM/GB.pak/launch.sh`
if it's there, otherwise NextUI's own `$SYSTEM_PATH/paks/Emus/GB.pak/launch.sh`.

- **Without coming back:** clean up SDL, then `execl("/bin/sh", "sh", emu, rom, NULL)`. NextUI's loop waits for it, then shows the menu.
- **And back to the pak:** the program writes the emulator and ROM to a file and exits; its `launch.sh` loops:

```sh
while :; do
  rm -f "$GAME"
  ./app >> "$LOG" 2>&1
  [ -f "$GAME" ] || break
  EMU=$(sed -n 1p "$GAME"); ROM=$(sed -n 2p "$GAME")
  export HOOK_CMD="'$EMU' '$ROM'" HOOK_TYPE=rom HOOK_EMU_PATH="$EMU" HOOK_ROM_PATH="$ROM" HOOK_LAST=""
  "$SYSTEM_PATH/bin/run_hooks.sh" pre-launch.d
  "$EMU" "$ROM"
  "$SYSTEM_PATH/bin/run_hooks.sh" post-launch.d
  # turned off during the game: let NextUI's loop do it
  if [ -f /tmp/poweroff ] || [ -f /tmp/reboot ]; then break; fi
done
```

The hooks matter: sync paks and others hang on them. NextUI's own play time doesn't: its menu starts that clock. To have the game counted, run
`gametimectl.elf start '<rom>'` before it. The menu stops all clocks when it opens; a pak that comes back runs `gametimectl.elf stop_all` itself.

## Variables a pak gets

| Variable | Value |
|---|---|
| `PLATFORM`, `DEVICE` | see [devices.md](devices.md) |
| `SDCARD_PATH` | `/mnt/SDCARD` |
| `ROMS_PATH` `BIOS_PATH` `SAVES_PATH` `CHEATS_PATH` | `Roms` `Bios` `Saves` `Cheats` on the card |
| `SYSTEM_PATH` | `.system/<platform>`, replaced by updates |
| `CORES_PATH` | NextUI's own libretro cores |
| `USERDATA_PATH`, also `HOME` | `.userdata/<platform>`: **a pak's settings go in `$USERDATA_PATH/<Name>/`** |
| `SHARED_USERDATA_PATH` | `.userdata/shared`, the same for all devices the card is used in |
| `LOGS_PATH` | `$USERDATA_PATH/logs`: write `$LOGS_PATH/<Name>.txt` |
| `HOOKS_PATH` | `$USERDATA_PATH/.hooks` |
| `IS_NEXT` | `yes` (MinUI doesn't set it) |
| `PATH`, `LD_LIBRARY_PATH` | with NextUI's programs and libraries first; on h700 also `SDL_VIDEODRIVER` and friends |

## The CPU's speed

`sh "$SYSTEM_PATH/bin/governor.sh" auto|performance|powersave`

A pak starts at `performance`: top speed, always, and warm. `auto` follows the load; on tg5040 it stops at 1800 MHz, on h700 it goes to the top (1512).
Use `auto` for menus, tools and hardware video. NextUI sets its own again when the pak ends.

## Hooks

Executable `*.sh` files in `.userdata/<platform>/.hooks/<when>.d/`, `<when>` = `boot`, `pre-launch`, `post-launch`, `pre-sleep`, `post-resume`.

- They run side by side, except `*.sync.sh` and all `pre-sleep` hooks, which run one at a time.
- **NextUI waits for all of them either way** (`run_hooks.sh` ends with `wait`), so a slow hook holds up every launch. For long
  work, start a process of its own (`nohup x >/dev/null 2>&1 &`) and end.
- Output is thrown away: log to a file yourself.
- They get `HOOK_PHASE`, `HOOK_TYPE` (`rom` or `pak`), `HOOK_CMD`, `HOOK_EMU_PATH`, `HOOK_ROM_PATH`, `HOOK_LAST`.
- `.userdata/<platform>/auto.sh` runs at boot too. It's one file shared by everyone: add your line and leave the rest.

## Menu and games

- `Roms/Any Name (TAG)/` uses `TAG.pak`. A system is hidden until it has a game.
- `map.txt` in a folder: `file name<TAB>shown name`. A shown name starting with `.` hides the entry. Names ending in `.disabled` are hidden too.
- A folder with `<folder>.m3u` or `<folder>.cue` in it opens as one game. With `.m3u`, `launch.sh` gets the file on its first line.
- Pictures: `<rom folder>/.media/<game without extension>.png`; `.media/bg.png` and `bglist.png` for backgrounds.
- `Collections/<Name>.txt`: one path a line, from the card's root (`/Roms/...`). Recent games: `.userdata/shared/.minui/recent.txt`.
- `Bios/<TAG>/` is the core's system folder. Overlays: `Overlays/<TAG>/`.
- Settings: `.userdata/shared/minuisettings.txt`, `key=value`. **It holds the RetroAchievements token.** Read single keys with
  `nextval.elf <key>` (JSON); over SSH, set `SHARED_USERDATA_PATH` first.

## Sleep and power

- The menu and `minarch.elf` handle the power button and sleep: screen off after `screentimeout`, deep sleep after `suspendTimeout`.
  Wi-Fi and Bluetooth are stopped before and started after. On the charger only the screen goes off (seen on an RG35XX H).
- A tap on power turns the screen off at once, and deep sleep still waits for `suspendTimeout`. Waking is immediate, and a game goes on where it was, with sound.
  The network has its address again after 6-7 seconds.
- **`post-resume` hooks run at different times.** tg5040: at once, with Wi-Fi still down, while `ifconfig` may still show the old address. h700: after Wi-Fi is
  started, but about a second before it has an address. A hook that needs the network must wait for it on both, in the background.
- Holding power turns the device off from the menu and from a game. A game is saved first, and opens again at the next start (tried on a Brick).
- **A standalone program gets none of it**, unless it has its own. A tap on power does nothing (tried with an SDL pak on a Brick), and while it's open the device stays awake until the battery is empty. The template leaves the pak after 10
  minutes without a button, and NextUI's menu then sleeps as usual. A pak that must stay open can turn off [the backlight](hardware.md#backlight).
- **`minui-presenter` has its own power button, and what it does depends on the build in the pak** (tried with the Developer pak). The h700 one is built with
  NextUI's code: a tap gives real sleep after `suspendTimeout`, and it wakes to the pak. The tg5040 one is built with MinUI's and goes wrong: a tap turns the
  screen off without sleep, after two minutes it tries to turn the device off but only the pak closes, and `keymon.elf` is left stopped (dead volume
  keys). Holding power closes the pak too, without turning off. `strings minui-presenter | grep /tmp/minui_exec` finds the MinUI build. With that one, run
  `kill -CONT $(pidof keymon.elf)` after it in `launch.sh`.
- A sleeping device can't be woken over the network.
- `keymon.elf` always runs. It handles volume, MENU+volume (brightness), SELECT+volume (colour temperature) and the mute switch.
  So act on MENU and SELECT when they're **released**, and only if they were held for less than half a second, as the template does.

## Programs a pak can use

- `show2.elf --mode=simple --image=x.png --text="Loading"`: a picture with a message. `--mode=progress` has a bar; `--mode=daemon` takes `TEXT:...`, `PROGRESS:50` and `QUIT` through `/tmp/show2.fifo`.
  End the other two with `killall -9 show2.elf`: a plain `killall` doesn't. (SDL turns that signal into an event, so any SDL program that never looks at its
  events survives it.)
- `syncsettings.elf &` before a program that resets volume or brightness: it puts NextUI's back after one second.
- `minui-list`, `minui-presenter`, `minui-keyboard` (josegonzalez) are not part of NextUI: ship them in the pak.
- Don't read `/dev/shm/SharedSettings`: its layout differs between platforms and changes with versions.
