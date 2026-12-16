# Start-up: set the stack, clear .bss, then tl_start (libc.c) sets up the heap, runs C++
# constructors, and calls main. The program and the file archive are already in the Big Memory:
# the board loads them as one file (../README.md).
    .section .text.start
    .globl _start
_start:
    la sp, __stack_top
    la t0, __bss_start
    la t1, __bss_end
1:  bgeu t0, t1, 2f
    sw zero, 0(t0)
    addi t0, t0, 4
    j 1b
2:  call tl_start
3:  ebreak
    j 3b
