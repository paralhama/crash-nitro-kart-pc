# AGENTS.md — Crash Nitro Kart PC port

## What this repository is

A native PC port of **Crash Nitro Kart** (PlayStation 2, `SLUS-20649`) for
Windows.

It is not an emulator: the game's ELF is translated to C++ and compiled to x64
by [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp). The
runtime reimplements the PS2 hardware (GS, SPU, IOP) on top of Direct3D 12 /
Vulkan and the Windows audio stack.

This repository ships **only** the executable, DLLs, documentation and patches.
**No game file is included.** The player must provide their own ISO in
`PUT_ISO_HERE/`.

## Base and patches

- Engine: `ps2-native-recomp`, base commit **`4a9953e`**
  (`Leave out the flush of VU0 macro operands that the unit's own arithmetic wrote`).
- Port changes: `patches/cnk-port.patch`, only `host/` and `runtime/`.
- Cutscenes: the Sofdec player from upstream PR #207 is part of the engine
  build. The port ships them **off by default** and switches them at runtime:
  `runtime/src/disc.cpp::skip_cutscenes()` hides the `.sfd` files, and
  `host/main.cpp` sets it from the `cutscenes` line of `keys.ini` (older files
  say `movies`; both are read). There is no translation-time patch any more.
- Boot state: `host/boot_state.cpp` decodes a menu snapshot from the
  executable's trailing bytes, appended by `tools/embed_boot_state.py`; it is
  used only with cutscenes off and no save.

## Known limitations

- **Multiplayer is 2 players.** The port feeds the two PS2 controller ports
  directly. Players 3 and 4 need a multitap (a device on one controller port
  that multiplexes four pads), which the runtime does not emulate yet. A third
  or fourth controller is listed on the Controllers page but does not join the
  game.

## File map

| Path | What it is |
|---|---|
| `CrashNitroKart.exe` | ready-to-run executable (static build, no AVX2) |
| `dxcompiler.dll`, `dxil.dll` | DXC compiler for Direct3D 12 shaders |
| `controller.bmp` | picture used by the controllers page |
| `play.bat` | launcher: finds the ISO, starts the exe, shows errors in a console |
| `PUT_ISO_HERE/` | folder where the player puts the ISO |
| `patches/cnk-port.patch` | all port changes on top of the engine |
| `README.txt` | player instructions |
| `README.md` | project description |

## Build (Windows)

Requirements: Git, Python 3, CMake/Ninja, llvm-mingw and DXC. The engine's own
script downloads what is missing:

```sh
git clone https://github.com/exoteric33/ps2-native-recomp.git
cd ps2-native-recomp
git checkout 4a9953e
git apply /path/to/repo/patches/cnk-port.patch
bash scripts/setup.sh --native-only
bash scripts/port.sh cnk "/path/Crash Nitro Kart.iso" --native-only
bash scripts/pack_runner.sh cnk
```

The result is `build/pack-cnk/ps2run.exe`. For a release:

- set `PS2_AVX2=0` (the release must run on any x64 CPU);
- copy the executable as `CrashNitroKart.exe`;
- copy the DLLs produced by `pack_runner.sh` next to it;
- append the built-in menu state:
  `python tools/embed_boot_state.py --exe CrashNitroKart.exe --blob work/boot_state.z --plain-size 46251939`;
- test with the ISO in `PUT_ISO_HERE/`.

`port.sh` generates `games/cnk/` from the ISO. **Never commit** `games/`,
`generated/`, `build/`, the ISO, saves, logs or screenshots.

## Tests

Quick boot test (headless, no window):

```sh
PS2_BOOT_STATE=1 ./build/pack-cnk/ps2run.exe --disc "PUT_ISO_HERE/Crash Nitro Kart.iso" \
    --frames 3320 --game-dir . --memcard test.ps2 \
    --frame-at 3310 --frames-dir shots --no-autostart
```

Frame 3310 must show the main menu (`[state] loaded frame 3308`), and racing
must stay at 60 fps. With `PS2_SKIP_CUTSCENES=1` and no state, the menu appears
at frame 4000. See `docs/TESTING.md` for the cutscenes, fast boot/load and race
tests.

## Conventions

- Engine C++, comments in English (the `ps2-native-recomp` style).
- Documentation in English.
- 4 spaces, no tabs; short lines, matching the surrounding file.
- No new dependency unless necessary: the release is one static executable.
- Change `host/` for window/input/menu work; change `runtime/` only when the
  hardware behaviour must change.

## Do not

- Do not add ISO files, extracted assets, generated game code, saves or logs.
- Do not use the game's name, logo or art as if this were an official release.
- Do not unlock content with cheats: the 13 multiplayer tracks are already
  available in the game, and the unlock research was discarded.
- Do not let the fast-forward speed up video playback.
