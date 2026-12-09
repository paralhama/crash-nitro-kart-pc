# Development

This document explains how the port is built, what changed in the engine, and
where to work. For player instructions, see `README.txt`.

## Architecture

The engine source is the `engine/` directory of this repository (a vendored
copy of `ps2-native-recomp`, MIT, at commit `f61f47f`); every path below is
relative to it. The port's own scripts live at the repository root in `tools/`.

`ps2-native-recomp` has three layers:

1. **Recompiler** - reads the PS2 ELF (`SLUS_206.49`) and generates equivalent
   C++ (`games/cnk/patched/`). That code is derived from the game and is **not**
   versioned.
2. **Runtime** (`runtime/`) - reimplements the hardware: GS (GPU), SPU (audio),
   IOP (CD/DVD, pad, memory card modules), DMA, timers and kernel.
3. **Host** (`host/`) - window, input, quick menu, keys, memory card, logs.

The port changes only `host/` and `runtime/`. The game itself is still the
original ELF, translated at build time from the player's ISO.

### Where this is going

This repository is the **reference port**: it proves that the approach works
and keeps the game-specific behaviour (translation, widescreen, multitap, menu
snapshot, cutscenes). It is presented as experimental, not as a finished
product.

The next project is a **separate port in a new repository**, built from the
lessons of this one: performance first (a locked 60 fps in four-player split
screen, with drawing work spread over the cores), then mods (models, textures,
music, rules), then online play if the first two work out.

