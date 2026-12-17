# Loading programs from a floppy disk

Load a program from a disk image file in the game's `FLOPPY DRIVE` part. A loader in the write-protected first 64K words reads the disk a byte at a time, timed to the drive's byte rate, puts each sector's data where it belongs, and jumps to it. Built on the board on 2026-12-16, where it loaded a 720 KB disk of Zork and ran it. The drive was checked in sandbox runs ("Checks" below). An earlier design, in which a circuit copied the raw disk into memory, is kept in [floppy-dma-idea.md](floppy-dma-idea.md).

## Why

- **A file the circuit reads.** The Big Memory's LOAD copies a file once, by hand, and that data persists in the undo history and board file. A drive reads its disk file while the board runs, and sees a new build written in place of the old one just by restarting the board.
- **Byte-wide.** Of the game's storage parts that keep their data in a file, the floppy drive is the only one with a parallel data port. The hard drive, SSD, and CD-ROM speak SATA on one wire each way, and the SD card and SPI flash speak SPI. A loader for any of those needs a shift register and protocol logic, or many instructions per bit.
- **Little hardware.** The CPU does the work. The circuit is a load slot for the drive's byte, three flip-flops and a gate for its `motor`, `step`, `dir`, and `side`, and a mux that holds its data at 0 while it is off. The CPU itself doesn't change. At its fastest setting the drive gives a byte every 2 clocks, and a 2.88 MB disk reads in about 3 s at 2 MHz.

## The part

`FLOPPY DRIVE` (kind `floppy`, 6 x 8 tiles). Its disk is a standard `.img` file in the game's disks folder, 720 KB, 1.44 MB, or 2.88 MB: 80 tracks, 2 sides, and 9, 18, or 36 sectors of 512 bytes a track. The file's size sets which.

| Pin | Dir | |
|---|---|---|
| `motor` | in | the disk turns while 1 |
| `step` | in | moves the head one track on each rising edge: in (up) with `dir` 1, out with `dir` 0 |
| `dir` | in | `step` direction |
| `side` | in | which side the head reads |
| `write gate`, `write data` (8) | in | writing; unused here |
| `5v` | in | "power", but works as a logical signal |
| `clock` | in | must be a real clock, not logic |
| `read data` (8) | out | the byte under the head |
| `byte ready` | out | 1 for one clock when a new byte is on `read data` |
| `index` | out | 1 for 8 clocks once a revolution, at the start of the track; unused here |
| `track 0` | out | 1 while the head is on track 0; unused here |
| `protect` | out | the disk's write protection |

Its card: `DISK` (`NEW` or `BRING IN...` with no disk; `EJECT`, `SWAP`, or `X` with one), `SIZE` (`720 KB`, `1.44 MB`, `2.88 MB`), `SPEED` in clocks a byte (`4 CLK`, the default, `2 CLK`, `8 CLK`, `16 CLK`), and `LOCK` (write protection).

**Speed.** While the disk turns, `read data` changes every few clocks, and the board runs slower: about 15% slower on one board, measured roughly ("Speed on the board" under "Checks"). Why was not traced. Turning the drive off (`FD_ON`, below) while nothing reads it avoids the cost.

**The track.** The drive turns the disk continuously and gives the whole track as a stream of bytes, gaps and markers included, and starts again at the end. A track starts with 16 gap bytes of its own, then has one 556-byte slot for each sector, in order. Within a slot, from its start:

| Offset | Bytes | |
|---|---|---|
| 0 to 7 | 8 | gap |
| 8 to 11 | `A1 A1 A1 FE` | address mark |
| 12 to 15 | track, side, sector (from 1), `02` | the sector's header |
| 16, 17 | | the header's CRC |
| 18 to 21 | 4 | gap (`4E`) |
| 22 to 25 | `A1 A1 A1 FB` | data mark |
| 26 to 537 | 512 | the sector's data |
| 538, 539 | | the data's CRC |
| 540 to 555 | 16 | gap |

So a track is 5,020 bytes on a 720 KB disk, 10,024 on a 1.44 MB one, and 20,032 on a 2.88 MB one. Sector `s` (from 1) of a track side is the image's sector `(track * 2 + side) * SECTORS + s - 1`: the standard order of an `.img` file.

**The head** stops at track 79 when stepped in and at track 0 when stepped out, so stepping out 80 times always reaches track 0. Switching sides or stepping takes effect at once: the next byte comes from the new track side, at the same point of the turn.

