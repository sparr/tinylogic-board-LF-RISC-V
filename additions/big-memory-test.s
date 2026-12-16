# Big memory test: the whole CPU, run from one 16 MB memory, with the pixel screen.
# Load it into the big memory (ASM tab), reset, and run at MAX.
#
# The text screen prints a title, then a . for each check that passes. A check
# that fails prints its name, what it got, and what it wanted, in hex, on a line
# of its own. The last line is PASS and the number of checks, or FAIL, how many
# failed, and the number of checks. Then the CPU stops on the ecall at the end,
# with HALT lit.
#
# NUMBER_SCREEN at the end: 600D0043 (passed, 67 checks, in hex) or BAD000nn
# (nn checks failed). Checked on an emulator: 67 checks, 79,637 cycles;
# without write protection (--no-protect), the three PROTECT checks fail.
#
# The pixel screen, at the end: eight upright bars, from left to right white,
# yellow, cyan, green, magenta, red, blue, and black, with a black diagonal line
# one dot wide from the top left corner down to the bottom of the red bar's left
# edge. The text screen's dots have a space in them, from the device check.
#
# What the checks cover:
#   every RV32I instruction (except ecall and ebreak, which stop the CPU: the
#   last instruction), byte and halfword loads and stores, the four Zmmul
#   multiplies, x0, jalr clearing bit 0, a stack at the top of memory;
#   the program read as data (lw of code, lbu of the strings at the end);
#   code that writes instructions into memory above 00040000 and runs them;
#   write protection: stores to 00000000 to 0003FFFF are ignored (sw and sb
#   into the program's data, and the last protected word), and 00040000 is
#   not protected;
#   the top of the 16 MB, and the 16 MB repeating above that;
#   stores to the screen and to devices leaving the memory alone, and stores to
#   the memory leaving the screen alone; whole-word and byte reads and writes of
#   the screen.
# Not covered: the vector screen and the keyboard (screens-test.s and
# keyboard-test.s), and the stops for a misaligned access, a jump to an address
# with bit 1 set, and a divide (guide/halt.md and multiply-test.s), since each
# of those stops the CPU.
#
# Registers kept through the test:
#   s0 failures, s1 checks run, sp the stack,
#   s5 21, s6 7, s7 -4, s8 12345678, s9 87654321,
#   s10 40000000 (the pixel screen), s11 00100000 (a free spot in memory).

start:
    addi s0, zero, 0          # word 0 of memory, read back by the CODE check
    addi s1, zero, 0
    li   sp, 0x01000000       # the stack grows down from the top of 16 MB
    li   s5, 21
    li   s6, 7
    li   s7, -4
    li   s8, 0x12345678
    li   s9, 0x87654321
    li   s10, 0x40000000
    li   s11, 0x00100000
    la   a0, title
    call puts

# --- register and immediate arithmetic ---
    add  a0, s5, s6
    li   a1, 28
    la   a2, n_add
    call check
    sub  a0, s6, s5
    li   a1, -14
    la   a2, n_sub
    call check
    sll  a0, s8, s6
    li   a1, 0x1A2B3C00
    la   a2, n_sll
    call check
    li   t0, 39               # shifts use only the low 5 bits: 39 is 7
    sll  a0, s8, t0
    li   a1, 0x1A2B3C00
    la   a2, n_sll5
    call check
    slt  a0, s7, s5
    li   a1, 1
    la   a2, n_slt
    call check
    sltu a0, s7, s5
    li   a1, 0
    la   a2, n_sltu
    call check
    xor  a0, s8, s9
    li   a1, 0x95511559
    la   a2, n_xor
    call check
    srl  a0, s9, s6
    li   a1, 0x010ECA86
    la   a2, n_srl
    call check
    sra  a0, s9, s6
    li   a1, 0xFF0ECA86
    la   a2, n_sra
    call check
    or   a0, s8, s9
    li   a1, 0x97755779
    la   a2, n_or
    call check
    and  a0, s8, s9
    li   a1, 0x02244220
    la   a2, n_and
    call check
    addi a0, s5, -30
    li   a1, -9
    la   a2, n_addi
    call check
    slti a0, s7, -3
    li   a1, 1
    la   a2, n_slti
    call check
    sltiu a0, s5, -1          # -1 is the largest unsigned number
    li   a1, 1
    la   a2, n_sltiu
    call check
    xori a0, s8, -1
    li   a1, 0xEDCBA987
    la   a2, n_xori
    call check
    ori  a0, s5, 0x700
    li   a1, 0x715
    la   a2, n_ori
    call check
    andi a0, s9, 0xF0
    li   a1, 0x20
    la   a2, n_andi
    call check
    slli a0, s5, 28
    li   a1, 0x50000000
    la   a2, n_slli
    call check
    srli a0, s9, 4
    li   a1, 0x08765432
    la   a2, n_srli
    call check
    srai a0, s9, 4
    li   a1, 0xF8765432
    la   a2, n_srai
    call check
    lui  a0, 0xABCDE
    li   a1, 0xABCDE000
    la   a2, n_lui
    call check
