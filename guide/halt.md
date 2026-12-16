# Halting

Every program so far ends with a loop to itself, such as `done: beq x0, x0, done`. The `PC` stops changing, but the CPU never stops working: it runs the same branch over and over. RISC-V has two instructions for stopping, `ecall` and `ebreak`, and the CPU still runs them as if they were not there. RISC-V also says when a program has to stop because of an error, and the CPU currently gives wrong answers instead. This chapter makes it stop for all of them, and after it, the CPU runs all of RV32I correctly.

| Chip | Function | Built from |
|---|---|---|
| `HALT` | 1 when the CPU must stop: `ecall`, `ebreak`, any other SYSTEM instruction, a misaligned load or store, or a jump to an address that isn't a multiple of 4 | splitters, two `MATCH8`s, an `OR`, an `AOI22`, a `NOT`, an `AND`, and an `OR3` |

## Stopping on purpose

`ecall` and `ebreak` use the SYSTEM opcode, `1110011`, and only bit 20 tells them apart:

| Instruction | Hex | What it is for |
|---|---|---|
| `ecall` | `00000073` | asking the operating system to do something, such as write to a file |
| `ebreak` | `00100073` | handing the program to a debugger, at a breakpoint |

On a computer with an operating system, each one stops the program and jumps to the operating system or the debugger, which decides what happens next. The RISC-V standard leaves that choice to whatever surrounds the CPU, which it calls the **execution environment**. This CPU has no operating system and no debugger. Its environment is you, at the board, so the right thing for it to do is stop, with every register and memory word left as the program had them, for you to read.

The other instructions with the SYSTEM opcode read and write **CSRs**, control and status registers, such as `rdcycle`, which reads a count of clock cycles. They belong to an extension, Zicsr, that this CPU doesn't have. The standard leaves what a CPU does with an instruction it doesn't have up to the CPU. Stopping is the safest answer, and for the CSR instructions it costs nothing, since they share the opcode. So the CPU stops on the opcode alone, on any of them, instead of going on with a wrong answer.

`fence`, with the opcode `0001111`, is not one of them. It makes memory reads and writes before it finish before any after it start. This CPU makes them one at a time, in order, so `fence` has nothing to do, and running it as nothing is correct.

## Stopping on errors

**Loads and stores.** A halfword belongs at an even address, and a word at a multiple of 4; they are **aligned**. [Bytes and halfwords](bytes.md) assumed every load and store is, and gives a wrong answer for one that isn't. RISC-V lets a CPU either do such an access correctly or stop with an error. Stopping is far simpler. A byte is aligned at any address.

| Size | Aligned when |
|---|---|
| byte (`F1` and `F0` are `00`) | always |
| halfword (`01`) | `A0` is 0 |
| word (`10`) | `A1` and `A0` are both 0 |

So an access is misaligned when `A0` is 1 and it is a halfword or a word, or when `A1` is 1 and it is a word. A load or store has `F1` at 1 only for a word, and `F0` at 1 only for a halfword:

```
MISALIGNED = IS_LOAD_OR_STORE && (A0 && (F0 || F1) || A1 && F1)
```

**Jumps.** Every instruction is 4 bytes, at an address that is a multiple of 4. A branch's or `jal`'s offset is always even, since the instruction doesn't store its bit 0, but its bit 1 can be 1, and a `jalr` can go anywhere. RISC-V says two things about where a jump goes:

- `jalr` sets bit 0 of its target to 0. The course's CPU leaves it, so a `jalr` to an odd address leaves the `PC` odd, and every `PC` + 4 and `auipc` after it is off by one.
- A jump, or a branch that is taken, to an address whose bit 1 is 1 is an error. The `PC` stays on the jump, and its `rd` isn't written.

**Stopping cleanly.** When the CPU stops on an error, the instruction that caused it must have no effect at all. Holding the `PC` keeps it from moving on, but the instruction is still the one the CPU runs, every cycle: a misaligned load would still write its register, a misaligned store its memory, and a `jal` to a bad address its return address. So `HALT` also switches off the three signals that make anything change: `RF_WR_EN`, `IS_S`, which every memory and device write comes from, and `IS_LOAD`, which the keyboard's `NEXT` comes from. A SYSTEM instruction had none of them on, so stopping on purpose was clean already.

## `HALT`

Both patterns look only at the opcode, bits 6 to 0, which are all in the instruction's low byte, so a `MATCH8` on that byte is enough for each. The SYSTEM opcode is the pattern `73` with the mask `7F`. Loads, `0000011`, and stores, `0100011`, differ only in bit 5, so the pattern `03` with the mask `5F` matches both. `F0` and `F1`, `funct3`'s bits 12 and 13, are bits 4 and 5 of the next byte.

`NPC1` is bit 1 of the address the next instruction would come from. It is 1 only after a jump or a taken branch to a bad address, since `PC` + 4 keeps the `PC` a multiple of 4.

