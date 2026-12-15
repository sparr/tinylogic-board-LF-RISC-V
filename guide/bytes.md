# Bytes and halfwords

The course's CPU loads and stores only whole words, and runs `lb`, `lh`, `lbu`, `lhu`, `sb`, and `sh` as if they were `lw` and `sw`. Programs written by hand can avoid them, but compiled programs can't: C compilers use byte and halfword instructions for text, for small numbers, and for copying memory, even in programs that declare only 32-bit variables. This chapter adds the six missing instructions, so the next chapter's compiled programs run correctly.

<!-- draft: nothing in this chapter has been built in the game yet. Untested: the BY BYTE setting on DMEM's card and its E pin, which the game describes as "E picks which bytes a write changes, one wire per byte"; and whether the game's assembler takes hex numbers such as 0x12F4A586 in li. The chips' tables, the program's hex (llvm-mc), and its results are checked with the Python model, lab/cpu/periph.py with lanes=True. -->

| Chip | Function | Built from |
|---|---|---|
| `STORE_BYTES` | the store data copied onto every byte it may go to, and which bytes to write | splitters, two `MUX2X32`s, `NOT`s, four `OAI21`s, and four `NAND`s |
| `LOAD_BYTES` | the byte, halfword, or word a load reads, extended to 32 bits | splitters, seven `MUX2X8`s, a `MUX2`, an `OR`, a `NOT`, and an `AND` |

## The instructions

A word is four bytes. Byte 0 is bits 7 to 0, the lowest, and it is at the word's own address. Byte 1 is at the next address, and so on: RISC-V is **little-endian**, lowest byte first. A **halfword** is two bytes, at an even address.

`funct3` tells them apart, and the CPU already has its bits as the `F0`, `F1`, and `F2` tags:

| `funct3` | Load | Store | Size |
|---|---|---|---|
| `000` | `lb` | `sb` | byte |
| `001` | `lh` | `sh` | halfword |
| `010` | `lw` | `sw` | word |
| `100` | `lbu` | | byte |
| `101` | `lhu` | | halfword |

`F1` and `F0` give the size. `F2` says whether a load is **unsigned**: `lbu` and `lhu` fill the rest of the register with 0s, and `lb` and `lh` copy the top bit of what they read, as `IMM` does with the immediate's sign. The byte `86` loads as `00000086` with `lbu`, and as `FFFFFF86`, -122, with `lb`.

The address's bits 1 and 0, `A1` and `A0`, say where in the word the byte or halfword is. Compilers keep every halfword at an even address and every word at a multiple of 4, so the CPU only needs to handle those. A real RISC-V chip either handles the others or stops the program with an error. This CPU does neither, and gives a wrong answer.

## Storing a byte

`DMEM` can write single bytes: set `WRITES` to `BY BYTE` on its card, and it gets a 4-bit pin, `E`, with one wire per byte of the word. A write changes only the bytes whose wire is 1, and leaves the others as they were.

So a store needs two things. `E` has one wire on for `sb`, the two for the half the address picks for `sh`, and all four for `sw`. The data has the byte, or the halfword, in the place `E` picks. The easy way to do that is to copy it into every place it could go: a byte into all four bytes, and a halfword into both halves. `E` then picks the right copy.

Each lane `i`, with bits `i1` and `i0`, is written when the store is a word, or when `A1` matches `i1` and the store is a halfword or `A0` matches `i0`:

```
E[i] = F1 || (A1 == i1 && (F0 || A0 == i0))
```

An `OAI21` gives the `NOT` of the part after `F1 ||`, and a `NAND` with `NOT F1` turns it back and adds `F1`.

### `STORE_BYTES`

1. Place a `32-BIT NUMBER DIAL` named `IN`, set to `HEX`, and `TOGGLE`s named `F0`, `F1`, `A0`, and `A1` on the left. On the right, a `32-BIT NUMBER SCREEN` named `OUT`, set to `HEX`, and a `4-BIT NUMBER SCREEN` named `E`, set to `HEX`.
2. A `32-BIT SPLITTER` on `IN`, at `PINS OF 8`. A second `32-BIT SPLITTER`, flipped with `FLIP F` on its card, at `PINS OF 8`, with the first one's low byte on all four of its pins: the byte, four times.
3. A `32-BIT SPLITTER` on `IN`, at `PINS OF 16`, and another, flipped, at `PINS OF 16`, with the low half on both pins: the halfword, twice.
4. A `MUX2X32` with the four bytes on `I0`, the two halves on `I1`, and `F0` on `S`. A second `MUX2X32` with that on `I0`, `IN` on `I1`, and `F1` on `S`, into `OUT`.
5. `NOT`s on `F1`, `A0`, and `A1`.
6. Four `OAI21`s, one per byte, each with `F0` on `A`:
   - byte 0: `NOT A0` on `B`, `NOT A1` on `C`;
   - byte 1: `A0` on `B`, `NOT A1` on `C`;
   - byte 2: `NOT A0` on `B`, `A1` on `C`;
   - byte 3: `A0` on `B`, `A1` on `C`.
