/* stdio for the ports (../README.md).

   Files: the board loads a file archive with the program, at __files (link.ld):
     "TLFS", count, total size in bytes, 0, then count entries of 64 bytes: a name of up to 55
     bytes ending in 0, its offset from the archive's start, and its size, then the files' bytes.
   Names match without regard to case, with "./" and leading "/" ignored, and a name that matches
   no path matches a file of the same name in any folder. Files opened for writing are kept in
   memory until the board stops, and are read in place of the archive's.

   stdout and stderr print to the text screen. stdin reads characters from tl_stdin_getc, which a
   port may define; the default has none. */
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include "../tl/tl.h"

/* ---- the archive and files in memory ---- */

typedef struct { char name[56]; uint32_t off, size; } entry_t;
extern const char __files[];
static const uint32_t *arc(void) { return (const uint32_t *)__files; }
static int arc_count(void) { return arc()[0] == 0x53464C54u ? (int)arc()[1] : 0; }
static const entry_t *arc_entry(int i) { return (const entry_t *)(__files + 16) + i; }

typedef struct ram_s { char name[128]; uint8_t *buf; long size, cap; struct ram_s *next; } ram_t;
static ram_t *rams;

/* a name as matched: lower case, '\' as '/', no "./" or leading '/', no doubled '/' */
static void norm(char *d, const char *s, size_t n) {
    size_t k = 0;
    while (*s == '/' || *s == '\\' || (s[0] == '.' && (s[1] == '/' || s[1] == '\\'))) s += *s == '.' ? 2 : 1;
    for (; *s && k + 1 < n; s++) {
        char c = *s == '\\' ? '/' : (char)tolower((uint8_t)*s);
        if (c == '/' && k && d[k - 1] == '/') continue;
        if (c == '.' && (s[1] == '/' || s[1] == '\\') && k && d[k - 1] == '/') { s++; continue; }
        d[k++] = c;
    }
    while (k && d[k - 1] == '/') k--;
    d[k] = 0;
}
static const char *base_of(const char *s) { const char *b = strrchr(s, '/'); return b ? b + 1 : s; }

static ram_t *ram_find(const char *n) {
    for (ram_t *r = rams; r; r = r->next) if (!strcmp(r->name, n)) return r;
    return 0;
}
static const entry_t *arc_find(const char *n) {
    int c = arc_count(); char e[64];
    for (int i = 0; i < c; i++) { norm(e, arc_entry(i)->name, sizeof e); if (!strcmp(e, n)) return arc_entry(i); }
    for (int i = 0; i < c; i++) { norm(e, arc_entry(i)->name, sizeof e); if (!strcmp(base_of(e), base_of(n))) return arc_entry(i); }
    return 0;
}

struct FILE {
    const uint8_t *data;   /* an archive file's bytes, or 0 */
    ram_t *ram;            /* or a file in memory */
    long pos, size;
    int kind;              /* 0 a file, 1 the text screen, 2 the keyboard */
    int write, append, eof, err, unget;
};
static FILE f_in = { 0, 0, 0, 0, 2, 0, 0, 0, 0, -1 }, f_out = { 0, 0, 0, 0, 1, 1, 0, 0, 0, -1 }, f_err = { 0, 0, 0, 0, 1, 1, 0, 0, 0, -1 };
FILE *stdin = &f_in, *stdout = &f_out, *stderr = &f_err;

__attribute__((weak)) int tl_stdin_getc(void) { return EOF; }

static ram_t *ram_new(const char *n) {
    ram_t *r = ram_find(n);
    if (!r) { r = calloc(1, sizeof *r); if (!r) return 0; strlcpy(r->name, n, sizeof r->name); r->next = rams; rams = r; }
    return r;
}

