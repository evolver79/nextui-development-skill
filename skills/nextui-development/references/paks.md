# Paks

A pak is a folder `Name.pak` with an executable `launch.sh`. On the card:

- Tool: `Tools/<platform>/Name.pak/`. The folder's name is what the menu shows.
- Emulator: `Emus/<platform>/TAG.pak/`, used for `Roms/Any Name (TAG)/`. Tags are capitals. A pak on the card is used
  before NextUI's own with the same tag.

## Start from a template

Both build in Docker and ran on a Brick as they are. Copy the folder, hidden files too (`cp -r`), out of the skill.

**[Tool](../assets/pak-template/):** replace `MyTool` and `mytool` in all files and in the `.pak` folder's name, then put your own list in `src/main.c`.

- `./shots.sh` draws every page as a PNG at all five screen sizes. Add your pages to it, and look at the pictures.
- `./package.sh` builds and makes `dist/MyTool.pak.zip`. Then [copy the pak to a device](device-access.md#copy-files) and start it.
- `./crash.sh LOG` turns a [crash in the log](building.md#crashes) into line numbers.
- It uses NextUI's own font (`.system/res/font1.ttf`, which has Chinese, Japanese and Korean too), so none is shipped.

**[Emulator](../assets/emulator-template/):** set the tag, the core's repository and commit in `core.conf`, `EMU_EXE` in `launch.sh`, the buttons in
`default.cfg`, and rename `TAG.pak`. `./package.sh` builds the core and stops if it needs a library the devices lack.
To try it, make `Roms/Any Name (TAG)/` with a game in it.

## A tool's launch.sh

```sh
#!/bin/sh
cd "$(dirname "$0")" || exit 1
mkdir -p "$USERDATA_PATH/My Tool"
[ -f "$SYSTEM_PATH/bin/governor.sh" ] && sh "$SYSTEM_PATH/bin/governor.sh" auto
LOG="$LOGS_PATH/My Tool.txt"
[ -f "$LOG" ] && mv "$LOG" "$LOGS_PATH/My Tool.prev.txt"
./mytool "$USERDATA_PATH/My Tool" "$PWD" > "$LOG" 2>&1
```

- Settings go under `$USERDATA_PATH/<Name>/`. The pak's own folder is replaced when it's updated.
- Keep the previous log: after a crash people open the pak again before they look, and the new log hides the crash.
- Quote every path: names have spaces.
- B on the first page should leave the pak.

## An emulator's launch.sh

With a libretro core, running in NextUI's own `minarch.elf` (gives sleep, save states, resume and the in-game menu):

```sh
#!/bin/sh
EMU_EXE=mycore                    # mycore_libretro.so
CORES_PATH=$(dirname "$0")        # leave this line out to use a core NextUI has
EMU_TAG=$(basename "$(dirname "$0")" .pak)
ROM="$1"
mkdir -p "$BIOS_PATH/$EMU_TAG" "$SAVES_PATH/$EMU_TAG" "$CHEATS_PATH/$EMU_TAG"
HOME="$USERDATA_PATH"
cd "$HOME"
minarch.elf "$CORES_PATH/${EMU_EXE}_libretro.so" "$ROM" > "$LOGS_PATH/$EMU_TAG.txt" 2>&1
```

NextUI's own examples end in `&> file`. That works on TrimUI and on h700's Base OS 1.5.4, but NextUI's `PAKS.md` warns that some Anbernic
shells don't know it: `> file 2>&1` is safe.

What minarch does with a core:

- **Pixel formats: XRGB8888 and RGB565 only.** A core that uses 0RGB1555 gives a black screen: change the core.
- **No OpenGL cores.** In v6.15 it answers yes to `SET_HW_RENDER`, but NextUI's own `PAKS.md` says those cores aren't supported.
- It doesn't pick a controller type: the core's default is used.
- Messages from the core (`SET_MESSAGE`) go to the log, not the screen. Draw "BIOS missing" yourself, or people see only a black screen.
- Settings are kept in `.userdata/<platform>/<TAG>-<core>/`, save states in `.userdata/shared/<TAG>-<core>/`.
- `default.cfg` in the pak has the defaults; `default-<device>.cfg` is used for one device. Set things up on the device, choose
  Save for Console, and copy the file it wrote, `minarch-<device>.cfg` (such as `minarch-brick.cfg`). `-` before an option's name sets and hides it. `bind A Button = A`
  binds a button; `NONE:X` leaves it unbound, with X as the core's default.
- Cores from the libretro buildbot (aarch64) work if they need nothing beyond libc, libm and glibc 2.31. Those that link `libGL.so.1` don't load.

A standalone emulator gets no sleep, no resume and no in-game menu from NextUI. Prefer a core when there is a good one.

## pak.json

In the root of the repository:

```json
{
  "name": "My Tool",
  "version": "v1.0.0",
  "type": "TOOL",
  "description": "What it does, in a sentence.",
  "author": "you",
  "repo_url": "https://github.com/you/nextui-mytool-pak",
  "release_filename": "MyTool.pak.zip",
  "changelog": { "v1.0.0": "First release." },
  "platforms": ["tg5040"]
}
```

All but `changelog` are required. `type` is `TOOL` or `EMU`; an `EMU`'s `name` is its tag. Optional: `screenshots` (paths in the
repository), `update_ignore` (files an update leaves alone), `previous_names`, `previous_repo_urls`,
`scripts` with `post_install`, `post_update` and `post_uninstall`.

List only platforms it has run on.

## Release and Pak Store

- **The zip holds the pak's files at its root**, not a `.pak` folder.
- The GitHub release's tag is the same as `version` in `pak.json` (`vX.Y.Z`), and has a file named as `release_filename`.
  If one of them is off, the update fails for everyone who has the pak.
- **Keep each part of the version to one digit.** The store compares versions correctly, but sorts the changelog as text, so
  v1.10.0 is shown under v1.9.0 (`ui/pak_info.go`). After v1.9 comes v2.0.
- The store reads the changelog on the device: write it for people who use the pak.
- Order: change `version` and `changelog`, build, test on a device, commit, tag, push, release. The template's workflow stops if tag and version differ.
- Check before: on `main`, nothing uncommitted, not behind GitHub, the tag doesn't exist, a version number in the code matches too. After: the file is
  on the release (`gh release view vX.Y.Z --json assets`).
- New paks: the [submission form](https://github.com/LoveRetro/nextui-pak-store/issues/new?template=new-pak-submission.yml) in a browser.
  An issue made with `gh` or the API misses the label that starts the check. Someone then reviews it by hand.
- Later releases need no submission: the store finds them.
- What's installed is recorded in `.userdata/<platform>/nextui-pak-store/pak-store.db`. A pak copied by hand isn't in it.

Publishing, tagging and submitting are the user's decisions. Ask first.