7. Four `NAND`s, each with `NOT F1` and one `OAI21`.
8. A `4-BIT SPLITTER`, flipped, with the four `NAND`s in order, byte 0 on the top pin. Its output into `E`.

| `IN` | `F1` | `F0` | `A1` | `A0` | `OUT` | `E` | |
|---|---|---|---|---|---|---|---|
| `11223344` | 0 | 0 | 0 | 0 | `44444444` | `1` | `sb` |
| `11223344` | 0 | 0 | 0 | 1 | `44444444` | `2` | `sb` |
| `11223344` | 0 | 0 | 1 | 0 | `44444444` | `4` | `sb` |
| `11223344` | 0 | 0 | 1 | 1 | `44444444` | `8` | `sb` |
| `11223344` | 0 | 1 | 0 | 0 | `33443344` | `3` | `sh` |
| `11223344` | 0 | 1 | 1 | 0 | `33443344` | `C` | `sh` |
| `11223344` | 1 | 0 | 0 | 0 | `11223344` | `F` | `sw` |

Make the chip `STORE_BYTES`, then clear the bench.

## Loading a byte

A load reads the whole word, and `LOAD_BYTES` makes the 32-bit value from it one byte at a time. With the word's four bytes `b0` to `b3`, `A1` picks a half, `b0` and `b1` or `b2` and `b3`, and `A0` picks a byte of that half. The half is what `lh` and `lhu` read, and the byte is what `lb` and `lbu` read.

The rest is filled: with 0s, or, for `lb` and `lh`, with copies of the top bit. The fill is a whole byte of 0s or of 1s, made the same way as the sign byte in `IMM`.

Because halfwords and words are aligned, each byte of the result has few choices:

| Result byte | `lb`, `lbu` | `lh`, `lhu` | `lw` |
|---|---|---|---|
| 0 | the byte | the half's low byte | `b0` |
| 1 | fill | the half's high byte | `b1` |
| 2 | fill | fill | `b2` |
| 3 | fill | fill | `b3` |

Byte 0 needs no choice at all. A halfword's address has `A0` at 0, so the byte `A0` picks is the half's low byte. A word's address has `A1` at 0 as well, so the half is `b0` and `b1`, and the byte is `b0`. For the same reason, the half's high byte is `b1` for `lw`, so byte 1 is the half's high byte unless the load is a byte. Bytes 2 and 3 come from the word only for `lw`.

### `LOAD_BYTES`

1. Place a `32-BIT NUMBER DIAL` named `IN`, set to `HEX`, and `TOGGLE`s named `F0`, `F1`, `F2`, `A0`, and `A1` on the left. On the right, a `32-BIT NUMBER SCREEN` named `OUT`, set to `HEX`.
2. A `32-BIT SPLITTER` on `IN`, at `PINS OF 8`, giving `b0` to `b3`.
3. A `MUX2X8` with `b0` on `I0`, `b2` on `I1`, and `A1` on `S`: the half's low byte. A second with `b1`, `b3`, and `A1`: the half's high byte.
4. A third `MUX2X8` with the half's low byte on `I0`, its high byte on `I1`, and `A0` on `S`: the byte.
5. `8-BIT SPLITTER`s on the byte and on the half's high byte. A `MUX2` picks the sign, with the byte's bit 7 (`128`) on `I0`, the half's high byte's bit 7 on `I1`, and `F0` on `S`.
6. A `NOT` on `F2`, and an `AND` of it with the sign: 1 when the load fills with 1s.
7. The fill: a `MUX2X8` with nothing on `I0`, an `8-BIT NUMBER DIAL` named `-1`, set to `FF` and fixed, on `I1`, and the `AND` on `S`.
8. Byte 1: an `OR` of `F0` and `F1`, and a `MUX2X8` with the fill on `I0`, the half's high byte on `I1`, and the `OR` on `S`.
9. Bytes 2 and 3: two `MUX2X8`s, each with the fill on `I0`, `F1` on `S`, and `b2` or `b3` on `I1`.
10. A `32-BIT SPLITTER`, flipped, at `PINS OF 8`, with the byte, byte 1, byte 2, and byte 3 on its pins from the top, into `OUT`.

| `IN` | `F2` | `F1` | `F0` | `A1` | `A0` | `OUT` | |
|---|---|---|---|---|---|---|---|
| `12F4A586` | 0 | 0 | 0 | 0 | 0 | `FFFFFF86` | `lb` |
| `12F4A586` | 0 | 0 | 0 | 0 | 1 | `FFFFFFA5` | `lb` |
| `12F4A586` | 0 | 0 | 0 | 1 | 0 | `FFFFFFF4` | `lb` |
| `12F4A586` | 0 | 0 | 0 | 1 | 1 | `00000012` | `lb` |
| `12F4A586` | 1 | 0 | 0 | 0 | 0 | `00000086` | `lbu` |
| `12F4A586` | 1 | 0 | 0 | 0 | 1 | `000000A5` | `lbu` |
| `12F4A586` | 0 | 0 | 1 | 0 | 0 | `FFFFA586` | `lh` |
| `12F4A586` | 0 | 0 | 1 | 1 | 0 | `000012F4` | `lh` |
| `12F4A586` | 1 | 0 | 1 | 0 | 0 | `0000A586` | `lhu` |
| `12F4A586` | 0 | 1 | 0 | 0 | 0 | `12F4A586` | `lw` |

