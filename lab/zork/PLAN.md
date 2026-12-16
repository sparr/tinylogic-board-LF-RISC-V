# Zork I, II, and III on the guide's CPU: plan and notes

Goal: Infocom's Zork trilogy, by way of Frotz's dumb front end (`dfrotz`), running on the guide's RV32I CPU with the multiplier and one Big Memory, printing to the text screen and read from the keyboard of key parts. Started 2026-12-16.

## Rights

Frotz is GPL v2 or later. The Zork I, II, and III story files are from Infocom's source, which Microsoft released under the MIT license in the `historicalsource` repositories. `fetch.sh` downloads both; neither is in this repository (`src/` and `data/` are gitignored).

## Source

`fetch.sh` clones Frotz at commit `042d7bc` (2026-09-21) into `src/` and downloads `zork1.z3`, `zork2.z3`, and `zork3.z3` (version 3 story files) into `data/`, each from a pinned commit. Frotz needs no patches:

| Files | Fate |
|---|---|
| `src/src/common/*` | built: the Z-machine |
| `src/src/dumb/*` | built: the dumb front end, which reads lines from `stdin` and prints to `stdout` |
| `platform/defs.h`, `platform/hash.h` | in place of what Frotz's `Makefile` writes: no Blorb, sound, or graphics, 25 undo slots |
| `platform/libgen.h` | `basename` as Frotz's own `my_basename` |
| `platform/tl_dumb.c` | the arguments, and the keyboard as `stdin` |

`tl_dumb.c` starts `dfrotz -m -p -w 40 zork1.z3`: no MORE prompts, plain ASCII, and lines 40 columns wide. `-DTL_STORY='"zork2.z3"'` picks another story and `-DTL_COLUMNS='"64"'` another width. `stdin` reads a line from the keyboard and echoes each character to the text screen as it is typed. Backspace drops the last character from the line, but the text screen cannot erase it, so nothing is printed for it. Other keys are ignored. At start the text screen shows how to play: type commands and press Enter. While waiting for a key it calls `tl_frame`, the emulator's frame marker.

The status line (the room, score, and moves) is printed before each turn's output, as `dfrotz` does.

## Data

The story files in `data/`. `build.sh` packs all three into the archive; the build picks which one runs. Saves (`zork1.qzl` by default) go to files in the heap, which last until the CPU stops.

## Memory

The program takes 115 KB (code 100 KB). The archive adds the three story files, 262 KB. The heap holds the story (about 90 KB), up to 25 undo states, kept as compressed differences of its dynamic memory, and the saves.

## Devices

| Address | Device |
|---|---|
| `FFFFFFE0` to `FFFFFFEC` (load) | keys |
| `FFFFFFF4` (store) | text screen |

No pixel screen, touch, or clock.

## Results

In the emulator, at 2.3 MHz:

- Start to the first prompt: 0.62M instructions, 0.27 s.
- A turn takes up to 0.71M instructions, 0.31 s (`take egg`, `up`, and the rest of the test).
- Save and restore work.
- Zork II and III start and print their first room.

The text screen's width and how it scrolls in the game are not known yet: choose `TL_COLUMNS` to suit it. The emulator prints each line the program ends with a newline.

## Steps

1. **Build**: done.

   ```sh
   ./fetch.sh
   ./build.sh
   printf '10 open mailbox\\n\n100 read leaflet\\n\n' > play.type
   ../common/build/rvemu -U 0x400000 -L build/game/image.bin@0 -F tl_frame -f 300 -T play.type build/game/dfrotz.elf
   ```

   Zork II: `./build.sh zork2 -DTL_STORY='"zork2.z3"'`, then the same run with `build/zork2/`.
2. **In the game**: the keyboard and the text screen. Set `TL_COLUMNS` to the text screen's width.
