/* __udivsi3: a0 = a0 / a1, unsigned; a divisor of 0 gives all ones, as the M extension's divu.
   Lines the divisor up under the dividend's top bit, then subtracts back down: as many steps as
   the quotient has bits, where compiler-rt's loop also counts leading zeros in software. */
    .text
    .globl __udivsi3
    .type __udivsi3, @function
__udivsi3:
    beqz a1, 5f
    bltu a0, a1, 6f
    li a2, 1                /* the quotient bit that the divisor stands for */
    srli t0, a0, 1
1:  bltu t0, a1, 2f         /* stop once the divisor is over half the dividend */
    slli a1, a1, 1
    slli a2, a2, 1
    j 1b
2:  li a3, 0
3:  bltu a0, a1, 4f
    sub a0, a0, a1
    or a3, a3, a2
4:  srli a1, a1, 1
    srli a2, a2, 1
    bnez a2, 3b
    mv a0, a3
    ret
5:  li a0, -1
    ret
6:  li a0, 0
    ret
    .size __udivsi3, . - __udivsi3
