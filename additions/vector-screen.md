# Vector screen

The game's `VECTOR SCREEN` part draws lines with a beam. On each tick of its `C` input, the beam moves to the point on its `X` and `Y` inputs, and draws a line on the way if `D` is 1. The picture fades, so a program redraws every line each frame. This device lets the CPU drive the screen with one store per beam move or line.

## Addresses

| Address | Offset from `x0` | Write |
|---|---|---|
| `FFFFFFD0` | `-48` | Move the beam to X (bits 0 to 15) and Y (bits 16 to 31) without drawing. |
| `FFFFFFD4` | `-44` | Draw a line from the beam to X, Y. |

The screen's inputs are set to 16 bits, so X and Y run from 0 to 65535 across the whole screen, with the picture scaled to fit. X counts from the left, and Y counts down from the top.

To draw a shape, move to its first point, then draw to each of the others:

```
    lui  x10, 262148         # 40004000
    addi x10, x10, 35        # X 4023, Y 4000
    lui  x11, 262156         # 4000C000
    addi x11, x11, 35        # X C023, Y 4000
    sw   x10, -48(x0)        # move to X 4023, Y 4000
    sw   x11, -44(x0)        # draw to X C023, Y 4000
```

[`screens-test.s`](screens-test.s) tests all three screens. It sets `NUMBER_SCREEN` to `600DF00D`, prints `SCREENS OK` on the text screen, and then draws two shapes over and over on the vector screen:
- A square in the middle with a diagonal from its top left to its bottom right, so it shows as `[\]`.
- An L near the top left, lying on its side.

Every X it sends ends in `23`, the code for `#`. If a store to the vector screen also reached the text screen, a `#` would appear there.

## Wiring

All of it is in the I/O area, along with the other devices from [Peripherals](../guide/peripherals.md):

1. A `NOT8` on the `8-BIT SPLITTER` that gives `A0` to `A7`, and a second splitter after it, gives the inverted address bits `/A0` to `/A7` as tags.
2. An `AND5` of `IO`, `IS_S`, `/A3`, `A4`, and `/A5` gives `IO_VEC_W`. It is 1 for a store to `D0` or `D4`. `A2` tells the two apart and is not checked here.
3. A `REG32` on `CLK` holds X and Y. A `MUX2X32` in front of it chooses what it loads: its own output on `I0` and `SRC2_VALUE` on `I1`, with `IO_VEC_W` on `S`. It keeps its value between stores, as the `NUMBER_SCREEN` register does.
4. A `32-BIT SPLITTER` at `PINS OF 16` on the register's output gives `IO_VEC_X` (the low half) and `IO_VEC_Y` (the high half).
5. An `AND` of `IO_VEC_W` and `A2` feeds a `DFF` on `CLK`, whose output is `IO_VEC_D`.
6. The `VECTOR SCREEN` at 16 bits, with `IO_VEC_X` on `X`, `IO_VEC_Y` on `Y`, `IO_VEC_D` on `D`, and `CLK` on `C`.

`C` must be the clock itself, because the screen part will not tick from logic. So the screen ticks every cycle, and the registers hold the beam still between stores. A store's values reach the screen on the cycle after it:
- X and Y are in the register.
- `D` is 1 only if the store was to `D4`.

The beam moves on the tick that ends that cycle. On the next cycle `D` goes back to 0, unless that cycle is another draw. This is why `D` is a register loaded every cycle and not held like X and Y: a `D` left at 1 would keep the beam drawing at the end of the last line, while the program works on the next frame.

## Address decoding

The vector screen and the keyboard ([Keyboard from key parts](keyboard.md)) put blocks at `D0` and `E0`, below the guide's devices at `F0` to `FC`. Every device now checks address bits 2 to 5, so none of them answers at another's address:

| Signal | Inputs | Address |
|---|---|---|
| `OUT_W` (`NUMBER_SCREEN`) | `IO`, `IS_S`, `/A2`, `/A3`, `A4`, `A5` | store to `F0` |
| `IO_TEXT_W` (text screen) | `IO`, `IS_S`, `A2`, `/A3`, `A4`, `A5` | store to `F4` |
| `KBD_NEXT` (`KEYBOARD` part) | `IS_LOAD`, `IO`, `A2`, `A3`, `A4`, `A5` | load from `FC` |
| `IO_VEC_W` (vector screen) | `IO`, `IS_S`, `/A3`, `A4`, `/A5` | store to `D0` or `D4` |

The guide's decodes check only `A2` and `A3`, which is enough while `F0` to `FC` are the only devices.

## Speed

Each line costs one store, plus another store to move the beam when the line doesn't start where the last one ended. A frame's lines are a small part of a program's work: [Elite](../lab/elite/PLAN.md) sends 350 to 1,100 lines a frame, and takes 35,000 to 70,000 instructions for most of them. A frame that takes much longer than that gives the picture time to fade before it is drawn again, so it flickers.
