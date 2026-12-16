/* A model of the guide's RV32I CPU with the devices in ../PLAN.md, fast enough to run whole
   programs. It follows the CPU where a program could tell the difference:

   - Instructions come from IMEM, a ROM numbered in words; the PC's bits above its size are ignored.
   - Loads and stores with address bit 31 clear go to DMEM, which also ignores the bits above its size.
   - Address bit 31 set reaches a device; bits 5 to 2 pick which one. A load or store that no device
     answers stops the run.
   - The CPU halts on any SYSTEM instruction (ecall, ebreak, CSRs), on a misaligned load or store, and
     on a jump or taken branch to an address with bit 1 set. jalr clears bit 0 of its target.

   Frames: each time the PC reaches the ELF symbol named by -F (default gfx_update_screen), a frame
   ends. The emulator prints the instructions since the last frame and the lines drawn, and with -o
   writes the frame's vector picture as an SVG.

   usage: rvemu [-i imem_words] [-d dmem_words] [-n max_instr] [-f max_frames] [-F frame_symbol]
                [-k keyscript] [-o out_dir] [-p] [-q] [-D] [-U words] [-L file@address]
                [-S WIDTHxHEIGHT] [-c MHz] [-t touchscript] [-T typescript] [-P frames]
                [-e every] program.elf

   keyscript lines: "<frame> [key name ...]", names as in ../platform/keymap.h: from that frame
   on, those keys are held and no others.
   -p prints the instructions spent in each function and the calls between functions. -q prints
   frames only every 60th. -D loads only the program's code, as the board's IMEM holds it, and
   leaves DMEM zero: the program has to store its own data. Text screen output is printed as
   lines starting "text: ".

   For a CPU with one Big Memory for code and data (../../doom/PLAN.md):
   -U gives it that many words, and the program's code and data both load into it. Its first
   64K words (bytes 0 to 3FFFF) are write-protected, as on the board: stores there are ignored.
   The first such store is reported, with its PC, and the count at the end.
   -L loads a file's bytes into memory at a byte address, after the program (for a WAD).
   -S adds the pixel screen as video memory, 8 bits a dot at 0x40000000 (address bit 30, bit 31
   clear): dots in order y * WIDTH + x, 4 a word, each dot's byte a colour number. The board's is
   320x200. With -o each frame is also written as a PPM through the palette, or every Nth with
   -e N. The palette starts black.

   The devices of the board with one Big Memory (../../common/README.md):
   - A load from FFFFFFD0 gives the real-time clock: the host's local time when the run started,
     advanced by the instructions run at the CPU speed -c (default 2.3 MHz, one instruction a
     clock), packed as ../../common/tl/tl.h describes.
   - A load from FFFFFFD4 gives a clock in milliseconds, counted the same way.
   - A load from FFFFFFD8 gives touch: x in bits 0 to 15, y in bits 16 to 23, bit 31 while
     pressed. -t names a script of lines "<frame> x y" (pressed there from that frame on) or
     "<frame> -" (released).
   - A store to FFFFFFD8 sets a palette entry: colour number in bits 24 to 31, 0xRRGGBB below.
   -T names a script of lines "<frame> text": from that frame on, the text is typed on the keys,
   each character held for -P frames (default 2) and then released for as many. "\n" in the text
   is Enter. Key and typing scripts may be used together; their entries are merged by frame. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#define KEYMAP_NAMES
#include "../platform/keymap.h"

typedef struct { uint32_t addr; char *name; } sym_t;

static uint32_t *rom, *ram, rom_words = 1 << 16, ram_words = 1 << 16;
static int code_only, unified; static uint64_t protected_stores;
static uint8_t *screen; static int scr_w, scr_h;
static sym_t *syms; static int nsyms;
static uint64_t *prof;

typedef struct { int32_t x0, y0, x1, y1; } line_t;   /* the screen's 16-bit units */
static line_t *lines; static int nlines, maxlines;
static int beam_x, beam_y;
static uint32_t keys[4], touch, palette[256];
static time_t start_time;
static uint64_t n;   /* instructions run */
static double mhz = 2.3;
static struct { long frame; uint32_t w[4]; } *script; static int nscript;
static char textline[256]; static int ntext;

