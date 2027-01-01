# Working on a device

## SSH

| | TrimUI (tg5040, tg5050) | Anbernic (h700, Base OS) |
|---|---|---|
| Turn on | Pak Store: SSH Server; then open it in Tools | always on |
| Default login | `root` / `tina` | `root` / `root` (in `baseos.conf` on the card) |
| `scp`, `sftp` | no | `scp` |

An agent can't answer a password prompt. [hssh.sh](../scripts/hssh.sh) logs in with the password from a variable, and otherwise works like `ssh`:

```sh
scripts/hssh.sh HOST 'uname -a'                          # TrimUI: tina
HANDHELD_PW=root scripts/hssh.sh HOST 'uname -a'         # h700
scripts/hssh.sh HOST sh -s < scripts/probe_nextui.sh
```

Where this skill says `ssh root@HOST`, use that, or plain `ssh` if the user has a key on the device.

- These are the public defaults. If one is refused, the user has changed it: ask, don't guess, and don't write their password into a file or a log.
- The address: look in the project's notes, then run [find_handheld.sh](../scripts/find_handheld.sh), which lists the devices on the network in a few
  seconds without trying passwords. NextUI also shows it in its Wi-Fi settings. The router may give a new one later.
- `Host key verification failed`: another device had this address before, or the system was reinstalled. Make sure it's the right one, then
  `ssh-keygen -R HOST`.
