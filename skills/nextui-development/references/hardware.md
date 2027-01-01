# Screen, buttons, sound, lights, video

Tried on a Brick (tg5040) and an RG35XX H (h700) unless it says otherwise.

## Screen and SDL

- Ask SDL for the size and open one full-screen window. Use the accelerated renderer (OpenGL ES 2) with vsync.
- `SDL_RenderGeometry` is newer (2.0.18) than Debian bullseye's headers (2.0.14), but the devices have it: declare it yourself as a weak symbol. Glowing lines drawn as
  thin textured ribbons are cheap: a Brick held 60 frames a second at 1024x768 with rings, 50 small glows and a few large see-through layers.
- Making a text texture with a blurred glow during an animation came with hitches of 40-60 ms on a Brick. Make digits and fixed words at the start.
- TrimUI's SDL has no `dummy` video driver, so a program can't be tried over SSH without the screen. Give it a mode that needs no video.
- About 60 Hz, but not exactly: 60.23 measured on the Brick, 62.95 for tg5050 in NextUI's source. Time animations by the clock, not by frames.
- **On h700, vsync is uneven.** With `SDL_RENDERER_PRESENTVSYNC`, frames on an RG35XX H came 0.1 to 33 ms apart: mostly 60 a second on average, but one test
  program got 85-135. `FBIO_WAITFORVSYNC` returns at once. Move things by the clock, never by counting frames, and draw at most every 16 ms. On the Brick vsync works.
- Draw only when something changes. A still page drawn 60 times a second is the most common reason a pak eats battery.
- Video: upload YUV and let the GPU convert (`SDL_UpdateYUVTexture`). HD is BT.709; SDL picks BT.601 unless told.
- **PowerVR (tg5040) may eat hundreds of MB** by recompiling shaders in the background. Seen in a 3D game engine (602 MB, and 69 MB with the fix below); a
  plain SDL program stayed at 14 MB. A file `powervr.ini` in the folder the program is
  started from, with `[default]` and `ShaderRecompileEnable=0`, stops it. Memory in use: `/sys/kernel/debug/pvr/driver_stats`.

### Backlight

Off and on, keeping the program running: `ioctl` on `/dev/disp`, `0x102` to set and `0x103` to read, with
`unsigned long p[4] = {0, value, 0, 0}`. The value is 0-255, and reading returns it as `ioctl`'s own result. Save it first and put it back on every
way out, also in a signal handler. Tried on a Brick (NextUI 20261013) during a game:

- At 0 the game keeps drawing, and `/dev/fb0` can still be read.
- A signal handler doesn't help against `kill -9`. Write the old value to a file in `/tmp` before turning the light off, so the next start can put it back.
- When a computer controls it, let silence turn the light on: a small program on the device that puts it back when the connection closes or nothing
  has been heard for 3 seconds. That also covers a lost USB link, where no cleanup command gets through.
- Only put it back if it still reads 0. Otherwise something else has changed it meanwhile.

### Reading the screen many times a second

Measured on a Brick, 1024x768:

- `pread` from `/dev/fb0` takes 5-12 ms a picture, `mmap` and `memcpy` about 40: the mapping isn't cached.
- Programs flip pages. Ask for `yoffset` (`FBIOGET_VSCREENINFO`) before each picture and read from there. Read right at the flip: the page is finished
  then, and stays untouched for 16.6 ms. Seen in Game Boy and arcade (FBN) games, NextUI's menu and Tuner.
- That `ioctl` blocks while a program waits for the display, and returns right at the flip. So it's also the way to wait for the next picture, but
  don't use it to check the time in between.
- The hardware H.264 encoder can read the screen without a copy. `ioctl(fb0, _IOR('F', 0x21, struct { uint32_t fd, flags; }), &d)` gives a dma-buf
  of the whole screen memory (64 MB, all pages). Give its fd to `VideoEncoderGetVeIommuAddr` after `VideoEncInit`, and use that address plus
  `yoffset * line_length` as `pAddrPhyY`, with `AddOneInputBuffer` but no allocated input buffer. Capturing at 60 fps then took 3% of a core instead of 31%.
- Stop a program that uses the encoder between two pictures: handle `SIGTERM`. Killed in the middle, it leaves `VE: release lost-lock` in `dmesg`.
- Games flip 60 times a second even when nothing moves. NextUI's menu stops flipping when it's still.
- The A133 also encodes H.264 in hardware (`libvencoder`): about 5 ms a picture, 60 a second while a game runs. The framebuffer's format is
  `VENC_PIXEL_ARGB` to the encoder; `VENC_PIXEL_BGRA` swaps red and blue.

