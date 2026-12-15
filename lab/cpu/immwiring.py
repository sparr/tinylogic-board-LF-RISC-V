"""The IMM chip's wiring, as written in decode.md: per format, four bytes; each byte is 'S' (the sign
byte), None (unwired, 0), or a list of 8 sources for bits 0..7: an instr bit number, 'S' (instr[31]), or None."""
from model import *
from tables import ALL
S = 'S'
FMT = {
    "IS_I": [list(range(20, 28)), [28, 29, 30, S, S, S, S, S], S, S],
    "IS_S": [[7, 8, 9, 10, 11, 25, 26, 27], [28, 29, 30, S, S, S, S, S], S, S],
    "IS_B": [[None, 8, 9, 10, 11, 25, 26, 27], [28, 29, 30, 7, S, S, S, S], S, S],
    "IS_U": [None, [None] * 4 + [12, 13, 14, 15], list(range(16, 24)), list(range(24, 32))],
    "IS_J": [[None] + list(range(21, 28)), [28, 29, 30, 20, 12, 13, 14, 15], [16, 17, 18, 19, S, S, S, S], S],
}
def build(i, fmt):
    v = 0
    for k, byte in enumerate(fmt):
        for b in range(8):
            src = 31 if byte == S else (None if byte is None else byte[b])
            if src == S: src = 31
            if src is not None and (i >> src) & 1: v |= 1 << (8 * k + b)
    return v
def imm_chip(i):
    t = instr_type(i); v = 0
    for k in ["IS_J", "IS_U", "IS_B", "IS_S", "IS_I"]:  # the MUX2X32 chain, last wins
        if t[k]: v = build(i, FMT[k])
    return v
import random
random.seed(2)
words = [w for _, w in ALL] + [random.getrandbits(32) | 3 for _ in range(50000)]
for w in words: assert imm_chip(w) == imm(w), hex(w)
print("IMM wiring agrees with the model on", len(words), "words")