static void die(const char *m) { fprintf(stderr, "rvemu: %s\n", m); exit(2); }

static int symcmp(const void *a, const void *b) {
    uint32_t x = ((sym_t *)a)->addr, y = ((sym_t *)b)->addr; return x < y ? -1 : x > y;
}

static void load_elf(const char *path) {
    FILE *f = fopen(path, "rb"); if (!f) die("cannot open program");
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *b = malloc(n); if (fread(b, 1, n, f) != (size_t)n) die("short read"); fclose(f);
    if (memcmp(b, "\x7f" "ELF\x01\x01", 6)) die("not a 32-bit little-endian ELF");
    uint32_t phoff = *(uint32_t *)(b + 28), shoff = *(uint32_t *)(b + 32);
    uint16_t phnum = *(uint16_t *)(b + 44), shnum = *(uint16_t *)(b + 48);
    for (int i = 0; i < phnum; i++) {
        uint32_t *ph = (uint32_t *)(b + phoff + 32 * i);
        if (ph[0] != 1) continue;   /* PT_LOAD */
        uint32_t off = ph[1], va = ph[2], fsz = ph[4], msz = ph[5], flags = ph[6];
        int code = flags & 1;
        if (unified) code = 0;
        if (code && (va + msz + 3) / 4 > rom_words) die("the code does not fit in IMEM");
        if (!code && code_only) continue;
        if (!code && unified && (va + msz + 3) / 4 > ram_words) die("the program does not fit in memory");
        for (uint32_t k = 0; k < msz; k += 4) {
            uint32_t w = 0;
            for (int j = 0; j < 4; j++) if (k + j < fsz) w |= (uint32_t)b[off + k + j] << 8 * j;
            if (code) rom[((va + k) >> 2) % rom_words] = w;
            else ram[((va + k) >> 2) % ram_words] = w;
        }
    }
    for (int i = 0; i < shnum; i++) {   /* .symtab: functions and objects, for frames and the profile */
        uint32_t *sh = (uint32_t *)(b + shoff + 40 * i);
        if (sh[1] != 2) continue;
        uint32_t *strsh = (uint32_t *)(b + shoff + 40 * sh[6]);
        char *str = (char *)b + strsh[4];
        int cnt = sh[5] / 16; syms = malloc(sizeof(sym_t) * cnt);
        for (int k = 0; k < cnt; k++) {
            uint8_t *s = b + sh[4] + 16 * k;
            if ((s[12] & 15) != 2) continue;   /* STT_FUNC */
            syms[nsyms].addr = *(uint32_t *)(s + 4); syms[nsyms].name = str + *(uint32_t *)s; nsyms++;
        }
    }
    qsort(syms, nsyms, sizeof(sym_t), symcmp);
}

static uint32_t sym_addr(const char *name) {
    for (int i = 0; i < nsyms; i++) if (!strcmp(syms[i].name, name)) return syms[i].addr;
    return 0xFFFFFFFF;
}

static const char *sym_at(uint32_t a) {
    int lo = 0, hi = nsyms - 1, r = -1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (syms[m].addr <= a) { r = m; lo = m + 1; } else hi = m - 1; }
    return r < 0 ? "?" : syms[r].name;
}

static void write_svg(const char *dir, long frame) {
    char p[4096]; snprintf(p, sizeof p, "%s/frame%05ld.svg", dir, frame);
    FILE *f = fopen(p, "w"); if (!f) die("cannot write svg");
    /* 512 by 512, the screen's 0 to 65535 scaled down, Y down as SVG counts it */
    fprintf(f, "<svg xmlns='http://www.w3.org/2000/svg' width='512' height='512' viewBox='0 0 512 512'>"
               "<rect width='100%%' height='100%%' fill='black'/><g stroke='#4f4' stroke-width='1.5' stroke-linecap='round'>\n");
    for (int i = 0; i < nlines; i++)
        fprintf(f, "<line x1='%g' y1='%g' x2='%g' y2='%g'/>\n", lines[i].x0 / 128.0, lines[i].y0 / 128.0,
                lines[i].x1 / 128.0, lines[i].y1 / 128.0);
    fprintf(f, "</g></svg>\n"); fclose(f);
}

