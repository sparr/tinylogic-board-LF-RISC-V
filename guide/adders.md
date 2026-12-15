# Adders

Two of the course's labs, [Logic Gates](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-logic-gates) (the full adder) and [Arithmetic operators](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-arithmetic-operators), add numbers together. In TL-Verilog that means just typing `+`, e.g. `$sum[31:0] = $val1 + $val2`, and the tool builds the circuit for you. In Tiny Logic you build the circuit. You'll start with a circuit that adds two single bits, then one that adds three, then eight of those to add two 8-bit numbers, then four of those for 32 bits. Subtraction comes at the end, using the same chip with modified inputs.

| Chip | Function | Built from |
|---|---|---|
| `ADDHALF` | adds `A` and `B`; gives `SUM` and carry `CO` | an `XOR` and an `AND` |
| `ADD1` | adds a carry `CI`, `A`, and `B`; gives `SUM` and `CO` | two `ADDHALF`s and an `OR` |
| `ADD8` | adds two 8-bit numbers and `CI` | eight `ADD1`s |
| `ADD32` | adds two 32-bit numbers and `CI` | four `ADD8`s |
| `NOT8` | inverts all 8 bits of a number | eight `NOT`s |
| `NOT32` | inverts all 32 bits of a number | four `NOT8`s |
| `SUB32` | `A` minus `B` minus a borrow `BI`; gives `DIF` and a borrow `BO` | an `ADD32`, a `NOT32`, and two `NOT`s |

## Binary numbers

A wire holds one bit, 0 or 1. A group of wires holds a number: with 8 wires, the bits are worth 1, 2, 4, 8, 16, 32, 64, and 128, and the number is the sum of the values of the 1 bits. The course's "[Arithmetic Logic: Concept](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#arithmetic-logic-concept)" section has a table of decimal, binary, and hexadecimal if this is new to you.

Bit 0 is the 1s bit, the least significant. As the gates chapter said, the game puts it at the top of a column of pins, or at the right of a row.

## `ADDHALF`

Adding two binary numbers works like adding decimal numbers on paper: column by column from the right, carrying into the next column when a column overflows.

Adding two binary bits can be 0+0=0, 1+0=1, 0+1=1, all of which fit in that same column. It can also be 1+1=2, but 2 doesn't fit (in the same way that 8+9=17 doesn't fit in a single column during decimal addition), so the "sum" for that column is 0 (like 5+5=10 puts a 0 in its column) and the "carry" to the next column is 1.

`A+B` produces `SUM` (the ones bit of the sum) and `CO` (the twos bit of the sum):

| A B | decimal sum | SUM CO |
|---|---|---|
| 0 0 | 0 | 0 0 |
| 0 1 | 1 | 1 0 |
| 1 0 | 1 | 1 0 |
| 1 1 | 2 | 0 1 |

If you look for patterns in the truth table, you can determine that `SUM` is `XOR(A, B)` and `CO` is `AND(A, B)`, which is how we will build this **half adder**:

```
         +-----+
A --+--->| A   |
    |    | XOR |----> SUM
B --|-+->| B   |
    | |  +-----+
    | |  +-----+
    +-|->| A   |
      |  | AND |----> CO
      +->| B   |
         +-----+
```

1. Double-click the `BENCH` to work inside it.
2. Place toggles `A` and `B` in a column on the left, and two `BIT LIGHT`s on the right named `SUM` and `CO`.
3. An `XOR` with `A` and `B` on its inputs, into `SUM`.
4. An `AND` with `A` and `B` on its inputs, into `CO`.

The `CREATE COMPONENT` truth table, with the bottom input first, and the outputs in pin order (`SUM` then `CO`):

```
00 00    01 10
10 10    11 01
```

Make the chip `ADDHALF`, then clear the bench.

## `ADD1`

"Why 'half adder'?", you might ask. If you want to add two 8-bit numbers, that's not eight additions of two 1-bit numbers, it's eight additions of *three* 1-bit numbers, because each one needs to include the carry from the previous one.

Adding three bits gives a sum of 0 to 3 in decimal, or 0 to 11 in binary, which still fits in the same column plus a carry value. `CI+A+B` outputs `SUM` and `CO` the same way `A+B` did:

| CI A B | decimal sum | SUM CO |
|---|---|---|
| 0 0 0 | 0 | 0 0 |
| 0 0 1 | 1 | 1 0 |
| 0 1 0 | 1 | 1 0 |
| 0 1 1 | 2 | 0 1 |
| 1 0 0 | 1 | 1 0 |
| 1 0 1 | 2 | 0 1 |
| 1 1 0 | 2 | 0 1 |
| 1 1 1 | 3 | 1 1 |