- Anyone on the same network can log in with these passwords. Fine at home; not on a public network.
- No answer usually means the device sleeps, SSH isn't on, or it has a new address. It can't be woken over the network: ask the user to press power.
- josegonzalez's Developer pak keeps the device awake while it's open. Don't tap power in it: on h700 the device sleeps, on
  tg5040 the pak closes two minutes later, and the menu then goes to sleep ([why](nextui.md#sleep-and-power)).

## USB (adb)

Tried on a Brick from a Mac. A root shell with no pak, password or Wi-Fi: a data cable in the **bottom** USB-C port (the top one is host only),
then `adb devices`. Have SSH as well if you can: adb can lose the link.

- Its `adbd` is old: no `exec-out`, no `reverse`, no `shell -T`. `push` and `forward` work.
- `adb shell` always acts as a terminal: lines end in `\r\n` and `ls` adds colour codes. Don't compare its output as it is: print a marker and look for that.
- `push` doesn't make a file runnable: `chmod 755` it, and use `/tmp`, which is gone after a restart.
- `adb forward` accepts a connection before anything listens on the device, then drops it. Let the program on the device send a byte first, and
  try again until it comes. It gives about 6 MB/s.
- A program that must outlive the cable has to ignore `SIGHUP`.
- `adb reconnect` can make the device disappear from `adb devices` while USB still sees it. `adb kill-server` and `adb start-server` brought it back.

## What's on the screen?

Always check this before the rest. `pidof nextui.elf` answers: the menu. Otherwise a pak or game is open, and `/tmp/next` names it.
If it isn't yours, leave it alone.

**The Developer or SSH Server pak on the screen doesn't mean the device is free**: tests run over SSH behind them, and your copying or screenshots
disturb a benchmark. `top -bn1 | head -15` shows what's working. Check again before each step, not once at the start.
When it is free: one press of B closes either, SSH stays on (tried with Developer), and you can start your pak. Start the same one again when you're done.

## Copy files

```sh
scripts/put_pak.sh HOST "My Tool.pak"               # all of it, to Tools/<platform>/
scripts/put_pak.sh HOST "My Tool.pak" mytool        # one file, also while it runs
scripts/put_pak.sh -e HOST TAG.pak                  # an emulator, to Emus/<platform>/
```

It asks NextUI for the platform, copies to a folder beside the old files, checks every file by md5, and only then moves them into place. A program
that's running goes on with the old file until it's started again. It says what is on the device's screen, and stops when that's another pak or a
game, or when Developer is open and the CPU is busy (`-f` copies anyway).

By hand: TrimUI has no `scp` or `sftp`, so stream (`tar -cf - . | ssh root@HOST 'tar -xf - -C DIR'`), and replace a file with
`cat > x.new`, `md5sum`, then `mv x.new x`.

- Writing straight into a running program fails (`Text file busy`) or crashes it.
- Wi-Fi gives 50-370 KB/s here. Big files go faster with the card in a computer.
- From a Mac: `COPYFILE_DISABLE=1 tar --no-xattrs ...`, or the card fills with `._*` files, which NextUI and cores may read as games.
- FAT and exFAT have no permission bits or links. Don't ship symlinks in a pak.

## Start a pak

```sh
ssh root@HOST "sh -s -- 'My Tool'" < scripts/start_pak.sh
```

It does what the menu does: writes `'<path>/launch.sh'` to `/tmp/next` and ends `nextui.elf`, whose loop then starts the pak with the right environment.
It refuses when something else is open. Settings for the pak's environment go after the name: `sh -s -- 'My Tool' MYTOOL_IDLE=15`.

**Don't leave NextUI's menu open during a remote test.** It puts the device to sleep after a while, and only a press on the device wakes it. Closing a pak, a crash and
an idle exit all end in the menu, so start the next pak in the same command, and finish with Developer open.

To run a program straight from SSH, end nothing and set the environment first. The probe prints the values NextUI uses:

```sh
export PLATFORM=tg5040 DEVICE=brick SDCARD_PATH=/mnt/SDCARD SYSTEM_PATH=/mnt/SDCARD/.system/tg5040
export USERDATA_PATH=/mnt/SDCARD/.userdata/tg5040 LOGS_PATH=/mnt/SDCARD/.userdata/tg5040/logs
export PATH="$SYSTEM_PATH/bin:/usr/trimui/bin:$PATH" LD_LIBRARY_PATH="$SYSTEM_PATH/lib:/usr/trimui/lib"
# h700 also needs
export SDL_VIDEODRIVER=mali SDL_AUDIODRIVER=alsa SDL_JOYSTICK_DISABLE_UDEV=1 SDL_HIDAPI_JOYSTICK_DISABLE_UDEV=1
export SDL_VIDEO_EGL_DRIVER=/usr/lib/libEGL.so SDL_VIDEO_GL_DRIVER=/usr/lib/libGLESv2.so
```

Two programs drawing at once fight over the screen and the buttons reach both. That's fine for a benchmark without a window, not for testing a pak.

## Screenshot

```sh
ssh root@HOST sh -s < scripts/fbgrab.sh > frame.fbgz && python3 scripts/fb2png.py frame.fbgz screen.png
```

Shows OpenGL and SDL output. Checked on a Brick and an RG35XX H. TrimUI also has `/usr/trimui/bin/fbscreencap file.png`.

- The framebuffer holds several frames; the script takes the one being shown.
- Drop the alpha channel: it's often 0, and the picture then looks empty.
- Video that a decoder puts on its own display layer isn't in the framebuffer.
- A screenshot shows what was drawn, not the backlight, tearing or the panel's colours.

## Press buttons

Build [press.c](../scripts/press.c) (the command is in it), copy it to `/tmp` under a name nobody else uses, then:

```sh
ssh root@HOST /tmp/my-press list                   # devices, and the codes this one has
ssh root@HOST /tmp/my-press down down 300 a        # numbers are waits in ms
ssh root@HOST /tmp/my-press -t 1200 select         # held for 1.2 s
```

- Buttons are named as printed. The tool finds the gamepad by name and knows TrimUI's and Anbernic's codes, which differ.
- Take a screenshot before and after each step and decide from it. A press that arrives during loading is lost.
- **B on a pak's first page closes it**, and A may delete, buy or send. Know the page before pressing.
- One press of MENU in a game opens its menu; power can't be simulated usefully.
- Don't press while a person is using the device.

## State

For use in a program, see [battery, card and CPU](hardware.md#battery-card-and-cpu).

```sh
for d in /sys/class/power_supply/*; do [ -f $d/capacity ] && cat $d/capacity $d/status; done     # the battery's name differs between devices
df -k /mnt/SDCARD
```

## Logs

`/mnt/SDCARD/.userdata/<platform>/logs/<Name>.txt`; for games `<TAG>.txt`; the menu's is `nextui.txt`. Kernel messages: `dmesg`
(it holds network names and addresses: don't paste it anywhere as it is).

Killed for memory: `dmesg | grep -i 'out of memory\|killed process'`. There is about 1 GB and no swap.

## Leave it as you found it

- After a test pak, remove `Tools/<platform>/<Name>.pak`, `.userdata/<platform>/<Name>/`, `logs/<Name>.txt` and `logs/<Name>.prev.txt`, and what you put in
  `/tmp`. A test emulator also leaves `Bios/TAG`, `Saves/TAG`, `Cheats/TAG`, its `Roms` folder, `.userdata/<platform>/TAG-<core>`,
  `.userdata/shared/TAG-<core>` and `.userdata/shared/.minui/TAG`. Look inside before you delete: only what your test made.
- A program ended with `kill -9` may leave things behind: LEDs, the CPU's speed, or `keymon.elf` stopped (`minui-presenter` pauses it). If
  the volume keys are dead: `kill -CONT $(pidof keymon.elf)`.
- A search like `pgrep -f mytool` over SSH finds its own shell. Use `pidof mytool`.
- Don't `grep -r` in `/tmp` on TrimUI: it waits for ever on a pipe there (`/tmp/.mtp_fifo`).

## Turn off

```sh
scripts/hssh.sh HOST sh -s < scripts/power_off.sh
```

It refuses while a pak or game is open. Otherwise it stops Syncthing, writes everything to the card, and has NextUI unmount it and turn off.
Left awake after testing, the battery runs flat and the power goes in the middle of a write.
Never cut the power or pull the card while it's on. Turning off means someone has to turn it on again by hand: ask.
