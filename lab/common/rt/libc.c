/* The C library for the ports in ../ (../README.md): strings, character classes, number
   conversion, sorting, and start-up and exit. Files and printf are in stdio.c, malloc in
   malloc.c, and the floating-point functions in math.c. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>
#include <sys/time.h>
#include <signal.h>
#include <locale.h>
#include <limits.h>
#include <stdio.h>
#include "../tl/tl.h"

int errno;

/* ---- memory and strings ---- */

void *memcpy(void *d, const void *s, size_t n) {
    uint8_t *p = d; const uint8_t *q = s;
    if ((((uintptr_t)p | (uintptr_t)q) & 3) == 0) {
        for (; n >= 16; n -= 16, p += 16, q += 16) {
            uint32_t a = ((const uint32_t *)q)[0], b = ((const uint32_t *)q)[1];
            uint32_t c = ((const uint32_t *)q)[2], e = ((const uint32_t *)q)[3];
            ((uint32_t *)p)[0] = a; ((uint32_t *)p)[1] = b; ((uint32_t *)p)[2] = c; ((uint32_t *)p)[3] = e;
        }
        for (; n >= 4; n -= 4, p += 4, q += 4) *(uint32_t *)p = *(const uint32_t *)q;
    }
    while (n--) *p++ = *q++;
    return d;
}
void *memmove(void *d, const void *s, size_t n) {
    uint8_t *p = d; const uint8_t *q = s;
    if (p <= q || p >= q + n) return memcpy(d, s, n);
    while (n--) p[n] = q[n];
    return d;
}
void *memset(void *d, int c, size_t n) {
    uint8_t *p = d; uint32_t w = (uint8_t)c * 0x01010101u;
    while (n && ((uintptr_t)p & 3)) { *p++ = (uint8_t)c; n--; }
    for (; n >= 16; n -= 16, p += 16) {
        ((uint32_t *)p)[0] = w; ((uint32_t *)p)[1] = w; ((uint32_t *)p)[2] = w; ((uint32_t *)p)[3] = w;
    }
    for (; n >= 4; n -= 4, p += 4) *(uint32_t *)p = w;
    while (n--) *p++ = (uint8_t)c;
    return d;
}
int memcmp(const void *a, const void *b, size_t n) {
    const uint8_t *p = a, *q = b;
    for (; n; n--, p++, q++) if (*p != *q) return *p - *q;
    return 0;
}
void *memchr(const void *s, int c, size_t n) {
    for (const uint8_t *p = s; n; n--, p++) if (*p == (uint8_t)c) return (void *)p;
    return 0;
}
size_t strlen(const char *s) { const char *p = s; while (*p) p++; return p - s; }
size_t strnlen(const char *s, size_t n) { size_t i = 0; while (i < n && s[i]) i++; return i; }
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++) != 0) {} return r; }
char *strncpy(char *d, const char *s, size_t n) {
    char *r = d;
    for (; n && *s; n--) *d++ = *s++;
    for (; n; n--) *d++ = 0;
    return r;
}
char *strcat(char *d, const char *s) { strcpy(d + strlen(d), s); return d; }
char *strncat(char *d, const char *s, size_t n) {
    char *p = d + strlen(d);
    for (; n && *s; n--) *p++ = *s++;
    *p = 0; return d;
}
size_t strlcpy(char *d, const char *s, size_t n) {
    size_t l = strlen(s);
    if (n) { size_t c = l < n - 1 ? l : n - 1; memcpy(d, s, c); d[c] = 0; }
    return l;
}
size_t strlcat(char *d, const char *s, size_t n) {
    size_t dl = strnlen(d, n);
    if (dl == n) return n + strlen(s);
    return dl + strlcpy(d + dl, s, n - dl);
}
int strcmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return (uint8_t)*a - (uint8_t)*b;
}
int strncmp(const char *a, const char *b, size_t n) {
    for (; n; n--, a++, b++) if (*a != *b || !*a) return (uint8_t)*a - (uint8_t)*b;
    return 0;
}
int strcoll(const char *a, const char *b) { return strcmp(a, b); }
char *strchr(const char *s, int c) {
    for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return 0; }
}
char *strrchr(const char *s, int c) {
    const char *r = 0;
    for (;; s++) { if (*s == (char)c) r = s; if (!*s) return (char *)r; }
}
char *strstr(const char *s, const char *t) {
    size_t n = strlen(t);
    if (!n) return (char *)s;
    for (; *s; s++) if (*s == *t && !strncmp(s, t, n)) return (char *)s;
    return 0;
}
size_t strspn(const char *s, const char *set) { size_t i = 0; while (s[i] && strchr(set, s[i])) i++; return i; }
size_t strcspn(const char *s, const char *set) { size_t i = 0; while (s[i] && !strchr(set, s[i])) i++; return i; }
char *strpbrk(const char *s, const char *set) { s += strcspn(s, set); return *s ? (char *)s : 0; }
char *strtok_r(char *s, const char *sep, char **save) {
    if (!s) s = *save;
    s += strspn(s, sep);
    if (!*s) { *save = s; return 0; }
    char *e = s + strcspn(s, sep);
    if (*e) *e++ = 0;
    *save = e; return s;
}
char *strtok(char *s, const char *sep) { static char *save; return strtok_r(s, sep, &save); }
char *strdup(const char *s) { size_t n = strlen(s) + 1; char *d = malloc(n); if (d) memcpy(d, s, n); return d; }
char *strndup(const char *s, size_t n) {
    n = strnlen(s, n); char *d = malloc(n + 1);
    if (d) { memcpy(d, s, n); d[n] = 0; }
    return d;
}
char *strerror(int e) { (void)e; return "error"; }
int strncasecmp(const char *a, const char *b, size_t n) {
    for (; n; n--, a++, b++) {
        int x = tolower((uint8_t)*a), y = tolower((uint8_t)*b);
        if (x != y || !x) return x - y;
    }
    return 0;
}
int strcasecmp(const char *a, const char *b) { return strncasecmp(a, b, (size_t)-1); }
int strnicmp(const char *a, const char *b, size_t n) { return strncasecmp(a, b, n); }
int stricmp(const char *a, const char *b) { return strcasecmp(a, b); }
char *strupr(char *s) { for (char *p = s; *p; p++) *p = toupper((uint8_t)*p); return s; }
char *strlwr(char *s) { for (char *p = s; *p; p++) *p = tolower((uint8_t)*p); return s; }

