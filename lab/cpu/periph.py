"""The CPU of chapters 12 to 15 with the I/O of chapter 16, for the guide's tables; with lanes=True,
chapter 18's byte and halfword loads and stores, and with halt=True, chapter 19's halt and jalr target.

Address bit 31 picks I/O instead of data memory, and bits 3 and 2 pick the device. With x0 as the
base, a negative offset reaches each one in a single instruction (-16(x0) is FFFFFFF0):

    FFFFFFF0  write: NUMBER_SCREEN, a 32-bit register on a number screen   read: IO_DIAL, a 32-bit dial
    FFFFFFF4  write: the text screen, the low byte as a letter
    FFFFFFF8  read: the keyboard's READY, 1 while a key is waiting
    FFFFFFFC  read: the keyboard's letter code; the next cycle moves the keyboard on to the next key

Writes are told apart by bit 2 alone, so NUMBER_SCREEN also answers at FFFFFFF8 and the text screen at FFFFFFFC.

usage: periph.py [program.s]   with no program, runs chapter 16's program with two keys typed

run() returns the trace, the registers, the data memory, and what each device saw.
"""
import sys
import model as M, rv32 as R

M32 = 0xFFFFFFFF

def io_decode(addr, is_s, is_load):
    io = addr >> 31 & 1
    dev = addr >> 2 & 3
    a2 = addr >> 2 & 1; a3 = addr >> 3 & 1
    return {"IO": io, "MEM_W": int(is_s and not io), "OUT_W": int(is_s and io and not a2),
            "TTY_W": int(is_s and io and a2), "KBD_RD": int(is_load and io and a3 and a2), "DEV": dev}

def store_bytes(d, f3, a):
    """STORE_BYTES: the store data on every lane it may go to, and E, the lanes to write."""
    f0, f1, a0, a1 = f3 & 1, f3 >> 1 & 1, a & 1, a >> 1 & 1
    b, h = d & 0xFF, d & 0xFFFF
    q = d if f1 else (h * 0x10001 if f0 else b * 0x01010101)
    e = 0
    for i in range(4):
        m1 = a1 == i >> 1; m0 = a0 == i & 1
        e |= int(f1 or (m1 and (f0 or m0))) << i
    return q, e

def load_bytes(q, f3, a):
    """LOAD_BYTES: the byte, halfword, or word at the address, extended to 32 bits, a byte at a time.
    Assumes halfwords at even addresses and words at multiples of 4."""
    f0, f1, f2, a0, a1 = f3 & 1, f3 >> 1 & 1, f3 >> 2 & 1, a & 1, a >> 1 & 1
    by = [q >> 8 * i & 0xFF for i in range(4)]
    half_lo, half_hi = (by[2], by[3]) if a1 else (by[0], by[1])
    byte = half_hi if a0 else half_lo
    sign = (half_hi if f0 else byte) >> 7 & (1 - f2)
    fill = 0xFF if sign else 0
    out1 = half_hi if (f0 or f1) else fill
    out2, out3 = (by[2], by[3]) if f1 else (fill, fill)
    return byte | out1 << 8 | out2 << 16 | out3 << 24