auipc_here:
    auipc a0, 1
    la   a1, auipc_here
    li   t0, 0x1000
    add  a1, a1, t0
    la   a2, n_auipc
    call check
    addi zero, s5, 0          # x0 stays 0
    add  a0, zero, zero
    li   a1, 0
    la   a2, n_x0
    call check
    li   a0, 1
    fence                     # does nothing on this CPU
    li   a1, 1
    la   a2, n_fence
    call check

# --- branches: a0 gets a bit for each one that goes the wrong way, which
# the failure line shows ---
    li   a0, 0
    beq  s5, s5, 1f           # taken
    ori  a0, a0, 0x001
1:  bne  s5, s6, 1f
    ori  a0, a0, 0x002
1:  blt  s7, s5, 1f           # -4 < 21 signed
    ori  a0, a0, 0x004
1:  bge  s5, s7, 1f
    ori  a0, a0, 0x008
1:  bge  s5, s5, 1f           # equal
    ori  a0, a0, 0x010
1:  bltu s5, s7, 1f           # 21 < FFFFFFFC unsigned
    ori  a0, a0, 0x020
1:  bgeu s7, s5, 1f
    ori  a0, a0, 0x040
1:  li   a1, 0
    la   a2, n_taken
    call check
    li   a0, 0
    beq  s5, s6, 1f           # not taken
    j    2f
1:  ori  a0, a0, 0x01
2:  bne  s5, s5, 1f
    j    2f
1:  ori  a0, a0, 0x02
2:  blt  s5, s7, 1f
    j    2f
1:  ori  a0, a0, 0x04
2:  bltu s7, s5, 1f
    j    2f
1:  ori  a0, a0, 0x08
2:  bgeu s5, s7, 1f
    j    2f
1:  ori  a0, a0, 0x10
2:  bge  s7, s5, 1f
    j    2f
1:  ori  a0, a0, 0x20
2:  li   a1, 0
    la   a2, n_ntaken
    call check

# --- jumps ---
    jal  t0, 1f
jal_link:
    li   a0, 99               # jumped over
1:  mv   a0, t0
    la   a1, jal_link
    la   a2, n_jal
    call check
    la   t1, jalr_to
    li   a0, 0
    jalr t0, 1(t1)            # jalr_to + 1, with bit 0 cleared: jalr_to
jalr_link:
    li   a0, 99               # jumped over
jalr_to:
    mv   a3, t0               # the link, kept from check
    li   a1, 0
    la   a2, n_jalr
    call check
    mv   a0, a3
    la   a1, jalr_link
    la   a2, n_jalrl
    call check
    li   a0, 5
    call twice_plus_one       # uses the stack
    li   a1, 11
    la   a2, n_stack
    call check
    mv   a0, sp
    li   a1, 0x01000000
    la   a2, n_sp
    call check

# --- loads and stores, at s11 ---
    sw   s8, 0(s11)
    lw   a0, 0(s11)
    mv   a1, s8
    la   a2, n_sw
    call check
    sb   s9, 1(s11)           # 21 into byte 1
    lw   a0, 0(s11)
    li   a1, 0x12342178
    la   a2, n_sb
    call check
    lb   a0, 1(s11)
    li   a1, 0x21
    la   a2, n_lb
    call check
    li   t0, 0xF0
    sb   t0, 2(s11)
    lb   a0, 2(s11)
    li   a1, 0xFFFFFFF0
    la   a2, n_lbs
    call check
    lbu  a0, 2(s11)
    li   a1, 0xF0
    la   a2, n_lbu
    call check
    sw   zero, 4(s11)
    sh   s7, 6(s11)           # FFFC into the high half
    lw   a0, 4(s11)
    li   a1, 0xFFFC0000
    la   a2, n_sh
    call check
    lh   a0, 6(s11)
    li   a1, -4
    la   a2, n_lh
    call check
    lhu  a0, 6(s11)
    li   a1, 0xFFFC
    la   a2, n_lhu
    call check
    lh   a0, 4(s11)
    li   a1, 0
    la   a2, n_lh0
    call check