/* ---- character classes (ASCII) ---- */

int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isalpha(int c) { return isupper(c) || islower(c); }
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isxdigit(int c) { return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
int isspace(int c) { return c == ' ' || (c >= 9 && c <= 13); }
int isblank(int c) { return c == ' ' || c == '\t'; }
int iscntrl(int c) { return (c >= 0 && c < 32) || c == 127; }
int isprint(int c) { return c >= 32 && c < 127; }
int isgraph(int c) { return c > 32 && c < 127; }
int ispunct(int c) { return isgraph(c) && !isalnum(c); }
int isascii(int c) { return c >= 0 && c < 128; }
int toupper(int c) { return islower(c) ? c - 32 : c; }
int tolower(int c) { return isupper(c) ? c + 32 : c; }

/* ---- numbers ---- */

int abs(int n) { return n < 0 ? -n : n; }
long labs(long n) { return n < 0 ? -n : n; }
long long llabs(long long n) { return n < 0 ? -n : n; }
div_t div(int a, int b) { div_t r = { a / b, a % b }; return r; }
ldiv_t ldiv(long a, long b) { ldiv_t r = { a / b, a % b }; return r; }

static unsigned long long strtox(const char *s, char **end, int base, int *neg, int *any) {
    const char *p = s; unsigned long long v = 0;
    *neg = 0; *any = 0;
    while (isspace((uint8_t)*p)) p++;
    if (*p == '-' || *p == '+') *neg = *p++ == '-';
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') && isxdigit((uint8_t)p[2])) { p += 2; base = 16; }
    else if (base == 0) base = *p == '0' ? 8 : 10;
    for (;; p++) {
        int d = isdigit((uint8_t)*p) ? *p - '0' : isalpha((uint8_t)*p) ? tolower((uint8_t)*p) - 'a' + 10 : 99;
        if (d >= base) break;
        v = v * base + d; *any = 1;
    }
    if (end) *end = (char *)(*any ? p : s);
    return v;
}
long strtol(const char *s, char **end, int base) {
    int neg, any; unsigned long long v = strtox(s, end, base, &neg, &any);
    if (!neg && v > LONG_MAX) { errno = ERANGE; return LONG_MAX; }
    if (neg && v > (unsigned long long)LONG_MAX + 1) { errno = ERANGE; return LONG_MIN; }
    return neg ? -(long)v : (long)v;
}
unsigned long strtoul(const char *s, char **end, int base) {
    int neg, any; unsigned long long v = strtox(s, end, base, &neg, &any);
    if (v > ULONG_MAX) { errno = ERANGE; return ULONG_MAX; }
    return neg ? -(unsigned long)v : (unsigned long)v;
}
long long strtoll(const char *s, char **end, int base) {
    int neg, any; unsigned long long v = strtox(s, end, base, &neg, &any);
    return neg ? -(long long)v : (long long)v;
}
unsigned long long strtoull(const char *s, char **end, int base) {
    int neg, any; unsigned long long v = strtox(s, end, base, &neg, &any);
    return neg ? -v : v;
}
int atoi(const char *s) { return (int)strtol(s, 0, 10); }
long atol(const char *s) { return strtol(s, 0, 10); }
long long atoll(const char *s) { return strtoll(s, 0, 10); }

double tl_pow10(int e);   /* math.c */
double strtod(const char *s, char **end) {
    const char *p = s; int neg = 0, digits = 0, exp10 = 0; unsigned long long m = 0;
    while (isspace((uint8_t)*p)) p++;
    if (*p == '-' || *p == '+') neg = *p++ == '-';
    if (!strncasecmp(p, "inf", 3)) { if (end) *end = (char *)p + (strncasecmp(p, "infinity", 8) ? 3 : 8); return neg ? -__builtin_inf() : __builtin_inf(); }
    if (!strncasecmp(p, "nan", 3)) { if (end) *end = (char *)p + 3; return __builtin_nan(""); }
    for (; isdigit((uint8_t)*p); p++, digits++) { if (m < 100000000000000000ULL) m = m * 10 + (*p - '0'); else exp10++; }
    if (*p == '.') for (p++; isdigit((uint8_t)*p); p++, digits++) if (m < 100000000000000000ULL) { m = m * 10 + (*p - '0'); exp10--; }
    if (!digits) { if (end) *end = (char *)s; return 0; }
    if ((*p == 'e' || *p == 'E') && (isdigit((uint8_t)p[1]) || ((p[1] == '-' || p[1] == '+') && isdigit((uint8_t)p[2])))) {
        int en = 0, eneg = 0; p++;
        if (*p == '-' || *p == '+') eneg = *p++ == '-';
        while (isdigit((uint8_t)*p)) { if (en < 10000) en = en * 10 + (*p - '0'); p++; }
        exp10 += eneg ? -en : en;
    }
    if (end) *end = (char *)p;
    double v = (double)m;
    if (exp10 < 0) v /= tl_pow10(-exp10); else if (exp10 > 0) v *= tl_pow10(exp10);
    return neg ? -v : v;
}
float strtof(const char *s, char **end) { return (float)strtod(s, end); }
double atof(const char *s) { return strtod(s, 0); }

/* xorshift: rand() gives 31 bits */
static uint32_t rand_state = 2463534242u;
void srand(unsigned seed) { rand_state = seed ? seed : 2463534242u; }
int rand(void) {
    rand_state ^= rand_state << 13; rand_state ^= rand_state >> 17; rand_state ^= rand_state << 5;
    return rand_state & RAND_MAX;
}

/* ---- sorting: heapsort, so the stack stays small and no memory is allocated ---- */

static void swapb(char *a, char *b, size_t n) {
    if (!(((uintptr_t)a | (uintptr_t)b | n) & 3))
        for (; n; n -= 4, a += 4, b += 4) { uint32_t t = *(uint32_t *)a; *(uint32_t *)a = *(uint32_t *)b; *(uint32_t *)b = t; }
    else for (; n; n--, a++, b++) { char t = *a; *a = *b; *b = t; }
}
static void sift(char *b, size_t i, size_t n, size_t sz, int (*cmp)(const void *, const void *)) {
    for (;;) {
        size_t c = 2 * i + 1;
        if (c >= n) return;
        if (c + 1 < n && cmp(b + c * sz, b + (c + 1) * sz) < 0) c++;
        if (cmp(b + i * sz, b + c * sz) >= 0) return;
        swapb(b + i * sz, b + c * sz, sz); i = c;
    }
}
void qsort(void *base, size_t n, size_t sz, int (*cmp)(const void *, const void *)) {
    char *b = base;
    if (n < 2) return;
    if (n <= 12) {   /* insertion sort: stable for small arrays, as some games expect */
        for (size_t i = 1; i < n; i++)
            for (size_t j = i; j > 0 && cmp(b + (j - 1) * sz, b + j * sz) > 0; j--) swapb(b + (j - 1) * sz, b + j * sz, sz);
        return;
    }
    for (size_t i = n / 2; i-- > 0;) sift(b, i, n, sz, cmp);
    for (size_t e = n - 1; e > 0; e--) { swapb(b, b + e * sz, sz); sift(b, 0, e, sz, cmp); }
}
void *bsearch(const void *key, const void *base, size_t n, size_t sz, int (*cmp)(const void *, const void *)) {
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t m = (lo + hi) / 2; int c = cmp(key, (const char *)base + m * sz);
        if (!c) return (char *)base + m * sz;
        if (c < 0) hi = m; else lo = m + 1;
    }
    return 0;
}