The patterns here are harder to spot, although turning this truth table into an efficient gate circuit is a good challenge that's explained later.

An easier way is to break down the problem from an arithmetic perspective. Group the bits into `(A+B)+CI` and you have two two-input additions which can each be done with a half adder. The second `SUM` gives you the sum of the three-bit addition, and if either half adder carried then the whole operation carries. So, why "half"? Because two of them make one full adder.

The course draws exactly that, with the parts of the two half adders intermingled, and an `OR` combining the two carry outputs:

![The course's full adder: $in1 and $in2 into an XOR giving $xor; $xor and $carry_in into a second XOR giving $out; $xor AND $carry_in, and $in1 AND $in2, ORed into $carry_out](images/tlv_full_adder.png)

The course names its signals `$in1`, `$in2`, `$carry_in`, `$out`, and `$carry_out`. This guide's pins are `CI`, `A`, `B`, `SUM`, and `CO`, with the carry on top so that the wires don't cross. The course also gives names to some internal wires, which aren't represented in Tiny Logic unless you use tags, but are included in the diagram below for reference.

```
                             +---------+
CI ------------------------->| A   SUM |-----------------------> SUM
        +---------+          | ADDHALF |           +------+
A  ---->| A   SUM |-- xor -->| B    CO |-- and1 -->| A    |
        | ADDHALF |          +---------+           |  OR  |----> CO
B  ---->| B    CO |-- and2 ----------------------->| B    |
        +---------+                                +------+
```

1. Place toggles `CI`, `A`, and `B` in a column on the left, and two `BIT LIGHT`s on the right named `SUM` and `CO`.
2. An `ADDHALF` with `A` and `B` on its inputs. Its `SUM` is the course's `xor`, and its `CO` is the course's `and2`.
3. A second `ADDHALF` with `CI` on its `A` and `xor` on its `B`. Addition does not care which input is which, and this order keeps every wire straight. Its `SUM` is the `SUM` output, and its `CO` is the course's `and1`.
4. An `OR` from `and1` and `and2` to output `CO`.

Try all eight input combinations against the full table above.

In the `CREATE COMPONENT` window:

```
000 00    001 10
010 10    011 01
100 10    101 01
110 01    111 11
```

Make the chip `ADD1`, then clear the bench.

### Cheaper full adders

Building `ADD1` from two `ADDHALF`s is for simplicity and educational purposes. It's not the most efficient option, but the game's abstraction of logic to truth tables makes that moot. A real chip will have dozens to thousands of these adders, so chip designers make them as small as they can. Counting the transistors inside the gate chips:

| Full adder design | Parts | Transistors |
|---|---|---|
| `ADD1`: two half adders and an `OR` | 2 `XOR`, 2 `AND`, `OR` | 38 |
| The same with inverted carries | 2 `XOR`, 3 `NAND` | 32 |
| A compound gate for the carry | 2 `XOR`, `AOI22`, `NOT` | 30 |
| A custom transistor circuit | the "mirror adder" | 28 |

- **Inverted carries save 6.** Instead of the half adders outputting `CO`, they could replace `AND` with `NAND` to save a `NOT` and output the inverted `/CO`. Then the final `OR` would be replaced with a `NAND` (saving another `NOT`) to produce the same end result, because `NAND(NAND, NAND)` is equivalent to `OR(AND, AND)` per the complement-and-flip rule from the gates chapter.
- **A compound gate saves 2 more.** The carry is `OR(AND, AND)`. Using an `AOI22` and a `NOT` eliminates three `NAND`s.
- **A fully custom circuit saves 2 more.** In every implementation so far, each simple or compound gate or series of gates computes one of the discrete components of the calculation and result, i.e. the half and full `SUM`s and `CO`s. The standard "mirror adder" builds the inverted carry and then uses it as part of building the sum, using just 28 transistors.

## `ADD8`

![The course's ripple-carry adder: a row of full adders, each one's carry out wired to the next one's carry in](images/ripple-carry-adder.png)

Eight `ADD1`s can add two 8-bit numbers. Each one adds one column, and its `CO` is the `CI` for the next column. This is the **ripple-carry adder** in the course's figure above. The course's figure runs left to right; on the bench it runs top to bottom, with bit 0 at the top to match the game's splitters.

New parts in this chapter:

| Part | What it does |
|---|---|
| `8-BIT NUMBER DIAL` | an 8-bit input with a screen |
| `8-BIT NUMBER SCREEN` | an 8-bit output with a screen |
| `8-BIT SPLITTER` | joins one 8-bit bus to eight single wires |

After placing the dial and screen parts you should click each one to open its card, then change its view to `HEX` to match the values you will see later in the guide.

1. Place a `TOGGLE` named `CI` and two `8-BIT NUMBER DIAL`s named `A` and `B`, in a column on the left. On the right, an `8-BIT NUMBER SCREEN` named `SUM` and a `BIT LIGHT` named `CO`.
2. An `8-BIT SPLITTER` on each of `A` and `B`, splitting it into eight bits, and one joining eight bits into `SUM`. You might want to click the "joiner" to open its card and click `FLIP F`, so its pins face the output.
3. Eight `ADD1`s in a column, for bits 0 to 7. `ADD1` number n takes bit n of `A` on its `A`, bit n of `B` on its `B`, and its `SUM` goes to bit n of the `SUM` splitter.
4. The carry chain: `CI` into the `CI` of bit 0. The `CO` of each `ADD1` into the `CI` of the one below it. The `CO` of bit 7 into the `CO` output.

**Tags instead of wires.** The wires from the two splitters to the `ADD1`s cross each other, and later chips have dozens of wires running between splitter pins. A `TAG` joins every tag with the same name on the same board as if by a wire, so instead of a wire you can put a tag on each end, such as a tag named `A0` on bit 0 of `A`'s splitter and another on the top `ADD1`'s `A`. Its card's `WIRES` row sets its width, from 1 to 64 bits. A row of tags is much easier to read than a tangle of wires, but tags take longer to place and name, and a mistyped name connects nothing, with no warning. Tags inside a chip stay inside it. The steps in this guide say what connects to what, so they work with wires or with tags.

Check these sums:

| A | B | CI | SUM | CO |
|---|---|---|---|---|
| `00` | `00` | 0 | `00` | 0 |
| `01` | `01` | 0 | `02` | 0 |
| `0F` | `01` | 0 | `10` | 0 |
| `55` | `AA` | 0 | `FF` | 0 |
| `55` | `AA` | 1 | `00` | 1 |
| `FF` | `01` | 0 | `00` | 1 |
| `00` | `00` | 1 | `01` | 0 |
| `64` | `C8` | 0 | `2C` | 1 |

`55` and `AA` (`0101 0101` and `1010 1010`) have no 1s in common, so with `CI` = 0 no column carries, and with `CI` = 1 the carry ripples through all eight. `FF + 01` does the same from bit 0. A bit wired to the wrong place shows up in one of these rows. `64 + C8` is 100 + 200: the 9-bit answer 300 is `12C`, so `SUM` shows `2C` and `CO` is the ninth bit.

Make the chip `ADD8`, then clear the bench.

## `ADD32`

The same again, one level up: four `ADD8`s, each adding one byte.

1. Place a `TOGGLE` named `CI` and two `32-BIT NUMBER DIAL`s named `A` and `B` on the left, and a `32-BIT NUMBER SCREEN` named `SUM` and a `BIT LIGHT` named `CO` on the right.
2. A `32-BIT SPLITTER` on each of `A` and `B`, splitting it into four bytes, the low byte at the top, and one joining four bytes into `SUM`.
3. Four `ADD8`s in a column. Each takes one byte of `A` and of `B`, and its `SUM` goes to its byte of the `SUM` splitter.
4. The carry chain, as before: `CI` into the top `ADD8`'s `CI`, each `CO` into the next one's `CI`, and the bottom one's `CO` into the `CO` output.

| A | B | CI | SUM | CO |
|---|---|---|---|---|
| `12345678` | `87654321` | 0 | `99999999` | 0 |
| `FFFFFFFF` | `00000001` | 0 | `00000000` | 1 |
| `7FFFFFFF` | `00000001` | 0 | `80000000` | 0 |
| `00000000` | `00000000` | 1 | `00000001` | 0 |
| `0F0F0F0F` | `F0F0F0F0` | 0 | `FFFFFFFF` | 0 |
| `0F0F0F0F` | `F0F0F0F0` | 1 | `00000000` | 1 |
| `FFFFFFFF` | `FFFFFFFF` | 0 | `FFFFFFFE` | 1 |

Make the chip `ADD32`. This is the adder the CPU uses to add 4 to the program counter, to work out branch targets, and for the `add` and `addi` instructions.

Clear the bench.

## `NOT8` and `NOT32`

Wider `NOT` gates are required for the next section.

1. On the bench, an `8-BIT NUMBER DIAL` named `A` on the left and an `8-BIT NUMBER SCREEN` named `/A` on the right.
2. An `8-BIT SPLITTER` on `A`, and one joining eight bits into `/A`.
3. Eight `NOT`s in a column, one per bit.
4. Wire all eight inputs at once with **bulk wiring**: press `Shift+W`, drag a box around the eight output pins of `A`'s splitter, then drag a box around the eight `NOT`s' input pins, and press `Enter`. The boxes pick pins, not parts, so each box should hold only the pins you mean to wire. The game pairs the pins in order, so bit 0 goes to the top `NOT`. If its preview pairs them upside down, press `R` to reverse the pairs before `Enter`.
5. The same for the outputs: `Shift+W`, a box around the eight `NOT`s' outputs, a box around the eight inputs of `/A`'s splitter, and `Enter`.

| A | /A |
|---|---|
| `00` | `FF` |
| `0F` | `F0` |
| `5A` | `A5` |

Make the chip `NOT8`, then clear the bench.

1. A `32-BIT NUMBER DIAL` named `A` on the left and a `32-BIT NUMBER SCREEN` named `/A` on the right.
2. A `32-BIT SPLITTER` on `A`, into four bytes, and one joining four bytes into `/A`.
3. Four `NOT8`s in a column, one per byte.
4. `Shift+W`, a box around the four output pins of `A`'s splitter, a box around the four `NOT8`s' input pins, and `Enter`.
5. `Shift+W`, a box around the four `NOT8`s' output pins, a box around the four input pins of `/A`'s splitter, and `Enter`.

| A | /A |
|---|---|
| `00000000` | `FFFFFFFF` |
| `0F0F0F0F` | `F0F0F0F0` |
| `01234567` | `FEDCBA98` |

Make the chip `NOT32`, then clear the bench.

## `SUB32`

A 32-bit number wraps around in both directions. `FFFFFFFF + 1` wrapping to `00000000` is a typical overflow. More interesting here is that `00000000 - 1` is `FFFFFFFF`, `00000000 - 2` is `FFFFFFFE`, and so on. So `FFFFFFFF` represents `-1`, and every such underflow number represents the equivalent negative number. This is **two's complement**, and it is how RISC-V and most other CPUs store negative numbers. In this representation, the highest positive number is `7FFFFFFF` and the lowest negative number is `80000000`. Usefully, this means the top bit is 1 for every negative number.

To negate a number in two's complement, invert every bit and add 1. Negative `B` is `NOT(B) + 1`, and so `A - B` is `A + NOT(B) + 1`. Conveniently, the adder already has a place to add that 1: its `CI`. Subtraction is an `ADD32` with `B` inverted on the way in and a 1 on `CI`.

When multiple subtractions are chained together, the way `ADD32` chains together `ADD8`s, the lower ones may need to borrow from their higher neighbors. `SUB32` has a **borrow in**, `BI`, which indicates the lower `SUB32` borrowed, and a **borrow out**, `BO`, to tell the higher `SUB32` that this one borrowed. A borrow of 1 is like carrying -1. With a borrow in, `A - B - BI` is `A + NOT(B) + 1 - BI`. Since `BI` is a single bit, `1 - BI` is `NOT(BI)`. The adder's `CO` outputs 1 when nothing was borrowed past the top bit, so `BO` is `NOT(CO)`.

1. Place a `TOGGLE` named `BI` and two `32-BIT NUMBER DIAL`s named `A` and `B` on the left, and a `32-BIT NUMBER SCREEN` named `DIF` and a `BIT LIGHT` named `BO` on the right.
2. A `NOT32` on `B`.
3. A `NOT` on `BI`.
4. An `ADD32`: the `BI` `NOT`'s output on its `CI`, `A` on its `A`, and the `NOT32`'s output on its `B`. Its `SUM` goes to `DIF`.
5. A `NOT` on the `ADD32`'s `CO`, into `BO`.

| BI | A | B | DIF | BO |
|---|---|---|---|---|
| 0 | `00000005` | `00000003` | `00000002` | 0 |
| 0 | `00000003` | `00000005` | `FFFFFFFE` | 1 |
| 0 | `00000000` | `00000001` | `FFFFFFFF` | 1 |
| 0 | `80000000` | `00000001` | `7FFFFFFF` | 0 |
| 0 | `12345678` | `12345678` | `00000000` | 0 |
| 0 | `99999999` | `87654321` | `12345678` | 0 |
| 1 | `00000005` | `00000003` | `00000001` | 0 |
| 1 | `00000005` | `00000005` | `FFFFFFFF` | 1 |
| 1 | `00000000` | `00000000` | `FFFFFFFF` | 1 |
| 1 | `12345678` | `12345677` | `00000000` | 0 |

Make the chip `SUB32`, then clear the bench.

This guide will never wire up `BI` because it doesn't need that functionality. If you want to explore later, you can use it to chain two `SUB32`s into one `SUB64`.

If both numbers are interpreted as unsigned, `BO` is 1 when `A` is less than `B + BI`, indicating that the subtraction underflowed. The course's [Arithmetic operators](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-arithmetic-operators) lab tries comparison operators like `<` and `>=`; later in this guide you will build those comparisons from the `BO` output of a `SUB32`.
