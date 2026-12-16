"""Chip-level model of the table multiplier in additions/multiply.md.

Each function is one chip, wired from the chips below it the way the build steps wire them:
ADD8 is the guide's 8-bit adder with carry in and out, and MUL8 is a ROM lookup. Running this
file checks every chip against Python's own arithmetic, then prints the bench tables.

    python3 model.py            check, then print the tables
    python3 model.py --quick    fewer random cases
"""
import random
import sys

M8, M16, M32 = 0xFF, 0xFFFF, 0xFFFFFFFF


def add8(a, b, ci=0):
    s = a + b + ci
    return s & M8, s >> 8


def add16(a, b, ci=0):
    """ADD16: two ADD8s, the low one's CO into the high one's CI."""
    lo, c = add8(a & M8, b & M8, ci)
    hi, co = add8(a >> 8, b >> 8, c)
    return hi << 8 | lo, co


def add32(a, b, ci=0):
    s = a + b + ci
    return s & M32, s >> 32


def sub32(a, b, bi=0):
    s, co = add32(a, ~b & M32, 1 - bi)
    return s, 1 - co


TABLE = None


def mul8(a, b):
    """MUL8: a ROM with 65536 16-bit words; the address is A in the high byte, B in the low."""
    return TABLE[a << 8 | b]


def mul16(a, b):
    """MUL16 from four MUL8s, an ADD16, and an ADD16 plus an ADD8.

    With a = a1:a0 and b = b1:b0 (bytes), a*b = p00 + (p10 + p01) << 8 + p11 << 16.
    p00 and p11 do not overlap, so L = p11:p00 is a 32-bit word with no adding.
    M = p10 + p01 is 17 bits (ADD16, CO is bit 16). OUT = L + M << 8: bits 0-7 are L's,
    bits 8-31 are L[31:8] + M, a 24-bit add (ADD16 then ADD8).
    """
    a0, a1, b0, b1 = a & M8, a >> 8, b & M8, b >> 8
    p00, p01, p10, p11 = mul8(a0, b0), mul8(a0, b1), mul8(a1, b0), mul8(a1, b1)
    m, m16 = add16(p10, p01)
    l = p11 << 16 | p00
    mid, c = add16(l >> 8 & M16, m)              # bits 8-23
    top, co = add8(l >> 24, m16, c)              # bits 24-31
    assert co == 0
    return top << 24 | mid << 8 | (l & M8)


def mul32(a, b):
    """MUL32 from four MUL16s, an ADD32, and an ADD32 plus an ADD16. Outputs LO and HI.

    The same pattern one level up, with 16-bit halves: L = q11:q00 (64 bits, no adding),
    M = q10 + q01 (ADD32, CO is bit 32), and the product is L + M << 16: bits 0-15 are L's,
    bits 16-63 are L[63:16] + M, a 48-bit add (ADD32 then ADD16).
    """
    a0, a1, b0, b1 = a & M16, a >> 16, b & M16, b >> 16
    q00, q01, q10, q11 = mul16(a0, b0), mul16(a0, b1), mul16(a1, b0), mul16(a1, b1)
    m, m32 = add32(q10, q01)
    mid, c = add32((q11 & M16) << 16 | q00 >> 16, m)   # bits 16-47
    top, co = add16(q11 >> 16, m32, c)                   # bits 48-63
    assert co == 0
    lo = (mid & M16) << 16 | (q00 & M16)
    hi = top << 16 | mid >> 16
    return lo, hi


def mul(a, b, f0, f1):
    """MUL: funct3 000 mul, 001 mulh, 010 mulhsu, 011 mulhu (F2 is 0 for all four).

    Signed rs1 (mulh, mulhsu) is F0 XOR F1; signed rs2 (mulh only) is F0 AND NOT F1.
    A negative signed operand is its unsigned value minus 2^32, so the high word of the
    product loses the other operand once: HI - (rs1 signed and negative ? B : 0)
    - (rs2 signed and negative ? A : 0). The low word is the same for every sign.
    """
    lo, hi = mul32(a, b)
    sa = (f0 ^ f1) & (a >> 31)
    sb = (f0 & (1 - f1)) & (b >> 31)
    h1, _ = sub32(hi, b if sa else 0)
    h2, _ = sub32(h1, a if sb else 0)
    return h2 if (f0 | f1) else lo


# --- reference ------------------------------------------------------------------------------
def sx(v): return v - (1 << 32) if v >> 31 else v


def ref(a, b, f3):
    if f3 == 0: return (a * b) & M32
    if f3 == 1: return (sx(a) * sx(b)) >> 32 & M32
    if f3 == 2: return (sx(a) * b) >> 32 & M32
    if f3 == 3: return (a * b) >> 32 & M32


