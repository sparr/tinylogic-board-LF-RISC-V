/* One Big Memory for code and data (../README.md), numbered in bytes from 0:
     0             the program's code and constants
     __writable    .data, then .bss: at 0x40000, past the write-protected first 64K words, or
                   right after the constants if they reach past that
     __files       the file archive, loaded by the board with the program as one file
     after it      the heap, for malloc (malloc.c finds the archive's end)
     __stack_top   the top of the stack, which may grow down __stack_size bytes
   The pixel screen is at 0x40000000 and the devices at 0xFFFFFFC0 and up. A port's build may
   set __stack_top (the memory's size) and __stack_size with --defsym. */
ENTRY(_start)
SECTIONS {
    .text 0 : { *(.text.start) *(.text*) }
    .rodata : { *(.rodata*) *(.srodata*) }
    .init_array : {
        __init_array_start = .;
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*))) KEEP(*(.init_array)) KEEP(*(.ctors))
        __init_array_end = .;
    }
    . = MAX(ALIGN(16), 0x40000);
    __writable = .;
    .data : { *(.data*) *(.sdata*) }
    .bss : { __bss_start = .; *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(16); __bss_end = .; }
    __files = ALIGN(16);
    PROVIDE(__stack_top = 0x01000000);
    PROVIDE(__stack_size = 0x00040000);
    ASSERT(__files + 0x10000 <= __stack_top - __stack_size, "the program does not fit the memory")
    /DISCARD/ : { *(.comment) *(.riscv.attributes) *(.eh_frame*) *(.note*) }
}
