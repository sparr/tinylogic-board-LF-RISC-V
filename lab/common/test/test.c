/* Tests of the runtime, run in the emulator: ./build.sh, then the command it prints. Each line
   printed is "ok" or "FAIL" with what differed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <setjmp.h>
#include <dirent.h>
#include "../tl/tl.h"

static int fails;
static void check_s(const char *what, const char *got, const char *want) {
    if (strcmp(got, want)) { printf("FAIL %s: got [%s] want [%s]\n", what, got, want); fails++; }
}
static void check_d(const char *what, double got, double want, double tol) {
    if (!(fabs(got - want) <= tol * (fabs(want) > 1 ? fabs(want) : 1))) {
        printf("FAIL %s: got %.17g want %.17g\n", what, got, want); fails++;
    }
}
static jmp_buf jb;
static void jump(int v) { longjmp(jb, v); }
static int cmpint(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

int main(void) {
    char b[200];
    snprintf(b, sizeof b, "%d %5d|%-5d|%05d %x %X %#x %o %u %ld %lld", -42, 7, 7, 42, 255, 255, 255, 8, 4000000000u, -5L, -1234567890123LL);
    check_s("ints", b, "-42     7|7    |00042 ff FF 0xff 10 4000000000 -5 -1234567890123");
    snprintf(b, sizeof b, "%s|%10s|%-6s|%.2s|%c|%%", "abc", "right", "left", "xyz", 'Q');
    check_s("strings", b, "abc|     right|left  |xy|Q|%");
    snprintf(b, sizeof b, "%f %.2f %8.3f %e %.3E %g %g %g %g", 3.14159, 2.005, -1.5, 12345.678, 0.000123, 100000.0, 1e6, 0.0001, 0.5);
    check_s("floats", b, "3.141590 2.00   -1.500 1.234568e+04 1.230E-04 100000 1e+06 0.0001 0.5");
    snprintf(b, sizeof b, "%.0f %.1f %g %g", 2.5, 0.05, 123456789.0, 1.0 / 3);
    check_s("floats 2", b, "2 0.1 1.23457e+08 0.333333");

    int x, y; char w[20]; unsigned u; float f; double d; char c; int n;
    int k = sscanf("  12 -7 word 0x1F 2.5 3e2 Z rest", "%d %d %19s %x %f %lf %c%n", &x, &y, w, &u, &f, &d, &c, &n);
    snprintf(b, sizeof b, "%d %d %d %s %u %g %g %c %d", k, x, y, w, u, f, d, c, n);
    check_s("sscanf", b, "7 12 -7 word 31 2.5 300 Z 27");
    k = sscanf("10x20:abc,def", "%dx%d:%[a-z],%3s", &x, &y, w, b + 100);
    snprintf(b, sizeof b, "%d %d %d %s %s", k, x, y, w, b + 100);
    check_s("sscanf 2", b, "4 10 20 abc def");

    check_d("sqrt", sqrt(2), 1.4142135623730951, 1e-15);
    check_d("sin", sin(1), 0.8414709848078965, 1e-15);
    check_d("cos", cos(100), 0.8623188722876839, 1e-13);
    check_d("tan", tan(0.5), 0.5463024898437905, 1e-15);
    check_d("atan2", atan2(-1, -2), -2.677945044588987, 1e-15);
    check_d("atan", atan(10), 1.4711276743037347, 1e-15);
    check_d("asin", asin(0.3), 0.3046926540153975, 1e-15);
    check_d("exp", exp(5.5), 244.69193226422038, 1e-15);
    check_d("log", log(1234.5), 7.118421308785234, 1e-15);
    check_d("pow", pow(2.5, 3.3), 20.568471942722457, 1e-14);
    check_d("pow int", pow(-2, 5), -32, 0);
    check_d("floor", floor(-2.5), -3, 0);
    check_d("ceil", ceil(2.1), 3, 0);
    check_d("fmod", fmod(10.5, 3), 1.5, 0);
    check_d("round", round(-2.5), -3, 0);
    check_d("strtod", strtod("-1.25e-3", 0), -0.00125, 1e-16);
    check_d("int to double", (double)123456789, 123456789, 0);
    check_d("float mul", 1.5f * 2.25f, 3.375, 0);

    /* malloc: many sizes, freed in a scattered order, then one big block, which needs all of
       them joined again */
    void *p[500];
    for (int i = 0; i < 500; i++) { p[i] = malloc((i * 37) % 2000 + 1); memset(p[i], i, (i * 37) % 2000 + 1); }
    for (int i = 0; i < 500; i++) {
        unsigned char *q = p[i];
        for (int j = 0; j < (i * 37) % 2000 + 1; j++) if (q[j] != (unsigned char)i) { printf("FAIL malloc contents %d\n", i); fails++; break; }
    }
    for (int i = 0; i < 500; i += 2) free(p[i]);
    for (int i = 1; i < 500; i += 2) p[i] = realloc(p[i], 3000);
    for (int i = 1; i < 500; i += 2) free(p[i]);
    extern size_t tl_heap_size(void), tl_heap_free(void);
    if (tl_heap_free() != tl_heap_size()) { printf("FAIL heap after free: %u of %u\n", (unsigned)tl_heap_free(), (unsigned)tl_heap_size()); fails++; }
    void *big = malloc(tl_heap_size() - 64);
    if (!big) { printf("FAIL one block of the whole heap\n"); fails++; }
    free(big);

    int arr[100]; for (int i = 0; i < 100; i++) arr[i] = (i * 7919) % 101;
    qsort(arr, 100, sizeof arr[0], cmpint);
    for (int i = 1; i < 100; i++) if (arr[i - 1] > arr[i]) { printf("FAIL qsort\n"); fails++; break; }

    int v = setjmp(jb);
    if (!v) jump(5);
    else if (v != 5) { printf("FAIL longjmp %d\n", v); fails++; }

    /* files: one from the archive, one written and read back */
    FILE *fp = fopen("./Data/Hello.TXT", "rb");
    if (!fp) { printf("FAIL fopen archive\n"); fails++; }
    else { fgets(b, sizeof b, fp); check_s("archive file", b, "hello from the archive\n"); fseek(fp, 0, SEEK_END); if (ftell(fp) != 23) { printf("FAIL ftell %ld\n", ftell(fp)); fails++; } fclose(fp); }
    fp = fopen("save/game.sav", "wb"); fprintf(fp, "level %d\n", 3); fwrite("xyz", 1, 3, fp); fclose(fp);
    fp = fopen("SAVE/GAME.SAV", "r"); fgets(b, sizeof b, fp); check_s("written file", b, "level 3\n");
    n = (int)fread(b, 1, 10, fp); b[n] = 0; check_s("written file 2", b, "xyz"); fclose(fp);
    DIR *dir = opendir("data"); struct dirent *de; b[0] = 0;
    while (dir && (de = readdir(dir))) { strcat(b, de->d_name); strcat(b, ","); }
    if (dir) closedir(dir);
    check_s("readdir", b, "Hello.TXT,more,");

    uint32_t t0 = tl_ms(); volatile int spin = 0; for (int i = 0; i < 23000; i++) spin++;
    uint32_t dt = tl_ms() - t0;
    if (dt < 30 || dt > 80) { printf("FAIL clock: %u ms for about 100,000 instructions\n", (unsigned)dt); fails++; }

    printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails;
}
