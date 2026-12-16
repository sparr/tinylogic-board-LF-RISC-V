# Multiplying with a lookup table

The RISC-V "M" extension adds multiply and divide instructions. Its multiply half is a standard extension of its own, **Zmmul**: `mul`, `mulh`, `mulhsu`, and `mulhu`, with no divides. This addition gives the CPU Zmmul, and stops it on the four divide instructions, as Zmmul requires.

A 32-bit multiplier built from gates takes about a thousand full adders and a thousand `AND`s. This one multiplies bytes by looking up the answer in a ROM that holds every product of two bytes, and builds the 32-bit product from 16 of those, so most of its work is done by the table instead of by adders. It needs 304 full adders, in `ADD8`, `ADD16`, `ADD32`, and `SUB32` chips. Each instruction still takes one cycle.

| Chip | Function | Built from |
|---|---|---|
| `MUL8` | `A` times `B`, two 8-bit numbers, as a 16-bit product | a `ROM 64KX32` holding the table, and a splitter |
| `ADD16` | adds two 16-bit numbers and `CI` | two `ADD8`s |
| `MUL16` | `A` times `B`, two 16-bit numbers, as a 32-bit product | four `MUL8`s, two `ADD16`s, an `ADD8`, and splitters |
| `MUL32` | `A` times `B`, two 32-bit numbers, as a 64-bit product in `LO` and `HI` | four `MUL16`s, two `ADD32`s, an `ADD16`, and splitters |
| `MUL` | the result of `mul`, `mulh`, `mulhsu`, or `mulhu`, picked by `F0` and `F1` | a `MUL32`, two `SUB32`s, three `MUX2X32`s, two `B31`s, and gates |

The design is checked against Python's own arithmetic, chip by chip, by [`lab/mul/model.py`](../lab/mul/model.py). [`lab/mul/gen.py`](../lab/mul/gen.py) writes the table files and the test program.

## The instructions

All four are R-type, with the opcode of `add`, and `funct7` set to `0000001`. Bit 25, the low bit of `funct7`, is what sets them apart from the base instructions. `funct3` says which one:

| `funct3` | Instruction | Result |
|---|---|---|
| `000` | `mul` | the low 32 bits of `rs1` × `rs2` |
| `001` | `mulh` | the high 32 bits, both signed |
| `010` | `mulhsu` | the high 32 bits, `rs1` signed and `rs2` unsigned |
| `011` | `mulhu` | the high 32 bits, both unsigned |
| `1xx` | `div`, `divu`, `rem`, `remu` | not in Zmmul: the CPU stops |

The low 32 bits are the same whatever the signs, so `mul` has no signed and unsigned versions. A program that needs the full 64-bit product uses `mul` and one of the others on the same registers.

Without this addition, the CPU ignores bit 25, so it runs `mul` as `add`, `mulhu` as `sltu`, and so on, with no warning.

## Multiplying in pieces

Multiplying on paper works one digit at a time: each digit of one number times each digit of the other, each product moved left by its place, and the products added up. A computer can do the same with any size of "digit". Here the digits are bytes, and a table gives the product of any two of them.

Split a 16-bit number `A` into its high and low bytes, `A1` and `A0`, so that `A` is `A1 × 256 + A0`, and the same for `B`. Then:

```
A × B = A0×B0  +  (A1×B0 + A0×B1) × 256  +  A1×B1 × 65536
```

Each of the four byte products is 16 bits. `A0×B0` fills bits 0 to 15, and `A1×B1` bits 16 to 31, so those two sit side by side in one 32-bit word, `L`, with no adding. The two middle products are added, `M`, which is 17 bits, and added into `L` 8 bits up. The low byte of `L` passes straight through.

The same pattern works one level up: split 32-bit numbers into 16-bit halves, multiply the halves with the 16-bit multiplier, and put them together the same way, 16 bits up instead of 8. So `MUL16` is four `MUL8`s, and `MUL32` is four `MUL16`s.

## The table

The table holds `A × B` for every pair of bytes: 65,536 products, each 16 bits. The ROM's address is `A` in the high byte and `B` in the low byte, so the product of `02` and `03` is word `0203`, and it holds `0006`. `A × B` is the same as `B × A`, so swapping `A` and `B` makes no difference.

