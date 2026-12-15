# The rest of the decode

The CPU runs the sum program. The course's Chapter 5 finishes it, and starts with a new program: its [Test Program](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#test-program) runs one of each instruction and checks each answer. Then its [Decode Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#decode-logic) recognizes every instruction the CPU will run. This chapter does both, though it recognizes far fewer instructions one by one than the course does, for reasons below.

| Chip | Function | Built from |
|---|---|---|
| `FUNCT` | `funct3`, bits 12 to 14 of the instruction, and bit 30 | a splitter |
| `DECODE_REST` | `IS_LOAD`, `IS_LUI`, `IS_AUIPC`, `IS_JAL`, and `IS_JALR` | a `DEC_BITS` and five `MATCH16`s |

## The test program

The course's test program puts two operands in `x1` and `x2` and a negative one in `x3`. Then it runs each instruction once, into its own register from `x5` up. The program contains constants for each expected result with its first bit flipped, so a `xori` with the result will produce `1` for a correct answer. If every instruction works, `x5` to `x30` all end up as 1.

The guide's version changes three things, so that the jumps are tested as well:

- The course's `jal` and `jalr` jump to the very next instruction, which is where the `PC` goes anyway, so a CPU that never jumps still passes. Here each one jumps over an instruction that sets its register to 0. If the jump doesn't happen, that register's check fails.
- The end is a function call: `jal x1, func` calls a function that sets `x31`, the one register the course doesn't use, to 1, and returns with `jalr x0, 0(x1)` to `done`.
- `done` is `beq x0, x0, done`, a branch to itself, instead of the course's `jal x0, done`. Branches already work, so the program stops at `done` even before the jumps are built. A return that doesn't jump lands in a second loop, `fail`.

The program passes when `x5` to `x31` are all 1 and the `PC` stays at `done`.

In the `ROM`'s `ASM` tab, replace the sum program with this one, and write it with `Ctrl+Enter`. (The sum program is in [The plan and the harness](harness.md), if you want it back later.)

```
# The course's test program, as changed above: x5 to x31 end up as 1
        addi x1, x0, 21       # operands: 21,
        addi x2, x0, 7        # 7,
        addi x3, x0, -4       # and -4
        andi x5, x1, 92       # each instruction, then
        xori x5, x5, 21       # XOR with its answer, plus 1
        ori x6, x1, 92
        xori x6, x6, 92
        addi x7, x1, 7
        xori x7, x7, 29
        slli x8, x1, 6
        xori x8, x8, 1345
        srli x9, x1, 2
        xori x9, x9, 4
        and x10, x1, x2
        xori x10, x10, 4
        or x11, x1, x2
        xori x11, x11, 22
        xor x12, x1, x2
        xori x12, x12, 19
        add x13, x1, x2
        xori x13, x13, 29
        sub x14, x1, x2
        xori x14, x14, 15
        sll x15, x2, x2
        xori x15, x15, 897
        srl x16, x1, x2
        xori x16, x16, 1
        sltu x17, x2, x1
        xori x17, x17, 0
        sltiu x18, x2, 21
        xori x18, x18, 0
        lui x19, 0
        xori x19, x19, 1
        srai x20, x3, 1
        xori x20, x20, -1
        slt x21, x3, x1
        xori x21, x21, 0
        slti x22, x3, 1
        xori x22, x22, 0
        sra x23, x1, x2
        xori x23, x23, 1
        auipc x4, 4           # x4 = PC + 4000 (hex)
        srli x24, x4, 7
        xori x24, x24, 128
        jal x25, link1        # x25 = the address after this one
        addi x25, x0, 0       # skipped: a jump that fails leaves x25 at 0
link1:  auipc x4, 0           # x4 = the address of link1
        sub x25, x4, x25      # 4 if the jump linked and jumped
        addi x25, x25, -3
        jalr x26, 20(x4)      # x26 = PC + 4, jump to x4 + 20
        addi x26, x0, 0       # skipped: a jump that fails leaves x26 at 0
        sub x26, x26, x4
        addi x26, x26, -15
        sw x1, 1(x2)          # 21 into memory at address 8
        lw x27, 1(x2)         # and back out
        xori x27, x27, 20
        addi x28, x0, 1
        addi x29, x0, 1
        addi x30, x0, 1
        jal x1, func          # call func; x1 = the address of done
done:   beq x0, x0, done      # stay here: the end
func:   addi x31, x0, 1       # x31 = 1: the function ran
        jalr x0, 0(x1)        # return to done
fail:   beq x0, x0, fail      # a return that doesn't jump ends here
```