static void write_ppm(const char *dir, long frame) {
    char p[4096]; snprintf(p, sizeof p, "%s/frame%05ld.ppm", dir, frame);
    FILE *f = fopen(p, "wb"); if (!f) die("cannot write ppm");
    fprintf(f, "P6\n%d %d\n255\n", scr_w, scr_h);
    for (int i = 0; i < scr_w * scr_h; i++) {
        uint32_t c = palette[screen[i]];
        fputc(c >> 16 & 255, f); fputc(c >> 8 & 255, f); fputc(c & 255, f);
    }
    fclose(f);
}

static int is_screen(uint32_t a) { return screen && !(a >> 31) && (a >> 30 & 1); }
static uint32_t *screen_word(uint32_t a) {
    uint32_t i = (a & 0x3FFFFFFF) >> 2;
    if (i >= (uint32_t)(scr_w * scr_h + 3) / 4) return 0;
    return (uint32_t *)screen + i;
}

static const char *bad_device;

static uint32_t rtc(void) {
    time_t t = start_time + (time_t)(n / (mhz * 1e6));
    struct tm *tm = localtime(&t);
    return (uint32_t)(tm->tm_year + 1900) % 64 << 26 | (uint32_t)(tm->tm_mon + 1) << 22 | (uint32_t)tm->tm_mday << 17 |
           (uint32_t)tm->tm_hour << 12 | (uint32_t)tm->tm_min << 6 | (uint32_t)tm->tm_sec;
}

/* Address bits 5 to 2: 4 (D0) the real-time clock and the vector screen's move, 5 (D4) the
   millisecond clock and the vector screen's draw, 6 (D8) touch and the palette, 8 to 11 (E0 to EC)
   the keyboard's KEYS0 to KEYS3, 12 (F0) the dial and NUMBER_SCREEN, 13 (F4) the text screen. */
static uint32_t dev_read(uint32_t a) {
    switch (a >> 2 & 15) {
    case 8: case 9: case 10: case 11: return keys[(a >> 2) & 3];
    case 12: return 0;                /* the dial */
    case 4: return rtc();
    case 5: return (uint32_t)(n / (mhz * 1000.0));
    case 6: return touch;
    default: bad_device = "a load from an address no device answers"; return 0;
    }
}

static void dev_write(uint32_t a, uint32_t v) {
    int x = v & 0xFFFF, y = v >> 16;
    switch (a >> 2 & 15) {
    case 4: beam_x = x; beam_y = y; break;   /* FFFFFFD0 move */
    case 5:                                    /* FFFFFFD4 draw */
        if (nlines == maxlines) { maxlines = maxlines ? 2 * maxlines : 4096; lines = realloc(lines, sizeof(line_t) * maxlines); }
        lines[nlines++] = (line_t){beam_x, beam_y, x, y}; beam_x = x; beam_y = y; break;
    case 6: palette[v >> 24] = v & 0xFFFFFF; break;
    case 12: printf("NUMBER_SCREEN %08X\n", v); break;
    case 13:
        if ((v & 0xFF) == '\n' || ntext == (int)sizeof textline - 1) { textline[ntext] = 0; printf("text: %s\n", textline); ntext = 0; }
        if ((v & 0xFF) != '\n') textline[ntext++] = (char)v;
        break;
    default: bad_device = "a store to an address no device answers"; break;
    }
}

