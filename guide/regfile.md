# The register file and the first ALU

The CPU now knows what each instruction is. This chapter makes it do the two kinds of work the sum program needs, `addi` and `add`: read the source registers, add, and write the result back. That is three of the course's labs: [Register File Read](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#register-file-read), [Arithmetic Logic Unit](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#arithmetic-logic-unit), and [Register File Write](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#register-file-write).

| Chip | Function | Built from |
|---|---|---|
| `ALU_ADD` | the course's first `$result`: `addi` and `add` | two `MUX2X32`s, an `ADD32`, and an `OR` |
| `WR_EN` | whether the instruction writes a register: it has an `rd`, and it isn't `x0` | `OR3`s, `OR`s, and an `AND` |

## The register file

![The course's block diagram with the register file read in dark blue](images/rv_rf.png)

The register file holds the 32 registers, `x0` to `x31`. Like the instruction memory, the course takes it from a library, `m4+rf`, and so does this guide: the game's `REGISTER FILE 32X32` part. Its pins down the left are marked `R`, `D`, `W`, `C`, `RA`, and `RB`, and hovering shows their full names: `WRITE REGISTER`, `DATA IN`, `WRITE`, `CLOCK`, `READ REGISTER 1`, and `READ REGISTER 2`. Its outputs, both marked `Q`, are `REGISTER 1` and `REGISTER 2`.

![The course's register file macro: a write port with enable, index, and data, and two read ports, each with enable and index in and data out](images/rf.png)

- **Two reads at once.** `REGISTER 1` shows the register numbered by `READ REGISTER 1` right away, with no clock, and the same for the second port. The course's macro has a read enable for each port; the game's part always reads, which does no harm.
- **One write per cycle.** On a rising edge of `CLOCK`, while `WRITE` is 1, the register numbered by `WRITE REGISTER` takes the value on `DATA IN`.
- **Register numbers are 8 bits.** That is why `FIELDS` gives `RD`, `RS1`, and `RS2` as bytes.

The course's register file starts with each register holding its own number, so its read lab shows something before anything is written. The game's starts with every register at 0, so the reads here show 0 until the write-back at the end of this chapter is in place.

On the main board:

1. A `REGISTER FILE 32X32` named `REG`. On its card, set `REG 0` to `LIKE THE REST`; the write-back below explains why.
2. `RS1` and `RS2` tags on its `READ REGISTER 1` and `READ REGISTER 2`, and a `CLK` tag on its `CLOCK`.
3. Its `REGISTER 1` goes to a `32-BIT TAG` named `SRC1_VALUE`, and its `REGISTER 2` to one named `SRC2_VALUE`. These are the course's `$src1_value` and `$src2_value`.
4. In the monitor area, `32-BIT NUMBER SCREEN`s named `SRC1_VALUE` and `SRC2_VALUE`, on those tags.

Leave `WRITE REGISTER`, `DATA IN`, and `WRITE` for the end of the chapter.

## `ALU_ADD`

![The course's block diagram with the ALU in dark blue](images/rv_alu.png)
(The course notes an error in its diagram: the immediate takes the place of `src2`, not `src1`.)

The ALU works like the calculator: it works out the results each instruction would give, and the decode picks which one. For now, only the sum program's two instructions:

```
$result[31:0] =
    $is_addi ? $src1_value + $imm :
    $is_add  ? $src1_value + $src2_value :
               32'b0;
```

Both are additions with `$src1_value` on one side, so one `ADD32` can do both: a mux picks its other input, `IMM` for `addi` and `$src2_value` for `add`. The chip calls the two values `A` and `B`, like the other two-operand chips. A second mux gives the course's default of 0 for every other instruction.

1. Double-click the `BENCH` to work inside it.
2. Place `32-BIT NUMBER DIAL`s named `A`, `B`, and `IMM`, and `TOGGLE`s named `IS_ADDI` and `IS_ADD`, in a column on the left. On the right, a `32-BIT NUMBER SCREEN` named `RESULT`.
3. A `MUX2X32` with `B` on `I0`, `IMM` on `I1`, and `IS_ADDI` on `S`.
4. An `ADD32` with `A` on `A` and the mux's `OUT` on `B`.
5. An `OR` on `IS_ADDI` and `IS_ADD`.
6. A second `MUX2X32` with nothing on `I0`, the `ADD32`'s `SUM` on `I1`, and the `OR` on `S`. Its `OUT` goes into `RESULT`.

| `A` | `B` | `IMM` | `IS_ADDI` | `IS_ADD` | `RESULT` |
|---|---|---|---|---|---|
| `00000005` | `00000007` | `00000010` | 1 | 0 | `00000015` |
| `00000005` | `00000007` | `00000010` | 0 | 1 | `0000000C` |
| `00000005` | `00000007` | `00000010` | 0 | 0 | `00000000` |
| `0000002D` | `00000000` | `FFFFFFD4` | 1 | 0 | `00000001` |
| `FFFFFFFF` | `00000001` | `00000000` | 0 | 1 | `00000000` |
| `12345678` | `11111111` | `FFFFFFFF` | 1 | 0 | `12345677` |

The fourth row is the program's last `addi`: 45 plus -44 is 1. In the last two, the sum overflows 32 bits and wraps around, which is how adding a negative number works.

Make the chip `ALU_ADD`, then clear the bench.

On the main board, an `ALU_ADD` with `SRC1_VALUE` and `SRC2_VALUE` tags on `A` and `B`, and `IMM`, `IS_ADDI`, and `IS_ADD` tags on its other inputs. Its `RESULT` goes to a `32-BIT TAG` named `RESULT`, and a `32-BIT NUMBER SCREEN` named `RESULT` in the monitor area shows it.

## `WR_EN`

The result goes back into the register file, into register `rd`, but only for instructions that have an `rd`. The course's `$rd_valid` is 1 for the R, I, U, and J types; S-type stores and B-type branches have no `rd`.

One more rule: **`x0` is always 0**. RISC-V programs rely on it, as `addi x14, x0, 0` does to set a register to 0. The course keeps it 0 by never writing to it, so the write enable is also 0 when `rd` is 0. (The game's register file can do this automatically, but an earlier step disabled that feature intentionally.)

```
$rd_valid = $is_r_instr || $is_i_instr || $is_u_instr || $is_j_instr;
$rf_wr_en = $rd_valid && $rd != 5'b0;
```

1. Place an `8-BIT NUMBER DIAL` named `RD` and `TOGGLE`s named `IS_R`, `IS_I`, `IS_U`, and `IS_J` in a column on the left, and a `BIT LIGHT` named `RF_WR_EN` on the right.
2. An `OR3` on `IS_R`, `IS_I`, and `IS_U`, and an `OR` on that and `IS_J`. This is `RD_VALID`.
3. An `8-BIT SPLITTER` on `RD`. An `OR3` on its bits 0 to 2 (`1` to `4`), an `OR` on bits 3 and 4 (`8` and `16`), and an `OR` on those two. This is 1 when `RD` isn't 0.
4. An `AND` on the two, into `RF_WR_EN`.

| `RD` | Toggle on | `RF_WR_EN` |
|---|---|---|
| `00` | `IS_I` | 0 |
| `00` | `IS_R` | 0 |
| `01` | `IS_J` | 1 |
| `0E` | `IS_I` | 1 |
| `10` | `IS_R` | 1 |
| `19` | none | 0 |
| `1F` | `IS_U` | 1 |

Make the chip `WR_EN`, then clear the bench.

On the main board:

1. A `WR_EN` with `RD`, `IS_R`, `IS_I`, `IS_U`, and `IS_J` tags on its inputs. Its output goes to a `TAG` named `RF_WR_EN`.
2. On the register file: an `RD` tag on `WRITE REGISTER`, a `RESULT` tag on `DATA IN`, and an `RF_WR_EN` tag on `WRITE`.
3. In the monitor area, a `BIT LIGHT` named `RF_WR_EN` on an `RF_WR_EN` tag.

## Running the program so far

Start the program over and step through it. Each row is one instruction: `SRC1_VALUE` and `SRC2_VALUE` show what it reads, and `RESULT` what it writes, at the next rising edge, into register `rd`.

| `PC` | `SRC1_VALUE` | `SRC2_VALUE` | `RESULT` | |
|---|---|---|---|---|
| `00000000` | `00000000` | `00000000` | `00000000` | `addi x14, x0, 0` |
| `00000004` | `00000000` | `00000000` | `0000000A` | `addi x12, x0, 10` |
| `00000008` | `00000000` | `00000000` | `00000001` | `addi x13, x0, 1` |
| `0000000C` | `00000001` | `00000000` | `00000001` | `add x14, x13, x14` |
| `00000010` | `00000001` | `00000000` | `00000002` | `addi x13, x13, 1` |
| `00000014` | `00000002` | `0000000A` | `00000000` | `blt x13, x12, loop` |
| `00000018` | `00000001` | `00000000` | `FFFFFFD5` | `addi x30, x14, -44` |
| `0000001C` | `00000000` | `00000000` | `00000000` | `bge x0, x0, done` |
| `00000020` | `00000000` | `00000000` | `00000000` | |

The values read are the ones written by the instructions before: `add` reads `x13` as 1, and the `blt` reads `x13` as 2 and `x12` as 10. The branch doesn't branch yet, so the loop runs only once, `x14` ends at 1 instead of 45, and `x30` gets 1 - 44 = -43, `FFFFFFD5`. A `SRC2_VALUE` for an `addi` is whatever register its immediate bits happen to name, and nothing uses it.

### Testing `x0`

The program never writes to `x0`, so the course adds an instruction that tries. In the `ROM`'s `ASM` tab, add a line after the `blt`, and write the program again with `Ctrl+Enter`:

```
        addi x0, x0, 5        # try to write 5 into x0
```

Start over and step through it again. At `PC` `00000018`, the new instruction's `RESULT` is `00000005`, but `RF_WR_EN` is 0, so nothing is written. The `bge x0, x0, done` is now at `00000020`, and it reads `x0` twice: `SRC1_VALUE` and `SRC2_VALUE` both still show `00000000`.

Delete the line and write the program again, so the addresses in the next chapter match.
