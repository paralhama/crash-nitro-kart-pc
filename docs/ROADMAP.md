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
- **Four controllers (multitap)**: multiplayer works with 2 players in v1.4.
  Players 3 and 4 need the multitap protocol in the SIO2 pad module (the
  console's multitap multiplexes four pads on one controller port); the runtime
  currently has two pad ports.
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
- **Graphics performance**: profile shaders, batching and uploads; use the
  engine's `gpu_profile.py`/`speedcheck.py`.
- **Menu polish**: texts, shortcuts and persistence; keep the 60 fps target.

## Long term / separate

- **Native decompilation**: `cnk-decomp` exists, but it is at 0% byte-exact
  matching (440 of 14,439 functions recovered). It is a multi-year project, not
  a fork of this port. If it becomes a priority, contribute by matching
  functions and keep this port as the behaviour reference.
- **Loose asset loader**: a native loader reading a folder instead of the ISO is
  possible, but the fps gain is small (I/O is not the bottleneck) and it
  requires rewriting the game's asset loaders. Low priority.

## Do not

- Do not reintroduce "Speed"/fps unlock.
- Do not unlock tracks/characters with cheats: there is no verified code, and
  multiplayer already has all 13 tracks.
- Do not distribute the ISO, assets or generated game code.
