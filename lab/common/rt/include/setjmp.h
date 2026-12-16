#pragma once
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned long jmp_buf[14];   /* ra, sp, s0 to s11 */
int setjmp(jmp_buf b) __attribute__((returns_twice));
_Noreturn void longjmp(jmp_buf b, int v);
#define _setjmp setjmp
#define _longjmp longjmp
#ifdef __cplusplus
}
#endif
