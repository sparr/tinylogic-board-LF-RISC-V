# Peripherals

The CPU passes the course's test, but the only way to see what a program did is to open the register file and read it. A real computer has **peripherals**: screens, keyboards, and other devices that a program writes to and reads from. This chapter adds four, using the instructions the CPU already has. A program prints to a text screen, shows a number, reads a dial, and reads keys from the keyboard.

<!-- draft: nothing in this chapter has been built in the game yet. Untested: the TEXT SCREEN printing on the rising edge of CLOCK while WRITE is 1, its CLEAR pin, the parts window names TEXT SCREEN and KEYBOARD, how the keyboard's NEXT pin moves on to the next key (assumed: on a rising edge), and whether the keyboard, with a DFF's Q straight on its NEXT, keeps the core on PATH FAST (AND(Q, NOT CLK) on NEXT was tested and went SLOW: "a clock pin fed through logic") (the game's list of slow-path reasons names keyboard parts). -->

## Memory-mapped I/O

The CPU talks to memory with `lw` and `sw`. The simplest way to reach a device is to give it an address, so that `sw` to that address writes to the device, and `lw` from it reads from the device. This is **memory-mapped I/O**, and it is how most RISC-V systems do it.

This chapter makes bit 31, the top bit, the I/O bit. An address with bit 31 set goes to a device. An address with bit 31 clear goes to memory, as before. That leaves the lower half of the address space for memory: the data memory has 256 words now, and `WORDADDR` uses address bits 9 to 2 to pick one, but a bigger memory needs only more address bits, and the devices stay where they are. Bits 3 and 2 pick the device:

| Address | `lw` reads | `sw` writes |
|---|---|---|
| `FFFFFFF0` | `IO_DIAL`, a 32-bit dial | `NUMBER_SCREEN`, a 32-bit register shown on a number screen |
| `FFFFFFF4` | 0 | the text screen: prints the low byte as a letter |
| `FFFFFFF8` | the keyboard's `READY`: 1 while a key is waiting | |
| `FFFFFFFC` | the keyboard's next key, which it then drops | |

A load or store's immediate is 12 bits, -2048 to 2047, and the CPU sign-extends it to 32 bits before adding it, as [Decode](decode.md) built `IMM`. With `x0` as the base, a negative immediate gives an address at the very top: -16 is `FFFFFFF0`. So one instruction reaches each device: `sw x10, -16(x0)` writes `x10` to `NUMBER_SCREEN`.

The decoding is partial, as in many small computers: any address with bit 31 set reaches a device, whatever its other bits are, and a write uses only bit 2. A store to `FFFFFFF8` also goes to `NUMBER_SCREEN`. Programs simply use the addresses in the table.

## Two new areas

The devices are for the programs, not for working and watching the CPU, so they get two areas of their own on the main board, apart from the controls and the monitor:

- **I/O inputs**, above the controls: the devices a program reads.
- **I/O outputs**, above the monitor: the devices a program writes.

Each device there sits on tags and nothing else. The logic that connects them goes with the CPU, in an **I/O** area near `DMEM`, starting with the address decode.

## The address decode

In the I/O area:

1. A `32-BIT SPLITTER` at `PINS OF 8`, with an `ALU_SUM` tag on its input.
2. An `8-BIT SPLITTER` on its low byte. Its bit 2 goes to a `TAG` named `A2`, and its bit 3 to a `TAG` named `A3`. A `NOT` on `A2` goes to a `TAG` named `/A2`.
3. A `B31` with an `ALU_SUM` tag on its input, into a `TAG` named `IO`.

Then the write signals:

4. A `NOT` on an `IO` tag, and an `AND` of that with an `IS_S` tag, into a `TAG` named `MEM_W`. At `DMEM`, rename the `IS_S` tag on its write to `MEM_W`, so a store to a device leaves the memory alone.
5. An `AND3` of `IS_S`, `IO`, and `/A2`, into a `TAG` named `OUT_W`.
6. An `AND3` of `IS_S`, `IO`, and `A2`, into a `TAG` named `TTY_W`.

```
$mem_wr = $is_s_instr && !$io;
$out_wr = $is_s_instr && $io && !$addr[2];
$tty_wr = $is_s_instr && $io && $addr[2];
```

## Output: `NUMBER_SCREEN`

`NUMBER_SCREEN` is a register the program writes and a number screen shows. It is the `PC`'s register again, with a load enable in place of the reset: a mux that feeds the register's own `Q` back to its `D`, except during a store to `FFFFFFF0`.

1. In the I/O area, a `MUX2X32`. Its `I1` gets a `SRC2_VALUE` tag, and its `S` an `OUT_W` tag.
2. A `REG32` with the mux's `OUT` on its `D` and a `CLK` tag on its `CLK`. Its `Q` goes to a `32-BIT TAG` named `NUMBER_SCREEN`, and back to the mux's `I0`, either by wire or by another `NUMBER_SCREEN` tag.
3. In the I/O outputs area, a `32-BIT NUMBER SCREEN` named `NUMBER_SCREEN` on a `NUMBER_SCREEN` tag.

`NUMBER_SCREEN` keeps the last value a program wrote, until the next write. It has no reset, so it may show anything until the first write.

## Output: the text screen

The game's `TEXT SCREEN` prints a letter each time its clock rises while its write pin is 1, the same as a memory write. The letter is an 8-bit number in ASCII, the code almost every computer uses: 65 is `A`, 48 is `0`, and 32 is a space.

1. In the I/O area, a `32-BIT SPLITTER` at `PINS OF 8` with a `SRC2_VALUE` tag on its input. Its low byte goes to an `8-BIT TAG` named `TTY_LETTER`.
2. In the I/O outputs area, a `TEXT SCREEN`, with a `TTY_LETTER` tag on `LETTER`, `TTY_W` on `WRITE`, `CLK` on `CLOCK`, and `RST` on `CLEAR`.

A store to `FFFFFFF4` prints the low byte of `rs2`, and ignores the rest. Reset clears the screen.

## Input: `IO_DIAL` and the load mux

A load from a device has to put the device's value on `LD_DATA` in place of the memory's. A `MUX4X32` picks the device with bits 3 and 2, and a `MUX2X32` picks between it and the memory with `IO`.

1. In the I/O inputs area, a `32-BIT NUMBER DIAL` named `IO_DIAL`, set to `HEX`, wired to a `32-BIT TAG` named `IO_DIAL`.
2. In the I/O area, a `MUX4X32` with an `IO_DIAL` tag on `I0`, `A2` on `S0`, and `A3` on `S1`. Leave `I1` empty: the text screen can't be read, and an empty input is 0. `I2` and `I3` are for the keyboard, below. Its `OUT` goes to a `32-BIT TAG` named `IO_DATA`.
3. At `DMEM`, unwire the `LD_DATA` tag from its data out, and put a `MUX2X32` between them: the data out on `I0`, an `IO_DATA` tag on `I1`, an `IO` tag on `S`, and its `OUT` to the `LD_DATA` tag.

```
$ld_data[31:0] = $io ? $io_data : $dmem_rd_data;
```

## Input: the keyboard

The game's `KEYBOARD` keeps a line of the keys typed into it. `CODE` is the ASCII code of the first key in the line, and `READY` is 1 while the line holds any key. A rising edge on `NEXT` drops the first key, so `CODE` moves on to the next one. Click the board and press `K` to send your own keyboard to the circuit, as the keyboard's card says.

1. In the I/O inputs area, a `KEYBOARD`. A `TAG` named `KBD_NEXT` on `NEXT`, an `8-BIT TAG` named `KBD_CODE` on `CODE`, and a `TAG` named `KBD_READY` on `READY`.

`READY` is a single bit and `CODE` 8 bits, and the load mux takes 32. `READY` becomes a word the same way set-less-than's result did in [The full ALU](alu.md), and `CODE` goes on the low byte of a joiner. In the I/O area:

2. A `MUX2X32` with a fixed `32-BIT NUMBER DIAL` named `1`, set to 1, on its `I1`, nothing on `I0`, and a `KBD_READY` tag on `S`. Its `OUT` goes to the `MUX4X32`'s `I2`.
3. A `32-BIT SPLITTER` at `PINS OF 8`. Click `FLIP F` on its card, so it joins bytes into a word. A `KBD_CODE` tag goes on its low byte, and its output on the `MUX4X32`'s `I3`.

A load from `FFFFFFFC` reads the key, and then the keyboard has to move on. Driving `NEXT` straight from the load would move it on too soon: the load is decoded part way through the cycle, and `CODE` would change to the next key before the register file writes the first one at the end of the cycle. A `DFF` holds the signal back until that edge:

4. An `AND3` of `IS_LOAD`, `IO`, and `A3`, and an `AND` of that with `A2`, into the `D` of a `DFF`. A `CLK` tag on its `CLK`, and its `Q` to a `KBD_NEXT` tag.

The `DFF`'s `Q` rises at the same edge that writes the key into the register, and the keyboard moves on to the next key. `Q` falls at the next edge, unless that cycle is another load from `FFFFFFFC`. That second load gets the next key, but `Q` stays at 1, so `NEXT` sees no new rising edge, and the keyboard does not move on again. Four keys loaded in four cycles in a row read as `A`, `B`, `B`, `B`. A program checks `READY` before each key anyway, to see whether there is one, and that load between keys lets `Q` fall.

`NEXT` counts as a clock pin, so it has to come straight from a flip-flop. Shortening the pulse with the clock, such as `AND(Q, NOT CLK)`, would let back-to-back loads work, but it is "a clock pin fed through logic", and the game drops the whole CPU to the slow path.

## A program that uses them

Write this in `IMEM`'s `ASM` tab in place of the test program. Keep a copy of the test program first, to check the CPU with it again later.

```
# Print HI, then copy IO_DIAL to NUMBER_SCREEN and print each key typed.
    addi x10, x0, 72        # H
    sw x10, -12(x0)         # to the text screen
    addi x10, x0, 73        # I
    sw x10, -12(x0)
loop:
    lw x11, -16(x0)         # IO_DIAL
    sw x11, -16(x0)         # to NUMBER_SCREEN
    lw x12, -8(x0)          # READY
    beq x12, x0, loop       # no key waiting
    lw x13, -4(x0)          # the key
    sw x13, -12(x0)         # to the text screen
    jal x0, loop
```

| Address | Instruction | |
|---|---|---|
| `00` | `04800513` | `addi x10, x0, 72` |
| `04` | `FEA02A23` | `sw x10, -12(x0)` |
| `08` | `04900513` | `addi x10, x0, 73` |
| `0C` | `FEA02A23` | `sw x10, -12(x0)` |
| `10` | `FF002583` | `loop: lw x11, -16(x0)` |
| `14` | `FEB02823` | `sw x11, -16(x0)` |
| `18` | `FF802603` | `lw x12, -8(x0)` |
| `1C` | `FE060AE3` | `beq x12, x0, loop` |
| `20` | `FFC02683` | `lw x13, -4(x0)` |
| `24` | `FED02A23` | `sw x13, -12(x0)` |
| `28` | `FE9FF06F` | `jal x0, loop` |

Reset the program and step it. After four cycles the text screen shows `HI`. Set `IO_DIAL`, and `NUMBER_SCREEN` follows it within four cycles. Click `PLAY` on the clock, press `K`, and type: each key appears on the text screen after `HI`.

Then put the test program back and run it again. It uses only data memory, so it should still pass as it did in the last chapter.