/* The keys for one typed character: 0 if it has none. */
static int char_keys(int c, int held[2]) {
    static const char *shifted = ")!@#$%^&*(", *plain = "`-=[]\\;',./", *upper = "~_+{}|:\"<>?";
    int n = 0;
    if (c >= 'a' && c <= 'z') { held[n++] = KEY_LETTER(c - 32); return n; }
    if (c >= 'A' && c <= 'Z') { held[n++] = KEY_LETTER(c); held[n++] = KEY_LSHIFT; return n; }
    if (c >= '0' && c <= '9') { held[n++] = KEY_DIGIT(c - '0'); return n; }
    if (c == ' ') { held[n++] = KEY_SPACE; return n; }
    if (c == '\n') { held[n++] = KEY_ENTER; return n; }
    if (c == '\b') { held[n++] = KEY_BKSPC; return n; }
    const char *p;
    static const int punct[] = { KEY_BACKQUOTE, KEY_MINUS, KEY_EQUALS, KEY_LBRACKET, KEY_RBRACKET,
        KEY_BACKSLASH, KEY_SEMICOLON, KEY_QUOTE, KEY_COMMA, KEY_PERIOD, KEY_SLASH };
    if ((p = strchr(shifted, c)) && c) { held[n++] = KEY_DIGIT(p - shifted); held[n++] = KEY_LSHIFT; return n; }
    if ((p = strchr(plain, c)) && c) { held[n++] = punct[p - plain]; return n; }
    if ((p = strchr(upper, c)) && c) { held[n++] = punct[p - upper]; held[n++] = KEY_LSHIFT; return n; }
    return 0;
}

static struct { long frame; uint32_t w; } *tscript; static int ntscript;

