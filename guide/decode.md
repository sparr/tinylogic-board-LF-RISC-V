# Decode

The `INSTR` screen shows the instruction the CPU is running, as a 32-bit number. This chapter works out what that number means: what kind of instruction it is, which registers it uses, the number built into it, and which instruction it is. That is the course's [Decode Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#decode-logic), in three labs: [instruction type](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#instruction-type-decode-logic), [instruction fields](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#instruction-field-decode-logic), and [the instruction itself](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#decode-logic-instruction).

![The course's block diagram with the decode logic in dark blue](images/rv_dec.png)

| Chip | Function | Built from |
|---|---|---|
| `MATCH` | 1 when `A` equals `P`, or `M` is 0 | an `XOR` and a `NAND` |
| `MATCH8` | 1 when `A` equals `P` in every bit where `M` is 1 | eight `MATCH`s, two `NAND3`s, a `NAND`, and a `NOR3` |
| `MATCH16` | the course's `==?`: 1 when `A` matches a pattern with don't-cares | two `MATCH8`s and an `AND` |
| `DEC_BITS` | the course's `$dec_bits`: the bits that tell instructions apart | splitters |
| `FIELDS` | the register numbers `RD`, `RS1`, and `RS2` | splitters |
| `INSTR_TYPE` | which of the six instruction types it is | a `DEC_BITS`, ten `MATCH16`s, and two `OR3`s |
| `IMM` | the immediate, the number built into the instruction | an `INSTR_TYPE`, splitters, a `MUX2X8`, and five `MUX2X32`s |
| `DECODE` | which instruction it is, for the eight the sum program needs | a `DEC_BITS` and eight `MATCH16`s |

## Instruction formats

![The RISC-V base instruction formats: R, I, S, B, U, and J, showing which bits of the instruction hold funct7, rs2, rs1, funct3, rd, opcode, and the immediate](images/RISC-V_instruction_formats.png)

Every RISC-V instruction is 32 bits, laid out in one of six formats. The fields mostly sit in the same places in every format:

- `opcode`, bits 6 to 0, says roughly what the instruction does, and which format it uses.
- `rd`, bits 11 to 7, is the destination register, the one the result is written to.
- `rs1`, bits 19 to 15, and `rs2`, bits 24 to 20, are the two source registers.
- `funct3`, bits 14 to 12, and `funct7`, bits 31 to 25, pick between instructions with the same `opcode`.
- The **immediate** is a number inside the instruction, such as the 10 in `addi x12, x0, 10`. Its bits are spread around differently in each format.

## Matching with don't-cares

The course decodes everything by comparing bits with a pattern, where some bits of the pattern don't matter. Its `==?` operator writes a don't-care as `x`:

```
$is_u_instr = $instr[6:2] ==? 5'b0x101;
```

That is 1 when bits 6, 4, 3, and 2 are `0`, `1`, `0`, and `1`, whatever bit 5 is.

A single binary number can't encode that three-value `0` `1` `x` scheme. The implementation that will be used here is to put the **pattern** `P` in one number, which could be `00101` or `01101` in the example above, and a **mask** `M` in another number, which would be `10111` with the `0` representing the `x` in the example.

A bit `A` is `OK` if either the mask bit `M` is 0 or the pattern bit `P` matches `A`. `NOT(M)` is true if the mask bit isn't. `XNOR(A,P)` is true if `A` matches `P`. So `OK = OR(NOT(M),XNOR(A,P))` would work, but it has a lot of unnecessary implicit and explicit inversions. A simpler set of gates to accomplish the same thing is `NAND(M, XOR(A, P))`. You could work out the inversions or the truth tables to confirm this.

### `MATCH`

One bit of the test: `OK = NAND(M, XOR(A, P))`.

1. Double-click the `BENCH` to work inside it.
2. Place `TOGGLE`s named `A`, `P`, and `M` in a column on the left, and a `BIT LIGHT` named `OK` on the right.
3. An `XOR` on `A` and `P`.
4. A `NAND` on `M` and the `XOR`'s output, into `OK`.

| `A` | `P` | `M` | `OK` |
|---|---|---|---|
| 0 | 0 | 0 | 1 |
| 0 | 0 | 1 | 1 |
| 0 | 1 | 0 | 1 |
| 0 | 1 | 1 | 0 |
| 1 | 0 | 0 | 1 |
| 1 | 0 | 1 | 0 |
| 1 | 1 | 0 | 1 |
| 1 | 1 | 1 | 1 |

With `M` at 0, `OK` is always 1. With `M` at 1, `OK` is 1 only when `A` and `P` are the same.

Make the chip `MATCH`, then clear the bench.

### `MATCH8`

Eight `MATCH`s, one per bit, and an `AND` of their eight `OK`s: two `NAND3`s and a `NAND` are each 0 when all their inputs are 1, and a `NOR3` is 1 when all three of those are 0.

1. Place `8-BIT NUMBER DIAL`s `A`, `P`, and `M` in a column on the left, and a `BIT LIGHT` named `OK` on the right.
2. An `8-BIT SPLITTER` on each dial.
3. Eight `MATCH`s in a column, for bits 0 to 7. `MATCH` number n takes bit n of `A`, `P`, and `M` on its `A`, `P`, and `M`. Their outputs are `OK0` to `OK7`.
4. A `NAND3` on `OK0`, `OK1`, and `OK2`, a `NAND3` on `OK3`, `OK4`, and `OK5`, and a `NAND` on `OK6` and `OK7`.
5. A `NOR3` on the outputs of those three, into `OK`.

| `A` | `P` | `M` | `OK` |
|---|---|---|---|
| `13` | `13` | `FF` | 1 |
| `33` | `13` | `FF` | 0 |
| `33` | `13` | `DF` | 1 |
| `A5` | `00` | `00` | 1 |
| `A5` | `5A` | `01` | 0 |
| `A5` | `5A` | `F0` | 0 |
| `FF` | `FE` | `7F` | 0 |

With `M` at `00`, nothing matters and everything matches. In the third row, `33` and `13` differ only in bit 5, which `M` leaves out.

Make the chip `MATCH8`, then clear the bench.

### `MATCH16`

The patterns the CPU needs are up to 11 bits, so `MATCH16` matches 16. It takes `A`, `P`, and `M` like `MATCH8`, 16 bits each.

1. Place `16-BIT NUMBER DIAL`s named `A`, `P`, and `M` in a column on the left, and a `BIT LIGHT` named `OK` on the right.
2. A `16-BIT SPLITTER` on each dial, changed from `PINS OF 1` to `PINS OF 8` (two bytes).
3. A `MATCH8` for the low byte: the low bytes of `A`, `P`, and `M` on its `A`, `P`, and `M`.
4. A `MATCH8` for the high byte: the high bytes of `A`, `P`, and `M` on its `A`, `P`, and `M`.
5. An `AND` on the two `MATCH8`s' `OK`s, into `OK`.

| `A` | `P` | `M` | `OK` |
|---|---|---|---|
| `0013` | `0013` | `03FF` | 1 |
| `0413` | `0013` | `03FF` | 1 |
| `0413` | `0013` | `07FF` | 0 |
| `0033` | `0033` | `07FF` | 1 |
| `0433` | `0033` | `07FF` | 0 |
| `0663` | `0263` | `03FF` | 1 |
| `FFFF` | `0000` | `0000` | 1 |
| `1234` | `1234` | `FFFF` | 1 |
| `1234` | `1235` | `FFFF` | 0 |

Make the chip `MATCH16`, then clear the bench.

## `DEC_BITS`

![The course's decode table: for each instruction, its opcode, funct3, and instr[30], with the ones the sum program needs circled](images/decode.png)

Which instruction it is comes from three fields: the `opcode`, `funct3`, and bit 30, which is the only bit of `funct7` that matters for the instructions this CPU runs. The course puts them side by side in one 11-bit signal:

```
$dec_bits[10:0] = {$instr[30], $funct3, $opcode};
```

1. Place a `32-BIT NUMBER DIAL` named `INSTR` on the left, and a `16-BIT NUMBER SCREEN` named `DEC_BITS` on the right.
2. A `32-BIT SPLITTER` on `INSTR`, set to `PINS OF 1`.
3. A `16-BIT SPLITTER`, flipped, at its starting `PINS OF 1`, joining into `DEC_BITS`.
4. `INSTR` bits 0 to 6 (`1` to `64`) to the joiner's bits 0 to 6 (`1` to `64`), bits 12 to 14 (`4K` to `16K`) to its bits 7 to 9 (`128` to `512`), and bit 30 to its bit 10 (`1K`). Leave its bits 11 to 15 (`2K` to `32K`) unwired.

| `INSTR` | `DEC_BITS` | |
|---|---|---|
| `00000713` | `0013` | `addi x14, x0, 0` |
| `00E68733` | `0033` | `add x14, x13, x14` |
| `FEC6CCE3` | `0663` | `blt x13, x12, loop` |
| `FD470F13` | `0413` | `addi x30, x14, -44` |
| `00005063` | `02E3` | `bge x0, x0, done` |
| `402081B3` | `0433` | `sub x3, x1, x2` |

Make the chip `DEC_BITS`, then clear the bench.

## `FIELDS`

The course's fields are `$rd`, `$rs1`, `$rs2`, `$funct3`, and `$opcode`, each a slice of the instruction, such as `$rs2[4:0] = $instr[24:20]`. `DEC_BITS` already holds `funct3` and the `opcode`, so `FIELDS` gives the three register numbers. Each is 5 bits, but the game's register file takes register numbers 8 bits wide, so they come out as bytes with the top 3 bits 0.

1. Place a `32-BIT NUMBER DIAL` named `INSTR` on the left, and `8-BIT NUMBER SCREEN`s named `RD`, `RS1`, and `RS2` in a column on the right.
2. A `32-BIT SPLITTER` on `INSTR`, set to `PINS OF 1`.
3. An `8-BIT SPLITTER`, flipped, into each screen.
4. `INSTR` bits 7 to 11 (`128` to `2K`) to `RD`'s joiner bits 0 to 4 (`1` to `16`), bits 15 to 19 (`32K`, then 16 to 19) to `RS1`'s, and bits 20 to 24 to `RS2`'s. Leave each joiner's bits 5 to 7 (`32` to `128`) unwired.

| `INSTR` | `RD` | `RS1` | `RS2` | |
|---|---|---|---|---|
| `00E68733` | `0E` | `0D` | `0E` | `add x14, x13, x14` |
| `00168693` | `0D` | `0D` | `01` | `addi x13, x13, 1` |
| `FEC6CCE3` | `19` | `0D` | `0C` | `blt x13, x12, loop` |
| `402081B3` | `03` | `01` | `02` | `sub x3, x1, x2` |

A field is only **valid** for some types: an `addi` has no `rs2`, so its `RS2` is really bits of its immediate (the 1 above), and a branch has no `rd`. The course works out a `_valid` signal for each field. This CPU needs only `RD_VALID`, in the next chapter, to keep instructions with no `rd` from writing a register. The register file reads both source registers for every instruction, and a value read but not used does no harm.

Make the chip `FIELDS`, then clear the bench.

## `INSTR_TYPE`

![The course's table of instruction types by opcode bits 6 to 2](images/instr_type_table.png)

The type comes from `opcode` bits 6 to 2; bits 1 and 0 are always `11`. Some types have more than one opcode, and some opcodes leave a bit out. Each box of the table is one pattern, and a type is the `OR` of its patterns. The course's example, `$instr[6:2] ==? 5'b0x101`, is U-type.

`DEC_BITS` holds `opcode` bits 6 to 2 at the same place, so each pattern is a `MATCH16` on `DEC_BITS`. Bits 6 to 2 of a byte are its value shifted left by 2, which is the same as multiplying by 4. For U-type, the mask `10111` becomes `1011100`, `5C`, and the pattern `00101` becomes `0010100`, `14`, so the `P` dial holds `0014` and the `M` dial `005C`.

| Type | `opcode` bits 6 to 2 | `P` | `M` |
|---|---|---|---|
| R | `01011` | `002C` | `007C` |
| R | `011x0` | `0030` | `0074` |
| R | `10100` | `0050` | `007C` |
| I | `0000x` | `0000` | `0078` |
| I | `001x0` | `0010` | `0074` |
| I | `11001` | `0064` | `007C` |
| S | `0100x` | `0020` | `0078` |
| B | `11000` | `0060` | `007C` |
| U | `0x101` | `0014` | `005C` |
| J | `11011` | `006C` | `007C` |

1. Place a `32-BIT NUMBER DIAL` named `INSTR` on the left, and `BIT LIGHT`s named `IS_R`, `IS_I`, `IS_S`, `IS_B`, `IS_U`, and `IS_J` in a column on the right.
2. A `DEC_BITS` with `INSTR` on its `INSTR`.
3. Ten `MATCH16`s, each with `DEC_BITS` on its `A`, and `16-BIT NUMBER DIAL`s named `P` and `M` on its `P` and `M`, set to its values from the table and to **fixed** on their cards. A fixed dial stays inside the chip as a constant, the way the fixed `1` dial did in `FIBONACCI`.
4. An `OR3` on the three R-type `MATCH16`s, into `IS_R`, and one on the three I-type ones, into `IS_I`.
5. The other four `MATCH16`s straight into `IS_S`, `IS_B`, `IS_U`, and `IS_J`.

| `INSTR` | Lit | |
|---|---|---|
| `00E68733` | `IS_R` | `add x14, x13, x14` |
| `402081B3` | `IS_R` | `sub x3, x1, x2` |
| `00000713` | `IS_I` | `addi x14, x0, 0` |
| `FFC12303` | `IS_I` | `lw x6, -4(x2)` |
| `00512423` | `IS_S` | `sw x5, 8(x2)` |
| `FEC6CCE3` | `IS_B` | `blt x13, x12, loop` |
| `123450B7` | `IS_U` | `lui x1, 0x12345` |
| `FF1FF0EF` | `IS_J` | `jal x1, -16` |

Exactly one light is on for each.

Make the chip `INSTR_TYPE`, then clear the bench.

## `IMM`

![The course's table of how each format's immediate is formed from instruction bits](images/imm.png)

The immediate is the one field that moves around. Each format puts its bits in different places, and all but U-type are signed: the top bit of the instruction, bit 31, is copied into every bit above the field. That is **sign extension**, and it is what makes `-44` in `addi x30, x14, -44` come out as `FFFFFFD4`. U-type works the other way: its 20 bits are the top of the number, bits 12 to 31, and the low 12 bits are always 0, so they stay unwired. `lui` uses it to set the upper part of a register, and an `addi` after it can fill in the low 12 bits. The course writes it as a chain of `? :`:

```
$imm[31:0] = $is_i_instr ? {  {21{$instr[31]}},  $instr[30:20]  } :
             $is_s_instr ? {...} :
             ...
                           32'b0;  // Default
```

Each format's immediate is only wiring: instruction bits moved to new places. Copying bit 31 into many places is the one part that would take a lot of wires, so a `MUX2X8` makes a whole byte of it at once: nothing on `I0`, a fixed `FF` on `I1`, and bit 31 on `S` give `FF` when bit 31 is 1 and `00` when it is 0. That byte is the **sign byte**.

Each format's immediate is a flipped `32-BIT SPLITTER` at `PINS OF 8`, joining four bytes. Its bytes come from the sign byte, from an `8-BIT SPLITTER` flipped into a joiner, or from nothing (0). In this table, `n` is `INSTR` bit n, `s` is `INSTR` bit 31, `-` is unwired, and each byte's bits are listed in the joiner's order, bits 0 to 7 (`1` to `128`). On the `INSTR` splitter, bits 7 to 15 are `128` to `32K`, and bits 16 and up are labeled with their bit numbers:

| Format | Bits 0 to 7 | Bits 8 to 15 | Bits 16 to 23 | Bits 24 to 31 |
|---|---|---|---|---|
| I | 20 21 22 23 24 25 26 27 | 28 29 30 s s s s s | sign byte | sign byte |
| S | 7 8 9 10 11 25 26 27 | 28 29 30 s s s s s | sign byte | sign byte |
| B | - 8 9 10 11 25 26 27 | 28 29 30 7 s s s s | sign byte | sign byte |
| U | - | - - - - 12 13 14 15 | 16 17 18 19 20 21 22 23 | 24 25 26 27 28 29 30 31 |
| J | - 21 22 23 24 25 26 27 | 28 29 30 20 12 13 14 15 | 16 17 18 19 s s s s | sign byte |

Then a chain of five `MUX2X32`s picks one. Only one type is ever 1, so the order doesn't matter, and an instruction of none of these types, such as `add`, leaves the 0 at the start of the chain.

1. Place a `32-BIT NUMBER DIAL` named `INSTR` on the left, and a `32-BIT NUMBER SCREEN` named `IMM` on the right.
2. An `INSTR_TYPE` with `INSTR` on its `INSTR`.
3. A `32-BIT SPLITTER` on `INSTR`, set to `PINS OF 1`.
4. The sign byte: a `MUX2X8` with nothing on `I0`, an `8-BIT NUMBER DIAL` named `-1`, set to `FF` and fixed, on `I1`, and `INSTR` bit 31 on `S`.
5. For each format, a `32-BIT SPLITTER` flipped and left at `PINS OF 8`, with its bytes wired as the table shows, using flipped `8-BIT SPLITTER`s for the bytes made of single bits.
6. Five `MUX2X32`s in a column, in the table's order. The top one has nothing on `I0`, the I-type immediate on `I1`, and `IS_I` on `S`. Each one below takes the `OUT` of the one above on `I0`; on `I1` and `S` they take the S and `IS_S`, B and `IS_B`, U and `IS_U`, and J and `IS_J`. The bottom one's `OUT` goes into `IMM`.

| `INSTR` | `IMM` | |
|---|---|---|
| `00A00613` | `0000000A` | `addi x12, x0, 10` |
| `FD470F13` | `FFFFFFD4` | `addi x30, x14, -44` |
| `00E68733` | `00000000` | `add x14, x13, x14` |
| `FEC6CCE3` | `FFFFFFF8` | `blt x13, x12, loop` |
| `7E208F63` | `000007FE` | `beq x1, x2, +2046` |
| `00512423` | `00000008` | `sw x5, 8(x2)` |
| `FFC12303` | `FFFFFFFC` | `lw x6, -4(x2)` |
| `123450B7` | `12345000` | `lui x1, 0x12345` |
| `FF1FF0EF` | `FFFFFFF0` | `jal x1, -16` |

**A shortcut for the sign.** A joiner doesn't have to split into pieces of one size. A flipped `16-BIT SPLITTER` at `PINS OF 8`, with the sign byte on both pins, makes a 16-bit **sign word**. The I, S, and B formats' joiners can then be set to `PINS OF 16`: the sign word on the high half, and a flipped `16-BIT SPLITTER` at `PINS OF 1` on the low half, with the instruction bits and bit 31 wired as the table shows. That is two joiners per format instead of four. Tags such as `SIGN_WORD` and `INSTR31` save running bit 31 and the sign word to every format.

A branch's offset is in bytes and always even, so the B and J formats don't store bit 0: it is always 0. That lets a branch reach twice as far.

Make the chip `IMM`, then clear the bench.

## `DECODE`

The last step tells the instructions apart. The course matches `$dec_bits` against each instruction's row of the decode table, for example:

```
$is_beq = $dec_bits ==? 11'bx_000_1100011;
```

The `x` is bit 10, `instr[30]`, which a branch doesn't use. In an `addi` it is part of the immediate, which is why the two `addi`s in the `DEC_BITS` table gave `0013` and `0413`. Only `add` and `sub` need it: it is the one bit that tells them apart, `0033` and `0433`. A mask of `03FF` leaves bit 10 out, and `07FF` keeps it.

| Output | Course pattern | `P` | `M` |
|---|---|---|---|
| `IS_ADDI` | `x_000_0010011` | `0013` | `03FF` |
| `IS_ADD` | `0_000_0110011` | `0033` | `07FF` |
| `IS_BEQ` | `x_000_1100011` | `0063` | `03FF` |
| `IS_BNE` | `x_001_1100011` | `00E3` | `03FF` |
| `IS_BLT` | `x_100_1100011` | `0263` | `03FF` |
| `IS_BGE` | `x_101_1100011` | `02E3` | `03FF` |
| `IS_BLTU` | `x_110_1100011` | `0363` | `03FF` |
| `IS_BGEU` | `x_111_1100011` | `03E3` | `03FF` |

These are the instructions the sum program needs, circled in the course's table: `addi`, `add`, and the six conditional branches. The [Branches](branches.md) chapter builds all six, though the program uses only `blt` and `bge`. The rest of the instructions come in the course's Chapter 5.

You can skip most of the following steps to build this chip by starting with a copy of `INSTR_TYPE`, which already has most of the necessary components laid out. If you do that, you'll delete extra `MATCH16`s, rename and duplicate some outputs, and change all the `P` and `M` inputs.

1. Place a `32-BIT NUMBER DIAL` named `INSTR` on the left, and `BIT LIGHT`s named `IS_ADDI`, `IS_ADD`, `IS_BEQ`, `IS_BNE`, `IS_BLT`, `IS_BGE`, `IS_BLTU`, and `IS_BGEU` in a column on the right.
2. A `DEC_BITS` with `INSTR` on its `INSTR`.
3. Eight `MATCH16`s, each with `DEC_BITS` on its `A` and fixed `16-BIT NUMBER DIAL`s named `P` and `M` on its `P` and `M`, set from the table, into its light.

| `INSTR` | Lit | |
|---|---|---|
| `00000713` | `IS_ADDI` | `addi x14, x0, 0` |
| `FD470F13` | `IS_ADDI` | `addi x30, x14, -44` |
| `00E68733` | `IS_ADD` | `add x14, x13, x14` |
| `402081B3` | none | `sub x3, x1, x2` |
| `7E208F63` | `IS_BEQ` | `beq x1, x2, +2046` |
| `00629463` | `IS_BNE` | `bne x5, x6, +8` |
| `FEC6CCE3` | `IS_BLT` | `blt x13, x12, loop` |
| `00005063` | `IS_BGE` | `bge x0, x0, done` |
| `FE41ECE3` | `IS_BLTU` | `bltu x3, x4, -8` |
| `FE20FEE3` | `IS_BGEU` | `bgeu x1, x2, -4` |
| `00512423` | none | `sw x5, 8(x2)` |

Make the chip `DECODE`, then clear the bench.

## On the main board

1. A `FIELDS` with an `INSTR` tag on its `INSTR`. Its outputs go to `8-BIT TAG`s named `RD`, `RS1`, and `RS2`.
2. An `INSTR_TYPE` with an `INSTR` tag on its `INSTR`. Its outputs go to `TAG`s named `IS_R`, `IS_I`, `IS_S`, `IS_B`, `IS_U`, and `IS_J`.
3. An `IMM` with an `INSTR` tag on its `INSTR`. Its `IMM` goes to a `32-BIT TAG` named `IMM`.
4. A `DECODE` with an `INSTR` tag on its `INSTR`. Its outputs go to `TAG`s with the same names as its pins.
5. To watch them, in the monitor area: a `32-BIT NUMBER SCREEN` named `IMM` on an `IMM` tag, `8-BIT NUMBER SCREEN`s on `RD`, `RS1`, and `RS2` tags, and `BIT LIGHT`s on the `IS_` tags.

Start the program over (`RST` on, step twice, `RST` off) and step through it. Each instruction shows its fields:

| `PC` | `RD` | `RS1` | `RS2` | `IMM` | Lit | |
|---|---|---|---|---|---|---|
| `00000000` | `0E` | `00` | `00` | `00000000` | `IS_I`, `IS_ADDI` | `addi x14, x0, 0` |
| `00000004` | `0C` | `00` | `0A` | `0000000A` | `IS_I`, `IS_ADDI` | `addi x12, x0, 10` |
| `00000008` | `0D` | `00` | `01` | `00000001` | `IS_I`, `IS_ADDI` | `addi x13, x0, 1` |
| `0000000C` | `0E` | `0D` | `0E` | `00000000` | `IS_R`, `IS_ADD` | `add x14, x13, x14` |
| `00000010` | `0D` | `0D` | `01` | `00000001` | `IS_I`, `IS_ADDI` | `addi x13, x13, 1` |
| `00000014` | `19` | `0D` | `0C` | `FFFFFFF8` | `IS_B`, `IS_BLT` | `blt x13, x12, loop` |
| `00000018` | `1E` | `0E` | `14` | `FFFFFFD4` | `IS_I`, `IS_ADDI` | `addi x30, x14, -44` |
| `0000001C` | `00` | `00` | `00` | `00000000` | `IS_B`, `IS_BGE` | `bge x0, x0, done` |

The `FFFFFFF8` for `blt` is -8, the jump back to `loop`, and `FFFFFFD4` is -44.
