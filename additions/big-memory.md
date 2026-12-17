# One big memory for program and data

Replace `IMEM` (`ROM 64KX32`) and `DMEM` (`MEMORY 64KX32`) with one `BIG MEMORY 4GX32` that holds both the program and its data, and add a pixel screen whose dots are memory the CPU loads and stores. Built on the board on 2026-12-16 (choice A), and the game ports in `lab/` run on it. The parts were checked in sandbox runs on 2026-12-16 ("Checks" below).

## Why

- **Loads can't read the program.** Constants and the starting values of `.data` have to reach `DMEM` some other way. Elite does it with `data_init`, an `li` and an `sw` for each word: 34,337 of `IMEM`'s 55,801 words (62%) are `data_init`, and the code itself is 20,468 words.
- **64K words is too small for one memory holding everything.** Elite's code (20,468 words), `.data` (18,210), and `.bss` (27,619) come to 66,297 words before the stack. Today they fit because code and data are in two 64K memories. `BIG MEMORY` goes up to 4G words, and keeps only the 4 KB pages that have been written.
- **The game has the part for it.** `BIG MEMORY`'s card has `1 READ PORT` and `2 READ PORTS`. The game's own hint says the second port is so "a CPU can fetch an instruction on one while it loads and stores on the other". A single-cycle CPU needs exactly that: one fetch and one load in the same cycle.

## The part

`BIG MEMORY 4GX32` (kind `bigmem`), with the pins as the mod API lists them for a 64K-word one with `BY BYTE` writes and `2 READ PORTS` (pin numbers 0 to 7 in this order):

| Pin | Use here |
|---|---|
| `address` | load and store address (port A), also the write address |
| `data in`, `write`, `clock` | stores, as on `DMEM` |
| `byte enables` | with `WRITES` at `BY BYTE`, as on `DMEM`; `STORE_BYTES` drives it |
| `data out` | load data (port A) |
| `read address b`, `data out b` | with `2 READ PORTS`: the fetch, from the `PC` |

Card rows: `WORDS` 256, 4K, 64K, 1M, 16M, 4G; `BITS` 4 to 64; `WRITES`; read ports; `EDIT MEMORY` with hex and `ASM` tabs, and `FILE` to load and save. So the program goes into it the same way it goes into `IMEM` today.

## Choices

### A. One memory for everything (recommended)

`IMEM` and `DMEM` go, and one big memory with `2 READ PORTS` takes their place: port B fetches from the `PC`, and port A loads and stores at `ALU_SUM`. The program, with its `.data`, is written into the big memory's `ASM` tab or loaded with `FILE`. It is a plain von Neumann machine:

- Loads read code, constants, and `.data` where the linker put them. No `data_init`: Elite's image would be about 38,700 words (code plus `.data`), down from 55,801.
- Stores can write code, and the next fetch sees it (self-modifying code and loaders work; with no pipeline, `fence.i` would be trivially correct).
- The board loses a memory and its `WORDADDR`, and gains nothing but a wider word address for port B.

**Starting over.** `RST` resets only the `PC`, so a program that changed its `.data` finds it changed on the next run. Today that is true of `DMEM` too, but Elite rebuilds `.data` at every start with `data_init`, and that goes away. The clock's RESTART already starts over in full: it puts the big memory back to its stored contents, dropping every word the circuit wrote ("Checks" below). That covers starting over from the clock's card, but not `RST`. Three answers for `RST`, cheapest first:

1. **In software:** the image holds a pristine copy of `.data` that `crt0` copies to `.data`'s run address at every start (the usual embedded layout, with separate load and run addresses in `link.ld`). A loop of 2 or 3 instructions a word: about 50,000 instructions for Elite's 18,210 words, once per start. Costs memory (the copy), not hardware. Recommended.
2. Reload the image with `FILE` before running again.
3. **In hardware:** keep a `ROM` as a boot image, and copy it into the big memory on every reset, one word a cycle, with the `PC` as the counter and the decoder fed a no-op meanwhile. One `DFF` and a few muxes, 25 ms for 64K words at speed, and impractical when stepping by hand. Only worth it if something needs the code itself restored too.

**Write protection** (built 2026-12-16): stores to the first 64K words, bytes `00000000` to `0003FFFF` (and their copies every 16 MB), are ignored. Two `zero8` chips (8-bit input, 1 when it is 0) on bytes 2 and 3 of the memory's word address (`MEM_WORD`, the port A `wordaddr24` output), an `AND`, and a `NOT` into a fourth input of the `AND4` that makes `MEM_W`. Loads, fetches, the screen, and the devices are not affected. There is no toggle, and a protected store does not stop the CPU; feeding `IS_S`, `/IO`, `/A30`, and the protect signal into the `HALT` `OR` would make it stop. Byte 3 of the word address is always 0, so its `zero8` can go. Programs keep everything they write (`.data` where it is used, `.bss`, the heap, and the stack) at `00040000` or above.

### B. Keep separate memories, and let loads read the program

Fetch stays on its own memory; a second memory with the same contents answers loads in the program's range, and `DMEM` becomes a big memory above it. With one big memory offering two read ports, this only adds a second copy to keep in step, so it is listed for completeness. The speed check below found no reason to choose it.

### C. Only make `DMEM` bigger

`DMEM` becomes a one-port big memory, and nothing else changes. It helps programs whose data outgrows 64K words, but `data_init` stays.

## The pixel screen as video memory

