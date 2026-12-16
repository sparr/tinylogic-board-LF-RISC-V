/* Code at 0 in the instruction memory. Data and the stack at 0x40000000, which the
   data memory answers as word 0: it sees only address bits 9 to 2. Bit 31, the
   I/O bit, is clear. The stack starts at the top of its 1 KB and grows down. */
ENTRY(_start)
SECTIONS {
    .text 0 : { *(.text.start) *(.text*) }
    .rodata : { *(.rodata*) *(.srodata*) }
    .data 0x40000000 : { *(.data*) *(.sdata*) }
    .bss : { *(.bss*) *(.sbss*) *(COMMON) }
}