int main(int argc, char **argv) {
    uint64_t max_instr = 2000000000ULL; long max_frames = -1; const char *frame_sym = "gfx_update_screen";
    const char *svgdir = 0, *keyfile = 0; int profile = 0, quiet = 0, c;
    start_time = time(0);
    const char *loads[8]; int nloads = 0; const char *typefile = 0, *touchfile = 0; long hold = 2, every = 1;
    while ((c = getopt(argc, argv, "i:d:n:f:F:k:o:pqDU:L:S:c:t:T:P:e:")) != -1) switch (c) {
        case 'c': mhz = strtod(optarg, 0); break;
        case 't': touchfile = optarg; break;
        case 'T': typefile = optarg; break;
        case 'P': hold = strtol(optarg, 0, 0); break;
        case 'e': every = strtol(optarg, 0, 0); break;
        case 'i': rom_words = strtoul(optarg, 0, 0); break;
        case 'd': ram_words = strtoul(optarg, 0, 0); break;
        case 'n': max_instr = strtoull(optarg, 0, 0); break;
        case 'f': max_frames = strtol(optarg, 0, 0); break;
        case 'F': frame_sym = optarg; break;
        case 'k': keyfile = optarg; break;
        case 'o': svgdir = optarg; break;
        case 'p': profile = 1; break;
        case 'q': quiet = 1; break;
        case 'D': code_only = 1; break;
        case 'U': unified = 1; ram_words = strtoul(optarg, 0, 0); break;
        case 'L': if (nloads < 8) loads[nloads++] = optarg; break;
        case 'S': if (sscanf(optarg, "%dx%d", &scr_w, &scr_h) != 2 || scr_w * scr_h > 65536) die("bad -S");
                  screen = calloc((scr_w * scr_h + 3) & ~3, 1); break;
        default: return 2;
    }
    if (optind != argc - 1) die("usage: rvemu [options] program.elf");
    if (unified) rom_words = ram_words;
    ram = calloc(ram_words, 4); rom = unified ? ram : calloc(rom_words, 4); prof = calloc(rom_words, 8);
    load_elf(argv[optind]);
    for (int i = 0; i < nloads; i++) {
        char path[4096]; unsigned long at; const char *s = strrchr(loads[i], '@');
        if (!s || s - loads[i] >= (long)sizeof path) die("-L wants file@address");
        memcpy(path, loads[i], s - loads[i]); path[s - loads[i]] = 0; at = strtoul(s + 1, 0, 0);
        FILE *f = fopen(path, "rb"); if (!f) die("cannot open a file for -L");
        fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
        if ((at + len + 3) / 4 > ram_words) die("a file for -L does not fit in memory");
        if (fread((uint8_t *)ram + at, 1, len, f) != (size_t)len) die("short read"); fclose(f);
    }
    uint32_t frame_pc = sym_addr(frame_sym);
    script = malloc(sizeof *script * 100000);
    if (keyfile) {
        FILE *f = fopen(keyfile, "r"); if (!f) die("cannot open key script");
        while (nscript < 10000 && read_key_line(f, &script[nscript].frame, script[nscript].w, keyfile)) nscript++;
        if (!feof(f)) die("bad key script");
        fclose(f);
    }
    if (typefile) {
        FILE *f = fopen(typefile, "r"); if (!f) die("cannot open typing script");
        char line[4096];
        while (fgets(line, sizeof line, f)) {
            char *e; long fr = strtol(line, &e, 10);
            if (e == line || *e == '#') continue;
            if (*e == ' ') e++;
            for (char *q = e; *q && *q != '\n' && *q != '\r'; q++) {
                int ch = *q, held[2], k;
                if (ch == '\\' && q[1] == 'n') { ch = '\n'; q++; }
                if (!(k = char_keys(ch, held))) die("a character with no key in the typing script");
                if (nscript + 2 > 100000) die("typing script too long");
                script[nscript].frame = fr; key_words(held, k, script[nscript].w); nscript++;
                int none[1]; script[nscript].frame = fr + hold; key_words(none, 0, script[nscript].w); nscript++;
                fr += 2 * hold;
            }
        }
        fclose(f);
    }
    for (int i = 1; i < nscript; i++)   /* a stable merge by frame: each script is in order already */
        for (int j = i; j > 0 && script[j - 1].frame > script[j].frame; j--) {
            long fr = script[j].frame; uint32_t w4[4]; memcpy(w4, script[j].w, sizeof w4);
            script[j].frame = script[j - 1].frame; memcpy(script[j].w, script[j - 1].w, sizeof w4);
            script[j - 1].frame = fr; memcpy(script[j - 1].w, w4, sizeof w4);
        }
    if (touchfile) {
        FILE *f = fopen(touchfile, "r"); if (!f) die("cannot open touch script");
        char line[256]; tscript = malloc(sizeof *tscript * 10000); uint32_t last = 0;
        while (ntscript < 10000 && fgets(line, sizeof line, f)) {
            long fr; int tx, ty;
            if (line[0] == '#') continue;
            if (sscanf(line, "%ld %d %d", &fr, &tx, &ty) == 3) last = (uint32_t)tx & 0xFFFF | ((uint32_t)ty & 255) << 16;
            else if (sscanf(line, "%ld", &fr) == 1) { tscript[ntscript].frame = fr; tscript[ntscript++].w = last; continue; }
            else continue;
            tscript[ntscript].frame = fr; tscript[ntscript++].w = last | 0x80000000u;
        }
        fclose(f);
    }

    uint32_t x[32] = {0}, pc = 0;
    uint64_t frame_start = 0; long frame = 0; int si = 0, ti = 0;
    while (si < nscript && script[si].frame <= 0) { memcpy(keys, script[si].w, sizeof keys); si++; }
    while (ti < ntscript && tscript[ti].frame <= 0) touch = tscript[ti++].w;
    const char *why = "instruction limit";
    while (n < max_instr) {
        uint32_t w = rom[(pc >> 2) % rom_words], npc = pc + 4;
        if (profile) prof[(pc >> 2) % rom_words]++;
        if (pc == frame_pc) {
            if (!quiet || frame % 60 == 0)
                printf("frame %ld: %llu instructions, %d lines\n", frame, (unsigned long long)(n - frame_start), nlines);
            if (svgdir && nlines) write_svg(svgdir, frame);
            if (svgdir && screen && frame % every == 0) write_ppm(svgdir, frame);
            nlines = 0; frame_start = n; frame++;
            while (si < nscript && script[si].frame <= frame) { memcpy(keys, script[si].w, sizeof keys); si++; }
            while (ti < ntscript && tscript[ti].frame <= frame) touch = tscript[ti++].w;
            if (max_frames >= 0 && frame >= max_frames) { why = "frame limit"; break; }
        }
        uint32_t op = w & 0x7F, rd = w >> 7 & 31, f3 = w >> 12 & 7, rs1 = w >> 15 & 31, rs2 = w >> 20 & 31;
        uint32_t a = x[rs1], b = x[rs2], r = 0; int wr = 1;
        int32_t imm_i = (int32_t)w >> 20;
        int32_t imm_s = ((int32_t)w >> 25 << 5) | (w >> 7 & 31);
        int32_t imm_b = ((int32_t)w >> 31 << 12) | (w << 4 & 0x800) | (w >> 20 & 0x7E0) | (w >> 7 & 0x1E);
        int32_t imm_j = ((int32_t)w >> 31 << 20) | (w & 0xFF000) | (w >> 9 & 0x800) | (w >> 20 & 0x7FE);
        switch (op) {
        case 0x37: r = w & 0xFFFFF000; break;
        case 0x17: r = pc + (w & 0xFFFFF000); break;
        case 0x6F: r = npc; npc = pc + imm_j; break;
        case 0x67: r = npc; npc = (a + imm_i) & ~1u; break;
        case 0x63: {
            int t;
            switch (f3) {
            case 0: t = a == b; break; case 1: t = a != b; break;
            case 4: t = (int32_t)a < (int32_t)b; break; case 5: t = (int32_t)a >= (int32_t)b; break;
            case 6: t = a < b; break; case 7: t = a >= b; break; default: t = 0;
            }
            if (t) npc = pc + imm_b;
            wr = 0; break;
        }
        case 0x03: case 0x23: {
            uint32_t ad = a + (op == 0x03 ? imm_i : imm_s);
            int size = f3 & 3;
            if ((size == 1 && ad & 1) || (size == 2 && ad & 3)) { why = "misaligned load or store"; goto halt; }
            if (op == 0x03) {
                uint32_t q, *sw;
                if (ad >> 31) q = dev_read(ad);
                else if (is_screen(ad)) { if (!(sw = screen_word(ad))) { why = "a load beyond the screen"; goto halt; } q = *sw; }
                else q = ram[(ad >> 2) % ram_words];
                int sh = (ad & 3) * 8;
                switch (f3) {
                case 0: r = (int32_t)(int8_t)(q >> sh); break;
                case 1: r = (int32_t)(int16_t)(q >> sh); break;
                case 4: r = q >> sh & 0xFF; break;
                case 5: r = q >> sh & 0xFFFF; break;
                default: r = q;
                }
            } else {
                wr = 0;
                if (ad >> 31) { dev_write(ad, b); break; }
                uint32_t *m = &ram[(ad >> 2) % ram_words]; int sh = (ad & 3) * 8;
                if (is_screen(ad) && !(m = screen_word(ad))) { why = "a store beyond the screen"; goto halt; }
                if (unified && !is_screen(ad) && (ad >> 2) % ram_words < 0x10000) {
                    if (!protected_stores++) printf("ignored: a store to protected memory at %08X, pc %08X\n", ad, pc);
                    break;
                }
                if (size == 0) *m = (*m & ~(0xFFu << sh)) | (b & 0xFF) << sh;
                else if (size == 1) *m = (*m & ~(0xFFFFu << sh)) | (b & 0xFFFF) << sh;
                else *m = b;
            }
            break;
        }
        case 0x13: case 0x33: {
            if (op == 0x33 && w >> 25 & 1) {   /* Zmmul (additions/multiply.md): divides stop the CPU */
                int64_t sa_ = (int32_t)a, sb_ = (int32_t)b;
                switch (f3) {
                case 0: r = a * b; break;
                case 1: r = (uint32_t)((uint64_t)(sa_ * sb_) >> 32); break;
                case 2: r = (uint32_t)((uint64_t)(sa_ * (int64_t)(uint64_t)b) >> 32); break;
                case 3: r = (uint32_t)((uint64_t)a * b >> 32); break;
                default: why = "divide (not in Zmmul)"; goto halt;
                }
                break;
            }
            uint32_t v = op == 0x13 ? (uint32_t)imm_i : b, sa = v & 31;
            switch (f3) {
            case 0: r = op == 0x33 && w >> 30 & 1 ? a - v : a + v; break;
            case 1: r = a << sa; break;
            case 2: r = (int32_t)a < (int32_t)v; break;
            case 3: r = a < v; break;
            case 4: r = a ^ v; break;
            case 5: r = w >> 30 & 1 ? (uint32_t)((int32_t)a >> sa) : a >> sa; break;
            case 6: r = a | v; break;
            case 7: r = a & v; break;
            }
            break;
        }
        case 0x0F: wr = 0; break;   /* fence */
        case 0x73: why = "SYSTEM instruction"; goto halt;
        default: why = "unknown opcode, run as nothing"; wr = 0; break;
        }
        if (bad_device) { why = bad_device; goto halt; }
        if (npc & 2) { why = "jump to an address with bit 1 set"; goto halt; }
        if (wr && rd) x[rd] = r;
        pc = npc; n++;
    }
    goto done;
halt:
    printf("halted at %08X (%s): %s\n", pc, sym_at(pc), why);
    goto report;
done:
    printf("stopped at %08X (%s): %s\n", pc, sym_at(pc), why);
report:
    printf("%llu instructions, %ld frames\n", (unsigned long long)n, frame);
    if (protected_stores) printf("%llu stores to protected memory ignored\n", (unsigned long long)protected_stores);
    if (profile) {
        typedef struct { const char *name; uint64_t n; } fp_t;
        fp_t *t = calloc(nsyms + 1, sizeof *t); int nt = 0;
        for (uint32_t i = 0; i < rom_words; i++) if (prof[i]) {
            const char *s = sym_at(i << 2); int k;
            for (k = 0; k < nt && t[k].name != s; k++);
            if (k == nt) t[nt++].name = s;
            t[k].n += prof[i];
        }
        for (int i = 0; i < nt; i++) for (int j = i + 1; j < nt; j++) if (t[j].n > t[i].n) { fp_t s = t[i]; t[i] = t[j]; t[j] = s; }
        for (int i = 0; i < nt && i < 200; i++) printf("%12llu %5.1f%% %s\n", (unsigned long long)t[i].n, 100.0 * t[i].n / n, t[i].name);
        /* calls: each jal that links ra, counted by how often it ran, summed by caller and callee */
        typedef struct { const char *from, *to; uint64_t n; } cl_t;
        cl_t *c = calloc(1 << 16, sizeof *c); int nc = 0;
        for (uint32_t i = 0; i < rom_words; i++) {
            uint32_t w = rom[i];
            if (!prof[i] || (w & 0xFFF) != 0x0EF) continue;   /* jal ra, target */
            int32_t imm_j = ((int32_t)w >> 31 << 20) | (w & 0xFF000) | (w >> 9 & 0x800) | (w >> 20 & 0x7FE);
            const char *from = sym_at(i << 2), *to = sym_at((i << 2) + imm_j); int k;
            for (k = 0; k < nc && (c[k].from != from || c[k].to != to); k++);
            if (k == nc) { if (nc == (1 << 16)) continue; c[nc].from = from; c[nc].to = to; nc++; }
            c[k].n += prof[i];
        }
        for (int i = 0; i < nc; i++) for (int j = i + 1; j < nc; j++) if (c[j].n > c[i].n) { cl_t s = c[i]; c[i] = c[j]; c[j] = s; }
        printf("calls:\n");
        for (int i = 0; i < nc && i < 80; i++) printf("%12llu %s -> %s\n", (unsigned long long)c[i].n, c[i].from, c[i].to);
    }
    return 0;
}
