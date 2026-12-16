"""Write the MUL8 table files and the multiply test program for additions/multiply.md.

    python3 gen.py OUTDIR

OUTDIR gets:
  mul8.bin      65536 16-bit products, little-endian (2 bytes per word): a*b at word a*256+b.
                The game fills a 16-bit ROM from a binary file in this byte order.
  mul-test.s    the test program: x5 to x20 end up as 1, then it stops on a div
"""
import os
import struct
import sys

import model

M32 = 0xFFFFFFFF


def write_tables(out):
    t = model.make_table()
    with open(os.path.join(out, "mul8.bin"), "wb") as f:
        f.write(struct.pack("<65536H", *t))


def li(rd, v):
    """lui + addi for a 32-bit constant, with the lui part adjusted for addi's sign."""
    v &= M32
    lo = v & 0xFFF
    if lo >= 0x800:
        lo -= 0x1000
    hi = ((v - lo) >> 12) & 0xFFFFF
    out = []
    if hi:
        out.append(f"lui x{rd}, 0x{hi:05X}")
        out.append(f"addi x{rd}, x{rd}, {lo}")
    else:
        out.append(f"addi x{rd}, x0, {lo}")
    return out


def test_program():
    regs = {1: 21, 2: 7, 3: (-4) & M32, 4: 0x12345678, 26: 0x87654321}
    lines = ["# Multiply test: x5 to x20 end up as 1, then the CPU stops on the div",
             "        addi x1, x0, 21       # operands: 21,",
             "        addi x2, x0, 7        # 7,",
             "        addi x3, x0, -4       # -4,"]
    lines += ["        " + s for s in li(4, regs[4])]
    lines[-1] += "    # 12345678,"
    lines += ["        " + s for s in li(26, regs[26])]
    lines[-1] += "    # and 87654321"
    ops = {"mul": 0, "mulh": 1, "mulhsu": 2, "mulhu": 3}
    small = [("mul", 1, 2), ("mul", 3, 2), ("mulh", 3, 2), ("mulh", 3, 3), ("mulhsu", 3, 2),
             ("mulhsu", 2, 3), ("mulhu", 3, 2), ("mulhu", 3, 3)]
    big = [("mul", 4, 26), ("mulh", 4, 26), ("mulh", 26, 26), ("mulhsu", 26, 4),
           ("mulhsu", 4, 26), ("mulhu", 26, 26), ("mul", 26, 26), ("mulhu", 4, 4)]
    rd = 5
    for op, a, b in small:
        v = model.ref(regs[a], regs[b], ops[op])
        k = model.sx(v ^ 1)
        assert -2048 <= k <= 2047, (op, a, b, hex(v))
        lines.append(f"        {op} x{rd}, x{a}, x{b}".ljust(30) + f"# {v:08X}")
        lines.append(f"        xori x{rd}, x{rd}, {k}")
        rd += 1
    for op, a, b in big:
        v = model.ref(regs[a], regs[b], ops[op])
        lines.append(f"        {op} x{rd}, x{a}, x{b}".ljust(30) + f"# {v:08X}")
        lines += ["        " + s for s in li(28, v)]
        lines.append(f"        xor x{rd}, x{rd}, x28")
        lines.append(f"        sltiu x{rd}, x{rd}, 1")
        rd += 1
    assert rd == 21
    lines += ["        addi x31, x0, 1",
              "        div x31, x1, x2       # stops here: x31 stays 1",
              "        addi x31, x0, 0"]
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: gen.py OUTDIR")
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write_tables(out)
    with open(os.path.join(out, "mul-test.s"), "w") as f:
        f.write(test_program())
    print("wrote", ", ".join(sorted(os.listdir(out))), "to", out)
