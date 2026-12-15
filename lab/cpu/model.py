"""Reference model for guide chapters 7-11: assembler for the sum program, the subset core,
and each chip the chapters build. Prints the tables the chapters use."""
M32 = 0xFFFFFFFF

def enc_i(op, rd, f3, rs1, imm): return ((imm & 0xFFF) << 20) | (rs1 << 15) | (f3 << 12) | (rd << 7) | op
def enc_r(op, rd, f3, rs1, rs2, f7): return (f7 << 25) | (rs2 << 20) | (rs1 << 15) | (f3 << 12) | (rd << 7) | op
def enc_b(f3, rs1, rs2, off):
    o = off & 0x1FFF
    return (((o >> 12) & 1) << 31) | (((o >> 5) & 0x3F) << 25) | (rs2 << 20) | (rs1 << 15) | (f3 << 12) | (((o >> 1) & 0xF) << 8) | (((o >> 11) & 1) << 7) | 0x63

PROG = [
    ("addi x14, x0, 0", enc_i(0x13, 14, 0, 0, 0)),
    ("addi x12, x0, 10", enc_i(0x13, 12, 0, 0, 10)),
    ("addi x13, x0, 1", enc_i(0x13, 13, 0, 0, 1)),
    ("add x14, x13, x14", enc_r(0x33, 14, 0, 13, 14, 0)),
    ("addi x13, x13, 1", enc_i(0x13, 13, 0, 13, 1)),
    ("blt x13, x12, loop", enc_b(4, 13, 12, -8)),
    ("addi x30, x14, -44", enc_i(0x13, 30, 0, 14, -44)),
    ("bge x0, x0, done", enc_b(5, 0, 0, 0)),
]

def bits(x, hi, lo): return (x >> lo) & ((1 << (hi - lo + 1)) - 1)
def sx(v, n): return v - (1 << n) if v >> (n - 1) & 1 else v

# ---- chips ----
def wordaddr(a): return bits(a, 9, 2)
def match16(a, pm): p, m = pm & 0xFFFF, pm >> 16; return int(((a ^ p) & m) == 0)
def dec_bits(i): return (bits(i, 30, 30) << 10) | (bits(i, 14, 12) << 7) | bits(i, 6, 0)
def fields(i): return dict(RD=bits(i, 11, 7), RS1=bits(i, 19, 15), RS2=bits(i, 24, 20))
TYPE_PM = {  # (pattern on dec_bits bits 6:2) -> PM dial values: mask<<16 | pattern, bits 6:2 only
    "IS_I": [(0b11110, 0b00000), (0b11101, 0b00100), (0b11111, 0b11001)],
    "IS_R": [(0b11111, 0b01011), (0b11101, 0b01100), (0b11111, 0b10100)],
    "IS_S": [(0b11110, 0b01000)],
    "IS_B": [(0b11111, 0b11000)],
    "IS_U": [(0b10111, 0b00101)],
    "IS_J": [(0b11111, 0b11011)],
}
def pmval(mask5, pat5): return ((mask5 << 2) << 16) | (pat5 << 2)
def instr_type(i):
    d = dec_bits(i)
    return {k: int(any(match16(d, pmval(m, p)) for m, p in v)) for k, v in TYPE_PM.items()}
INSTR_PM = {  # course: $is_x = $dec_bits ==? 11'b...
    "IS_ADDI": (0x3FF, 0x013), "IS_ADD": (0x7FF, 0x033),
    "IS_BEQ": (0x3FF, 0x063), "IS_BNE": (0x3FF, 0x0E3), "IS_BLT": (0x3FF, 0x263),
    "IS_BGE": (0x3FF, 0x2E3), "IS_BLTU": (0x3FF, 0x363), "IS_BGEU": (0x3FF, 0x3E3),
}
def decode(i): d = dec_bits(i); return {k: match16(d, (m << 16) | p) for k, (m, p) in INSTR_PM.items()}
def imm(i):
    t = instr_type(i); s = bits(i, 31, 31)
    if t["IS_I"]: v = sx(bits(i, 31, 20), 12)
    elif t["IS_S"]: v = sx((bits(i, 31, 25) << 5) | bits(i, 11, 7), 12)
    elif t["IS_B"]: v = sx((s << 12) | (bits(i, 7, 7) << 11) | (bits(i, 30, 25) << 5) | (bits(i, 11, 8) << 1), 13)
    elif t["IS_U"]: v = bits(i, 31, 12) << 12
    elif t["IS_J"]: v = sx((s << 20) | (bits(i, 19, 12) << 12) | (bits(i, 20, 20) << 11) | (bits(i, 30, 21) << 1), 21)
    else: v = 0
    return v & M32