A `PIXEL SCREEN` has a mode in which it is itself a word memory: `address` (16 bits, a word), `data in` (32), `write`, `clock`, `data out` (32), and `byte enables` (4). Its picture is at most 64K dots (256 x 256, or 320 x 200), stored one dot after another in rows, little-endian in each word. At 8 bits a dot, one word is 4 dots. In the board as built (2026-12-16), the screen is 320 x 200 in palette mode: a dot's byte is a colour number, and stores to `FFFFFFD8` set the palette (colour number in bits 24 to 31, `0xRRGGBB` below). Without palette mode a dot's byte is its color in RGB332 (`RRRGGGBB`). So:

- `sw` writes 4 dots and `sb` writes one, through the same `STORE_BYTES` that the big memory uses.
- Loads read dots back, for drawing with `XOR`, sprites over a background, and reading what is on the screen.
- 320 x 200 at 8 bits is 16,000 words, so clearing the screen with an unrolled loop is about 20,000 instructions, a fraction of a frame at the board's speed.

It sits beside the big memory in the address map:

| Addresses | What | Decode |
|---|---|---|
| `00000000` to `3FFFFFFF` | big memory (aliased above its size) | `/IO`, `/A30` |
| `40000000` to `4000FFFF` | pixel screen, 16K words (aliased above) | `/IO`, `A30` |
| `80000000` to `FFFFFFFF` | devices, as now | `IO` |

The devices as built (2026-12-16) are in `lab/common/README.md`, "Devices": the real-time clock, a 1 kHz counter, touch, and the palette at `D0` to `D8`, as well as the keys, dial, and screens. `lab/iomap/` tests them.

Writes: `MEM_W` gains `/A30`, and a new `VRAM_W` is `IS_S` and `/IO` and `A30`. Loads: a second `MUX2X32` in front of `LD_DATA` picks the screen's `data out` when `A30` is 1. The fetch port ignores `A30` and `IO`, so a jump into the screen's range fetches from the aliased big memory; the jump rule in `HALT` could also stop the CPU on a `PC` with bit 30 or 31 set.

The screen shows its one buffer, so a program that redraws everything each frame may tear. Two screens with a switch between them would double-buffer, at 16K words each.

The screen works the same with A, B, or C.

## Software

- `lab/c/link.ld`: `.text`, `.rodata`, and `.data`'s load copy one after another from 0, then `.data`'s run copy and `.bss` from `00040000`, above the write protection, with the heap after `.bss` and the stack at the top of the big memory's size.
- `lab/c/crt0` and `towords.py`: `crt0` copies `.data` and zeroes `.bss`; the image is `.text` plus `.data` (`llvm-objcopy -O binary`), as `.word` lines for the `ASM` tab or as a binary file for `FILE`.
- Elite: `rom.py` drops `data_init`, and `build.sh` links once. `emu/` follows the new map: one memory and the screen's range.
- `lab/cpu/` models: the new decode, for the bench tables.

## Checks (2026-12-16)

Sandbox runs with `$TL_TOOLS/run-mod.sh` (Tiny Logic tools, not in this repository), on test boards: a big memory and a pixel screen driven by a mod, and copies of the CPU with a speed program in `IMEM` or in one big memory, run at `MAX`.

| Check | Result |
|---|---|
| Big memory reads | Both ports answer at once with no clock, each at its own address. |
| Big memory writes | On the clock's rising edge while `write` is 1, to the word on `address`; both ports see it after the edge. `byte enables` `0010` changed only byte 1. Nothing is written while `write` is 0. |
| Big memory across RESTART | RESTART puts the memory back to its stored contents. Words stored in the project and words written with the mod API's `memory` op are kept. Words the circuit wrote are dropped: a stored word the circuit overwrote gets its stored value back, and any other word goes back to 0. Restarting any clock does this, even one not wired to the memory. EDIT MEMORY and LOAD were not tried, but they keep their words in practice: the game ports' LOADed images survive RESTART. So a board whose program is LOADed seems to keep its memory, and one whose circuit writes the program or data seems to lose it. |
| Pixel screen memory mode | The same, at 320 x 200 and 8 bits a dot: reads at once, writes on the edge, `byte enables` write single dots. Colors RGB332. |
| Speed | The program `addi`, `sw`, `lw`, `sw` to `IO_SCREEN`, `jal` in a loop: 1.08 and 1.13 million instructions a second with `IMEM` and `DMEM`, 1.15 and 1.17 with one big memory. No slower. (The sandbox runs at `nice 19` on a loaded machine, so only the comparison counts.) |

Not checked:

- **Loading a large image in the game:** pasting about 38,700 `.word` lines into the `ASM` tab, and the byte order of a 32-bit binary file through `FILE`. Both need the editor driven by hand or by input playback; quickest done by Sparr in the game. Since done: the game ports' `image.bin` files load through the Big Memory's LOAD and run. A LOAD writes only the image's own length: the rest of the memory keeps what was there before.
- **The pixel screen on the CPU's fast path.** It was only tested on its own board.

## Building it (A)

1. Load a large image (the first "Not checked" item; done through LOAD).
2. Model the new decode in `lab/cpu/`, and update `lab/elite/emu/`, `lab/c/link.ld`, and `crt0`.
3. Build on the board: the big memory, the new decode, and the load mux. Run [`big-memory-test.s`](big-memory-test.s), then the course's test program, `bytes`, `halt`, `screens-test.s`, `keyboard-test.s`, and `multiply-test.s` again.
4. Rebuild Elite without `data_init`, and run it on the board.

Rough cost: the board work is a session; Elite's rebuild is small once the emulator follows.
