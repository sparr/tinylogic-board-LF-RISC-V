/* Floating-point functions for the ports, in double precision on compiler-rt's software floating
   point. They aim at games: close to full precision over the ranges games use, not correctly
   rounded, and with the usual special cases (zero, infinity, NaN) handled. */
#include <stdint.h>
#include <math.h>

typedef union { double d; uint64_t u; } dbits;
static inline uint64_t bits(double x) { dbits b; b.d = x; return b.u; }
static inline double from(uint64_t u) { dbits b; b.u = u; return b.d; }

double tl_pow10(int e) {
    static const double p[] = { 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12,
        1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };
    if (e < 0) return 1 / tl_pow10(-e);
    double r = 1;
    while (e > 22) { r *= 1e22; e -= 22; if (r > 1e300) return HUGE_VAL; }
    return r * p[e];
}

double fabs(double x) { return from(bits(x) & ~(1ULL << 63)); }
double copysign(double x, double y) { return from((bits(x) & ~(1ULL << 63)) | (bits(y) & (1ULL << 63))); }

double trunc(double x) {
    uint64_t u = bits(x); int e = (int)(u >> 52 & 0x7FF) - 1023;
    if (e >= 52) return x;
    if (e < 0) return from(u & (1ULL << 63));
    return from(u & ~((1ULL << (52 - e)) - 1));
}
double floor(double x) { double t = trunc(x); return t > x ? t - 1 : t; }
double ceil(double x) { double t = trunc(x); return t < x ? t + 1 : t; }
double round(double x) { double t = trunc(x); if (fabs(x - t) >= 0.5) t += x < 0 ? -1 : 1; return t; }
long lround(double x) { return (long)round(x); }
double fmod(double x, double y) {
    if (y == 0 || isinf(x) || isnan(x) || isnan(y)) return __builtin_nan("");
    if (isinf(y)) return x;
    double r = fabs(x), ay = fabs(y);
    /* subtract y times powers of 2, largest first: exact */
    while (r >= ay) {
        double t = ay;
        while (t * 2 <= r) t *= 2;
        r -= t;
    }
    return copysign(r, x);
}
double modf(double x, double *ip) { double t = trunc(x); *ip = t; return isinf(x) ? copysign(0, x) : x - t; }
double fmin(double a, double b) { return isnan(a) ? b : isnan(b) ? a : a < b ? a : b; }
double fmax(double a, double b) { return isnan(a) ? b : isnan(b) ? a : a > b ? a : b; }

double ldexp(double x, int e) {
    if (x == 0 || isinf(x) || isnan(x)) return x;
    while (e > 1000) { x *= 0x1p1000; e -= 1000; }
    while (e < -1000) { x *= 0x1p-1000; e += 1000; }
    /* 2^e as a double, split so that neither half overflows */
    int h = e / 2;
    return x * from((uint64_t)(h + 1023) << 52) * from((uint64_t)(e - h + 1023) << 52);
}
double frexp(double x, int *e) {
    uint64_t u = bits(x); int ex = (int)(u >> 52 & 0x7FF);
    if (x == 0 || isinf(x) || isnan(x)) { *e = 0; return x; }
    if (!ex) { x *= 0x1p64; u = bits(x); ex = (int)(u >> 52 & 0x7FF) - 64; }
    *e = ex - 1022;
    return from((u & ~(0x7FFULL << 52)) | (1022ULL << 52));
}

double sqrt(double x) {
    if (x < 0) return __builtin_nan("");
    if (x == 0 || isinf(x) || isnan(x)) return x;
    int e; double m = frexp(x, &e);   /* x = m * 2^e, m in [0.5, 1) */
    if (e & 1) { m *= 2; e--; }        /* now m in [0.5, 2) and e even */
    double y = 0.41731 + 0.59016 * m;   /* a first guess good to about 3 bits */
    for (int i = 0; i < 5; i++) y = 0.5 * (y + m / y);
    return ldexp(y, e / 2);
}
double hypot(double x, double y) {
    x = fabs(x); y = fabs(y);
    if (isinf(x) || isinf(y)) return HUGE_VAL;
    double a = x > y ? x : y, b = x > y ? y : x;
    if (a == 0) return 0;
    b /= a; return a * sqrt(1 + b * b);
}

double exp(double x) {
    if (isnan(x)) return x;
    if (x > 709.78) return HUGE_VAL;
    if (x < -745.2) return 0;
    /* x = k ln2 + r, |r| <= ln2 / 2, then a series for e^r */
    double k = round(x / M_LN2);
    double r = (x - k * 0.693147180369123816490) - k * 1.90821492927058770002e-10;
    double t = 1, s = 1;
    for (int i = 1; i <= 15; i++) { t *= r / i; s += t; }
    return ldexp(s, (int)k);
}
double log(double x) {
    if (isnan(x) || x < 0) return __builtin_nan("");
    if (x == 0) return -HUGE_VAL;
    if (isinf(x)) return x;
    int e; double m = frexp(x, &e);
    if (m < M_SQRT2 / 2) { m *= 2; e--; }   /* m in [sqrt(1/2), sqrt(2)) */
    double s = (m - 1) / (m + 1), s2 = s * s, t = s, sum = 0;
    for (int i = 1; i <= 25; i += 2) { sum += t / i; t *= s2; }
    return 2 * sum + e * M_LN2;
}
double log10(double x) { return log(x) * 0.43429448190325182765; }
double log2(double x) { return log(x) * 1.44269504088896340736; }
double pow(double x, double y) {
    if (y == 0) return 1;
    if (isnan(x) || isnan(y)) return __builtin_nan("");
    if (x == 1) return 1;
    double yi; int yint = modf(y, &yi) == 0;
    if (x == 0) return y > 0 ? (yint && fmod(yi, 2) != 0 ? x : 0) : HUGE_VAL;
    if (yint && fabs(y) <= 64) {   /* small whole powers: exact as repeated products */
        double r = 1, b = x; long n = (long)fabs(y);
        while (n) { if (n & 1) r *= b; b *= b; n >>= 1; }
        return y < 0 ? 1 / r : r;
    }
    if (x < 0) {
        if (!yint) return __builtin_nan("");
        double r = exp(y * log(-x));
        return fmod(yi, 2) != 0 ? -r : r;
    }
    return exp(y * log(x));
}
double cbrt(double x) {
    if (x == 0 || isinf(x) || isnan(x)) return x;
    double y = copysign(exp(log(fabs(x)) / 3), x);
    return y - (y * y * y - x) / (3 * y * y);
}