FILE *fopen(const char *path, const char *mode) {
    char n[128]; norm(n, path, sizeof n);
    int w = strchr(mode, 'w') != 0, a = strchr(mode, 'a') != 0, plus = strchr(mode, '+') != 0;
    ram_t *r = ram_find(n); const entry_t *e = r ? 0 : arc_find(n);
    if (!w && !a && !r && !e) { errno = ENOENT; return 0; }
    FILE *f = calloc(1, sizeof *f);
    if (!f) { errno = ENOMEM; return 0; }
    f->unget = -1;
    if (w || a || plus) {   /* writing: the file is kept in memory, starting from any old contents */
        if (!r) {
            if (!(r = ram_new(n))) { free(f); errno = ENOMEM; return 0; }
            if (e && !w) {
                r->buf = malloc(e->size + 1); if (!r->buf) { free(f); errno = ENOMEM; return 0; }
                memcpy(r->buf, __files + e->off, e->size); r->size = r->cap = e->size;
            }
        }
        if (w) r->size = 0;
        f->ram = r; f->write = 1; f->append = a; f->size = r->size;
        if (a) f->pos = r->size;
    } else if (r) { f->ram = r; f->size = r->size; }
    else { f->data = (const uint8_t *)__files + e->off; f->size = e->size; }
    return f;
}
FILE *freopen(const char *path, const char *mode, FILE *f) { if (f && f->kind == 0) fclose(f); return fopen(path, mode); }
int fclose(FILE *f) { if (f && f->kind == 0) free(f); return 0; }

static long fsize(FILE *f) { return f->ram ? f->ram->size : f->size; }
static const uint8_t *fbytes(FILE *f) { return f->ram ? f->ram->buf : f->data; }

int fgetc(FILE *f) {
    if (f->unget >= 0) { int c = f->unget; f->unget = -1; return c; }
    if (f->kind == 2) { int c = tl_stdin_getc(); if (c == EOF) f->eof = 1; return c; }
    if (f->kind == 1 || f->pos >= fsize(f)) { f->eof = 1; return EOF; }
    return fbytes(f)[f->pos++];
}
int getc(FILE *f) { return fgetc(f); }
int getchar(void) { return fgetc(stdin); }
int ungetc(int c, FILE *f) { if (c == EOF) return EOF; f->unget = (uint8_t)c; f->eof = 0; return c; }

size_t fread(void *p, size_t size, size_t n, FILE *f) {
    if (!size || !n) return 0;
    if (f->kind != 0) {
        size_t i, t = size * n; uint8_t *q = p;
        for (i = 0; i < t; i++) { int c = fgetc(f); if (c == EOF) break; q[i] = (uint8_t)c; }
        return i / size;
    }
    uint8_t *q = p; long want = (long)(size * n), got = 0;
    if (f->unget >= 0 && want) { *q++ = (uint8_t)f->unget; f->unget = -1; got = 1; }
    long left = fsize(f) - f->pos, k = want - got;
    if (k > left) { k = left < 0 ? 0 : left; f->eof = 1; }
    if (k) memcpy(q, fbytes(f) + f->pos, k);
    f->pos += k; got += k;
    return (size_t)got / size;
}

static void text_out(const char *s, size_t n) { while (n--) TL_TEXT = (uint8_t)*s++; }

size_t fwrite(const void *p, size_t size, size_t n, FILE *f) {
    size_t t = size * n;
    if (!t) return 0;
    if (f->kind == 1) { text_out(p, t); return n; }
    if (f->kind != 0 || !f->ram) { f->err = 1; return 0; }
    ram_t *r = f->ram;
    if (f->append) f->pos = r->size;
    if (f->pos + (long)t > r->cap) {
        long cap = r->cap ? r->cap : 256;
        while (cap < f->pos + (long)t) cap *= 2;
        uint8_t *b = realloc(r->buf, cap);
        if (!b) { f->err = 1; errno = ENOSPC; return 0; }
        r->buf = b; r->cap = cap;
    }
    if (f->pos > r->size) memset(r->buf + r->size, 0, f->pos - r->size);
    memcpy(r->buf + f->pos, p, t); f->pos += t;
    if (f->pos > r->size) r->size = f->pos;
    return n;
}
int fputc(int c, FILE *f) { uint8_t b = (uint8_t)c; return fwrite(&b, 1, 1, f) ? b : EOF; }
int putc(int c, FILE *f) { return fputc(c, f); }
int putchar(int c) { TL_TEXT = (uint8_t)c; return (uint8_t)c; }
int fputs(const char *s, FILE *f) { size_t n = strlen(s); return fwrite(s, 1, n, f) == n || !n ? 0 : EOF; }
int puts(const char *s) { text_out(s, strlen(s)); TL_TEXT = '\n'; return 0; }

