# Jumps

A branch jumps only when its condition holds. A **jump** always does. RISC-V has two, and this chapter adds both to the `PC` loop, the course's [Jump Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#jump-logic). No new chips: two muxes and a gate on the main board.

![The course's block diagram with the jump logic highlighted: a second adder for the register jump target, and both targets into the PC mux](images/rv_jump.png)

- **`jal`**, jump and link, jumps to the `PC` plus the immediate. That is the branch target, `BR_TGT_PC`, which the branch adder already works out.
- **`jalr`**, jump and link register, jumps to `SRC1_VALUE` plus the immediate. The course adds them with a new adder, `$jalr_tgt_pc`. In the guide, the ALU already adds them: `jalr` is an I-type, so the ALU's `B` is `IMM`, and its `SUM` is the target. That is the `ALU_SUM` tag from the last chapter.

"And link" means each one also writes `PC` + 4, the address of the next instruction, into `rd`. The last chapter did that part. A program calls a function with `jal`, which keeps the return address in `rd`, and the function returns with `jalr` to that address.

```
$next_pc[31:0] = $reset ? 32'b0 :
                 ($taken_br || $is_jal) ? $br_tgt_pc :
                 $is_jalr ? $jalr_tgt_pc :
                 $pc + 32'd4;
```

## On the main board

1. In the `PC` loop, delete the `TAKEN_BR` tag on the branch mux's `S`. Put an `OR` there, on `TAKEN_BR` and `IS_JAL` tags.
2. Delete the wire from the branch mux's `OUT` to the reset mux's `I0`, and move the reset mux and the `REG32` to the right to make room.
3. In the gap, a `MUX2X32` with the branch mux's `OUT` on `I0`, an `ALU_SUM` tag on `I1`, and an `IS_JALR` tag on `S`. Its `OUT` goes to the reset mux's `I0`.

From left to right, the loop is now: the adder for `PC` + 4, the branch mux, the `jalr` mux, the reset mux, and the `REG32`.

## Running the test program

Start the program over and step through it. Everything up to `B0` is as before. The `jal` and the `jalr` in the test program both jump to the very next instruction, so the course can check what they write; the `PC` goes on as if they didn't jump. The difference is at the end: `done` now holds.

| `PC` | `SRC1_VALUE` | `SRC2_VALUE` | `RESULT` | |
|---|---|---|---|---|
| `000000B0` | `00000000` | `000040A4` | `000000B4` | `jal x25, link1` |
| `000000B4` | `00000000` | `00000000` | `000000B4` | `link1: auipc x4, 0` |
| `000000B8` | `000000B4` | `000000B4` | `00000000` | `xor x25, x25, x4` |
| `000000BC` | `00000000` | `00000015` | `00000001` | `xori x25, x25, 1` |
| `000000C0` | `000000B4` | `00000001` | `000000C4` | `jalr x26, 16(x4)` |
| `000000C4` | `000000C4` | `000000B4` | `00000010` | `sub x26, x26, x4` |
| `000000C8` | `00000010` | `00000001` | `00000001` | `addi x26, x26, -15` |
| `000000CC` | `00000007` | `00000015` | `00000000` | `sw x1, 1(x2)` |
| `000000D0` | `00000007` | `00000015` | `00000000` | `lw x27, 1(x2)` |
| `000000D4` | `00000000` | `00000001` | `00000014` | `xori x27, x27, 20` |
| `000000D8` | `00000000` | `00000015` | `00000001` | `addi x28, x0, 1` |
| `000000DC` | `00000000` | `00000015` | `00000001` | `addi x29, x0, 1` |
| `000000E0` | `00000000` | `00000015` | `00000001` | `addi x30, x0, 1` |
| `000000E4` | `00000000` | `00000000` | `000000E8` | `done: jal x0, done` |
| `000000E4` | `00000000` | `00000000` | `000000E8` | `done: jal x0, done` |

`jal x0, done` jumps to itself. Its `RESULT` is the return address, `E8`, but `rd` is `x0`, so nothing is written. The `x0` is how RISC-V writes a jump that doesn't link.

## A function call

To see jumps that go somewhere, add these lines at the top of the `ROM`'s `ASM` tab, before the test program, and write it again:

```
        addi x10, x0, 5       # x10 = 5
        jal x1, double        # call double; x1 = the return address
        addi x11, x10, 0      # x11 = x10
stop:   jal x0, stop          # stay here
double: add x10, x10, x10     # x10 = x10 + x10
        jalr x0, 0(x1)        # return to the address in x1
```

Start over and step through it:

| `PC` | `SRC1_VALUE` | `RESULT` | |
|---|---|---|---|
| `00000000` | `00000000` | `00000005` | `addi x10, x0, 5` |
| `00000004` | `00000000` | `00000008` | `jal x1, double` |
| `00000010` | `00000005` | `0000000A` | `double: add x10, x10, x10` |
| `00000014` | `00000008` | `00000018` | `jalr x0, 0(x1)` |
| `00000008` | `0000000A` | `0000000A` | `addi x11, x10, 0` |
| `0000000C` | `00000000` | `00000010` | `stop: jal x0, stop` |
| `0000000C` | `00000000` | `00000010` | `stop: jal x0, stop` |

The `jal` at `04` writes its return address, `08`, into `x1` and jumps to `double`. `double` doubles `x10`, and its `jalr` reads `x1` and jumps back to `08`. Then `stop` holds the `PC` at `0C`.

Delete the six lines and write the program again, so the addresses in the next chapter match.
