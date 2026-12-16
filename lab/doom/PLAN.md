# Doom on the guide's CPU: plan and notes

Goal: Doom (id Software, 1993), by way of Frenkel Smeijers' Doom8088 (a port of GBADoom to 16-bit DOS PCs), running on the guide's RV32I CPU with the multiplier, drawing into a pixel screen used as memory and read from keys. Started 2026-12-16.

## Rights

Doom8088 is GPL v2, as is the Doom source it comes from. `DOOM1.WAD` is id Software's shareware episode, freely redistributable only unmodified; this one has been rearranged by Doom8088's `jWadUtil`, and comes from Doom8088's own release. `fetch.sh` downloads both; nothing from them is in this repository but the patches. Decide before publishing anything built from them.

## Source

`fetch.sh` clones Doom8088 (`FrenkelS/Doom8088`, commit `b3073a2`, which builds 32-bit `C_ONLY` code) into `doom8088/`, applies `patches/*.patch`, and extracts `DOOM1.WAD` from the `v20260304` VGA release into `wad/`. Both are gitignored. The WAD's format has not changed between the release and the commit.

Doom8088 builds for VGA mode 13h with `i_vvga13.c`: a 240x160 picture (a view of 128 lines and a status bar of 32) in a byte buffer, one byte a dot, copied to the VGA card each frame. `VIEWWINDOWWIDTH` (60, 120, or 240) is how many columns the view renders, each drawn 4, 2, or 1 dots wide. `FLAT_SPAN` draws floors and ceilings as flat colors, not textures.

| Files | Fate |
|---|---|
| everything but those below | game, compiled as it is |
| `i_vvga13.c` | video, patched to copy its picture to the pixel screen and set the screen's palette (`patches/0002-tinylogic-video.patch`) |
| `i_main.c`, `i_system.c`, `i_audio.c` | replaced by `platform/i_tl.c` |
| `a_*.c`, `i_vmodey.c` and the other video files | not built |

Patches:

- `0001-activeplats-prev.patch`: `P_AddActivePlat` set `prev` to the old list head, not to the list's head pointer. PrBoom has it right. Clang refuses the incompatible pointer types.
- `0002-tinylogic-video.patch`, all under `#if defined TINYLOGIC`: the 240x160 picture is drawn into a buffer in memory and copied each frame (`tl_show8`, `../common/README.md`) to the middle of the 320x200 pixel screen, the status bar only when it was redrawn; the palette goes to the screen's palette (`tl_set_colour`); `I_FinishUpdate` counts frames; no screen melt (it needs a second picture); `singletics` is on when built with `TL_FRAME_TICS`; `R_DrawColumnFlat` writes one column's width (it wrote 4 dots a row, which overdraws at 120 and misaligns at 240).
- `0003-writable-colormap.patch`: `fullcolormap` is declared `const` but filled from the `COLORMAP` lump at start, so under `TINYLOGIC` it is not `const`, and is placed with the writable data instead of in the write-protected memory.

## Memory

The board has one Big Memory at address 0 for code and data. The board loads one file, `image.bin`, at address 0, four bytes a word, low byte first: the program, then a file archive holding the WAD, as the shared runtime lays them out (`../common/README.md`).

| Bytes | Holds |
|---|---|
| `0` to `0x299C4` | code (129 KB) and read-only data (38 KB), in the board's write-protected first 64K words (to `0x3FFFF`) |
| `0x40000` to `0x537A0` | data and `.bss` (78 KB) |
| `0x537A0` to `0x1CA5B4` | the archive: `DOOM1.WAD` (1,535,426 bytes) |
| from there | heap; Doom8088 takes its 640 KB zone from it at start |
| below `0x00400000` | stack (256 KB), growing down |

The program reads the WAD with `fopen`, `fread`, and `fseek` over the archive, so it copies each lump it uses into the zone, as it would from a disk. `build.sh` sets the stack's top to 4 MB.

`image.bin` is 469,357 words, zeros included up to `0x40000`. With the stack at 4 MB the memory needs 1M words; about 1.9 MB is free between the zone and the stack, so 640K words would do with the stack moved down.

## Devices

| Address | Device |
|---|---|
| `0x40000000` to `0x4000F9FF` | pixel screen: 320x200 dots, a byte a dot holding a colour number |
| `FFFFFFD8` (store) | the screen's palette: colour number in bits 24 to 31, `0xRRGGBB` below |
| `FFFFFFD4` (load) | clock: milliseconds (`../common/README.md`) |
| `FFFFFFE0` to `FFFFFFEC` (load) | keys, as [`additions/keyboard.md`](../../additions/keyboard.md) |
| `FFFFFFF4` (store) | text screen: start-up messages and errors |

