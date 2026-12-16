/* A small double-precision library (../math.c), done in software: the CPU has no floating point. */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#define M_PI_4 0.78539816339744830962
#define M_E 2.7182818284590452354
#define M_SQRT2 1.41421356237309504880
#define M_LN2 0.69314718055994530942
#define HUGE_VAL __builtin_huge_val()
#define HUGE_VALF __builtin_huge_valf()
#define INFINITY __builtin_inff()
#define NAN __builtin_nanf("")
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
#define isfinite(x) __builtin_isfinite(x)
#define signbit(x) __builtin_signbit(x)
double fabs(double x); double floor(double x); double ceil(double x); double round(double x);
double trunc(double x); double fmod(double x, double y); double sqrt(double x);
double sin(double x); double cos(double x); double tan(double x);
double asin(double x); double acos(double x); double atan(double x); double atan2(double y, double x);
double exp(double x); double log(double x); double log10(double x); double log2(double x);
double pow(double x, double y); double ldexp(double x, int e); double frexp(double x, int *e);
double modf(double x, double *ip); double hypot(double x, double y); double fmin(double a, double b);
double fmax(double a, double b); double copysign(double x, double y); long lround(double x);
double sinh(double x); double cosh(double x); double tanh(double x); double cbrt(double x);
float fabsf(float x); float floorf(float x); float ceilf(float x); float roundf(float x);
float truncf(float x); float fmodf(float x, float y); float sqrtf(float x); float sinf(float x);
float cosf(float x); float tanf(float x); float asinf(float x); float acosf(float x);
float atanf(float x); float atan2f(float y, float x); float expf(float x); float logf(float x);
float powf(float x, float y); float hypotf(float x, float y); float fminf(float a, float b);
float fmaxf(float a, float b); float log10f(float x); float copysignf(float x, float y);
long lroundf(float x);
#ifdef __cplusplus
}
#endif