It is 64 instructions, from address `00` to `FC`:

| Word | Offset | Hex | Instruction |
|---|---|---|---|
| 0 | `00` | `01500093` | `addi x1, x0, 21` |
| 1 | `04` | `00700113` | `addi x2, x0, 7` |
| 2 | `08` | `FFC00193` | `addi x3, x0, -4` |
| 3 | `0C` | `05C0F293` | `andi x5, x1, 92` |
| 4 | `10` | `0152C293` | `xori x5, x5, 21` |
| 5 | `14` | `05C0E313` | `ori x6, x1, 92` |
| 6 | `18` | `05C34313` | `xori x6, x6, 92` |
| 7 | `1C` | `00708393` | `addi x7, x1, 7` |
| 8 | `20` | `01D3C393` | `xori x7, x7, 29` |
| 9 | `24` | `00609413` | `slli x8, x1, 6` |
| 10 | `28` | `54144413` | `xori x8, x8, 1345` |
| 11 | `2C` | `0020D493` | `srli x9, x1, 2` |
| 12 | `30` | `0044C493` | `xori x9, x9, 4` |
| 13 | `34` | `0020F533` | `and x10, x1, x2` |
| 14 | `38` | `00454513` | `xori x10, x10, 4` |
| 15 | `3C` | `0020E5B3` | `or x11, x1, x2` |
| 16 | `40` | `0165C593` | `xori x11, x11, 22` |
| 17 | `44` | `0020C633` | `xor x12, x1, x2` |
| 18 | `48` | `01364613` | `xori x12, x12, 19` |
| 19 | `4C` | `002086B3` | `add x13, x1, x2` |
| 20 | `50` | `01D6C693` | `xori x13, x13, 29` |
| 21 | `54` | `40208733` | `sub x14, x1, x2` |
| 22 | `58` | `00F74713` | `xori x14, x14, 15` |
| 23 | `5C` | `002117B3` | `sll x15, x2, x2` |
| 24 | `60` | `3817C793` | `xori x15, x15, 897` |
| 25 | `64` | `0020D833` | `srl x16, x1, x2` |
| 26 | `68` | `00184813` | `xori x16, x16, 1` |
| 27 | `6C` | `001138B3` | `sltu x17, x2, x1` |
| 28 | `70` | `0008C893` | `xori x17, x17, 0` |
| 29 | `74` | `01513913` | `sltiu x18, x2, 21` |
| 30 | `78` | `00094913` | `xori x18, x18, 0` |
| 31 | `7C` | `000009B7` | `lui x19, 0` |
| 32 | `80` | `0019C993` | `xori x19, x19, 1` |
| 33 | `84` | `4011DA13` | `srai x20, x3, 1` |
| 34 | `88` | `FFFA4A13` | `xori x20, x20, -1` |
| 35 | `8C` | `0011AAB3` | `slt x21, x3, x1` |
| 36 | `90` | `000ACA93` | `xori x21, x21, 0` |
| 37 | `94` | `0011AB13` | `slti x22, x3, 1` |
| 38 | `98` | `000B4B13` | `xori x22, x22, 0` |
| 39 | `9C` | `4020DBB3` | `sra x23, x1, x2` |
| 40 | `A0` | `001BCB93` | `xori x23, x23, 1` |
| 41 | `A4` | `00004217` | `auipc x4, 4` |
| 42 | `A8` | `00725C13` | `srli x24, x4, 7` |
| 43 | `AC` | `080C4C13` | `xori x24, x24, 128` |
| 44 | `B0` | `00800CEF` | `jal x25, link1` |
| 45 | `B4` | `00000C93` | `addi x25, x0, 0` |
| 46 | `B8` | `00000217` | `link1: auipc x4, 0` |
| 47 | `BC` | `41920CB3` | `sub x25, x4, x25` |
| 48 | `C0` | `FFDC8C93` | `addi x25, x25, -3` |
| 49 | `C4` | `01420D67` | `jalr x26, 20(x4)` |
| 50 | `C8` | `00000D13` | `addi x26, x0, 0` |
| 51 | `CC` | `404D0D33` | `sub x26, x26, x4` |
| 52 | `D0` | `FF1D0D13` | `addi x26, x26, -15` |
| 53 | `D4` | `001120A3` | `sw x1, 1(x2)` |
| 54 | `D8` | `00112D83` | `lw x27, 1(x2)` |
| 55 | `DC` | `014DCD93` | `xori x27, x27, 20` |
| 56 | `E0` | `00100E13` | `addi x28, x0, 1` |
| 57 | `E4` | `00100E93` | `addi x29, x0, 1` |
| 58 | `E8` | `00100F13` | `addi x30, x0, 1` |
| 59 | `EC` | `008000EF` | `jal x1, func` |
| 60 | `F0` | `00000063` | `done: beq x0, x0, done` |
| 61 | `F4` | `00100F93` | `func: addi x31, x0, 1` |
| 62 | `F8` | `00008067` | `jalr x0, 0(x1)` |
| 63 | `FC` | `00000063` | `fail: beq x0, x0, fail` |

