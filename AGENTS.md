# AGENTS.md - Crash Nitro Kart PC port

## What this repository is

A native PC port of **Crash Nitro Kart** (PlayStation 2, `SLUS-20649`) for
Windows.

It is **not** an emulator: the game's ELF is translated to C++ and compiled to
native x64 by **ps2-native-recomp**. The runtime reimplements the PS2 hardware
(GS, SPU, IOP, DMA, timers, kernel) on top of Direct3D 12 / Vulkan and the
Windows audio stack.

This repository ships **only** the executable, DLLs, documentation and patches.
**No game file is included.** The player must provide their own ISO in
`PUT_ISO_HERE/`.

## Current release state (v1.6)

The working tree has **4 commits on branch `main`, not pushed yet**:

1. `5c1fdb9 cnk: four players, through the multitap on the first port`
2. `d5f26f3 engine: the vector units with SSE4.1`
3. `ce67bda host: sample the drawing thread and split gpu::draw`
4. `77001a4 v1.6: four players and a faster split screen`

The tree is clean (no uncommitted changes). **Do not push** without approval.

### What v1.6 adds

- **Multitap emulation** on controller port 1: each slot answers its own pad,
  so the game sees 4 pads and offers players 3 and 4. One pad is still player 1;
  the keyboard is player 1 when no pad is connected. A two-pad setup keeps
  player 2 where it was.
- **Performance**: the 4-player split screen went from ~26 fps to **41-45 fps**
  on the reference machine (Windows 11, Intel Core i7-9750H 6C/12T, 32 GB RAM,
  NVIDIA GeForce RTX 2060, Direct3D 12, windowed, default settings). Single
  player still holds 60 fps.
- **Draw-thread tooling**: `PS2_PROFILE_WINDOW=<file>` samples the drawing
  thread (`host/profile_win.cpp`); `PS2_DRAW_TIME=1` splits `gpu::draw` by
  part (setup, prim, deps, list, reads, append).

### How to start a four-player race

`MULTIPLAYER` → `RACE MODE` → `SINGLE RACE` → track, then `START` on each
controller on the "PRESS START BUTTON TO JOIN!" screen (one at a time is easier)
and `START GAME!!!`.

### Tested configuration

Reported fps must be **conservative: 41-45 fps** (never "47 fps"), measured on
the reference machine:
- Windows 11
- Intel Core i7-9750H (6 cores, 12 threads)
- 32 GB RAM
- NVIDIA GeForce RTX 2060
- Direct3D 12 backend
- windowed, default settings
- median frame 21-22 ms; 9 frames in 10 under 23.5 ms

## Base and patches

- Engine: `ps2-native-recomp`, vendored in `engine/` at upstream base commit
  **`4a9953e`** plus the port commits (`f61f47f` is the last upstream commit;
  the v1.5/v1.6 port work is the commits after it). It is a `git subtree`, so
  upstream can be pulled with
  `git subtree pull --prefix=engine https://github.com/exoteric33/ps2-native-recomp.git main`.
- Port changes: `engine/host/` and `engine/runtime/`; `patches/cnk-port.patch`
  is the same diff against `4a9953e`, kept for reference.
- Build: `tools/build.ps1` (translation + runner) and `tools/publish.ps1`
  (player package); see `BUILD.md`. Paths in engine notes are relative to
  `engine/`.
- Cutscenes: off by default. `runtime/src/disc.cpp::skip_cutscenes()` hides the
  `.sfd` files; `host/main.cpp` sets it from the `cutscenes` line of `keys.ini`.
  The 1.0-1.4 packages silenced films with the engine's boot patch
  (`bootpatch.hpp`); `tools/cnk-skip-movies.pnach` is the old translation-time
  form, now opt-in. `cutscenes = on` turns the boot patches off
  (`PS2_SKIP_INTRO=0`).
- Fast load: static screens run unthrottled after 8 refreshes; on the first
  changed frame the queued load sound is dropped and the clock restarts, so
  gameplay returns to 60 fps immediately.
- Boot state: `host/boot_state.cpp` decodes a menu snapshot from the executable's
  trailing bytes, appended by `tools/embed_boot_state.py`; used only with
  cutscenes off and no save.

## Multitap (implementation notes)

The runtime emulates Sony's multitap on controller port 1
(`runtime/src/iop/sio2.cpp`): each slot answers its own pad. The four SIO2 ports
are fed from the first four controllers Windows reports
(`runtime/src/system.cpp`, `host/window.cpp`).

`host/pad_test.cpp` plugs virtual pads into all four ports, and `--press
p1:...`/`p2:...`/`p3:...`/`p4:...` reaches each player, so four-player races are
tested headless (`docs/TESTING.md`).

The validated press sequence (used for measurements and replays):

```
p2:1000:l3:1, p3:1000:l3:1, p4:1000:l3:1
3440/3500:down:6, 3560/3960/4160:cross:6
4500/4560/4620/4680:down:6
4740/4900:cross:6
5140:start:6
p2:5200/p3:5260/p4:5320:start:6
5450:cross:6 (all four pads)
5850:cross:6 (all four pads)   <- optional
6200:cross:6                   <- optional
```

