# Branches

The last piece the sum program needs is its loop: `blt x13, x12, loop` has to go back to `loop` while `x13` is less than 10, and `bge x0, x0, done` has to stay where it is. This chapter is the course's [Branch Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#branch-logic): deciding whether a branch is taken, working out where it goes, and sending the `PC` there. At the end, the CPU adds 1 to 9.

![The course's block diagram with the branch logic highlighted](images/rv_br.png)

| Chip | Function | Built from |
|---|---|---|
| `ZERO8` | 1 when an 8-bit number is 0 | two `OR3`s, an `OR`, and a `NOR3` |
| `ZERO32` | 1 when a 32-bit number is 0 | four `ZERO8`s, two `NAND`s, and a `NOR` |
| `B31` | the sign bit, bit 31 of a 32-bit number | a splitter |
| `TAKEN_BR` | the course's `$taken_br`: 1 when the instruction is a branch whose condition is true | a `SUB32`, a `ZERO32`, two `B31`s, `XOR`s, `NOT`s, three `AOI22`s, and a `NAND3` |

## The conditions

A conditional branch compares its two source registers, `x1` and `x2` in the course's table:

| Instruction | Meaning | Condition |
|---|---|---|
| `beq` | branch if equal | `x1 == x2` |
| `bne` | branch if not equal | `x1 != x2` |
| `blt` | branch if less than | `(x1 < x2) ^ (x1[31] != x2[31])` |
| `bge` | branch if greater than or equal | `(x1 >= x2) ^ (x1[31] != x2[31])` |
| `bltu` | branch if less than, unsigned | `x1 < x2` |
| `bgeu` | branch if greater than or equal, unsigned | `x1 >= x2` |

All six come from subtracting: `SUB32`'s `DIF` is `x1 - x2`, which is 0 when they are equal, and its borrow `BO` is 1 when `x1` is less than `x2`, counting both as unsigned, from 0 to `FFFFFFFF`. That is `bltu`, and `bgeu` is the opposite.

`blt` and `bge` count in two's complement, where bit 31 is the sign: `FFFFFFFF` is -1, less than 1, though unsigned it is the largest number there is. When both numbers have the same sign, the unsigned answer is also the signed one. When their signs differ, the negative one is the smaller, and the unsigned answer is exactly backwards. So the course flips the unsigned answer when bit 31 differs, with an `XOR`.

### `ZERO8`

1 when no bit is 1: a `NOR3` of three `OR`s that cover the eight bits.

1. Double-click the `BENCH` to work inside it.
2. Place an `8-BIT NUMBER DIAL` named `A` on the left, and a `BIT LIGHT` named `Z` on the right.
3. An `8-BIT SPLITTER` on `A`.
4. An `OR3` on bits 0 to 2 (`1` to `4`), an `OR3` on bits 3 to 5 (`8` to `32`), and an `OR` on bits 6 and 7 (`64` and `128`).
5. A `NOR3` on the three, into `Z`.

| `A` | `Z` |
|---|---|
| `00` | 1 |
| `01` | 0 |
| `80` | 0 |
| `10` | 0 |
| `FF` | 0 |

Make the chip `ZERO8`, then clear the bench.

### `ZERO32`

1 when all four bytes are 0. The `AND` of four is a `NOR` of two `NAND`s: each `NAND` is 0 when both its bytes are 0, and the `NOR` is 1 when both `NAND`s are 0.

1. Place a `32-BIT NUMBER DIAL` named `A` on the left, and a `BIT LIGHT` named `Z` on the right.
2. A `32-BIT SPLITTER` on `A`, at `PINS OF 8`, giving four bytes.
3. Four `ZERO8`s, one per byte.
4. A `NAND` on the first two `ZERO8`s' `Z`s, a `NAND` on the last two, and a `NOR` on the two `NAND`s, into `Z`.

| `A` | `Z` |
|---|---|
| `00000000` | 1 |
| `00000001` | 0 |
| `80000000` | 0 |
| `00010000` | 0 |
| `FFFFFFFF` | 0 |

Make the chip `ZERO32`, then clear the bench.

### `B31`

The sign bit of a 32-bit number, as its own chip. `blt` and `bge` need it now, and the course's Chapter 5 needs it again: `slt` and `slti` compare signs the same way, and `sra` copies the sign bit into the bits it shifts in.

1. Place a `32-BIT NUMBER DIAL` named `IN` on the left, and a `BIT LIGHT` named `B31` on the right.
2. A `32-BIT SPLITTER` on `IN`, set to `PINS OF 1`.
3. Its bit 31 into `B31`. Leave the other pins unwired.

| `IN` | `B31` |
|---|---|
| `00000000` | 0 |
| `7FFFFFFF` | 0 |
| `80000000` | 1 |
| `FFFFFFFF` | 1 |
| `FFFFFFD4` | 1 |

Make the chip `B31`, then clear the bench.

### `TAKEN_BR`

![The course's branch-taken logic: each branch instruction's condition, selected by the decode](images/taken_br.png)

The course picks the condition with a chain of `? :`, as it did for the ALU, with 0 for anything that isn't a branch. Only one `IS_` signal is 1 at a time, so the chain is the same as an `OR` of six `AND`s: `AND(IS_BEQ, eq)`, `AND(IS_BNE, NOT(eq))`, and so on. The branches come in opposite pairs, and an `AOI22` does one pair: it is 0 when either of its `AND`s is 1. A `NAND3` of the three `AOI22`s is then 1 when any pair's condition is true.

1. Place `32-BIT NUMBER DIAL`s named `SRC1_VALUE` and `SRC2_VALUE`, and `TOGGLE`s named `IS_BEQ`, `IS_BNE`, `IS_BLT`, `IS_BGE`, `IS_BLTU`, and `IS_BGEU`, in a column on the left. On the right, a `BIT LIGHT` named `TAKEN_BR`.
2. A `SUB32` with `SRC1_VALUE` on `A`, `SRC2_VALUE` on `B`, and nothing on `BI`. Its `BO` is `ltu`.
3. A `ZERO32` on the `SUB32`'s `DIF`. Its `Z` is `eq`.
4. A `B31` on each of `SRC1_VALUE` and `SRC2_VALUE`. An `XOR` on the two `B31`s is 1 when the signs differ, and an `XOR` on that and `ltu` is `lt`.
5. Three `NOT`s, on `eq`, `lt`, and `ltu`.
6. Three `AOI22`s:
   - `IS_BEQ` and `eq` on `A` and `B`, `IS_BNE` and `NOT(eq)` on `C` and `D`.
   - `IS_BLT` and `lt` on `A` and `B`, `IS_BGE` and `NOT(lt)` on `C` and `D`.
   - `IS_BLTU` and `ltu` on `A` and `B`, `IS_BGEU` and `NOT(ltu)` on `C` and `D`.
7. A `NAND3` on the three `AOI22`s, into `TAKEN_BR`.

Test each pair of values with each branch toggle on in turn. Each column is `TAKEN_BR` with that one toggle on; with none on, it is always 0.

| `SRC1_VALUE` | `SRC2_VALUE` | `BEQ` | `BNE` | `BLT` | `BGE` | `BLTU` | `BGEU` |
|---|---|---|---|---|---|---|---|
| `00000005` | `00000005` | 1 | 0 | 0 | 1 | 0 | 1 |
| `00000002` | `0000000A` | 0 | 1 | 1 | 0 | 1 | 0 |
| `0000000A` | `00000002` | 0 | 1 | 0 | 1 | 0 | 1 |
| `FFFFFFFF` | `00000001` | 0 | 1 | 1 | 0 | 0 | 1 |
| `00000001` | `FFFFFFFF` | 0 | 1 | 0 | 1 | 1 | 0 |
| `80000000` | `7FFFFFFF` | 0 | 1 | 1 | 0 | 0 | 1 |

The last three rows are where signed and unsigned disagree: -1 is less than 1, and `80000000`, the most negative number, is less than `7FFFFFFF`, the most positive.

Make the chip `TAKEN_BR`, then clear the bench.

## Where the branch goes

![The course's branch logic in detail: $taken_br from the conditions, $br_tgt_pc from $pc + $imm, and a mux in front of $next_pc](images/branch_logic.png)

A branch's immediate is an offset from the branch itself, in bytes: `blt`'s `FFFFFFF8` is -8, two instructions back. The course adds it to the `PC`, and picks the result instead of `PC` + 4 when the branch is taken:

```
$br_tgt_pc[31:0] = $pc + $imm;
$next_pc[31:0] = $reset ? 32'b0 :
                 $taken_br ? $br_tgt_pc :
                 $pc + 32'd4;
```

On the main board:

1. A `TAKEN_BR` with `SRC1_VALUE`, `SRC2_VALUE`, and the six branch `IS_` tags on its inputs. Its output goes to a `TAG` named `TAKEN_BR`.
2. In the `PC` loop from [PC and fetch](fetch.md), delete the wire from the `ADD32`'s `SUM` to the reset `MUX2X32`'s `I0`. In the gap, place a `MUX2X32` with that `SUM` on `I0` and a `TAKEN_BR` tag on `S`. Its `OUT` goes to the reset mux's `I0`, so reset still wins over everything.
3. Below the new mux, a second `ADD32`, the course's `$br_tgt_pc`: a `PC` tag on its `A`, an `IMM` tag on its `B`, and its `SUM` into the new mux's `I1`.
4. In the monitor area, a `BIT LIGHT` named `TAKEN_BR` on a `TAKEN_BR` tag.

## Adding 1 to 9

Start the program over and step through it. Now the `blt` is taken, and the loop goes around until `x13` reaches 10:

| `PC` | `SRC1_VALUE` | `SRC2_VALUE` | `RESULT` | `TAKEN_BR` | |
|---|---|---|---|---|---|
| `00000000` | `00000000` | `00000000` | `00000000` | 0 | `addi x14, x0, 0` |
| `00000004` | `00000000` | `00000000` | `0000000A` | 0 | `addi x12, x0, 10` |
| `00000008` | `00000000` | `00000000` | `00000001` | 0 | `addi x13, x0, 1` |
| `0000000C` | `00000001` | `00000000` | `00000001` | 0 | `add x14, x13, x14` |
| `00000010` | `00000001` | `00000000` | `00000002` | 0 | `addi x13, x13, 1` |
| `00000014` | `00000002` | `0000000A` | `00000000` | 1 | `blt x13, x12, loop` |
| `0000000C` | `00000002` | `00000001` | `00000003` | 0 | `add x14, x13, x14` |
| `00000010` | `00000002` | `00000000` | `00000003` | 0 | `addi x13, x13, 1` |
| `00000014` | `00000003` | `0000000A` | `00000000` | 1 | `blt x13, x12, loop` |
| `0000000C` | `00000003` | `00000003` | `00000006` | 0 | `add x14, x13, x14` |

Each time around, `add` shows the next sum: 1, 3, 6, 10, 15, 21, 28, 36, and 45, which is `2D`.

You can `EDIT REGISTERS` from the register file card to see the register contents while the program is running.

The end of the loop:

| `PC` | `SRC1_VALUE` | `SRC2_VALUE` | `RESULT` | `TAKEN_BR` | |
|---|---|---|---|---|---|
| `0000000C` | `00000009` | `00000024` | `0000002D` | 0 | `add x14, x13, x14` |
| `00000010` | `00000009` | `00000000` | `0000000A` | 0 | `addi x13, x13, 1` |
| `00000014` | `0000000A` | `0000000A` | `00000000` | 0 | `blt x13, x12, loop` |
| `00000018` | `0000002D` | `00000000` | `00000001` | 0 | `addi x30, x14, -44` |
| `0000001C` | `00000000` | `00000000` | `00000000` | 1 | `bge x0, x0, done` |
| `0000001C` | `00000000` | `00000000` | `00000000` | 1 | `bge x0, x0, done` |

10 is not less than 10, so the `blt` falls through. The `addi` reads the sum, 45, and writes 45 - 44 = 1 into `x30`: the course's sign that the program worked. Then `bge x0, x0, done` compares `x0` with itself, which is always greater than or equal, so it branches to itself forever. That is 31 instructions from the start to `done`.

The course's check, `m4+tb`, passes when the `PC` stops changing and `x30` is 1, which is what the last rows show.

Now start it over once more, and run the clock at 10 Hz instead of stepping it. The `PC` reaches `0000001C` in a few seconds and stays there. Click the clock: its card should say `PATH FAST`.

That finishes the course's Chapter 4: a CPU, built from transistors up, that runs a RISC-V program from the game's own assembler.
