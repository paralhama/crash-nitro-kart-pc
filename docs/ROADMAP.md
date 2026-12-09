# Roadmap

## Short term

- **Snow/rain tracks**: the player reported slowdowns, but the tracks and
  moments have not been catalogued yet. Once there is a list, measure with
  `PS2_FRAME_LOG` and attack the real bottleneck (most likely draw calls/GS,
  not I/O).
- **Controllers page**: v1.2/v1.3 redesigned the picture and click-to-map;
  v1.4 made every pad button, trigger and stick direction a key and added
  right-click unmap, Clear all and the one-controller-is-player-1 rule.
- **Keyboard mode**: show KEYBOARD MODE on the picture when the keyboard slot
  is selected, and move the keyboard to the first free port (player 2 with one
  pad). Deferred from v1.4.
- **Four controllers (multitap)**: done in v1.6. The runtime emulates Sony's
  multitap on controller port 1 (`runtime/src/iop/sio2.cpp`) and the pad state
  has four ports, so a four-controller race works with no setting. The next
  step here is speed, not players: see the drawing-thread work below.
- **Release checklist**: script the build + ZIP + smoke test in one step, so a
  DLL or a document is never forgotten. `tools/build.ps1` and
  `tools/publish.ps1` now cover the build and the package.
- **Cutscenes in the package**: fixed in the working tree. The engine boot patch
  (`engine/runtime/include/ps2/bootpatch.hpp`) made every `.sfd` report "did
  not play"; `cutscenes = on` now turns it off (`PS2_SKIP_INTRO=0`). Verified
  headless with frame captures: the intro decodes (36.7M qwords through the IPU,
  intro frames at 1000-1950). A release still has to be built and tested in the
  window with cutscenes on before publishing.

## Medium term

- **Cutscenes (Sofdec)**: playback is fixed (#207) and the intro and cutscenes
  are a quick-menu option. Remaining work is polish: confirm every track
  cutscene, the ending and the credits play to the end on a real run.
- **Graphics performance**: the drawing thread is the limit, not the emulation
  (in a 4-player race it spends ~35% of the frame in `gpu::draw`, ~17% in the
  GS register writes and the shapes they make, ~8% flushing a batch and ~7% in
  `texel_rect`; the tile lists are already built on a helper thread). Next:
  move the GS decode or the batch flush onto the idle cores as well, and cut
  the per-shape work of the 113,000 shapes of a four-viewport frame, which is
  where the remaining ~5% to a locked 60 fps lives; the 4-player race (55-59
  fps) is the benchmark. Measure with `PS2_PROFILE_WINDOW=<file>`,
  `PS2_DRAW_TIME=1` and `PS2_FRAME_LOG`.
- **Menu polish**: texts, shortcuts and persistence; keep the 60 fps target.

## Long term / separate

- **Successor port in a new repository**: built from the lessons of this one,
  performance first (a locked 60 fps in four-player split screen with the
  drawing work spread over the cores), then mods (models, textures, music,
  rules), then online play if the first two work out. This repository stays the
  behaviour reference for the game. Engine fixes belong upstream in
  [ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp), not in
  a long-lived fork.
- **Native decompilation**: an earlier community effort recovered 440 of
  14,439 functions, none byte-exact. It is a multi-year project, not a fork of
  this port. If it becomes a priority, start from the recovered function list
  and keep this port as the behaviour reference.
- **Loose asset loader**: a native loader reading a folder instead of the ISO is
  possible, but the fps gain is small (I/O is not the bottleneck) and it
  requires rewriting the game's asset loaders. Low priority.

## Do not

- Do not reintroduce "Speed"/fps unlock.
- Do not unlock tracks/characters with cheats: there is no verified code, and
  multiplayer already has all 13 tracks.
- Do not distribute the ISO, assets or generated game code.