int fseek(FILE *f, long off, int whence) {
    if (f->kind != 0) return -1;
    long p = whence == SEEK_SET ? off : whence == SEEK_CUR ? f->pos + off : fsize(f) + off;
    if (p < 0) { errno = EINVAL; return -1; }
    f->pos = p; f->eof = 0; f->unget = -1; return 0;
}
long ftell(FILE *f) { return f->kind == 0 ? f->pos - (f->unget >= 0) : 0; }
void rewind(FILE *f) { fseek(f, 0, SEEK_SET); f->err = 0; }
int fgetpos(FILE *f, fpos_t *pos) { *pos = ftell(f); return 0; }
int fsetpos(FILE *f, const fpos_t *pos) { return fseek(f, *pos, SEEK_SET); }
int feof(FILE *f) { return f->eof; }
int ferror(FILE *f) { return f->err; }
void clearerr(FILE *f) { f->eof = f->err = 0; }
int fflush(FILE *f) { (void)f; return 0; }
int setvbuf(FILE *f, char *buf, int mode, size_t size) { (void)f; (void)buf; (void)mode; (void)size; return 0; }
void setbuf(FILE *f, char *buf) { (void)f; (void)buf; }
int fileno(FILE *f) { return f == stdin ? 0 : f == stdout ? 1 : f == stderr ? 2 : 3; }
FILE *tmpfile(void) {
    static int k; char n[32]; snprintf(n, sizeof n, "tmp/%d", k++);
    return fopen(n, "w+");
}

char *fgets(char *s, int n, FILE *f) {
    int i = 0;
    while (i < n - 1) {
        int c = fgetc(f);
        if (c == EOF) break;
        s[i++] = (char)c;
        if (c == '\n') break;
    }
    if (!i) return 0;
    s[i] = 0; return s;
}

int remove(const char *path) {
    char n[128]; norm(n, path, sizeof n);
    for (ram_t **p = &rams; *p; p = &(*p)->next)
        if (!strcmp((*p)->name, n)) { ram_t *r = *p; *p = r->next; free(r->buf); free(r); return 0; }
    errno = ENOENT; return -1;
}
int unlink(const char *path) { return remove(path); }
int rmdir(const char *path) { (void)path; return 0; }
int rename(const char *from, const char *to) {
    char a[128], b[128]; norm(a, from, sizeof a); norm(b, to, sizeof b);
    ram_t *r = ram_find(a);
    if (!r) {   /* an archive file: copy it into memory under the new name */
        FILE *in = fopen(from, "rb"), *out;
        if (!in) return -1;
        if (!(out = fopen(to, "wb"))) { fclose(in); return -1; }
        fwrite(in->data, 1, in->size, out); fclose(in); fclose(out); return 0;
    }
    remove(to); strlcpy(r->name, b, sizeof r->name); return 0;
}
int stat(const char *path, struct stat *st) {
    char n[128], e[64]; norm(n, path, sizeof n);
    ram_t *r = ram_find(n); const entry_t *a = r ? 0 : arc_find(n);
    memset(st, 0, sizeof *st);
    if (r || a) { st->st_size = r ? r->size : (off_t)a->size; st->st_mode = S_IFREG | 0644; return 0; }
    size_t l = strlen(n);   /* a folder: some file's name starts with it */
    if (!l) { st->st_mode = S_IFDIR | 0755; return 0; }
    for (int i = 0; i < arc_count(); i++) { norm(e, arc_entry(i)->name, sizeof e); if (!strncmp(e, n, l) && e[l] == '/') { st->st_mode = S_IFDIR | 0755; return 0; } }
    for (r = rams; r; r = r->next) if (!strncmp(r->name, n, l) && r->name[l] == '/') { st->st_mode = S_IFDIR | 0755; return 0; }
    errno = ENOENT; return -1;
}
int access(const char *path, int mode) { struct stat st; (void)mode; return stat(path, &st); }
int mkdir(const char *path, mode_t mode) { (void)path; (void)mode; return 0; }
char *getcwd(char *buf, size_t n) { if (n < 2) return 0; buf[0] = '.'; buf[1] = 0; return buf; }
int chdir(const char *path) { (void)path; return 0; }
int isatty(int fd) { return fd < 3; }
unsigned sleep(unsigned s) { uint32_t t = TL_CLOCK; while (TL_CLOCK - t < s * 1000) {} return 0; }
int usleep(unsigned long us) { uint32_t t = TL_CLOCK; while (TL_CLOCK - t < us / 1000) {} return 0; }