1. Place a `32-BIT NUMBER DIAL` named `INSTR` and `TOGGLE`s named `A0`, `A1`, and `NPC1` on the left, and a `BIT LIGHT` named `HALT` on the right.
2. A `32-BIT SPLITTER` on `INSTR`, at `PINS OF 8`, and an `8-BIT SPLITTER` on its second byte, bits 8 to 15. That splitter's bits 4 and 5 (`16` and `32`) are `F0` and `F1`.
3. Two `MATCH8`s, each with the low byte on its `A`, and fixed `8-BIT NUMBER DIAL`s named `P` and `M` on its `P` and `M`: one set to `73` and `7F`, the SYSTEM opcode, and the other to `03` and `5F`, a load or store.
4. An `OR` of `F0` and `F1`: 1 for a halfword or a word.
5. An `AOI22` with `A0` and the `OR` on `A` and `B`, and `A1` and `F1` on `C` and `D`. It is 0 when the access is misaligned.
6. A `NOT` on the `AOI22`, and an `AND` of that with the load-or-store `MATCH8`: a misaligned load or store.
7. An `OR3` of the SYSTEM `MATCH8`, the `AND`, and `NPC1`, into `HALT`.

| `INSTR` | `A1` | `A0` | `NPC1` | `HALT` | |
|---|---|---|---|---|---|
| `00100073` | 0 | 0 | 0 | 1 | `ebreak` |
| `00000073` | 0 | 0 | 0 | 1 | `ecall` |
| `C00021F3` | 0 | 0 | 0 | 1 | `rdcycle x3`, a CSR instruction |
| `0FF0000F` | 0 | 0 | 0 | 0 | `fence` |
| `00802383` | 0 | 0 | 0 | 0 | `lw` |
| `00802383` | 0 | 1 | 0 | 1 | `lw` |
| `00802383` | 1 | 0 | 0 | 1 | `lw` |
| `00802383` | 1 | 1 | 0 | 1 | `lw` |
| `00801383` | 0 | 0 | 0 | 0 | `lh` |
| `00801383` | 0 | 1 | 0 | 1 | `lh` |
| `00801383` | 1 | 0 | 0 | 0 | `lh` |
| `00801383` | 1 | 1 | 0 | 1 | `lh` |
| `00804383` | 1 | 1 | 0 | 0 | `lbu` |
| `00502423` | 0 | 0 | 0 | 0 | `sw` |
| `00502423` | 1 | 0 | 0 | 1 | `sw` |
| `00501423` | 1 | 0 | 0 | 0 | `sh` |
| `00501423` | 0 | 1 | 0 | 1 | `sh` |
| `00500423` | 1 | 1 | 0 | 0 | `sb` |
| `00500113` | 1 | 1 | 0 | 0 | `addi`: not a load or store |
| `00008067` | 0 | 0 | 0 | 0 | `jalr x0, 0(x1)` |
| `002003E7` | 0 | 0 | 1 | 1 | `jalr x7, 2(x0)`: the next `PC` is `2` |

Make the chip `HALT`, then clear the bench.

## On the main board

The CPU stops by keeping the same `PC`. The next cycle fetches the same instruction again, which halts again, so the CPU stays where it is until `RST`.

In the `PC` loop, the `jalr` mux's `OUT` is the next `PC`, unless the CPU halts or resets. Its bit 0 has to become 0, for `jalr`, and its bit 1 is `NPC1`. Branches and `jal` never set bit 0, so clearing it for every instruction is the same as clearing it for `jalr`.

1. Delete the wire from the `jalr` mux's `OUT` to the reset mux's `I0`, and move the reset mux and the `REG32` to the right to make room for two groups of parts.
2. In the gap, a `32-BIT SPLITTER` at `PINS OF 8` on the `jalr` mux's `OUT`, and an `8-BIT SPLITTER` on its low byte. The `8-BIT SPLITTER`'s bit 1 (`2`) also goes to a `TAG` named `NPC1`.
3. A flipped `8-BIT SPLITTER`, with the low byte's bits 1 to 7 on its bits 1 to 7. Leave its bit 0 unwired, so it is 0.
4. A flipped `32-BIT SPLITTER` at `PINS OF 8`, with the new low byte on its top pin, and the first splitter's other three bytes on the other three, in order.
5. Then a `MUX2X32` with the joiner's output on `I0`, a `PC` tag on `I1`, and a `HALT` tag on `S`. Its `OUT` goes to the reset mux's `I0`, so `RST` still wins and starts the program over.

From left to right, the loop is now: the adder for `PC` + 4, the branch mux, the `jalr` mux, the splitters, the halt mux, the reset mux, and the `REG32`.

Then the stop signal:

