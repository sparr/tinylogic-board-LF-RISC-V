# Loads, stores, and data memory

The last piece is memory for data. A program has only 31 registers to work in, and anything more goes in memory: a **store** writes a register's value to memory, and a **load** reads it back into a register. This is the course's [Load, Store, and Data Memory](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#load-store-and-data-memory). At the end, the CPU passes the course's test program.

![The course's block diagram with the data memory in dark blue: the ALU's result as the address, src2 as the store data, and the load data into a mux before the register file](images/rv_dmem.png)

## Addresses

A load or store works out its address the way `addi` works out its sum: `SRC1_VALUE` plus the immediate. `lw x27, 1(x2)` reads from the address `x2` + 1. Loads are I-type, and stores have their own S-type, whose immediate `IMM` already puts together.

- A **load**, `lw rd, imm(rs1)`, reads the word at that address into `rd`.
- A **store**, `sw rs2, imm(rs1)`, writes `SRC2_VALUE` to that address. It has no `rd`.

Like the `PC`, the address counts bytes. RISC-V can load and store single bytes and 16-bit halves too, but the course, and this guide, handle only whole 32-bit words, and treat the other sizes as words. A word's address is a multiple of 4, and the memory is numbered in words, so it needs the same conversion as the `ROM`: a `WORDADDR`. The test program's address, 7 + 1 = 8, is word 2.

The course passes the address through `$result`, adding `$is_load` and `$is_s_instr` to the ALU's chain with `$src1_value + $imm`. In the guide, the ALU's `SUM` is that sum for every I-type and S-type instruction, so the address comes straight from the `ALU_SUM` tag. The `RESULT` screen shows something else for a load or a store, and nothing uses it.

## The data memory

The course's data memory is a library macro again, `m4+dmem`, 32 words of 32 bits. The game's part is a `MEMORY 64KX32`. Its pins are marked `A`, `D`, `W`, `C`, and `Q`, and hovering shows their full names, as on the register file. Like the `ROM`, it reads right away: `Q`, its data out, shows the word at `A`, its address. Like the register file, it writes on a rising edge of `C`, its clock, while `W` is 1: the word on `D` goes into the address on `A`.

The course gives its memory a read enable, `$is_load`. The game's memory always reads, which does no harm: only a load uses what it reads.

On the main board:

1. Place a `MEMORY 64KX32` named `DMEM`. On its card, set `WORDS` to 256, the smallest size that holds the course's 32 words. Leave `BITS` at 32, and `WRITES` at `WHOLE WORDS`. Its address is now 8 bits wide.
2. A `WORDADDR` just left of it, with an `ALU_SUM` tag on its `A`, and its `ADDR` wired to the memory's address.
3. On the memory: a `SRC2_VALUE` tag on its data in, an `IS_S` tag on its write, and a `CLK` tag on its clock.
4. Its data out goes to a `32-BIT TAG` named `LD_DATA`, the course's `$ld_data`.
5. At the register file, unwire the `RESULT` tag from `DATA IN`. Put a `MUX2X32` there, with that `RESULT` tag on `I0`, an `LD_DATA` tag on `I1`, and an `IS_LOAD` tag on `S`. Its `OUT` goes into `DATA IN`.
6. In the monitor area, a `32-BIT NUMBER SCREEN` named `LD_DATA` on an `LD_DATA` tag.

The register file now writes the loaded word for a load, and `RESULT` for everything else:

```
$rf_wr_data[31:0] = $is_load ? $ld_data : $result;
```

## Running the test program

Start the program over and step through it. Everything up to `D4` is as in the last chapter. Here is the end:

| `PC` | `SRC1_VALUE` | `SRC2_VALUE` | `RESULT` | `LD_DATA` | |
|---|---|---|---|---|---|
| `000000CC` | `000000C8` | `000000B8` | `00000010` | `00000000` | `sub x26, x26, x4` |
| `000000D0` | `00000010` | `00000001` | `00000001` | `00000000` | `addi x26, x26, -15` |
| `000000D4` | `00000007` | `00000015` | `00000000` | `00000000` | `sw x1, 1(x2)` |
| `000000D8` | `00000007` | `00000015` | `00000000` | `00000015` | `lw x27, 1(x2)` |
| `000000DC` | `00000015` | `00000001` | `00000001` | `00000000` | `xori x27, x27, 20` |
| `000000E0` | `00000000` | `00000015` | `00000001` | `00000000` | `addi x28, x0, 1` |
| `000000E4` | `00000000` | `00000015` | `00000001` | `00000000` | `addi x29, x0, 1` |
| `000000E8` | `00000000` | `00000015` | `00000001` | `00000000` | `addi x30, x0, 1` |
| `000000EC` | `00000000` | `00000001` | `000000F0` | `00000015` | `jal x1, func` |
| `000000F4` | `00000000` | `000000F0` | `00000001` | `00000000` | `func: addi x31, x0, 1` |
| `000000F8` | `000000F0` | `00000000` | `000000FC` | `00000000` | `jalr x0, 0(x1)` |
| `000000F0` | `00000000` | `00000000` | `00000000` | `00000000` | `done: beq x0, x0, done` |
| `000000F0` | `00000000` | `00000000` | `00000000` | `00000000` | `done: beq x0, x0, done` |

At `D4`, the `sw` puts `x1`, 21 (`15`), on the memory's data in, at word 2, and the rising edge at the end of the cycle writes it. At `D8`, the `lw` reads the same word: `LD_DATA` is `00000015`, and that is what goes into `x27`. The `xori` then makes it 1.

`LD_DATA` shows the word at whatever address `ALU_SUM` gives, for every instruction. Word 2 is the only one the program writes, so the others show 0 in a new memory.

## The check

The course's test passes when `x5` to `x30` are all 1. The guide's version also needs `x31` at 1, set by the function, and the `PC` held at `done`, `F0`. Open the register file's card and press `EDIT REGISTERS`:

| Register | Value |
|---|---|
| `x0` | `00000000` |
| `x1` | `000000F0` |
| `x2` | `00000007` |
| `x3` | `FFFFFFFC` |
| `x4` | `000000B8` |
| `x5` to `x31` | `00000001` |

`x1` is `000000F0` because the call wrote its return address over the 21 it held.

That is every instruction the course's CPU runs, each giving the right answer. It takes 60 cycles from the start to `done`. Reset the program then click `PLAY` on the clock to run at speed and it can finish in a few milliseconds.

That finishes the course: a RISC-V CPU, built from transistors up, that runs 32 of RV32I's 40 instructions: all but `ecall` and `ebreak`, and the byte and halfword loads and stores, which it treats as whole words. (The course says 31 of 47. Its 47, from an older edition of the RISC-V spec, includes seven instructions that are now separate extensions, and its 31 leaves out `fence`, which this CPU runs correctly by doing nothing: `fence` makes memory accesses before it take effect before those after it, and this CPU makes them one at a time, in order.)