## Design

### The device

The drive takes the I/O slot `DC` (`FFFFFFDC`, `-36(zero)`), which no other device uses. It follows the board's decode on bits 2 to 5 ([Vector screen](vector-screen.md#address-decoding)):

```
FD_SEL = A2 && A3 && A4 && !A5
FD_CW  = IO && IS_S && FD_SEL               // store to FFFFFFDC
```

- **Load:** gives `read data`, the byte under the head right now, in the word's low byte, and 0 above it. It doesn't wait or check `byte ready`: the program reads on time (see "The loader and `fdread`").
- **Store:** sets the drive's controls from bits 0 to 3 of the stored value:

| Bit | |
|---|---|
| 0 | `motor` and `5v`: the drive on, 1, or off, 0 |
| 1 | `step`: 1 for the store's own cycle only, so each store with this bit set moves the head one track |
| 2 | `dir`: 1 in, 0 out |
| 3 | `side` |

The bits are in the same order as the drive's pins 0 to 3: `motor`, `step`, `dir`, `side`.

### The parts

- **The load:** a `MUX2X32` in front of the `IO_DATA` tag: what is there now on `I0`, `FD_DATA` (32 bits, made at the drive) on `I1`, and `FD_SEL` on `S`. The guide's I/O muxes don't look at `A5`, so without it a load from `DC` would read `FC`. A board with many devices does better with one `MUX16X32` (or larger) that picks the device by `A2` to `A5` (or higher), one input per slot, in place of the guide's separate chained muxes. If the board already has one, `FD_DATA` goes on its `I7`, the slot `DC`, and needs no mux of its own.
- **The decode:** an `AND4` of `A2`, `A3`, `A4`, and `/A5` into `FD_SEL`, and an `AND3` of `IO`, `IS_S`, and `FD_SEL` into `FD_CW`.
- **The controls:** one store to `DC` sets all four at once, from bits 0 to 3 of the word it stores. A `32-BIT SPLITTER` at `PINS OF 8` on `SRC2_VALUE`, and an `8-BIT SPLITTER` on its low byte, give those bits. `FD_STEP` is an `AND` of `FD_CW` and bit 1, with no flip-flop: it is 1 while a store to `DC` with bit 1 set runs, and 0 otherwise. `FD_ON`, `FD_DIR`, and `FD_SIDE` are `DFF`s on `CLK`, each with a `MUX2`: its own `Q` on `I0`, its bit on `I1`, and `FD_CW` on `S`, into its `D`. Between stores they keep what the last store set.

  **Changing `dir` and stepping in one store.** Such a store raises `step` during its cycle, while `FD_DIR` still holds the old direction: the new one only latches at the end of the cycle. The drive acts on `step` as soon as it rises, so it steps in the old direction, and the new one applies from the next step ("Checks"). So: change `dir` with one store, and step with later ones. The read routine does. Moving the pulse to the cycle after the store (a `DFF` on `FD_STEP`) would cost every program some speed, for what one extra store does.

### The drive

- `clock` on `CLK`. It is a clock pin: logic between the clock and it would make the board run slow, as it did for the SPI flash's `sck` ("slow because of a clock made through logic that's also used as logic").
- `step`, `dir`, and `side` on `FD_STEP`, `FD_DIR`, and `FD_SIDE`.
- `motor` and `5v` on `FD_ON`.
- `read data` to a `MUX2X8`'s `I1`, with `I0` empty and `S` from `FD_ON`, so the data is 0 while the drive is off, with its `OUT` to the low byte's pin of a flipped `32-BIT SPLITTER` at `PINS OF 8`, nothing on its other pins, and its output to a `32-BIT TAG` `FD_DATA`: the byte as a word, with 0 above it.
- Set the drive's `SPEED` to `2 CLK`.

With no disk in the drive, the routine scans forever.

### Option: a load that waits

The drive's byte can also be read with a load that waits for `byte ready`: the CPU stalls on the load until the drive gives a new byte, and the load finishes with it. A load can then come early, but not late. This makes the drive usable at `4 CLK` and slower with the same code, and makes code that reads a cycle early harmless, where without it that reads the same byte twice. It changes the CPU, though: the stall holds the `PC` and gates the same signals as [halting](../guide/halt.md), with `STALL = HALT || (load from DC) && !BYTE_READY` in `HALT`'s place, and the load decoded from `IS_LOAD` before its gate. It isn't built.