The course writes this program with its own macros, in binary, and in a few places with its operands in a different order. The lines above are the same instructions in the game's assembler, which writes the operands the standard way: `sw x1, 1(x2)` stores `x1` at the address `x2` + 1.

## What still needs decoding

![The course's decode table: for each instruction, its opcode, funct3, and instr[30], with the ones the sum program needs circled](images/decode.png)

The course gives each remaining instruction its own `$is_` signal, by the same `==?` match as before, and the ALU then has one expression for each. That would be 22 more `MATCH16`s. Most of them aren't needed, because of how the instruction set is laid out. Here are the two opcodes that do arithmetic, side by side:

| `funct3` | R-type, opcode `0110011` | I-type, opcode `0010011` |
|---|---|---|
| `000` | `add`, `sub` | `addi` |
| `001` | `sll` | `slli` |
| `010` | `slt` | `slti` |
| `011` | `sltu` | `sltiu` |
| `100` | `xor` | `xori` |
| `101` | `srl`, `sra` | `srli`, `srai` |
| `110` | `or` | `ori` |
| `111` | `and` | `andi` |

Each row is one operation, done to `SRC2_VALUE` in the R-type column and to `IMM` in the I-type column. Where a row holds two operations, bit 30 tells them apart: it is 1 for `sub`, `sra`, and `srai`. So the ALU needs only `funct3`, bit 30, and `IS_R` from the decode, and this is how most real RISC-V CPUs decode them. `funct3` is three bits of the instruction, wired straight to the ALU. That covers 19 of the course's instructions, two of which `DECODE` already matches.

The rest do something other than one of those eight operations, and each needs its own signal:

| Output | Course pattern | `P` | `M` | What it does |
|---|---|---|---|---|
| `IS_LOAD` | `x_xxx_0000011` | `0003` | `007F` | reads data memory into `rd` |
| `IS_LUI` | `x_xxx_0110111` | `0037` | `007F` | puts the immediate in `rd` |
| `IS_AUIPC` | `x_xxx_0010111` | `0017` | `007F` | puts the `PC` plus the immediate in `rd` |
| `IS_JAL` | `x_xxx_1101111` | `006F` | `007F` | jumps to the `PC` plus the immediate |
| `IS_JALR` | `x_000_1100111` | `0067` | `03FF` | jumps to `SRC1_VALUE` plus the immediate |

Stores need no new signal: `IS_S` from `INSTR_TYPE` is every store. `IS_LOAD` ignores `funct3`, as the course's `$is_load` does: this CPU, like the course's, treats every load as a whole-word load, and every store as a whole-word store.

The `IS_ADDI` and `IS_ADD` from `DECODE` are no longer needed once the next chapter's ALU replaces `ALU_ADD`. The six branch signals still are.

## `FUNCT`

1. Double-click the `BENCH` to work inside it.
2. Place a `32-BIT NUMBER DIAL` named `INSTR` on the left, and `BIT LIGHT`s named `F0`, `F1`, `F2`, and `I30` in a column on the right.
3. A `32-BIT SPLITTER` on `INSTR`, set to `PINS OF 1`.
4. Its bits 12 to 14 (`4K` to `16K`) into `F0`, `F1`, and `F2`, and its bit 30 into `I30`.

| `INSTR` | `F0` | `F1` | `F2` | `I30` | |
|---|---|---|---|---|---|
| `002086B3` | 0 | 0 | 0 | 0 | `add x13, x1, x2` |
| `40208733` | 0 | 0 | 0 | 1 | `sub x14, x1, x2` |
| `00609413` | 1 | 0 | 0 | 0 | `slli x8, x1, 6` |
| `4011DA13` | 1 | 0 | 1 | 1 | `srai x20, x3, 1` |
| `4020DBB3` | 1 | 0 | 1 | 1 | `sra x23, x1, x2` |
| `05C0F293` | 1 | 1 | 1 | 0 | `andi x5, x1, 92` |
| `01513913` | 1 | 1 | 0 | 0 | `sltiu x18, x2, 21` |
| `001120A3` | 0 | 1 | 0 | 0 | `sw x1, 1(x2)` |

Make the chip `FUNCT`, then clear the bench.

## `DECODE_REST`

Built like `DECODE`, with the patterns from the table above. You can start from a copy of `DECODE`, delete three `MATCH16`s, and rename the outputs and change the `P` and `M` dials of the other five.

1. Place a `32-BIT NUMBER DIAL` named `INSTR` on the left, and `BIT LIGHT`s named `IS_LOAD`, `IS_LUI`, `IS_AUIPC`, `IS_JAL`, and `IS_JALR` in a column on the right.
2. A `DEC_BITS` with `INSTR` on its `INSTR`.
3. Five `MATCH16`s, each with `DEC_BITS` on its `A` and fixed `16-BIT NUMBER DIAL`s named `P` and `M` on its `P` and `M`, set from the table, into its light.

| `INSTR` | Lit | |
|---|---|---|
| `00112D83` | `IS_LOAD` | `lw x27, 1(x2)` |
| `000009B7` | `IS_LUI` | `lui x19, 0` |
| `00004217` | `IS_AUIPC` | `auipc x4, 4` |
| `00800CEF` | `IS_JAL` | `jal x25, link1` |
| `01420D67` | `IS_JALR` | `jalr x26, 20(x4)` |
| `008000EF` | `IS_JAL` | `jal x1, func` |
| `00000063` | none | `done: beq x0, x0, done` |
| `001120A3` | none | `sw x1, 1(x2)` |
| `01500093` | none | `addi x1, x0, 21` |

Make the chip `DECODE_REST`, then clear the bench.

## On the main board

1. A `FUNCT` with an `INSTR` tag on its `INSTR`. Its outputs go to `TAG`s named `F0`, `F1`, `F2`, and `I30`.
2. A `DECODE_REST` with an `INSTR` tag on its `INSTR`. Its outputs go to `TAG`s with the same names as its pins.
3. In the monitor area, `BIT LIGHT`s named `IS_LOAD`, `IS_LUI`, `IS_AUIPC`, `IS_JAL`, and `IS_JALR`, on those tags.

Start the program over (`RST` on, step twice, `RST` off) and step through it, watching the new lights. `IS_LUI` lights at `7C`, `IS_AUIPC` at `A4` and `B8`, `IS_JAL` at `B0` and `EC`, `IS_JALR` at `C4`, `IS_S` at `D4`, and `IS_LOAD` at `D8`.

Most of the results are wrong for now, since `ALU_ADD` knows only `addi` and `add`. The jumps aren't built yet either, so the call at `EC` goes on to the next instruction, which is `done`. That is a branch, so the `PC` stops there.

Until then, every instruction that writes a register but isn't `add` or `addi` writes 0, since that is what `ALU_ADD` gives for anything else. At the end, with the `PC` at `F0`, `EDIT REGISTERS` on the register file's card should show 0 everywhere except these:

| Register | Value | Last written by |
|---|---|---|
| `x2` | `00000007` | `addi x2, x0, 7` |
| `x3` | `FFFFFFFC` | `addi x3, x0, -4` |
| `x25` | `FFFFFFFD` | `addi x25, x25, -3`, after the `sub` wrote 0 |
| `x26` | `FFFFFFF1` | `addi x26, x26, -15`, after the `sub` wrote 0 |
| `x28` to `x30` | `00000001` | `addi` |

`x1` is 0 too: the `jal x1, func` at the end writes `ALU_ADD`'s 0 over the 21. The next chapter builds the rest of the ALU.
