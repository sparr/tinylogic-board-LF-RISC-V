"""Bench tables for chapters 8-11, from model.py, plus gate-level checks of the chip designs."""
import random
from model import *

def enc_s(f3, rs1, rs2, off): o = off & 0xFFF; return ((o >> 5) << 25) | (rs2 << 20) | (rs1 << 15) | (f3 << 12) | ((o & 0x1F) << 7) | 0x23
def enc_u(op, rd, v): return (v << 12) | (rd << 7) | op
def enc_j(rd, off):
    o = off & 0x1FFFFF
    return (((o >> 20) & 1) << 31) | (((o >> 1) & 0x3FF) << 21) | (((o >> 11) & 1) << 20) | (((o >> 12) & 0xFF) << 12) | (rd << 7) | 0x6F
EXTRA = [
    ("sw x5, 8(x2)", enc_s(2, 2, 5, 8)),
    ("lw x6, -4(x2)", enc_i(0x03, 6, 2, 2, -4)),
    ("lui x1, 0x12345", enc_u(0x37, 1, 0x12345)),
    ("jal x1, -16", enc_j(1, -16)),
    ("sub x3, x1, x2", enc_r(0x33, 3, 0, 1, 2, 0x20)),
    ("beq x1, x2, 2048", enc_b(0, 1, 2, -2048 & 0xFFF if False else 2046)),
    ("bgeu x1, x2, -4", enc_b(7, 1, 2, -4)),
]
ALL = PROG + EXTRA
H = lambda v, n=8: f"`{v:0{n}X}`"

# ---- gate-level designs ----
def g_nand(*a): return int(not all(a))
def g_nor(*a): return int(not any(a))
def g_xor(a, b): return a ^ b
def g_match8(a, p, m):
    ok = [g_nand((m >> i) & 1, g_xor((a >> i) & 1, (p >> i) & 1)) for i in range(8)]
    return g_nor(g_nand(*ok[0:3]), g_nand(*ok[3:6]), g_nand(*ok[6:8]))
def g_match16(a, pm):
    p, m = pm & 0xFFFF, pm >> 16
    return int(g_match8(a & 0xFF, p & 0xFF, m & 0xFF) and g_match8(a >> 8, p >> 8, m >> 8))
def g_zero8(a): b = [(a >> i) & 1 for i in range(8)]; return g_nor(int(any(b[0:3])), int(any(b[3:6])), int(any(b[6:8])))
def g_zero32(a): z = [g_zero8((a >> (8 * k)) & 0xFF) for k in range(4)]; return int(z[0] and z[1] and z[2] and z[3])
def g_aoi22(a, b, c, d): return int(not ((a and b) or (c and d)))
def g_taken(s1, s2, d):
    dif = (s1 - s2) & M32; ltu = int(s1 < s2)  # SUB32: BO = A < B
    eq = g_zero32(dif); lt = ltu ^ ((s1 >> 31) ^ (s2 >> 31))
    x = g_aoi22(d["IS_BEQ"], eq, d["IS_BNE"], 1 - eq); y = g_aoi22(d["IS_BLT"], lt, d["IS_BGE"], 1 - lt)
    z = g_aoi22(d["IS_BLTU"], ltu, d["IS_BGEU"], 1 - ltu)
    return g_nand(x, y, z)
def g_wr_en(rd, t):
    rdv = int(t["IS_R"] or t["IS_I"] or t["IS_U"] or t["IS_J"]); nz = int(any((rd >> i) & 1 for i in range(5)))
    return rdv & nz