def wr_en(i):
    t = instr_type(i); rdv = t["IS_R"] or t["IS_I"] or t["IS_U"] or t["IS_J"]
    return int(bool(rdv) and fields(i)["RD"] != 0)
def alu1(s1, s2, im, is_addi, is_add):
    op2 = im if is_addi else s2
    return ((s1 + op2) & M32) if (is_addi or is_add) else 0
def taken_br(s1, s2, d):
    eq = s1 == s2; ltu = s1 < s2; lt = ltu ^ ((s1 >> 31) != (s2 >> 31))
    return int(d["IS_BEQ"] and eq or d["IS_BNE"] and not eq or d["IS_BLT"] and lt or d["IS_BGE"] and not lt
               or d["IS_BLTU"] and ltu or d["IS_BGEU"] and not ltu)

# ---- the subset core ----
def run(prog, cycles, branches=True, alu=True):
    mem = [w for _, w in prog] + [0] * (256 - len(prog))
    pc, rf, rows = 0, [0] * 32, []
    for _ in range(cycles):
        i = mem[wordaddr(pc)]; d = decode(i); f = fields(i); im = imm(i)
        s1, s2 = rf[f["RS1"]], rf[f["RS2"]]
        res = alu1(s1, s2, im, d["IS_ADDI"], d["IS_ADD"]) if alu else 0
        we = wr_en(i) if alu else 0
        tb = taken_br(s1, s2, d) if branches else 0
        nxt = (pc + im) & M32 if tb else (pc + 4) & M32
        rows.append(dict(pc=pc, instr=i, res=res, we=we, rd=f["RD"], tb=tb, s1=s1, s2=s2, imm=im))
        if we: rf[f["RD"]] = res
        pc = nxt
    return rows, rf

if __name__ == "__main__":
    print("program:")
    for k, (t, w) in enumerate(PROG): print(f"  {4*k:02X} {w:08X} {t}")
    print("dec_bits / types / imm / fields / decode / wr_en:")
    for t, w in PROG:
        ty = [k for k, v in instr_type(w).items() if v]; dc = [k for k, v in decode(w).items() if v]
        print(f"  {t:20s} DEC_BITS={dec_bits(w):04X} {ty} IMM={imm(w):08X} {fields(w)} {dc} WR_EN={wr_en(w)}")
    print("type P/M dials:")
    for k, v in TYPE_PM.items(): print("  ", k, [f"P={pmval(m,p)&0xFFFF:04X} M={pmval(m,p)>>16:04X}" for m, p in v])
    print("instr P/M dials:")
    for k, (m, p) in INSTR_PM.items(): print("  ", k, f"P={p:04X} M={m:04X}")
    for name, kw in [("ch10 (no branches)", dict(branches=False)), ("ch11", {})]:
        rows, rf = run(PROG, 60 if name == "ch11" else 12, **kw)
        print(name)
        for n, r in enumerate(rows):
            print(f"  {n:2d} PC={r['pc']:08X} INSTR={r['instr']:08X} SRC1={r['s1']:08X} SRC2={r['s2']:08X} IMM={r['imm']:08X} RESULT={r['res']:08X} WE={r['we']} RD={r['rd']} TB={r['tb']}")
        print("  x12..x14, x30 =", rf[12], rf[13], rf[14], rf[30])