Engine fixes and measurements that are not specific to this game belong
upstream in [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp)
(MIT), which itself grew from
[ps2-web-recomp](https://github.com/snuri00/ps2-web-recomp). Do not keep a
long-lived private fork of the engine: send the fix back.

### Important host files

| File | Responsibility |
|---|---|
| `host/main.cpp` | arguments, cutscenes/boot-state decision, autostart, `fast_boot_until` |
| `host/window.cpp` | window, `pace()` (fast boot/load), overlay, `cutscenes_enabled()` |
| `host/quickmenu.cpp` | F1 menu, pages, controller drawing, `draw_info` |
| `host/keymap.cpp` | reads/writes `keys.ini` (keys, `info`, `widescreen`, `cutscenes`) |
| `host/boot_state.cpp` | finds, decodes and caches the menu state embedded in the executable |
| `tools/embed_boot_state.py` | appends that state to the release executable |

### Important runtime files

| File | Responsibility |
|---|---|
| `runtime/src/system.cpp` | player input, `load_state(data, size)`, picture/refresh counters |
| `runtime/src/disc.cpp` | disc index; `skip_cutscenes()` hides the `.sfd` videos |
| `runtime/src/kernel.cpp` | `video_active()`, pace counters, VBlank |
| `runtime/include/ps2/system.hpp` | `Options::fast_boot_until` and new APIs |

## What the port changed

### Widescreen

- 16:9 in windowed and full-screen modes, on by default.
- Stored in `keys.ini` (`widescreen = on`); the F1 entry writes it.
- The release keeps the aspect ratio and 16:9 framing.

### 60 fps

- The pace is capped at 60 fps. There is no "Speed" or fps unlock in the menu.
- `PS2_NO_LIMIT` remains a developer switch and is not part of the release.

### Cutscenes (Sofdec)

- The Sofdec player was completed upstream in
  [ps2-native-recomp#207](https://github.com/exoteric33/ps2-native-recomp/pull/207)
  and is part of the engine revision this port uses. The intro and the in-game
  cutscenes decode and play.
- Cutscenes are **off by default**. `runtime/src/disc.cpp::skip_cutscenes(true)`
  makes the `.sfd` files look missing; the game then takes its own "could not
  play" path and continues to the menu. This is a runtime switch (no
  translation-time patch), so the same executable can play them.
- `host/main.cpp` reads `cutscenes_enabled()` (the `cutscenes` line of
  `keys.ini`, written by the quick menu's Intro and cutscenes entry) and calls
  `skip_cutscenes(true)` only when they are off. `PS2_SKIP_CUTSCENES=1` forces
  the same path for tests; the old `PS2_SKIP_MOVIES` is still read.

### Direct boot to the menu

- The release carries a menu snapshot inside the executable. On a first start
  (no save on the card) `host/main.cpp` loads it from memory with
  `ps2::load_state(data, size)`, so the menu appears at once.
- `host/boot_state.cpp` finds the blob in the executable's last bytes
  (`<raw deflate> 'PS2BOOT1' <compressed size> <plain size>`), decodes it with
  the project's own `inflate_raw` and caches it. There is no file on disk to
  edit or remove; a broken trailer just makes the port boot normally.
- `tools/embed_boot_state.py` appends or replaces the blob after the runner is
  built (`tools/publish_native.ps1`); re-running it never grows the file.
- With a save on the card the state is not used: the game boots normally and the
  save opens the menu. With cutscenes on the state is not used either, so the
  whole intro plays.
- The automatic boot presses (`auto_presses`) remain in the engine, but the CNK
  release clears them in both cutscene modes.

### Fast boot

- With cutscenes off the boot state replaces the long boot, so `fast_boot_until`
  is cleared.
- With cutscenes on the intro plays at the normal 60 fps, so it is cleared too.
- `pace()` still runs static screens unthrottled; `PS2_FAST_BOOT=<frame>` forces
  a value for tests.
- Measured result with the state: menu at frame 3308; ~59.4 fps after.

### Fast load

- Loading is not I/O-bound: headless, the host runs at ~1.17 ms/frame. In a
  window, the 60 fps limiter made a load last ~14x longer.
- `host/window.cpp::pace()` detects a static screen: the same picture for 8
  refreshes (`pictures_shown`/`refreshes_run`) and no active video decoding
  (`video_active()`). In that case it runs without throttle. Every static
  screen counts, not only the map loads.
- The frame the picture changes on is already back at 60 fps: `pace()` drops
  the sound made while the screen stood still (`SoundPipe::flush`) and restarts
  the pacing clock instead of playing that queue out, which used to hold the
  return for about a second.
- Gameplay shows a new picture every refresh and stays at 60 fps.
- `video_active()` in `runtime/src/kernel.cpp` uses `g_video_refresh` and
  `pace::kVideoRefreshes` to leave video playback alone.
- Measured result: `LOADING...` at ~405 fps; racing at ~59.2-59.4 fps.

### Controllers page

- Draws the pad at the top center, cropped to the pad itself. A button with a
  key is a filled purple ball (green while pressed, white under the pointer); a
  button with no key is a red X. The stick directions are smaller balls, so the
  five marks at a stick stay separate.
- The four ports sit under the picture, then the list of buttons and their
  keys. The pad keeps about 30% of the panel height (`kPadHeightPct`), so the
  text below is larger and the picture is a little smaller; the list scrolls
  when it needs more rows. The controller lines have extra room, and clicking a
  line or pressing `TAB` chooses the one the picture follows.
- A left-click on a mark chooses that button exactly as `Enter` on its line does
  (`pad_pick` selects the row, then the window calls `Menu::choose()`); a
  right-click on a mark clears it. A white ring and a hand cursor show the mark
  under the pointer (`pad_hover`).
- While a line waits for its key, its mark blinks orange and red. An input that
  another action already has is taken from it: the old action keeps its other
  inputs and is left with a red X when it has none, so a repeated button is
  visible instead of swapping the two actions.
- Every controller Windows lists in `joy.cpl` is opened. A device SDL has no
  layout for gets a generic one (`add_generic_layout`), with the face buttons in
  the pad's own order, so a plain USB joystick or a PS2 pad through an adapter
  is listed and its face buttons match the picture.
- With one controller it is always port 1; when none is connected, line 1 reads
  "Keyboard" (the keyboard is player 1). The line of the pad being pressed gets
  a green frame.
- The page uses the same input path as the game; messages wrap to two lines
  instead of being cut off.

### Multiplayer and the multitap

- The runtime emulates Sony's **multitap** on controller port 1
  (`runtime/src/iop/sio2.cpp`): the pad slots it multiplexes are answered in
  turn, in the multitap's order, so the game sees four pads and offers players
  3 and 4. The port has no switch: 4 controllers means a 4-player race.
- The runtime's pad state holds four ports (`set_pad_buttons`, `set_pad_axis`,
  `set_pad_pressure`, `set_pad_connected`), and `host/window.cpp` feeds all
  four (`poll_port(0..3)`). One controller is always port 1; the keyboard is
  port 1 when no pad is connected.
- `host/pad_test.cpp` plugs virtual pads into the four ports
  (`PS2_PAD_NO_HARDWARE=1` keeps a real pad from taking one of them), and
  `--press p1:frame:button:frames` drives any player, so 4-player races are
  tested headless (the sequence is in `docs/TESTING.md`).
- Measured cost: a 4-player split screen draws four viewports of the same
  scene, and the drawing thread (not the emulation) is the limit; see
  "Drawing speed" below.

### Drawing speed

- The limit of this port is the drawing thread, not the emulation: in a
  four-player race the emulation thread waits for it about two thirds of the
  frame. A sampling profile of the drawing thread (`PS2_PROFILE_WINDOW=<file>`,
  `host/profile_win.cpp`) puts ~35% in `gpu::draw`, ~17% in the GS register
  writes and the shapes they make (`write_packed_run`), ~8% in flushing a batch
  (`emit_all`), ~7% in `texel_rect` and ~4.5% in `plan_decodes`; about 16% is
  outside the program (driver, buffer writes, present). The tile helper thread
  does about 1 ms of work a frame.
- What the port does about it:
  - VU1 compiled for SSE4.1 (`PS2_VU_SSE41` in `engine/CMakeLists.txt`, on for
    x86-64), which removes a floating-point environment switch per program;
  - a vector path for masked VIF UNPACKs (`runtime/src/vif.cpp`);
  - 16-pixel screen tiles (`PS2_TILE=16` in `play.bat`) instead of 8: four
    times fewer tile lists to build, the same pictures;
  - the tile lists on a helper thread (`PS2_TILE_THREAD`, on by default on
    Windows too): 22.4 ms a frame became 19.4 ms;
  - a page lookup for the "reads what the batch already reads" test, an index
    for repeated setups (`g_setup_of_serial`), a scissor reject inside the
    triangle set-up, no record clear for triangles, and the fixed-point fast
    path in `texel_rect`. The details and the measurements are in `AGENTS.md`
    and `docs/HISTORY.md`.
- `PS2_DRAW_TIME=1` (with `PS2_DRAW_TIME_FROM`/`_TO`) prints, once per frame,
  the share of `gpu::draw` spent on the setup words, the triangle/sprite
  set-up, the texture dependency tests, the setup list and the record.
- Measured after those changes (reference machine, 4-player race): median frame
  17.1-17.8 ms, with the fastest tenth of the frames at 16.4-16.9 ms; the
  published figure is the conservative 55-59 fps.

### On-screen info (F1)

- Entry `On-screen info`: `off`, `fps`, `detailed`.
- Stored in `keys.ini` (`info = off|fps|detailed`).
- Drawn in the top-left corner by `quickmenu::draw_info`.
- `detailed` shows fps, CPU, GPU, memory and audio.

## Build step by step

Run everything from `engine/` (or use `tools/build.ps1`, which does the same
and then `tools/publish.ps1` assembles the package). `BUILD.md` has the
requirements and the release build.

### 1. Dependencies

```sh
bash scripts/setup.sh --native-only
```

Downloads llvm-mingw, SDL2, wgpu, DXC and the rest. On Windows, the build uses
CMake/Ninja from Visual Studio BuildTools and Git's `bash`.

### 2. Translate the game

```sh
bash scripts/port.sh cnk "/path/Crash Nitro Kart.iso" --native-only
```

Generates `games/cnk/` (translated code, `vu1/`, `entries.txt`). **Do not
version it.** No `--pnach` is needed: cutscenes are hidden at runtime
(`runtime/src/disc.cpp::skip_cutscenes`), so the game takes its own "unreadable
video" path when they are off. The 1.0-1.4 packages were built with
`tools/cnk-skip-movies.pnach` and also applied the engine boot patch
(`runtime/include/ps2/bootpatch.hpp`), which makes the film player report "did
not play"; together they silenced every video. `cutscenes = on` now sets
`PS2_SKIP_INTRO=0` before the boot, so neither path runs. Keep the `.pnach`
off.

### 3. Package

```sh
PS2_AVX2=0 bash scripts/pack_runner.sh cnk
```

Output: `build/pack-cnk/ps2run.exe` + DLLs. `tools/publish.ps1` collects them
with `README.txt`, `play.bat`, `controller.bmp` and `PUT_ISO_HERE/`. For the
release it also appends the built-in menu state (`-BootState`; the compressed
blob is kept outside the repository):

```sh
python ../tools/embed_boot_state.py --exe CrashNitroKart.exe \
    --blob /path/boot_state.z --plain-size 46251939
python ../tools/embed_boot_state.py --exe CrashNitroKart.exe --check
```

### 4. Test

See `docs/TESTING.md`. Minimum: boot to the menu, fast load, one race at 60 fps.

## Useful environment variables

| Variable | Effect |
|---|---|
| `PS2_FAST_BOOT=<frame>` | forces fast boot up to that frame (test) |
| `PS2_SKIP_CUTSCENES=1` | hides the `.sfd` videos (same as `cutscenes = off`; `PS2_SKIP_MOVIES` still works) |
| `PS2_BOOT_STATE=1` | headless run: loads the built-in menu state (test) |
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