def run(prog, cycles=200, words=256, ram=None, keys=(), dial=0, stop_at_done=True, lanes=False, halt=False):
    rom = [w for _, w in prog] + [0] * (words - len(prog))
    mem = list(ram or []) + [0] * (words - len(ram or []))
    pc, rf, rows = 0, [0] * 32, []
    out, tty, keys, kbd_next, prev_next = [], [], list(keys), 0, 0
    for _ in range(cycles):
        if kbd_next and keys and not prev_next: keys.pop(0)   # NEXT rose at this cycle's start
        w = rom[(pc >> 2) % words]
        f = M.fields(w); d = M.decode(w); t = M.instr_type(w); d2 = R.decode2(w); fn = R.funct(w); im = M.imm(w)
        s1, s2 = rf[f["RS1"] & 31], rf[f["RS2"] & 31]
        pc4 = (pc + 4) & M32; br_tgt = (pc + im) & M32
        o = R.alu(s1, s2, im, fn["FUNCT3"], fn["I30"], t["IS_R"])
        res = R.result(o, d2, t["IS_S"], im, pc4, br_tgt)
        f3 = fn["FUNCT3"]
        tb = M.taken_br(s1, s2, d)
        nxt = br_tgt if (tb or d2["IS_JAL"]) else pc4
        if d2["IS_JALR"]: nxt = o["SUM"] & ~1 if halt else o["SUM"]   # chapter 19 clears bit 0
        h = 0
        if halt:   # HALT: SYSTEM opcode, a misaligned load or store, or a jump to an address with bit 1 set
            a = o["SUM"] & 3
            mis = (w & 0x5F) == 0x03 and ((a & 1 and f3 & 3) or (a & 2 and f3 & 2))
            h = int((w & 0x7F) == 0x73 or bool(mis) or bool(nxt & 2))
            if h: nxt = pc
        is_s, is_load = t["IS_S"] and not h, d2["IS_LOAD"] and not h
        io = io_decode(o["SUM"], is_s, is_load)
        dev_data = [dial, 0, int(bool(keys)), keys[0] if keys else 0][io["DEV"]]
        word = mem[(o["SUM"] >> 2) % words]
        if lanes: word = load_bytes(word, f3, o["SUM"] & 3)
        ld = dev_data if io["IO"] else word
        wd = ld if is_load else res
        we = M.wr_en(w) and not h
        rows.append(dict(pc=pc, instr=w, s1=s1, s2=s2, res=res, ld=ld, nxt=nxt, halt=h, **io))
        if io["MEM_W"]:
            k = (o["SUM"] >> 2) % words
            if lanes:
                q, e = store_bytes(s2, f3, o["SUM"] & 3)
                mask = sum(0xFF << 8 * i for i in range(4) if e >> i & 1)
                mem[k] = mem[k] & ~mask & M32 | q & mask
            else:
                mem[k] = s2
        if io["OUT_W"]: out.append(s2)
        if io["TTY_W"]: tty.append(s2 & 0xFF)
        if we: rf[f["RD"] & 31] = wd
        prev_next, kbd_next = kbd_next, io["KBD_RD"]   # the DFF: NEXT is Q, 1 for the cycle after a key load
        pc = nxt
        if stop_at_done and nxt == rows[-1]["pc"]: break
    return rows, rf, mem, out, tty


def hi_prog():
    """Chapter 16's program: HI on the text screen, then copy IO_DIAL to NUMBER_SCREEN and echo keys."""
    p = []
    def a(t, w): p.append((t, w))
    a("addi x10, x0, 72", R.i(0, 10, 0, 72))
    a("sw x10, -12(x0)", R.s(2, 0, 10, -12))
    a("addi x10, x0, 73", R.i(0, 10, 0, 73))
    a("sw x10, -12(x0)", R.s(2, 0, 10, -12))
    a("loop: lw x11, -16(x0)", R.i(2, 11, 0, -16, 0x03))
    a("sw x11, -16(x0)", R.s(2, 0, 11, -16))
    a("lw x12, -8(x0)", R.i(2, 12, 0, -8, 0x03))
    a("beq x12, x0, loop", R.b(0, 12, 0, -12))
    a("lw x13, -4(x0)", R.i(2, 13, 0, -4, 0x03))
    a("sw x13, -12(x0)", R.s(2, 0, 13, -12))
    a("jal x0, loop", R.j(0, -24))
    return p


def words(path):
    """A program from towords.py's .word lines."""
    p = []
    for line in open(path):
        if line.startswith(".word"):
            w, t = line.split("#", 1)
            p.append((t.strip(), int(w.split()[1], 16)))
    return p


if __name__ == "__main__":
    if len(sys.argv) > 1:
        P = words(sys.argv[1])
        rows, rf, mem, out, tty = run(P, cycles=100000, lanes=True, halt=True)
        print(f"{len(rows)} cycles, PC held at {rows[-1]['pc']:X}")
        print("screen:", "".join(chr(c) for c in tty))
        print("NUMBER_SCREEN:", f"{out[-1]:08X}" if out else "never written")
        sys.exit()
    P = hi_prog()
    for k, (t, w) in enumerate(P): print(f"| {k} | `{4*k:02X}` | `{w:08X}` | `{t}` |")
    rows, rf, mem, out, tty = run(P, cycles=60, keys=[ord("O"), ord("K")], dial=0x2A, stop_at_done=False)
    print("tty:", "".join(chr(c) for c in tty), " out:", [hex(v) for v in out[:3]], "...")
    for x in rows[:24]:
        print(f"  {x['pc']:02X} {P[x['pc']>>2][0]:24s} SUM-IO={x['IO']} DEV={x['DEV']} ld={x['ld']:X}")
