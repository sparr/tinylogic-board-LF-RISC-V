# Building a RISC-V CPU Core, in Tiny Logic

With this guide you will build a working 32-bit CPU in [Tiny Logic](https://whoismuzzy.itch.io/tinylogic), starting from single transistors. It is based on [Building a RISC-V CPU Core](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course) (LFD111x) by Steve Hoover of Redwood EDA, offered by the Linux Foundation and RISC-V International. The finished CPU runs real RISC-V programs that you write with the game's own assembler or compile outside the game.

The course was written for Makerchip, which compiles a hardware description language (TL-Verilog) into gates. This guide keeps the course's order and its labs, and adds chapters that build the necessary low-level parts: logic gates, arithmetic circuits, multiplexers, flip-flops, and more. Where the course would just write `$sum = $a + $b`, you're going to build an adder and all of its sub-components first.

You do not need the course to follow this guide, but it helps to read the matching part of it alongside: each chapter here links to the relevant course chapters.

## Chapters

1. [Setup](setup.md): the project, the `BENCH` chip you build everything temporary in, and conventions.

Course [Chapter 2, Digital Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#chapter-2-digital-logic):

2. [Gates](gates.md): learn about CMOS transistors and build the fifteen gate chips that you will use to build everything else. Course labs: [Inverter](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-inverter), [Logic Gates](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-logic-gates).
3. [Adders](adders.md): addition, starting with a half adder, then the full adder from the course, up to a 32-bit adder, and then subtraction. Course labs: [Logic Gates](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-logic-gates), [Arithmetic operators](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-arithmetic-operators).
4. [Multiplexers](mux.md): choose between inputs, from 1 to 32 bits wide. Course: [Multiplexers](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#multiplexers).
5. [The calculator](calculator.md): use the parts so far to build a simple four-operation calculator. Course labs: [Calculator](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-calculator), [Calculator Stimulus](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-calculator-stimulus), [Visual Debug](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-visual-debug).
6. [Flip-flops](flipflops.md): build storage that changes once per clock tick, registers, reset, and a Fibonacci sequence generator. Course: [Sequential Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#sequential-logic).

Course [Chapter 4, RISC-V-Subset CPU](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#chapter-4-risc-v-subset-cpu):

7. [The plan and the harness](harness.md): the course's plan for the CPU, and the board it sits on: the clock, reset, and the instruction memory with the course's test program.
8. [PC and fetch](fetch.md): the program counter and instruction memory. The program counter is the course's [Counter](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-counter) lab, counting by 4.
9. [Decode](decode.md): instruction types, fields, the immediate, and which instruction it is.
10. [The register file and the first ALU](regfile.md): reading registers, `addi` and `add`, and writing the result back.
11. [Branches](branches.md): the six conditional branches; the CPU adds 1 to 9.

Course [Chapter 5, Completing Your RISC-V CPU](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#chapter-5-completing-your-risc-v-cpu):

12. [The rest of the decode](decode2.md): the course's test program, and decoding by `funct3`.
13. [The full ALU](alu.md): shifters, comparisons, and every operation the CPU runs.
14. [Jumps](jumps.md): `jal` and `jalr`, and a function call.
15. [Loads, stores, and data memory](memory.md): the CPU passes the course's test program.

Beyond the course:

16. [Peripherals](peripherals.md): memory-mapped I/O: a number screen, a text screen, a dial, and the keyboard.
17. [Speed](speed.md): the fast path, the CPU at full speed, and what sets the limit.
18. [Bytes and halfwords](bytes.md): `lb`, `lh`, `lbu`, `lhu`, `sb`, and `sh`, with byte writes in `DMEM`.
19. [Halting](halt.md): `ecall`, `ebreak`, and errors stop the CPU, which then runs all of RV32I.
20. [Compiled programs](compiled.md): C, compiled with Clang, running on your CPU.

Chapters 16 to 20 are drafts, not yet built in the game.
