# Speed

So far the CPU has run one step at a time, or at whatever speed the clock was set to. This chapter runs it as fast as the game can, measures how fast that is, and explains what sets the limit.

<!-- draft: the finished core's speed has not been measured yet. The only figure from a build of this guide's core is about 8 million cycles a second at the end of chapter 11. -->

## Two simulators

Tiny Logic has two ways to run a circuit. The **slow path** simulates the electricity: voltages on every wire, current through every transistor. The **fast path** treats every wire as a 0 or a 1, and every chip as a table or a word-wide operation, and runs the whole board as logic, many millions of times a second.

The game uses the fast path when the whole clocked circuit can run on it. To check, step the clock at least once, then click it: its card shows `PATH FAST` or `PATH SLOW`. When it is slow, `WHY SLOW? SHOW ME` says why.

The slow path is not only slow. For a circuit with flip-flops it can give wrong answers: a flip-flop that never captures its input, or a counter that skips states. Everything in this guide was designed to stay on the fast path:

- Transistors appear only inside gate chips, which the game turns into truth tables. A transistor or resistor anywhere else, on a wire that logic uses, forces the slow path.
- Every flip-flop is the edge-triggered `DFF`. A latch on its own, or a flip-flop made of two latches opened by `CLK` and `NOT CLK`, forces the slow path.
- No chip has one flip-flop feeding another inside it. Register chips hold flip-flops side by side, and the registers feed each other on the board.

The game's list of reasons also names keyboard parts. If the keyboard from the last chapter makes the CPU slow, remove it and run this chapter without it.

## Running at speed

The `CLOCK`'s card sets its speed. The fastest setting is `MAX`.

The course's test program gets to `done` in 60 cycles, too soon to measure anything. This program counts forever instead, and shows the count on `NUMBER_SCREEN`:

```
# Count on NUMBER_SCREEN forever.
    addi x10, x0, 0
loop:
    addi x10, x10, 1
    sw x10, -16(x0)         # to NUMBER_SCREEN
    jal x0, loop
```

| Address | Instruction | |
|---|---|---|
| `00` | `00000513` | `addi x10, x0, 0` |
| `04` | `00150513` | `loop: addi x10, x10, 1` |
| `08` | `FEA02823` | `sw x10, -16(x0)` |
| `0C` | `FF9FF06F` | `jal x0, loop` |

The loop is three instructions, and the CPU runs one instruction per cycle, so `NUMBER_SCREEN` goes up by one every three cycles.

1. Write it in `IMEM`'s `ASM` tab, and set `NUMBER_SCREEN` to `DECIMAL`.
2. Reset the program, set the clock to `MAX`, and click `PLAY`.
3. Time ten seconds, then pause the clock.

Cycles per second are `NUMBER_SCREEN` × 3 / 10. A count of 2,666,666 after ten seconds is 8 million cycles a second: the CPU runs at 8 MHz, and since each instruction takes one cycle, at 8 million instructions a second.

## What sets the speed

On the fast path, every cycle evaluates every gate between one rising edge and the next. More gates take longer. Measured on small test boards at `MAX`:

| Board | Cycles a second |
|---|---|
| a 32-bit counter: a `REG32`, an `ADD32`, and a fixed `1` | 12 million |
| the `FIBONACCI` circuit: two `REG32`s, an `ADD32`, and a mux | 4 million |

Putting parts inside chips costs nothing: the Fibonacci circuit ran at the same speed loose on a board, with its registers in one chip, and as a single chip. Only the gates count.

The CPU has thousands of gates, in the decoders, the ALU, the branch and jump logic, and the muxes in front of every register. Every one of them runs every cycle, whatever the instruction. A real RISC-V chip runs at hundreds of millions or billions of cycles a second, because its gates are transistors switching in parallel, a few trillionths of a second each. In the game, each gate is work for your computer's processor, done one after another.

The speed also depends on the computer the game runs on, so compare your own numbers with each other, not with anyone else's.

## Making it faster

Every gate you take out of the cycle makes it faster, which is a reason to prefer the smaller of two designs. [The full ALU](alu.md) runs all of its operations every cycle and picks one at the end; that is how the course builds it, and how most single-cycle CPUs work.

A real CPU goes faster by **pipelining**: it splits each instruction into stages, with registers between them, so the clock only has to wait for one stage. In the game that does not help, because the game evaluates every stage every cycle anyway, and the pipeline registers add work. The course's follow-on, Steve Hoover's MYTH workshop, builds a pipelined version of this CPU.
