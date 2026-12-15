"""Reference model for chapters 12 to 15: the full RV32I subset the course's Chapter 5 tests.

The ALU follows the guide's design, not the course's per-instruction mux: funct3 picks the
operation for register-register and register-immediate instructions, and a short chain picks
the result for loads, stores, lui, auipc, jal, and jalr. course_result() is the course's own
expression for every instruction; run() checks the two agree on every instruction it executes.

Run it to print the Chapter 5 test program (game assembler text and machine code), the decode
and ALU tables, and the trace.
"""
import model as M

M32 = 0xFFFFFFFF
def sx(v, bits): return v - (1 << bits) if v >> (bits - 1) & 1 else v
def bits(i, hi, lo): return (i >> lo) & ((1 << (hi - lo + 1)) - 1)

# --- encoders ---------------------------------------------------------------------------------
def r(f7, f3, rd, rs1, rs2, op=0x33): return f7 << 25 | rs2 << 20 | rs1 << 15 | f3 << 12 | rd << 7 | op
def i(f3, rd, rs1, imm, op=0x13): return (imm & 0xFFF) << 20 | rs1 << 15 | f3 << 12 | rd << 7 | op
def s(f3, rs1, rs2, imm): return bits(imm & 0xFFF, 11, 5) << 25 | rs2 << 20 | rs1 << 15 | f3 << 12 | (imm & 0x1F) << 7 | 0x23
def u(rd, imm20, op): return (imm20 & 0xFFFFF) << 12 | rd << 7 | op
def b(f3, rs1, rs2, off):
    o = off & 0x1FFF
    return bits(o, 12, 12) << 31 | bits(o, 10, 5) << 25 | rs2 << 20 | rs1 << 15 | f3 << 12 | bits(o, 4, 1) << 8 | bits(o, 11, 11) << 7 | 0x63
def j(rd, off):
    o = off & 0x1FFFFF
    return bits(o, 20, 20) << 31 | bits(o, 10, 1) << 21 | bits(o, 11, 11) << 20 | bits(o, 19, 12) << 12 | rd << 7 | 0x6F

# The course's m4_test_prog, with three changes (asm text for the game's assembler, word):
# - jal x25 and jalr x26 jump over one instruction that would set their register to 0, so a jump
#   that doesn't happen fails its check (the course's land on the next instruction);
# - the end is a call to a function that sets x31 to 1 and returns to done;
# - done and fail are beq loops, which work before jumps are built.
def test_prog():
    p = []
    def a(t, w): p.append((t, w))
    a("addi x1, x0, 21", i(0, 1, 0, 21)); a("addi x2, x0, 7", i(0, 2, 0, 7)); a("addi x3, x0, -4", i(0, 3, 0, -4))
    a("andi x5, x1, 92", i(7, 5, 1, 92)); a("xori x5, x5, 21", i(4, 5, 5, 21))
    a("ori x6, x1, 92", i(6, 6, 1, 92)); a("xori x6, x6, 92", i(4, 6, 6, 92))
    a("addi x7, x1, 7", i(0, 7, 1, 7)); a("xori x7, x7, 29", i(4, 7, 7, 29))
    a("slli x8, x1, 6", i(1, 8, 1, 6)); a("xori x8, x8, 1345", i(4, 8, 8, 1345))
    a("srli x9, x1, 2", i(5, 9, 1, 2)); a("xori x9, x9, 4", i(4, 9, 9, 4))
    a("and x10, x1, x2", r(0, 7, 10, 1, 2)); a("xori x10, x10, 4", i(4, 10, 10, 4))
    a("or x11, x1, x2", r(0, 6, 11, 1, 2)); a("xori x11, x11, 22", i(4, 11, 11, 22))
    a("xor x12, x1, x2", r(0, 4, 12, 1, 2)); a("xori x12, x12, 19", i(4, 12, 12, 19))
    a("add x13, x1, x2", r(0, 0, 13, 1, 2)); a("xori x13, x13, 29", i(4, 13, 13, 29))
    a("sub x14, x1, x2", r(0x20, 0, 14, 1, 2)); a("xori x14, x14, 15", i(4, 14, 14, 15))
    a("sll x15, x2, x2", r(0, 1, 15, 2, 2)); a("xori x15, x15, 897", i(4, 15, 15, 897))
    a("srl x16, x1, x2", r(0, 5, 16, 1, 2)); a("xori x16, x16, 1", i(4, 16, 16, 1))
    a("sltu x17, x2, x1", r(0, 3, 17, 2, 1)); a("xori x17, x17, 0", i(4, 17, 17, 0))
    a("sltiu x18, x2, 21", i(3, 18, 2, 21)); a("xori x18, x18, 0", i(4, 18, 18, 0))
    a("lui x19, 0", u(19, 0, 0x37)); a("xori x19, x19, 1", i(4, 19, 19, 1))
    a("srai x20, x3, 1", i(5, 20, 3, 0x400 | 1)); a("xori x20, x20, -1", i(4, 20, 20, -1))
    a("slt x21, x3, x1", r(0, 2, 21, 3, 1)); a("xori x21, x21, 0", i(4, 21, 21, 0))
    a("slti x22, x3, 1", i(2, 22, 3, 1)); a("xori x22, x22, 0", i(4, 22, 22, 0))
    a("sra x23, x1, x2", r(0x20, 5, 23, 1, 2)); a("xori x23, x23, 1", i(4, 23, 23, 1))
    a("auipc x4, 4", u(4, 4, 0x17)); a("srli x24, x4, 7", i(5, 24, 4, 7)); a("xori x24, x24, 128", i(4, 24, 24, 128))
    a("jal x25, link1", j(25, 8)); a("addi x25, x0, 0", i(0, 25, 0, 0))
    a("link1: auipc x4, 0", u(4, 0, 0x17)); a("sub x25, x4, x25", r(0x20, 0, 25, 4, 25)); a("addi x25, x25, -3", i(0, 25, 25, -3))
    a("jalr x26, 20(x4)", i(0, 26, 4, 20, 0x67)); a("addi x26, x0, 0", i(0, 26, 0, 0))
    a("sub x26, x26, x4", r(0x20, 0, 26, 26, 4)); a("addi x26, x26, -15", i(0, 26, 26, -15))
    a("sw x1, 1(x2)", s(2, 2, 1, 1)); a("lw x27, 1(x2)", i(2, 27, 2, 1, 0x03)); a("xori x27, x27, 20", i(4, 27, 27, 20))
    a("addi x28, x0, 1", i(0, 28, 0, 1)); a("addi x29, x0, 1", i(0, 29, 0, 1)); a("addi x30, x0, 1", i(0, 30, 0, 1))
    a("jal x1, func", j(1, 8))
    a("done: beq x0, x0, done", b(0, 0, 0, 0))
    a("func: addi x31, x0, 1", i(0, 31, 0, 1)); a("jalr x0, 0(x1)", i(0, 0, 1, 0, 0x67))
    a("fail: beq x0, x0, fail", b(0, 0, 0, 0))
    return p

