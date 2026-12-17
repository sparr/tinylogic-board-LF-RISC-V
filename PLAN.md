# The LF RISC-V course core in Tiny Logic: plan (draft)

Goal: a guide a person can follow in the game, with no mods, that takes the Linux Foundation course "Building a RISC-V CPU Core" (LFD111x) from transistors to a working single-cycle RV32I core, testing each piece on its own and then together, and ending with the core running programs written in the game's assembler, with the game's peripherals for input and output. Text first, with diagrams and screenshots; video and audio later where they help.

Started 2026-12-13.

## Sources

`reference/` holds both repositories as git submodules (commits as of 2026-12-13):

- `LF-Building-a-RISC-V-CPU-Core` (`8d2946f`, Unlicense): the starting code `risc-v_shell.tlv`, its library `lib/risc-v_shell_lib.tlv` (register file and data memory macros, the visualization, the test bench, and both test programs), and `lib/riscv.svg`, the diagram of the finished core with every signal's expression in its tooltips. The reference solution itself is hidden (`LF_workshop_solutions.private.tlv`); the diagram stands in for it.
- `LF-Building-a-RISC-V-CPU-Core-Course` (`107f502`, CC0): the course text `course.md`, its figures `images/`, and solution videos `videos/`. `course.md` is interleaved with `<!-- -->` blocks from an LLM run through the course; strip them to read it.

Both licenses allow copying the course's text, figures, and code into the guide, with or without credit. Before publishing, a top-level `README.md` for the project gives the license and the acknowledgements: Steve Hoover, Redwood EDA, the Linux Foundation, and RISC-V International for the course, and which of the guide's figures come from it. The guide's own pages keep only short per-figure credits.

## The course

Chapters 1 and 3 are the Makerchip IDE and RISC-V background; there is nothing to build. The labs:

| Course | Lab | What it builds |
|---|---|---|
| 2 | Inverter, Logic Gates | `NOT`, `AND`, `OR`, `XOR`, `NAND`, `NOR`, `XNOR`; a full adder from gates |
| 2 | Arithmetic operators | vectors and `+`, `-`, comparisons; the ripple-carry adder as a figure |
| 2 | Calculator | `+`, `-`, `*`, `/` on two 32-bit values, picked by a 4-way mux on `$op[1:0]` |
| 2 | Counter | a 16-bit counter with reset (after the Fibonacci example); built in the guide as the PC |
| 2 | Recirculating Calculator | the calculator's result fed back as its first operand, reset to 0; intentionally skipped |
| 4 | `PC` | `$pc`, `$next_pc = $reset ? 0 : $pc + 4` |
| 4 | `IMEM` | instruction memory read by `$pc` |
| 4 | `INSTR_TYPE`, `FIELDS`, `IMM`, `SUBSET_INSTRS` | type decode, fields and their `_valid`s, the immediate, `$dec_bits` and `$is_beq`, `$is_add`, ... |
| 4 | `RF_MACRO`, `RF_READ` | register file, two reads into `$src1_value`, `$src2_value` |
| 4 | `SUBSET_ALU`, `RF_WRITE` | `addi`, `add`; write-back, never to x0 |
| 4 | `TAKEN_BR`, `BR_REDIR`, `TB` | branch conditions, `$br_tgt_pc`, the PC mux; the sum 1 to 9 program passes |
| 5 | `TEST_PROG`, `ALL_INSTRS`, `FULL_ALU` | the one-of-each test program, the rest of the decode, `$sltu_rslt`, `$sra_rslt`, ..., the full `$result` mux |
| 5 | `JUMP` | `$jalr_tgt_pc`; `jal` and `jalr` in the PC mux |
| 5 | `LD_ST_ADDR`, `DMEM`, `LD_DATA`, `DONE` | address through the ALU, data memory, `$ld_data` into write-back; x5 to x30 all 1 |

