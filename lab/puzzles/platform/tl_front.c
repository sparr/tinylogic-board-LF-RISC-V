/* A front end for Simon Tatham's Portable Puzzle Collection on the guide's CPU: every puzzle in one
   program, drawn on the 320x200 pixel screen and played by touch and keys (../PLAN.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "puzzles.h"
#include "tl.h"
#include "keys.h"
#include "font.h"

#define W 320
#define H 200
#define PH 176              /* the puzzle's area: rows 0 to PH - 1 */
#define SY PH               /* the status line */
#define BY (PH + 12)        /* the buttons */
#define SCREEN TL_SCREEN
#define FRAME_MS 20

/* palette entries past the puzzle's colours */
enum { C_UIBG = 250, C_UIFG, C_BUTTON, C_EDGE, C_HILITE };

struct frontend {
    midend *me;
    const game *g;
    int ox, oy, pw, ph;               /* the puzzle's place on the screen */
    int cx0, cy0, cx1, cy1;           /* the clip rectangle, on the screen, end exclusive */
    bool timer;
    uint32_t timer_ms;
    char status[128];
};
static frontend fe;

/* Frames: the emulator's frame marker (-F tl_frame), once each pass of the main loop */
__attribute__((noinline)) void tl_frame(void) { __asm__ volatile(""); }

/* ---- pixels ---- */

static void span(int x0, int x1, int y, int c) {   /* x0 to x1 inclusive */
    if (y < fe.cy0 || y >= fe.cy1) return;
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (x0 < fe.cx0) x0 = fe.cx0;
    if (x1 >= fe.cx1) x1 = fe.cx1 - 1;
    if (x0 <= x1) memset(SCREEN + y * W + x0, c, x1 - x0 + 1);
}
static inline void dot(int x, int y, int c) {
    if (x >= fe.cx0 && x < fe.cx1 && y >= fe.cy0 && y < fe.cy1) SCREEN[y * W + x] = c;
}
static void clip_all(void) { fe.cx0 = 0; fe.cy0 = 0; fe.cx1 = W; fe.cy1 = H; }
static void clip_puzzle(void) {
    fe.cx0 = fe.ox; fe.cy0 = fe.oy; fe.cx1 = fe.ox + fe.pw; fe.cy1 = fe.oy + fe.ph;
}
static void fill(int x, int y, int w, int h, int c) { for (int i = 0; i < h; i++) span(x, x + w - 1, y + i, c); }

/* ---- text ---- */

static int font_pick(int px) {
    int s = 0;
    while (s + 1 < FONT_NSIZES && font_sizes[s + 1].px <= px) s++;
    return s;
}
static int text_width(int s, const char *t) {
    int w = 0;
    for (; *t; t++) {
        int c = (unsigned char)*t;
        if (c < FONT_FIRST || c > FONT_LAST) c = '?';
        w += font_glyphs[font_sizes[s].glyph + c - FONT_FIRST].adv;
    }
    return w;
}
/* text with its baseline at y */
static void text_at(int s, int x, int y, int colour, const char *t) {
    int top = y - font_sizes[s].ascent, h = font_sizes[s].height;
    for (; *t; t++) {
        int c = (unsigned char)*t;
        if (c < FONT_FIRST || c > FONT_LAST) c = '?';
        int gi = font_sizes[s].glyph + c - FONT_FIRST;
        int gw = font_glyphs[gi].w, stride = (gw + 7) >> 3, gx = x + font_glyphs[gi].left;
        const unsigned char *b = font_bits + font_glyphs[gi].off;
        for (int r = 0; r < h; r++, b += stride)
            for (int i = 0; i < gw; i++)
                if (b[i >> 3] & (0x80 >> (i & 7))) dot(gx + i, top + r, colour);
        x += font_glyphs[gi].adv;
    }
}
static void text_aligned(int x, int y, int px, int align, int colour, const char *t) {
    int s = font_pick(px);
    if (align & ALIGN_HCENTRE) x -= text_width(s, t) / 2;
    else if (align & ALIGN_HRIGHT) x -= text_width(s, t);
    if (align & ALIGN_VCENTRE) y += font_sizes[s].cap / 2;
    text_at(s, x, y, colour, t);
}

