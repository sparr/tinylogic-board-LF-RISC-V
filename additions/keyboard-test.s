# Keyboard test.
# NUMBER_SCREEN shows the KEYS word that IO_DIAL picks (0 to 3).
# The text screen prints each letter, digit, and space when it is pressed.
    addi x20, x0, 0          # KEYS0 last time round
    addi x21, x0, 0          # the digit keys last time round
    lui  x22, 1048560        # FFFF0000
    lui  x23, 1044496        # FF010000
    addi x23, x23, -256      # FF00FF00
    lui  x24, 986895         # F0F0F000
    addi x24, x24, 240       # F0F0F0F0
    lui  x25, 838861         # CCCCD000
    addi x25, x25, -820      # CCCCCCCC
    lui  x26, 699051         # AAAAB000
    addi x26, x26, -1366     # AAAAAAAA
loop:
    lw   x10, -16(x0)        # IO_DIAL
    andi x10, x10, 3         # word 0 to 3
    slli x10, x10, 2         # its offset: 0, 4, 8, or 12
    lw   x11, -32(x10)       # KEYS0 to KEYS3
    sw   x11, -16(x0)        # to NUMBER_SCREEN

    lw   x12, -32(x0)        # KEYS0: A to Z in bits 0 to 25, SPACE in 26
    xori x13, x20, -1        # keys that were up last time
    and  x13, x13, x12       # and are down now: just pressed
    addi x20, x12, 0
    srli x16, x13, 26        # SPACE
    andi x16, x16, 1
    beq  x16, x0, no_space
    addi x16, x0, 32
    sw   x16, -12(x0)
no_space:
    slli x13, x13, 6         # keep bits 0 to 25, the letters
    srli x13, x13, 6
letters:
    beq  x13, x0, digits     # no more letters just pressed
    jal  x1, lowest          # x18 = the lowest one's bit number; cleared from x13
    addi x18, x18, 65        # A
    sw   x18, -12(x0)        # to the text screen
    jal  x0, letters

digits:
    lw   x12, -28(x0)        # KEYS1: 0 to 9 in bits 0 to 9
    lw   x17, -20(x0)        # KEYS3: keypad 0 to 9 in bits 0 to 9
    or   x12, x12, x17
    andi x12, x12, 1023      # bits 0 to 9
    xori x13, x21, -1
    and  x13, x13, x12       # just pressed
    addi x21, x12, 0
digit:
    beq  x13, x0, loop       # no more digits just pressed
    jal  x1, lowest
    addi x18, x18, 48        # 0
    sw   x18, -12(x0)
    jal  x0, digit

# x18 = the number of the lowest 1 bit of x13, which is then cleared from x13.
lowest:
    sub  x16, x0, x13        # -x13
    and  x16, x16, x13       # only the lowest 1 bit of x13
    xor  x13, x13, x16       # clear it from x13
    and  x17, x16, x22
    sltu x18, x0, x17        # 1 if it is in bits 16 to 31
    slli x18, x18, 4         # worth 16
    and  x17, x16, x23
    sltu x17, x0, x17        # bits 8 to 15 or 24 to 31
    slli x17, x17, 3         # worth 8
    or   x18, x18, x17
    and  x17, x16, x24
    sltu x17, x0, x17        # worth 4
    slli x17, x17, 2
    or   x18, x18, x17
    and  x17, x16, x25
    sltu x17, x0, x17        # worth 2
    slli x17, x17, 1
    or   x18, x18, x17
    and  x17, x16, x26
    sltu x17, x0, x17        # worth 1
    or   x18, x18, x17
    jalr x0, 0(x1)
