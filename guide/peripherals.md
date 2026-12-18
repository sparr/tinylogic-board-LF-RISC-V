# Peripherals

The CPU passes the course's test, but the only way to see what a program did is to open the register file and read it. A real computer has **peripherals**: screens, keyboards, and other devices that a program writes to and reads from. This chapter adds three, using the instructions the CPU already has. A program prints to a text screen, shows a number, and reads a dial.

## Memory-mapped I/O

The CPU talks to memory with `lw` and `sw`. The simplest way to reach a device is to give it an address, so that `sw` to that address writes to the device, and `lw` from it reads from the device. This is **memory-mapped I/O**, and it is how most RISC-V systems do it.

This chapter makes bit 31, the top bit, the I/O bit. An address with bit 31 set goes to a device. An address with bit 31 clear goes to memory, as before. That leaves the lower half of the address space for memory: the data memory has 256 words now, and `WORDADDR` uses address bits 9 to 2 to pick one, but a bigger memory needs only more address bits, and the devices stay where they are. Bits 3 and 2 pick the device:

| Address | `lw` reads | `sw` writes |
|---|---|---|
| `FFFFFFF0` | `IO_DIAL`, a 32-bit dial | `NUMBER_SCREEN`, a 32-bit register shown on a number screen |
| `FFFFFFF4` | 0 | the text screen: prints the low byte as a letter |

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

`NUMBER_SCREEN` is a register the program writes and a number screen shows. It is a register file used like `PC_REG`, but it takes a new value only during a store to `FFFFFFF0`. The register file's `WRITE` pin does that on its own, so it needs no mux.

1. In the I/O area, a `REGISTER FILE 32X32` named `NUMBER_REG`, with `REG 0` set to `LIKE THE REST` on its card, as for `PC_REG`. Leave its three register-number pins unwired so it only ever writes or reads its first register.
2. A `SRC2_VALUE` tag on its `DATA IN`, an `OUT_W` tag on its `WRITE`, and a `CLK` tag on its `CLOCK`. Its `REGISTER 1` goes to a `32-BIT TAG` named `NUMBER_SCREEN`.
3. In the I/O outputs area, a `32-BIT NUMBER SCREEN` named `NUMBER_SCREEN` on a `NUMBER_SCREEN` tag.

`NUMBER_SCREEN` keeps the last value a program wrote, until the next write. It has no reset, so it may show anything until the first write.

## Output: the text screen

The game's `TEXT SCREEN` prints a letter each time its clock rises while its write pin is 1, the same as a memory write. The letter is an 8-bit number in ASCII, the code almost every computer uses: 65 is `A`, 48 is `0`, and 32 is a space.

1. In the I/O area, a `32-BIT SPLITTER` at `PINS OF 8` with a `SRC2_VALUE` tag on its input. Its low byte goes to an `8-BIT TAG` named `TTY_LETTER`.
2. In the I/O outputs area, a `TEXT SCREEN`, set on its card to its largest size, 64 columns by 16 rows, with a `TTY_LETTER` tag on `LETTER`, `TTY_W` on `WRITE`, `CLK` on `CLOCK`, and `RST` on `CLEAR`.

A store to `FFFFFFF4` prints the low byte of `rs2`, and ignores the rest. Reset clears the screen.

## Input: `IO_DIAL` and the load mux

A load from a device has to put the device's value on `LD_DATA` in place of the memory's. A `MUX4X32` picks the device with bits 3 and 2, and a `MUX2X32` picks between it and the memory with `IO`.

1. In the I/O inputs area, a `32-BIT NUMBER DIAL` named `IO_DIAL`, set to `HEX`, wired to a `32-BIT TAG` named `IO_DIAL`.
2. In the I/O area, a `MUX4X32` with an `IO_DIAL` tag on `I0`, `A2` on `S0`, and `A3` on `S1`. Leave `I1`, `I2`, and `I3` empty: an empty input is 0, so loads from the other device addresses read 0. Its `OUT` goes to a `32-BIT TAG` named `IO_DATA`.
3. At `DMEM`, unwire the `LD_DATA` tag from its data out, and put a `MUX2X32` between them: the data out on `I0`, an `IO_DATA` tag on `I1`, an `IO` tag on `S`, and its `OUT` to the `LD_DATA` tag.

```
$ld_data[31:0] = $io ? $io_data : $dmem_rd_data;
```

## No keyboard

The game has a `KEYBOARD` part, but a board with one in it runs on the slow path: the clock's card says "slow because of a keyboard part (single key parts keep the fast path)". [Speed](speed.md) explains the two paths. So this CPU has no keyboard, and the loads it would have used, from `FFFFFFF8` and `FFFFFFFC`, read 0. [A keyboard from key parts](../additions/keyboard.md), beyond the guide, keeps the fast path.

## A program that uses them

Write this in `IMEM`'s `ASM` tab in place of the test program. Keep a copy of the test program first, to check the CPU with it again later.

```
# Print HI, then copy IO_DIAL to NUMBER_SCREEN.
    addi x10, x0, 72        # H
    sw x10, -12(x0)         # to the text screen
    addi x10, x0, 73        # I
    sw x10, -12(x0)
loop:
    lw x11, -16(x0)         # IO_DIAL
    sw x11, -16(x0)         # to NUMBER_SCREEN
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
| `18` | `FF9FF06F` | `jal x0, loop` |

Reset the program and step it. After four cycles the text screen shows `HI`. Set `IO_DIAL`, and `NUMBER_SCREEN` follows it within a few cycles.

Then put the test program back and run it again. It uses only data memory, so it should still pass as it did in the last chapter.