The mnemonics are the course's own names for its solution checkpoints (`risc-v_solutions.tlv`). The finished core is single-cycle (one instruction per clock), and its only flip-flops are the 32 of the PC. Loads and stores are words only (`lb`, `lh`, `lbu`, `lhu` act as `lw`, `sb` and `sh` as `sw`), and `fence`, `ecall`, and `ebreak` are not decoded, so they do nothing. That is correct for `fence` on a core that makes one memory access at a time, in program order, so the core runs 32 of RV32I's 40 instructions: the other 8 are `ecall`, `ebreak`, and the 6 byte and halfword loads and stores. The course counts 47, from an older edition of the spec that also had the six CSR instructions and `fence.i`, now the Zicsr and Zifencei extensions, which this core does not target.

## How the course maps onto the game

The course writes expressions and lets a synthesis tool make gates. The game has no gates until you make them, so every operator the course writes in one line (`+`, `<`, `>>`, `==?`, `? :`) becomes a chip the guide builds first. That is the real addition this project makes to the course: the course's own chapters stay in order, and between them come the chapters that build the parts each lab needs.

| Course operator | Chip in the game | Built in |
|---|---|---|
| `!`, `&`, `\|`, `^` | gate chips from transistors | Gates |
| `+`, `-` | full adder, 4-, 8-, 32-bit adders; subtract as add of the inverted operand plus 1 | Adders |
| `? :` | `MUX2` and wide versions, and a priority chain for long `? :` chains | Multiplexers |
| `==`, `!=`, `==?` | equality and pattern-match chips (XNOR per bit, then AND) | Decode, Branches |
| `<`, `>=` (unsigned and signed) | from the subtractor's carry out and the sign bits | Branches |
| `<<`, `>>`, `>>` with sign | 32-bit barrel shifter, five stages of `MUX2X32` | ALU |
| `>>1$x` | the edge-triggered flip-flop `DFF`, registers, synchronous reset | Flip-flops |
| `m4+rf`, `READONLY_MEM`, `m4+dmem` | the game's `register file 32x32` and memory parts | CPU chapters |

The course's calculator multiplies and divides. A gate-level 32-bit multiplier is several thousand gates and a divider more, and the core never uses either. The game version of the calculator lab uses four operations the core does need (proposed: `+`, `-`, `AND`, `XOR`), so the calculator's pieces become ALU pieces later.

## Workflow: the bench chip

Every chip is prototyped and made inside a chip named `BENCH`, never on the main board (decided 2026-12-14). Benches on the main board collided with the main board's tags as soon as it had real contents (an earlier attempt), and benches need tags: anything that becomes a chip, up to the whole ALU, is built and tested on a bench first. What Sparr confirmed in the game:

- `C` works inside a chip, and leaves the parts on that chip's board, so the bench can be edited and made into the next chip (the gate build order depends on this).
- A chip may mix electrical parts (power, ground, resistors, transistors) with memory and other state; the game only refuses to run it on the fast simulator.

Rules:

- One `BENCH` on the main board. Dive into it to work, make chips there, and clear it at the end of each piece of work.
- Nothing is done on the main board while the bench is not cleared. A bench with transistors or test parts may put the main board on the slow simulator, and it is not tested there.
- Tags inside the bench do not join tags on the main board (confirmed with the CMOS test, below).
- One project throughout: moving chips between projects is too much work.

### CMOS test (2026-12-14)

`lab/cmos/` (run with `$TL_TOOLS/run-mod.sh` and a hook, not in this repository, that names chips and photographs the clock card; suite 2 with config `{"suite": 2}` on the project suite 1 saved):

- CMOS `NOT`, `NAND`, `NOR`, and `NAND3` from `P-MOSFET` pull-ups and `N-MOSFET` pull-downs, with no resistor, give the right truth tables loose and as chips; the chips do not remember.
- Pin names: `N-MOSFET` `GATE (CONTROL)` 0, `DRAIN (TOP, IN)` 1, `SOURCE (BOTTOM, OUT)` 2; `P-MOSFET` `GATE (CONTROL)` 0, `SOURCE (TOP, FROM +)` 1, `DRAIN (BOTTOM, OUT)` 2.
- The six-NAND flip-flop of `CNAND` and `CNAND3` chips, loose on a board, is correct but SLOW: "a remembering chip whose edges depend on gate timing: in a loop of CNAND". Made into a chip (`CDFF`, remembers) it is FAST and correct, taking `D` on rising edges and ignoring changes before falling ones. So the guide makes the flip-flop a chip before anything uses it.
- Tags inside a chip do not join tags of the same name on the board around it, in either direction.

