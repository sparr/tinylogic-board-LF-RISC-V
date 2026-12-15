# The calculator

The course's [Calculator](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-calculator) lab puts the pieces so far together: two 32-bit values, four operations on them, and a mux that picks which result to show. This chapter builds it, with one change: the course's calculator multiplies and divides where this one does `AND` and `XOR` instead.

![The course's calculator: $val1 and $val2 into +, -, *, and / blocks, whose results $sum, $diff, $prod, and $quot go into a four-way mux selected by $op](images/Calculator_Lab_image.png)

| Chip | Function | Built from |
|---|---|---|
| `AND8`, `AND32` | `AND` of each pair of bits | eight `AND`s; four `AND8`s |
| `OR8`, `OR32` | `OR` of each pair of bits | eight `OR`s; four `OR8`s |
| `XOR8`, `XOR32` | `XOR` of each pair of bits | eight `XOR`s; four `XOR8`s |
| `CALC` | the calculator | an `ADD32`, a `SUB32`, an `AND32`, an `XOR32`, and a `MUX4X32` |

## Why not multiply and divide

A 32-bit multiplier built from gates takes about a thousand full adders, and a divider more. The CPU in this guide never uses either; the RISC-V instructions it runs are the base set, which has no multiply or divide. Building the [RISC-V "M" extension](https://docs.riscv.org/reference/isa/v20260120/unpriv/m-st-ext.html) is a good next step once you finish this guide. For now, the calculator will use the bitwise operations built for this CPU.

| `OP` | Course | This guide |
|---|---|---|
| 0 | `$sum = $val1 + $val2` | the same, from an `ADD32` |
| 1 | `$diff = $val1 - $val2` | the same, from a `SUB32` |
| 2 | `$prod = $val1 * $val2` | `AND`, from an `AND32` |
| 3 | `$quot = $val1 / $val2` | `XOR`, from an `XOR32` |

## Bitwise operations

`AND`, `OR`, and `XOR` on two numbers work bit by bit: bit n of the result comes from bit n of each input, with no carries between bits. A 32-bit bitwise `AND` is 32 `AND` gates side by side. They are built like `NOT8` and `NOT32` in the adders chapter, with a second input.

The calculator only needs `AND32` and `XOR32`. The CPU will also need `OR32`, and the bench is set up for it in between, so this chapter makes all three.

### `AND8`, `OR8`, and `XOR8`

1. Double-click the `BENCH` to work inside it.
2. Place two `8-BIT NUMBER DIAL`s named `A` and `B` in a column on the left, and an `8-BIT NUMBER SCREEN` named `OUT` on the right.
3. An `8-BIT SPLITTER` on each of `A` and `B`, and one joining eight bits into `OUT`.
4. Eight `AND`s in a column, for bits 0 to 7. `AND` number n takes bit n of `A` and bit n of `B`, and its output goes to bit n of `OUT`.
5. Check the table, and make the chip `AND8`.
6. Replace each `AND` with an `OR`, wired the same way. Make the chip `OR8`.
7. Replace each `OR` with an `XOR`. Make the chip `XOR8`.

| A | B | `AND8` | `OR8` | `XOR8` |
|---|---|---|---|---|
| `0F` | `3C` | `0C` | `3F` | `33` |
| `55` | `0F` | `05` | `5F` | `5A` |

`0F` and `3C` put all four input combinations in the byte (bits 7 and 6 are `00`, 5 and 4 are `01`, 3 and 2 are `11`, and 1 and 0 are `10`), so a gate of the wrong kind or a crossed wire changes the result.

Clear the bench.

### `AND32`, `OR32`, and `XOR32`

1. Two `32-BIT NUMBER DIAL`s named `A` and `B` on the left, and a `32-BIT NUMBER SCREEN` named `OUT` on the right.
2. A `32-BIT SPLITTER` on each of `A` and `B`, into four bytes, and one joining four bytes into `OUT`.
3. Four `AND8`s, one per byte. Make the chip `AND32`.
4. Replace the `AND8`s with `OR8`s. Make the chip `OR32`.
5. Replace the `OR8`s with `XOR8`s. Make the chip `XOR32`.

| A | B | `AND32` | `OR32` | `XOR32` |
|---|---|---|---|---|
| `12345678` | `0F0F0F0F` | `02040608` | `1F3F5F7F` | `1D3B5977` |

Clear the bench.

## `CALC`

1. Place two `32-BIT NUMBER DIAL`s named `A` and `B` (the course's `$val1` and `$val2`) and a `4-BIT NUMBER DIAL` named `OP` (then change it to 2-bit on its card), in a column on the left, and a `32-BIT NUMBER SCREEN` named `OUT` on the right.
2. An `ADD32` with `A` and `B` on its `A` and `B`. Its `SUM` is the course's `$sum`. Leave its `CI` and `CO` unwired: an input with nothing on it is 0.
3. A `SUB32` with `A` and `B` on its `A` and `B`. Its `DIF` is `$diff`. Leave its `BI` and `BO` unwired.
4. An `AND32` and an `XOR32`, each with `A` and `B`.
5. A `4-BIT SPLITTER` on `OP`, changed to 2 `WIRES` on its card. Its top output is bit 0 (`S0`), the next is bit 1 (`S1`).
6. A `MUX4X32`: `$sum` on `I0`, `$diff` on `I1`, the `AND32`'s output on `I2`, the `XOR32`'s on `I3`, `S0` and `S1` from the splitter. Its `OUT` into `OUT`.

The course's [Calculator Stimulus](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-calculator-stimulus) lab picks small random values so the results are easy to check by eye. Do the same: set `A` and `B` to small numbers (the `FF..` values are small *negative* numbers), then turn `OP` from 0 to 3.

| A | B | `OP` 0 | `OP` 1 | `OP` 2 | `OP` 3 |
|---|---|---|---|---|---|
| `0000001B` | `00000006` | `00000021` | `00000015` | `00000002` | `0000001D` |
| `00000007` | `00000019` | `00000020` | `FFFFFFEE` | `00000001` | `0000001E` |
| `FFFFFFEE` | `0000001D` | `0000000B` | `FFFFFFD1` | `0000000C` | `FFFFFFF3` |
| `FFFFFFE9` | `FFFFFFF4` | `FFFFFFDD` | `FFFFFFF5` | `FFFFFFE0` | `0000001D` |

In signed decimal, the rows are 27 and 6, 7 and 25, -18 and 29, and -23 and -12. A negative number goes into a dial in its two's complement form, e.g. -18 is `FFFFFFEE`. The second row subtracts a bigger number from a smaller one, and the result wraps around to `FFFFFFEE`, which is -18. The last two rows add and subtract negative numbers with the same adder and subtractor: -18 + 29 is 11, -18 - 29 is -47 (`FFFFFFD1`), -23 + -12 is -35 (`FFFFFFDD`), and -23 - -12 is -11 (`FFFFFFF5`). The course points out the same "underflow" in its [Calculator Stimulus](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-calculator-stimulus) lab.

A number screen or dial can show signed values: set `SHOWS` to `+/-` on its card, and `FFFFFFEE` shows as -18. It shows them in decimal only, so this guide sticks to hex.

The course's [Visual Debug](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-visual-debug) lab adds a picture of a calculator so you can see the values. On the bench, you can put a `32-BIT NUMBER SCREEN` on each of the four results while you test, to see them all at once. Delete them before making the chip, or they become outputs of it.

Make the chip `CALC`.

Clear the bench.
