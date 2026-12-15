# Compiled programs

Every program so far was written in assembly, one instruction at a time. Real programs are written in languages like C, and a **compiler** turns them into instructions. RISC-V is an open standard, so the compilers that build programs for real RISC-V chips can build them for this CPU too. This chapter compiles a C program with Clang and runs it on the CPU.

<!-- draft: untested in the game: whether the ASM tab's assembler takes .word lines into a 32-bit ROM one word per instruction, how the text screen wraps or scrolls 47 numbers, and whether DMEM's card has an ASM tab ("Further"). Tested outside the game: the compiler output below, and the program's run on the Python model of the CPU (lab/cpu/periph.py), which gives the screen text and cycle count below. -->

## What the CPU can run

The CPU runs 31 of RV32I's 47 instructions. A compiler for plain RV32I uses the others for only a few things, so a C program for this CPU follows three rules:

- **Only 32-bit numbers:** `int`, `unsigned`, and pointers. No `char` or `short`, and so no strings: the compiler handles those with byte and halfword loads and stores, which this CPU runs as whole words, with the wrong results.
- **No multiplication or division.** RV32I has no instructions for them, so the compiler calls library functions instead, and there is no library here.
- **No constants or variables outside functions**, such as tables or strings, unless the program sets them itself. They would have to be in the data memory before the program starts, and nothing puts them there. Variables inside functions are fine: they live in registers, or on the stack in the data memory.

## The memory map

The compiler needs to know where things go:

| Address | What |
|---|---|
| `0` | the program, in `IMEM` |
| `10000` to `103FF` | the stack, in `DMEM` |
| `FFFFFFF0` to `FFFFFFFC` | the devices from [Peripherals](peripherals.md) |

`DMEM` uses only address bits 9 to 2, so `10000` is its word 0, the same as address `0`. Giving the data a different address from the program keeps the linker, which places each part of the program, from putting them on top of each other. Bit 31 is clear in every one of those addresses, so none of them reach a device. The stack starts at `10400` and grows down, so its first word is at `103FC`, `DMEM`'s last word.

The linker takes that map as a **linker script**, `link.ld`:

```
ENTRY(_start)
SECTIONS {
    .text 0 : { *(.text.start) *(.text*) }
    .rodata : { *(.rodata*) *(.srodata*) }
    .data 0x10000 : { *(.data*) *(.sdata*) }
    .bss : { *(.bss*) *(.sbss*) *(COMMON) }
}
```

## The program

`fib.c` prints the Fibonacci numbers in hex on the text screen, and shows each on `NUMBER_SCREEN`, until they get too big for 32 bits:

```c
#define NUMBER_SCREEN (*(volatile unsigned *)0xFFFFFFF0)
#define TEXT_SCREEN (*(volatile unsigned *)0xFFFFFFF4)

__attribute__((naked, section(".text.start"))) void _start(void) {
    __asm__("li sp, 0x10400\n"
            "call main\n"
            "1: j 1b\n");
}

static void print_hex(unsigned n) {
    int shift = 28;
    while (shift > 0 && (n >> shift) == 0)
        shift -= 4;
    for (; shift >= 0; shift -= 4) {
        unsigned d = (n >> shift) & 15;
        TEXT_SCREEN = d < 10 ? '0' + d : 'A' - 10 + d;
    }
}

int main(void) {
    unsigned a = 0, b = 1;
    while (b >= a) {
        NUMBER_SCREEN = b;
        print_hex(b);
        TEXT_SCREEN = ' ';
        unsigned next = a + b;
        a = b;
        b = next;
    }
    return 0;
}
```

- `NUMBER_SCREEN` and `TEXT_SCREEN` are the devices' addresses, used as variables. `volatile` tells the compiler that every write matters, so it can't skip one or combine them.
- `_start` is the first instruction at address 0. It sets the stack pointer, `sp`, calls `main`, and then loops forever, like `done` in the test program.
- `'0' + d` is a number, 48 plus `d`, not a string, so it obeys the rules above.
- When a sum no longer fits in 32 bits, it wraps around to a smaller number, and the loop stops.

## Compiling

Install LLVM, which includes the compiler `clang`, the linker `ld.lld`, and `llvm-objdump`. Then:

```
clang --target=riscv32-unknown-elf -march=rv32i -mabi=ilp32 -O2 -nostdlib -ffreestanding \
    -fuse-ld=lld -Wl,-T,link.ld -o fib.elf fib.c
```

- `--target=riscv32-unknown-elf`: build for a 32-bit RISC-V with no operating system.
- `-march=rv32i -mabi=ilp32`: only the base instructions, with no multiply, compressed, or floating-point instructions.
- `-O2`: optimize, which here keeps every variable in registers.
- `-nostdlib -ffreestanding`: no C library and no operating system.

`fib.elf` holds the program and a lot besides. The game's assembler needs only the instructions, and its `.word` line puts a number in memory as it is. `llvm-objdump -d -M no-aliases -M numeric fib.elf` lists the instructions with their numbers. The script `towords.py`, with `link.ld` and `build.sh`, in this repository's `lab/c/`, turns that list into `.word` lines, with each instruction as a comment, and refuses a program that has data for `DMEM`:

```
.word 0x00010137  # 0000: lui x2, 0x10
.word 0x40010113  # 0004: addi x2, x2, 0x400
.word 0x008000ef  # 0008: jal x1, 0x10 <main>
.word 0x0000006f  # 000c: jal x0, 0xc <_start+0xc>
.word 0x00000793  # 0010: addi x15, x0, 0x0
.word 0x00100513  # 0014: addi x10, x0, 0x1
.word 0x00a00593  # 0018: addi x11, x0, 0xa
.word 0xffc00613  # 001c: addi x12, x0, -0x4
.word 0x02000693  # 0020: addi x13, x0, 0x20
.word 0x0180006f  # 0024: jal x0, 0x3c <main+0x2c>
.word 0xfed02a23  # 0028: sw x13, -0xc(x0)
.word 0x00a70833  # 002c: add x16, x14, x10
.word 0x00050793  # 0030: addi x15, x10, 0x0
.word 0x00080513  # 0034: addi x10, x16, 0x0
.word 0x04e86a63  # 0038: bltu x16, x14, 0x8c <main+0x7c>
.word 0x00078713  # 003c: addi x14, x15, 0x0
.word 0xfea02823  # 0040: sw x10, -0x10(x0)
.word 0x01c00793  # 0044: addi x15, x0, 0x1c
.word 0xffc78813  # 0048: addi x16, x15, -0x4
.word 0x00078863  # 004c: beq x15, x0, 0x5c <main+0x4c>
.word 0x00f558b3  # 0050: srl x17, x10, x15
.word 0x00080793  # 0054: addi x15, x16, 0x0
.word 0xfe0888e3  # 0058: beq x17, x0, 0x48 <main+0x38>
.word 0x00480793  # 005c: addi x15, x16, 0x4
.word 0x0007dc63  # 0060: bge x15, x0, 0x78 <main+0x68>
.word 0xfc5ff06f  # 0064: jal x0, 0x28 <main+0x18>
.word 0x03780813  # 0068: addi x16, x16, 0x37
.word 0xffc78793  # 006c: addi x15, x15, -0x4
.word 0xff002a23  # 0070: sw x16, -0xc(x0)
.word 0xfac78ae3  # 0074: beq x15, x12, 0x28 <main+0x18>
.word 0x00f55833  # 0078: srl x16, x10, x15
.word 0x00f87813  # 007c: andi x16, x16, 0xf
.word 0xfeb874e3  # 0080: bgeu x16, x11, 0x68 <main+0x58>
.word 0x03080813  # 0084: addi x16, x16, 0x30
.word 0xfe5ff06f  # 0088: jal x0, 0x6c <main+0x5c>
.word 0x00000513  # 008c: addi x10, x0, 0x0
.word 0x00008067  # 0090: jalr x0, 0x0(x1)
```

A different version of Clang may produce different instructions that do the same thing.

Some things to notice in the compiler's work:

- The devices' addresses became negative immediates on `x0`, as in [Peripherals](peripherals.md): `sw x10, -0x10(x0)` writes `NUMBER_SCREEN`.
- `li sp, 0x10400` became two instructions, `lui` and `addi`: the number is too big for one immediate. `sp` is `x2`.
- `main` uses only registers, so the stack is never touched. It returns with the `jalr` at `90`, to `0C` in `_start`, which loops there forever.
- `print_hex` is gone. The compiler copied it into `main`, where it is called, which saves the call and the return.
- The ASCII arithmetic `'A' - 10 + d` became `addi x16, x16, 0x37`: 55, worked out ahead of time.
- The compiler uses `bltu`, `bge`, and `bgeu`, and `srl` by a register, which the course's test program runs only once each.

## Running it

1. Paste the `.word` lines into `IMEM`'s `ASM` tab in place of the last program.
2. Reset the program, and click `PLAY` on the clock.

The text screen fills with the sequence in hex (the lines are broken here to fit the page):

```
1 1 2 3 5 8 D 15 22 37 59 90 E9 179 262 3DB 63D A18 1055 1A6D 2AC2 452F 6FF1 B520 12511
1DA31 2FF42 4D973 7D8B5 CB228 148ADD 213D05 35C7E2 5704E7 8CCCC9 E3D1B0 1709E79 2547029
3C50EA2 6197ECB 9DE8D6D FF80C38 19D699A5 29CEA5DD 43A53F82 6D73E55F B11924E1
```

`NUMBER_SCREEN` ends at `B11924E1`, the 47th Fibonacci number, 2,971,215,073. The next one does not fit in 32 bits. After 3,129 cycles the `PC` holds at `0C`, the loop at the end of `_start`.

## Further

The rules above come from what the CPU leaves out, and each one can be lifted:

- **Byte and halfword loads and stores** take byte lanes in `DMEM`, and a sign extension for `lb` and `lh`. With them, programs can use `char` and strings.
- **Multiplication** can be a C function, `__mulsi3`, made of shifts and adds, which the compiler calls for every `*`. Or the CPU can do it, as the RV32M extension does.
- **Data before the program starts** can be written into `DMEM`'s own `ASM` tab, the same way as the program into `IMEM`.
