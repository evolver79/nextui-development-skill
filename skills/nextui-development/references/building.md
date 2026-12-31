# Building

One arm64 binary can run on tg5040 and h700 if it's built against an old glibc and brings its own libraries.

## The build image

Debian bullseye (glibc 2.31) in Docker, cross-compiling from x86_64. The Brick has glibc 2.33, h700's Base OS 2.35. Built on a newer
Debian or Ubuntu, a program stops with `version 'GLIBC_2.3x' not found`.

Bullseye has moved to Debian's archive, so its package sources must be changed:
[Dockerfile](../assets/pak-template/build/Dockerfile) in the template does that.

```sh
docker build -t my-pak-build build
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/w" -w /w my-pak-build make
```

On an arm64 computer (Apple M-series), or for small C code anywhere, `docker run --platform linux/arm64 debian:bullseye` and a normal `gcc` also
do. On x86_64 that needs QEMU and is slow. NextUI's own images are `ghcr.io/loveretro/tg5040-toolchain` (and `tg5050`, `h700`).

## What to link

| Library | How |
|---|---|
| libc, libm, pthread, dl, zlib | dynamic |
| SDL2 | dynamic: the device's own knows its screen and buttons |
| SDL2_ttf, SDL2_image, SDL2_mixer, FreeType, libpng, libjpeg | static |
| OpenSSL or mbedTLS, curl | static: tg5040 has OpenSSL 1.1, h700 has 3 |
| libstdc++, libgcc | `-static-libstdc++ -static-libgcc` |
| Vendor libraries (video decoder, ALSA) | `dlopen`, and go on without when missing |

With HTTPS linked statically, use [the device's certificates](hardware.md#secure-downloads).

- Flags: `-O2 -march=armv8-a -mtune=cortex-a53`. Nothing newer than ARMv8.0.
- Bullseye's SDL headers are 2.0.14: `SDL_RenderGeometry` and other later functions aren't there. Look them up with
  `dlsym` while running, and have a way without.
- Go: `CGO_ENABLED=1` in the same image. Rust: `aarch64-unknown-linux-gnu` with this image's linker, not a newer one.

Check every build before it goes to a device:

```sh
aarch64-linux-gnu-readelf -d app | grep NEEDED                                       # only what the table calls dynamic
aarch64-linux-gnu-objdump -T app | grep -o 'GLIBC_[0-9.]*' | sort -Vu | tail -1      # 2.31 or lower
```

## Try it without a device

- `qemu-aarch64 -L /usr/aarch64-linux-gnu app` runs it in the image.
- Give the app a mode that draws its pages to files, with `SDL_VIDEODRIVER=dummy` and SDL's software renderer, and the screen's size as an
  argument. The template's `shots.sh` does this, with NextUI's font if you give it. Look at 1024x768, 1280x720, 640x480, 720x480 and 720x720. This finds most layout mistakes in seconds.
- It says nothing about speed, buttons, sound or the GPU. Those need the device.

## Crashes

The devices have no `gdb`, and by default a crash leaves only `Segmentation fault` in the log. The template's `src/crash.c` writes the signal and the calls
that led to it, and `crash.sh` turns them into lines of code:

```
CRASH: signal 11 (SEGV) at address (nil)
open_thing at main.c:84
press at main.c:88
main at main.c:128
```

- **Install the handler after `SDL_Init`.** SDL has its own for the same signals and sends them on, so a handler from before sees SDL's signal and
  not the crash. Put SDL's back before you raise the signal again: it gives the console back.
- Ship the stripped program and keep the unstripped one from the same build (`build/mytool.debug`). Another build gives wrong lines.
- For a bug that's hard to find, build for the computer with `-fsanitize=address` and run its pages there.

## Toolkits others use

[gabagool](https://github.com/BrandonKowalski/gabagool) (Go; Pak Store is made with it), Apostrophe (C), and josegonzalez's
`minui-list`, `minui-presenter` and `minui-keyboard`, programs for paks written in shell. Ports of Linux games are mostly easier through PortMaster.
