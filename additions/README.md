# Additions

Changes made to the finished computer beyond what the [guide](../guide/README.md) builds. They are documented here for reference and are not part of the published guide, though some may move into it later.

- [Keyboard from key parts](keyboard.md): 103 `KEY` parts in a chip, read as four 32-bit words at `FFFFFFE0` to `FFFFFFEC`. Unlike the game's `KEYBOARD` part, it keeps the CPU on the fast path. Test program: [`keyboard-test.s`](keyboard-test.s).
- [Multiplying with a lookup table](multiply.md): the Zmmul extension (`mul`, `mulh`, `mulhsu`, `mulhu`) from 16 copies of a ROM holding every product of two bytes, with the divide instructions stopping the CPU. Test program: [`multiply-test.s`](multiply-test.s).
