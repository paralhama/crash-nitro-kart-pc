# Testing

The scripts used during development live in the `work/` folder, outside this
repository. Below is what each one checks and the measured results. To repeat,
use the player's ISO and a fresh memory card.

## 1. Boot to the menu (headless)

With the cutscenes hidden, the normal path (no built-in state) still reaches the menu
through the game's own "could not play" path:

```sh
PS2_SKIP_CUTSCENES=1 ./build/pack-cnk/ps2run.exe --disc "PUT_ISO_HERE/Crash Nitro Kart.iso" \
    --frames 4200 --game-dir . --memcard test.ps2 \
    --frame-at 4000 --frames-dir shots
```

- Create the `shots` folder first; the runtime does not create it.
- `frame_04000.ppm` must show the main menu (`ADVENTURE`, `SINGLE PLAYER`,
  `MULTIPLAYER`, ...).
- Convert with `ppm2png.py` to check it.

With a release executable (the menu state embedded), the same start opens the
menu at once, and a headless run can load that state directly:

```sh
PS2_BOOT_STATE=1 ./build/pack-cnk/ps2run.exe --disc "PUT_ISO_HERE/Crash Nitro Kart.iso" \
    --frames 3320 --game-dir . --memcard test.ps2 \
    --frame-at 3310 --frames-dir shots --no-autostart
```

- Log: `[boot] the built-in menu state is ready (...)`, then
  `[state] loaded frame 3308`.
- `frame_03310.ppm` must show the main menu.
- `python tools/embed_boot_state.py --exe <exe> --check` verifies the blob.

Result: menu at frame 3310 from the state; frame 4000 from the normal boot.

## 1b. Cutscenes on

```sh
PS2_SKIP_CUTSCENES=0 ./build/pack-cnk/ps2run.exe --disc "PUT_ISO_HERE/Crash Nitro Kart.iso" \
    --frames 1500 --game-dir . --memcard test.ps2 \
    --frame-at 1200 --frames-dir shots --no-autostart
```

- The IPU summary must report decoded qwords (not zero).
- `frame_01200.ppm` shows an intro frame (for example, the "INTRINSIC
  ALCHEMY" logo).

## 2. Fast boot (windowed)

- Start with a fresh memory card, cutscenes off, and capture the window every
  ~0.5 s.
- The menu should appear almost immediately (the embedded state), not around
  50 s.
- Menu fps should settle at ~59.3-59.4.

Log sign: `[boot] cutscenes off, no save: opening the built-in menu state`, then
`[state] loaded frame 3308`.

## 3. Fast load

```sh
PS2_FAST_BOOT=5000 ./build/pack-cnk/ps2run.exe ... --frames 6200 ...
```

- Navigate to a race with `--press` (same frames as the autostart).
- The `LOADING...` screen should run at ~405 fps (almost no throttle).
- The race should return to ~59.2-59.4 fps.

## 4. Race

- Enter a track (for example, Inferno Island) and measure 20 s.
- Expected: stable 59-60 fps, without speeding up the game.

## 5. Controllers page

- Open the F1 menu -> `Controllers`.
- Check:
  - the pad is at the top center, with filled purple marks over the buttons
    that have a key and a red X where a button has none; the keys below are
    larger and the list scrolls when it does not fit;
  - the pad drawing highlights the buttons being pressed (green); the line of
    the pad being pressed gets a green frame;
  - the marks read as clickable: hovering one shows a white ring and the hand
    cursor, and a left-click on it starts the key capture for that button,
    exactly as `Enter` on its line; a right-click clears it;
  - while a line waits, that button's mark blinks orange and red;
  - assigning an input that another action already has takes it from that
    action: the old action keeps its other inputs (a keyboard key stays), and
    shows a red X when it has none; both lines are written to `keys.ini`;
  - a pad button, a trigger and a stick direction can be assigned, and a
    keyboard key can stay on the same action;
  - **Clear all keys** (confirm twice) leaves every button with a red X;
    **Put back the default keys** restores the defaults;
  - clicking a controller line (1-4) or pressing `TAB` selects the one the
    picture follows;
  - every controller in `joy.cpl` is listed: a device SDL has no layout for
    logs `[pad] ... has no known button layout: using the generic one` and is
    shown with its name instead of "empty"; with no controller, line 1 reads
    `Keyboard`;
  - with one controller connected it is port 1; unplug the first of two and
    the remaining one moves to port 1;
  - the port list and the button/key list are fully visible below the pad, and
    the message area holds two lines instead of clipping them;
  - the page uses the same input path as the game;
  - any pad button can be tested without leaving the page;
  - with four controllers (or four of the pad test's virtual pads) all four
    lines show a pad, and each one drives its own player in the game.

## 5b. Four-player race

- Connect four controllers (or run the pad test, which plugs four virtual
  pads into the four ports) and check that all four lines of the Controllers
  page show a pad.
- `MULTIPLAYER` -> `RACE MODE` -> `SINGLE RACE` -> track, then `START` on each
  controller on the "PRESS START BUTTON TO JOIN!" screen (one at a time),
  then `START GAME!!!`.
- Expected: four quadrants, each controller moving only its own player.
- Expected speed: the four-player split screen is the heaviest scene the port
  has. On the reference machine (Windows 11, Core i7-9750H, 32 GB, GeForce RTX
  2060, Direct3D 12, windowed, default settings) it runs at **55-59 fps**
  (median frame 17.1-17.8 ms), against 26 fps before the first round of changes.
  Single-player racing still shows 59-60 fps.
- Headless form (the sequence used for the measurements; `--press p1:...`
  drives player 1, and `p2`-`p4` the others):

  ```
  ps2run.exe --disc <iso> --window --frames 8900 --no-autostart \
      --load-state <menu.state> --press p2:1000:l3:1 --press p3:1000:l3:1 \
      --press p4:1000:l3:1 --press 3440:down:6 ... --press 6200:cross:6
  ```

  `PS2_FRAME_LOG` writes one line per frame; the race starts at frame 8200 in
  that sequence.

## 6. On-screen info

- F1 -> `On-screen info`: switch between `off`, `fps` and `detailed`.
- The text must appear in the top-left corner over the game.
- `detailed` shows fps, CPU, GPU, memory and audio.
- The value must persist in `keys.ini` (`info = ...`).

## 7. Packaged release

- Run `CrashNitroKart.exe` from the ZIP with the ISO in `PUT_ISO_HERE/`.
- Confirm it reaches the menu and that no DLL is missing.
- Confirm the ZIP contains no ISO, assets, saves, logs or `games/`.

## Reference results

| Test | Result |
|---|---|
| Boot (windowed, release, cutscenes off) | menu at once from the built-in state |
| Boot (headless, `PS2_BOOT_STATE=1`) | `[state] loaded frame 3308`; menu at frame 3310 |
| Boot (headless, cutscenes hidden, no state) | menu at frame 4000 |
| Cutscenes on | IPU decodes; intro frames at frame 1200 |
| Menu | 59.3-59.4 fps |
| `LOADING...` | ~405 fps (fast-forward) |
| Race (Inferno Island) | 59.2-59.4 fps |

## Notes

- Headless runs are faster than windowed runs; do not compare fps between them.
- `PS2_FRAME_LOG` writes these columns:
  `frame wall_ms cpu_ms wait_window_ms wait_sound_ms shapes interpreted audio_ms`.
- A black screen for a few seconds when entering a new track is the recompiler
  translating it for the first time; it is not a port bug.
