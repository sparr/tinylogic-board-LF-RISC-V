# Screens test: the text screen, NUMBER_SCREEN, and the vector screen.
# Shows each of them, and shows when a store meant for one also reaches another.
#
# Expected:
#   text screen:    SCREENS OK, once, and nothing after it
#   NUMBER_SCREEN:  600DF00D, steady
#   vector screen:  a square with one diagonal, and a small corner mark in the
#                   corner nearest X = 0, Y = 0 (where the screen puts that
#                   corner shows which way Y counts), with no line from the
#                   mark to the square
#
# Faults:
#   # on the text screen             stores to FFFFFFD4 reach the text screen
#   NUMBER_SCREEN not 600DF00D       stores to FFFFFFD0 reach NUMBER_SCREEN
#   a line from the mark to square   D stays 1 after a draw
#   lines to the wrong points        D and X, Y change on different edges
#
# Vector points are X | Y << 16, 16 bits each. Every X ends in 23 (#), so a
# leaked store to the text screen prints #.
    lui  x10, 262148         # 40004000
    addi x10, x10, 35        # P0: X 4023, Y 4000
    lui  x11, 262156         # 4000C000
    addi x11, x11, 35        # P1: X C023, Y 4000
    lui  x12, 786444         # C000C000
    addi x12, x12, 35        # P2: X C023, Y C000
    lui  x13, 786436         # C0004000
    addi x13, x13, 35        # P3: X 4023, Y C000
    lui  x14, 65537          # 10001000
    addi x14, x14, 35        # M0: X 1023, Y 1000, the mark's corner
    lui  x15, 65539          # 10003000
    addi x15, x15, 35        # M1: X 3023, Y 1000
    lui  x16, 196609         # 30001000
    addi x16, x16, 35        # M2: X 1023, Y 3000

    lui  x17, 393439         # 600DF000
    addi x17, x17, 13        # 600DF00D
    sw   x17, -16(x0)        # to NUMBER_SCREEN

    addi x18, x0, 83         # S
    sw   x18, -12(x0)        # to the text screen
    addi x18, x0, 67         # C
    sw   x18, -12(x0)
    addi x18, x0, 82         # R
    sw   x18, -12(x0)
    addi x18, x0, 69         # E
    sw   x18, -12(x0)
    sw   x18, -12(x0)        # E
    addi x18, x0, 78         # N
    sw   x18, -12(x0)
    addi x18, x0, 83         # S
    sw   x18, -12(x0)
    addi x18, x0, 32         # space
    sw   x18, -12(x0)
    addi x18, x0, 79         # O
    sw   x18, -12(x0)
    addi x18, x0, 75         # K
    sw   x18, -12(x0)
    addi x18, x0, 10         # newline
    sw   x18, -12(x0)

# The picture fades, so draw it again and again.
loop:
    sw   x10, -48(x0)        # move to P0 (FFFFFFD0)
    sw   x11, -44(x0)        # draw to P1 (FFFFFFD4)
    sw   x12, -44(x0)        # draw to P2
    sw   x13, -44(x0)        # draw to P3
    sw   x10, -44(x0)        # draw to P0
    sw   x12, -44(x0)        # draw to P2: the diagonal
    sw   x14, -48(x0)        # move to M0
    sw   x15, -44(x0)        # draw to M1
    sw   x14, -48(x0)        # move to M0
    sw   x16, -44(x0)        # draw to M2
    jal  x0, loop            # back to P0 with a move: no line
