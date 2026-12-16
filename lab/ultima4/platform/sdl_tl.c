/* The part of SDL 1.2 that xu4 0.9 uses, on the guide's CPU (SDL.h). */
#include <stdlib.h>
#include <string.h>
#include "SDL.h"
#include "tl.h"

#define TRANSPARENT 255

__attribute__((noinline)) void tl_frame(void) { __asm__ volatile(""); }

static Uint32 inited;
int SDL_Init(Uint32 flags) { inited |= flags; return 0; }
int SDL_InitSubSystem(Uint32 flags) { inited |= flags; return 0; }
void SDL_QuitSubSystem(Uint32 flags) { inited &= ~flags; }
Uint32 SDL_WasInit(Uint32 flags) { return inited & flags; }
void SDL_Quit(void) { inited = 0; }
char *SDL_GetError(void) { return "not on this CPU"; }

void SDL_WM_SetCaption(const char *title, const char *icon) { (void)title; (void)icon; }
void SDL_WM_SetIcon(SDL_Surface *icon, Uint8 *mask) { (void)icon; (void)mask; }
SDL_Surface *SDL_LoadBMP(const char *file) { (void)file; return NULL; }
int SDL_ShowCursor(int toggle) { (void)toggle; return 0; }
SDL_Cursor *SDL_GetCursor(void) { return NULL; }
void SDL_SetCursor(SDL_Cursor *cursor) { (void)cursor; }
SDL_Cursor *SDL_CreateCursor(Uint8 *data, Uint8 *mask, int w, int h, int hot_x, int hot_y)
{ (void)data; (void)mask; (void)w; (void)h; (void)hot_x; (void)hot_y; return NULL; }

/* The screen's palette: 0 to 15 the EGA colors (as conf/egaPalette.xml), 16 to 231 a 6x6x6
   cube, 232 to 254 grays, and 255 (black) the transparent marker */
static SDL_Color palette[256];
static const Uint8 ega[16][3] = {
    {0, 0, 0}, {0, 0, 162}, {0, 162, 0}, {0, 162, 162}, {162, 0, 0}, {162, 0, 162}, {170, 85, 0},
    {168, 168, 168}, {82, 82, 82}, {80, 80, 255}, {80, 255, 80}, {80, 255, 255}, {255, 80, 80},
    {255, 80, 255}, {255, 255, 80}, {255, 255, 255}
};
static void make_palette(void) {
    for (int i = 0; i < 16; i++) { palette[i].r = ega[i][0]; palette[i].g = ega[i][1]; palette[i].b = ega[i][2]; }
    for (int i = 0; i < 216; i++) {
        palette[16 + i].r = (Uint8)(i / 36 * 51);
        palette[16 + i].g = (Uint8)(i / 6 % 6 * 51);
        palette[16 + i].b = (Uint8)(i % 6 * 51);
    }
    for (int i = 0; i < 23; i++) palette[232 + i].r = palette[232 + i].g = palette[232 + i].b = (Uint8)(10 + i * 10);
}

static int dist(const SDL_Color *c, int r, int g, int b) {
    int dr = c->r - r, dg = c->g - g, db = c->b - b;
    return dr * dr + dg * dg + db * db;
}
/* nearest in the screen's palette: an exact EGA color, else the cube or a gray */
static Uint8 screen_index(int r, int g, int b) {
    for (int i = 0; i < 16; i++)
        if (palette[i].r == r && palette[i].g == g && palette[i].b == b) return (Uint8)i;
    int best = 16 + (r + 25) / 51 * 36 + (g + 25) / 51 * 6 + (b + 25) / 51;
    if (r == g && g == b) {
        int gi = (r - 5) / 10;
        if (gi >= 0 && gi < 23 && dist(&palette[232 + gi], r, g, b) < dist(&palette[best], r, g, b)) best = 232 + gi;
    }
    return (Uint8)best;
}
static Uint8 nearest(const SDL_Palette *p, int r, int g, int b) {
    int best = 0, bd = 1 << 30;
    for (int i = 0; i < p->ncolors && bd; i++) {
        int d = dist(&p->colors[i], r, g, b);
        if (d < bd) { bd = d; best = i; }
    }
    return (Uint8)best;
}