## Software

### The program on the disk

The disk holds the program's image as the ports build it now (`lab/common/README.md`), but linked at `00040000`, since the loaded program can't be in the write-protected words: they hold the loader. The Zork disk in "Checks" was made with these changes done by hand, outside `lab/`. They aren't in `lab/` yet:

- `lab/common/rt/link.ld`: `.text` at a `__text_start` the build can set with `--defsym`, 0 by default. `__writable` already goes right after the constants when they reach past `00040000`.
- `lab/common/mkimage.py`: an image that starts at `__text_start`, not at 0, so the program's padding up to `__files` counts from `__text_start`.
- `lab/common/README.md`: the memory map and the image's load address.
- A new `mkdisk.py`: pads an image with zeros to a disk size, and refuses one that is bigger. It also writes a test disk whose every sector names itself (as in "Checks").

A program of more than 2.88 MB, with its files, doesn't fit on one disk.

### The loader and `fdread`

The loader lives at address 0, written once into the Big Memory from its ASM tab and saved with the project. It reads the disk to `00040000` with `fdread`, and jumps there. The program's own start-up code should be at the start of the disk image, ready to run at that address.

`fdread` reads a whole disk to any address. Its entry is at the fixed address 4, so a program can call it too, e.g. to load a second disk. It returns the address just past the disk in `a0`. It uses only registers a call may change (`t0` to `t6`, `a0` to `a7`), and needs no stack. It works out the number of sectors a track from the first track side, so it reads all three disk sizes. It reads each sector to a destination determined by the target address and the sector header, taking sectors in the order they are encountered without extra seeking or waiting. It reads on every 2nd instruction, matching a 2CLK floppy drive part.

The source is [`floppy-loader.s`](floppy-loader.s), written for the game's assembler, which has no `.rept` and takes only numbers before `(reg)`: the 512 loads and stores are written out, and device addresses are written as numbers.