/* directories: the names one level below a folder, from the archive and the files in memory */
struct DIR { char path[128]; int i; ram_t *r; struct dirent ent; char seen[64][56]; int nseen; };
DIR *opendir(const char *path) {
    struct stat st;
    if (stat(path, &st) || !S_ISDIR(st.st_mode)) { errno = ENOENT; return 0; }
    DIR *d = calloc(1, sizeof *d);
    if (!d) return 0;
    norm(d->path, path, sizeof d->path); d->r = rams;
    return d;
}
static int dir_child(DIR *d, const char *full) {   /* the next name under d->path, once each */
    size_t l = strlen(d->path);
    if (l && (strncmp(full, d->path, l) || full[l] != '/')) return 0;
    const char *c = full + (l ? l + 1 : 0); size_t k = strcspn(c, "/");
    if (!k || k > 55) return 0;
    for (int i = 0; i < d->nseen; i++) if (strlen(d->seen[i]) == k && !strncmp(d->seen[i], c, k)) return 0;
    memcpy(d->ent.d_name, c, k); d->ent.d_name[k] = 0;
    if (d->nseen < 64) { memcpy(d->seen[d->nseen], c, k); d->seen[d->nseen++][k] = 0; }
    return 1;
}
struct dirent *readdir(DIR *d) {
    char e[64];
    while (d->i < arc_count()) {
        const entry_t *a = arc_entry(d->i++);
        norm(e, a->name, sizeof e);
        if (dir_child(d, e)) { /* keep the archive's own spelling of the name */
            size_t l = strlen(d->path), k = strlen(d->ent.d_name);
            const char *own = a->name; while (*own == '/' || (own[0] == '.' && own[1] == '/')) own += *own == '.' ? 2 : 1;
            if (strlen(own) >= (l ? l + 1 : 0) + k) memcpy(d->ent.d_name, own + (l ? l + 1 : 0), k);
            return &d->ent;
        }
    }
    while (d->r) { ram_t *r = d->r; d->r = r->next; if (dir_child(d, r->name)) return &d->ent; }
    return 0;
}
int closedir(DIR *d) { free(d); return 0; }

/* ---- printf ---- */

typedef struct { char *o; size_t n, len; FILE *f; char buf[64]; int nb; } out_t;
static void flushout(out_t *o) { if (o->f && o->nb) { fwrite(o->buf, 1, o->nb, o->f); o->nb = 0; } }
static void put(out_t *o, char c) {
    if (o->f) { o->buf[o->nb++] = c; if (o->nb == (int)sizeof o->buf) flushout(o); }
    else if (o->len + 1 < o->n) o->o[o->len] = c;
    o->len++;
}
static void pad(out_t *o, char c, int n) { while (n-- > 0) put(o, c); }

double tl_pow10(int e);   /* math.c */

/* digits of x >= 0 to prec places after the point, into d (as many as fit); returns the
   number of digits before the point */
