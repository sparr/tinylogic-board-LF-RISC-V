# The full ALU

`ALU_ADD` knows two instructions. This chapter replaces it with an ALU that does them all, the course's [Arithmetic Logic Unit](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#arithmetic-logic-unit) from Chapter 5. Most of the operations are chips you already have. The new ones are the shifts.

| Chip | Function | Built from |
|---|---|---|
| `SHL32` | shift left by 0 to 31 bits | five `MUX2X32`s and splitters |
| `SHR32` | shift right by 0 to 31 bits, filling with 0 or the sign bit | five `MUX2X32`s and splitters, plus a `B31`, an `AND`, and a `MUX2X32` for the fill |
| `ALU` | the result of every operation in the course's ALU, picked by `funct3` | an `ADD32`, a `SUB32`, `SHL32`, `SHR32`, `XOR32`, `OR32`, `AND32`, two `B31`s, gates, and muxes |

## The course's ALU

![The course's ALU expressions: one per instruction, from ANDI to SRAI](images/alu_exprs.png)

The course writes one expression per instruction, and a long chain of `? :` picks the one for the instruction being run. A few use subexpressions it works out first:

```
$sltu_rslt[31:0]  = {31'b0, $src1_value < $src2_value};
$sltiu_rslt[31:0] = {31'b0, $src1_value < $imm};
$sext_src1[63:0]  = { {32{$src1_value[31]}}, $src1_value };
$sra_rslt[63:0]   = $sext_src1 >> $src2_value[4:0];
$srai_rslt[63:0]  = $sext_src1 >> $imm[4:0];
```

As the last chapter showed, `funct3` already says which of eight operations an R-type or I-type instruction does, so the guide's ALU has eight results, not 23, and `funct3` picks one. The ALU's inputs `A` and `B` are `SRC1_VALUE` and `SRC2_VALUE`. Its second operand, `OP2` below, is `B` for an R-type and `IMM` for everything else.

| `funct3` | Result | Built from |
|---|---|---|
| `000` | `A + B`, or `A - B` for `sub` | `ADD32` and `SUB32` |
| `001` | `A << B` | `SHL32` |
| `010` | 1 if `A < B` as signed numbers, else 0 | the `SUB32`'s `BO` and the sign bits, as in `TAKEN_BR` |
| `011` | 1 if `A < B` as unsigned numbers, else 0 | the `SUB32`'s `BO` |
| `100` | `A ^ B` | `XOR32` |
| `101` | `A >> B`, filling with the sign for `sra` and `srai` | `SHR32` |
| `110` | `A \| B` | `OR32` |
| `111` | `A & B` | `AND32` |

`sub` is the one R-type instruction that differs from its I-type partner: there is no `subi`, since `addi` with a negative immediate does the same. So `I30` picks subtraction only when `IS_R` is 1. In an `addi`, bit 30 is a bit of the immediate, and `addi x1, x1, 1024` must still add. `sra` and `srai` both have `I30` set, so the shifter uses it either way.

A shift uses only the low five bits of `B`, a shift of 0 to 31. The course's `slli` and `srli` take six bits of the immediate, but the sixth is always 0 in a valid RV32 instruction.

The instructions that aren't one of these eight, `lui`, `auipc`, `jal`, and `jalr`, get their results on the main board, from a short chain after the ALU.

## Shifting

Shifting left by one moves every bit up one place: bit 0 to bit 1, bit 1 to bit 2, and so on. Bit 31 falls off the top, and a 0 comes in at the bottom. With a splitter and a joiner, that is just wiring: each bit of the splitter to the joiner pin one place up.

A shift by any amount from 0 to 31 is five shifts in a row, by 1, 2, 4, 8, and 16, each either done or skipped by a `MUX2X32`. Each bit of the amount controls one stage: a shift by 6 (`00110`) shifts by 2 and by 4. This is a **barrel shifter**.

Each stage needs fewer wires than the last. A splitter at `PINS OF 2` gives 16 pins of two bits each, and moving each pin one place down the joiner shifts by 2. At `PINS OF 4` a shift by 4 is 7 wires, at `PINS OF 8` a shift by 8 is 3, and at `PINS OF 16` a shift by 16 is 1.

### `SHL32`

1. Double-click the `BENCH` to work inside it.
2. Place `32-BIT NUMBER DIAL`s named `A` and `B` on the left, and a `32-BIT NUMBER SCREEN` named `OUT` on the right.
3. A `32-BIT SPLITTER` on `B`, left at `PINS OF 8`, and an `8-BIT SPLITTER` on its low byte. The `8-BIT SPLITTER`'s bits 0 to 4 (`1` to `16`) are the amount to shift by. Leave the rest unwired. Two short splitters take less room than one at `PINS OF 1`, which is 32 tiles tall.
4. The shift by 1: a `32-BIT SPLITTER` on `A`, at `PINS OF 1`, and a `32-BIT SPLITTER`, flipped, at `PINS OF 1`, to join. Wire each of the splitter's pins but the last to the joiner pin one place below it, with bulk wiring: `Shift+W`, a box around the splitter's top 31 pins, a box around the joiner's bottom 31 pins, and `Enter`. The joiner's top pin, bit 0, stays unwired, so it is 0. Then a `MUX2X32` with `A` on `I0`, the joiner on `I1`, and `B`'s bit 0 (`1`) on `S`.
5. The shift by 2: the same, on the first mux's `OUT`, with the splitter and the joiner at `PINS OF 2`, and `B`'s bit 1 (`2`) on the new mux's `S`.
6. The shifts by 4, 8, and 16: the same again, each on the last mux's `OUT`, at `PINS OF 4`, `8`, and `16`, with `B`'s bits 2, 3, and 4 (`4`, `8`, and `16`) on their `S`. The last mux's `OUT` goes into `OUT`.

| `A` | `B` | `OUT` |
|---|---|---|
| `00000015` | `00000000` | `00000015` |
| `00000015` | `00000001` | `0000002A` |
| `00000015` | `00000006` | `00000540` |
| `00000015` | `0000001F` | `80000000` |
| `12345678` | `00000004` | `23456780` |
| `12345678` | `00000008` | `34567800` |
| `12345678` | `00000010` | `56780000` |
| `80000001` | `00000021` | `00000002` |
| `FFFFFFFF` | `0000001F` | `80000000` |

The second-to-last row shifts by `21` hex, 33, but only the low five bits count, so it shifts by 1.

Make the chip `SHL32`, then clear the bench.

### `SHR32`

Shifting right is the mirror image: each pin moves one place up the joiner, toward bit 0, and the top group is filled in. For `srl` and `srli` it is filled with 0s. For `sra` and `srai` it is filled with copies of the sign bit, so a negative number stays negative: -4 shifted right by 1 is -2. That is what the course's 64-bit `$sext_src1` does.

Each stage fills its top group: 1 bit for the shift by 1, 2 bits for the shift by 2, and so on up to 16. Every bit of the fill is the same, 1 only when `A` is negative and the shift is arithmetic, so the fill starts as that one bit and doubles: a joiner with the bit on both pins makes 2 bits, a joiner with those on both pins makes 4, and so on.

1. Place `32-BIT NUMBER DIAL`s named `A` and `B` and a `TOGGLE` named `ARITH` on the left, and a `32-BIT NUMBER SCREEN` named `OUT` on the right.
2. The fill: a `B31` on `A`, and an `AND` on its `B31` and `ARITH`. The `AND` is the 1-bit fill.
3. The wider fills: a `2-BIT SPLITTER`, flipped, with the `AND` on both pins, is the 2-bit fill. A `4-BIT SPLITTER`, flipped, at `PINS OF 2`, with the 2-bit fill on both pins, is the 4-bit fill. The same with an `8-BIT SPLITTER` at `PINS OF 4` and a `16-BIT SPLITTER` at `PINS OF 8` makes the 8- and 16-bit fills.
4. The same two splitters on `B` as in `SHL32`, for the amount to shift by.
5. The shift by 1: a `32-BIT SPLITTER` on `A` and a flipped one to join, both at `PINS OF 1`. Wire each of the splitter's pins but the first to the joiner pin one place above it: `Shift+W`, a box around the splitter's bottom 31 pins, a box around the joiner's top 31 pins, and `Enter`. Then the 1-bit fill on the joiner's bottom pin, bit 31. A `MUX2X32` with `A` on `I0`, the joiner on `I1`, and `B`'s bit 0 (`1`) on `S`.
6. The shifts by 2, 4, 8, and 16: the same, each on the last mux's `OUT`, with the splitter and the joiner at `PINS OF 2`, `4`, `8`, and `16`, the 2-, 4-, 8-, and 16-bit fills on the joiner's bottom pin, and `B`'s bits 1 to 4 (`2` to `16`) on their `S`. The last mux's `OUT` goes into `OUT`.

The fill comes from the sign of `A` as it comes in. Each stage keeps that sign in bit 31, so it is the same for all five.

| `A` | `B` | `ARITH` | `OUT` |
|---|---|---|---|
| `00000015` | `00000002` | 0 | `00000005` |
| `00000015` | `00000007` | 0 | `00000000` |
| `80000000` | `00000001` | 0 | `40000000` |
| `80000000` | `00000001` | 1 | `C0000000` |
| `80000000` | `0000001F` | 1 | `FFFFFFFF` |
| `FFFFFFFC` | `00000001` | 1 | `FFFFFFFE` |
| `12345678` | `00000004` | 1 | `01234567` |
| `87654321` | `00000010` | 0 | `00008765` |
| `87654321` | `00000010` | 1 | `FFFF8765` |
| `87654321` | `00000024` | 1 | `F8765432` |

`12345678` is positive, so `ARITH` makes no difference to it.

Make the chip `SHR32`, then clear the bench.

## `ALU`

The two operands go to eight parts each, so this chip uses tags for them instead of wires (see "Tags instead of wires" in [Adders](adders.md)).

1. Place `32-BIT NUMBER DIAL`s named `A`, `B`, and `IMM`, and `TOGGLE`s named `IS_R`, `F0`, `F1`, `F2`, and `I30`, in a column on the left. On the right, `32-BIT NUMBER SCREEN`s named `OUT` and `SUM`.
2. The operands: a `32-BIT TAG` named `OP1` on `A`. A `MUX2X32` with `IMM` on `I0`, `B` on `I1`, and `IS_R` on `S`, and its `OUT` to a `32-BIT TAG` named `OP2`.
3. An `ADD32` with `OP1` and `OP2` tags on `A` and `B`. Its `SUM` also goes into the `SUM` screen.
4. A `SUB32` with `OP1` and `OP2` tags on `A` and `B`, and nothing on `BI`. Its `BO` is `ltu`.
5. An `AND` on `IS_R` and `I30`, and a `MUX2X32` with the `ADD32`'s `SUM` on `I0`, the `SUB32`'s `DIF` on `I1`, and the `AND` on `S`. This is the result for `funct3` `000`.
6. A `SHL32` with `OP1` and `OP2` tags on `A` and `B`, and a `SHR32` with the same and `I30` on `ARITH`.
7. The comparisons, for `slt`, `slti`, `sltu`, and `sltiu` ("set if less than"): each sets `rd` to 1 if `OP1` is less than `OP2`, and to 0 if not, so the result is a single bit with 0s above it. `slt` and `slti` compare signed numbers, `sltu` and `sltiu` unsigned ones, and `F0` tells them apart. A `B31` on each of an `OP1` tag and an `OP2` tag, an `XOR` on the two, and an `XOR` on that and `ltu`, which is `lt`. A `MUX2` with `lt` on `I0`, `ltu` on `I1`, and `F0` on `S`. Then an `8-BIT SPLITTER`, flipped, with the `MUX2`'s `OUT` on bit 0 (`1`) and nothing on the rest, and a `32-BIT SPLITTER`, flipped and left at `PINS OF 8`, with that byte on its low byte and nothing on the rest.
8. An `XOR32`, an `OR32`, and an `AND32`, each with `OP1` and `OP2` tags on `A` and `B`.
9. A `MUX4X32` with the `000` result on `I0`, the `SHL32` on `I1`, and the joiner from step 7 on both `I2` and `I3`. `F0` on `S0`, `F1` on `S1`.
10. A second `MUX4X32` with the `XOR32` on `I0`, the `SHR32` on `I1`, the `OR32` on `I2`, and the `AND32` on `I3`. `F0` on `S0`, `F1` on `S1`.
11. A `MUX2X32` with the first `MUX4X32` on `I0`, the second on `I1`, and `F2` on `S`, into `OUT`.

Each row is one instruction from the test program, or close to one. `SUM` is `OP1` plus `OP2` whatever the instruction; the next chapters use it.

| `A` | `B` | `IMM` | `IS_R` | `F0` | `F1` | `F2` | `I30` | `OUT` | `SUM` | |
|---|---|---|---|---|---|---|---|---|---|---|
| `00000015` | `00000007` | `00000000` | 1 | 0 | 0 | 0 | 0 | `0000001C` | `0000001C` | `add` |
| `00000015` | `00000007` | `00000000` | 1 | 0 | 0 | 0 | 1 | `0000000E` | `0000001C` | `sub` |
| `00000015` | `00000007` | `FFFFFFFC` | 0 | 0 | 0 | 0 | 0 | `00000011` | `00000011` | `addi`, -4 |
| `00000015` | `00000007` | `00000400` | 0 | 0 | 0 | 0 | 1 | `00000415` | `00000415` | `addi`, 1024 |
| `00000007` | `00000007` | `00000000` | 1 | 1 | 0 | 0 | 0 | `00000380` | `0000000E` | `sll` |
| `00000015` | `00000000` | `00000006` | 0 | 1 | 0 | 0 | 0 | `00000540` | `0000001B` | `slli` |
| `FFFFFFFC` | `00000015` | `00000000` | 1 | 0 | 1 | 0 | 0 | `00000001` | `00000011` | `slt` |
| `FFFFFFFC` | `00000015` | `00000000` | 1 | 1 | 1 | 0 | 0 | `00000000` | `00000011` | `sltu` |
| `FFFFFFFC` | `00000000` | `00000001` | 0 | 0 | 1 | 0 | 0 | `00000001` | `FFFFFFFD` | `slti` |
| `00000007` | `00000000` | `00000015` | 0 | 1 | 1 | 0 | 0 | `00000001` | `0000001C` | `sltiu` |
| `00000015` | `00000007` | `00000000` | 1 | 0 | 0 | 1 | 0 | `00000012` | `0000001C` | `xor` |
| `00000015` | `00000007` | `00000000` | 1 | 1 | 0 | 1 | 0 | `00000000` | `0000001C` | `srl` |
| `FFFFFFFC` | `00000001` | `00000000` | 1 | 1 | 0 | 1 | 1 | `FFFFFFFE` | `FFFFFFFD` | `sra` |
| `FFFFFFFC` | `00000000` | `00000401` | 0 | 1 | 0 | 1 | 1 | `FFFFFFFE` | `000003FD` | `srai` |
| `00000015` | `00000007` | `00000000` | 1 | 0 | 1 | 1 | 0 | `00000017` | `0000001C` | `or` |
| `00000015` | `00000000` | `0000005C` | 0 | 1 | 1 | 1 | 0 | `00000014` | `00000071` | `andi` |

The `addi` with 1024 has `I30` set, as bit 10 of its immediate, and still adds. The `srai` has the same bit set in its `IMM`, `401`, and shifts by its low five bits, 1. `slt` and `sltu` disagree on -4 and 21: -4 is less than 21, but `FFFFFFFC` unsigned is not.

Make the chip `ALU`, then clear the bench.

## On the main board

The ALU's `OUT` is the result for every R-type and I-type instruction. Four other instructions write `rd`, and each gets its result from somewhere else:

| Instruction | Result | From |
|---|---|---|
| `lui` | the immediate | `IMM`: the U-type immediate already has its low 12 bits 0 |
| `auipc` | `PC` + the immediate | the branch adder in the `PC` loop |
| `jal`, `jalr` | `PC` + 4, the return address | the `PC` loop's own adder |

Both adders are already in the `PC` loop, so they get tags.

1. Delete the `ALU_ADD` and its tags.
2. In the `PC` loop, a `32-BIT TAG` named `PC_PLUS4` on the first `ADD32`'s `SUM`, and one named `BR_TGT_PC` on the branch adder's `SUM`. Their wires to the muxes stay.
3. An `ALU` with `SRC1_VALUE` and `SRC2_VALUE` tags on `A` and `B`, and `IMM`, `IS_R`, `F0`, `F1`, `F2`, and `I30` tags on its other inputs. Its `SUM` goes to a `32-BIT TAG` named `ALU_SUM`, for the next two chapters.
4. Three `MUX2X32`s in a row, each one's `OUT` on the next one's `I0`:
   - The ALU's `OUT` on `I0`, an `IMM` tag on `I1`, and an `IS_LUI` tag on `S`.
   - A `BR_TGT_PC` tag on `I1`, and an `IS_AUIPC` tag on `S`.
   - A `PC_PLUS4` tag on `I1`, and an `OR` of `IS_JAL` and `IS_JALR` tags on `S`.
5. The last mux's `OUT` goes to a `32-BIT TAG` named `RESULT`. The register file's `DATA IN` and the `RESULT` screen already have `RESULT` tags.

## Running the test program

Start the program over and step through it. Here is every instruction. `RESULT` is what goes into `rd`.

| `PC` | `SRC1_VALUE` | `SRC2_VALUE` | `RESULT` | |
|---|---|---|---|---|
| `00000000` | `00000000` | `00000000` | `00000015` | `addi x1, x0, 21` |
| `00000004` | `00000000` | `00000000` | `00000007` | `addi x2, x0, 7` |
| `00000008` | `00000000` | `00000000` | `FFFFFFFC` | `addi x3, x0, -4` |
| `0000000C` | `00000015` | `00000000` | `00000014` | `andi x5, x1, 92` |
| `00000010` | `00000014` | `00000000` | `00000001` | `xori x5, x5, 21` |
| `00000014` | `00000015` | `00000000` | `0000005D` | `ori x6, x1, 92` |
| `00000018` | `0000005D` | `00000000` | `00000001` | `xori x6, x6, 92` |
| `0000001C` | `00000015` | `00000000` | `0000001C` | `addi x7, x1, 7` |
| `00000020` | `0000001C` | `00000000` | `00000001` | `xori x7, x7, 29` |
| `00000024` | `00000015` | `00000001` | `00000540` | `slli x8, x1, 6` |
| `00000028` | `00000540` | `00000015` | `00000001` | `xori x8, x8, 1345` |
| `0000002C` | `00000015` | `00000007` | `00000005` | `srli x9, x1, 2` |
| `00000030` | `00000005` | `00000000` | `00000001` | `xori x9, x9, 4` |
| `00000034` | `00000015` | `00000007` | `00000005` | `and x10, x1, x2` |
| `00000038` | `00000005` | `00000000` | `00000001` | `xori x10, x10, 4` |
| `0000003C` | `00000015` | `00000007` | `00000017` | `or x11, x1, x2` |
| `00000040` | `00000017` | `00000000` | `00000001` | `xori x11, x11, 22` |
| `00000044` | `00000015` | `00000007` | `00000012` | `xor x12, x1, x2` |
| `00000048` | `00000012` | `00000000` | `00000001` | `xori x12, x12, 19` |
| `0000004C` | `00000015` | `00000007` | `0000001C` | `add x13, x1, x2` |
| `00000050` | `0000001C` | `00000000` | `00000001` | `xori x13, x13, 29` |
| `00000054` | `00000015` | `00000007` | `0000000E` | `sub x14, x1, x2` |
| `00000058` | `0000000E` | `00000000` | `00000001` | `xori x14, x14, 15` |
| `0000005C` | `00000007` | `00000007` | `00000380` | `sll x15, x2, x2` |
| `00000060` | `00000380` | `00000015` | `00000001` | `xori x15, x15, 897` |
| `00000064` | `00000015` | `00000007` | `00000000` | `srl x16, x1, x2` |
| `00000068` | `00000000` | `00000015` | `00000001` | `xori x16, x16, 1` |
| `0000006C` | `00000007` | `00000015` | `00000001` | `sltu x17, x2, x1` |
| `00000070` | `00000001` | `00000000` | `00000001` | `xori x17, x17, 0` |
| `00000074` | `00000007` | `00000000` | `00000001` | `sltiu x18, x2, 21` |
| `00000078` | `00000001` | `00000000` | `00000001` | `xori x18, x18, 0` |
| `0000007C` | `00000000` | `00000000` | `00000000` | `lui x19, 0` |
| `00000080` | `00000000` | `00000015` | `00000001` | `xori x19, x19, 1` |
| `00000084` | `FFFFFFFC` | `00000015` | `FFFFFFFE` | `srai x20, x3, 1` |
| `00000088` | `FFFFFFFE` | `00000000` | `00000001` | `xori x20, x20, -1` |
| `0000008C` | `FFFFFFFC` | `00000015` | `00000001` | `slt x21, x3, x1` |
| `00000090` | `00000001` | `00000000` | `00000001` | `xori x21, x21, 0` |
| `00000094` | `FFFFFFFC` | `00000015` | `00000001` | `slti x22, x3, 1` |
| `00000098` | `00000001` | `00000000` | `00000001` | `xori x22, x22, 0` |
| `0000009C` | `00000015` | `00000007` | `00000000` | `sra x23, x1, x2` |
| `000000A0` | `00000000` | `00000015` | `00000001` | `xori x23, x23, 1` |
| `000000A4` | `00000000` | `00000000` | `000040A4` | `auipc x4, 4` |
| `000000A8` | `000040A4` | `00000001` | `00000081` | `srli x24, x4, 7` |
| `000000AC` | `00000081` | `00000000` | `00000001` | `xori x24, x24, 128` |
| `000000B0` | `00000000` | `00000001` | `000000B4` | `jal x25, link1` |
| `000000B4` | `00000000` | `00000000` | `00000000` | `addi x25, x0, 0` |
| `000000B8` | `00000000` | `00000000` | `000000B8` | `link1: auipc x4, 0` |
| `000000BC` | `000000B8` | `00000000` | `000000B8` | `sub x25, x4, x25` |
| `000000C0` | `000000B8` | `00000000` | `000000B5` | `addi x25, x25, -3` |
| `000000C4` | `000000B8` | `00000001` | `000000C8` | `jalr x26, 20(x4)` |
| `000000C8` | `00000000` | `00000000` | `00000000` | `addi x26, x0, 0` |
| `000000CC` | `00000000` | `000000B8` | `FFFFFF48` | `sub x26, x26, x4` |
| `000000D0` | `FFFFFF48` | `00000001` | `FFFFFF39` | `addi x26, x26, -15` |
| `000000D4` | `00000007` | `00000015` | `00000000` | `sw x1, 1(x2)` |
| `000000D8` | `00000007` | `00000015` | `00000000` | `lw x27, 1(x2)` |
| `000000DC` | `00000000` | `00000001` | `00000014` | `xori x27, x27, 20` |
| `000000E0` | `00000000` | `00000015` | `00000001` | `addi x28, x0, 1` |
| `000000E4` | `00000000` | `00000015` | `00000001` | `addi x29, x0, 1` |
| `000000E8` | `00000000` | `00000015` | `00000001` | `addi x30, x0, 1` |
| `000000EC` | `00000000` | `00000001` | `000000F0` | `jal x1, func` |
| `000000F0` | `00000000` | `00000000` | `00000000` | `done: beq x0, x0, done` |
| `000000F0` | `00000000` | `00000000` | `00000000` | `done: beq x0, x0, done` |

Every check gives 1 except three:

- `x25` and `x26` are `000000B5` and `FFFFFF39`. The `jal` at `B0` and the `jalr` at `C4` don't jump yet, so the `addi` after each one runs and sets its register to 0.
- `x27` is `00000014`, because there is no memory yet and the `lw` reads nothing. (The `RESULT` of the `sw` and the `lw` is whatever `funct3` `010` makes of their operands; it isn't used.)

`x31` is still 0, too: the call at `EC` doesn't jump, so the `PC` goes straight on to `done` and never runs the function. The next chapter adds the jumps.
