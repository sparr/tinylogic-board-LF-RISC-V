"""Tables for chapters 12 to 15, from rv32.py. Run it and copy what a chapter needs."""
import model as M, rv32 as R

def h(v, n=8): return f"`{v:0{n}X}`"
P = R.test_prog()

print("## ROM listing")
for k, (t, w) in enumerate(P): print(f"| {k} | `{4*k:02X}` | `{w:08X}` | `{t}` |")

print("\n## FUNCT")
for t, w in [("add x13, x1, x2", None), ("sub x14, x1, x2", None), ("slli x8, x1, 6", None), ("srai x20, x3, 1", None),
             ("sra x23, x1, x2", None), ("andi x5, x1, 92", None), ("sltiu x18, x2, 21", None), ("sw x1, 1(x2)", None)]:
    w = dict(P)[t]; f3 = R.bits(w, 14, 12)
    print(f"| {h(w)} | {f3 & 1} | {f3 >> 1 & 1} | {f3 >> 2} | {R.bits(w, 30, 30)} | `{t}` |")

print("\n## DECODE2")
for t in ["lw x27, 1(x2)", "lui x19, 0", "auipc x4, 4", "jal x25, link1", "jalr x26, 16(x4)", "done: jal x0, done", "sw x1, 1(x2)", "addi x1, x0, 21"]:
    w = dict(P)[t]; d = R.decode2(w)
    print(f"| {h(w)} | {', '.join('`'+k+'`' for k in d if d[k]) or 'none'} | `{t}` |")

print("\n## SHL32")
for a, b in [(0x15, 0), (0x15, 1), (0x15, 6), (0x15, 0x1F), (0x12345678, 4), (0x12345678, 8), (0x12345678, 16), (0x80000001, 0x21), (0xFFFFFFFF, 31)]:
    print(f"| {h(a)} | {h(b)} | {h(R.shl32(a, b & 31))} |")
print("\n## SHR32")
for a, b, ar in [(0x15, 2, 0), (0x15, 7, 0), (0x80000000, 1, 0), (0x80000000, 1, 1), (0x80000000, 31, 1), (0xFFFFFFFC, 1, 1), (0x12345678, 4, 1), (0x87654321, 16, 0), (0x87654321, 16, 1), (0x87654321, 0x24, 1)]:
    print(f"| {h(a)} | {h(b)} | {ar} | {h(R.shr32(a, b & 31, ar))} |")

print("\n## ALU")
rows = [("add", 0x15, 7, 0, 1, 0, 0), ("sub", 0x15, 7, 0, 1, 0, 1), ("addi -4", 0x15, 7, 0xFFFFFFFC, 0, 0, 0),
        ("addi, bit 10 set", 0x15, 7, 0x400, 0, 0, 1), ("sll", 7, 7, 0, 1, 1, 0), ("slli", 0x15, 0, 6, 0, 1, 0),
        ("slt", 0xFFFFFFFC, 0x15, 0, 1, 2, 0), ("sltu", 0xFFFFFFFC, 0x15, 0, 1, 3, 0), ("slti", 0xFFFFFFFC, 0, 1, 0, 2, 0), ("sltiu", 7, 0, 0x15, 0, 3, 0),
        ("xor", 0x15, 7, 0, 1, 4, 0), ("srl", 0x15, 7, 0, 1, 5, 0), ("sra", 0xFFFFFFFC, 1, 0, 1, 5, 1), ("srai", 0xFFFFFFFC, 0, 0x401, 0, 5, 1),
        ("or", 0x15, 7, 0, 1, 6, 0), ("andi", 0x15, 0, 0x5C, 0, 7, 0)]
for name, s1, s2, im, isr, f3, i30 in rows:
    o = R.alu(s1, s2, im, f3, i30, isr)
    print(f"| {h(s1)} | {h(s2)} | {h(im)} | {isr} | {f3&1} | {f3>>1&1} | {f3>>2} | {i30} | {h(o['OUT'])} | {h(o['SUM'])} | {name} |")

def trace(rows, n0, n1, mem=False):
    for x in rows[n0:n1]:
        t = R.test_prog()[(x['pc'] >> 2)][0] if (x['pc'] >> 2) < len(P) else ""
        extra = f" {h(x['ld'])} |" if mem else ""
        print(f"| {h(x['pc'])} | {h(x['s1'])} | {h(x['s2'])} | {h(x['res'])} |{extra} `{t}` |")

print("\n## ch13 run (no jumps, no memory)")
rows, rf, mem = R.run(P, cycles=70, jumps=False, dmem=False)
trace(rows, 0, 61)
print("regs", " ".join(f"x{k}={v:X}" for k, v in enumerate(rf)))
print("\n## ch14 run (jumps, no memory)")
rows, rf, mem = R.run(P, cycles=70, dmem=False)
trace(rows, 44, 60)
print("regs", " ".join(f"x{k}={v:X}" for k, v in enumerate(rf)))
print("\n## ch15 run")
rows, rf, mem = R.run(P, cycles=70)
trace(rows, 48, 60, mem=True)
print("regs", " ".join(f"x{k}={v:X}" for k, v in enumerate(rf)))

print("\n## call program")
def i(*a, **k): return R.i(*a, **k)
CP = [("addi x10, x0, 5", R.i(0, 10, 0, 5)), ("jal x1, double", R.j(1, 12)), ("addi x11, x10, 0", R.i(0, 11, 10, 0)),
      ("stop: jal x0, stop", R.j(0, 0)), ("double: add x10, x10, x10", R.r(0, 0, 10, 10, 10)), ("jalr x0, 0(x1)", R.i(0, 0, 1, 0, 0x67))]
for k, (t, w) in enumerate(CP): print(f"  {4*k:02X} {w:08X} {t}")
rows, rf, mem = R.run(CP, cycles=8)
for x in rows: print(f"| {h(x['pc'])} | {h(x['s1'])} | {h(x['res'])} | {h(x['nxt'])} | `{CP[x['pc']>>2][0]}` |")
print("regs x1", hex(rf[1]), "x10", hex(rf[10]), "x11", hex(rf[11]))
