# Final Fantasy on the guide's CPU: plan and notes

Goal: Final Fantasy (Square, 1987; the NES version as released in the USA in 1990) by way of ff1-recomp, a reimplementation of the game in C that reads its data from the player's ROM, running on the guide's RV32I CPU with the multiplier and one Big Memory, drawing on the 320x200 pixel screen and played from keys. Started 2026-12-16.

## Rights

ff1-recomp is MIT. Nothing from it is in this repository but `patches/`; `platform/tl_main.c` is new, following the structure of its `main.c`. The ROM is Square Enix's and is not fetched or published: put it in `data/` (gitignored).

## Source

`fetch.sh` clones ff1-recomp at commit `0363a85` (2026-11-06) into `src/` and applies one patch (below). The game is plain C99 with SDL 3 only in `main.c`, `input.c`, and `audio.c` (and `ff1core.c`, its library front end, not built here); `platform/tl_main.c` replaces those three.

ff1-recomp draws each frame into a 256x240 buffer of palette RAM entries (0 to 31) and a 32-entry palette RAM of NES colors, as the NES's PPU would. Each picture shown:

- the screen's palette follows palette RAM through the NES master palette (`data/generated/palette_data.h`) and the color emphasis bits; entries 32 to 63 are the same colors in grey, for FF1's monochrome columns. Only entries that change are stored.
- the buffer's rows are copied (`tl_show8`) to the pixel screen, with the picture's shake offsets and blanked rows applied as `Ppu_ToRGBA` applies them. The 256 columns sit in the middle of the 320 (x 32 to 287). The screen shows 200 of the NES's 240 rows, rows 20 to 219 at first; Page Up and Page Down pan 2 rows a frame, and Home centres the picture again.

`ppu.c`'s `Ppu_DrawBgTile`, under `TINYLOGIC` (set by `build.sh`), draws a tile that is wholly inside the clip rectangle a row at a time, 4 dots a word, through a table that spreads each bit plane byte into 8 dots. The pictures are the same as before, with far fewer instructions. It is `patches/0001-bg-tile-fast-path.patch`, which `fetch.sh` applies.

The game logic runs in whole NES frames, 60.0988 a second, from the clock, with up to 20 logic frames between pictures (`main.c` allows 4): a picture takes several NES frames' time on the board, and the logic is cheap, so the game keeps its speed. The controls are printed on the text screen at start-up. Built with `TL_EVERY_FRAME`, it runs one logic frame for each picture instead, whatever the time.

## Data

A ROM of Final Fantasy (USA) for the NES, with SHA-1 `c9cfbf5455085e198dce039298b083cd6fc88bce` (ff1-recomp checks it), as any `*.nes` file in `data/`. `build.sh` puts the first one into the archive as `FinalFantasy.nes`. The save (`ff1.sav`, the game's battery RAM) is written to a file in the heap, which lasts until the CPU stops.

## Memory

The program takes 645 KB: code 163 KB, constants 4 KB, and data and `.bss` 477 KB, most of it the game's tables that `romdata.c` fills from the ROM at start. The ROM adds 256 KB to the archive. The stack's top is the shared runtime's default, 16 MB.

`.bss` lies in the image as zeros, before the archive, and the image is padded with zeros to `00040000` before `.data`, so it is about 735 KB plus the ROM (991 KB in all).

## Devices

| Address | Device |
|---|---|
| `0x40000000` to `0x4000F9FF` | pixel screen: 320x200 dots, a byte a dot holding a colour number |
| `FFFFFFD8` (store) | the screen's palette: the NES colours in use |
| `FFFFFFD4` (load) | clock in milliseconds |
| `FFFFFFE0` to `FFFFFFEC` (load) | keys |
| `FFFFFFF4` (store) | text screen: the controls at start-up, and errors |

The NES controller on keys: arrows; A is Z, Space, or Ctrl; B is X, Backspace, or Alt; Select is Shift or Tab; Start is Enter.

The copy costs about 280,000 instructions a picture: on the intro and title a picture takes about 770,000 instructions in all (490,000 before the pixel screen), 3 pictures a second at 2.3 MHz.

## Steps

1. **Build**: done. `./build.sh` links. With no ROM the program starts, reports that it cannot read `FinalFantasy.nes`, and halts, in the emulator. With a file of the right size that is not the ROM, it hashes it (14 million instructions, 6 seconds at 2.3 MHz), reports a different version, and halts.
2. **Run with the ROM**:

   ```sh
   ./build.sh
   ../common/build/rvemu -U 0x400000 -L build/game/image.bin@0 -S 320x200 -F tl_frame -o out -e 30 build/game/ff1.elf
   ```

   `-F tl_frame` ends a frame at each picture shown. Keys can be scripted with `-k`.

   Done with the ROM (SHA-1 checked as above): the intro text scrolls and the title menu (CONTINUE, NEW GAME, RESPOND RATE) appears. On the intro and title a picture took about 490,000 instructions on the earlier 256x240 palette screen, and takes about 770,000 with the copy to the pixel screen.
3. **Benchmark**: `./build.sh bench -DTL_NEW -DTL_EVERY_FRAME` starts on the map with no title, with ff1-recomp's debug party (level 10, for its own testing), and runs one logic frame a picture; count the instructions a frame walking on the world map, in a town, and in a battle. The game wants 60 logic frames a second. Below that it slows; logic frames are cheap next to drawing, so the pictures a second matter most.
4. **In the game**: the pixel screen, the clock, and the keys.

## Options to make it faster

- Skip the ROM's SHA-1 at start (6 seconds): `build.sh` could check it on the host instead, with a small patch to `rom.c`.
- Fewer pictures than logic frames: draw every second or third frame, as `MAX_FRAMES_PER_LOOP` already allows when frames are slow.
