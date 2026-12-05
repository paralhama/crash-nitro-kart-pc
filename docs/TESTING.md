# Testing

The scripts used during development live in the `work/` folder, outside this
repository. Below is what each one checks and the measured results. To repeat,
use the player's ISO and a fresh memory card.

## 1. Boot to the menu (headless)

```sh
./build/pack-cnk/ps2run.exe --disc "PUT_ISO_HERE/Crash Nitro Kart.iso" \
    --frames 4200 --game-dir . --memcard test.ps2 \
    --frame-at 4000 --frames-dir shots
```

- Create the `shots` folder first; the runtime does not create it.
- `frame_04000.ppm` must show the main menu (`ADVENTURE`, `SINGLE PLAYER`,
  `MULTIPLAYER`, ...).
- Convert with `ppm2png.py` to check it.

Result: menu at frame 4000; full boot in about 13 s on the release build.

## 2. Fast boot (windowed)

- Start with a fresh memory card and capture the window every ~1.5 s.
- The menu should appear around 10–13 s, not around 50 s.
- Menu fps should settle at ~59.3–59.4.

Log sign: `[boot] ... fast until frame 3200`.

## 3. Fast load

```sh
PS2_FAST_BOOT=5000 ./build/pack-cnk/ps2run.exe ... --frames 6200 ...
```

- Navigate to a race with `--press` (same frames as the autostart).
- The `LOADING...` screen should run at ~405 fps (almost no throttle).
- The race should return to ~59.2–59.4 fps.

## 4. Race

- Enter a track (for example, Inferno Island) and measure 20 s.
- Expected: stable 59–60 fps, without speeding up the game.

## 5. Controllers page

- Open the F1 menu → `Controllers`.
- Check:
  - the pad drawing highlights the buttons being pressed;
  - remapping a key writes it to `keys.ini`;
  - the page uses the same input path as the game;
  - any pad button can be tested without leaving the page.

## 6. On-screen info

- F1 → `On-screen info`: switch between `off`, `fps` and `detailed`.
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
| Boot (windowed, release) | ~13 s to the menu |
| Menu | 59.3–59.4 fps |
| `LOADING...` | ~405 fps (fast-forward) |
| Race (Inferno Island) | 59.2–59.4 fps |
| Frame 4000 headless | main menu |

## Notes

- Headless runs are faster than windowed runs; do not compare fps between them.
- `PS2_FRAME_LOG` writes these columns:
  `frame wall_ms cpu_ms wait_window_ms wait_sound_ms shapes interpreted audio_ms`.
- A black screen for a few seconds when entering a new track is the recompiler
  translating it for the first time; it is not a port bug.