# --- the guide's chips ------------------------------------------------------------------------
DEC2_PM = {  # DEC_BITS patterns: (P, M)
    "IS_LOAD": (0x0003, 0x007F), "IS_LUI": (0x0037, 0x007F), "IS_AUIPC": (0x0017, 0x007F),
    "IS_JAL": (0x006F, 0x007F), "IS_JALR": (0x0067, 0x03FF),
}
def decode2(w):
    d = M.dec_bits(w)
    return {k: int(((d ^ p) & m) == 0) for k, (p, m) in DEC2_PM.items()}
def funct(w): return {"FUNCT3": bits(w, 14, 12), "I30": bits(w, 30, 30)}

def shl_k(a, k): return (a << k) & M32
def shr_k(a, f, k): return (a >> k) | (f & ~(M32 >> k) & M32)
def shl32(a, b):
    for n, k in enumerate((1, 2, 4, 8, 16)):
        if b >> n & 1: a = shl_k(a, k)
    return a
def shr32(a, b, arith):
    f = M32 if (arith and a >> 31) else 0
    for n, k in enumerate((1, 2, 4, 8, 16)):
        if b >> n & 1: a = shr_k(a, f, k)
    return a
def alu(s1, s2, imm, f3, i30, is_r):
    b = s2 if is_r else imm
    add = (s1 + b) & M32; dif = (s1 - b) & M32; bo = int(s1 < b)
    lt = bo ^ (s1 >> 31) ^ (b >> 31)
    outs = [dif if (is_r and i30) else add, shl32(s1, b), lt, bo, s1 ^ b, shr32(s1, b, i30), s1 | b, s1 & b]
    return {"OUT": outs[f3], "SUM": add}
def result(o, d2, is_s, imm, pc4, br_tgt):
    res = o["OUT"]  # loads and stores take their address from SUM, not RESULT
    if d2["IS_LUI"]: res = imm
    if d2["IS_AUIPC"]: res = br_tgt
    if d2["IS_JAL"] or d2["IS_JALR"]: res = pc4
    return res

