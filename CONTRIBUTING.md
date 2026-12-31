# Contributing

- Pak development only: no themes, overlays, shaders, PortMaster or game ports, or building NextUI itself.
- Only what you have seen on a device or read in the source. Say which, and name the device and NextUI version.
- Correct the text that's wrong instead of adding a note beside it. Keep it as short as the rest.
- No addresses, network names, serials, tokens or accounts. [probe_nextui.sh](skills/nextui-development/scripts/probe_nextui.sh) leaves them out; read its output before you post it.
- For a new device, open an issue with the probe's output and, if you can, `press list` from [press.c](skills/nextui-development/scripts/press.c).
- Run `python3 tools/validate_skill.py` before a pull request.