The pixel screen is a pixel screen part in memory mode (`../../additions/big-memory-plan.md`): 320x200 dots, each byte a colour number shown through the screen's palette of 256 colours. Doom's 240x160 picture sits in its middle, at (40, 20). Doom changes the whole palette (256 entries) when the player is hurt or picks something up: 256 stores to the palette, which the screen shows at once. The copy to the screen is a plain copy of 8 words a step. Frame rates below were measured with the earlier copy through a palette in software (about 5 instructions a dot) and are not yet measured again.

Time comes from the clock device: `I_GetTime` counts 35 tics a second, and the game runs as many tics as have passed before each frame, up to four (Doom's own limit), so it keeps real time down to about 9 frames a second and slows below that. Built with `-DTL_FRAME_TICS` it needs no clock: one frame is one tic, so the game runs in slow motion when frames are slow, and never skips. `-timedemo` always runs one tic a frame, and with the clock it reports frames a second at the end. In the emulator the clock counts instructions at 2.3 MHz (`-c` sets another speed).

Keys (`platform/i_tl.c`): arrows walk and turn, Ctrl fires, Space or Enter opens doors (and selects in menus), Shift runs, Alt strafes, comma and period strafe too, Tab shows the map, Delete or Backspace opens the menu, minus and equals zoom the map, the brackets switch weapons, and letters reach the game for cheats. Esc never reaches the board (Tiny Logic takes it for the editor), so Delete stands in for it. The text screen shows these controls at start-up.

## Steps

1. **Emulator**: `../elite/emu/rvemu.c` with options for one memory (`-U words`), files loaded at addresses (`-L file@address`), and the pixel screen (`-S 320x200`, each frame written as a PPM with `-o`). Frames end at `I_FinishUpdate` (`-F`). Done.
2. **Runtime**: first its own, now the shared one in `../common/` (the C library, files from the image's archive, division from compiler-rt with Elite's `__udivsi3`), with stand-in DOS headers in `platform/dos/`. Done.
3. **Platform layer** (`platform/`) and the video patch. Done: the title screen, menus, and demos draw correctly in the emulator, and `demo3` plays to its end in sync at every view width.
4. **Benchmark** the view widths (below). Done.
5. **In the game**: the Big Memory, the pixel screen and its decode, the clock, then the program on the board.
6. **Make it faster** (options below).

## Benchmark

`./build.sh tdW -DVIEWWINDOWWIDTH=W '-DDOOM_ARGS="-timedemo","demo3",'`, then

```sh
../common/build/rvemu -U 0x100000 -L build/tdW/image.bin@0 -S 320x200 -F I_FinishUpdate build/tdW/doom.elf
```

The demo's end prints the frames a second at 2.3 MHz (9.2 for the 60-wide build).

`demo3` (E1M7) is 2,134 tics, one frame each. Instructions a frame, leaving out the first frame (start-up, 9.3M); frames a second assume 2.3 MHz and one instruction a clock:

| View width | Median | 90th percentile | Worst | Frames/s median | 90th percentile | Worst |
|---|---|---|---|---|---|---|
| 60 | 238,600 | 334,400 | 579,500 | 9.6 | 6.9 | 4.0 |
| 120 | 380,800 | 521,500 | 839,500 | 6.0 | 4.4 | 2.7 |
| 240 | 623,700 | 857,100 | 1,289,000 | 3.7 | 2.7 | 1.8 |

Where the 60-wide build spends its instructions (`-p`, the whole demo):

| Function | Share |
|---|---|
| `R_DrawColumnSprite` (textured wall and sprite columns) | 34.9% |
| `__udivsi3` (about 113 instructions a divide, 830K divides) | 17.4% |
| `R_RenderBSPNode` | 14.4% |
| `R_DrawColumnFlat` (floors, ceilings, sky) | 3.6% |
| `R_PointToAngle16` | 3.2% |
| everything else | 26.5% |

Most divides come from `R_RenderBSPNode` (wall scales) and `R_PointToAngle16`.

## Options to make it faster

- A faster divide: a reciprocal table and the multiplier, or a hardware divider. Up to the 17% above.
- Shorter view: `VIEWWINDOWHEIGHT` below 128 lines would save drawing in proportion. Untested; the macro can be set, but the rest of the code may assume 128.
- Walls in flat colors (`-DFLAT_WALL`, which Doom8088 offers for its slowest machines; `-DONE_WALL_TEXTURE` is a milder step). Built and run: sprites stay textured, and `demo3` runs at 13.1 frames a second at 60 wide (9.2 textured) and 8.6 at 120 wide (5.8 textured), on average over the demo.
- Reading lumps straight from the WAD in memory instead of copying them into the zone: small (`memcpy` and `memchr` together are about 1.3%), but it frees most of the 640 KB.
