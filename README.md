# NextUI development skill

An [Agent Skill](https://agentskills.io/specification) that teaches a coding agent (Claude Code, Codex and others) to make paks and native apps for
[NextUI](https://github.com/LoveRetro/NextUI) on TrimUI and Anbernic handhelds: how NextUI starts things, what each device has and lacks, how to build,
copy, start, look at the screen, press buttons, and release to Pak Store.

| Devices | Platform | How sure |
|---|---|---|
| TrimUI Brick | `tg5040` | measured on the device; both templates tried on it |
| TrimUI Brick Hammer, Brick Pro, Smart Pro | `tg5040` | same platform; the differences are from NextUI's source |
| Anbernic RG35XX H | `h700` | measured on the device; both templates tried on it |
| Other Anbernic H700 models (RG28XX, RG34XX, RG35XX, RG40XX, RG CubeXX) | `h700` | same platform; the differences are from NextUI's source |
| TrimUI Smart Pro S | `tg5050` | from the source only |

It's about developing paks. Themes, overlays, shaders, PortMaster and game ports, and building NextUI itself are left out on purpose.

## Install

With the [skills CLI](https://github.com/vercel-labs/skills):

```sh
npx skills add evolver79/nextui-development-skill --skill nextui-development
```

Or link a checkout, so that corrections go straight into the repository:

```sh
git clone https://github.com/evolver79/nextui-development-skill.git
mkdir -p ~/.claude/skills
ln -s "$PWD/nextui-development-skill/skills/nextui-development" ~/.claude/skills/nextui-development
```

The agent picks it up by itself when the work is about NextUI, or by name: `/nextui-development`.

## What's in it

- [SKILL.md](skills/nextui-development/SKILL.md): the rules that prevent most mistakes, and which page to read for what.
- [references](skills/nextui-development/references): devices, NextUI, paks, building, working on a device, hardware, troubleshooting. Readable by people too.
- [scripts](skills/nextui-development/scripts): making a new pak, finding and logging in to a device, a read-only report, copying and starting a pak, screenshots, pressing buttons, turning off.
- [pak template](skills/nextui-development/assets/pak-template): a small SDL2 app with a list, saving, crash reports, page pictures, Docker build, packaging and release workflow.
- [emulator template](skills/nextui-development/assets/emulator-template): builds a libretro core and packs it.

You need SSH to the device, and Python 3 and Docker on the computer.

## Corrections

NextUI changes monthly, and only two devices were at hand. If something is wrong or your device is missing, open an issue or pull request: see
[CONTRIBUTING.md](CONTRIBUTING.md).

## How it was made

Written with an LLM (Claude), from work on published paks (Kino, Tuner, Musicdisk and others), NextUI's source, and measurements on real devices. The form is inspired by
[sbc-handheld-development-skill](https://github.com/Producdevity/sbc-handheld-development-skill), which covers muOS, KNULLI, ROCKNIX and PortMaster.
Not affiliated with NextUI, TrimUI or Anbernic. MIT licence.