## Buttons

Names in code don't match what's printed. The same press has a different name in every layer:

| Printed | SDL GameController | SDL joystick | evdev tg5040 | evdev h700 |
|---|---|---|---|---|
| A (right) | `B` | 1 | 305 | 304 |
| B (bottom) | `A` | 0 | 304 | 305 |
| X (top) | `Y` | 3 | 308 | 307 |
| Y (left) | `X` | 2 | 307 | 306 |
| L1, R1 | shoulders | 4, 5 | 310, 311 | 308, 309 |
| SELECT, START, MENU | `BACK` `START` `GUIDE` | 6, 7, 8 | 314, 315, 316 | 310, 311, 312 |
| L2, R2 | trigger **axes** | axes 2, 5 | `ABS_Z`, `ABS_RZ` | 314, 315 |
| L3, R3 | stick buttons | 9, 10 | 317, 318 | 313, 316 |
| D-pad | d-pad | hat 0 | `ABS_HAT0X/Y` | `ABS_HAT0X/Y` |

- Use SDL's GameController: it's the same on both. The table was checked
  by sending every button on a Brick and an RG35XX H to a program using the device's SDL. NextUI's SDL on h700 (2.28.5) gives the same numbers as
  TrimUI's (2.30.8); an SDL built into your program may not. Below SDL, in evdev, the codes differ.
- Volume on the Brick comes from the gamepad too: 115 up, 114 down. Power is a device of its own, `axp2202-pek`, code 116, on both.
- On the Brick, L3 and R3 are the two function buttons on top (F1, F2). It has no sticks.
- The gamepad is `TRIMUI Player1` (event3 on the Brick) or `ANBERNIC-keys` (event1). Look for the name: numbers change. SDL calls
  TrimUI's `Xbox 360 Controller`, so its name doesn't tell the built-in buttons from a Bluetooth pad.
