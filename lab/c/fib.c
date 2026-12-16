/* Fibonacci numbers in hex on the text screen, until they no longer fit in 32 bits. */

#define NUMBER_SCREEN (*(volatile unsigned *)0xFFFFFFF0)
#define TEXT_SCREEN (*(volatile unsigned *)0xFFFFFFF4)

__attribute__((naked, section(".text.start"))) void _start(void) {
    __asm__("li sp, 0x40000400\n"
            "call main\n"
            "ebreak\n");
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