The routine is written for `2 CLK`. At a slower speed every timed section needs more instructions between reads, `nop`s or useful ones: 4 apart at `4 CLK`. [A load that waits](#option-a-load-that-waits) would let the same code run at any speed.

### Time

At 2.3 MHz:

| Disk | Read (160 turns) |
|---|---|
| 720 KB | 1.6 M clocks, 0.7 s |
| 1.44 MB | 3.2 M clocks, 1.4 s |
| 2.88 MB | 6.5 M clocks, 2.8 s |

That is the whole load: the loader does nothing else. On top of the 160 turns come one turn while the drive spins up (10,040, 20,048, and 40,064 clocks), up to one slot (1,112 clocks) waiting for the first header, one more slot on the first track side while `fdread` measures `SECTORS`, and the seek, 80 steps 2 clocks apart. Together under 45,000 clocks, about 20 ms. Measured in the simulator: 1,617,565, 3,228,852, and 6,452,098 clocks.

### Changing the disk file

The drive keeps its file open and reads it as it goes, so a new build can be written into the disk file while the game runs, and the next load reads it. Two rules:

- Write into the existing file (`dd conv=notrunc`, or a program that opens it for writing). Writing a new file and renaming it over the old one leaves the drive reading the old file.
- The drive holds the current track in memory, and loads a track from the file when the head or side changes to it. After a load the head is on track 79, side 0 (the store that turns the drive off clears `side`), and the next load's seek leaves it and reads every track again, so a build written between loads is seen whole. With `write gate` unwired, the drive never changes a held track, so it has nothing of its own to write back over the new build.

## Checks (2026-12-16)

Sandbox runs with `$TL_TOOLS/run-mod.sh` (Tiny Logic tools, not in this repository), a mod stepping the clock one tick at a time with `tl.sim.step` and reading the drive's pins, and a 1.44 MB test disk whose every sector starts with `D5`, its track, side, and sector number, and is otherwise filled with its sector number's low byte.

| Check | Result |
|---|---|
| Settings | Set by the test mod: the drive loaded the disk, and its card showed `1.44 MB` and `2 CLK`. |
| Spin-up | No data for the first turn after `motor` turns on: about 20,000 clocks at `2 CLK`. |
| `byte ready` | 1 for one clock and 0 for one clock at `2 CLK`: one pulse a byte. `read data` holds its byte until the next. |
| The stream | Headers `A1 A1 A1 FE`, track, side, sector, `02`, CRC; then `A1 A1 A1 FB` and the sector's 512 bytes, as in the table above. |
| `side` | The next byte comes from the other side, at the same point of the turn. |
| `step` | The next byte comes from the next track, at the same point of the turn. `track 0` went off. |
| Stepping past the ends | Stepped in 400 times from track 0, one step every 4 clocks: tracks 1 to 79, then 79 for every later step. Stepped out 20 times on track 0, then in to 40 and out 120 times: 39 down to 0, then 0 for every later step, with `track 0` on. |
| `step` every 2 clocks | Pulses as the `AND` makes them, 1 clock high and 1 clock low, from a toggle: 40, 25, and 30 in from track 0 read 40, 65, and 79 (stopped); 50, 29, and 10 out read 29, 0, and 0. Every pulse moved one track. |
| Power off and on | `motor` and `5v` switched together, as `FD_ON` does. Off for 20,000 clocks, then on and 20 steps in at once, during spin-up: the head went from 40 to 60. Off for 20,000 clocks on track 60, then on with no steps: still track 60. On track 79, off, then on with `dir` 0 and 80 steps out at once, as `fdread` does: track 0. Steps while off were ignored: 5 steps in on track 10 left it on 10. Spin-up after each power-on: one turn, as from a cold start. |
| `index` | One pulse a turn, 8 clocks long (4 bytes at `2 CLK`), during gap bytes. |
| Fast path | `PATH FAST`, with the drive's `clock` on the clock and its inputs on toggles. |
| `step` while `dir` changes | `dir` from a `DFF` on the drive's clock. `step` raised just after a rising edge with the new `dir` on the `DFF`'s `D`, and dropped after the next rising edge, when the `DFF` had taken it: the head moved from 40 to 41, the old direction. With `step` and `D` changed together just before a rising edge: 44 to 45, the old direction again. |
| The loader, simulated | Assembled with `clang --target=riscv32 -march=rv32i`, linked at 0, and run in a Python RV32I model, one instruction a clock, against a model of the stream as above (byte changes every 2 clocks; no data while the drive is off and for one turn after it is turned on; side and step at once, steps even while spinning up; the head stops at 0 and 79). For 720 KB, 1.44 MB, and 2.88 MB disks, both phases of the drive's 2-clock byte, and start points across the turn: every sector in its place, nothing written past the end, the end address in `a0`, then the jump. 1.62 M, 3.23 M, and 6.45 M clocks with `FD_ON`. With one `nop` taken out of the delay it stops on the first sector, showing `000002A1`. Not the game: the model's timing is what the drive checks found. |
| On the board | The board with the drive and its controls, the loader assembled from [`floppy-loader.s`](floppy-loader.s) in the ASM tab, and a 720 KB disk of Zork linked at `00040000`: the load takes a bit under 1 s, and Zork runs. So every timed load got its byte, at whatever phase that board had, and `step` from the `AND` moved the head through all 80 tracks. |
| Speed on the board | Rough readings from the clock card: about 1.7 MHz with the drive as built, 1.8 with `motor` unwired, 1.9 with `read data` unwired, and 2.0 with `motor`, `5v`, and `read data` unwired, or with the drive's `clock` unwired. The board has changed since the 2.3 MHz figure used under "Time". Readings at this resolution, with other load on the machine, may not tell 1.8 from 1.9. |

## Not checked

- Loads from the drive on the board at the other phase of the drive's byte. "On the board" saw only one.
- What the drive costs the board's speed, measured with care: many cycles-a-second readings from the clock card, averaged, with the machine otherwise idle, for each of the cases in "Speed on the board", and with `FD_ON` off. The changing byte may cost the most, since it is an input that changes every 2 clocks. Not tested.
- Whether the card's `SIZE` follows a 2.88 MB file brought in, or only sets the size of a `NEW` disk.
- The 2.88 MB format: the checks used 1.44 MB and 720 KB disks.

## Building it

1. Build on the board: the drive, the decode, the load mux, and the controls ("Design").
2. Assemble [`floppy-loader.s`](floppy-loader.s) into the Big Memory at address 0 from its ASM tab.
3. Link the program at `00040000`, pad its image with zeros to a disk size, and put it in the game's disks folder. Bring it into the drive with `BRING IN...`, set `SPEED` to `2 CLK`, and restart the clock.

Still to do: the `lab/` changes and `mkdisk.py` under "The program on the disk", and the drive in the emulator (`lab/elite/emu/`), to run the loader there.