/* sine and cosine of r, |r| <= pi/4 */
static double sin_k(double r) { double r2 = r * r, t = r, s = r; for (int i = 2; i <= 22; i += 2) { t *= -r2 / (i * (i + 1)); s += t; } return s; }
static double cos_k(double r) { double r2 = r * r, t = 1, s = 1; for (int i = 1; i <= 21; i += 2) { t *= -r2 / (i * (i + 1)); s += t; } return s; }
/* x = k pi/2 + r */
static double reduce(double x, int *k) {
    double q = round(x * 0.63661977236758134308);
    *k = (int)((long long)q & 3);
    return (x - q * 1.57079632673412561417) - q * 6.07710050650619224932e-11;   /* pi/2 in two parts */
}
double sin(double x) {
    if (isinf(x) || isnan(x)) return __builtin_nan("");
    int k; double r = reduce(x, &k);
    switch (k) { case 0: return sin_k(r); case 1: return cos_k(r); case 2: return -sin_k(r); default: return -cos_k(r); }
}
double cos(double x) {
    if (isinf(x) || isnan(x)) return __builtin_nan("");
    int k; double r = reduce(x, &k);
    switch (k) { case 0: return cos_k(r); case 1: return -sin_k(r); case 2: return -cos_k(r); default: return sin_k(r); }
}
double tan(double x) { return sin(x) / cos(x); }

double atan(double x) {
    if (isnan(x)) return x;
    int neg = x < 0; if (neg) x = -x;
    double off = 0;
    if (x > 1) { x = 1 / x; off = M_PI_2; }   /* atan x = pi/2 - atan(1/x) */
    int flip = off != 0;
    double add = 0;
    if (x > 0.26794919243112270) {           /* atan x = pi/6 + atan((x sqrt3 - 1) / (sqrt3 + x)) */
        x = (x * 1.73205080756887729353 - 1) / (1.73205080756887729353 + x); add = 0.52359877559829887308;
    }
    double x2 = x * x, t = x, s = 0;
    for (int i = 1; i <= 41; i += 2) { s += t / i; t *= -x2; }
    s += add;
    if (flip) s = off - s;
    return neg ? -s : s;
}
double atan2(double y, double x) {
    if (isnan(x) || isnan(y)) return __builtin_nan("");
    if (x == 0) return y > 0 ? M_PI_2 : y < 0 ? -M_PI_2 : (signbit(x) ? copysign(M_PI, y) : y);
    double a = atan(y / x);
    if (x > 0) return a;
    return y >= 0 ? a + M_PI : a - M_PI;
}
double asin(double x) { if (x > 1 || x < -1) return __builtin_nan(""); return atan2(x, sqrt((1 - x) * (1 + x))); }
double acos(double x) { if (x > 1 || x < -1) return __builtin_nan(""); return atan2(sqrt((1 - x) * (1 + x)), x); }
double sinh(double x) { double e = exp(x); return (e - 1 / e) / 2; }
double cosh(double x) { double e = exp(x); return (e + 1 / e) / 2; }
double tanh(double x) { if (x > 20) return 1; if (x < -20) return -1; double e = exp(2 * x); return (e - 1) / (e + 1); }

float fabsf(float x) { return (float)fabs(x); }
float floorf(float x) { return (float)floor(x); }
float ceilf(float x) { return (float)ceil(x); }
float roundf(float x) { return (float)round(x); }
long lroundf(float x) { return lround(x); }
float truncf(float x) { return (float)trunc(x); }
float fmodf(float x, float y) { return (float)fmod(x, y); }
float sqrtf(float x) { return (float)sqrt(x); }
float sinf(float x) { return (float)sin(x); }
float cosf(float x) { return (float)cos(x); }
float tanf(float x) { return (float)tan(x); }
float asinf(float x) { return (float)asin(x); }
float acosf(float x) { return (float)acos(x); }
float atanf(float x) { return (float)atan(x); }
float atan2f(float y, float x) { return (float)atan2(y, x); }
float expf(float x) { return (float)exp(x); }
float logf(float x) { return (float)log(x); }
float log10f(float x) { return (float)log10(x); }
float powf(float x, float y) { return (float)pow(x, y); }
float hypotf(float x, float y) { return (float)hypot(x, y); }
float fminf(float a, float b) { return (float)fmin(a, b); }
float fmaxf(float a, float b) { return (float)fmax(a, b); }
float copysignf(float x, float y) { return (float)copysign(x, y); }
