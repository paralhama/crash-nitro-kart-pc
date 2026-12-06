# Roadmap

## Short term

- **Snow/rain tracks**: the player reported slowdowns, but the tracks and
  moments have not been catalogued yet. Once there is a list, measure with
  `PS2_FRAME_LOG` and attack the real bottleneck (most likely draw calls/GS,
  not I/O).
- **Controllers page**: redesigned in v1.2 (large pad on top, filled marks,
  blinking target) and v1.3 (click a mark, generic joysticks). Still worth a
  check with several pads and a small window; the input and remap paths already
  have unit coverage.
- **Release checklist**: script the build + ZIP + smoke test in one step, so a
  DLL or a document is never forgotten.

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
