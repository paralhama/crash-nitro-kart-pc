# AGENTS.md - Crash Nitro Kart PC port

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

- Engine: `ps2-native-recomp`, vendored in `engine/` at upstream base commit
  **`4a9953e`** plus the port commits (`f61f47f` is the last engine commit from
  upstream; the v1.5 and v1.6 port changes are the commits after it). It is a
  `git subtree`, so upstream work can be pulled with
  `git subtree pull --prefix=engine https://github.com/exoteric33/ps2-native-recomp.git main`.
- Port changes: `engine/host/` and `engine/runtime/`; `patches/cnk-port.patch`
  is the same diff against `4a9953e`, kept for reference.
- Build: `tools/build.ps1` (translation + runner) and `tools/publish.ps1`
  (player package); see `BUILD.md`. Paths in engine notes are relative to
  `engine/`.
- Cutscenes: the Sofdec player from upstream PR #207 is part of the engine
  build. The port ships them **off by default** and switches them at runtime:
  `runtime/src/disc.cpp::skip_cutscenes()` hides the `.sfd` files, and
  `host/main.cpp` sets it from the `cutscenes` line of `keys.ini` (older files
  say `movies`; both are read).
- The 1.0-1.4 packages silenced the films with the engine's boot patch
  (`engine/runtime/include/ps2/bootpatch.hpp`), applied at every start: it
  makes the film player report "did not play". `tools/cnk-skip-movies.pnach` is
  the translation-time form of the same change, used by old builds and now
  opt-in. `cutscenes = on` turns the boot patches off (`PS2_SKIP_INTRO=0`), so
  the intro and cutscenes play; the default (`off`) is unaffected, because the
  runtime hides the files and the built-in state opens the menu.
- Fast load: `pace()` runs any static picture unthrottled after 8 refreshes and,
  on the first changed frame, drops the sound queued during the load and
  restarts the clock, so the game is back at 60 fps immediately.
- Boot state: `host/boot_state.cpp` decodes a menu snapshot from the
  executable's trailing bytes, appended by `tools/embed_boot_state.py`; it is
  used only with cutscenes off and no save.

## Multitap

The runtime emulates Sony's multitap on controller port 1
(`runtime/src/iop/sio2.cpp`): each slot answers its own pad, so the game offers
players 3 and 4 and a four-controller race works with no switch. The four SIO2
ports are fed from the first four controllers Windows reports
(`runtime/src/system.cpp`, `host/window.cpp`); with one pad it is player 1, and
the keyboard is player 1 when none is connected.

`host/pad_test.cpp` plugs virtual pads into all four ports, and `--press
p1:...`/`p2:...` reaches each player, which is how the four-player races are
tested headless (`docs/TESTING.md`).

## Performance

The four-player split screen is the heaviest scene the port has: 41-45 fps on
the reference machine, against the locked 60 fps of a single race
(`docs/HISTORY.md`, v1.6). Three things carry that: the VU1 units compiled for
SSE4.1 (`PS2_VU_SSE41`, on for x86-64), the vector path for masked VIF UNPACKs,
and the 16-pixel screen tiles (`PS2_TILE`, set by `play.bat`). The drawing
thread, not the emulation, is the limit; `PS2_PROFILE_WINDOW=<file>` samples it
and `PS2_DRAW_TIME=1` splits `gpu::draw` by part.

## File map

| Path | What it is |
|---|---|
| `CrashNitroKart.exe` | ready-to-run executable (static build, no AVX2) |
| `dxcompiler.dll`, `dxil.dll` | DXC compiler for Direct3D 12 shaders |
| `controller.bmp` | picture used by the controllers page |
| `play.bat` | launcher: finds the ISO, starts the exe, shows errors in a console |
| `PUT_ISO_HERE/` | folder where the player puts the ISO |
| `engine/` | engine source: recompiler, runtime and Windows host |
| `tools/build.ps1` | translates the ISO and builds the one-file runner |
| `tools/publish.ps1` | assembles the player package in `dist/` |
| `patches/cnk-port.patch` | the port changes as a diff against `4a9953e` |
| `BUILD.md` | build and release instructions |
| `README.txt` | player instructions |
| `README.md` | project description |

## Build (Windows)

Requirements: Git for Windows, Python 3, CMake/Ninja, llvm-mingw and DXC. The
engine's own script downloads what is missing:

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\build.ps1 -Iso "C:\path\Crash Nitro Kart.iso"
powershell -ExecutionPolicy Bypass -File .\tools\publish.ps1 -Zip
```

The same by hand, from `engine/`:

```sh
bash scripts/setup.sh --native-only
bash scripts/port.sh cnk "/path/Crash Nitro Kart.iso" --native-only
PS2_AVX2=0 bash scripts/pack_runner.sh cnk
```

The result is `engine/build/pack-cnk/ps2run.exe`. For a release:

- set `PS2_AVX2=0` (the release must run on any x64 CPU);
- copy the executable as `CrashNitroKart.exe`;
- copy the DLLs produced by `pack_runner.sh` next to it;
- append the built-in menu state:
  `python tools/embed_boot_state.py --exe CrashNitroKart.exe --blob boot_state.z --plain-size <plain>`;
- test with the ISO in `PUT_ISO_HERE/`.

`port.sh` generates `engine/games/cnk/` from the ISO. **Never commit** `games/`,
`generated/`, `build/`, `third_party/`, the ISO, saves, logs or screenshots.

## Tests

Quick boot test (headless, no window):

```sh
PS2_BOOT_STATE=1 ./build/pack-cnk/ps2run.exe --disc "../PUT_ISO_HERE/Crash Nitro Kart.iso" \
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
