# Development history

## Phases

### 1. Initial port

- Recompiled the `SLUS_206.49` ELF with `ps2-native-recomp`.
- Static Windows executable, reading the ISO directly.
- First boot to the menu, without the movies (the Sofdec player is incomplete
  in the runtime).
- Stability fixes in the runtime and host.

Package commit: `41d4828` (native port with ps2-native-recomp).

### 2. Icon and automatic boot

- Executable icon.
- Automatic start and direct boot to the menu.
- Build at engine base `4a9953e`.

Commit: `6418a48`.

### 3. Controllers page

- Window at 88% of the screen height.
- Controller picture with live button highlights.
- First version of the menu with "Speed".

Commit: `34bedfa`.

### 4. Widescreen and 60 fps

- 16:9 in windowed and full-screen modes; widescreen on by default and stored
  in `keys.ini`.
- Removed "Speed"/fps unlock: the game runs at 60 fps.
- Direct boot to the menu, without depending on a save.
- Movie skip through an in-memory boot patch and through `--pnach`.
- New controller drawing (600×600).

Commits: `3981647` (package) and `2ab9f39` (source).

### 5. Save on the memory card

- With a save on the card, the game opens at the menu by itself, with no
  button presses.
- Without a save, the automatic presses answer the "continue without save"
  prompt.

Commit: `58af1a8`.

### 6. Overlay, fast boot/load

- `On-screen info` in F1: `off`, `fps`, `detailed`.
- Fast boot: boot screens and the attract scene run in fast-forward.
- Fast load: static `LOADING` screens run without throttle.
- Controllers page with pad drawing, live highlights and key remapping.

Package commit: `e74d614`; source commits: `159810e` and `c62c3d3`.

### 7. English documentation

- README and all developer docs moved to English.
- Added `AGENTS.md`, `DEVELOPMENT.md` and `docs/` so the project can be
  continued from the repository alone.
- Renamed the player instructions, the launcher and the pad picture to English
  names: `README.txt`, `play.bat` and `controller.bmp` (source commit `aca99f2`).
- Exported all port changes as `patches/cnk-port.patch`.

Package commit: `d147ba9`.

## Decisions

- **Widescreen**: on by default; `--widescreen` wins; `keys.ini` stores it.
- **60 fps**: fixed cap; `PS2_NO_LIMIT` is development-only.
- **Movies**: skipped on purpose until the player is complete upstream. The
  path is the same one the game uses for an unreadable movie.
- **Fast boot/load**: it does not raise the game's fps; it avoids waiting on
  static screens. Gameplay stays at 60 fps and video playback is left alone.
- **Controllers**: the test/remap page belongs to the player; the game accepts
  a real Xbox controller or any pad Windows exposes as an Xbox controller.
- **Unlock**: discarded. There is no verified cheat for `SLUS-20649`, and the
  13 multiplayer tracks are already available in the game.
- **Decompilation**: studied as a separate project (`cnk-decomp`), but it is at
  0% byte-exact matching; not a short-term path.

## Discarded research

- **Track/character unlock**: extracted `ASSETS.GFC`/`ASSETS.GOB` and searched
  for flags; no verified address or cheat. The idea was dropped.
- **Speeding up loads through I/O**: measured that the bottleneck was the 60 fps
  limiter, not the disk. The right fix was the static-screen fast-forward.
