# Multiplexers

A CPU makes choices all the time: add or subtract, take the next instruction or jump, write the result of the ALU or a value loaded from memory, etc. At the lowest level, a choice is implemented with a **multiplexer** (mux). This is a circuit with several data inputs and a select input that determines which input is sent to the output.

The "[Multiplexers](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#multiplexers)" course section represents choices with the ternary `? :` operator, `$out = $sel ? $in1 : $in0`. This chapter builds the same 1-bit functionality from the gate chips, then extends it to 8- and 32-bit inputs, then extends that to more than two inputs.

| Chip | Function | Built from |
|---|---|---|
| `MUX2` | `OUT` comes from `I1` when `S` is 1, from `I0` when `S` is 0 | `NOT`, `AOI22`, `NOT` |
| `MUX2X8` | the same, 8 bits wide | eight `MUX2`s |
| `MUX2X32` | the same, 32 bits wide | four `MUX2X8`s |
| `MUX4X32` | four 32-bit inputs and two select lines | three `MUX2X32`s |

`MUXaXb` has `a` inputs that are `b` bits wide.

## `MUX2`

![The course's two-way multiplexer: x1 and S into an AND, x2 and NOT S into a second AND, the two ORed into f](images/mux_gates.png)

The circuit is `OR(AND(I0, NOT(S)), AND(I1, S))`. As with the adder's carry, two `AND` pairs ORed is an `AOI22` followed by a `NOT`. `S` is part of each `AND` pair, one inverted and one not, so that only one can pass its input at a time.

This guide calls the inputs `I0` and `I1` after the value of `S` that picks them, which keeps the numbering straight when there are four.

```
                 +-------+
I0 ------------->| A     |
    +->[ NOT ]-->| B     |
I1 -|----------->| C     |
S  -+----------->| D     |
                 | AOI22 |-->[ NOT ]--> OUT
                 +-------+
```

1. Double-click the `BENCH` to work inside it.
2. Place toggles `I0`, `I1`, and `S` in a column on the left, and a `BIT LIGHT` named `OUT` on the right.
3. A `NOT` on `S`. Its output is `/S`.
4. An `AOI22`: `I0` on `A`, `/S` on `B`, `I1` on `C`, and `S` on `D`.
5. A `NOT` on the `AOI22`'s output, into `OUT`.

| I0 I1 S | OUT |
|---|---|
| 0 0 0 | 0 |
| 0 0 1 | 0 |
| 0 1 0 | 0 |
| 0 1 1 | 1 |
| 1 0 0 | 1 |
| 1 0 1 | 0 |
| 1 1 0 | 1 |
| 1 1 1 | 1 |

In the `CREATE COMPONENT` window:

```
000 0    001 1
010 0    011 1
100 0    101 0
110 1    111 1
```

Make the chip `MUX2`, then clear the bench.

## `MUX2X8`

1. Place two `8-BIT NUMBER DIAL`s named `I0` and `I1` and a `TOGGLE` named `S`, in a column on the left, and an `8-BIT NUMBER SCREEN` named `OUT` on the right.
2. An `8-BIT SPLITTER` on each of `I0` and `I1`, and one joining eight bits into `OUT`.
3. Eight `MUX2`s in a column, for bits 0 to 7. `MUX2` number n takes bit n of `I0` on its `I0`, bit n of `I1` on its `I1`, and `S` on its `S`. Its `OUT` goes to bit n of the `OUT` splitter.

| I0 | I1 | S | OUT |
|---|---|---|---|
| `3C` | `C3` | 0 | `3C` |
| `3C` | `C3` | 1 | `C3` |
| `A5` | `5A` | 0 | `A5` |
| `A5` | `5A` | 1 | `5A` |

`3C` and `C3` differ in every bit, and so do `A5` and `5A`, so these four rows catch a bit wired to the wrong input or to the wrong place.

Make the chip `MUX2X8`, then clear the bench.

## `MUX2X32`

1. Two `32-BIT NUMBER DIAL`s named `I0` and `I1` and a `TOGGLE` named `S` on the left, and a `32-BIT NUMBER SCREEN` named `OUT` on the right.
2. A `32-BIT SPLITTER` on each of `I0` and `I1`, into four bytes, the low byte at the top, and one joining four bytes into `OUT`.
3. Four `MUX2X8`s, one per byte, with `S` on every one.

| I0 | I1 | S | OUT |
|---|---|---|---|
| `01234567` | `FEDCBA98` | 0 | `01234567` |
| `01234567` | `FEDCBA98` | 1 | `FEDCBA98` |

The two values differ in every bit, and every byte of each is different from the others, so a byte in the wrong place shows too.

Make the chip `MUX2X32`, then clear the bench.

## Choosing among four

The calculator picks one of four results with a two-bit select, `$op[1:0]`. Two bits count 0 to 3, so a tree of `MUX2`s does it: the low bit `S0` picks within each pair (`I0` or `I1`, `I2` or `I3`), and the high bit `S1` picks between the two pairs.

| S1 S0 | OUT |
|---|---|
| 0 0 | `I0` |
| 0 1 | `I1` |
| 1 0 | `I2` |
| 1 1 | `I3` |

This is an **encoded** select. Some designs use a **one-hot** select instead, with one select bit per input, of which exactly one is 1; those are built differently.

### `MUX4X32`

1. Four `32-BIT NUMBER DIAL`s named `I0`, `I1`, `I2`, and `I3`, and two `TOGGLE`s named `S0` and `S1`, in a column on the left. A `32-BIT NUMBER SCREEN` named `OUT` on the right.
2. A `MUX2X32` with `I0`, `I1`, and `S0`. Its output is `I01`.
3. A second `MUX2X32` with `I2`, `I3`, and `S0`. Its output is `I23`.
4. A third `MUX2X32` with `I01` on its `I0`, `I23` on its `I1`, and `S1` on its `S`, into `OUT`.

Set the dials to `11111111`, `22222222`, `44444444`, and `88888888`, and check that each of the four settings of `S1` and `S0` shows the input in the table above.

Make the chip `MUX4X32`, then clear the bench.

