# Keyboard from key parts

The game's `KEYBOARD` part keeps a queue of typed characters, but any `KEYBOARD` on the board makes the clock's card say "slow because of a keyboard part (single key parts keep the fast path)": the board still runs as logic, but several times slower. This keyboard is built from single `KEY` parts instead. Each one is 1 while its key is held. There is no queue: a program reads which keys are down, and works out presses itself.

## The chip

`RAW KEYBOARD MK1` is a project chip with four 32-bit outputs, `KEYS0` to `KEYS3`. Inside it:

- 103 `KEY` parts: a 101-key US layout plus `CMD` (the Windows or Super key) and `MENU`. Each key's output goes to a `TAG` named after it.
- Four `32-BIT SPLITTER`s at `PINS OF 1`, flipped to join, with a tag on each bit that is used. Their outputs go to `32-BIT TAG`s and on to the chip's outputs. Unused bits are left unwired and read 0.
- Three `OR` chips: `LSHIFT` and `RSHIFT` into `SHIFT`, `LCTRL` and `RCTRL` into `CTRL`, `LALT` and `RALT` into `ALT`.

A `KEY` part is bound by right-clicking it and pressing the key. Left and right Shift, Ctrl, and Alt bind separately, and a part bound to one side does not respond to the other. Both kinds of part say "listens for SHIFT" (or `CTRL`, `ALT`) on their cards.

## Bit map

| Bits | `KEYS0` | `KEYS1` | `KEYS2` | `KEYS3` |
|---|---|---|---|---|
| 0 to 9 | `A` to `J` | `0` to `9` | `ESC`, `F1` to `F9` | keypad `0` to `9` |
| 10 to 15 | `K` to `P` | `` ` `` `-` `=` `[` `]` `\` | `F10` to `F12`, `PRTSC`, `SCRLK`, `PAUSE` | keypad `.`, `ENTER`, `/`, `*`, `-`, `+` |
| 16 to 19 | `Q` to `T` | `;` `'` `,` `.` | `INS`, `DEL`, -, - | `NUMLK`, `CAPS`, `CMD`, `MENU` |
| 20 to 23 | `U` to `X` | `/`, `BKSPC`, `TAB`, - | - | -, `LALT`, `LCTRL`, `LSHIFT` |
| 24 to 27 | `Y`, `Z`, `SPACE`, `ENTER` | `UP`, `DOWN`, `LEFT`, `RIGHT` | `PGUP`, `PGDN`, `HOME`, `END` | -, `RALT`, `RCTRL`, `RSHIFT` |
| 28 to 31 | -, `ALT`, `CTRL`, `SHIFT` | same | same | same |

A dash is an unused bit. The layout is chosen to make programs short:

- A letter's bit is its offset from `A`, and a digit's bit is the digit, on the top row and the keypad alike, so `KEYS1 | KEYS3` gives "a digit on either".
- `Fn` is bit `n` of `KEYS2`.
- The modifiers are three nibbles of the same layout (unused, `ALT`, `CTRL`, `SHIFT`): left only in `KEYS3` bits 20 to 23, right only in bits 24 to 27, and either side in bits 28 to 31 of every word. `SHIFT` is bit 31, so `bltz` tests it in one instruction.
- The arrows (`KEYS1`) and `PGUP`, `PGDN`, `HOME`, `END` (`KEYS2`) are both in bits 24 to 27, with `UP` matching `PGUP`, `DOWN` `PGDN`, `LEFT` `HOME`, and `RIGHT` `END`, so the same shift and decode serve both. The top nibble of those words is the modifiers, so the four bits need `srli 24` and then `andi 15`.

`ESC` is bound but always reads 0: while the circuit has the keyboard, pressing `ESC` gives the keyboard back to the editor before the part sees it.

The game will not bind a key part to `ESC` either. Mods cannot set a binding: `tl.board.set` ignores `value` and `number` on a key part, and a newly placed key part takes the next letter, `A`, then `B`, and so on.

## Addresses

The keyboard takes the 16 bytes below the existing devices. Bit 4 of the address tells the two blocks apart, so the game's `KEYBOARD` part and its wiring from [Peripherals](../guide/peripherals.md) still answer at `FFFFFFF8` and `FFFFFFFC`.

| Address | Offset from `x0` | Read |
|---|---|---|
| `FFFFFFE0` | `-32` | `KEYS0` |
| `FFFFFFE4` | `-28` | `KEYS1` |
| `FFFFFFE8` | `-24` | `KEYS2` |
| `FFFFFFEC` | `-20` | `KEYS3` |

The wiring, in the I/O area:

1. A `TAG` named `A4` on bit 4 of the `8-BIT SPLITTER` that gives `A0` to `A3` from `ALU_SUM`.
2. The `RAW KEYBOARD MK1` chip, with `32-BIT TAG`s `KEYS0` to `KEYS3` on its outputs.
3. A `MUX4X32` with `KEYS0` to `KEYS3` on `I0` to `I3`, `A2` on `S0`, and `A3` on `S1`.
4. A `MUX2X32` between the I/O `MUX4X32` and the `IO_DATA` tag: the keyboard `MUX4X32`'s `OUT` on `I0` (`A4` is 0 for `E0` to `EC`), the I/O `MUX4X32`'s `OUT` on `I1`, and `A4` on `S`.

The guide's decodes check only `A2` and `A3`. With the keyboard added, a load from `FFFFFFEC` would also fire the `KEYBOARD` part's `NEXT` and drop a key from its queue, and a store to `E0` to `EC` would act like one to `F0` to `FC`. The board now decodes every device on bits 2 to 5 (see the table in [Vector screen](vector-screen.md#address-decoding)), so `KBD_NEXT` checks `A4` and `A5` too.

## Reading keys

The parts change only between frames, and the CPU runs many cycles per frame. A key is held for at least a frame, so a program sees every press as long as one pass of its loop is shorter than a frame.

A key held now and not on the last read was just pressed:

```
    lw   x12, -32(x0)        # KEYS0
    xori x13, x20, -1        # x20 is KEYS0 from the last read
    and  x13, x13, x12       # just pressed
    addi x20, x12, 0
```

To find which keys those are without looping over every bit, `x & -x` keeps only the lowest 1 bit, and an `xor` with that bit clears it. RV32I has no instruction that counts trailing zeros, so the bit's number comes from five masks, one per bit of the number: `FFFF0000` for 16, `FF00FF00` for 8, `F0F0F0F0` for 4, `CCCCCCCC` for 2, and `AAAAAAAA` for 1. That costs about 30 cycles per key pressed, including printing it, and nothing for keys that weren't.

[`keyboard-test.s`](keyboard-test.s) does this. `NUMBER_SCREEN` shows the word `IO_DIAL` picks (0 to 3), and the text screen prints each letter, digit, and space as it is pressed. A pass with nothing pressed takes 23 cycles, and a press is printed at most 57 cycles later, measured on a model of the CPU. In the game, at 50 Hz, a press takes one to two seconds to appear.

## Speed

With the chip wired in, running `keyboard-test.s` while typing, the CPU runs at about 3.1 MHz (2026-12-15), against about 3.5 MHz for the counting loop without it in [Speed](../guide/speed.md).

New key presses cause no noticeable delay.
