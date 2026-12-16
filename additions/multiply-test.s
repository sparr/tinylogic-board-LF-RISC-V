# Multiply test: x5 to x20 end up as 1, then the CPU stops on the div
        addi x1, x0, 21       # operands: 21,
        addi x2, x0, 7        # 7,
        addi x3, x0, -4       # -4,
        lui x4, 0x12345
        addi x4, x4, 1656    # 12345678,
        lui x26, 0x87654
        addi x26, x26, 801    # and 87654321
        mul x5, x1, x2        # 00000093
        xori x5, x5, 146
        mul x6, x3, x2        # FFFFFFE4
        xori x6, x6, -27
        mulh x7, x3, x2       # FFFFFFFF
        xori x7, x7, -2
        mulh x8, x3, x3       # 00000000
        xori x8, x8, 1
        mulhsu x9, x3, x2     # FFFFFFFF
        xori x9, x9, -2
        mulhsu x10, x2, x3    # 00000006
        xori x10, x10, 7
        mulhu x11, x3, x2     # 00000006
        xori x11, x11, 7
        mulhu x12, x3, x3     # FFFFFFF8
        xori x12, x12, -7
        mul x13, x4, x26      # 70B88D78
        lui x28, 0x70B89
        addi x28, x28, -648
        xor x13, x13, x28
        sltiu x13, x13, 1
        mulh x14, x4, x26     # F76C768D
        lui x28, 0xF76C7
        addi x28, x28, 1677
        xor x14, x14, x28
        sltiu x14, x14, 1
        mulh x15, x26, x26    # 38D16E98
        lui x28, 0x38D17
        addi x28, x28, -360
        xor x15, x15, x28
        sltiu x15, x15, 1
        mulhsu x16, x26, x4   # F76C768D
        lui x28, 0xF76C7
        addi x28, x28, 1677
        xor x16, x16, x28
        sltiu x16, x16, 1
        mulhsu x17, x4, x26   # 09A0CD05
        lui x28, 0x09A0D
        addi x28, x28, -763
        xor x17, x17, x28
        sltiu x17, x17, 1
        mulhu x18, x26, x26   # 479BF4DA
        lui x28, 0x479BF
        addi x28, x28, 1242
        xor x18, x18, x28
        sltiu x18, x18, 1
        mul x19, x26, x26     # D7A44A41
        lui x28, 0xD7A45
        addi x28, x28, -1471
        xor x19, x19, x28
        sltiu x19, x19, 1
        mulhu x20, x4, x4     # 014B66DC
        lui x28, 0x014B6
        addi x28, x28, 1756
        xor x20, x20, x28
        sltiu x20, x20, 1
        addi x31, x0, 1
        div x31, x1, x2       # stops here: x31 stays 1
        addi x31, x0, 0
