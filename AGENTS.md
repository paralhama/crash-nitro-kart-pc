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

**v1.6 is released.** Branch `main` is pushed to
`https://github.com/paralhama/crash-nitro-kart-pc`, tagged `v1.6`, and the
GitHub release carries `CrashNitroKart-PC.zip`. The working tree is clean
after the release commit. `git log` and `git tag` are the truth; the list
below only says what belongs to this release.

The v1.6 work is everything after
`238b68f docs: consolidate the v1.6 context other agents need`:

1. `5c1fdb9 cnk: four players, through the multitap on the first port`
2. `d5f26f3 engine: the vector units with SSE4.1`
3. `ce67bda host: sample the drawing thread and split gpu::draw`
4. `77001a4 v1.6: four players and a faster split screen`
5. the four-player performance commits (tile helper thread, page lookup,
   setup index, scissor reject, record/texel_rect fast paths)
6. `docs: v1.6 release notes, experimental status and ASCII text`
7. `release: the v1.6 executable and the port patch`

**Do not push new work without approval.** v1.6 was pushed on request; that
approval does not cover later commits. A documentation commit may follow the
tag without changing the release: `git log v1.6..main` shows any such commit,
and the release asset stays the one attached to `v1.6`.

### What v1.6 adds

- **Multitap emulation** on controller port 1: each slot answers its own pad,
  so the game sees 4 pads and offers players 3 and 4. One pad is still player 1;
  the keyboard is player 1 when no pad is connected. A two-pad setup keeps
  player 2 where it was.
- **Performance**: the 4-player split screen went from ~26 fps to **55-59 fps**
  on the reference machine (Windows 11, Intel Core i7-9750H 6C/12T, 32 GB RAM,
  NVIDIA GeForce RTX 2060, Direct3D 12, windowed, default settings): 58-59 at
  the start of a session, 55-58 once the laptop has been under load for a while.
  Single player still holds 60 fps. See "Performance (implementation notes)".
- **Draw-thread tooling**: `PS2_PROFILE_WINDOW=<file>` samples the drawing
  thread (`host/profile_win.cpp`); `PS2_DRAW_TIME=1` splits `gpu::draw` by
  part (setup, prim, deps, list, reads, append).

### How to start a four-player race

`MULTIPLAYER` -> `RACE MODE` -> `SINGLE RACE` -> track, then `START` on each
controller on the "PRESS START BUTTON TO JOIN!" screen (one at a time is easier)
and `START GAME!!!`.

### Tested configuration

Reported fps must be **conservative: 55-59 fps** in a four-player race (never a
single best-case number), measured on the reference machine:
- Windows 11
- Intel Core i7-9750H (6 cores, 12 threads)
- 32 GB RAM
- NVIDIA GeForce RTX 2060
- Direct3D 12 backend
- windowed, default settings
- median frame 17.1-17.8 ms; the fastest tenth of the frames 16.4-16.9 ms
  (60 fps), the slowest tenth 19-21 ms. The same build reaches 16.8 ms on a
  cold machine and 19-20 ms after half an hour of benchmarks: the laptop's
  cooling, not the code, decides the last few fps.

## Base and patches

- Engine: `ps2-native-recomp`, vendored in `engine/` at upstream base commit
  **`4a9953e`** plus the port commits (`f61f47f` is the last upstream commit;
  the v1.5/v1.6 port work is the commits after it). It is a `git subtree`, so
  upstream can be pulled with
  `git subtree pull --prefix=engine https://github.com/exoteric33/ps2-native-recomp.git main`.
- Port changes: `engine/host/` and `engine/runtime/`; `patches/cnk-port.patch`
  is the same diff against `4a9953e`, kept for reference. Regenerate it with
  `git diff 4a9953e $(git rev-parse HEAD:engine) > patches/cnk-port.patch`
  (the engine tree is a subtree, so the tree hash is the "new" side).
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

The drawing thread, not the emulation, is the limit (4-player race, tile
lists built by the helper thread):

- `gpu::draw`: ~35% of the frame
- `write_packed_run` (GS register writes and the shapes they make): ~17%
- `emit_all` (batch flush: snapshot, commands): ~8%
- `texel_rect` (which texels a shape reads): ~7%
- `plan_decodes`: ~4.5%
- about 16% is outside the program (driver, buffer writes, present)
- the emulation thread is about half busy, so it has headroom; the tile
  helper thread does ~1 ms of work a frame

What carries the 55-59 fps (from 41-45):

- `PS2_TILE_THREAD` on by default on Windows too: the tile lists are built on
  a helper thread while the drawing thread goes on with the next batch. In the
  four-player race 22.4 ms a frame became 19.4 ms; it costs a few hundred MB of
  working set (458 MB in that race).
- The "does this shape read what the batch already reads" test is a page
  lookup (`g_read_page`, 8 KB pages -> the range that covers them) with an
  early break, instead of a walk over every range for every textured shape.
- The setup list of a batch remembers the index of every setup serial
  (`g_setup_of_serial`), so a repeated setup is found without the 40-word
  comparison: 111,000 shapes a frame in 4P.
- A triangle outside the scissor is rejected in the set-up itself
  (`triangle`, `triangle_scalar` in `runtime/src/gs/gpu/setup.hpp`), before the
  record and the attributes of its three corners are built. Nearly half of a
  four-viewport frame's 113,000 shapes die there.
- The shape record is no longer cleared for triangles: the triangle set-up
  writes every word. Only sprites, lines and points clear it.
- `texel_rect` takes its rectangle from the FST words themselves for the
  common fixed-point case (floor(raw / 16) = raw >> 4, ceil = (raw + 15) >> 4),
  without a call into `texel_extent` and without four roundings.