# --- Zmmul ---
    mul  a0, s5, s6
    li   a1, 147
    la   a2, n_mul
    call check
    mul  a0, s8, s9
    li   a1, 0x70B88D78
    la   a2, n_mul2
    call check
    mulh a0, s7, s6
    li   a1, -1
    la   a2, n_mulh
    call check
    mulh a0, s8, s9
    li   a1, 0xF76C768D
    la   a2, n_mulh2
    call check
    mulhsu a0, s9, s8
    li   a1, 0xF76C768D
    la   a2, n_mulhsu
    call check
    mulhsu a0, s6, s7         # 7 times FFFFFFFC, unsigned
    li   a1, 6
    la   a2, n_mulhsu2
    call check
    mulhu a0, s9, s9
    li   a1, 0x479BF4DA
    la   a2, n_mulhu
    call check

# --- one memory: the program is data, and data can be program ---
    lw   a0, 0(zero)          # the first instruction: addi s0, zero, 0
    li   a1, 0x00000413
    la   a2, n_code
    call check
    la   t0, n_add            # a string after the program
    lbu  a0, 1(t0)
    li   a1, 'D'
    la   a2, n_text
    call check
    addi t1, s11, 0x40        # code written into memory above the program
    li   t0, 0x02A00513       # addi a0, zero, 42
    sw   t0, 0(t1)
    li   t0, 0x00008067       # ret
    sw   t0, 4(t1)
    jalr ra, 0(t1)
    li   a1, 42
    la   a2, n_smc
    call check
    addi t1, s11, 0x40
    li   t0, 0x04D00513       # addi a0, zero, 77
    sw   t0, 0(t1)
    jalr ra, 0(t1)
    li   a1, 77
    la   a2, n_smc2
    call check

# --- write protection: stores below 00040000 are ignored ---
    la   t1, fixed
    sw   s8, 0(t1)            # a word after the program
    lw   a0, 0(t1)
    li   a1, 0x13572468
    la   a2, n_prot
    call check
    la   t1, fixed
    sb   s8, 1(t1)
    lw   a0, 0(t1)
    li   a1, 0x13572468
    la   a2, n_protb
    call check
    li   t1, 0x0003FFFC       # the last protected word, never loaded
    sw   s8, 0(t1)
    lw   a0, 0(t1)
    li   a1, 0
    la   a2, n_protend
    call check
    li   t1, 0x00040000       # the first word that can be written
    sw   s8, 0(t1)
    lw   a0, 0(t1)
    mv   a1, s8
    la   a2, n_unprot
    call check

# --- the size of memory ---
    li   t1, 0x00FFFFE0       # near the top of 16 MB
    li   t2, 0x007FFFE0       # 8 MB lower: address bit 23 tells them apart
    sw   zero, 0(t2)
    sw   s8, 0(t1)
    lw   a0, 0(t1)
    mv   a1, s8
    la   a2, n_top
    call check
    lw   a0, 0(t2)
    li   a1, 0
    la   a2, n_bit23
    call check
    li   t1, 0x01FFFFE0       # 16 MB higher: the same word
    lw   a0, 0(t1)
    mv   a1, s8
    la   a2, n_wrap
    call check
    li   t1, 0x3FFFFFE0       # the highest copy below the screen
    lw   a0, 0(t1)
    mv   a1, s8
    la   a2, n_wrap2
    call check

# --- devices leave the memory alone ---
# FFFFFFF0 and FFFFFFF4 would be memory words 00FFFFF0 and 00FFFFF4 if the
# memory answered stores to devices.
    li   t1, 0x00FFFFF0
    li   t0, 0x5A5A5A5A
    sw   t0, 0(t1)
    sw   t0, 4(t1)
    sw   s1, -16(zero)        # to NUMBER_SCREEN
    li   t0, ' '
    sw   t0, -12(zero)        # a space on the text screen
    lw   a0, 0(t1)
    li   a1, 0x5A5A5A5A
    la   a2, n_iow0
    call check
    li   t1, 0x00FFFFF0
    lw   a0, 4(t1)
    li   a1, 0x5A5A5A5A
    la   a2, n_iow4
    call check

