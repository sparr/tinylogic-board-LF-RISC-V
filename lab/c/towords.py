#!/usr/bin/env python3
"""Print a linked program as .word lines for the instruction memory's ASM tab.

usage: towords.py program.elf > program.s

Each line has the instruction's disassembly as a comment. Fails if the program
has initialized data, which would have to go into the data memory as well.
"""
import re, subprocess, sys

elf = sys.argv[1]
heads = subprocess.run(["llvm-objdump", "-h", elf], capture_output=True, text=True, check=True).stdout
for line in heads.splitlines():
    f = line.split()
    if len(f) >= 3 and f[1].startswith((".rodata", ".srodata", ".data", ".sdata")) and int(f[2], 16):
        sys.exit(f"{elf}: section {f[1]} has data; this core has no way to load it")
dis = subprocess.run(["llvm-objdump", "-d", "-M", "no-aliases", "-M", "numeric", elf],
                     capture_output=True, text=True, check=True).stdout
for line in dis.splitlines():
    m = re.match(r"\s*([0-9a-f]+):\s+([0-9a-f]{8})\s+(.*)", line)
    if m:
        w = int(m.group(2), 16)
        print(f".word 0x{w:08x}  # {int(m.group(1), 16):04x}: {' '.join(m.group(3).split())}")