6. A `HALT` with `INSTR`, `A0`, `A1`, and `NPC1` tags on its inputs. Its output goes to a `TAG` named `HALT`, and through a `NOT` to a `TAG` named `/HALT`.
7. At the `INSTR_TYPE`, unwire the `IS_S` tag from its `IS_S` output, and move the tag to the right to make room. Put an `AND` between them: the `IS_S` output on one input, a `/HALT` tag on the other, and its output to the `IS_S` tag.
8. At the `DECODE_REST`, unwire the `IS_LOAD` tag from its `IS_LOAD` output, and move the tag to the right. Put an `AND` between them: the `IS_LOAD` output on one input, a `/HALT` tag on the other, and its output to the `IS_LOAD` tag.
9. At the `WR_EN`, unwire the `RF_WR_EN` tag from its output, and move the tag to the right. Put an `AND` between them: the `WR_EN` output on one input, a `/HALT` tag on the other, and its output to the `RF_WR_EN` tag.
10. In the monitor area, a `BIT LIGHT` named `HALT` on a `HALT` tag.

Check the three gates: with `HALT` lit, the `IS_S`, `IS_LOAD`, and `RF_WR_EN` lights in the monitor area are all off.

The `A0` and `A1` tags, from the address, are the ones [Bytes and halfwords](bytes.md) added in the I/O area.

## Running it

This program counts `x1` up to 5, stores and loads it, jumps to an odd address, and stops. Write it in `IMEM`'s `ASM` tab:

```
# Halting: count to 5, use memory, jump, then stop.
    addi x1, x0, 0
    addi x2, x0, 5
loop:
    addi x1, x1, 1
    blt x1, x2, loop
    sw x1, 8(x0)            # a word at a multiple of 4
    lh x3, 8(x0)            # a halfword at an even address
    lbu x4, 11(x0)          # a byte can be anywhere
    auipc x5, 0             # x5 = 1C, the address of this instruction
    jalr x6, 13(x5)         # 1C + 13 = 29, odd: jumps to 28
    addi x1, x0, 99         # skipped
    fence                   # does nothing here
    ebreak                  # stops the CPU
    addi x1, x0, 99         # never runs
```

| Address | Instruction | |
|---|---|---|
| `00` | `00000093` | `addi x1, x0, 0` |
| `04` | `00500113` | `addi x2, x0, 5` |
| `08` | `00108093` | `loop: addi x1, x1, 1` |
| `0C` | `FE20CEE3` | `blt x1, x2, loop` |
| `10` | `00102423` | `sw x1, 8(x0)` |
| `14` | `00801183` | `lh x3, 8(x0)` |
| `18` | `00B04203` | `lbu x4, 11(x0)` |
| `1C` | `00000297` | `auipc x5, 0` |
| `20` | `00D28367` | `jalr x6, 13(x5)` |
| `24` | `06300093` | `addi x1, x0, 99` |
| `28` | `0FF0000F` | `fence` |
| `2C` | `00100073` | `ebreak` |
| `30` | `06300093` | `addi x1, x0, 99` |

Reset and run it. After 19 cycles the `PC` holds at `2C`, `HALT` is lit, and the registers are:

| Register | Value | |
|---|---|---|
| `x1` | `00000005` | |
| `x2` | `00000005` | |
| `x3` | `00000005` | |
| `x4` | `00000000` | |
| `x5` | `0000001C` | |
| `x6` | `00000024` | the `jalr`'s return address |

On the CPU before this chapter, the `jalr` goes to `29`. The fetch ignores the address's low bits, so the CPU runs the `fence` and the `ebreak` anyway, as nothing, at `29` and `2D`, and the `addi` after them sets `x1` to 99. Then the odd `PC` runs on through the empty memory after the program.

Now replace the `ebreak` with each of these in turn, and run the program again from reset. `RST` resets only the `PC`: registers and memory keep what the last run left in them. The program sets `x1` to 5 and word 2 to `00000005` on every run, so those are what to check:

| Instead of `ebreak` | Stops at `2C`? | |
|---|---|---|
| `ecall` | yes | |
| `lw x1, 10(x0)` | yes | a word at an address ending in `A`: `x1` stays 5 |
| `lh x1, 9(x0)` | yes | a halfword at an odd address: `x1` stays 5 |
| `sh x5, 9(x0)` | yes | word 2 of `DMEM` stays `00000005`; before this chapter, it became `0000001C` |
| `sw x5, 10(x0)` | yes | |
| `jalr x1, 2(x0)` | yes | `x1` stays 5, instead of the return address `30` |
| `lh x7, 10(x0)` | no | aligned: `x1` ends at 99 |
| `lb x7, 11(x0)` | no | |
| `sb x5, 11(x0)` | no | word 2 becomes `1C000005` |

The course's [test program](decode2.md) has no SYSTEM instructions and no misaligned accesses, so it should still pass, with `HALT` never lit. Its `done` loop still works, and so do the loops at the end of the other chapters' programs. From here on, a program can end with `ebreak` instead.

## A complete RV32I CPU

The CPU now runs every one of RV32I's 40 instructions as the standard says: the 31 the course builds, `fence`, which correctly does nothing here, `ecall` and `ebreak`, which stop it, and the six byte and halfword loads and stores. Every error the standard defines for them stops it too. It is a complete RV32I CPU, the same base instruction set that every RISC-V chip, from tiny controllers to servers, starts from. Any program built for plain RV32I can run on it, given enough memory, which is what the [next chapter](compiled.md) does with a C compiler.
