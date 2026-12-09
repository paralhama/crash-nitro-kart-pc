# Development history

## Phases

### 1. Initial port

- Recompiled the `SLUS_206.49` ELF with `ps2-native-recomp`.
- Static Windows executable, reading the ISO directly.
- First boot to the menu, without the cutscenes (the Sofdec player is incomplete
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

- 16:9 in windowed and fullscreen modes; widescreen on by default and stored
  in `keys.ini`.
- Removed "Speed"/fps unlock: the game runs at 60 fps.
- Direct boot to the menu, without depending on a save.
- Cutscene skip through an in-memory boot patch and through `--pnach`.
- New controller drawing (600x600).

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

### 8. Cutscenes play, instant menu (v1.1)

- Integrated upstream [ps2-native-recomp#207](https://github.com/exoteric33/ps2-native-recomp/pull/207):
  the Sofdec/CRI player is complete, so the `.sfd` intro and cutscenes play.
- Cutscenes are off by default again, but now the choice is a runtime switch
  (`cutscenes` in `keys.ini`; older files say `movies`) instead of a
  translation-time patch: the video files simply look missing when off. No
  `--pnach`.
- Added a menu snapshot built into the executable (`host/boot_state.cpp`,
  `tools/embed_boot_state.py`). On a first start, with no save and cutscenes off,
  the port loads it from memory and opens the main menu at once. It is not a
  file the player can edit or remove, and a damaged blob only falls back to a
  normal boot.
- With a save, the game still boots normally and the save opens the menu.
- Fixed controller-marker persistence (`spot_line` treated `\n` as a character,
  so `ControllerMarks` was not read back into `padspots.ini`).

Engine commits: `29acb23` (cutscenes, upstream #207) and `f6b9ea3` (marker fix).

### 9. Controllers page redesign (v1.2)

- The pad picture is now large at the top center, cropped to the pad itself
  (the file's empty margins are not drawn), with the mapped buttons as filled
  purple balls, including L3 and R3. The stick directions remain arrows over
  the marks.
- The four ports and the button/key list sit below the picture. The panel keeps
  about 45% of its height for the picture, so the pad stays large on large
  windows, and messages wrap to two lines instead of being cut off.
- While a line waits for its key (`Enter`), that button's mark blinks orange
  and red; the old fixed "Not usable: F1 F2 F5 F8 F9 F11" footer is gone
  because the reserved-key warning already explains it.
- Long messages, such as the reserved-key warning, are no longer clipped.

Engine commit: `d60d2b1`.

### 10. Click the pad, every joystick (v1.3)

- A click on a purple mark of the pad picture chooses that button and starts
  the key capture, exactly as `Enter` on its line does. A white ring and a hand
  cursor show the mark under the pointer, so the picture reads as clickable.
- The pad keeps about 30% of the panel height and the text below is larger; the
  list shows fewer rows and scrolls, which keeps the keys readable in a small
  window.
- Every controller Windows lists in `joy.cpl` is opened. A device SDL has no
  layout for gets a generic one, so a plain USB joystick is listed and its
  buttons work instead of showing "empty".
- The built-in mark positions are the picture measurements from the attached
  `padspots.ini`; the program's own `padspots.ini` still overrides them.
- `movies` is now `cutscenes` in `keys.ini`, the quick menu and the environment
  (`PS2_SKIP_CUTSCENES`); the old names are still read.
- The title bar shows `F1 = menu   F11 = fullscreen`, and the F1 entry is
  "Fullscreen".

### 11. Pad buttons as keys (v1.4)

- The Controllers page maps the pad itself: face buttons, shoulders, stick
  clicks, D-pad, triggers and stick directions are inputs in `keys.ini`, not
  only keyboard and mouse. A pad button and a keyboard key can share an action.
- Left-click a mark to map it; right-click to unmap it. **Clear all keys**
  (with a confirmation) and **Put back the default keys** sit below the picture.
- A button with no key is a red X; a mapped one is a filled purple ball that
  turns green while pressed and white under the pointer. The line of the pad
  being pressed gets a green frame; the four lines have more room.
- An input that already belongs to another action is taken from it. The old
  action keeps its other inputs and is left with a red X when it has none, so a
  repeated button is visible instead of silently swapping the two actions.
- The footer reads "Left-click on a button = map", "Right-click on a button =
  unmap" and "Left-click on a controller (1-4) or press TAB = select".
- "Picture look" is now "Image filter" and "Show keys" is gone.
- A generic joystick gets a layout by button position, so a USB adapter's face
  buttons match the picture (the earlier layout read them in the wrong order).
- One controller is always port 1; when none is connected, line 1 reads
  "Keyboard" (the keyboard is always player 1).
- Multiplayer stays at 2 players. The port feeds the two PS2 controller ports
  directly; players 3 and 4 need multitap emulation, which is not in this
  version. A third or fourth controller is listed but does not join the game.
- The default mark positions are the `padspots.ini` measurements.

Engine commit: `f61f47f`.

### 12. Engine source in the repository

- The engine is no longer an external dependency: `engine/` is a `git subtree`
  of `ps2-native-recomp` with the full upstream history and the port commits
  (42 commits, ~5 MB), so a clone can build, change and fix everything.
- `tools/build.ps1` translates the ISO and builds the runner; `tools/publish.ps1`
  assembles the player package. Both use paths relative to the clone.
- `BUILD.md` documents requirements, the exact commands and what is never
  committed (ISO, `games/`, `generated/`, `build/`, `third_party/`, saves).
- Found while re-testing the build: the 1.0-1.4 packages silence the films with
  the engine's boot patch (`engine/runtime/include/ps2/bootpatch.hpp`, applied
  at every start, `[patch] SLUS-20649: 0x00344E3C ...` in the log), plus the
  translation-time `tools/cnk-skip-movies.pnach` in the old build. Both make
  the film player report "did not play", so `cutscenes = on` showed no video
  there. The `off` default was unaffected: the runtime hides the files and the
  built-in state opens the menu. v1.5 turns the boot patches off when cutscenes
  are on (`PS2_SKIP_INTRO=0`) and leaves the `.pnach` opt-in, so `on` plays the
  films.
- v1.5 also makes the return to 60 fps immediate after a load: any static
  picture still runs unthrottled (all of them, not only map loads), and the
  first changed frame drops the sound queued during the load instead of playing
  it out, which used to take about a second.

### 13. Four players and a faster frame (v1.6)

- The runtime emulates Sony's **multitap** on controller port 1
  (`runtime/src/iop/sio2.cpp`): each of its slots answers its own pad, so the
  game offers players 3 and 4 and a four-controller race works with no
  setting. One controller is still player 1, and the keyboard is player 1 when
  no pad is connected. `host/pad_test.cpp` plugs virtual pads into all four
  ports, and `--press` takes `p1:` to `p4:` for each player, which is how
  four-player races are tested without hands on four pads.
- The first four-player build ran at **26 fps** on the reference machine, which
  looked like a broken port. Three changes took it into the forties:
  - the vector unit (VU1) is compiled for SSE4.1 rather than the generic code
    (`PS2_VU_SSE41`, on for x86-64): that removed a floating-point environment
    switch per instruction;
  - the masked VIF UNPACKs (`STMASK`, half of the data this game sends to VU1)
    take a vector path instead of one lane at a time;
  - the runner draws on 16-pixel screen tiles instead of 8 (`PS2_TILE`, set by
    `play.bat`): the same pictures, with a quarter of the tile lists to build.
- **Measured** on the reference machine - Windows 11, **Intel Core i7-9750H**
  (6 cores, 12 threads), **32 GB RAM**, **NVIDIA GeForce RTX 2060**,
  Direct3D 12, windowed, default settings - a **four-player race runs at 55-59
  fps** in the measured stretch (median frame 17.1-17.8 ms; the fastest tenth
  of the frames 16.4-16.9 ms), against 26 fps before the first round of changes
  and 41-45 fps before the second. Single-player racing still holds 60 fps.
- The second round took the four-player race from 41-45 fps to 55-59 without a
  picture change:
  - the tile lists are built on a helper thread by default on Windows too
    (`PS2_TILE_THREAD`): 22.4 ms a frame became 19.4 ms;
  - the "reads what the batch already reads" test is a page lookup with an
    early break instead of a walk over every range on every textured shape;
  - the setup list of a batch remembers the index of every setup serial
    (`g_setup_of_serial`), so the repeated 40-word comparison is done once per
    setup and not once per shape;
  - a triangle outside the scissor is rejected in the triangle set-up, before
    its record and the attributes of its three corners are built: nearly half
    of the 113,000 shapes of a four-viewport frame die there;
  - the shape record is no longer cleared for triangles (the set-up writes
    every word), and `texel_rect` takes the common fixed-point case out of the
    words themselves instead of four float roundings.
- The 4-player races are covered by the replay tests: the same sequence is
  replayed and compared frame by frame, and the captures of the new build are
  identical to the previous one (45 pictures from the menu to the race), so the
  speed came without a picture change.
- v1.6 was released on 2026-12-09: `main` pushed, tag `v1.6`, and
  `CrashNitroKart-PC.zip` attached to the GitHub release. The executable in the
  repository is the same build.
- The port is presented as **experimental**: playable from the menu to the end
  of a race, including four players, but not a finished product. The next
  project is a separate port in a new repository, built around performance
  first (a locked 60 fps in four-player split screen), then mods (models,
  textures, music, rules) and, if those work out, online play. This repository
  stays as the behaviour reference for the game, and engine fixes go upstream
  to `ps2-native-recomp`.

## Decisions

- **Widescreen**: on by default; `--widescreen` wins; `keys.ini` stores it.
- **60 fps**: fixed cap; `PS2_NO_LIMIT` is development-only.
- **Cutscenes**: the player is complete upstream (#207), so they play. Off by
  default for a fast first start; the quick menu switches them on at the next
  start. The skip uses the game's own "unreadable video" path at runtime.
- **Boot state**: a snapshot embedded in the executable, not a file, so a
  player cannot edit or remove it. Only used with cutscenes off and no save.
- **Fast boot/load**: it does not raise the game's fps; it avoids waiting on
  static screens. Gameplay stays at 60 fps and video playback is left alone.
- **Controllers**: the test/remap page belongs to the player; any controller in
  `joy.cpl` works, including a plain USB joystick, and a click on the pad
  picture changes that button's key.
- **Unlock**: discarded. There is no verified cheat for `SLUS-20649`, and the
  13 multiplayer tracks are already available in the game.
- **Decompilation**: studied as a separate project, but it is at 0% byte-exact
  matching; not a short-term path.

## Discarded research

- **Track/character unlock**: extracted `ASSETS.GFC`/`ASSETS.GOB` and searched
  for flags; no verified address or cheat. The idea was dropped.
- **Speeding up loads through I/O**: measured that the bottleneck was the 60 fps
  limiter, not the disk. The right fix was the static-screen fast-forward.
