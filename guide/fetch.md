# PC and fetch

This chapter builds the first two blocks of the plan from [The plan and the harness](harness.md): the course's [PC Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#pc-logic), which keeps track of which instruction to run, and its [Instruction Memory](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#instruction-memory) hookup, which fetches that instruction. At the end, the screens on the main board step through the program one instruction at a time.

| Chip | Function | Built from |
|---|---|---|
| `WORDADDR` | the word number, bits 9 to 2, of a 32-bit byte address | splitters |

## The PC

![The course's block diagram with the PC logic in dark blue](images/rv_pc.png)

The program counter, `PC`, is the address of the instruction the CPU is running. Instructions are 4 bytes long and the `PC` counts bytes, so to go to the next instruction it adds 4. The course writes it like this:

```
$next_pc[31:0] = $reset ? 32'b0 : $pc + 32'd4;
$pc[31:0] = >>1$next_pc;
```

![The course's initial PC logic: a flip-flop holding $pc, an adder making $pc + 4, and a mux that picks 0 while $reset is 1](images/pc_inc.png)

This is the course's [Counter](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-counter) lab, counting by 4 instead of 1: a register, an adder that feeds it its own value plus 4, and a mux that picks 0 while `RST` is on.

You already built a 32-bit register, the `REG32`. You could use it here to store the current value of the counter. However, flip flops are some of the slower circuits to simulate in Tiny Logic, and you add 32 of them to the circuit for every register chip. To keep the simulation running efficiently as your computer gets more complex, you should switch to using the built-in `REGISTER FILE` part.

Two tricks keep the loop small:

- **A mux input with nothing wired to it reads 0**, so the reset value needs no constant.
- **A number dial on the main board is a constant.** It isn't inside a chip, so it never becomes a pin.

The loop is three parts wired to each other, so it uses direct wires. It runs left to right, and only the `PC` leaves it, on a tag at the far right. On the main board:

1. On the left, a `32-BIT NUMBER DIAL` named `B`, set to `4`, and an `ADD32` with the dial on its `B`.
2. To its right, leaving a gap, a `MUX2X32` with the `ADD32`'s `SUM` on `I0`, nothing on `I1`, and an `RST` tag on `S`.
3. To its right, a `REGISTER FILE 32X32` named `PC_REG`. On its card, set `REG 0` to `LIKE THE REST`, since otherwise register 0 always reads 0. Leave its three register-number pins, `WRITE REGISTER`, `READ REGISTER 1`, and `READ REGISTER 2`, unwired so it only ever writes or reads its first register.
4. The mux's `OUT` goes to its `DATA IN`, a `CLK` tag to its `CLOCK`, and a `TOGGLE` named `1`, set to `1`, to its `WRITE`, so it takes a new value on every rising edge.
5. Its `REGISTER 1` goes back to the `ADD32`'s `A`, and on to a `32-BIT TAG` named `PC` at the far right.
6. In the monitor area, a `32-BIT NUMBER SCREEN` named `PC`, on a `PC` tag.

The gap between the `ADD32` and the `MUX2X32` is for the [Branches](branches.md) chapter, which puts another mux on that wire.

Test it. Each "step twice" is two steps of the clock, one cycle.

| Do | `PC` |
|---|---|
| `RST` on, step twice | `00000000` |
| `RST` off | `00000000` |
| step twice | `00000004` |
| step twice | `00000008` |
| step twice | `0000000C` |
| `RST` on, step twice | `00000000` |
| `RST` off, step twice | `00000004` |

## `WORDADDR`

The `PC` counts bytes, but the `ROM` counts words: the instruction at address `0C` is in word 3. Dividing by 4 drops the two lowest bits, which are always 0 for an instruction address. The `ROM`'s `ADDRESS` is 8 bits wide, so it takes bits 2 to 9 of the `PC`. The course's `READONLY_MEM` does the same inside the macro.

1. Double-click the `BENCH` to work inside it.
2. Place a `32-BIT NUMBER DIAL` named `A` on the left, and an `8-BIT NUMBER SCREEN` named `ADDR` on the right.
3. A `32-BIT SPLITTER` on `A`, set to `PINS OF 1` on its card. `PINS OF` is how many wires each pin carries, so this gives one pin per bit, labeled with the bit's place value: `1`, `2`, `4`, and so on.
4. An `8-BIT SPLITTER`, flipped with `FLIP F` on its card so it joins eight wires into a bus, into `ADDR`.
5. Wire the splitter's bits 2 to 9 (`4` to `512`) to the joiner's bits 0 to 7 (`1` to `128`) with bulk wiring: `Shift+W`, a box around those eight pins of the splitter, a box around the joiner's eight inputs, and `Enter`.

| `A` | `ADDR` |
|---|---|
| `00000000` | `00` |
| `00000004` | `01` |
| `0000001C` | `07` |
| `00000007` | `01` |
| `000003FC` | `FF` |
| `00000400` | `00` |
| `FFFFFFFF` | `FF` |

Bits 0 and 1 don't matter, and neither do bits 10 and up: address `400` is past the end of a 256-word memory, so it wraps around to word 0.

Make the chip `WORDADDR`, then clear the bench.

## Fetch

![The course's instruction memory hookup: $pc into the memory's address, and $instr out of its data](images/fetch.png)

The course fetches with one line, `` `READONLY_MEM($pc, $$instr[31:0]) ``: the `PC` in, the instruction out.

On the main board:

1. Delete the `WORD` dial from [The plan and the harness](harness.md), and both `IMEM_ADDR` tags: the one on the dial and the one on the `ROM`'s `ADDRESS`. Nothing else uses the word address, so it needs no tag.
2. A `WORDADDR` just left of the `ROM`, with a `PC` tag on its `A` and its `ADDR` wired to the `ROM`'s `ADDRESS`.

Now the screens step through the program from [The plan and the harness](harness.md). There are no branches yet, so the `PC` runs straight past the end of the program, where the memory holds zeros.

| Do | `PC` | `INSTR` | |
|---|---|---|---|
| `RST` on, step twice | `00000000` | `00000713` | `addi x14, x0, 0` |
| `RST` off, step twice | `00000004` | `00A00613` | `addi x12, x0, 10` |
| step twice | `00000008` | `00100693` | `addi x13, x0, 1` |
| step twice | `0000000C` | `00E68733` | `add x14, x13, x14` |
| step twice | `00000010` | `00168693` | `addi x13, x13, 1` |
| step twice | `00000014` | `FEC6CCE3` | `blt x13, x12, loop` |
| step twice | `00000018` | `FD470F13` | `addi x30, x14, -44` |
| step twice | `0000001C` | `00005063` | `bge x0, x0, done` |
| step twice | `00000020` | `00000000` | |
| step twice | `00000024` | `00000000` | |

While you step the clock, its card should say `PATH FAST`.