static int fdigits(double x, int prec, char *d, int max, int *nd) {
    /* x = m * 10^e10 with m as an integer of up to 17 digits */
    int e10 = 0;
    if (x >= 1e17) { while (x >= 1e17) { x /= 10; e10++; } }
    double p10 = tl_pow10(prec), scaled = x * p10;
    /* exact error of the product (Dekker), to settle apparent ties; 10^prec is exact to 10^22 */
    double err = 0;
    if (prec <= 22) {
        const double sp = 134217729.0;   /* 2^27 + 1 */
        double xa = x * sp, xh = xa - (xa - x), xl = x - xh;
        double pa = p10 * sp, ph = pa - (pa - p10), pl = p10 - ph;
        err = ((xh * ph - scaled) + xh * pl + xl * ph) + xl * pl;
    }
    int extra = 0;
    while (scaled >= 1.8e19) { scaled /= 10; extra++; }
    unsigned long long m = (unsigned long long)scaled;   /* round half to even */
    double frac = scaled - (double)m;
    if (frac > 0.5 || (frac == 0.5 && (err > 0 || (err == 0 && (m & 1))))) m++;
    char tmp[40]; int n = 0;
    do { tmp[n++] = (char)('0' + m % 10); m /= 10; } while (m);
    int k = 0;
    for (int i = n - 1; i >= 0 && k < max; i--) d[k++] = tmp[i];
    for (int i = 0; i < extra + e10 && k < max; i++) d[k++] = '0';
    *nd = k;
    return k - prec;
}

static void fmt_float(out_t *o, double x, char conv, int prec, int left, int zero, int plus, int space, int alt, int width) {
    char body[400]; int bl = 0; char sign = 0;
    if (__builtin_signbit(x)) { sign = '-'; x = -x; } else if (plus) sign = '+'; else if (space) sign = ' ';
    int up = conv >= 'A' && conv <= 'Z';
    if (__builtin_isnan(x) || __builtin_isinf(x)) {
        const char *s = __builtin_isnan(x) ? (up ? "NAN" : "nan") : (up ? "INF" : "inf");
        int w = width - 3 - !!sign; if (!left) pad(o, ' ', w);
        if (sign) put(o, sign);
        for (; *s; s++) put(o, *s);
        if (left) pad(o, ' ', w);
        return;
    }
    if (prec < 0) prec = 6;
    if (prec > 40) prec = 40;
    char lc = (char)tolower((uint8_t)conv);
    int gstyle = lc == 'g';
    if (gstyle) {
        if (!prec) prec = 1;
        int e = 0; double y = x;
        if (y != 0) { while (y >= 10) { y /= 10; e++; } while (y < 1) { y *= 10; e--; } }
        /* rounding may carry into another digit: check with the digits themselves */
        if (y != 0) { double r = y + 0.5 * tl_pow10(-(prec - 1)) ; if (r >= 10) e++; }
        if (e < -4 || e >= prec) { lc = 'e'; prec = prec - 1; } else { lc = 'f'; prec = prec - 1 - e; }
    }
    if (lc == 'f') {
        char d[360]; int nd; int ip = fdigits(x, prec, d, 340, &nd);
        if (ip <= 0) { body[bl++] = '0'; } else for (int i = 0; i < ip; i++) body[bl++] = d[i];
        if (prec || alt) body[bl++] = '.';
        for (int i = 0; i < prec; i++) { int k = ip + i; body[bl++] = k < 0 ? '0' : d[k]; }
    } else {   /* e */
        int e = 0;
        if (x != 0) { while (x >= 10) { x /= 10; e++; } while (x < 1) { x *= 10; e--; } }
        char d[64]; int nd; int ip = fdigits(x, prec, d, 60, &nd);
        if (ip > 1) { e++; fdigits(x / 10, prec, d, 60, &nd); }   /* 9.99... rounded up to 10 */
        body[bl++] = d[0];
        if (prec || alt) body[bl++] = '.';
        for (int i = 1; i <= prec; i++) body[bl++] = d[i];
        body[bl++] = up ? 'E' : 'e'; body[bl++] = e < 0 ? '-' : '+';
        int ae = e < 0 ? -e : e;
        if (ae >= 100) body[bl++] = (char)('0' + ae / 100);
        body[bl++] = (char)('0' + ae / 10 % 10); body[bl++] = (char)('0' + ae % 10);
    }
    if (gstyle && !alt) {   /* %g drops trailing zeros, and the point if nothing follows it */
        int ep = 0; while (ep < bl && body[ep] != 'e' && body[ep] != 'E') ep++;
        int dot = -1; for (int i = 0; i < ep; i++) if (body[i] == '.') dot = i;
        if (dot >= 0) {
            int z = ep; while (z > dot + 1 && body[z - 1] == '0') z--;
            if (z == dot + 1) z = dot;
            memmove(body + z, body + ep, bl - ep); bl -= ep - z;
        }
    }
    int w = width - bl - !!sign;
    if (!left && !zero) pad(o, ' ', w);
    if (sign) put(o, sign);
    if (!left && zero) pad(o, '0', w);
    for (int i = 0; i < bl; i++) put(o, body[i]);
    if (left) pad(o, ' ', w);
}