- `PS2_VU_SSE41` (on for x86-64): VU programs take rounding/denormal handling
  from MXCSR and MINPS/MAXPS (`PS2_VU_DAZ`, `vu_ops.hpp`) instead of a
  `fesetround()` call per program kick. Was ~1/6 of a frame in 4P.
- Vector path for masked VIF UNPACKs (`STMASK`, half the data to VU1) in
  `runtime/src/vif.cpp`; covered by `ps2vifunpacktest` (27,135 UNPACKs in 6,000
  streams, "all equal to the lane-by-lane rules"). Without SSE4.1, `vif.cpp`
  keeps the portable loop.
- 16-pixel screen tiles (`PS2_TILE=16` in `play.bat`) instead of 8: four times
  fewer tile lists to build, same pictures. Measured 17.6 ms against 18.2 ms
  for 8 and 23.8 ms for 4 in the four-player race.

Measured and dropped (kept here so nobody repeats them):

- The submit thread (`PS2_GPU_SUBMIT_THREAD`) is not a win here: it frees the
  drawing thread but costs the emulation thread as much, and it made the frame
  longer (17.6 -> 19.9 ms in an A/B).
- Pinning the drawing thread and the tile helper to fixed CPUs
  (`SetThreadAffinityMask`) changed nothing: Windows already keeps them apart
  (17.36 ms against 17.51 ms).
- The decode cache and `PS2_MIPMAP=0` are not on the critical path any more
  (`PS2_DECODE_CACHE=0` measured 19.33 against 19.41 ms).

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

## Cutting a release

The released package is built on a machine that has the ISO translation
(`engine/games/`, `engine/generated/`, both ignored by git). The steps:

1. Build the runner and the package with the menu snapshot:
   `powershell -ExecutionPolicy Bypass -File .\tools\publish.ps1 -BootState <boot_state.z> -Zip`.
2. Copy the packaged executable to the repository root as
   `CrashNitroKart.exe` (the ready-to-run file the repository ships).
3. Update the fps figures and the "What's new" list in `README.md`,
   `README.txt`, `docs/HISTORY.md`, `docs/TESTING.md`, `docs/ROADMAP.md` and
   this file.
4. Regenerate `patches/cnk-port.patch` (see "Base and patches").
5. `git tag -a vX.Y -m "vX.Y"`, `git push origin main --tags`, then
   `gh release create vX.Y <zip> --title "vX.Y" --notes-file <notes>`.
6. Attach `CrashNitroKart-PC.zip`, never the bare executable: the ZIP carries
   `play.bat`, the DLLs and `PUT_ISO_HERE/`.

Never commit `boot_state.z`, `boot_state.size`, the ISO or anything extracted
from it.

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

4-player race timing: use a save state taken inside the race, so a measurement
is 360 frames instead of 8,900 (a long run heats the laptop and the numbers
drift by 15% inside one session):

```sh
# once: enter the race from the menu state with the press list below and save
# frame 8500 (78 MB, keep it outside the repository)
PS2_TILE=16 ./ps2run.exe --disc <iso> --window --frames 8600 --no-autostart \
    --load-state <menu.state> --memcard <card> --game-dir <dir> \
    --save-state 8500:<race4p.state> \
    --press p2:1000:l3:1 --press p3:1000:l3:1 --press p4:1000:l3:1 \
    --press 3440:down:6 ... --press 6200:cross:6

# then, for every measurement
PS2_TILE=16 PS2_FRAME_LOG=<file> ./ps2run.exe --disc <iso> --window --frames 8870 \
    --no-autostart --load-state <race4p.state> --memcard <card> --game-dir <dir>
```

Median of frames 8520-8860: 17.1-17.8 ms (56-58 fps), p10 16.4-16.9 ms.
Single player: 59-60 fps.

**Never measure with `PS2_TIME`**: it turns the threads off (`window.cpp`, the
`threads` flag), so it measures a different program and reported 39-40 ms where
the real run gave 17.5. Compare two builds by alternating them in one session
(A, B, A, B) and compare medians, never by one run each.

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
- Do not claim a single best-case fps: report the conservative range
  **55-59 fps** for a four-player race.

## Next steps (in order)

1. **Second port in a new repository, performance first** - built from the start
   around a batched renderer and drawing work spread over the cores, with a
   locked 60 fps in four-player split screen on modest hardware as the
   benchmark; then mods (models, textures, music, rules), then online play if
   the first two work out. This repository stays as the behaviour reference for
   the game (translation, widescreen, multitap, menu snapshot, cutscenes).
2. **Native batched renderer in this runtime** - a batching path beside the
   current one, A/B with `PS2_TIME` / `PS2_FRAME_LOG`, target 60 fps in 4P.
   Batch by state; never one draw per shape.
3. **Static EE recompiler** - months of work; IOP and SPU2 stay emulated. Reuse
   from the runtime: GS state model, texture/CLUT decoder, memory card, pad and
   save format.
4. **Other games** - once the pipeline above is reusable.

Engine fixes belong upstream in
[ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp), not in a
long-lived fork; the v1.6 speed work was written to be sent there.
[ps2-web-recomp](https://github.com/snuri00/ps2-web-recomp) is the browser
project the engine grew from.

- **Multitap upstream:** the implementation is offered in
  [ps2-native-recomp#239](https://github.com/exoteric33/ps2-native-recomp/issues/239)
  (runtime protocol, four host pads, the pad test and `docs/multitap.md`).
  Wait for the maintainer's answers (always-on, host mapping, card slots)
  before writing the patch; do not open the PR first.
- **ps2-web-recomp is not a target for this port's work.** Its runtime is an
  older copy and its shell maps two gamepads; if the native multitap lands, it
  can be ported there later. The v1.6 drawing work is native-specific.