- `keymon` reads the same events. MENU+volume and SELECT+volume are taken: see [NextUI](nextui.md#sleep-and-power).
- Repeat for a held D-pad is up to the program: SDL sends one press.
- Bluetooth pads appear as more devices while running, and go away and come back when they're turned off and on. Handle `SDL_CONTROLLERDEVICEADDED` and
  `SDL_CONTROLLERDEVICEREMOVED`.
- **A and B can be swapped on a Bluetooth pad.** Tried with an 8BitDo SN30 Pro (Android mode, START+B) on a Brick: SDL calls its printed A `A`, but the Brick's printed
  A `B`. X and Y the same way. So "SDL's `B` means OK" is right for the built-in buttons and wrong for this pad. NextUI's own menu has the same swap: B on the
  pad opens. To follow the print, look at which controller the event came from (`cbutton.which`). SDL's joystick numbers differ too (L1 is 6, not 4): use GameController.
- That pad sends about 65 reports a second with nobody touching it. SDL filters them out; a program reading `/dev/input` itself must compare values, or
  it never looks idle.
- If pairing in NextUI's settings seems to fail: this pad paired, lost the connection at once, and `bluetoothctl connect <address>` then worked. After that it
  connects by itself when it's turned on.
- Rumble on tg5040 is a GPIO (227), not SDL rumble.

## Sound

- 48000 Hz, 16 bit, stereo fits everywhere.
- **tg5040:** the default device goes through a mixer that adds about 30 ms, whatever buffer you ask for. For instruments and rhythm games
  open `hw:audiocodec,0`: periods of 64-128 frames (3-5 ms) ran clean. The volume keys still work, but Bluetooth sound doesn't. It's busy while
  another program has it, so fall back to the default.
- **h700:** the default device is the hardware itself. Good: periods of 64 frames ran clean on it, nothing special needed. Bad: no rate conversion. 48000,
  44100 and 32000 work; asked for 32728 it gives 32000 or an error, so check the rate you got. Resample, or open `plughw:audiocodec,0`.
- Bluetooth is set up by NextUI in `$USERDATA_PATH/.asoundrc`: use the default device to follow it.
- **Brick, capturing what plays:** the kernel has no `snd-aloop`, but the playback buffer can be read through `/dev/mem`, without touching the program that
  plays. The DMA controller at `0x03002000` has 8 channels from `+0x100`, `0x40` apart; the one with destination (`+0x14`) `0x05096020` is the sound, and
  its source (`+0x10`) is the exact position. Subtract `hw_ptr % buffer_size * 4` (from `/proc/asound/card0/pcm0p/sub0/status`) to get the start, on a
  page boundary. Read ahead of the position: played sound is wiped. At the end of the buffer the source is outside it for a moment.
- **Brick, silent speaker:** turn off the mixer's `HpSpeaker Switch` only. With `Headphone Switch` off too, `hw_ptr` stops, and so does any program
  that waits for its sound to play. NextUI itself uses `DAC volume`, which doesn't change what's in the buffer.
- The user's volume is NextUI's. Don't change the mixer; have a volume of your own inside the app if it needs one.

## LEDs (tg5040)

`/sys/class/led_anim/`. Zones on the Brick: `f1`, `f2` (function buttons), `m` (top bar), `lr` (shoulders). Smart Pro: `l`, `r` (stick rings), `m` (logo).

```sh
cd /sys/class/led_anim
echo 'FF6600 ' > effect_rgb_hex_m      # with a space at the end
echo 1000 > effect_duration_m
echo -1 > effect_cycles_m              # -1: for ever
echo 4 > effect_m                      # starts it. 0 stops (see below), 1 linear, 2 breathe, 3 sniff, 4 still, 5-7 blink
```

- **Effect 0 doesn't turn the light off: it freezes the last colour** (seen on a Brick, while every file read back as "off"). Go dark first: `000000 ` as the colour with
  effect 4, wait half a second, then 0. Do the same before putting the old values back.
- Brightness: `max_scale` (top), `max_scale_f1f2`, `max_scale_lr`, 0-100. Read them first and put them back.
- `frame_hex` sets every LED by itself. The Brick has 14: 0-7 the bar from left, 8 F2, 9 F1, 10 L1, 11 L2, 12 R2, 13 R1 (the driver's own help says 23).
  The second write hangs unless `effect_enable` is set to 1 and back to 0 in between. Write from a thread of its own.
- Read the zone's values first and write them back when the pak ends: they read back as they were set (tried on `m`). NextUI's settings are in `.userdata/shared/ledsettings*.txt`. The LED'oh! pak may be running
  and writing too.
- h700 has no `led_anim`.

## Hardware video decoding (tg5040)

The A133's decoder is used through Allwinner's CedarC libraries in the Brick's `/usr/lib` (`libvdecoder`, `libvideoengine`, `libVE`,
`libMemAdapter`, `libcdc_base`), loaded with `dlopen`. There's no V4L2 or VA-API.

- H.264 and 8-bit HEVC to 1080p: about 120 frames a second at 1080p for a fifth of a core. **No 10-bit.** One decoder at a time.
- There are no headers on the device that fit: structure offsets were found by experiment. Start from working code:
  [nextui-kino-pak, src/cedar](https://github.com/evolver79/nextui-kino-pak).
- `libVE` is built for Android and reads its stack guard from the program's thread-local memory (TLS + 0x28). That word must stay the same, so the
  program keeps a small `_Thread_local` array there. **Adding another `_Thread_local` variable, or a static library with one, moves it,
  and decoding silently falls back to software.** Check the TLS segment's size in the build.
- Always have software decoding to fall back on, and log which is in use.
- h700: we decode in software. Others have used the vendor's libraries there; we haven't checked.

## Battery, card and CPU

| Value | Where |
|---|---|
| Battery, percent | `capacity` in the folder under `/sys/class/power_supply/` that has one. `axp2202-battery` on the Brick; the name differs between devices, so look through them |
| Charging | `status` in the same folder: `Charging`, `Discharging`, `Not charging`, `Full` or `Unknown`. `Full` means plugged in and done |
| Card, free and total | `statvfs("/mnt/SDCARD")`: `f_bavail * f_frsize` and `f_blocks * f_frsize`. The same as `df` |
| CPU speed now | `/sys/devices/system/cpu/cpufreq/policy0/scaling_cur_freq`, in kHz. tg5050 has a second policy for its other cores |
| Temperature (read on a Brick) | `/sys/class/thermal/thermal_zone*`: `type` is the name (`cpu_thermal_zone`, `gpu_thermal_zone`, `ddr_thermal_zone`), `temp` is in thousandths of a degree. 46-49 °C in a Game Boy game while also encoding video |
| Battery temperature (read on a Brick) | `temp` in the battery's folder, in tenths of a degree |

Reading the CPU speed over SSH raises it. To compare it with a pak's number, load the device: `timeout 9 sh -c 'while :; do :; done'`, and both show the
top speed (1800 MHz with `auto` on tg5040).

Open and read them again each time, every few seconds at most: the CPU can't rest while a program keeps asking. A Bluetooth pad may show up as a power
supply too: `hid-<address>-battery`, on a Brick with no `scope` file and a `capacity` that can't be read. Skip names starting with `hid-`.

## Secure downloads

**On TrimUI, `curl` refuses every HTTPS site** (`unable to get local issuer certificate`): it looks for certificates in a folder that isn't indexed. The
file with them is there, at the same path on tg5040 and h700, so this works on both:

```sh
export CURL_CA_BUNDLE=/etc/ssl/certs/ca-certificates.crt
```

In a program, give libcurl that file as `CURLOPT_CAINFO`, or OpenSSL with `SSL_CTX_load_verify_locations`. Don't use `-k`, and don't use `wget` for anything
that matters: BusyBox's doesn't check certificates at all. Certificates also fail when the device's clock is wrong: check `date`.

**Older FFmpeg (5.1 and 6.1) doesn't check certificates unless told to**, with the options `tls_verify=1` and `ca_file`; 9.1 checks by itself. For mpv, set
`tls-verify=yes` and `tls-ca-file`.

For files, [the template's download.c](../assets/pak-template/src/download.c) runs the device's `curl` beside the program, so there's nothing to link:

- Save to a `.part` file and rename it when all has arrived. A lost connection then never leaves half a file under the real name.
- All of a file isn't the right file: a Wi-Fi login page answers with HTML and no error. If the pak keeps the old one for use without a connection, download to
  another name, read it, and only then replace the old one.
- `--connect-timeout 15 --speed-limit 1 --speed-time 20`: without them, `curl` waits for as long as a dead connection stays open.
- The server's error page arrives like a file: check the status, or use `-f`. With `-f`, TrimUI's older `curl` leaves `-D`'s file empty, so the status is gone.
- End it with the program, also when that crashes (`PR_SET_PDEATHSIG`).
- An unfinished `.part` stays after a crash; the next download to the same name removes it.

Tried on a Brick and an RG35XX H: a whole file, cancelling, leaving in the middle, a server that doesn't answer. In Docker also: cut off, stalled, 404, full card,
bad certificate, no size given.

Download on a thread of its own, to `x.part`, check the size, then rename. Show that it's working, and let B cancel.

## Wi-Fi state

`/sys/class/net/wlan0/operstate` says up or down on both. `iw` is on tg5040 only. After sleep the network takes some seconds to return: wait and try
again, and say so on the screen, before calling it an error.

Networks nearby, measured on a Brick: `iw dev wlan0 scan` takes 1.5-1.8 s, and `iw dev wlan0 scan freq 2412` (one channel) 0.15-0.2 s, so one network can be
followed several times a second. `last seen` gives each line's age: old ones are listed too. TrimUI's `iw` (4.3)
writes the strength oddly, as `-52.-86 dBm`: read the whole number and stop there. While a program scanned over and over, the device's own connection
nearly stopped, and SSH output came more than a minute late.

## Bluetooth signal (tg5040)

Measured on a Brick (NextUI 20261013, Bluetooth 4.1 chip, kernel 4.9) with a small static program on a raw HCI socket, beside `bluetoothd`. h700 isn't tried.

- `hciconfig`, `hcitool`, `btmon` and `bluetoothctl` are there. `btmon -w file` records what the chip really says: use it to check your own parsing.
- **Low energy adverts give a usable strength.** In one walk through a home, a gadget being approached went from -68 to -42 dBm, and those left behind fell from about -36 to
  -70. Turn off the duplicate filter in the scan. Expect 1-4 reports a second from a gadget, with gaps of 1-4 s.
- **Single readings jump by up to 30 dB**, also with everything still, and `btmon` shows the same. Take the median of the last seconds; never react to one reading.
- **A connected gadget reads 0.** `Read RSSI` (`hcitool rssi`) gave 0 for a connected pad in all of 744 readings, while the Brick was carried around the home and the pad stayed behind.
- **Low energy scan and classic inquiry share the radio.** With the scan listening 50 of every 60 ms, a 10 s inquiry took 35 s. Run one at a time.
- **Wi-Fi seems to suffer too.** With that scan running, pings were lost and a 1 MB copy over SSH stalled. Stop scanning when you don't need it, and quit the pak before you deploy.
- **No motion sensor or compass** on the Brick (nothing under `/sys/bus/iio`, no such input device), so a program can't know which way it's held or turned.
- Many gadgets have no name and change their address: don't save one as the way to know a gadget again.