static int vformat(out_t *o, const char *fmt, va_list ap) {
    for (; *fmt; fmt++) {
        if (*fmt != '%') { put(o, *fmt); continue; }
        int left = 0, zero = 0, plus = 0, space = 0, alt = 0, width = 0, prec = -1, lng = 0;
        fmt++;
        for (;; fmt++) {
            if (*fmt == '-') left = 1; else if (*fmt == '0') zero = 1; else if (*fmt == '+') plus = 1;
            else if (*fmt == ' ') space = 1; else if (*fmt == '#') alt = 1; else break;
        }
        if (*fmt == '*') { width = va_arg(ap, int); if (width < 0) { left = 1; width = -width; } fmt++; }
        else while (isdigit((uint8_t)*fmt)) width = width * 10 + (*fmt++ - '0');
        if (*fmt == '.') {
            fmt++; prec = 0;
            if (*fmt == '*') { prec = va_arg(ap, int); fmt++; }
            else while (isdigit((uint8_t)*fmt)) prec = prec * 10 + (*fmt++ - '0');
        }
        for (;; fmt++) {
            if (*fmt == 'l') lng++; else if (*fmt == 'h' || *fmt == 'z' || *fmt == 't' || *fmt == 'L') {}
            else if (*fmt == 'j') lng = 2; else break;
        }
        char buf[24]; const char *s = buf; int len = 0; char sign = 0; const char *prefix = "";
        unsigned long long u = 0; int base = 10, is_num = 0;
        switch (*fmt) {
        case 'd': case 'i': {
            long long v = lng >= 2 ? va_arg(ap, long long) : va_arg(ap, int);
            if (v < 0) { sign = '-'; u = -(unsigned long long)v; } else { u = v; if (plus) sign = '+'; else if (space) sign = ' '; }
            is_num = 1; break;
        }
        case 'u': u = lng >= 2 ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned); is_num = 1; break;
        case 'o': u = lng >= 2 ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned); base = 8; is_num = 1; if (alt) prefix = "0"; break;
        case 'x': case 'X': u = lng >= 2 ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned); base = 16; is_num = 1;
            if (alt && u) prefix = *fmt == 'x' ? "0x" : "0X"; break;
        case 'p': u = (uintptr_t)va_arg(ap, void *); base = 16; is_num = 1; prefix = "0x"; break;
        case 's': s = va_arg(ap, const char *); if (!s) s = "(null)";
            len = prec >= 0 ? (int)strnlen(s, prec) : (int)strlen(s); zero = 0; break;
        case 'c': buf[0] = (char)va_arg(ap, int); len = 1; zero = 0; break;
        case 'n': *va_arg(ap, int *) = (int)o->len; continue;
        case '%': buf[0] = '%'; len = 1; break;
        case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
            fmt_float(o, va_arg(ap, double), *fmt == 'a' ? 'g' : *fmt == 'A' ? 'G' : *fmt, prec, left, zero, plus, space, alt, width);
            continue;
        default: buf[0] = *fmt; len = 1; if (!*fmt) fmt--; break;
        }
        if (is_num) {
            const char *dig = *fmt == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            char *e = buf + sizeof buf; char *p = e;
            do { *--p = dig[u % base]; u /= base; } while (u);
            if (prec == 0 && p == e - 1 && *p == '0') p = e;
            s = p; len = (int)(e - p);
            if (prec >= 0) zero = 0;
        }
        int zp = is_num && prec > len ? prec - len : 0;
        int padn = width - len - zp - !!sign - (int)strlen(prefix);
        if (!left && !zero) pad(o, ' ', padn);
        if (sign) put(o, sign);
        for (const char *q = prefix; *q; q++) put(o, *q);
        if (!left && zero) pad(o, '0', padn);
        pad(o, '0', zp);
        for (int i = 0; i < len; i++) put(o, s[i]);
        if (left) pad(o, ' ', padn);
    }
    return (int)o->len;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
    out_t o = { out, n, 0, 0, {0}, 0 };
    int r = vformat(&o, fmt, ap);
    if (n) out[o.len < n ? o.len : n - 1] = 0;
    return r;
}
int snprintf(char *out, size_t n, const char *fmt, ...) { va_list ap; va_start(ap, fmt); int r = vsnprintf(out, n, fmt, ap); va_end(ap); return r; }
int vsprintf(char *out, const char *fmt, va_list ap) { return vsnprintf(out, (size_t)1 << 30, fmt, ap); }
int sprintf(char *out, const char *fmt, ...) { va_list ap; va_start(ap, fmt); int r = vsprintf(out, fmt, ap); va_end(ap); return r; }
int vfprintf(FILE *f, const char *fmt, va_list ap) {
    out_t o = { 0, 0, 0, f, {0}, 0 };
    int r = vformat(&o, fmt, ap); flushout(&o); return r;
}
int fprintf(FILE *f, const char *fmt, ...) { va_list ap; va_start(ap, fmt); int r = vfprintf(f, fmt, ap); va_end(ap); return r; }
int vprintf(const char *fmt, va_list ap) { return vfprintf(stdout, fmt, ap); }
int printf(const char *fmt, ...) { va_list ap; va_start(ap, fmt); int r = vprintf(fmt, ap); va_end(ap); return r; }
void perror(const char *s) { if (s && *s) fprintf(stderr, "%s: ", s); fputs("error\n", stderr); }