/* ---- the environment, time, and exit ---- */

char *getenv(const char *name) { (void)name; return 0; }
int system(const char *cmd) { (void)cmd; return -1; }
char *setlocale(int cat, const char *loc) { (void)cat; (void)loc; return "C"; }
sighandler_t signal(int sig, sighandler_t h) { (void)sig; (void)h; return SIG_DFL; }
int raise(int sig) { (void)sig; return 0; }

/* The real-time clock (TL_RTC) as seconds since 1970-01-01 in local time; years 1984 to 2047. */
static time_t rtc_seconds(void) {
    uint32_t v = TL_RTC;
    struct tm tm = {0};
    tm.tm_sec = v & 63; tm.tm_min = v >> 6 & 63; tm.tm_hour = v >> 12 & 31; tm.tm_mday = v >> 17 & 31;
    tm.tm_mon = (int)(v >> 22 & 15) - 1; tm.tm_year = 1984 + (int)(v >> 26) - 1900;
    if (tm.tm_mday < 1) tm.tm_mday = 1;
    if (tm.tm_mon < 0 || tm.tm_mon > 11) tm.tm_mon = 0;
    return mktime(&tm);
}
time_t time(time_t *t) { time_t v = rtc_seconds(); if (t) *t = v; return v; }
clock_t clock(void) { return TL_CLOCK; }
/* the real-time clock at the first call, then the millisecond clock counted from there */
int gettimeofday(struct timeval *tv, void *tz) {
    static time_t base; static uint32_t base_ms; static int started;
    (void)tz;
    if (!started) { base = rtc_seconds(); base_ms = TL_CLOCK; started = 1; }
    uint32_t ms = TL_CLOCK - base_ms;
    tv->tv_sec = base + ms / 1000; tv->tv_usec = ms % 1000 * 1000; return 0;
}
double difftime(time_t a, time_t b) { return (double)(a - b); }
struct tm *gmtime(const time_t *t) {   /* seconds since 1970-01-01, as a date */
    static struct tm tm; long s = *t, days = s / 86400; s %= 86400;
    tm.tm_hour = s / 3600; tm.tm_min = s / 60 % 60; tm.tm_sec = s % 60; tm.tm_wday = (days + 4) % 7;
    int y = 1970;
    for (;;) { int yd = (y % 4 == 0 && (y % 100 || y % 400 == 0)) ? 366 : 365; if (days < yd) break; days -= yd; y++; }
    tm.tm_year = y - 1900; tm.tm_yday = days;
    static const int ml[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int m = 0;
    for (; m < 12; m++) { int l = ml[m] + (m == 1 && (y % 4 == 0 && (y % 100 || y % 400 == 0))); if (days < l) break; days -= l; }
    tm.tm_mon = m; tm.tm_mday = days + 1; tm.tm_isdst = 0;
    return &tm;
}
struct tm *localtime(const time_t *t) { return gmtime(t); }
time_t mktime(struct tm *tm) {
    long days = 0;
    for (int y = 1970; y < tm->tm_year + 1900; y++) days += (y % 4 == 0 && (y % 100 || y % 400 == 0)) ? 366 : 365;
    static const int cum[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    int y = tm->tm_year + 1900;
    days += cum[tm->tm_mon % 12] + (tm->tm_mon > 1 && (y % 4 == 0 && (y % 100 || y % 400 == 0))) + tm->tm_mday - 1;
    return ((days * 24 + tm->tm_hour) * 60 + tm->tm_min) * 60 + tm->tm_sec;
}
size_t strftime(char *s, size_t n, const char *fmt, const struct tm *tm) {
    return snprintf(s, n, "%04d-%02d-%02d %02d:%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min) < (int)n ? strlen(s) : 0;
    (void)fmt;
}
char *asctime(const struct tm *tm) {
    static const char days[] = "SunMonTueWedThuFriSat", months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    static char b[32];
    snprintf(b, sizeof b, "%.3s %.3s %2d %02d:%02d:%02d %d\n", days + 3 * (tm->tm_wday % 7),
             months + 3 * (tm->tm_mon % 12), tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec, tm->tm_year + 1900);
    return b;
}
char *ctime(const time_t *t) { return asctime(gmtime(t)); }

static void (*atexit_fn[32])(void); static int natexit;
int atexit(void (*f)(void)) { if (natexit == 32) return -1; atexit_fn[natexit++] = f; return 0; }
_Noreturn void _Exit(int status) { (void)status; for (;;) __asm__ volatile("ebreak"); }
_Noreturn void exit(int status) {
    while (natexit) atexit_fn[--natexit]();
    fflush(stdout);
    _Exit(status);
}
_Noreturn void abort(void) { fputs("abort\n", stderr); _Exit(134); }
_Noreturn void __assert_fail(const char *expr, const char *file, int line) {
    fprintf(stderr, "%s:%d: assertion failed: %s\n", file, line, expr);
    _Exit(134);
}

/* ---- start-up, from crt0.S: the heap, C++ constructors, then main ---- */

void tl_heap_init(void);   /* malloc.c */
int main(int argc, char **argv);
__attribute__((weak)) const char *const tl_args[] = { "game", 0 };
extern void (*__init_array_start[])(void), (*__init_array_end[])(void);
void tl_start(void) {
    tl_heap_init();
    for (void (**f)(void) = __init_array_start; f < __init_array_end; f++) (*f)();
    int argc = 0;
    while (tl_args[argc]) argc++;
    exit(main(argc, (char **)tl_args));
}