static SDL_Surface *new_surface(int w, int h, int rgb, void *pixels) {
    SDL_Surface *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->w = w; s->h = h; s->pitch = (Uint16)w; s->rgb = rgb;
    s->pixels = pixels ? pixels : calloc(1, (size_t)w * h);
    if (!s->pixels) { free(s); return NULL; }
    s->format = &s->fmt;
    s->fmt.palette = &s->pal;
    s->fmt.BitsPerPixel = 8; s->fmt.BytesPerPixel = 1;
    s->fmt.alpha = 255;
    s->pal.ncolors = 256;
    s->pal.colors = s->colors;
    memcpy(s->colors, palette, sizeof palette);
    return s;
}

static SDL_Surface *video;
SDL_Surface *SDL_SetVideoMode(int width, int height, int bpp, Uint32 flags) {
    (void)bpp; (void)flags;
    if (width != 320 || height != 200) return NULL;
    if (!video) {
        make_palette();
        /* the video surface is the pixel screen, whose palette is the surfaces' fixed one */
        video = new_surface(320, 200, 0, TL_SCREEN);
        for (int i = 0; i < 256; i++) tl_set_colour(i, (Uint32)palette[i].r << 16 | palette[i].g << 8 | palette[i].b);
        memset(TL_SCREEN, 0, 320 * 200);
    }
    return video;
}
SDL_Surface *SDL_GetVideoSurface(void) { return video; }

SDL_Surface *SDL_CreateRGBSurface(Uint32 flags, int width, int height, int depth,
                                  Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask) {
    (void)Rmask; (void)Gmask; (void)Bmask; (void)Amask;
    if (!palette[15].r) make_palette();
    SDL_Surface *s = new_surface(width, height, depth > 8, NULL);
    if (s) s->flags = flags & SDL_HWSURFACE;
    return s;
}
void SDL_FreeSurface(SDL_Surface *s) {
    if (!s || s == video) return;
    free(s->pixels);
    free(s);
}

int SDL_SetColors(SDL_Surface *s, SDL_Color *colors, int first, int n) {
    if (s->rgb || s == video) return 0;
    for (int i = 0; i < n && first + i < 256; i++) s->colors[first + i] = colors[i];
    s->xlat_ok = 0;
    return 1;
}
int SDL_SetColorKey(SDL_Surface *s, Uint32 flag, Uint32 key) {
    s->flags = (s->flags & ~SDL_SRCCOLORKEY) | (flag & SDL_SRCCOLORKEY);
    s->fmt.colorkey = key;
    return 0;
}
int SDL_SetAlpha(SDL_Surface *s, Uint32 flag, Uint8 alpha) {
    s->flags = (s->flags & ~SDL_SRCALPHA) | (flag & SDL_SRCALPHA);
    s->fmt.alpha = alpha;
    return 0;
}

static const SDL_Surface *of_format(const SDL_PixelFormat *f) {
    return (const SDL_Surface *)((const char *)f - offsetof(SDL_Surface, fmt));
}
Uint32 SDL_MapRGBA(const SDL_PixelFormat *f, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    const SDL_Surface *s = of_format(f);
    if (s->rgb) return a < 128 ? TRANSPARENT : screen_index(r, g, b);
    if (s == video) return screen_index(r, g, b);
    return nearest(f->palette, r, g, b);
}
Uint32 SDL_MapRGB(const SDL_PixelFormat *f, Uint8 r, Uint8 g, Uint8 b) { return SDL_MapRGBA(f, r, g, b, 255); }
void SDL_GetRGBA(Uint32 pixel, const SDL_PixelFormat *f, Uint8 *r, Uint8 *g, Uint8 *b, Uint8 *a) {
    const SDL_Surface *s = of_format(f);
    const SDL_Color *c = &f->palette->colors[pixel & 255];
    *r = c->r; *g = c->g; *b = c->b;
    *a = s->rgb && (pixel & 255) == TRANSPARENT ? 0 : 255;
}
void SDL_GetRGB(Uint32 pixel, const SDL_PixelFormat *f, Uint8 *r, Uint8 *g, Uint8 *b) {
    Uint8 a;
    SDL_GetRGBA(pixel, f, r, g, b, &a);
}