# --- the course's expressions, for comparison --------------------------------------------------
def course_result(w, s1, s2, imm, pc):
    op, f3, f7 = bits(w, 6, 0), bits(w, 14, 12), bits(w, 31, 25)
    sh = s2 & 31; shi = imm & 31  # the course uses $imm[5:0] for slli/srli; bit 5 is 0 in valid code
    sext = (s1 | (M32 << 32)) if s1 >> 31 else s1
    if op == 0x13:
        return [(s1 + imm) & M32, (s1 << shi) & M32,
                int(sx(s1, 32) < sx(imm, 32)), int(s1 < imm), s1 ^ imm,
                (sext >> shi) & M32 if f7 & 0x20 else s1 >> shi, s1 | imm, s1 & imm][f3]
    if op == 0x33:
        return [(s1 - s2) & M32 if f7 & 0x20 else (s1 + s2) & M32, (s1 << sh) & M32,
                int(sx(s1, 32) < sx(s2, 32)), int(s1 < s2), s1 ^ s2,
                (sext >> sh) & M32 if f7 & 0x20 else s1 >> sh, s1 | s2, s1 & s2][f3]
    if op in (0x03, 0x23): return (s1 + imm) & M32
    if op == 0x37: return imm
    if op == 0x17: return (pc + imm) & M32
    if op in (0x6F, 0x67): return (pc + 4) & M32
    return 0

def run(prog, cycles=80, words=256, jumps=True, dmem=True):
    rom = [w for _, w in prog] + [0] * (words - len(prog))
    pc, rf, mem, rows = 0, [0] * 32, [0] * words, []
    for _ in range(cycles):
        w = rom[(pc >> 2) % words]
        f = M.fields(w); d = M.decode(w); t = M.instr_type(w); d2 = decode2(w); fn = funct(w); im = M.imm(w)
        s1, s2 = rf[f["RS1"] & 31], rf[f["RS2"] & 31]
        pc4 = (pc + 4) & M32; br_tgt = (pc + im) & M32
        o = alu(s1, s2, im, fn["FUNCT3"], fn["I30"], t["IS_R"])
        res = result(o, d2, t["IS_S"], im, pc4, br_tgt)
        if d2["IS_LOAD"] or t["IS_S"]: assert o["SUM"] == course_result(w, s1, s2, im, pc)
        elif not t["IS_B"]: assert res == course_result(w, s1, s2, im, pc), (hex(pc), hex(w), hex(res))
        ld = mem[(o["SUM"] >> 2) % words]
        wd = ld if (d2["IS_LOAD"] and dmem) else res
        we = M.wr_en(w)
        tb = M.taken_br(s1, s2, d)
        nxt = br_tgt if (tb or (jumps and d2["IS_JAL"])) else pc4
        if jumps and d2["IS_JALR"]: nxt = o["SUM"]
        rows.append(dict(sum=o['SUM'], pc=pc, instr=w, s1=s1, s2=s2, imm=im, res=res, ld=ld, wd=wd, we=we, rd=f["RD"], tb=tb, nxt=nxt, **d2))
        if t["IS_S"] and dmem: mem[(o["SUM"] >> 2) % words] = s2
        if we: rf[f["RD"] & 31] = wd
        pc = nxt
    return rows, rf, mem

if __name__ == "__main__":
    P = test_prog()
    print("program:")
    for k, (t, w) in enumerate(P): print(f"  {4*k:02X} {w:08X} {t}")
    rows, rf, mem = run(P)
    print("trace:")
    for n, x in enumerate(rows[:len(P) + 2]):
        print(f"  {n:2d} PC={x['pc']:08X} {x['instr']:08X} SRC1={x['s1']:08X} SRC2={x['s2']:08X} IMM={x['imm']:08X}"
              f" RESULT={x['res']:08X} WD={x['wd']:08X} WE={x['we']} RD={x['rd']} TB={x['tb']} NEXT={x['nxt']:08X}"
              + "".join(f" {k}" for k in DEC2_PM if x[k]))
    print("registers:", " ".join(f"x{k}={v:X}" for k, v in enumerate(rf)))
    done = 4 * next(k for k, (s, _) in enumerate(P) if s.startswith("done:"))
    print("x5..x31 all 1:", all(rf[k] == 1 for k in range(5, 32)), " mem[2] =", hex(mem[2]), " PC at done:", rows[-1]['pc'] == done)
    print("cycles to reach done:", next(n for n, x in enumerate(rows) if x['pc'] == done and x['nxt'] == done))
    for name, kw in [("no jumps", dict(jumps=False)), ("no memory", dict(dmem=False))]:
        _, rf2, _ = run(P, **kw)
        print(name + ": fails", [f"x{k}" for k in range(5, 32) if rf2[k] != 1])