/* ---- scanf ---- */

typedef struct { const char *s; FILE *f; int n; } in_t;
static int iget(in_t *in) {
    int c = in->f ? fgetc(in->f) : (*in->s ? (uint8_t)*in->s++ : EOF);
    if (c != EOF) in->n++;
    return c;
}
static void iunget(in_t *in, int c) {
    if (c == EOF) return;
    in->n--;
    if (in->f) ungetc(c, in->f); else in->s--;
}

static int vscan(in_t *in, const char *fmt, va_list ap) {
    int count = 0, c;
    for (; *fmt; fmt++) {
        if (isspace((uint8_t)*fmt)) { while (isspace(c = iget(in))) {} iunget(in, c); continue; }
        if (*fmt != '%' || fmt[1] == '%') {
            if (*fmt == '%') fmt++;
            if ((c = iget(in)) != (uint8_t)*fmt) { iunget(in, c); return c == EOF && !count ? EOF : count; }
            continue;
        }
        fmt++;
        int skip = 0, width = 0, lng = 0, half = 0;
        if (*fmt == '*') { skip = 1; fmt++; }
        while (isdigit((uint8_t)*fmt)) width = width * 10 + (*fmt++ - '0');
        for (;; fmt++) { if (*fmt == 'l') lng++; else if (*fmt == 'h') half++; else if (*fmt == 'z' || *fmt == 'j' || *fmt == 't' || *fmt == 'L') {} else break; }
        if (!width) width = 0x7FFFFFFF;
        char conv = *fmt;
        if (conv == 'n') { if (!skip) *va_arg(ap, int *) = in->n; continue; }
        if (conv != 'c' && conv != '[') { while (isspace(c = iget(in))) {} iunget(in, c); }
        if (conv == 'c') {
            if (width == 0x7FFFFFFF) width = 1;
            char *d = skip ? 0 : va_arg(ap, char *);
            for (int i = 0; i < width; i++) { if ((c = iget(in)) == EOF) return count ? count : EOF; if (d) d[i] = (char)c; }
            if (!skip) count++;
            continue;
        }
        if (conv == 's' || conv == '[') {
            char set[256] = {0}; int neg = 0;
            if (conv == '[') {
                fmt++;
                if (*fmt == '^') { neg = 1; fmt++; }
                if (*fmt == ']') { set[']'] = 1; fmt++; }
                for (; *fmt && *fmt != ']'; fmt++) {
                    if (fmt[1] == '-' && fmt[2] && fmt[2] != ']') { for (int k = (uint8_t)fmt[0]; k <= (uint8_t)fmt[2]; k++) set[k] = 1; fmt += 2; }
                    else set[(uint8_t)*fmt] = 1;
                }
            }
            char *d = skip ? 0 : va_arg(ap, char *); int k = 0;
            while (k < width) {
                c = iget(in);
                if (c == EOF) break;
                int ok = conv == 's' ? !isspace(c) : (neg ? !set[c] : set[c]);
                if (!ok) { iunget(in, c); break; }
                if (d) d[k] = (char)c;
                k++;
            }
            if (!k) return count ? count : (c == EOF ? EOF : count);
            if (d) { d[k] = 0; count++; }
            continue;
        }
        /* numbers: gather the characters, then convert */
        char num[80]; int k = 0;
        int isfloat = conv == 'f' || conv == 'e' || conv == 'g' || conv == 'E' || conv == 'G' || conv == 'a';
        while (k < width && k < 79) {
            c = iget(in);
            int ok = isxdigit(c) || c == '-' || c == '+' || ((conv == 'x' || conv == 'X' || conv == 'i' || conv == 'p') && (c == 'x' || c == 'X'));
            if (isfloat) ok = isdigit(c) || c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E';
            else if (conv == 'd' || conv == 'u') ok = isdigit(c) || ((c == '-' || c == '+') && !k);
            if ((c == '-' || c == '+') && k && !(isfloat && (num[k - 1] == 'e' || num[k - 1] == 'E'))) ok = 0;
            if (!ok) { iunget(in, c); break; }
            num[k++] = (char)c;
        }
        num[k] = 0;
        if (!k) return count ? count : (c == EOF ? EOF : count);
        char *end;
        if (isfloat) {
            double v = strtod(num, &end);
            if (end == num) return count;
            if (!skip) { if (lng) *va_arg(ap, double *) = v; else *va_arg(ap, float *) = (float)v; count++; }
        } else {
            int base = conv == 'x' || conv == 'X' || conv == 'p' ? 16 : conv == 'o' ? 8 : conv == 'i' ? 0 : 10;
            unsigned long long v = conv == 'd' || conv == 'i' ? (unsigned long long)strtoll(num, &end, base) : strtoull(num, &end, base);
            if (end == num) return count;
            /* give back what the number did not use */
            for (char *q = num + k - 1; q >= end; q--) iunget(in, (uint8_t)*q);
            if (!skip) {
                if (conv == 'p') *va_arg(ap, void **) = (void *)(uintptr_t)v;
                else if (lng >= 2) *va_arg(ap, long long *) = (long long)v;
                else if (half == 1) *va_arg(ap, short *) = (short)v;
                else if (half >= 2) *va_arg(ap, char *) = (char)v;
                else *va_arg(ap, int *) = (int)v;
                count++;
            }
        }
    }
    return count;
}
int vsscanf(const char *s, const char *fmt, va_list ap) { in_t in = { s, 0, 0 }; return vscan(&in, fmt, ap); }
int sscanf(const char *s, const char *fmt, ...) { va_list ap; va_start(ap, fmt); int r = vsscanf(s, fmt, ap); va_end(ap); return r; }
int fscanf(FILE *f, const char *fmt, ...) { va_list ap; va_start(ap, fmt); in_t in = { 0, f, 0 }; int r = vscan(&in, fmt, ap); va_end(ap); return r; }
