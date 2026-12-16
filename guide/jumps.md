# Jumps

A branch jumps only when its condition holds. A **jump** always does. RISC-V has two, and this chapter adds both to the `PC` loop, the course's [Jump Logic](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#jump-logic). No new chips: two muxes and a gate on the main board.

![The course's block diagram with the jump logic in dark blue: a second adder for the register jump target, and both targets into the PC mux](images/rv_jump.png)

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

1. In the `PC` loop, unwire the `TAKEN_BR` tag from the branch mux's `S`. Put an `OR` there, with that `TAKEN_BR` tag on one input and an `IS_JAL` tag on the other, and its output on `S`.
2. Delete the wire from the branch mux's `OUT` to the reset mux's `I0`, and move the reset mux and the `REG32` to the right to make room.
3. In the gap, a `MUX2X32` with the branch mux's `OUT` on `I0`, an `ALU_SUM` tag on `I1`, and an `IS_JALR` tag on `S`. Its `OUT` goes to the reset mux's `I0`.

From left to right, the loop is now: the adder for `PC` + 4, the branch mux, the `jalr` mux, the reset mux, and the `REG32`.

## Running the test program

Start the program over and step through it. Everything up to `B0` is as before. From there, each jump now goes where it should:

| `PC` | `SRC1_VALUE` | `SRC2_VALUE` | `RESULT` | |
|---|---|---|---|---|
| `000000B0` | `00000000` | `00000001` | `000000B4` | `jal x25, link1` |
| `000000B8` | `00000000` | `00000000` | `000000B8` | `link1: auipc x4, 0` |
| `000000BC` | `000000B8` | `000000B4` | `00000004` | `sub x25, x4, x25` |
| `000000C0` | `00000004` | `00000000` | `00000001` | `addi x25, x25, -3` |
| `000000C4` | `000000B8` | `00000001` | `000000C8` | `jalr x26, 20(x4)` |
| `000000CC` | `000000C8` | `000000B8` | `00000010` | `sub x26, x26, x4` |
| `000000D0` | `00000010` | `00000001` | `00000001` | `addi x26, x26, -15` |
| `000000D4` | `00000007` | `00000015` | `00000000` | `sw x1, 1(x2)` |
| `000000D8` | `00000007` | `00000015` | `00000000` | `lw x27, 1(x2)` |
| `000000DC` | `00000000` | `00000001` | `00000014` | `xori x27, x27, 20` |
| `000000E0` | `00000000` | `00000015` | `00000001` | `addi x28, x0, 1` |
| `000000E4` | `00000000` | `00000015` | `00000001` | `addi x29, x0, 1` |
| `000000E8` | `00000000` | `00000015` | `00000001` | `addi x30, x0, 1` |
| `000000EC` | `00000000` | `00000001` | `000000F0` | `jal x1, func` |
| `000000F4` | `00000000` | `000000F0` | `00000001` | `func: addi x31, x0, 1` |
| `000000F8` | `000000F0` | `00000000` | `000000FC` | `jalr x0, 0(x1)` |
| `000000F0` | `00000000` | `00000000` | `00000000` | `done: beq x0, x0, done` |
| `000000F0` | `00000000` | `00000000` | `00000000` | `done: beq x0, x0, done` |

- At `B0`, `jal x25, link1` writes its return address, `B4`, into `x25`, and jumps over the `addi` at `B4` to `link1`. `link1` is 4 past the return address, so `sub` and `addi -3` give 1.
- At `C4`, `jalr x26, 20(x4)` writes `C8` into `x26`, and jumps to `x4` + 20, which is `B8` + `14` = `CC`, over the `addi` at `C8`. `C8` is `10` (16) past `x4`, so `sub` and `addi -15` give 1.
- At `EC`, `jal x1, func` writes `F0`, the address of `done`, into `x1`, and jumps to `func` at `F4`. `func` sets `x31` to 1, and `jalr x0, 0(x1)` jumps back to the address in `x1`: `done`. Its `rd` is `x0`, so it writes nothing. That is how RISC-V writes a jump that doesn't link, and how a function returns.
- `done` branches to itself, and the `PC` stays at `F0`.

`x25`, `x26`, and `x31` are now 1. Only `x27` is left, loading from memory, in the next chapter.
