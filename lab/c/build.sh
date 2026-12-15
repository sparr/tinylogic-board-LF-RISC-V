#!/bin/sh
# Compile a C file for the guide's core: build.sh fib.c  writes fib.elf and fib.s
set -e
name=${1%.c}
clang --target=riscv32-unknown-elf -march=rv32i -mabi=ilp32 -O2 -nostdlib \
    -ffreestanding -fuse-ld=lld -Wl,-T,"$(dirname "$0")/link.ld" -o "$name.elf" "$1"
python3 "$(dirname "$0")/towords.py" "$name.elf" > "$name.s"
