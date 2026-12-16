# I/O map test for the board with one Big Memory (lab/iomap/README.md). Results go to words from
# byte 0x40000 (the first writable word); the mod reads them back.
#   0x40000  D0 load (real-time clock), refreshed every pass of the loop
#   0x40004  D4 load (1 kHz counter), refreshed every pass
#   0x40008  D8 load (touch), refreshed every pass
#   0x4000C  E0 .. 0x40018 EC loads (KEYS0 to KEYS3)
#   0x4001C  F0 load (dial)
#   0x40020  F4 load (nothing: 0 expected)
#   0x40024  C0, 0x40028 C4, 0x4002C C8, 0x40030 CC, 0x40034 DC, 0x40038 F8, 0x4003C FC loads
#   0x40040  passes of the loop
#   0x40044  0x600D600D once the stores are done
    .globl _start
_start:
    lui s0, 0x40              # 0x40000
    lw t0, -48(x0)
    sw t0, 0(s0)
    lw t0, -44(x0)
    sw t0, 4(s0)
    lw t0, -40(x0)
    sw t0, 8(s0)
    lw t0, -32(x0)
    sw t0, 12(s0)
    lw t0, -28(x0)
    sw t0, 16(s0)
    lw t0, -24(x0)
    sw t0, 20(s0)
    lw t0, -20(x0)
    sw t0, 24(s0)
    lw t0, -16(x0)
    sw t0, 28(s0)
    lw t0, -12(x0)
    sw t0, 32(s0)
    lw t0, -64(x0)
    sw t0, 36(s0)
    lw t0, -60(x0)
    sw t0, 40(s0)
    lw t0, -56(x0)
    sw t0, 44(s0)
    lw t0, -52(x0)
    sw t0, 48(s0)
    lw t0, -36(x0)
    sw t0, 52(s0)
    lw t0, -8(x0)
    sw t0, 56(s0)
    lw t0, -4(x0)
    sw t0, 60(s0)
    # stores: NUMBER_SCREEN, the text screen, the palette, the vector screen, the pixel screen
    li t0, 0x12345678
    sw t0, -16(x0)
    li t0, 'O'
    sw t0, -12(x0)
    li t0, 'K'
    sw t0, -12(x0)
    li t0, 0x01FF0000         # colour 1 red
    sw t0, -40(x0)
    li t0, 0x0200FF00         # colour 2 green
    sw t0, -40(x0)
    li t0, 0x030000FF         # colour 3 blue
    sw t0, -40(x0)
    li t0, 0x04FFFFFF         # colour 4 white
    sw t0, -40(x0)
    li t0, (8000 << 16) | 8000
    sw t0, -48(x0)            # vector: move
    li t0, (56000 << 16) | 56000
    sw t0, -44(x0)            # vector: draw a diagonal
    # pixel screen: a 40x40 red square at (0, 0), green at (280, 0), blue at (0, 160), white at
    # (280, 160), assuming 320 dots a row
    lui a0, 0x40000           # 0x40000000
    li a1, 0x01010101
    li a2, 0
    jal ra, square
    li a1, 0x02020202
    li a2, 280
    jal ra, square
    li a1, 0x03030303
    li a2, 160 * 320
    jal ra, square
    li a1, 0x04040404
    li a2, 160 * 320 + 280
    jal ra, square
    li t0, 0x600D600D
    sw t0, 68(s0)
    li s1, 0
loop:
    lw t0, -48(x0)
    sw t0, 0(s0)
    lw t0, -44(x0)
    sw t0, 4(s0)
    lw t0, -40(x0)
    sw t0, 8(s0)
    addi s1, s1, 1
    sw s1, 64(s0)
    jal x0, loop

# 40 rows of 10 words a1 from byte a2 of the screen at a0
square:
    add t1, a0, a2
    li t2, 40
1:  li t3, 10
    mv t4, t1
2:  sw a1, 0(t4)
    addi t4, t4, 4
    addi t3, t3, -1
    bnez t3, 2b
    addi t1, t1, 320
    addi t2, t2, -1
    bnez t2, 1b
    jalr x0, 0(ra)
