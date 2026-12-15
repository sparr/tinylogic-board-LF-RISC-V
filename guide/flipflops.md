# Flip-flops

Everything built so far is **combinational**. The outputs have only depended on the inputs at a snapshot in time. A CPU also has to remember things, such as which instruction it is on, whether a previous operation produced a negative result, etc. It also has to move from one step to the next in order. That takes a **clock** and **flip-flops**, which together make **sequential** logic, where the output depends on the inputs and the previous state. This chapter follows the course's [Sequential Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#sequential-logic) section: it builds the [flip-flop](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#clock-and-flip-flops-concept) the course uses, then 8- and 32-bit registers from it, and runs the course's [Fibonacci example](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#sequential-logic-example-and-reset).

| Chip | Function | Built from |
|---|---|---|
| `SRLATCH` | holds one bit: `/S` at 0 sets `Q` to 1, `/R` at 0 resets it to 0 | two `NAND`s |
| `DFF` | `Q` takes the value of `D` at each rising edge of `CLK`, and holds it until the next | three `SRLATCH`s and an `AND` |
| `REG8` | eight `DFF`s sharing one `CLK`: an 8-bit register | eight `DFF`s |
| `REG32` | a 32-bit register | four `REG8`s |
| `FIBONACCI` | counts the Fibonacci sequence on its own `CLOCK`, starting again from 1 while `RST` is on | two `REG32`s, an `ADD32`, and a `MUX2X32` |

## The clock

A clock is a signal that goes 0, 1, 0, 1 at a steady rate. In a real CPU this might come from an electronic oscillator, a quartz crystal, atomic vibrations, or some other source. In the game it comes from the `CLOCK` part. Each change from 0 to 1 is a **rising edge**, and the time from one rising edge to the next is a **cycle**. Click a `CLOCK` to open its card, which has controls to run and pause it, step it half a cycle at a time, and set its speed. Each **step** changes the clock from 0 to 1 or from 1 to 0, so two steps make one cycle.

## The flip-flop

![The course's flip-flop: a box with input D, output Q, and a clock input marked with a triangle](images/A_flip-flop.png)

The course uses one kind of flip-flop, the **positive-edge-triggered D flip-flop**. At each rising edge of `CLK`, its output `Q` takes the value its input `D` has at that moment. Between rising edges, `Q` holds, whatever `D` does. The course calls these "flops" for short.

There are other ways to store a bit, and other kinds of flip-flop, but this is the only one this guide uses. Tiny Logic runs a fast abstracted logic simulator only when all of its memory is made of edge-triggered flip-flops like this one. Various other types of flip-flops and latches drop the simulation to a slower mode that can give wrong answers.

### `SRLATCH`

Two `NAND`s that feed each other can remember one bit. This pair is called an **SR latch**, for **S**et and **R**eset. Its inputs are active low: a 0 on `/S` sets `Q` to 1, a 0 on `/R` resets it to 0, and with both at 1 the latch holds whatever it was last set to. `/Q` is always the opposite of `Q`, except when both inputs are 0, which makes both outputs 1. The flip-flop never does that.

| Gate | Inputs | Output |
|---|---|---|
| `NAND` | `/S`, `/Q` | `Q` |
| `NAND` | `Q`, `/R` | `/Q` |

1. Double-click the `BENCH` to work inside it.
2. Place toggles `/S` and `/R` in a column on the left, and `BIT LIGHT`s `Q` and `/Q` on the right.
3. Place two `NAND`s, and wire them as the table shows.

Do these in order, starting by switching both toggles on.

| Do | Q | /Q |
|---|---|---|
| `/S` = 0 | 1 | 0 |
| `/S` = 1 | 1 | 0 (holds) |
| `/R` = 0 | 0 | 1 |
| `/R` = 1 | 0 | 1 (holds) |

Make the chip `SRLATCH`, then clear the bench. A latch has no truth table, since its output depends on what it holds.

A latch on its own is one of the kinds of memory that slows the game down. This guide uses `SRLATCH` only inside `DFF`, which the game still runs fast.

### `DFF`

This is the six-gate flip-flop inside the classic 7474 chip, with its six `NAND`s inside three `SRLATCH` chips to make the functionality easier to follow. The classic design has one three-input `NAND3`, hence the extra `AND` here feeding into one of the `SRLATCH`'s internal two-input `NAND`s.

```
D ----------------------+  +-------+
            +-------+   +->|/S   Q |---+
       +--->|A      |      |SRLATCH|   |
       |    |  AND  |-n2-->|/R  /Q |---|-- n3 --+
       |  +>|B      |      +-------+   |        |   +-------+
       |  | +-------+   +---- n4 ------+     +--|-->|/S   Q |----> Q
       |  +---- n1 -----|-------------+      |  |   |SRLATCH|
       |                |  +-------+  |      |  +-->|/R  /Q |----> /Q
CLK ---+----------------|->|/S   Q |--+------+      +-------+
                        |  |SRLATCH|
                        +->|/R  /Q |
                           +-------+
```

| Part | Inputs | Outputs |
|---|---|---|
| `SRLATCH` (bottom) | `/S` = `CLK`, `/R` = `n4` | `Q` = `n1` |
| `AND` | `CLK`, `n1` | `n2` |
| `SRLATCH` (top) | `/S` = `D`, `/R` = `n2` | `Q` = `n4`, `/Q` = `n3` |
| `SRLATCH` (right) | `/S` = `n1`, `/R` = `n3` | `Q`, `/Q` |

How it works: while `CLK` is 0, the bottom latch holds `n1` at 1, and the `AND` holds `n2` at 0, so the top latch holds `n3` at 1. With both of its inputs at 1, the right latch holds `Q` steady. Meanwhile `n4` follows the opposite of `D`. When `CLK` rises, exactly one of `n1` and `n3` falls to 0: `n1` if `D` is 1, `n3` if `D` is 0. That sets `Q` to `D`. The 0 also holds the other two latches, so they ignore `D` until `CLK` falls again.

1. Double-click the `BENCH` to work inside it.
2. Place toggles `D` and `CLK` in a column on the left, and `BIT LIGHT`s `Q` and `/Q` on the right.
3. Place three `SRLATCH`s and an `AND`, and wire them as the drawing shows.

Do these in order, starting with both toggles at 0. If `Q` starts at 1, first set `CLK` to 1 and back to 0 to load the 0 from `D`. `/Q` is always the opposite of `Q`.

| Do | Q |
|---|---|
| `D` = 1 | 0 |
| `CLK` = 1 (rising edge) | 1 |
| `D` = 0 | 1 (holds while `CLK` is 1) |
| `CLK` = 0 | 1 |
| `D` = 1, then `D` = 0 | 1 (holds while `CLK` is 0) |
| `CLK` = 1 (rising edge) | 0 |
| `D` = 1 | 0 |
| `CLK` = 0 | 0 |
| `CLK` = 1 (rising edge) | 1 |

Make the chip `DFF`, then clear the bench. A flip-flop has no truth table, since its output depends on what it holds, so the `CREATE COMPONENT` window has none to check.

## Registers

A **register** is a row of flip-flops sharing one clock, storing a number. The course writes them without naming them: `>>1$num` means "`$num` one cycle ago", and the tool puts a register there.

### `REG8`

1. Place an `8-BIT NUMBER DIAL` named `D` and a `TOGGLE` named `CLK` in a column on the left, and an `8-BIT NUMBER SCREEN` named `Q` on the right.
2. An `8-BIT SPLITTER` on `D`, and one joining eight bits into `Q`.
3. Eight `DFF`s in a column, for bits 0 to 7. Each takes its bit of `D` on its `D` and `CLK` on its `CLK`, and its `Q` goes to its bit of the `Q` splitter.

| Do | Q |
|---|---|
| `D` = `3C`, `CLK` = 1 | `3C` |
| `D` = `C3` | `3C` |
| `CLK` = 0, then `CLK` = 1 | `C3` |
| `D` = `A5`, `CLK` = 0 | `C3` |
| `CLK` = 1 | `A5` |

Make the chip `REG8`, then clear the bench.

### `REG32`

1. A `32-BIT NUMBER DIAL` named `D` and a `TOGGLE` named `CLK` on the left, and a `32-BIT NUMBER SCREEN` named `Q` on the right.
2. A `32-BIT SPLITTER` on `D`, into four bytes, and one joining four bytes into `Q`.
3. Four `REG8`s, one per byte, all with `CLK` on their `CLK`.

| Do | Q |
|---|---|
| `D` = `01234567`, `CLK` = 1 | `01234567` |
| `D` = `FEDCBA98` | `01234567` |
| `CLK` = 0, then `CLK` = 1 | `FEDCBA98` |

Make the chip `REG32`, then clear the bench.

A register chip holds only flip-flops that each feed their own outputs, never one flip-flop feeding another inside the same chip. The game's fast simulator can't run a chip in which one flip-flop feeds another. It can run register chips that feed each other, though, on a board or inside another chip, as in the Fibonacci circuit below.

## Reset

A flip-flop's value when the game starts is not something to rely on, so every circuit with state needs a way to get to a known state: a **reset**. The course's reset is a mux in front of the first register. While the reset signal is 1, reset-connected components will load default values on a rising clock edge. When the reset signal is 0, the circuit operates normally.

Reset in this guide works the same way: a mux chooses the reset value, and the clock loads it. A reset that only acts on a clock edge is called **synchronous**.

### Fibonacci on the bench

![The course's Fibonacci circuit: two flip-flops in a row, their outputs added, and a mux that picks 1 instead of the sum while $reset is 1](images/fib.png)

The course's [first sequential example](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#sequential-logic-example-and-reset) computes the Fibonacci sequence, where each number is the sum of the two before it: 1, 1, 2, 3, 5, 8, 13, and so on. Two registers hold the last two numbers, and an adder makes the next one:

`$num[31:0] = $reset ? 1 : (>>1$num + >>2$num);`

1. Place a `CLOCK`, a `TOGGLE` named `RST`, and a `32-BIT NUMBER DIAL` named `1`, set to `1`, on the left. Change it to `FIXED` on its card. On the right, a `32-BIT NUMBER SCREEN` named `NUM`.
2. A `REG32` with the clock on its `CLK`. Its `Q` is the course's `>>1$num`.
3. A second `REG32`, with the first one's `Q` on its `D`, and the clock on its `CLK`. Its `Q` is the course's `>>2$num`.
4. An `ADD32` with the two registers' `Q`s on its `A` and `B`.
5. A `MUX2X32`: the `ADD32`'s `SUM` on `I0`, the dial on `I1`, and `RST` on `S`. Its `OUT` is `$num`: wire it to `NUM` and to the first register's `D`.

Turn `RST` on and step the clock four times, for two rising edges, to load `1` into both registers. `NUM` shows `1`, and so do both registers. Turn `RST` off: `NUM` shows `2`, the sum of the two 1s. Then every two steps show the next number:

| Steps | `NUM` |
|---|---|
| (`RST` off) | `2` |
| 2 | `3` |
| 4 | `5` |
| 6 | `8` |
| 8 | `D` |
| 10 | `15` |
| 12 | `22` |
| 14 | `37` |
| 16 | `59` |
| 18 | `90` |
| 20 | `E9` |

The screen shows hexadecimal: `D` is 13, `15` is 21, `22` is 34. Click the clock once it has stepped: its card should say `PATH FAST`. If it says `PATH SLOW`, its `WHY SLOW?` button says why.

Click `PLAY` in the clock card and `NUM` will count up the Fibonacci numbers all the way to the 32-bit limit, at which point the addition will overflow. It will keep adding, but only showing the bottom 32 bits of each number.

A small challenge at this point would be to figure out how to get it to reset to 1+1 when it overflows. Hints: you need another `MUX2X32`, an `OR` gate, and new connections to `1`, the `ADD32`'s `CO`, and `RST`.

Make the chip `FIBONACCI`. The guide doesn't use this again, but you can revisit to improve or examine it later.

Clear the bench.

## The general picture

The course's "[Concept: Generalization of Sequential Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#concept-generalization-of-sequential-logic)" section draws it this way:

![The course's generalized sequential circuit: combinational logic computing the next state from the current state and inputs, and flip-flops that make the next state the current state at each clock edge](images/Generalized_sequential_circuit.png)

Every sequential circuit, the CPU included, has this shape: flip-flops hold the current state, combinational logic computes the next state from it, and each rising edge makes the next state current. The CPU's state is its program counter, the register file, and memory. Everything else in it is combinational logic of the kind the earlier chapters built.

This chapter finishes the course's [Chapter 2](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#chapter-2-digital-logic). Its last two labs aren't built here. The [Counter](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-counter) comes back as the CPU's program counter, which you'll build later. The [Recirculating Calculator](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-recirculating-calculator) is the calculator with a register around it, like the Fibonacci circuit, and the CPU doesn't use it.
