# Simon Tatham's Puzzles on the guide's CPU: plan and notes

Goal: Simon Tatham's Portable Puzzle Collection, all 40 puzzles in one program, running on the guide's RV32I CPU with the multiplier and one Big Memory, drawn on the 320x200 pixel screen and played by touch and keys. Started 2026-12-16.

## Rights

The collection is MIT licensed. `fetch.sh` clones it; nothing from it is in this repository (`src/` is gitignored). It needs no game data.

## Source

`fetch.sh` clones the collection at commit `8291b01` (2026-11-28) into `src/` and applies `patches/`:

- `0001-grid-square-incentre.patch`: under `TINYLOGIC`, `grid_find_incentre` gives a square's centre directly. The general search costs about 1M instructions a cell in software floating point, so Mines, which finds the centre of every cell, took 34 s to start a 9x9 game; it now takes 0.4 s.

`build.sh` builds the files `CMakeLists.txt` builds for the collection's one-program form (`COMBINED`), every puzzle but the template `nullgame`, and `platform/tl_front.c`, the front end. `-DNO_TGMATH_H` uses `math.h` in place of `tgmath.h`, which the runtime does not have. `mkfont.py` draws a TrueType font (`TL_FONT`, or the bold sans serif font `fc-match` finds) at 21 sizes from 6 to 64 pixels into `build/NAME/gen/font.h`, which takes 270 KB of the program.

`tl_front.c`:

- The menu: every puzzle, chosen by touch, or the arrows and Enter.
- A puzzle: its area is the top 176 rows, laid out at the largest size that fits. Below it are the status line (the puzzle's own, or its name and whether it is solved) and the buttons Menu, New, Restart, Undo, Redo, Solve, and Size (each puzzle's presets in turn).
- Drawing: rectangles, lines, circles, polygons (the collection's own `draw_polygon_fallback`), text, clipping, and blitters, straight to the pixel screen as colour numbers. The screen's palette holds them: entries 0 up are the puzzle's colours, set when a puzzle starts, and 250 to 254 the front end's.
- Touch: the left mouse button, with drags; the right button if Ctrl is held when the touch starts, the middle button if Shift is.
- Keys: the arrows are the puzzles' cursor keys, Enter and Space their two select keys, and characters pass through (so `u`, `r`, and `n` are undo, redo, and new game). Delete (or Esc, which never reaches the board) returns to the menu. The text screen shows the controls at start-up.
- Time: the main loop runs every 20 ms of the clock; the puzzles' timers (animations, flashes, Mines' clock) run from it.

## Memory

The program takes 1.36 MB (code 1.0 MB, constants 344 KB of which the font is most). There is no archive. The heap holds the puzzles' states and undo chains, which are small.

## Devices

| Address | Device |
|---|---|
| `0x40000000` to `0x4000F9FF` | pixel screen: 320x200 dots, a byte a dot holding a colour number |
| `FFFFFFD8` (store) | the screen's palette: colour number in bits 24 to 31, `0xRRGGBB` below |
| `FFFFFFD8` (load) | touch |
| `FFFFFFD4` (load) | clock in milliseconds |
| `FFFFFFE0` to `FFFFFFEC` (load) | keys |
| `FFFFFFF4` (store) | text screen: the controls, and each new game's generation time |

## Results

In the emulator at 2.3 MHz, every puzzle starts and draws its first game correctly at its default size. Generating a new game, one seed each:

| Time | Puzzles |
|---|---|
| under 0.5 s | Black Box, Bridges, Cube, Dominosa, Fifteen, Flip, Guess, Inertia, Mines, Net, Netslide, Pegs, Same Game, Signpost, Singles, Sixteen, Tents, Twiddle, Unequal, Untangle |
| 0.5 to 4 s | Galaxies 3.1, Light Up 1.2, Magnets 0.8, Map 3.7, Mosaic 3.0, Palisade 2.2, Pattern 1.5, Range 2.3, Rectangles 0.8, Slant 3.0, Solo 1.7, Towers 1.6, Train Tracks 0.9, Unruly 0.8 |
| slow | Keen 7.6, Undead 9.6, Loopy 12.7, Pearl 19.1, Filling 29.0, Flood 46.2 |

Times vary with the seed. Most of the slow ones' time is software double-precision arithmetic (`__adddf3`, `__muldf3`, `__divdf3`); profile one with `-p`.

## Steps

1. **Build**: done.

   ```sh
   ./fetch.sh
   ./build.sh
   printf '3 146 45\n5 -\n' > mines.touch      # touch Mines on the menu
   ../common/build/rvemu -U 0x400000 -L build/game/image.bin@0 -S 320x200 -F tl_frame -f 60 -t mines.touch -o out -e 10 build/game/puzzles.elf
   ```

   Each frame is 20 ms of the clock. On the menu, puzzle `i` (0 to 39, in the menu's order) is at x = `i / 14 * 106 + 40`, y = `14 + i % 14 * 13 + 5`.
2. **Speed**: if the slow generators matter, profile them for the floating point they use; single precision, or fixed point in the hot spots, would help.
3. **In the game**: the pixel screen, the clock, touch, and the keys.
