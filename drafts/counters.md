# Counters and feedback

This chapter does the course's last two [Chapter 2](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#chapter-2-digital-logic) labs: a [Counter](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-counter), and the calculator from [calculator.md](calculator.md) turned into a [Recirculating Calculator](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-recirculating-calculator) that keeps its result. Both are a register whose next value is computed from its own current value. The CPU's program counter that you will build later uses the same idea.

## The counter

![The course's counter circuit: the flip-flop's output plus 1, through a mux that picks 0 while $reset is 1, back into the flip-flop](images/Counter_circuit.png)

The course's counter starts at 0 after reset and adds 1 every cycle:

`$cnt[15:0] = $reset ? 16'b0 : >>1$cnt + 16'b1;`

The course's counter is 16 bits wide. This one is 32, because that is the register and adder size this guide has built.

Two tricks keep it small:

- **Adding 1 without a constant 32-bit 1 input.** An `ADD32` adds `A`, `B`, and `CI`. Leave `B` unwired, which reads as 0, and put a 1 on `CI`: the sum is `A + 1`.
- **Resetting to 0 without a constant 32-bit 0 input.** A disconnected wire of any width reads as `0`.

1. Double-click the `BENCH` to work inside it.
2. Place a `CLOCK` and a `TOGGLE` named `RST` on the left, and a `32-BIT NUMBER SCREEN` named `CNT` on the right.
3. A `TOGGLE` named `1`, switched on, and set to **fixed** on its card. A fixed toggle is a constant: it keeps its setting and does not become one of the chip's input pins.
4. A `REG32` with the clock on its `CLK`. Its `Q` is `>>1$cnt`. Leave its `D` for step 7.
5. An `ADD32`: the register's `Q` on `A`, nothing on `B`, and the `1` toggle on `CI`.
6. A `MUX2X32`: the `ADD32`'s `SUM` on `I0`, nothing on `I1`, and `RST` on `S`.
7. The `MUX2X32`'s `OUT` is `$cnt`: wire it to `CNT` and to the register's `D`.

| Do | `CNT` |
|---|---|
| `RST` on, step the clock twice | `0` |
| `RST` off | `1` |
| step twice | `2` |
| step twice | `3` |
| step twice | `4` |

`CNT` shows `$cnt`, the value the register will load at the next edge, which is why it reads 1 before the first rising edge after reset.

Now run the clock instead of stepping it, and turn its speed up. Click the clock and check that its card says `PATH FAST`: at its top speed, the fast simulator runs a counter like this far faster than the screen can show.

Clear the bench.

## The recirculating calculator

![The course's recirculating calculator: the calculator's output goes through a mux that picks 0 while $reset is 1, into a flip-flop whose output is $val1](images/Sequential_calculator_circuit.png)

An old-style pocket calculator keeps its last result and uses it as the first number in the next calculation: type "+ 3" and it adds 3 to what it shows. The course's lab makes its calculator work that way. `$val1` becomes the previous `$out`, and a reset sets `$out` to 0:

- `$val1[31:0] = >>1$out;`
- `$out` = `$reset ? 0 :` the calculator's result.

1. Place a `CLOCK`, a `TOGGLE` named `RST`, a `32-BIT NUMBER DIAL` named `VAL2`, and a `4-BIT NUMBER DIAL` named `OP` on the left, and a `32-BIT NUMBER SCREEN` named `OUT` on the right.
2. A `REG32` with the clock on its `CLK`. Its `Q` is `$val1`. Leave its `D` for step 5.
3. A `CALC`: the register's `Q` on `VAL1`, and `VAL2` and `OP` on its `VAL2` and `OP`.
4. A `MUX2X32`: the `CALC`'s `OUT` on `I0`, nothing on `I1`, and `RST` on `S`.
5. The `MUX2X32`'s `OUT` is `$out`: wire it to the `OUT` screen and to the register's `D`.

Do these in order. Each "step twice" is one clock cycle.

| Do | `OUT` |
|---|---|
| `OP` = 0, `VAL2` = `3`, `RST` on, step twice | `00000000` |
| `RST` off | `00000003` |
| step twice | `00000006` |
| step twice | `00000009` |
| step twice | `0000000C` |
| `OP` = 1, `VAL2` = `5` | `00000007` |
| step twice | `00000002` |
| step twice | `FFFFFFFD` |
| `OP` = 3, `VAL2` = `F` | `FFFFFFF2` |
| step twice | `FFFFFFFD` |
| step twice | `FFFFFFF2` |
| `OP` = 2, `VAL2` = `6` | `00000004` |

Changing `OP` or `VAL2` changes `OUT` at once, because the calculator is combinational, but the register only takes the new value at the next rising edge. Subtracting past 0 wraps around to `FFFFFFFD`, which is -3 in two's complement, as the course's lab notes. `XOR` with `F` flips the low four bits each step.

Clear the bench. That finishes the course's [Chapter 2](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#chapter-2-digital-logic): you have gates, arithmetic, multiplexers, and registers, which is everything the CPU is made of apart from its memories.