`python3 lab/mul/gen.py OUTDIR` writes the table as `mul8.bin`: the 65,536 products in address order, two bytes each, low byte first, which is the order the game reads a binary file into a 16-bit ROM. The file loads into the ROM almost instantly.

A copy of a ROM keeps what it holds, and so does a copy of a chip with a ROM in it. So the table is loaded once, into `MUL8`, and every `MUL8` placed after that has it.

### `MUL8`

1. Double-click the `BENCH` to work inside it.
2. Place `8-BIT NUMBER DIAL`s named `A` and `B` on the left, and a `16-BIT NUMBER SCREEN` named `OUT` on the right.
3. A `16-BIT SPLITTER`, flipped, at `PINS OF 8`, with `B` on its top pin and `A` on its bottom pin. Its output is the address.
4. A `ROM 64KX32`. On its card, set `BITS` to 16, and leave `WORDS` at 65536. The joiner goes to its `ADDRESS`, and its `DATA OUT` to `OUT`.
5. Load `mul8.bin` into the ROM.

| `A` | `B` | `OUT` |
|---|---|---|
| `00` | `00` | `0000` |
| `01` | `01` | `0001` |
| `02` | `03` | `0006` |
| `0F` | `10` | `00F0` |
| `10` | `10` | `0100` |
| `64` | `C8` | `4E20` |
| `FF` | `02` | `01FE` |
| `FF` | `FF` | `FE01` |

Make the chip `MUL8`, then clear the bench.

## `ADD16`

1. Place `16-BIT NUMBER DIAL`s named `A` and `B` and a `TOGGLE` named `CI` on the left, and a `16-BIT NUMBER SCREEN` named `SUM` and a `BIT LIGHT` named `CO` on the right.
2. A `16-BIT SPLITTER` at `PINS OF 8` on each of `A` and `B`.
3. Two `ADD8`s. The low one has the low bytes of `A` and `B` on its `A` and `B`, and `CI` on its `CI`. The high one has the high bytes, and the low one's `CO` on its `CI`. The high one's `CO` goes to `CO`.
4. A `16-BIT SPLITTER`, flipped, at `PINS OF 8`, with the low `ADD8`'s `SUM` on its top pin and the high one's on its bottom pin, into `SUM`.

| `A` | `B` | `CI` | `SUM` | `CO` |
|---|---|---|---|---|
| `1234` | `4321` | 0 | `5555` | 0 |
| `00FF` | `0001` | 0 | `0100` | 0 |
| `FFFF` | `0001` | 0 | `0000` | 1 |
| `8000` | `8000` | 1 | `0001` | 1 |
| `FFFF` | `FFFF` | 1 | `FFFF` | 1 |

Make the chip `ADD16`, then clear the bench.

## `MUL16`

`L`'s four bytes are, from the bottom: the low byte of `A0×B0`, its high byte, the low byte of `A1×B1`, and its high byte. The low byte is already a byte of the answer. The other three, bits 8 to 31, get `M` added to them. An `ADD16` adds `M`'s low 16 bits to `L`'s bytes 1 and 2, and an `ADD8` adds `M`'s 17th bit, and the `ADD16`'s carry, to `L`'s byte 3.