Make the chip `LOAD_BYTES`, then clear the bench.

## On the main board

In the I/O area, the `8-BIT SPLITTER` on the address's low byte already gives `A2` and `A3`. Its bits 0 and 1 go to `TAG`s named `A0` and `A1`.

Near `DMEM`:

1. On `DMEM`'s card, set `WRITES` to `BY BYTE`. It gets a new pin, `E`.
2. A `STORE_BYTES`. Move the `SRC2_VALUE` tag from `DMEM`'s data in to its `IN`, and put `F0`, `F1`, `A0`, and `A1` tags on the rest. Its `OUT` goes to `DMEM`'s data in, and its `E` to `DMEM`'s `E`.
3. A `LOAD_BYTES`. Unwire `DMEM`'s data out from the load mux's `I0`, and put the `LOAD_BYTES` between them, with `F0`, `F1`, `F2`, `A0`, and `A1` tags.

The devices are unchanged. A `sb` to the text screen still prints, since the screen takes the low byte of `SRC2_VALUE`.

## Running it

This program puts a word in memory, then reads and writes it a piece at a time. Write it in `IMEM`'s `ASM` tab:

```
# Bytes and halfwords: one word, read and written in pieces.
    li x1, 0x12F4A586
    sw x1, 16(x0)           # word 4 is 12F4A586
    lb x5, 16(x0)           # byte 0, 86, signed
    lbu x6, 16(x0)          # byte 0, unsigned
    lb x7, 17(x0)           # byte 1, A5
    lbu x8, 19(x0)          # byte 3, 12
    lh x9, 16(x0)           # the low half, A586, signed
    lhu x10, 16(x0)         # the low half, unsigned
    lh x11, 18(x0)          # the high half, 12F4
    addi x2, x0, 0x55
    sb x2, 17(x0)           # byte 1 becomes 55
    li x3, 0xBEEF
    sh x3, 18(x0)           # the high half becomes BEEF
    lw x12, 16(x0)          # the whole word
    lb x13, 18(x0)          # byte 2, EF
done:
    beq x0, x0, done
```

`li` loads any 32-bit number. The assembler turns it into the instructions it takes: here a `lui` and an `addi` each time, so the listing has 18 instructions, and `done` is at `44`.

| Address | Instruction | |
|---|---|---|
| `00` | `12F4A0B7` | `lui x1, 0x12F4A` |
| `04` | `58608093` | `addi x1, x1, 0x586` |
| `08` | `00102823` | `sw x1, 16(x0)` |
| `0C` | `01000283` | `lb x5, 16(x0)` |
| `10` | `01004303` | `lbu x6, 16(x0)` |
| `14` | `01100383` | `lb x7, 17(x0)` |
| `18` | `01304403` | `lbu x8, 19(x0)` |
| `1C` | `01001483` | `lh x9, 16(x0)` |
| `20` | `01005503` | `lhu x10, 16(x0)` |
| `24` | `01201583` | `lh x11, 18(x0)` |
| `28` | `05500113` | `addi x2, x0, 0x55` |
| `2C` | `002008A3` | `sb x2, 17(x0)` |
| `30` | `0000C1B7` | `lui x3, 0xC` |
| `34` | `EEF18193` | `addi x3, x3, -0x111` |
| `38` | `00301923` | `sh x3, 18(x0)` |
| `3C` | `01002603` | `lw x12, 16(x0)` |
| `40` | `01200683` | `lb x13, 18(x0)` |
| `44` | `00000063` | `done: beq x0, x0, done` |

Reset and run it. After 18 cycles the `PC` holds at `44`, and the registers are:

| Register | Value | |
|---|---|---|
| `x1` | `12F4A586` | |
| `x2` | `00000055` | |
| `x3` | `0000BEEF` | |
| `x5` | `FFFFFF86` | `lb`: the sign of `86` fills the rest |
| `x6` | `00000086` | `lbu` |
| `x7` | `FFFFFFA5` | |
| `x8` | `00000012` | |
| `x9` | `FFFFA586` | `lh` |
| `x10` | `0000A586` | `lhu` |
| `x11` | `000012F4` | the high half is positive |
| `x12` | `BEEF5586` | after the `sb` and the `sh` |
| `x13` | `FFFFFFEF` | |

On the CPU before this chapter, every load in it reads the whole word, so `x5` to `x11` are all `12F4A586`, and the `sh` writes `0000BEEF` over the whole word.

Then run the course's test program once more. It uses only `lw` and `sw`, and should still pass.
