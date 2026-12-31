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

With HTTPS linked statically, ship a CA bundle in the pak or find the device's own.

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
- Give the app a mode that draws its pages to files (`--shots DIR`) with `SDL_VIDEODRIVER=dummy` and SDL's software renderer, and a
  variable for the screen size. Look at 1024x768, 1280x720, 640x480, 720x480 and 720x720. This finds most layout mistakes in seconds.
- It says nothing about speed, buttons, sound or the GPU. Those need the device.

## Toolkits others use

[gabagool](https://github.com/BrandonKowalski/gabagool) (Go; Pak Store is made with it), Apostrophe (C), and josegonzalez's
`minui-list`, `minui-presenter` and `minui-keyboard`, programs for paks written in shell. Ports of Linux games are mostly easier through PortMaster.
