# Development

This document explains how the port is built, what changed in the engine, and
where to work. For player instructions, see `README.txt`.

## Architecture

`ps2-native-recomp` has three layers:

1. **Recompiler** — reads the PS2 ELF (`SLUS_206.49`) and generates equivalent
   C++ (`games/cnk/patched/`). That code is derived from the game and is **not**
   versioned.
2. **Runtime** (`runtime/`) — reimplements the hardware: GS (GPU), SPU (audio),
   IOP (CD/DVD, pad, memory card modules), DMA, timers and kernel.
3. **Host** (`host/`) — window, input, quick menu, keys, memory card, logs.

The port changes only `host/` and `runtime/`. The game itself is still the
original ELF, translated at build time from the player's ISO.

### Important host files

| File | Responsibility |
|---|---|
| `host/main.cpp` | arguments, autostart, boot presses, `fast_boot_until` |
| `host/window.cpp` | window, `pace()` (fast boot/load), overlay |
| `host/quickmenu.cpp` | F1 menu, pages, controller drawing, `draw_info` |
| `host/keymap.cpp` | reads/writes `keys.ini` (keys, `info`, `widescreen`) |

### Important runtime files

| File | Responsibility |
|---|---|
| `runtime/src/system.cpp` | player input, picture/refresh counters |
| `runtime/src/kernel.cpp` | `film_active()`, pace counters, VBlank |
| `runtime/include/ps2/bootpatch.hpp` | in-memory movie boot patch |
| `runtime/include/ps2/system.hpp` | `Options::fast_boot_until` and new APIs |

## What the port changed

### Widescreen

- 16:9 in windowed and full-screen modes, on by default.
- Stored in `keys.ini` (`widescreen = on`); the F1 entry writes it.
- The release keeps the aspect ratio and 16:9 framing.

### 60 fps

- The pace is capped at 60 fps. There is no "Speed" or fps unlock in the menu.
- `PS2_NO_LIMIT` remains a developer switch and is not part of the release.

### Movies (Sofdec)

- The game's player does not complete in the runtime (upstream issue #199): it
  decodes a few frames and waits for a clock that never arrives.
- Fix: make the player answer "could not play", which is a path the game itself
  already has. The game moves straight to the menu.
- At translation time this is `patches/cnk-skip-movies.pnach` (`--pnach`).
- In memory, `runtime/include/ps2/bootpatch.hpp` applies the same patch after
  the boot ELF loads, for the path where the game is read from the ISO.
- `PS2_SKIP_INTRO=0` disables the skip for debugging.

### Direct boot to the menu

- `host/main.cpp` schedules `auto_presses` (Cross, Down, Cross) on the right
  frames to leave the attract scene and answer the "no save" prompt.
- If the memory card already has a save, the prompt does not appear and the
  presses are adjusted.
- Any player input cancels the automatic presses.

### Fast boot

- `Options::fast_boot_until = 3200` when autostart is active.
- `pace()` does not throttle until that frame (or until the player presses a
  button).
- `PS2_FAST_BOOT=<frame>` forces the value for tests.
- Measured result: boot from ~50 s to ~13 s; the menu settles at ~59.4 fps.

### Fast load

- Loading is not I/O-bound: headless, the host runs at ~1.17 ms/frame. In a
  window, the 60 fps limiter made a load last ~14x longer.
- `host/window.cpp::pace()` detects a static screen: the same picture for 8
  refreshes (`pictures_shown`/`refreshes_run`) and no active video decoding
  (`film_active()`). In that case it runs without throttle.
- Gameplay shows a new picture every refresh and stays at 60 fps.
- `film_active()` in `runtime/src/kernel.cpp` uses `g_film_refresh` and
  `pace::kFilmRefreshes` to leave video playback alone.
- Measured result: `LOADING...` at ~405 fps; racing at ~59.2–59.4 fps.

### Controllers page

- Draws the pad and highlights the buttons being pressed.
- Lets the player test the pad and remap keys; the mapping is stored in
  `keys.ini`.
- The page keeps the pad layout square and uses the same input path as the
  game.

### On-screen info (F1)

- Entry `On-screen info`: `off`, `fps`, `detailed`.
- Stored in `keys.ini` (`info = off|fps|detailed`).
- Drawn in the top-left corner by `quickmenu::draw_info`.
- `detailed` shows fps, CPU, GPU, memory and audio.

## Build step by step

### 1. Engine at the right base

```sh
git clone https://github.com/exoteric33/ps2-native-recomp.git
cd ps2-native-recomp
git checkout 4a9953e
git apply /path/to/repo/patches/cnk-port.patch
```

The patch was generated with `git diff origin/main..HEAD` and contains text only.

### 2. Dependencies

```sh
bash scripts/setup.sh --native-only
```

Downloads llvm-mingw, SDL2, wgpu, DXC and the rest. On Windows, the build uses
CMake/Ninja from Visual Studio BuildTools and Git's `bash`.

### 3. Translate the game

```sh
bash scripts/port.sh cnk "/path/Crash Nitro Kart.iso" --native-only \
     --pnach "/path/to/repo/patches/cnk-skip-movies.pnach"
```

Generates `games/cnk/` (translated code, `vu1/`, `entries.txt`). **Do not
version it.**

### 4. Package

```sh
PS2_AVX2=0 bash scripts/pack_runner.sh cnk
```

Output: `build/pack-cnk/ps2run.exe` + DLLs. Rename it to `CrashNitroKart.exe`
and copy the DLLs into the package.

### 5. Test

See `docs/TESTING.md`. Minimum: boot to the menu, fast load, one race at 60 fps.

## Useful environment variables

| Variable | Effect |
|---|---|
| `PS2_FAST_BOOT=<frame>` | forces fast boot up to that frame (test) |
| `PS2_SKIP_INTRO=0` | disables the movie boot patch |
| `PS2_AUTOSTART=0` | disables the automatic boot presses |
| `PS2_FRAME_LOG=<file>` | writes the wall time of every frame |
| `PS2_NO_LIMIT` | removes the fps cap (development only) |
| `PS2_GPU_BACKEND=vulkan\|dx12` | picks the graphics backend |
| `PS2_DX12_COMPILER=fxc\|dxc` | picks the shader compiler |

## Common build problems

- **`bash` not found**: use `C:\Program Files\Git\bin\bash.exe`.
- **Ninja/CMake not found**: add the Visual Studio BuildTools paths to `PATH`.
- **DXC missing**: `setup.sh` downloads it; without it Direct3D 12 cannot
  compile shaders.
- **Black screen when entering a new track**: the recompiler is translating a
  new piece of code; it caches the result and does not repeat.
- **High fps on a static screen**: that is the fast load working; gameplay goes
  back to 60 fps.