# --- the pixel screen ---
    sw   s8, 0(s10)
    lw   a0, 0(s10)
    mv   a1, s8
    la   a2, n_vw
    call check
    li   t0, 0xAA
    sb   t0, 1(s10)           # one dot
    lw   a0, 0(s10)
    li   a1, 0x1234AA78
    la   a2, n_vb
    call check
    lbu  a0, 1(s10)
    li   a1, 0xAA
    la   a2, n_vlbu
    call check
    lb   a0, 1(s10)
    li   a1, 0xFFFFFFAA
    la   a2, n_vlb
    call check
    lw   a0, 0(zero)          # the screen's store didn't reach memory word 0
    li   a1, 0x00000413
    la   a2, n_vmem
    call check
    sw   s9, 0(s11)           # 00100000 matches screen word 0 in bits 17 to 2
    lw   a0, 0(s10)
    li   a1, 0x1234AA78
    la   a2, n_memv
    call check

# --- the picture: eight bars, 40 dots wide, from the colors at the end ---
    li   t0, 0x40000000       # the dot to write next
    li   t3, 200               # rows left
row:
    la   t4, colors
    li   t5, 8                # bars left in this row
bar:
    lbu  t1, 0(t4)
    li   t2, 0x01010101
    mul  t1, t1, t2           # four dots of this bar's color
    li   t2, 10               # words in a bar
1:  sw   t1, 0(t0)
    addi t0, t0, 4
    addi t2, t2, -1
    bnez t2, 1b
    addi t4, t4, 1
    addi t5, t5, -1
    bnez t5, bar
    addi t3, t3, -1
    bnez t3, row
# a diagonal, one black dot a row, with byte stores
    li   t0, 0x40000000
    li   t3, 200
1:  sb   zero, 0(t0)
    addi t0, t0, 321          # one row down and one dot right
    addi t3, t3, -1
    bnez t3, 1b

# --- the result ---
    li   a0, 10
    call putc
    bnez s0, failed
    la   a0, pass
    call puts
    mv   a0, s1
    call putdec
    li   t0, 0x600D0000
    or   t0, t0, s1
    j    finish
failed:
    la   a0, fail
    call puts
    mv   a0, s0
    call putdec
    la   a0, of
    call puts
    mv   a0, s1
    call putdec
    li   t0, 0xBAD00000
    or   t0, t0, s0
finish:
    sw   t0, -16(zero)        # to NUMBER_SCREEN
    li   a0, 10
    call putc
    ecall                     # stops the CPU here

# --- subroutines ---

# check: a0 is what a test got, a1 what it wanted, a2 its name.
check:
    addi s1, s1, 1
    bne  a0, a1, 1f
    li   t0, '.'
    sw   t0, -12(zero)
    ret
1:  addi s0, s0, 1
    mv   s2, a0
    mv   s3, a1
    mv   s4, ra
    li   a0, 10
    call putc
    mv   a0, a2
    call puts
    li   a0, ' '
    call putc
    mv   a0, s2
    call puthex
    li   a0, ' '
    call putc
    mv   a0, s3
    call puthex
    li   a0, 10
    call putc
    jr   s4

# putc: prints the letter in a0.
putc:
    sw   a0, -12(zero)
    ret

# puts: prints the text at a0, up to its 0.
puts:
    lbu  t0, 0(a0)
    beqz t0, 1f
    sw   t0, -12(zero)
    addi a0, a0, 1
    j    puts
1:  ret

# puthex: prints a0 as 8 hex digits.
puthex:
    la   t1, hexdigits
    li   t2, 28
1:  srl  t0, a0, t2
    andi t0, t0, 15
    add  t0, t0, t1
    lbu  t0, 0(t0)
    sw   t0, -12(zero)
    addi t2, t2, -4
    bge  t2, zero, 1b
    ret

# putdec: prints a0, 0 to 999, in decimal. Divides by 10 with a multiply:
# a / 10 is the high word of a times CCCCCCCD, shifted right 3.
putdec:
    li   t3, 0xCCCCCCCD
    mulhu t1, a0, t3
    srli t1, t1, 3            # t1 = a0 / 10
    li   t4, 10
    mul  t2, t1, t4
    sub  t5, a0, t2           # t5 = ones
    mulhu t2, t1, t3
    srli t2, t2, 3            # t2 = hundreds
    mul  t6, t2, t4
    sub  t1, t1, t6           # t1 = tens
    beqz t2, 1f
    addi t2, t2, '0'
    sw   t2, -12(zero)
    j    2f