def main():
    random.seed(1)
    for _ in range(20000):
        a, p, m = (random.getrandbits(8) for _ in range(3))
        assert g_match8(a, p, m) == int(((a ^ p) & m) == 0)
        a16 = random.getrandbits(16); pm = random.getrandbits(32)
        if random.random() < .3: pm = (pm & 0xFFFF0000) | (a16 ^ (random.getrandbits(16) & ~(pm >> 16) & 0xFFFF))
        assert g_match16(a16, pm) == match16(a16, pm)
        v = random.getrandbits(32) if random.random() < .7 else (1 << random.randrange(32)) * random.getrandbits(1)
        assert g_zero32(v) == int(v == 0)
        s1 = random.getrandbits(32); s2 = s1 if random.random() < .2 else random.getrandbits(32)
        kind = random.choice(list(INSTR_PM)); d = {k: int(k == kind) for k in INSTR_PM}
        assert g_taken(s1, s2, d) == taken_br(s1, s2, d)
    for t, w in ALL:
        assert g_wr_en(fields(w)["RD"], instr_type(w)) == wr_en(w)
    print("gate-level designs agree with the model")

    print("\nWORDADDR")
    for a in [0, 4, 0x1C, 7, 0x3FC, 0x400, 0xFFFFFFFF]: print(f"| {H(a)} | {H(wordaddr(a),2)} |")

    print("\nMATCH8 (A, P, M, OUT)")
    for a, p, m in [(0x13, 0x13, 0xFF), (0x33, 0x13, 0xFF), (0x33, 0x13, 0xDF), (0xA5, 0x00, 0x00), (0xA5, 0x5A, 0x01), (0xA5, 0x5A, 0xF0), (0xFF, 0xFE, 0x7F)]:
        print(f"| {H(a,2)} | {H(p,2)} | {H(m,2)} | {match8 if False else int(((a^p)&m)==0)} |")

    print("\nMATCH16 (A, PM, OUT)")
    for a, pm in [(0x0013, 0x03FF0013), (0x0413, 0x03FF0013), (0x0413, 0x07FF0013), (0x0033, 0x07FF0033), (0x0433, 0x07FF0033), (0x0663, 0x03FF0263), (0xFFFF, 0x00000000), (0x1234, 0xFFFF1234), (0x1234, 0xFFFF1235)]:
        print(f"| {H(a,4)} | {H(pm)} | {match16(a, pm)} |")

    print("\nper instruction: INSTR, DEC_BITS, RD RS1 RS2, types, IMM, decode")
    for t, w in ALL:
        f = fields(w); ty = "".join(k[3] for k, v in instr_type(w).items() if v)
        dc = ",".join(k for k, v in decode(w).items() if v)
        print(f"| `{t}` | {H(w)} | {H(dec_bits(w),4)} | {H(f['RD'],2)} | {H(f['RS1'],2)} | {H(f['RS2'],2)} | {ty} | {H(imm(w))} | {dc} | WR_EN={wr_en(w)}")

    print("\nSUBSET_ALU (SRC1, SRC2, IMM, IS_ADDI, IS_ADD, RESULT)")
    for s1, s2, im, ai, ad in [(5, 7, 0x10, 1, 0), (5, 7, 0x10, 0, 1), (5, 7, 0x10, 0, 0), (0x2D, 0, 0xFFFFFFD4, 1, 0), (0xFFFFFFFF, 1, 0, 0, 1), (0x12345678, 0x11111111, 0xFFFFFFFF, 1, 0)]:
        print(f"| {H(s1)} | {H(s2)} | {H(im)} | {ai} | {ad} | {H(alu1(s1, s2, im, ai, ad))} |")

    print("\nZERO32")
    for v in [0, 1, 0x80000000, 0x00010000, 0xFFFFFFFF]: print(f"| {H(v)} | {int(v==0)} |")

    print("\nTAKEN_BR (SRC1, SRC2, then 6 columns BEQ BNE BLT BGE BLTU BGEU)")
    for s1, s2 in [(5, 5), (2, 0xA), (0xA, 2), (0xFFFFFFFF, 1), (1, 0xFFFFFFFF), (0x80000000, 0x7FFFFFFF)]:
        row = [taken_br(s1, s2, {k: int(k == kk) for k in INSTR_PM}) for kk in ["IS_BEQ", "IS_BNE", "IS_BLT", "IS_BGE", "IS_BLTU", "IS_BGEU"]]
        print(f"| {H(s1)} | {H(s2)} | " + " | ".join(map(str, row)) + " |")


if __name__ == "__main__":
    main()