# --- decode and halt ------------------------------------------------------------------------
def is_m(w):
    """IS_M: an R-type (opcode 0110011) with instruction bit 25 set."""
    return int((w & 0x7F) == 0x33 and (w >> 25) & 1)


def halt_div(w):
    """The divide half of M: IS_M and F2. Zmmul has no divides, so they stop the CPU."""
    return is_m(w) & ((w >> 14) & 1)


def r(f7, f3, rd, rs1, rs2): return f7 << 25 | rs2 << 20 | rs1 << 15 | f3 << 12 | rd << 7 | 0x33


# --- tables ---------------------------------------------------------------------------------
def make_table():
    return [(i >> 8) * (i & M8) for i in range(1 << 16)]


EDGE = [0, 1, 2, 3, 7, 0xFF, 0x100, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0x80000001,
        0xFFFFFFFF, 0xFFFFFFFE, 0x12345678, 0x87654321, 0xDEADBEEF, 0x0000FFFF, 0xFFFF0000,
        0x00FF00FF, 0xFF00FF00, 0x55555555, 0xAAAAAAAA]


def check(n):
    rng = random.Random(1)
    for a in range(0, 1 << 16, 257):
        for b in range(0, 1 << 16, 251):
            assert mul16(a, b) == a * b, (a, b)
    for a in (0, 1, 0xFF, 0x100, 0xFFFF, 0x8000, 0x7FFF):
        for b in (0, 1, 0xFF, 0x100, 0xFFFF, 0x8000, 0x7FFF):
            assert mul16(a, b) == a * b, (a, b)
    pairs = [(a, b) for a in EDGE for b in EDGE]
    pairs += [(rng.getrandbits(32), rng.getrandbits(32)) for _ in range(n)]
    for a, b in pairs:
        lo, hi = mul32(a, b)
        assert hi << 32 | lo == a * b, (a, b)
        for f3 in range(4):
            got = mul(a, b, f3 & 1, f3 >> 1)
            assert got == ref(a, b, f3), (hex(a), hex(b), f3, hex(got))
    # decode: base R-types are not IS_M, M ones are, I-types never are
    for f3 in range(8):
        assert is_m(r(0, f3, 1, 2, 3)) == 0 and is_m(r(0x20, f3, 1, 2, 3)) == 0
        assert is_m(r(1, f3, 1, 2, 3)) == 1
        assert halt_div(r(1, f3, 1, 2, 3)) == (f3 >> 2)
        assert is_m(1 << 25 | f3 << 12 | 0x13) == 0      # slli/srli with bit 25 set
    return len(pairs)


def h8(v): return f"`{v:02X}`"
def h16(v): return f"`{v:04X}`"
def h32(v): return f"`{v:08X}`"


def tables():
    print("MUL8")
    for a, b in [(0, 0), (1, 1), (2, 3), (0x0F, 0x10), (0x10, 0x10), (0x64, 0xC8), (0xFF, 0x02), (0xFF, 0xFF)]:
        print(f"| {h8(a)} | {h8(b)} | {h16(mul8(a, b))} |")
    print("\nMUL16")
    for a, b in [(0, 0x1234), (1, 0x1234), (0x0100, 0x0100), (0x00FF, 0x00FF), (0x1234, 0x5678),
                 (0xFFFF, 0x0002), (0x8000, 0x8000), (0xFFFF, 0xFFFF)]:
        print(f"| {h16(a)} | {h16(b)} | {h32(mul16(a, b))} |")
    print("\nMUL32")
    for a, b in [(0x00000015, 0x00000007), (0x00010000, 0x00010000), (0x12345678, 0x87654321),
                 (0xFFFFFFFF, 0x00000002), (0x80000000, 0x80000000), (0xFFFFFFFF, 0xFFFFFFFF),
                 (0xDEADBEEF, 0x0000FFFF)]:
        lo, hi = mul32(a, b)
        print(f"| {h32(a)} | {h32(b)} | {h32(lo)} | {h32(hi)} |")
    print("\nMUL")
    names = ["mul", "mulh", "mulhsu", "mulhu"]
    for a, b in [(0x00000015, 0x00000007), (0xFFFFFFFC, 0x00000007), (0xFFFFFFFC, 0xFFFFFFF9),
                 (0x80000000, 0x80000000), (0x80000000, 0xFFFFFFFF), (0x12345678, 0x87654321)]:
        for f3 in range(4):
            print(f"| {h32(a)} | {h32(b)} | {f3 & 1} | {f3 >> 1} | {h32(mul(a, b, f3 & 1, f3 >> 1))} | `{names[f3]}` |")


if __name__ == "__main__":
    TABLE = make_table()
    n = check(2000 if "--quick" in sys.argv else 50000)
    print(f"all chips agree with Python on {n} operand pairs x 4 ops\n")
    tables()