1. Place `16-BIT NUMBER DIAL`s named `A` and `B` on the left, and a `32-BIT NUMBER SCREEN` named `OUT` on the right.
2. A `16-BIT SPLITTER` at `PINS OF 8` on each of `A` and `B`: their top pins are `A0` and `B0`, and their bottom pins `A1` and `B1`.
3. Four `MUL8`s, for `A0×B0`, `A0×B1`, `A1×B0`, and `A1×B1`. Name their outputs with `16-BIT TAG`s `P00`, `P01`, `P10`, and `P11`.
4. `M`: an `ADD16` with `P10` and `P01` tags on `A` and `B`, and nothing on `CI`. Its `SUM` is `M`'s low 16 bits, and its `CO` is `M`'s bit 16.
5. A `16-BIT SPLITTER` at `PINS OF 8` on each of a `P00` and a `P11` tag, to give their bytes.
6. A `16-BIT SPLITTER`, flipped, at `PINS OF 8`, with `P00`'s high byte on its top pin and `P11`'s low byte on its bottom pin: `L`'s bytes 1 and 2.
7. A second `ADD16`, with that joiner on `A`, the first `ADD16`'s `SUM` on `B`, and nothing on `CI`.
8. An `8-BIT SPLITTER`, flipped, with the first `ADD16`'s `CO` on its top pin, bit 0, and its other pins unwired. This is `M`'s bit 16 as an 8-bit number.
9. An `ADD8` with `P11`'s high byte on `A`, the 8-bit joiner on `B`, and the second `ADD16`'s `CO` on `CI`. Its `CO` is always 0, since the product fits in 32 bits.
10. A `16-BIT SPLITTER` at `PINS OF 8` on the second `ADD16`'s `SUM`.
11. A `32-BIT SPLITTER`, flipped, at `PINS OF 8`, with `P00`'s low byte on its top pin, then the second `ADD16`'s two bytes, low byte first, then the `ADD8`'s `SUM`, into `OUT`.

| `A` | `B` | `OUT` |
|---|---|---|
| `0000` | `1234` | `00000000` |
| `0001` | `1234` | `00001234` |
| `0100` | `0100` | `00010000` |
| `00FF` | `00FF` | `0000FE01` |
| `1234` | `5678` | `06260060` |
| `FFFF` | `0002` | `0001FFFE` |
| `8000` | `8000` | `40000000` |
| `FFFF` | `FFFF` | `FFFE0001` |

`0100` times `0100` uses only `A1×B1`, and `FFFF` times `FFFF` carries out of both middle products and through every byte.

Make the chip `MUL16`, then clear the bench.

## `MUL32`

The same as `MUL16` with halves instead of bytes: `L` is `A0×B0` in its low 32 bits and `A1×B1` in its high 32 bits, `M` is the sum of the two middle products, 33 bits, and `M` is added into `L` 16 bits up. The answer is 64 bits, so it comes out as two words, `LO` and `HI`.

1. Place `32-BIT NUMBER DIAL`s named `A` and `B` on the left, and `32-BIT NUMBER SCREEN`s named `LO` and `HI` on the right.
2. A `32-BIT SPLITTER` at `PINS OF 16` on each of `A` and `B`: their top pins are `A0` and `B0`, and their bottom pins `A1` and `B1`.
3. Four `MUL16`s, for `A0×B0`, `A0×B1`, `A1×B0`, and `A1×B1`. Name their outputs with `32-BIT TAG`s `Q00`, `Q01`, `Q10`, and `Q11`.
4. `M`: an `ADD32` with `Q10` and `Q01` tags on `A` and `B`, and nothing on `CI`. Its `SUM` is `M`'s low 32 bits, and its `CO` is `M`'s bit 32.
5. A `32-BIT SPLITTER` at `PINS OF 16` on each of a `Q00` and a `Q11` tag, to give their halves.
6. A `32-BIT SPLITTER`, flipped, at `PINS OF 16`, with `Q00`'s high half on its top pin and `Q11`'s low half on its bottom pin.
7. A second `ADD32`, with that joiner on `A`, the first `ADD32`'s `SUM` on `B`, and nothing on `CI`.
8. A `16-BIT SPLITTER`, flipped, at `PINS OF 1`, with the first `ADD32`'s `CO` on its top pin, bit 0, and its other pins unwired.
9. An `ADD16` with `Q11`'s high half on `A`, the 16-bit joiner on `B`, and the second `ADD32`'s `CO` on `CI`. Its `CO` is always 0.
10. A `32-BIT SPLITTER` at `PINS OF 16` on the second `ADD32`'s `SUM`.
11. A `32-BIT SPLITTER`, flipped, at `PINS OF 16`, with `Q00`'s low half on its top pin and the second `ADD32`'s low half on its bottom pin, into `LO`.
12. A `32-BIT SPLITTER`, flipped, at `PINS OF 16`, with the second `ADD32`'s high half on its top pin and the `ADD16`'s `SUM` on its bottom pin, into `HI`.

