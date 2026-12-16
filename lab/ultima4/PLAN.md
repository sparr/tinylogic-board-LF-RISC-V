# Ultima IV on the guide's CPU: plan and notes

Goal: Ultima IV: Quest of the Avatar (Origin Systems, 1985) by way of xu4 as of its last C version, running on the guide's RV32I CPU with the multiplier and one Big Memory, drawing on the 320x200 pixel screen in the DOS version's EGA graphics, and played from keys. Started 2026-12-16.

## Rights

xu4 is GPL v2. Nothing from it is in this repository; `platform/` is new code. The game's data is Origin's (now Electronic Arts'); EA gave the DOS version away, and GOG offers it free, but it is not fetched or published here. Put it in `data/` (gitignored).

## Source

`fetch.sh` clones xu4 from Codeberg at commit `85b179b5` (2004-05-07), its last commit before the move to C++, into `src/`. It needs no patches: `platform/` supplies what xu4 takes from libraries.

| xu4 needs | `platform/` gives |
|---|---|
| SDL 1.2 video (`screen_sdl.c`, `image_sdl.c`, `u4_sdl.c`) | `SDL.h` and `sdl_tl.c`: surfaces of 8 bits a dot, the video surface being the pixel screen itself, blits with color keys, fills, palettes |
| SDL events and timer (`event_sdl.c`) | `event_tl.c` in its place: keys with repeat, touch on xu4's mouse areas, the game's timer from the clock |
| SDL_mixer (`music.c`, `sound.c`) | `SDL_mixer.h`: no sound; music and sound volumes are 0 in the settings, so nothing is loaded |
| libxml2 (`xml.c` and the files that read `conf/*.xml`) | `libxml/` and `minixml.c`: a small parser into libxml2's tree, without DTDs or validation. It reads all 12 of xu4's configuration files into the same elements and attributes as Python's parser |
| zlib and `unzip.c` (reading `ultima4.zip`) | `zlib.h` and `unzip_none.c`: no zip file opens; `build.sh` unpacks `ultima4.zip` on the host instead |

Every surface is 8 bits a dot. The video surface's pixels are the pixel screen, so `SDL_UpdateRect` copies nothing. The palette is fixed, written to the screen's palette once at start: xu4's 16 EGA colors (from `conf/egaPalette.xml`) as entries 0 to 15, then a 6x6x6 color cube and grays. The EGA images use the same 16 colors, so they are copied as they are. A surface xu4 asks for with 32 bits holds indexes into that palette, with 255 for a transparent dot.

## Data

`data/` takes Ultima IV for DOS, either as `ultima4.zip` (unpacked by `build.sh`) or as its files (`WORLD.MAP`, `*.EGA`, `*.TLK`, `*.ULT`, `*.CON`, `*.DNG`, and the rest). A zip of the DOS game, such as `Ultima_IV_-_Quest_of_the_Avatar_1985.zip`, can be copied in as `ultima4.zip`. The VGA upgrade (`u4upgrad.zip`) is not used: the screen keeps to the EGA graphics.

The archive holds `conf/` (xu4's XML), `graphics/ega/` (xu4's own EGA images), `.xu4rc` (the settings, from `platform/xu4rc`: scale 1, EGA, point filter, no music or sound, no XML validation), and the game's files at its top.

## Memory

The program takes 307 KB (code 250 KB, constants 38 KB, data and `.bss` 18 KB). The archive adds xu4's 121 KB of configuration and graphics and the game's files. The heap then holds the images, maps, and saves. The stack's top is the shared runtime's default, 16 MB; measure the heap's use once the data is in.

Saved games (`party.sav` and the others) and the settings are written to files in the heap, which last until the CPU stops.

## Devices

| Address | Device |
|---|---|
| `0x40000000` to `0x4000F9FF` | pixel screen: 320x200 dots, a byte a dot holding a colour number |
| `FFFFFFD8` (store) | the screen's palette: colour number in bits 24 to 31, `0xRRGGBB` below |
| `FFFFFFD8` (load) | touch: xu4's mouse areas |
| `FFFFFFD4` (load) | clock in milliseconds: the game's turn timer, key repeat, and pauses |
| `FFFFFFE0` to `FFFFFFEC` (load) | keys |
| `FFFFFFF4` (store) | text screen: errors |

Keys are Ultima IV's: letters give commands, arrows move, Enter, Delete (as Esc, which never reaches the board), Space, Backspace, digits, and Alt with a letter for xu4's extras. A held key repeats after half a second, as xu4's settings ask. With the mouse enabled (the default), a touch on one of xu4's mouse areas gives the command its right button would: on the map, a move toward that side. With Ctrl held, a touch gives the left button's command (Enter on the map). The text screen lists the letter commands at start-up.

## Steps

1. **Build**: done. `./build.sh` links. With no data the program starts, reads its settings, parses xu4's configuration (about 11 million instructions, 5 seconds at 2.3 MHz), finds no game files, reports it, and halts, in the emulator.
2. **Run with data**:

   ```sh
   ./build.sh
   ../common/build/rvemu -U 0x400000 -L build/game/image.bin@0 -S 320x200 -F tl_frame -o out build/game/u4.elf
   ```

   `-F tl_frame` ends a frame at each screen update. Type with `-T`.
3. **Measure**: the time from start to the title screen, and the instructions each move takes on the world map. Ultima IV is turn-based, so speed matters only as the delay between a key and the screen.
4. **In the game**: the pixel screen, the clock, and the keys.
