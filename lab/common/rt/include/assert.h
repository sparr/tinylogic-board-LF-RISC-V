#pragma once
#ifdef __cplusplus
extern "C" {
#endif
_Noreturn void __assert_fail(const char *expr, const char *file, int line);
#ifdef __cplusplus
}
#endif
#undef assert
#ifdef NDEBUG
#define assert(e) ((void)0)
#else
#define assert(e) ((e) ? (void)0 : __assert_fail(#e, __FILE__, __LINE__))
#endif
#ifndef __cplusplus
#define static_assert _Static_assert
#endif