| `A` | `B` | `LO` | `HI` |
|---|---|---|---|
| `00000015` | `00000007` | `00000093` | `00000000` |
| `00010000` | `00010000` | `00000000` | `00000001` |
| `12345678` | `87654321` | `70B88D78` | `09A0CD05` |
| `FFFFFFFF` | `00000002` | `FFFFFFFE` | `00000001` |
| `80000000` | `80000000` | `00000000` | `40000000` |
| `FFFFFFFF` | `FFFFFFFF` | `00000001` | `FFFFFFFE` |
| `DEADBEEF` | `0000FFFF` | `E0414111` | `0000DEAC` |

Make the chip `MUL32`, then clear the bench.

## `MUL`

`MUL32` multiplies unsigned numbers. A signed number whose sign bit is 1 is its unsigned value minus 2^32: `FFFFFFFC` is 4294967292 unsigned and -4 signed. Multiplying it as unsigned therefore gives 2^32 times the other operand too much, which is exactly the other operand too much in the high word. Taking that back off gives the signed product:

```
HI(signed A × B)   = HI(A × B) - (A negative ? B : 0)                      mulhsu
HI(signed A × signed B) = HI(A × B) - (A negative ? B : 0) - (B negative ? A : 0)   mulh
```

The low word needs no correction, since everything taken off is a multiple of 2^32.

`F0` and `F1`, `funct3`'s low two bits, say which operands are signed. `A` is signed for `mulh` (`01`) and `mulhsu` (`10`), which is `F0 XOR F1`. `B` is signed only for `mulh`, which is `F0 AND NOT F1`. `mul` (`00`) takes `LO`, and the other three take the corrected `HI`, so `F0 OR F1` picks between them.

1. Place `32-BIT NUMBER DIAL`s named `A` and `B` and `TOGGLE`s named `F0` and `F1` on the left, and a `32-BIT NUMBER SCREEN` named `OUT` on the right.
2. A `MUL32` with `A` and `B` on its `A` and `B`.
3. A `B31` on `A`, and an `AND` of it with an `XOR` of `F0` and `F1`: 1 when `A` is signed and negative.
4. A `B31` on `B`, a `NOT` on `F1`, an `AND` of `F0` and the `NOT`, and an `AND` of that with the `B31`: 1 when `B` is signed and negative.
5. A `MUX2X32` with nothing on `I0`, `B` on `I1`, and the `AND` from step 3 on `S`. A second `MUX2X32` with nothing on `I0`, `A` on `I1`, and the last `AND` from step 4 on `S`.
6. A `SUB32` with the `MUL32`'s `HI` on `A` and the first mux on `B`, and a second `SUB32` with the first one's `DIF` on `A` and the second mux on `B`. Nothing on either `BI`.
7. An `OR` of `F0` and `F1`, and a `MUX2X32` with the `MUL32`'s `LO` on `I0`, the second `SUB32`'s `DIF` on `I1`, and the `OR` on `S`, into `OUT`.

| `A` | `B` | `F0` | `F1` | `OUT` | |
|---|---|---|---|---|---|
| `00000015` | `00000007` | 0 | 0 | `00000093` | `mul`, 21 × 7 = 147 |
| `FFFFFFFC` | `00000007` | 0 | 0 | `FFFFFFE4` | `mul`, -4 × 7 = -28 |
| `FFFFFFFC` | `00000007` | 1 | 0 | `FFFFFFFF` | `mulh` |
| `FFFFFFFC` | `00000007` | 0 | 1 | `FFFFFFFF` | `mulhsu` |
| `FFFFFFFC` | `00000007` | 1 | 1 | `00000006` | `mulhu` |
| `FFFFFFFC` | `FFFFFFF9` | 0 | 0 | `0000001C` | `mul`, -4 × -7 = 28 |
| `FFFFFFFC` | `FFFFFFF9` | 1 | 0 | `00000000` | `mulh` |
| `FFFFFFFC` | `FFFFFFF9` | 0 | 1 | `FFFFFFFC` | `mulhsu` |
| `FFFFFFFC` | `FFFFFFF9` | 1 | 1 | `FFFFFFF5` | `mulhu` |
| `80000000` | `80000000` | 1 | 0 | `40000000` | `mulh` |
| `80000000` | `80000000` | 0 | 1 | `C0000000` | `mulhsu` |
| `80000000` | `FFFFFFFF` | 1 | 0 | `00000000` | `mulh` |
| `80000000` | `FFFFFFFF` | 1 | 1 | `7FFFFFFF` | `mulhu` |
| `12345678` | `87654321` | 1 | 0 | `F76C768D` | `mulh` |
| `12345678` | `87654321` | 0 | 1 | `09A0CD05` | `mulhsu` |

