# Symptom, cause, what to do

Start with the log in `.userdata/<platform>/logs/`, and the free space on the card (`df -k /mnt/SDCARD`).

## A pak

| You see | Likely cause | Do |
|---|---|---|
| Back in the menu at once, nothing in the log | `launch.sh` has Windows line ends, no `#!/bin/sh`, or the pak is one folder too deep | `head -1 launch.sh \| od -c`; `launch.sh` must be directly in `Name.pak/` |
| `not found` for a program that's there | Built for another CPU or libc (32-bit, musl) | `file app`: must be arm64, `/lib/ld-linux-aarch64.so.1` |
| `GLIBC_2.3x not found` | Built on a too new system | [Build on bullseye](building.md) |
| `libssl.so.1.1` / `libcurl` / `libSDL2_mixer: cannot open` | Works on TrimUI, missing on h700 | Link it statically |
| `Illegal instruction` | Built for ARMv8.1 or newer | `-march=armv8-a` |
| `syntax error: unexpected "("`, `shopt: not found` | Bash in a BusyBox shell (`/bin/bash` on TrimUI is BusyBox too) | Plain `sh`: no arrays |
| No buttons on h700 | udev is off and SDL waits for it | Start it from NextUI, or set `SDL_JOYSTICK_DISABLE_UDEV=1` |
| A and B swapped | SDL names are Xbox positions | [Table](hardware.md#buttons) |
| Works from the menu, not from SSH | NextUI's environment is missing | [Set it](device-access.md#start-a-pak) |
| Not in the menu | Wrong platform folder; for a system: no games yet | `Tools/<platform>/`, `Roms/Name (TAG)/` |
| Gone after an update | It was in `.system` | Put it in `Tools` or `Emus` |
| Slow or warm on a still page | Draws all the time, or still at top speed | Draw on change; `governor.sh auto` |
| `curl`: `unable to get local issuer certificate` | TrimUI's `curl` doesn't find the certificates | [One line](hardware.md#secure-downloads) |
| A program won't end with `killall` | SDL catches the signal | `killall -9`, or handle `SDL_QUIT` |
| Memory grows until it's killed, with OpenGL (tg5040) | PowerVR recompiles shaders | [`powervr.ini`](hardware.md#screen-and-sdl) |
| `Segmentation fault` and nothing else | A crash without a report | [Crash reports](building.md#crashes) |
| Volume or brightness jumps when it starts | The program sets its own | `syncsettings.elf &` before it |
| Volume keys dead after a test, or after a pak closed by itself | `keymon.elf` was left stopped, often by `minui-presenter` | `kill -CONT $(pidof keymon.elf)` |
| Battery empty overnight | Standalone paks never sleep | [Idle handling](nextui.md#sleep-and-power) |
| On the computer: `AddressSanitizer:DEADLYSIGNAL` over and over, only on some runs | An older GCC's checker (Debian bookworm's 12) and a newer kernel's random addresses. An empty program did it 12 times in 40 | `setarch -R ./program`; in Docker also `--security-opt seccomp=unconfined`. 0 in 40 then |

## An emulator

| You see | Likely cause | Do |
|---|---|---|
| Black screen, sound plays | The core uses 0RGB1555 or OpenGL | Read the log for the pixel format; change the core |
| Black screen, nothing | BIOS missing, and the message is only in the log | `Bios/<TAG>/`: names and capitals must be exact |
| `libGL.so.1: cannot open` | Desktop build of the core | Build it without OpenGL |
| Settings from `default.cfg` ignored | The user has saved settings for the console | Look in `.userdata/<platform>/<TAG>-<core>/`; ask before moving it |

## The device

**Black screen, but SSH answers.** The card has been mounted read-only after file system damage. NextUI can't write its log, so its menu never starts.

```sh
mount | grep mmcblk          # ro instead of rw
dmesg | grep -i 'exfat\|fat-fs'
```

Don't remount it writable: that makes it worse. A power cut during a write is the usual cause. Turn off, put the card in a computer, and:

1. **Copy `Saves` and `.userdata` first** (saves, save states, settings). Paks and games can be copied again. If files fail to read, copy the whole card to
   an image before anything else: a repair can remove what it can't make sense of.
2. Look without changing, with the card unmounted but not ejected. Make sure it's the card, never the computer's own disk (`diskutil list`, `lsblk`).
   macOS: `sudo fsck_exfat -n /dev/rdiskNsM` (`fsck_msdos` for FAT32). Linux: `sudo fsck.exfat -n /dev/sdXN` (`fsck.vfat -n`).
3. Repair with `-y` in place of `-n`, only when the user has agreed. On Windows, `chkdsk X: /f`.
4. Look again. If there are still errors, or they return after some days, the card is worn out: format or replace it.

**No SSH.** Asleep, the SSH pak is closed, a new address, or Wi-Fi is off.

**A copy stops at 4 GB.** The card is FAT32. Format it exFAT if the device reads that (the Brick does), or split the file.

**A file seems changed after every sync (h700).** FAT rounds times down to 2 seconds. Compare size, and times with 2 seconds' slack.

**Pak Store can't update a pak.** The release's tag, `version` and `release_filename` don't match, or the zip has the `.pak` folder inside it.