int SDL_FillRect(SDL_Surface *d, SDL_Rect *rect, Uint32 color) {
    int x0 = 0, y0 = 0, x1 = d->w, y1 = d->h;
    if (rect) {
        x0 = rect->x; y0 = rect->y; x1 = x0 + rect->w; y1 = y0 + rect->h;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > d->w) x1 = d->w;
        if (y1 > d->h) y1 = d->h;
    }
    for (int y = y0; y < y1; y++) memset((Uint8 *)d->pixels + y * d->pitch + x0, (int)(color & 255), x1 > x0 ? x1 - x0 : 0);
    return 0;
}

/* src's dots as indexes into dst's palette */
static const Uint8 *translation(SDL_Surface *src, const SDL_Surface *dst) {
    if (!src->xlat_ok) {
        src->xlat_identity = memcmp(src->colors, dst->colors, sizeof src->colors) == 0;
        for (int i = 0; i < 256; i++)
            src->xlat[i] = src->xlat_identity ? (Uint8)i : nearest(&dst->pal, src->colors[i].r, src->colors[i].g, src->colors[i].b);
        src->xlat_ok = 1;
    }
    return src->xlat_identity ? NULL : src->xlat;
}

int SDL_BlitSurface(SDL_Surface *src, SDL_Rect *sr, SDL_Surface *dst, SDL_Rect *dr) {
    int sx = 0, sy = 0, w = src->w, h = src->h, dx = 0, dy = 0;
    if (sr) { sx = sr->x; sy = sr->y; w = sr->w; h = sr->h; }
    if (dr) { dx = dr->x; dy = dr->y; }
    /* clip to the source, then to the destination */
    if (sx < 0) { w += sx; dx -= sx; sx = 0; }
    if (sy < 0) { h += sy; dy -= sy; sy = 0; }
    if (sx + w > src->w) w = src->w - sx;
    if (sy + h > src->h) h = src->h - sy;
    if (dx < 0) { w += dx; sx -= dx; dx = 0; }
    if (dy < 0) { h += dy; sy -= dy; dy = 0; }
    if (dx + w > dst->w) w = dst->w - dx;
    if (dy + h > dst->h) h = dst->h - dy;
    if (dr) { dr->x = (Sint16)dx; dr->y = (Sint16)dy; dr->w = (Uint16)(w > 0 ? w : 0); dr->h = (Uint16)(h > 0 ? h : 0); }
    if (w <= 0 || h <= 0) return 0;

    /* rgb surfaces and the screen share a palette; indexed ones are translated */
    const Uint8 *x = src->rgb ? NULL : translation(src, dst);
    int key = -1;
    if (src->flags & SDL_SRCCOLORKEY) key = (int)(src->fmt.colorkey & 255);
    else if (src->rgb && (src->flags & SDL_SRCALPHA)) key = TRANSPARENT;

    /* rows in the order that keeps an overlapping copy right */
    int step = 1, y = 0;
    if (src == dst && dy > sy) { step = -1; y = h - 1; }
    for (int n = 0; n < h; n++, y += step) {
        const Uint8 *s = (const Uint8 *)src->pixels + (sy + y) * src->pitch + sx;
        Uint8 *d = (Uint8 *)dst->pixels + (dy + y) * dst->pitch + dx;
        if (key < 0 && !x) { memmove(d, s, w); continue; }
        if (src == dst && dx > sx) {
            for (int i = w - 1; i >= 0; i--) if (s[i] != key) d[i] = x ? x[s[i]] : s[i];
        } else {
            for (int i = 0; i < w; i++) if (s[i] != key) d[i] = x ? x[s[i]] : s[i];
        }
    }
    return 0;
}

/* The video surface is the screen, so there is nothing to copy: a frame ends */
void SDL_UpdateRect(SDL_Surface *screen, Sint32 x, Sint32 y, Uint32 w, Uint32 h) {
    (void)screen; (void)x; (void)y; (void)w; (void)h;
    tl_frame();
}

void SDL_Delay(Uint32 ms) {
    Uint32 start = tl_ms();
    while (tl_ms() - start < ms) {}
}
Uint32 SDL_GetTicks(void) { return tl_ms(); }