/* ---- the drawing API, in the puzzle's coordinates ---- */

static void tl_draw_text(drawing *dr, int x, int y, int fonttype, int fontsize, int align,
                         int colour, const char *text) {
    text_aligned(x + fe.ox, y + fe.oy, fontsize, align, colour, text);
}
static void tl_draw_rect(drawing *dr, int x, int y, int w, int h, int colour) {
    fill(x + fe.ox, y + fe.oy, w, h, colour);
}
static void line(int x0, int y0, int x1, int y1, int c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        dot(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
static void tl_draw_line(drawing *dr, int x1, int y1, int x2, int y2, int colour) {
    line(x1 + fe.ox, y1 + fe.oy, x2 + fe.ox, y2 + fe.oy, colour);
}
static void tl_draw_circle(drawing *dr, int cx, int cy, int r, int fillc, int outc) {
    cx += fe.ox; cy += fe.oy;
    /* the dots within r + 1/2 of the centre: dx^2 + dy^2 <= r^2 + r */
    int lim = r * r + r;
    for (int dy = -r; dy <= r; dy++) {
        int dx = 0;
        while ((dx + 1) * (dx + 1) + dy * dy <= lim) dx++;
        if (fillc >= 0) span(cx - dx, cx + dx, cy + dy, fillc);
        if (outc >= 0) {
            /* the edge: the dots of this row not inside the next row in or out */
            int ady = abs(dy), inner = -1;
            if (ady < r) {
                int n = ady + 1; inner = 0;
                while ((inner + 1) * (inner + 1) + n * n <= lim) inner++;
            }
            int from = inner < dx ? inner + 1 : dx;
            if (ady == r) from = 0;
            span(cx - dx, cx - from, cy + dy, outc);
            span(cx + from, cx + dx, cy + dy, outc);
        }
    }
}
static void tl_draw_update(drawing *dr, int x, int y, int w, int h) {}
static void tl_clip(drawing *dr, int x, int y, int w, int h) {
    clip_puzzle();
    x += fe.ox; y += fe.oy;
    if (x > fe.cx0) fe.cx0 = x;
    if (y > fe.cy0) fe.cy0 = y;
    if (x + w < fe.cx1) fe.cx1 = x + w;
    if (y + h < fe.cy1) fe.cy1 = y + h;
}
static void tl_unclip(drawing *dr) { clip_puzzle(); }
static void tl_start_draw(drawing *dr) { clip_puzzle(); }
static void tl_end_draw(drawing *dr) {}

static void draw_status(void) {
    clip_all();
    fill(0, SY, W, 12, C_UIBG);
    const char *t = fe.status;
    char solved[64];
    if (!*t && fe.me && midend_status(fe.me) > 0) { snprintf(solved, sizeof solved, "%s: solved", fe.g->name); t = solved; }
    else if (!*t && fe.g) t = fe.g->name;
    text_at(font_pick(9), 3, SY + 9, C_UIFG, t);
    clip_puzzle();
}
static void tl_status_bar(drawing *dr, const char *text) {
    snprintf(fe.status, sizeof fe.status, "%s", text);
    draw_status();
}

struct blitter { int w, h, x, y; unsigned char *pix; };
static blitter *tl_blitter_new(drawing *dr, int w, int h) {
    blitter *b = snew(blitter);
    b->w = w; b->h = h; b->pix = snewn(w * h, unsigned char);
    return b;
}
static void tl_blitter_free(drawing *dr, blitter *b) { sfree(b->pix); sfree(b); }
static void tl_blitter_save(drawing *dr, blitter *b, int x, int y) {
    b->x = x; b->y = y;
    for (int r = 0; r < b->h; r++)
        for (int i = 0; i < b->w; i++) {
            int sx = x + fe.ox + i, sy = y + fe.oy + r;
            b->pix[r * b->w + i] = sx >= 0 && sx < W && sy >= 0 && sy < H ? SCREEN[sy * W + sx] : 0;
        }
}
static void tl_blitter_load(drawing *dr, blitter *b, int x, int y) {
    for (int r = 0; r < b->h; r++)
        for (int i = 0; i < b->w; i++) dot(x + fe.ox + i, y + fe.oy + r, b->pix[r * b->w + i]);
}
/* the first choice that has only the font's characters */
static char *tl_text_fallback(drawing *dr, const char *const *strings, int n) {
    for (int i = 0; i < n; i++) {
        const char *s = strings[i];
        while (*s && (unsigned char)*s >= FONT_FIRST && (unsigned char)*s <= FONT_LAST) s++;
        if (!*s) return dupstr(strings[i]);
    }
    return dupstr(strings[n - 1]);
}

static const drawing_api tl_drawing = {
    1,
    tl_draw_text, tl_draw_rect, tl_draw_line, draw_polygon_fallback, tl_draw_circle,
    tl_draw_update, tl_clip, tl_unclip, tl_start_draw, tl_end_draw, tl_status_bar,
    tl_blitter_new, tl_blitter_free, tl_blitter_save, tl_blitter_load,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,   /* printing */
    tl_text_fallback, NULL,
};

/* ---- what the puzzles ask of a front end ---- */

void frontend_default_colour(frontend *f, float *out) { out[0] = out[1] = out[2] = 0.85F; }
void get_random_seed(void **seed, int *size) {
    static uint32_t count;
    uint32_t *s = snewn(2, uint32_t);
    s[0] = tl_ms(); s[1] = ++count;
    *seed = s; *size = 2 * sizeof(uint32_t);
}
void activate_timer(frontend *f) { if (!fe.timer) fe.timer_ms = tl_ms(); fe.timer = true; }
void deactivate_timer(frontend *f) { fe.timer = false; }
void fatal(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt); printf("fatal: "); vprintf(fmt, ap); va_end(ap);
    printf("\n");
    exit(1);
}
void document_add_puzzle(document *doc, const game *game, game_params *par,
                         game_ui *ui, game_state *st, game_state *st2) {}

/* ---- buttons ---- */

enum { B_MENU, B_NEW, B_RESTART, B_UNDO, B_REDO, B_SOLVE, B_SIZE, NBUTTONS };
static const char *const button_names[NBUTTONS] = { "Menu", "New", "Restart", "Undo", "Redo", "Solve", "Size" };

static void draw_buttons(int pressed) {
    clip_all();
    fill(0, BY, W, H - BY, C_UIBG);
    int bw = W / NBUTTONS;
    for (int i = 0; i < NBUTTONS; i++) {
        int x = i * bw;
        fill(x + 1, BY + 1, bw - 2, H - BY - 2, i == pressed ? C_HILITE : C_BUTTON);
        text_aligned(x + bw / 2, BY + 6, 9, ALIGN_HCENTRE | ALIGN_VCENTRE, C_EDGE, button_names[i]);
    }
    clip_puzzle();
}

/* ---- the game ---- */

static game_params *presets[64];
static int npresets, preset;

static void collect_presets(struct preset_menu *m) {
    for (int i = 0; m && i < m->n_entries; i++) {
        if (m->entries[i].params) { if (npresets < 64) presets[npresets++] = m->entries[i].params; }
        else collect_presets(m->entries[i].submenu);
    }
}

static void say(const char *t) { snprintf(fe.status, sizeof fe.status, "%s", t); draw_status(); }

/* Lay out the puzzle at the largest size that fits, and draw it all. */
static void layout(void) {
    int w = W, h = PH;
    midend_size(fe.me, &w, &h, true, 1.0);
    fe.pw = w; fe.ph = h; fe.ox = (W - w) / 2; fe.oy = (PH - h) / 2;
    clip_all();
    fill(0, 0, W, PH, 0);
    fe.status[0] = 0;
    draw_status();
    draw_buttons(-1);
    midend_force_redraw(fe.me);
}
static void new_game(void) {
    say("Generating...");
    tl_frame();
    uint32_t t = tl_ms();
    midend_new_game(fe.me);
    printf("%s: new game in %u ms\n", fe.g->name, (unsigned)(tl_ms() - t));
    layout();
}
static void start(const game *g) {
    if (fe.me) midend_free(fe.me);
    memset(&fe, 0, sizeof fe);
    fe.g = g;
    fe.me = midend_new(&fe, g, &tl_drawing, &fe);
    int n;
    float *rgb = midend_colours(fe.me, &n);
    for (int i = 0; i < n && i < C_UIBG; i++)
        tl_set_colour(i, (uint32_t)(rgb[3 * i] * 255.0F + 0.5F) << 16 | (uint32_t)(rgb[3 * i + 1] * 255.0F + 0.5F) << 8 |
                             (uint32_t)(rgb[3 * i + 2] * 255.0F + 0.5F));
    sfree(rgb);
    npresets = 0; preset = -1;
    collect_presets(midend_get_presets(fe.me, NULL));
    new_game();
}

/* ---- the menu ---- */

#define MCOLS 3
#define MROWS 14
#define MTOP 14
#define MROW 13
static int menu_sel;

static void draw_menu(void) {
    clip_all();
    fill(0, 0, W, H, C_UIBG);
    text_aligned(W / 2, 6, 10, ALIGN_HCENTRE | ALIGN_VCENTRE, C_UIFG, "Simon Tatham's Puzzles");
    int cw = W / MCOLS;
    for (int i = 0; i < gamecount; i++) {
        int x = i / MROWS * cw, y = MTOP + i % MROWS * MROW;
        if (i == menu_sel) fill(x + 1, y, cw - 2, MROW - 1, C_HILITE);
        text_at(font_pick(10), x + 4, y + 10, i == menu_sel ? C_EDGE : C_UIFG, gamelist[i]->name);
    }
}
/* the game chosen, or -1 */
static int menu_event(int key, int tx, int ty) {
    int old = menu_sel;
    if (key == TL_KEYCODE + KEY_UP && menu_sel > 0) menu_sel--;
    else if (key == TL_KEYCODE + KEY_DOWN && menu_sel + 1 < gamecount) menu_sel++;
    else if (key == TL_KEYCODE + KEY_LEFT && menu_sel >= MROWS) menu_sel -= MROWS;
    else if (key == TL_KEYCODE + KEY_RIGHT && menu_sel + MROWS < gamecount) menu_sel += MROWS;
    else if (key == '\n' || key == ' ') return menu_sel;
    else if (tx >= 0 && ty >= MTOP) {
        int i = tx / (W / MCOLS) * MROWS + (ty - MTOP) / MROW;
        if ((ty - MTOP) / MROW < MROWS && i < gamecount) return menu_sel = i;
    }
    if (menu_sel != old) draw_menu();
    return -1;
}

/* ---- input ---- */

static int puzzle_key(int k) {
    int mods = (tl_key_held(KEY_SHIFT) ? MOD_SHFT : 0) | (tl_key_held(KEY_CTRL) ? MOD_CTRL : 0);
    if (k < TL_KEYCODE) {
        if (k == '\n') return CURSOR_SELECT;
        if (k == ' ') return CURSOR_SELECT2;
        if (k == '\t') return -1;
        if (tl_key_held(KEY_CTRL) && k >= 'a' && k <= 'z') return k - 'a' + 1;
        return k;
    }
    switch (k - TL_KEYCODE) {
    case KEY_UP: return CURSOR_UP | mods;
    case KEY_DOWN: return CURSOR_DOWN | mods;
    case KEY_LEFT: return CURSOR_LEFT | mods;
    case KEY_RIGHT: return CURSOR_RIGHT | mods;
    case KEY_DEL: return 127;
    }
    return -1;
}

static void button(int b) {
    switch (b) {
    case B_NEW: new_game(); break;
    case B_RESTART: midend_restart_game(fe.me); break;
    case B_UNDO: midend_process_key(fe.me, 0, 0, UI_UNDO); break;
    case B_REDO: midend_process_key(fe.me, 0, 0, UI_REDO); break;
    case B_SOLVE: {
        const char *err = midend_solve(fe.me);
        if (err) say(err);
        break;
    }
    case B_SIZE:
        if (npresets) {
            preset = (preset + 1) % npresets;
            midend_set_params(fe.me, presets[preset]);
            new_game();
        }
        break;
    }
}

int main(void) {
    enum { MENU, PLAY } mode = MENU;
    printf("SIMON TATHAM'S PUZZLES\n"
           "Menu: touch a game, or arrows and Enter\n"
           "Touch: left click\n"
           "Ctrl + touch: right click\n"
           "Shift + touch: middle click\n"
           "Arrows: cursor; Enter, Space: select\n"
           "U: undo, R: redo, N: new game\n"
           "Delete: back to the menu\n"
           "Buttons along the bottom, by touch\n");
    int down = 0, lastx = 0, lasty = 0, mbutton = LEFT_BUTTON, held_button = -1;
    for (int i = 0; i < C_UIBG; i++) tl_set_colour(i, 0);
    tl_set_colour(C_UIBG, 0x202020); tl_set_colour(C_UIFG, 0xFFFFFF); tl_set_colour(C_BUTTON, 0xB0B0B0);
    tl_set_colour(C_EDGE, 0x000000); tl_set_colour(C_HILITE, 0xFFD040);
    draw_menu();
    uint32_t next = tl_ms();
    for (;;) {
        tl_frame();
        while ((int32_t)(tl_ms() - next) < 0) {}
        next += FRAME_MS;
        if ((int32_t)(tl_ms() - next) > 0) next = tl_ms();

        /* touch */
        uint32_t t = TL_TOUCH;
        int tx = t & 0xFFFF, ty = t >> 16 & 0xFF, pressed = t >> 31;
        if (mode == MENU) {
            int k, chosen = -1;
            while ((k = tl_getkey()) >= 0 && chosen < 0) chosen = menu_event(k, -1, -1);
            if (pressed && !down) chosen = menu_event(-1, tx, ty);
            down = pressed;
            if (chosen >= 0) { mode = PLAY; start(gamelist[chosen]); }
            continue;
        }
        if (pressed && !down) {
            if (ty >= BY) {
                held_button = tx / (W / NBUTTONS);
                draw_buttons(held_button);
            } else {
                held_button = -1;
                mbutton = tl_key_held(KEY_CTRL) ? RIGHT_BUTTON : tl_key_held(KEY_SHIFT) ? MIDDLE_BUTTON : LEFT_BUTTON;
                midend_process_key(fe.me, tx - fe.ox, ty - fe.oy, mbutton);
            }
            lastx = tx; lasty = ty;
        } else if (pressed && down && held_button < 0 && (tx != lastx || ty != lasty)) {
            midend_process_key(fe.me, tx - fe.ox, ty - fe.oy, mbutton + (LEFT_DRAG - LEFT_BUTTON));
            lastx = tx; lasty = ty;
        } else if (!pressed && down) {
            if (held_button >= 0) {
                draw_buttons(-1);
                if (held_button == B_MENU) { mode = MENU; down = 0; draw_menu(); continue; }
                button(held_button);
            } else midend_process_key(fe.me, lastx - fe.ox, lasty - fe.oy, mbutton + (LEFT_RELEASE - LEFT_BUTTON));
            held_button = -1;
        }
        down = pressed;

        /* keys */
        int k;
        while ((k = tl_getkey()) >= 0) {
            if (k == TL_KEYCODE + KEY_ESC || k == TL_KEYCODE + KEY_DEL) { mode = MENU; draw_menu(); break; }
            int b = puzzle_key(k);
            if (b < 0) continue;
            if (midend_process_key(fe.me, 0, 0, b) == PKR_QUIT) { mode = MENU; draw_menu(); break; }
        }
        if (mode != PLAY) continue;

        /* the puzzle's timer: animations, flashes, and clocks */
        if (fe.timer) {
            uint32_t now = tl_ms();
            if (now != fe.timer_ms) { midend_timer(fe.me, (now - fe.timer_ms) / 1000.0F); fe.timer_ms = now; }
        }
        if (!midend_wants_statusbar(fe.me)) {
            static int was;
            int s = midend_status(fe.me);
            if (s != was) { was = s; draw_status(); }
        }
    }
}
