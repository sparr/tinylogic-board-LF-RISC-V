# The plan and the harness

The parts are built. This chapter starts the course's [Chapter 4](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#chapter-4-risc-v-subset-cpu), which builds a CPU that runs one program: it adds the numbers 1 to 9. The next four chapters add the CPU one block at a time, and the program runs to the end in the last of them. This chapter lays out the plan and sets up the board the CPU sits on: a clock, a reset, and the instruction memory with the program in it.

## The plan

![The course's block diagram of the CPU: PC logic, instruction memory, decode, register file read, ALU, register file write, and data memory, with the instruction flowing from one to the next](images/CPU.png)

The course's [CPU Microarchitecture and Implementation Plan](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#cpu-microarchitecture-and-implementation-plan) follows one instruction through the CPU:

1. **PC logic.** The program counter, `PC`, holds the address of the instruction to run. Usually it moves on to the next one; a branch or a jump sends it somewhere else.
2. **Fetch.** The instruction memory gives the instruction at the address in `PC`.
3. **Decode.** The instruction is split into its fields: which registers it reads, which it writes, which operation, and a number built into the instruction (the **immediate**).
4. **Register file read.** The register file holds the CPU's 32 registers, `x0` to `x31`. The instruction's two source registers are read from it.
5. **ALU.** The arithmetic logic unit works out the result: a sum, a difference, and so on. It is a more advanced form of the [calculator](calculator.md) you already built.
6. **Register file write.** The result is written into the instruction's destination register.
7. **Data memory.** Loads and stores read and write it. The sum program doesn't need it, so it comes in the course's Chapter 5.

This CPU does all of that in one clock cycle: each rising edge of the clock finishes one instruction and starts the next. The only state it keeps is the `PC`, the registers in the register file, and the memories. Everything between them is combinational logic, the kind built in the earlier chapters.

| Block | Chapter | Built from |
|---|---|---|
| PC logic and fetch | [PC and fetch](fetch.md) | a `REGISTER FILE 32X32` part, an `ADD32`, `MUX2X32`s, and a `ROM` part |
| Decode | [Decode](decode.md) | new matching chips, splitters, and `MUX2X32`s |
| Register file, ALU, and write-back | [The register file and the first ALU](regfile.md) | the game's `REGISTER FILE 32X32` part, an `ADD32`, and gates |
| Branches | [Branches](branches.md) | a `SUB32`, gates, an `ADD32`, and a `MUX2X32` |

## The main board

The CPU is built on the project's main board, not on the bench. Each new chip is still made on the bench first, then placed on the main board. Clear the bench before you start, and clear it again after each chip is made, so nothing on it is running while you test the CPU.

The course names every signal, such as `$pc` and `$instr`. On the main board, each of those names will be a **tag**. An invisible wire connects every tag with the same name. A part's output goes to a tag, and every input that needs that signal gets a tag with the same name. This reduces wiring complexity and makes it easy to build self-contained blocks of components without needing to consider where they sit relative to other components.

| Part | Carries |
|---|---|
| `TAG` | one bit |
| `8-BIT TAG` | an 8-bit bus |
| `32-BIT TAG` | a 32-bit bus |

Name a tag on its card, the same way as a toggle. The card's `WIRES` row sets its width to 1, 2, 4, 8, 16, 32, or 64 bits, and the part's name changes to match, so any tag can become any of these. The CPU only needs these three widths. Register numbers are 5 bits, and travel on 8-bit tags to match the register file's 8-bit register pins.

The main board has three areas, from left to right:

- **Controls:** the parts you work by hand, such as the clock and `RST`.
- **Monitor:** every screen and light that watches the CPU, each on a tag. Most step tables in the chapters ahead are read from here.
- **The CPU:** the blocks themselves, wired to each other and to tags.

Leave plenty of space between parts. Each chapter adds to the board, and the branch logic in the last one goes in front of the reset at the start of the `PC` logic.

## Clock and reset

1. In the controls area, place a `CLOCK` and a `TAG` named `CLK`. Wire the clock to the tag.
2. Below it, place a `TOGGLE` named `RST` and a `TAG` named `RST`, and wire them together.

`RST` is the course's `$reset`. As in [Flip-flops](flipflops.md), it is **synchronous**: while it is on, each rising edge of the clock puts the CPU back to its start, and it does nothing between edges.

## The instruction memory

![The course's block diagram with the instruction memory in dark blue](images/rv_imem.png)

In the course's block diagrams from here on, what the chapter adds is dark blue with a dark outline, what is already built is light blue, and what is still to come is gray.

The course's instruction memory is a library macro, `READONLY_MEM`, that the program "is magically populated into". The game has a part that does the same: a `ROM`. Its pins are marked `A` and `Q` on the part; hover over one to see its full name, `ADDRESS` or `DATA OUT`. Its `DATA OUT` shows the word at `ADDRESS` right away, with no clock, and nothing on the board can write to it. Its contents come from its card, where the game's own assembler turns a RISC-V program into the numbers the CPU will read.

1. Place a `ROM 64KX32` named `IMEM`, the course's name for it. A memory's name is set on its card like any other, but isn't drawn on the part.
2. On its card, set `WORDS` to 256, and leave `BITS` at 32. That is 1 KB, room for 256 instructions, which is more than any program in the course needs. Its `ADDRESS` is now 8 bits wide.
3. On its card, press `EDIT MEMORY`. The editor opens on the `HEX` tab. Click `ASM` at the top, or press `Ctrl+Tab`.
4. The box next to the tabs says which instruction set you are writing in. Click it and pick `RISC-V RV32IM`.
5. Type the program:

```
# Sum 1 to 9
# Program to test RV32I
# Registers:
# x0: always zero per the RV spec
# x12: 10, the value to end the loop
# x13: loops from 1 to 10
# x14: the accumulated sum
        addi x14, x0, 0       # the sum starts at 0
        addi x12, x0, 10      # stop when the loop counter reaches 10
        addi x13, x0, 1       # start the loop counter at 1
loop:   add  x14, x13, x14    # add the loop counter to the sum
        addi x13, x13, 1      # increment the loop counter
        blt  x13, x12, loop   # jump to loop: if the new loop counter is less than 10
        addi x30, x14, -44    # subtract 44 from sum, x30 is 1 iff sum is the expected 45
done:   bge  x0, x0, done     # loop here, forever
```

6. Press `Ctrl+Enter`, or click `WRITE`. The bottom line changes to `IN MEMORY`.

This is the course's own test program, from its [starting-point code](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core/blob/main/risc-v_shell.tlv). The course writes the branch offset and negative constant by hand in binary. The game's assembler works them out for you, producing the same `0b1111111111000` (-8) for the loop and `0b111111010100` (-44) for the addition.

Click `HEX` to see what the assembler wrote. Each instruction is 32 bits, so with 32-bit words each one fills one word: word 0 holds the first instruction, word 1 the second, and so on.

| Word | Offset | Hex | Instruction |
|---|---|---|---|
| 0 | `00` | `00000713` | `addi x14, x0, 0` |
| 1 | `04` | `00A00613` | `addi x12, x0, 10` |
| 2 | `08` | `00100693` | `addi x13, x0, 1` |
| 3 | `0C` | `00E68733` | `add x14, x13, x14` |
| 4 | `10` | `00168693` | `addi x13, x13, 1` |
| 5 | `14` | `FEC6CCE3` | `blt x13, x12, loop` |
| 6 | `18` | `FD470F13` | `addi x30, x14, -44` |
| 7 | `1C` | `00005063` | `bge x0, x0, done` |

RISC-V counts addresses in bytes, and each instruction is 4 bytes, so the instruction in word n is at address 4n. The listing in the `ASM` tab shows those byte addresses. The next chapter turns the `PC`'s byte address into the word number the `ROM` needs.

Press `Esc` to close the editor. The program is saved with the project.

## Tagging the instruction memory

The instruction leaves the `ROM` on a tag, `INSTR`, the course's `$instr`, which most of the CPU reads. The word number going in comes from a dial in the controls area for now, so it also travels on a tag; the next chapter replaces the dial and both tags with a chip wired straight to the `ROM`.

1. An `8-BIT TAG` named `IMEM_ADDR` on the `ROM`'s `ADDRESS`, for now.
2. The `ROM`'s `DATA OUT` to a `32-BIT TAG` named `INSTR`.
3. In the monitor area, a `32-BIT NUMBER SCREEN` named `INSTR`, set to `HEX`, on an `INSTR` tag.

Until the next chapter gives the CPU a `PC`, read the program by hand:

1. In the controls area, below `RST`, an `8-BIT NUMBER DIAL` named `WORD`, wired to an `IMEM_ADDR` tag.
2. Turn `WORD` from 0 to 8. `INSTR` shows each word of the table above, then `00000000` past the end of the program.

`INSTR` changes as soon as `WORD` does, with no clock: a `ROM` reads right away. Leave the dial for now.
