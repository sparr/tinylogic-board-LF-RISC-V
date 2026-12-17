# Common runtime for game ports

A small C library and build helpers shared by the ports that run on the guide's CPU with one Big Memory for code and data (`../doom/PLAN.md`): RV32I with the Zmmul multiplier, about 2.3 MHz, one instruction a clock. Elite (`../elite/`) predates it and keeps its own runtime.

## Memory map

| Address | What |
|---|---|
| `0` | the program's code and constants: `.text`, `.rodata`, `.init_array` |
| `__writable` | `.data`, `.bss`: at `0x40000`, or right after the constants if they are longer |
| `__files` | the file archive, at the first 16-byte boundary after `.bss` |
| archive end to `__stack_top - __stack_size` | the heap (`malloc`) |
| `__stack_top - __stack_size` to `__stack_top` | the stack, growing down |
| `0x40000000` | the pixel screen as video memory: 320x200 dots, a byte a dot holding a colour number, dots in order `y * 320 + x`, 4 a word |
| `0xFFFFFFD0` and up | devices (address bit 31 set; bits 5 to 2 pick one) |

The Big Memory has a 24-bit address, 16 MB, and repeats above that up to `0x3FFFFFFF`. `__stack_top` defaults to `0x01000000`, the top of the 16 MB, and `__stack_size` to 256 KB. A port sets other values with `TL_LDFLAGS="--defsym=__stack_top=0x... --defsym=__stack_size=0x..."` when the Big Memory turns out a different size.

The board ignores stores to the first 64K words (bytes `0` to `0x3FFFF`), so everything a program writes is at `0x40000` or above; the emulator ignores them too, and reports the first. The board loads one image into the Big Memory at address 0: the program's bytes, padded to `__files`, then the archive. `.bss` is in the image as zeros; `crt0.S` clears it again anyway.

## Devices

`tl/tl.h` names them. The pixel screen shows colour numbers through its palette, so a program draws with colour numbers and sets the palette with `tl_set_colour`. `tl_show8` (`tl/screen.c`) copies a picture kept in memory to the screen, for a game whose buffer is not 320 dots wide or that keeps several.

| Address | Load | Store |
|---|---|---|
| `FFFFFFD0` | real-time clock, local time: second in bits 0 to 5, minute 6 to 11, hour 12 to 16, day 17 to 21, month 22 to 25, year mod 64 in 26 to 31 | vector screen: move to x (bits 0 to 15), y (16 to 31) |
| `FFFFFFD4` | 1kHz counter, wrapping at 2^32 | vector screen: draw to x, y |
| `FFFFFFD8` | touch: x in bits 0 to 15, y in bits 16 to 23, bit 31 while pressed | palette: colour number in bits 24 to 31, `0xRRGGBB` in bits 0 to 23 |
| `FFFFFFE0` to `FFFFFFEC` | KEYS0 to KEYS3, one bit a key (`../elite/platform/keymap.h`) | |
| `FFFFFFF0` | dial | NUMBER_SCREEN |
| `FFFFFFF4` | | text screen, one character a store |

`time()` reads the real-time clock, taking the year as 1984 plus the field (1984 to 2047). `gettimeofday` starts from it and counts on with the millisecond clock.

## The file archive

Ports read their data (a WAD, LBX files, a ROM) with ordinary `fopen` and `fread`. `mkimage.py` packs the files after the program:

- a 16-byte header: `"TLFS"`, the file count, the archive's total size in bytes, and 0
- one 64-byte entry a file: a name of up to 55 bytes ending in 0, then its offset from the archive's start and its size
- each file's bytes, at a 4-byte boundary

Names are matched without case, with `\` read as `/` and a leading `./` or `/` ignored; a name with no match in its folder falls back to the first file of that base name. Opening a file for writing copies it into the heap, where it stays for the run; nothing is ever written back to the image. So a game's saves and settings last only until the CPU is reset: start-up sets up an empty heap. A project save keeps what was LOADed into the Big Memory; whether it also keeps words a program wrote, which a lasting save area would need, is not known yet. The clock's RESTART drops every word a program wrote and puts the Big Memory back to its stored contents (`../../additions/big-memory.md`, "Checks"), so no save area could survive a RESTART anyway. `opendir` lists one folder level.

The image, `build/<name>/image.bin`, is the Big Memory's contents from address 0, a byte at each address (each word little-endian), for the memory's LOAD.

## The library

- `stdio.h`: `FILE` on the archive, heap files, the text screen (`stdout`, `stderr`), and the keyboard (`stdin`, through `tl_stdin_getc`, weak); `printf` and `scanf` families with floating point; `remove`, `rename`, `stat`, `access`, `opendir`/`readdir`.
- `stdlib.h`: a boundary-tag `malloc` with size-class bins and coalescing; `strtol` and the rest, `strtod`, `qsort`, `bsearch`, `rand`, `atexit`, `exit`.
- `string.h`, `strings.h`, `ctype.h`, `setjmp.h`, `assert.h`, `errno.h`, `inttypes.h`.
- `math.h`: double and float functions in software (`sin`, `cos`, `tan`, `atan2`, `exp`, `log`, `pow`, `sqrt`, `fmod`, and so on), accurate to a few units in the last place.
- `time.h`, `sys/time.h`, `unistd.h`: `time`, `clock`, `gettimeofday`, `usleep` from the clock device.
- C++: `new` and `delete`, static constructors (`.init_array`), and `__cxa_atexit`. No exceptions, no RTTI.
- `tl/keys.h`: key polling with held, pressed, and released sets, and `tl_getkey`, a queue of typed characters and key codes.

`exit` (and a return from `main`) flushes files and stops the CPU with `ebreak`.

## Building a port

A port's `build.sh` sources `rt.sh`:

```sh
. "$(dirname "$0")/../common/rt.sh"
tl_rt                                   # build/librt.a and the emulator, when out of date
tl_cc game.c -o build/game.o
tl_link build/game.elf build/game.o
tl_image build/game.elf build/image.bin data/   # program plus every file under data/
```

`TL_CFLAGS` (default `-O2`) and `TL_LDFLAGS` apply. `rt.sh` needs compiler-rt from `../elite/fetch.sh` and builds the emulator `../elite/emu/rvemu.c` as `$TL_EMU`.

Run an image in the emulator with a Big Memory of 4M words (16 MB) and the 320x200 screen:

```sh
"$TL_EMU" -U 0x400000 -L build/image.bin@0 -S 320x200 -F frame_symbol -o out build/game.elf
```

Emulator options for these ports (the full list is at the top of `rvemu.c`):

- `-c MHz`: the CPU speed the clock counts at (default 2.3)
- `-t script`: touch, lines `<frame> x y` or `<frame> -`
- `-T script`: typing, lines `<frame> text`, each character held for `-P` frames (default 2) and released for as many
- `-k script`: keys held, lines `<frame> [key name ...]`
- `-e N`: with `-o`, write every Nth frame's PPM

## Tests

`test/build.sh` builds `test/test.c` with a small archive and runs it in the emulator; it prints `text: all ok` when every check passes.
