# Devices

`PLATFORM` is the folder name for paks; `DEVICE` tells the models apart. NextUI exports both.

| Device | PLATFORM | DEVICE | Screen (as SDL sees it) |
|---|---|---|---|
| TrimUI Brick, Brick Hammer | `tg5040` | `brick` | 1024x768, 3.2" |
| TrimUI Brick Pro | `tg5040` | `brickpro` | 1024x768 |
| TrimUI Smart Pro | `tg5040` | `smartpro` (also the fallback) | 1280x720 |
| TrimUI Smart Pro S | `tg5050` | `smartpros` | 1280x720 |
| Anbernic RG35XX Plus, 2024 | `h700` | `rg35xxplus` (also the fallback) | 640x480 |
| RG35XX H, SP, Pro; RG40XX H, V | `h700` | `rg35xxh` `rg35xxsp` `rg35xxpro` `rg40xxh` `rg40xxv` | 640x480 |
| RG28XX | `h700` | `rg28xx` | 640x480, turned with `SDL_ROTATION=1` |
| RG34XX, RG34XX SP, RG SP | `h700` | `rg34xx` `rg34xxsp` `rgsp` | 720x480 |
| RG CubeXX | `h700` | `rgcubexx` | 720x720 |

From NextUI's source, commit b6ec134 (2026-11-12). HDMI on h700 is 1280x720. **Not supported by NextUI:** the first TrimUI Smart
(Model S; MinUI calls it `trimui`), the RG35XX with an Actions chip (2022). Pak Store also knows `my355` (Miyoo Flip).

Don't switch on `DEVICE` for the layout: ask SDL for the screen size, and design for 4:3, 3:2, 16:9 and 1:1.
The Brick has about 400 pixels per inch, so text under 22-24 px is too small to read there.

## tg5040: measured on a Brick

NextUI-20261013-0, TrimUI firmware 1.0.6, 2026-12-31.

- Allwinner A133, 4 Cortex-A53 at 408-2000 MHz, about 975 MB RAM, no swap. Kernel 4.9.191.
- ARMv8.0: no LSE atomics, no dot product. `-march=armv8.1-a` or newer crashes with an illegal instruction.
- PowerVR GE8300, OpenGL ES 3.2. No desktop OpenGL (`libGL.so.1`), a Vulkan loader but no driver file for it in the usual places, no libdrm.
- glibc 2.33, libstdc++ 6.0.28. SDL 2.30.8 with SDL2_ttf 2.0.15, SDL2_image and SDL2_mixer in `/usr/trimui/lib`. OpenSSL 1.1, libcurl 4, ncurses 5.
- Has `curl wget unzip tar amixer aplay iw timeout strings`. Has **no** `scp sftp-server rsync python3 perl gdb strace evtest ldd`.
- The Smart Pro has the same chip and firmware family. Its panel is really 720x1280 on its side, so a framebuffer capture there may need turning.

## h700: measured on an RG35XX H

Same NextUI version, on Base OS 1.5.4, 2026-12-31.

- Allwinner H700 (the device tree says `h616`), 4 Cortex-A53 at 480-1512 MHz, about 973 MB RAM. Kernel 4.9.170.
- Mali-G31, OpenGL ES through the framebuffer driver (`SDL_VIDEODRIVER=mali`).
- glibc 2.35. SDL2 (2.28.5), SDL2_ttf and SDL2_image come from NextUI (`.system/h700/lib`); **no SDL2_mixer**.
- **OpenSSL 3, not 1.1. No libcurl.** NextUI brings a `curl` program and sets `CURL_CA_BUNDLE`. No ncurses 5.
- Has `scp` and `evtest`. Has no bash, `iw`, `python3` or LED driver.
- No udev: NextUI sets `SDL_JOYSTICK_DISABLE_UDEV=1`, without which SDL finds no gamepad.
- `/mnt/SDCARD` is a link to `/mnt/sdcard`. The card is usually FAT32: no file over 4 GB, and file times are to 2 seconds.

A binary that links OpenSSL, curl or SDL2_mixer from one platform doesn't start on the other. Built as in
[building.md](building.md), one binary runs on both.

## tg5050: from source only

Two clusters of Cortex-A55; NextUI leaves cores 0, 1 and 4 on: 408-1416 MHz and 408-2160 MHz. Has a fan. A pak that pins threads or
reads `cpufreq/policy0` alone is wrong here. Nothing in this skill has been tried on it.
