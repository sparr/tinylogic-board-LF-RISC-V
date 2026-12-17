# Additions

Changes made to the finished computer beyond what the [guide](../guide/README.md) builds. They are documented here for reference and are not part of the published guide, though some may move into it later.

- [Keyboard from key parts](keyboard.md): 103 `KEY` parts in a chip, read as four 32-bit words at `FFFFFFE0` to `FFFFFFEC`. Unlike the game's `KEYBOARD` part, it keeps the CPU on the fast path. Test program: [`keyboard-test.s`](keyboard-test.s).
- [Vector screen](vector-screen.md): the `VECTOR SCREEN` part at `FFFFFFD0` (move the beam) and `FFFFFFD4` (draw a line), with X and Y in one word. It also covers the full address decodes that keep the devices apart. Test program for all three screens: [`screens-test.s`](screens-test.s).
- [Multiplying with a lookup table](multiply.md): the Zmmul extension (`mul`, `mulh`, `mulhsu`, `mulhu`) from 16 copies of a ROM holding every product of two bytes, with the divide instructions stopping the CPU. Test program: [`multiply-test.s`](multiply-test.s).
- [One big memory](big-memory.md): one `BIG MEMORY 4GX32` with two read ports holds the program and its data in place of `IMEM` and `DMEM`, with a pixel screen as video memory. Test program: [`big-memory-test.s`](big-memory-test.s).

Programs that use them:

- [Elite](../lab/elite/README.md): Elite: The New Kind, in C, built for this CPU. It draws on the vector screen and reads the keyboard.