1:  beqz t1, 3f
2:  addi t1, t1, '0'
    sw   t1, -12(zero)
3:  addi t5, t5, '0'
    sw   t5, -12(zero)
    ret

# twice_plus_one: a0 = a0 * 2 + 1, through a second call, keeping ra and s5
# on the stack.
twice_plus_one:
    addi sp, sp, -8
    sw   ra, 4(sp)
    sw   s5, 0(sp)
    mv   s5, a0
    call twice
    addi a0, a0, 1
    lw   s5, 0(sp)
    lw   ra, 4(sp)
    addi sp, sp, 8
    ret
twice:
    add  a0, s5, s5
    li   s5, 0                # changed here, put back by twice_plus_one
    ret

# --- data, read by the program from where it was loaded ---
fixed:      .word 0x13572468   # stores here are ignored
colors:     .byte 0xFF, 0xFC, 0x1F, 0x1C, 0xE3, 0xE0, 0x03, 0x00
hexdigits:  .string "0123456789ABCDEF"
title:      .string "BIG MEMORY TEST\n"
pass:       .string "PASS "
fail:       .string "FAIL "
of:         .string " OF "
n_add:      .string "ADD"
n_sub:      .string "SUB"
n_sll:      .string "SLL"
n_sll5:     .string "SLL BY 39"
n_slt:      .string "SLT"
n_sltu:     .string "SLTU"
n_xor:      .string "XOR"
n_srl:      .string "SRL"
n_sra:      .string "SRA"
n_or:       .string "OR"
n_and:      .string "AND"
n_addi:     .string "ADDI"
n_slti:     .string "SLTI"
n_sltiu:    .string "SLTIU"
n_xori:     .string "XORI"
n_ori:      .string "ORI"
n_andi:     .string "ANDI"
n_slli:     .string "SLLI"
n_srli:     .string "SRLI"
n_srai:     .string "SRAI"
n_lui:      .string "LUI"
n_auipc:    .string "AUIPC"
n_x0:       .string "X0"
n_fence:    .string "FENCE"
n_taken:    .string "BRANCH TAKEN"
n_ntaken:   .string "BRANCH NOT TAKEN"
n_jal:      .string "JAL LINK"
n_jalr:     .string "JALR"
n_jalrl:    .string "JALR LINK"
n_stack:    .string "STACK"
n_sp:       .string "SP"
n_sw:       .string "SW LW"
n_sb:       .string "SB"
n_lb:       .string "LB"
n_lbs:      .string "LB SIGN"
n_lbu:      .string "LBU"
n_sh:       .string "SH"
n_lh:       .string "LH"
n_lhu:      .string "LHU"
n_lh0:      .string "LH LOW"
n_mul:      .string "MUL"
n_mul2:     .string "MUL BIG"
n_mulh:     .string "MULH"
n_mulh2:    .string "MULH BIG"
n_mulhsu:   .string "MULHSU"
n_mulhsu2:  .string "MULHSU SIGN"
n_mulhu:    .string "MULHU"
n_code:     .string "CODE AS DATA"
n_text:     .string "TEXT AS DATA"
n_smc:      .string "WRITE CODE"
n_smc2:     .string "REWRITE CODE"
n_prot:     .string "PROTECT SW"
n_protb:    .string "PROTECT SB"
n_protend:  .string "PROTECT 3FFFC"
n_unprot:   .string "WRITE 40000"
n_top:      .string "TOP OF 16MB"
n_bit23:    .string "8MB APART"
n_wrap:     .string "16MB REPEATS"
n_wrap2:    .string "3FFFFFE0"
n_iow0:     .string "NUMBER_SCREEN STORE"
n_iow4:     .string "TEXT STORE"
n_vw:       .string "SCREEN WORD"
n_vb:       .string "SCREEN SB"
n_vlbu:     .string "SCREEN LBU"
n_vlb:      .string "SCREEN LB"
n_vmem:     .string "SCREEN NOT MEMORY"
n_memv:     .string "MEMORY NOT SCREEN"
