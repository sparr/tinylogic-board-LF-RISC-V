# Dune II on the guide's CPU: plan and notes

Goal: Dune II (Westwood Studios, 1992) by way of OpenDUNE, a reimplementation of its engine in C, running on the guide's RV32I CPU with the multiplier and one Big Memory, drawing on the 320x200 pixel screen and played by touch and keys. Started 2026-12-16.

## Rights

OpenDUNE is GPL v2. Nothing from it is in this repository but the files in `platform/`, which are new. The game's data is Westwood's (now Electronic Arts') and is not fetched or published: put it in `data/` (gitignored).

## Source

`fetch.sh` clones OpenDUNE at commit `5b3905d` (2026-11-29) into `src/`. It needs no patches: OpenDUNE's own DOS build is close to this CPU, and `build.sh` builds it as DOS (`-DDOS`).

- The DOS build draws screen 0, including its own mouse pointer, into the frame buffer that `Video_GetFrameBuffer` returns, which is the pixel screen itself, so nothing is copied. `Video_SetPalette` writes the screen's palette (6-bit VGA values widened to 8 bits), which shows at once.
- Its timer is polled: `SleepAndProcessBackgroundTasks` runs the timer callbacks from `Timer_GetTime`, which reads `gettimeofday`, which the shared runtime takes from the clock device.
- Files are read from a `DATA` folder; the archive holds `data/` under that name. Saves, `dune.cfg`, and the logs (`error.log`, `output.log`) are written to files in the heap, which last until the CPU stops.

| Files | Fate |
|---|---|
| `video/video_dos.c` | replaced by `platform/video_tl.c` |
| `rev.c` (made by `configure`) | `platform/rev.c` |
| audio | `dsp_none.c` and `midi_none.c`: no sound |
| scalers, `crashlog_win32.c`, threads, other systems' drivers | not built |
| everything else | built as it is, as `source.list` picks it for DOS |

`platform/opendune.ini` goes into the archive: English, `dune2_enhanced=1` (OpenDUNE's fixes and conveniences), and `framerate=30`, how often keys and touch are read.

## Data

Dune II 1.07 (the version OpenDUNE expects; it names "1.07eu" in its error), its `*.PAK` files in `data/`, any case. The sound and music files can be left out, since the port has no sound. The DOS release `Dune-II-The-Building-of-a-Dynasty_DOS_EN.zip` holds them at its top level; copy its 13 `*.PAK` files. Leaving out `SOUND.PAK`, `VOC.PAK`, and `INTROVOC.PAK` would save about 2.5 MB of the 7.6 MB image; untested.

## Memory

The program takes 474 KB (code 300 KB, constants 43 KB, data and `.bss` 132 KB). The archive adds the data's size, then the heap holds OpenDUNE's screens 1 to 4 and its other buffers. The stack's top is the shared runtime's default, 16 MB; measure the heap's use once the data is in.

## Devices

| Address | Device |
|---|---|
| `0x40000000` to `0x4000F9FF` | pixel screen: 320x200 dots, a byte a dot holding a colour number |
| `FFFFFFD8` (store) | the screen's palette: colour number in bits 24 to 31, `0xRRGGBB` below |
| `FFFFFFD8` (load) | touch: the mouse |
| `FFFFFFD4` (load) | clock in milliseconds: the game's timers |
| `FFFFFFE0` to `FFFFFFEC` (load) | keys, sent to the game as AT scancodes |
| `FFFFFFF4` (store) | text screen: start-up messages and errors |

Touch: a touch moves the pointer there and presses the left button until it ends; a touch that starts while Ctrl is held presses the right button instead (deselects, cancels). The pointer stays where the last touch left it. Keys: every letter, digit, punctuation key, F1 to F12, arrows, Page Up and Down, End, Insert, Enter, Space, Backspace, Tab, the Shifts, left Ctrl, and left Alt, as on a PC. Esc never reaches the board (Tiny Logic takes it for the editor), so Delete is sent as Esc. The text screen shows these controls at start-up.

`Video_SetOffset`, the screen shake of big explosions, does nothing.

## Steps

1. **Build**: done. `./build.sh` links. With no data the program starts, finds no `DATA` folder or no data in it, reports it, and halts, in the emulator.
2. **Run with data**:

   ```sh
   ./build.sh
   ../common/build/rvemu -U 0x400000 -L build/game/image.bin@0 -S 320x200 -F tl_frame -o out -e 30 build/game/dune2.elf
   ```

   `-F tl_frame` ends a frame at each input poll (30 a second of game time). Touch can be scripted with `-t` and keys with `-k` or `-T`; `-U` may need raising to fit the data.
3. **Benchmark**: OpenDUNE records a game's input with `debug_log_game=1` in `opendune.ini` and plays it back with `debug_log_game=2` (the file `DUNE.LOG`). Record a few minutes of the first mission, either in the emulator with a touch script or with OpenDUNE on a PC, then play it back with the log in the archive and count instructions per second of game time. OpenDUNE runs the game at a fixed tick rate from the clock; what matters is whether a 2.3 MHz CPU keeps up with the ticks during a battle, and how often it redraws.
4. **In the game**: the pixel screen, the clock, touch on the pixel screen, and the keys.