-4 × 7 is -28, which as a 64-bit number is `FFFFFFFF FFFFFFE4`: `mul` gives the low word and `mulh` the high one. As unsigned numbers, `FFFFFFFC` × 7 is `00000006 FFFFFFE4`, so `mulhu` gives 6. In the `mulhsu` rows `B` is unsigned, so `FFFFFFF9` is 4294967289, not -7.

Make the chip `MUL`, then clear the bench.

## On the main board

1. Bit 25: a `32-BIT SPLITTER` at `PINS OF 8` on an `INSTR` tag, and an `8-BIT SPLITTER` on its top byte, bits 24 to 31. That splitter's bit 1 (`2`) goes to a `TAG` named `I25`.
2. An `AND` of `IS_R` and `I25` tags, to a `TAG` named `IS_M`. An `AND` of `IS_M` and `F2` tags, to a `TAG` named `IS_DIV`.
3. A `MUL` with `SRC1_VALUE`, `SRC2_VALUE`, `F0`, and `F1` tags on its inputs.
4. At the `ALU`, delete the wire from its `OUT` to the `lui` mux's `I0`. In the gap, a `MUX2X32` with the `ALU`'s `OUT` on `I0`, the `MUL`'s `OUT` on `I1`, and an `IS_M` tag on `S`. Its `OUT` goes to the `lui` mux's `I0`.
5. At the `HALT` chip, unwire the `HALT` tag and the `NOT` from its output, and move them to the right. Put an `OR` between them: the `HALT` chip's output and an `IS_DIV` tag in, and its output to the `HALT` tag and the `NOT`.

A divide now stops the CPU the way `ebreak` does: the `PC` stays on it, and `/HALT` keeps it from writing its register.

## Running it

[`multiply-test.s`](multiply-test.s) is a test in the style of the course's: each line multiplies, then checks the answer, so `x5` to `x20` all end up as 1. `x5` to `x12` multiply 21, 7, and -4, and check with a `xori`, as the course's program does. `x13` to `x20` multiply `12345678` and `87654321`, whose bytes are all nonzero, so every `MUL8` has a part in each answer, and check by loading the expected answer into `x28` and comparing. Then it sets `x31` to 1 and runs a `div`, which must stop the CPU before the next instruction sets `x31` back to 0.

Write it in `IMEM`'s `ASM` tab and run it from reset. It passes when `x5` to `x20` and `x31` are 1, the `PC` is on the `div` at `00000100`, and `HALT` is lit.

## Compiled programs

Clang compiles `*` into `mul`, and the high half of a 64-bit product into `mulh` or `mulhu`, with `-march=rv32i_zmmul` in place of `-march=rv32i`. `__mulsi3` and `__muldi3` are then never called. Division still calls a library function, such as `__udivsi3`.

## What it costs

| | Full adders | Other |
|---|---|---|
| 4 `MUL16`s | 160 (an `ADD16`, an `ADD16`, and an `ADD8` each) | 16 ROMs |
| `MUL32` | 80 (two `ADD32`s and an `ADD16`) | |
| `MUL` | 64 (two `SUB32`s) | three `MUX2X32`s |
| Total | 304 | 16 ROMs, four `MUX2X32`s on the main board and in `MUL` |

A multiplier made only of gates, as an array of `AND`s and adders, has 1,024 `AND`s and about 1,000 full adders for the unsigned product alone.

## In the game

Built in the game from these steps, the multiplier passes [`multiply-test.s`](multiply-test.s). The CPU stays on the fast path ([Speed](../guide/speed.md)) with all 16 ROMs, and runs at about 2.3 MHz. That board also has the [keyboard](keyboard.md) and the [vector screen](vector-screen.md), so it can't be compared directly with the 3.5 MHz in Speed.
