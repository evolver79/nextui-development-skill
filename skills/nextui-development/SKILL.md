---
name: nextui-development
description: Build, port, debug, test and release paks and native apps for NextUI on TrimUI Brick, Brick Pro, Smart Pro, Smart Pro S (tg5040, tg5050) and Anbernic RG28XX/34XX/35XX/40XX/CubeXX (h700) handhelds. Use for launch.sh, minarch and libretro cores, cross-compiling for these devices, SSH deployment, screenshots and button presses on the device, buttons, LEDs, audio latency, video decoding, sleep, SD card trouble and Pak Store releases.
license: MIT
---

# NextUI development

NextUI is a launcher and libretro frontend (a MinUI fork) that runs from the SD card. Programs for it are *paks*: folders
ending in `.pak` with a `launch.sh`. The devices are small Linux arm64 boards with BusyBox, no package manager and few libraries.

What's written here was read in NextUI's source or measured on a device, and says which where it matters. NextUI changes
monthly: when the device and this text disagree, the device is right.

This is about developing paks. Not covered: themes, overlays, shaders, PortMaster and game ports, and building NextUI itself.

## First

1. Read the project's own notes, build scripts and deploy tool, and use those before the scripts here. If a `brick` command
   is on the PATH (a deploy tool for these handhelds), prefer it for copying, starting, logs and screenshots.
2. Find out which device it is, its platform, and what's running on it:
   `scripts/hssh.sh HOST sh -s < scripts/probe_nextui.sh` (read-only, no private data in the output). `hssh.sh` logs in with the
   device's default password, `tina`; for h700 put `HANDHELD_PW=root` in front ([more](references/device-access.md#ssh)).
3. Read only the reference that fits the task.

| Task | Read |
|---|---|
| Which device, screen size, CPU, libraries | [devices.md](references/devices.md) |
| How NextUI starts things, variables, folders, hooks, menu, sleep, CPU speed | [nextui.md](references/nextui.md) |
| Write a tool or emulator pak, `pak.json`, release it, Pak Store | [paks.md](references/paks.md) |
| Compile for the device | [building.md](references/building.md) |
| SSH, adb over USB, find the device, copy files, start a pak, screenshot, press buttons, logs, turn off | [device-access.md](references/device-access.md) |
| Screen, SDL, buttons, sound, LEDs, video decoder, battery values, HTTPS, Wi-Fi, Bluetooth signal | [hardware.md](references/hardware.md) |
| Something is broken | [troubleshooting.md](references/troubleshooting.md) |

New tool: `scripts/new_pak.sh "Pak Name"` copies [assets/pak-template](assets/pak-template/): a scrolling list and a page in C with SDL2, sized for every screen, with crash reports,
pictures of each page without a device, and packaging. New emulator: [assets/emulator-template](assets/emulator-template/): builds a libretro
core and packs it. [Step by step](references/paks.md#your-first-tool).

## Rules that prevent most mistakes

- **Never put anything in `/mnt/SDCARD/.system`.** Every NextUI update replaces it. Paks go in `Tools/<platform>/` or `Emus/<platform>/`.
- **BusyBox `sh`, not bash.** On TrimUI `/bin/bash` is BusyBox too, on h700 there is none. No arrays and no `shopt`. `[[` and
  `&>` work in today's versions (TrimUI 1.0.6, Base OS 1.5.4), but `[` and `> file 2>&1` work everywhere.
- **Only SDL2, libc and zlib can be expected on every device.** Link the rest statically, against glibc 2.31 or older.
- **Printed A is SDL's B**, and X/Y are swapped too. A Bluetooth pad may be the other way round. Check a press on the device, not only on a computer.
- **An SSH shell doesn't have NextUI's environment.** Start paks through NextUI ([how](references/device-access.md#start-a-pak)), or set
  the variables yourself.
- **Replace a running program by renaming**, never by writing into it: copy as `x.new`, then `mv x.new x`.
- **Paks start at the top CPU speed.** Call `governor.sh auto` in `launch.sh` unless the pak needs it all.
- **Nothing sleeps while a standalone pak is open.** Handle idle time yourself if the pak can be left open.

## The device belongs to someone

- Look at what is open before you deploy, press buttons or start something, **and again before each step**: another person or session may have
  started something since. Don't end a game or pak you didn't start: progress is lost.
- Saves, `Roms`, `Bios` and `.userdata` are the user's. Back up before you change them; never clean up there on your own.
- `minuisettings.txt` holds the RetroAchievements token, and `wpa_supplicant.conf` the Wi-Fi password. Don't print them.
  Keep addresses, tokens and network names out of logs, which people post in public.
- Turn the device off properly ([how](references/device-access.md#turn-off)). Power cut during a write damages the card.

## Say what was tested

"It builds", "it runs in emulation", "it starts from NextUI's menu", "the screenshot is right" and "a person held it and played" are
different results. Name the device, the NextUI version and which of them you have. The Brick working says nothing about the
Smart Pro's screen, or about h700's libraries, buttons and sound.

If you find a fact here that's wrong or missing, tell the user and offer the correction as text for the repository.
