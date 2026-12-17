# Speed

So far the CPU has run one step at a time, or at whatever speed the clock was set to. This chapter runs it as fast as the game can, measures how fast that is, and explains what sets the limit.

<!-- draft: the keyboard paragraph is from a sandbox run of the card message; the speed it costs on this CPU is not measured. The decoder change was measured on Elite's title screen on Sparr's build; the decoder steps were not tried by hand in the game. -->

## Two simulators

Tiny Logic has two ways to run a circuit. The **slow path** simulates the electricity: voltages on every wire, current through every transistor. The **fast path** treats every wire as a 0 or a 1, and every chip as a table or a word-wide operation, and runs the whole board as logic, many millions of times a second.

The game uses the fast path when the whole clocked circuit can run on it. To check, step the clock at least once, then click it: its card shows `PATH FAST` or `PATH SLOW`. When it is slow, `WHY SLOW? SHOW ME` says why.

The slow path is not only slow. For a circuit with flip-flops it can give wrong answers: a flip-flop that never captures its input, or a counter that skips states. Everything in this guide was designed to stay on the fast path:

- Transistors appear only inside gate chips, which the game turns into truth tables. A transistor or resistor anywhere else, on a wire that logic uses, forces the slow path.
- Every flip-flop is the edge-triggered `DFF`. A latch on its own, or a flip-flop made of two latches opened by `CLK` and `NOT CLK`, forces the slow path.
- No chip has one flip-flop feeding another inside it. Register chips hold flip-flops side by side, and the registers feed each other on the board.

One reason is different from the rest. Any `KEYBOARD` part on the board makes the clock's card say "slow because of a keyboard part (single key parts keep the fast path)". The board still runs as logic, with the right answers, but several times slower. Run this chapter without the keyboard.

## Running at speed

The `CLOCK`'s card sets its speed. The fastest setting is `MAX`, and at `MAX` the card's `REALLY` box shows how many cycles a second the clock is actually running.

The course's test program gets to `done` in 60 cycles, too soon to see anything happen at speed. This program counts forever instead, and shows the count on `NUMBER_SCREEN`:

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

1. Write it in `IMEM`'s `ASM` tab, and set `NUMBER_SCREEN` to `DECIMAL`.
2. Reset the program, set the clock to `MAX`, and click `PLAY`.
3. Read `REALLY` on the clock's card.

Each instruction takes one cycle, so the cycles a second are also the instructions a second. The loop is three instructions, so `NUMBER_SCREEN` goes up by a third of that every second.

On one computer, the finished CPU, with every peripheral from the last chapter except the keyboard, ran this program at about 3.5 million cycles a second: 3.5 MHz. The same CPU at the end of [Branches](branches.md), before the rest of the decode, the full ALU, jumps, and memory, ran at about 8 MHz.

## What sets the speed

On the fast path, the game doesn't work through a chip gate by gate. It turns the chip into a **lookup table**: for every combination of its inputs, the outputs it gives. A chip with no flip-flops inside, at most 18 input bits, and at most 32 output bits becomes one table, however many gates it holds, and running it costs one lookup. A chip with flip-flops becomes a table only when it is much smaller, at most 10 input bits. A bigger chip is opened up, and every chip inside it runs as a table of its own. Every table on the board runs every cycle. Measured on small test boards at `MAX`:

| Board | Cycles a second |
|---|---|
| a 32-bit counter: a `REG32`, an `ADD32`, and a fixed `1` | 12 million |
| the `FIBONACCI` circuit: two `REG32`s, an `ADD32`, and a mux | 4 million |

The Fibonacci circuit ran at the same speed loose on a board, with its registers in one chip, and as a single chip. Each of those chips is too big to be one table, so the game opened it, and the same tables ran each time.

The finished CPU comes to well over a thousand tables, in the decoders, the ALU, the branch and jump logic, and the muxes in front of every register. Every one of them runs every cycle, whatever the instruction. A real RISC-V chip runs at hundreds of millions or billions of cycles a second, because its gates are transistors switching in parallel, a few trillionths of a second each. In the game, each table is work for your computer's processor, done one after another.

The speed also depends on the computer the game runs on, so compare your own numbers with each other, not with anyone else's.

## Making it faster

**Give a chip only the bits it reads.** `INSTR_TYPE`, `DECODE`, and `DECODE_REST` each take the whole 32-bit `INSTR`, but the first thing inside each is a `DEC_BITS`, and everything after it reads only those 16 bits. At 32 input bits the chips are too big to be tables, so the game opens them, down to the gate chips inside each `MATCH16`: about 870 small tables for the three. Moved into a chip of its own with a 16-bit input, each one's logic becomes one table. Running a compiled game, this made the CPU about 6% faster.

1. Open `INSTR_TYPE`, select everything in it, and copy it onto the `BENCH`, as in [Setup](setup.md).
2. On the bench, delete the `INSTR` dial and the `DEC_BITS` chip. In their place, a `16-BIT NUMBER DIAL` named `DEC_BITS`, wired to every `MATCH16`'s `A`.
3. Make the chip `INSTR_TYPE_T`, then clear the bench.
4. Open `INSTR_TYPE`. This time, a change inside it is what you want: it applies to every `INSTR_TYPE`, including the one inside `IMM`. Delete everything but its `INSTR` input, the `DEC_BITS` chip, and its outputs. Place an `INSTR_TYPE_T` with the `DEC_BITS` chip's output on its `DEC_BITS`, and its outputs to the outputs of the same names.
5. Do the same for `DECODE`, as `DECODE_T`, and `DECODE_REST`, as `DECODE_REST_T`.
6. Run the program from [Running at speed](#running-at-speed) again, and compare `REALLY`.

Fewer tables is not always faster: in the same tests, cutting the ALU into fewer, bigger tables made the CPU slightly slower. So measure each change: change one thing, run the same program, and read `REALLY` several times before and after, since it varies by up to about an eighth from one run to the next.

A real CPU goes faster by **pipelining**: it splits each instruction into stages, with registers between them, so the clock only has to wait for one stage. In the game that does not help, because the game evaluates every stage every cycle anyway, and the pipeline registers add work. The course's follow-on, Steve Hoover's MYTH workshop, builds a pipelined version of this CPU.