Controls Sparr confirmed: `Ctrl+D` duplicates a selection just below and right of it; `Ctrl+C` copies it to the clipboard and `Ctrl+V` pastes at the mouse cursor. Double-click steps into a chip, `Esc` back out (from the game's own hints).

## Ground rules

What keeps a board correct and on the fast simulator:

- **State only in edge-triggered flip-flops** (`DFF`, the six-NAND 7474 design), all on one rising clock. No latches, no gated clocks: a load enable is a `MUX2` feeding `Q` back.
- **No flip-flop feeding another inside one chip.** Registers are chips whose flip-flops feed only themselves; logic between registers is in chips with no memory; they meet on a board. The course core is almost all logic: only the PC (and the counter and calculator labs) holds state.
- **Transistors only inside gate chips.** Everything above the gates is made of gate chips, so the fast simulator accepts it.
- **No `POWER` or `GROUND` in a logic chip.** A constant 1 is a fixed `32-BIT NUMBER DIAL` named `1`, set to 1, so it is not a chip input (chapter 6). Where many are needed, one such dial drives a `1` tag.
- **Reset is synchronous and active high**, as in the course (`$reset`): every register has a reset input that wins over everything else on a clock edge.
- **No pause bit on the board**, since one anywhere makes the whole board run far slower. A run ends with the core looping on itself, as the course's programs already do (`bge x0, x0, 0` and `jal x0, 0`). The guide's tables show the `PC` holding at the last instruction; the planned `DONE` light, as the course's `m4+tb` has, was not built.
- **Test values come from the reference**, never worked out by hand: every bench table is generated from a model of the course's expressions (`lab/cpu/`). The planned Yosys equivalence checks against `lf_core.v` were intentionally skipped.

## Decisions

Sparr accepted all seven recommendations below on 2026-12-14.

### Gate library (measured 2026-12-14)

`synth/compare_libs.py` maps the course core (`lf_core.v`, register file excluded) onto candidate gate sets with Yosys and ABC, costed per gate (parts to place, and what the game simulates) or per CMOS transistor:

| Gate set | Gates | Transistors (gate-costed map) |
|---|---|---|
| `NOT`, `NAND` only | 5,372 | 18,722 |
| the course's seven (`NOT`, `NAND`, `NOR`, `AND`, `OR`, `XOR`, `XNOR`) | 3,758 | 19,500 |
| course + `MUX2` | 3,212 | 19,398 |
| course + `MUX2` + `NAND3`, `NOR3`, `AND3`, `OR3` | 2,737 | 18,270 |
| course + `MUX2` + `AOI21`, `OAI21`, `AOI22` | 2,362 | 16,506 |
| the same + `OAI22` | 2,325 | 16,374 |
| the z80 guide's set (no `XNOR`, with the 3-input gates) | 2,317 | 16,584 |
| all sixteen | 2,265 | 16,486 |

These counts are for ABC flattening the course's expressions. Costing by transistor instead gives about 2,700 gates and 14,400 transistors for the same sets, by trading `MUX2`s and `XOR`s for many small gates; that does not matter in the game, where a chip's inside is a truth table.

**Total gates is the wrong measure for the guide.** It counts simulation cost, not the player's work. A gate inside a chip that is built once and placed many times (`MUX2` in `MUX2X32`, the carry gates in the full adder) costs one build however many copies there are; a gate in one-off logic (decode, select logic, harness glue) is placed by hand every time. The two families pay off in different places:

- The compound gates pay off inside repeated chips: the 28% saving above is mostly the datapath.
- The 3-input gates pay off in one-off logic. ABC's flat map of that logic alone (`rtl/lf_control.v`: decode, branch condition, register write enable, PC select; `compare_libs.py control`) is only 100 to 120 gates and shows little difference, but ABC shares subterms where a person would not. Built the way the guide would (opcode and `funct3` decoder chips, then one gate per instruction), the decode is 27 gates and 67 wires with `AND3` and 40 gates and 80 wires without. `TAKEN_BR` is three `AOI22`s and a `NAND3`.

**Library:** the course's seven (`NOT`, `NAND`, `NOR`, `AND`, `OR`, `XOR`, `XNOR`), `NAND3`, `NOR3`, `AND3`, `OR3`, `AOI21`, `OAI21`, `AOI22`, `OAI22`, and `MUX2`. That is the z80 set plus `XNOR` and `OAI22`.

**Build order:** each gate is made by editing the bench of the one before it and pressing `C` again, while that bench is still on the board:

| Bench | Edit | Make |
|---|---|---|
| — | | `NOT` |
| `NOT` | a second input: an `N-MOSFET` in series, a `P-MOSFET` in parallel | `NAND` |
| `NAND` | a third input, the same way | `NAND3` |
| `NAND3` | one `N-MOSFET` from series to parallel, its `P-MOSFET` the other way | `AOI21` |
| `AOI21` | a fourth input, paired with the single one | `AOI22` |
| `NOT`, copied with `Ctrl+C` after it was made, or taken out of the `NOT` chip | the duals of the four above | `NOR`, `NOR3`, `OAI21`, `OAI22` |
| `NAND` chip and `NOT` chip | swap in `NAND3` for the second | `AND`, `AND3` |
| `NOR` chip and `NOT` chip | swap in `NOR3` for the second | `OR`, `OR3` |
| `NOR` chip and `AOI21` chip | swap in `NAND` and `OAI21` for the second | `XOR` = `AOI21(A, B, NOR(A, B))`, `XNOR` = `OAI21(A, B, NAND(A, B))` |

`MUX2` (`AOI22` with `NOT`s) opens the multiplexer chapter. The `NOR` half teaches CMOS duality: every step is the `NAND` half's with series and parallel swapped. Each gate's section says what it is for later, as the z80 guide's `AOI21` section does. A new input's toggle goes below or right of the existing ones, so each edit keeps the earlier pins in order.

### Proposals as accepted

1. **Transistor technology for the gate chips.** The z80 guide used NMOS (resistor pull-ups) because the Z80 is an NMOS chip. RISC-V chips are CMOS. Recommended: CMOS, with `P-MOSFET` pull-up networks complementing `N-MOSFET` pull-down networks, which is how every modern core, the course's included, is made, and which the game has the parts for. The gate set is the course's table plus 3-input and compound gates; see "Gate library" above. Making a chip turns it into a truth table, so the choice changes nothing about speed or the netlist, only what the first chapter teaches. Needs a short test first: a CMOS `NAND` chip in the sandbox, its truth table, and PATH FAST with a `DFF` made from it. The alternative is reusing the z80 gate chips and chapter as they are.
2. **Fidelity.** Proposed: keep every course signal (`$is_add`, `$imm`, `$result`, `$taken_br`, ...) as a named wire or chip pin in the game, and design the gates under each to be taught, each module proven equal to `lf_core.v` by Yosys. Where the course's expression would be wasteful in gates (its `$result` is a 24-way priority chain, and `src1 + imm` appears in three places: `addi`, the load and store address, and `$jalr_tgt_pc`), the guide may share one adder and say so, as long as the module stays provably equal.
3. **Register file.** Main path: the game's `register file 32x32`, as the course uses a library macro. The course's macro resets each register to its own index (`xreg[i] = i`), which its `RF_READ` lab relies on to show reads before writes work; the game's part does not, so that step reads values written by the bench instead. Building a register file from flip-flops is an optional chapter after the core runs.
4. **Memories.** Instruction memory: a 32-bit memory part written from its ASM tab with the RISC-V instruction set, so the student assembles programs in the game. Data memory: a second one, word-addressed. As built: `IMEM` is a `ROM 64KX32` and `DMEM` a `MEMORY 64KX32` of 256 words, addressed by `WORDADDR` from bits 9 to 2 of the ALU's sum. The RISC-V sheet fills a 32-bit memory directly, one instruction a word, with no byte-lane layout.
5. **Loads and stores.** As the course: words only. Byte and halfword access (lanes, sign extension) is an optional chapter afterwards.
6. **Chip and pin names.** As the z80 guide: everything in uppercase, course signal names without the `$` (`SRC1_VALUE`, `IS_ADDI`), since the game shows only capitals.
7. **Where the tools live.** In this repository: `synth/` and `lab/`.

## Chapters

Proposed outline. Each chapter builds chips on a bench (toggles or number dials in, bit lights or number screens out), checks a generated table, and makes the chips; the last chapter of each part runs the pieces together. Course chapter numbers in brackets.

**Part 1: digital logic** [course chapter 2]

1. **Setup.** The project (`LF-RISC-V`) and its `BENCH` chip, conventions, how to read the `CREATE COMPONENT` window's truth tables, how course signals map to names in the game.
2. **Gates.** CMOS transistors as switches, and the library above in its build order: each gate an edit of the previous bench. [Inverter, Logic Gates]
3. **Adders.** A half adder, the full adder from two of them (the course's drawing, regrouped), then 8- and 32-bit ripple-carry adders; subtraction. The 4-bit adder was intentionally skipped. [Logic Gates, Arithmetic]
4. **Multiplexers.** `MUX2`, 8- and 32-bit wide versions, a 4-way mux on an encoded select. Splitters are introduced in the adders chapter and `PINS OF` where it is first needed, in fetch, instead of in a section on buses. [Multiplexers]
5. **The calculator.** Four operations and the select mux on 32-bit dials and a screen. [Calculator]
6. **Flip-flops.** `SRLATCH`, `DFF`, why edge-triggered, 8- and 32-bit registers; the clock part, stepping, and the speed setting; the course's Fibonacci example, saved as a chip. Registers with reset or enable built in were intentionally skipped: reset is a mux in front of the register, and the course core needs no enable. [Clock and Flip-Flops]

**Part 2: a CPU that runs one program** [course chapter 4]

7. **The plan and the harness.** The course's block diagram; the board the core is built on: clock, `RST` toggle, instruction memory, and the instruments (PC, instruction, register file). The sum 1 to 9 program is written into the instruction memory here, with the in-game assembler.
8. **PC and fetch.** The PC register and `+4`; the instruction memory's address from the PC. [PC, IMEM; Counter] The PC is the course's counter lab counting by 4; `drafts/counters.md` has the counter chapter this replaced, with its tips (1 on `CI` to add 1, an unwired input reading 0).
9. **Decode.** Instruction types, fields and their valid bits, the immediate (five formats), `DEC_BITS` and the pattern-match chips for the first instructions. [INSTR_TYPE, FIELDS, IMM, SUBSET_INSTRS]
10. **Register file and the first ALU.** Reads, `addi` and `add`, write-back and x0. [RF_READ, SUBSET_ALU, RF_WRITE] The guide's chip for `SUBSET_ALU` is `ALU_ADD`.
11. **Branches.** Equality and the four comparisons, `TAKEN_BR`, the branch target, the PC mux; the sum program runs and x30 ends at 1. [TAKEN_BR, BR_REDIR, TB]

    Result (2026-12-15): Sparr's build runs the sum program to completion. With the final loop changed to jump back to the start, so the program runs forever, the simulation runs at about 8 MHz.

**Part 3: the complete core** [course chapter 5]

12. **The rest of the decode.** [TEST_PROG, ALL_INSTRS]
13. **The full ALU.** Logic operations, the barrel shifter, set-less-than, `lui`, `auipc`, and the result select. [FULL_ALU]
14. **Jumps.** [JUMP]
15. **Loads, stores, and data memory.** The one-of-each test program passes: x5 to x31 all 1 and the PC held at `done`. [LD_ST_ADDR, DMEM, LD_DATA, DONE]

**Part 4: using it** (beyond the course)

16. **Peripherals.** Memory-mapped I/O on address bit 31 (a `B31`), so memory can grow without moving the devices; devices on bits 3 and 2, reached in one instruction as negative offsets from `x0`: `NUMBER_SCREEN` (a register on a number screen) and `IO_DIAL` at `FFFFFFF0` (`-16(x0)`), the text screen at `FFFFFFF4`. A later decode of bits 31 to 28 as 16 regions can keep region `F` for I/O. A program prints `HI` and copies `IO_DIAL` to `NUMBER_SCREEN`. The game's `KEYBOARD` part was dropped from the chapter after it was built: it puts the whole board on the slow path. [`additions/keyboard.md`](additions/keyboard.md) builds one from `KEY` parts instead. The devices sit in two new areas, I/O inputs and I/O outputs, apart from the controls and the monitor; their logic is in an I/O area near `DMEM`.
17. **Speed.** PATH FAST and why, the core at MAX running a counting loop on `NUMBER_SCREEN`, read from the clock card's `REALLY`, and what sets the speed. Result (2026-12-15): Sparr's finished core with the chapter 16 peripherals runs the counting loop at about 3.5 MHz.
18. **Bytes and halfwords.** `lb`, `lh`, `lbu`, `lhu`, `sb`, and `sh`: `DMEM` set to `WRITES BY BYTE` with its `E` pin, a `STORE_BYTES` chip (data copied to every lane, lane enables from `funct3` and address bits 1 and 0) and a `LOAD_BYTES` chip (byte and half select, sign or zero fill). Added because compilers emit byte and halfword accesses even for programs with only 32-bit types. Test program and results from `lab/cpu/periph.py` with `lanes=True`.
19. **Halting.** `ecall`, `ebreak`, and the CSR instructions (the whole SYSTEM opcode), misaligned loads and stores, and a jump or taken branch to an address with bit 1 set (`NPC1`, bit 1 of the `jalr` mux's output) set `HALT` (one chip: `MATCH8`s on the instruction's low byte, no `DEC_BITS`), which holds the `PC` (a mux between the `jalr` mux and the reset mux) until `RST`, and gates `IS_S`, `IS_LOAD`, and `RF_WR_EN` so the halted instruction has no effect. Splitters before the halt mux clear bit 0 of the next `PC`, which only `jalr` can set, as RV32I requires. The execution environment the spec leaves open is the player at the board, so halting is a correct `ecall` and `ebreak`, and stopping is a correct answer to each error; without Zicsr the CSR instructions are reserved, and what a core does with them is unspecified, so halting on them is a choice, made because it costs nothing (same opcode). `fence` stays a no-op, correct on this core. After it the core is a complete RV32I. Placed after chapter 18 so it covers both kinds of halt. The SYSTEM-opcode part was built and works in the game (2026-12-15). Test program and variants from `lab/cpu/periph.py` with `lanes=True` and `halt=True`.
20. **Compiled programs.** Clang for `rv32i`, a linker script (code at 0, stack at the top of `DMEM`, which answers at `40000000`), `.word` lines for the `ASM` tab, and a Fibonacci printer that needs no data memory contents; `_start` ends in `ebreak`. The fuller toolchain is under "At the end" below.

## At the end (optional)

After the core runs the course's programs. None of this is scheduled; the order below is a suggestion.

**A compiler for the core.** Goal: write a program in C (or another language with a RISC-V backend), compile it with an existing compiler, and run it on the core, not only programs from the in-game assembler. GCC and Clang both target plain RV32I (`-march=rv32i -mabi=ilp32`, with no M, A, F, or C extensions), and they call library routines for multiply and divide, so most of the core already fits. What it needs:

- **Byte and halfword loads and stores**: chapter 18. Compiled code uses `lb`, `lbu`, `lh`, `lhu`, `sb`, and `sh` for `char` and `short`, which the course core runs as word accesses, silently wrong. The alternative, restricting programs to 32-bit types, is fragile, since the compiler emits byte accesses on its own (string literals, struct packing, `memcpy`).
- **A decision for `ecall`, `ebreak`, and `fence`:** chapter 19. `ecall` and `ebreak` halt the core, and `fence` is a no-op.
- **A memory map and a linker script.** The core has separate instruction and data memories. The simplest map loads the whole image into both, so constants and initialized data are where loads look for them; the stack starts at the top of data memory, and I/O sits at addresses no memory answers. A small start-up routine sets the stack pointer, clears `.bss`, and calls `main`.
- **A way into the game's memories.** Options: the compiler's assembly output pasted into the ASM tab, if the game's RISC-V syntax accepts it (`.data`, labels, pseudo-instructions); the image as data through the BYTES instruction set or the HEX tab; or a mod writing the image with the `memory` engine op. To be tried.
- **Tests:** the course's programs, then C programs checked against a RISC-V simulator, and the official `riscv-tests` or `riscv-arch-test` RV32I suites, which also check the core itself.
- A small C library for the peripherals (print to the text screen, read keys) and a demonstration program, such as a game on the screens.

**Other add-ons:**

- **Byte and halfword loads and stores:** now chapter 18.
- **One memory for instructions and data,** with the `big memory 4gx32` part's two read ports, so a program can read its own code as data and write code: [`additions/big-memory.md`](additions/big-memory.md), with a pixel screen as video memory.
- **Trap on what the core does not run** (illegal instructions, `ecall`, `ebreak`) instead of halting, with the few machine-mode CSRs and Zicsr that needs; then a cycle counter (`rdcycle`) and a timer.
- **RV32M:** multiply and divide, as a multi-cycle unit that stalls the core, or a single-cycle multiplier if the gate count and speed allow.
- **A register file from flip-flops** instead of the game's part: 31 registers with enable, a write decoder, and two 32-to-1 read selects.
- **Pipelining,** after the course's own follow-on (Steve Hoover's MYTH workshop), with the cost that pipeline registers slow the simulator.
- **Media:** videos of key builds, narration, and the guide's diagrams redrawn as images.

Each chapter that uses a course figure copies it (CC0). There are no game diagrams yet, and screenshots of the built benches were intentionally skipped for now.

## The reference build

Intentionally skipped (2026-12-15). The guide's tables come from Python models of each chapter's chips in `lab/cpu/` (`model.py`, `rv32.py`) instead, Sparr builds every chapter and runs the programs, and a sandbox mod tested the chips of chapters 1 to 11 in the project against the models (the mod is not in this repository). The plan was:

1. **Verilog per chapter.** The course core (`lf_core.v`, from `lib/riscv.svg`) split along the chapters above: one module per chip the guide builds, with the course's signal names as ports, written in the gate chips of chapter 2 for the low-level chips and as hand-structured Verilog for the larger ones.
2. **Equivalence.** Each module, and the assembled core, proven equal to `lf_core.v` with Yosys (`equiv_*` or a SAT miter).
3. **Counts and bench tables.** Per module, from Yosys (`stat`) and from simulating the reference (generated tables, never typed by hand). Two counts: total gates (simulation cost), and hand effort, the gates and wires placed in each distinct chip design plus those in one-off logic, which is what a design choice should be judged by.
4. **Programs.** The course's two test programs, translated to the game's assembler syntax. Run on the gate netlist with a gate-level simulator before the game.
5. **In the game.** A builder mod lays out a chapter's bench and chips from the netlist, checks the tables, and screenshots the result, which is also how the guide's screenshots are made. Sparr builds each chapter by hand from the text; the mod's build is the cross-check.

## Next steps

1. Done 2026-12-14: Yosys (YoWASP 0.71) in `venv/` (`venv/bin/yowasp-yosys`; it sees only its working directory and below, so run it from a directory holding every file it reads); the CMOS test above; first drafts of `guide/README.md` (introduction, chapters, setup with the bench) and `guide/gates.md` (the fifteen gate chips in build order).
2. Done: Sparr built chapters 1 to 11 in the game and ran the sum program.
3. Intentionally skipped: the per-chapter Verilog, the equivalence proofs, and the counts (see "The reference build").
4. Chapters 12 to 15 are drafted and built.
5. Chapters 16 to 20 are built: by 2026-12-17 Sparr had built every chapter and run its programs. The programs are checked with `llvm-mc` and run on `lab/cpu/periph.py`; the C example and its tools are in `lab/c/`. Chapter 16 dropped the game's `KEYBOARD` part, which puts the board on the slow path.
6. Beyond the guide (2026-12-15), in `additions/`: a keyboard of `KEY` parts at `E0` to `EC`, the vector screen at `D0` and `D4`, and full address decodes for every device. Elite: The New Kind runs on the board as it was at `41a6eb8` (`lab/elite/`), loaded as `.word` lines in `IMEM`'s `ASM` tab, so those work in a 32-bit `ROM`. It has not been rebuilt for the Big Memory.
7. Started 2026-12-16: Doom, by way of Doom8088, for one Big Memory holding code and data and a pixel screen used as memory (`lab/doom/PLAN.md`). In the emulator it draws the title screen, menus, and demos, and `demo3` plays to its end in sync; assuming 2.3 MHz, the lowest-detail view would draw about 7 to 10 frames a second. The board with the floppy drive reads about 1.7 MHz. On the board it runs, but not playably.
8. Game ports, 2026-12-16, for the board with one Big Memory (code and data from address 0, the bottom 64K words write-protected), the 320x200 pixel screen with its palette, and the I/O map in `lab/common/README.md`. They share a C runtime and file archive (`lab/common/`); each builds `build/game/image.bin`, which the Big Memory LOADs at address 0. Each prints its controls to the text screen at start-up; Delete stands in for Esc, which never reaches the board. All run in the emulator (`lab/elite/emu/`):
   - Zork I to III (`lab/zork/`), Simon Tatham's puzzles (`lab/puzzles/`), and Doom (`lab/doom/`).
   - With the player's own game files: Final Fantasy (`lab/ff1/`, a ROM), Dune II (`lab/dune2/`), Master of Orion, Ultima IV (`lab/ultima4/`), and Another World. The Master of Orion port is not published, and of Elite and Another World only the patches are (`lab/elite/`, `lab/another-world/`).
   - On the board, Sparr has run Elite, Zork, the puzzles, and Doom. Zork was also loaded from a floppy disk by the loader in [`additions/floppy.md`](additions/floppy.md).
   - Files a game writes (saves, settings) are kept in the heap and lost at reset. A project save keeps what was LOADed into the Big Memory; whether it keeps words a program wrote is not known yet, and decides whether a save area could last. The clock's RESTART drops every word a program wrote, so a save area could last at most until a RESTART.
   - `lab/iomap/` tests the board's devices against the map.
9. Speed study, 2026-12-17: on Sparr's build at `41a6eb8` running Elite's title screen, giving the three decoders only the 16 `DEC_BITS` they read made the CPU 6% faster. Cutting the ALU into fewer tables made it 3% slower, for reasons not found. [Speed](guide/speed.md) teaches the table model and the decoder change. Not done: the change in Sparr's current project, and a microbenchmark of chained against parallel chips and of table sizes, which would explain the ALU result.

## For the next full revision

Changes judged better but deferred, so builds in progress don't have to backtrack.

- `INSTR_TYPE` (`guide/decode.md`): match the `INSTR` low byte with ten `MATCH8`s instead of `DEC_BITS` and ten `MATCH16`s. The type needs only `opcode` bits 6 to 2, all in that byte; a `32-BIT SPLITTER` at `PINS OF 8` gives it, and every mask (`78`, `74`, `7C`, `5C`) already leaves out bit 7 (`rd` bit 0) and bits 1 and 0. Halves the matcher logic, in `INSTR_TYPE` and in the copy inside `IMM`, and the dials become 8-bit with two-digit values. `DECODE` keeps `MATCH16`, since its patterns span 11 bits. (2026-12-15)
- Give each chip only the bits it reads, so it is one lookup table (at most 18 input bits; see [Speed](guide/speed.md)), from the start instead of as the fix in Speed (2026-12-17): `DECODE` and `DECODE_REST` take the 16-bit `DEC_BITS` instead of `INSTR`, with one `DEC_BITS` on the main board on a `DEC_BITS` tag; `INSTR_TYPE` takes the `INSTR` low byte as in the item above (`IMM` keeps an `INSTR_TYPE` inside, fed that byte); and `HALT` takes the low byte, `F0`, and `F1` (13 inputs) instead of `INSTR`. Speed's "Making it faster" then measures the change instead of making it.