The race starts at frame ~8200 in this sequence.

## Performance (implementation notes)

The drawing thread, not the emulation, is the limit:

- `gpu::draw`: ~36% of the frame
- `tiles::Builder` (tile lists): ~38%
- `write_packed_run` (GS register writes): ~13%
- Under 10% is outside the program (driver, buffer writes, present)

What carries the 41-45 fps:

- `PS2_VU_SSE41` (on for x86-64): VU programs take rounding/denormal handling
  from MXCSR and MINPS/MAXPS (`PS2_VU_DAZ`, `vu_ops.hpp`) instead of a
  `fesetround()` call per program kick. Was ~1/6 of a frame in 4P.
- Vector path for masked VIF UNPACKs (`STMASK`, half the data to VU1) in
  `runtime/src/vif.cpp`; covered by `ps2vifunpacktest` (27,135 UNPACKs in 6,000
  streams, "all equal to the lane-by-lane rules"). Without SSE4.1, `vif.cpp`
  keeps the portable loop.
- 16-pixel screen tiles (`PS2_TILE=16` in `play.bat`) instead of 8: four times
  fewer tile lists to build, same pictures.

## File map

| Path | What it is |
|---|---|
| `CrashNitroKart.exe` | ready-to-run executable (static build, no AVX2) |
| `dxcompiler.dll`, `dxil.dll` | DXC compiler for Direct3D 12 shaders |
| `controller.bmp` | picture used by the controllers page |
| `play.bat` | launcher: finds the ISO, starts the exe, sets `PS2_TILE=16`, shows errors |
| `PUT_ISO_HERE/` | folder where the player puts the ISO (never committed) |
| `engine/` | engine source: recompiler, runtime and Windows host |
| `tools/build.ps1` | translates the ISO and builds the one-file runner |
| `tools/publish.ps1` | assembles the player package in `dist/` |
| `patches/cnk-port.patch` | the port changes as a diff against `4a9953e` |
| `BUILD.md` | build and release instructions |
| `README.txt` | player instructions |
| `README.md` | project description |
| `docs/HISTORY.md` | release history (v1.6 = four players + faster split screen) |
| `docs/TESTING.md` | cutscenes, fast boot/load, race and 4-player tests |
| `docs/ROADMAP.md` | short-term and long-term plans |

## Build (Windows)

Requirements: Git for Windows, Python 3, CMake/Ninja, llvm-mingw and DXC.
The engine's own script downloads what is missing:

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\build.ps1 -Iso "C:\path\Crash Nitro Kart.iso"
powershell -ExecutionPolicy Bypass -File .\tools\publish.ps1 -Zip
```

By hand, from `engine/`:

```sh
bash scripts/setup.sh --native-only
bash scripts/port.sh cnk "/path/Crash Nitro Kart.iso" --native-only
PS2_AVX2=0 bash scripts/pack_runner.sh cnk
```

Result: `engine/build/pack-cnk/ps2run.exe`. For a release:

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
at frame 4000. See `docs/TESTING.md` for cutscenes, fast boot/load and race
tests.

4-player race timing (windowed, `PS2_TILE=16`, `PS2_TIME=8200,700`):

```sh
PS2_TIME='8200,700' PS2_FRAME_LOG=<file> ./ps2run.exe --disc <iso> --window --frames 8900 \
    --no-autostart --load-state <menu.state> --memcard <card> --game-dir <dir> \
    --press p2:1000:l3:1 --press p3:1000:l3:1 --press p4:1000:l3:1 \
    --press 3440:down:6 ... --press 6200:cross:6
```

Median frame in window 8200-8900: target ~21-22 ms (41-45 fps). Single player:
59-60 fps.

## Conventions

- Engine C++, comments in English (the `ps2-native-recomp` style).
- Documentation in English.
- 4 spaces, no tabs; short lines, matching the surrounding file.
- No new dependency unless necessary: the release is one static executable.
- Change `host/` for window/input/menu work; change `runtime/` only when the
  hardware behaviour must change.
- ASCII only in docs: no em dashes, en dashes, arrows or other non-ASCII
  characters (use `-`, `->`).

## Do not

- Do not add ISO files, extracted assets, generated game code, saves, logs or
  screenshots to the repository.
- Do not use the game's name, logo or art as if this were an official release.
- Do not unlock content with cheats: the 13 multiplayer tracks are already
  available; unlock research was discarded.
- Do not let the fast-forward speed up video playback.
- Do not mention publicly: Joy2XControl / x360ce, GPU name in titles, the F4
  bookmark editor, bookmark colours/files, or CPU usage.
- Do not claim "47 fps": report the conservative range **41-45 fps**.

## Next steps (in order)

1. **Native batched renderer** - a batching path beside the current one in the
   current runtime, A/B with `PS2_TIME` / `PS2_FRAME_LOG`, target 60 fps in 4P.
   Batch by state; never one draw per shape.
2. **Static EE recompiler** - months of work; IOP and SPU2 stay emulated. Reuse
   from the runtime: GS state model, texture/CLUT decoder, memory card, pad and
   save format.
3. **Other games** - once the pipeline above is reusable.
