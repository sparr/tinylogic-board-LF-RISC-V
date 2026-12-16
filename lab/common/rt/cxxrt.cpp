// What C++ code needs from a runtime, for ports built with -fno-exceptions -fno-rtti: new and
// delete on malloc, and the hooks the compiler calls for pure virtual functions, static objects'
// destructors, and guarded static locals (one thread, so the guards are simple flags).
#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>

void *operator new(size_t n) { void *p = malloc(n ? n : 1); if (!p) { fputs("out of memory\n", stderr); abort(); } return p; }
void *operator new[](size_t n) { return operator new(n); }
void operator delete(void *p) noexcept { free(p); }
void operator delete[](void *p) noexcept { free(p); }
void operator delete(void *p, size_t) noexcept { free(p); }
void operator delete[](void *p, size_t) noexcept { free(p); }

extern "C" {
void *__dso_handle = 0;
int __cxa_atexit(void (*f)(void *), void *arg, void *dso) { (void)f; (void)arg; (void)dso; return 0; }
void __cxa_pure_virtual(void) { fputs("pure virtual call\n", stderr); abort(); }
int __cxa_guard_acquire(long long *g) { return !*(char *)g; }
void __cxa_guard_release(long long *g) { *(char *)g = 1; }
void __cxa_guard_abort(long long *g) { (void)g; }
}
