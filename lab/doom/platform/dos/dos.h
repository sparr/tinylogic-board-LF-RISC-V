/* Doom8088's DOS calls, for code that is compiled but never runs on this CPU (EMS, with no EMS). */
#pragma once
#include <stdint.h>
union REGS {
    struct { uint16_t ax, bx, cx, dx, si, di, cflag; } w;
    struct { uint8_t al, ah, bl, bh, cl, ch, dl, dh; } h;
};
#define int386(n, in, out) ((void)(n), (void)(in), (void)(out))
