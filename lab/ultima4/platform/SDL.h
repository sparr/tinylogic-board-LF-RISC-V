/* The part of SDL 1.2 that xu4 0.9's screen_sdl.c, image_sdl.c, and u4_sdl.c use, on the guide's
   CPU (../sdl_tl.c). Every surface is 8 bits a dot. The video surface is the 320x200 memory screen
   with one fixed palette: the 16 EGA colors, a 6x6x6 color cube, and grays. A surface asked for
   with more bits holds indexes into that palette, with 255 for a transparent dot. Events, timers,
   and the mouse cursor are not here: ../event_tl.c replaces event_sdl.c. */
#pragma once
#define _SDL_video_h   /* image.h types its surface by this */
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t Uint8; typedef int8_t Sint8;
typedef uint16_t Uint16; typedef int16_t Sint16;
typedef uint32_t Uint32; typedef int32_t Sint32;

#define SDL_LIL_ENDIAN 1234
#define SDL_BIG_ENDIAN 4321
#define SDL_BYTEORDER SDL_LIL_ENDIAN

#define SDL_INIT_TIMER 0x01
#define SDL_INIT_AUDIO 0x10
#define SDL_INIT_VIDEO 0x20
#define SDL_INIT_EVERYTHING 0xFFFF

#define SDL_SWSURFACE 0x00000000
#define SDL_HWSURFACE 0x00000001
#define SDL_ANYFORMAT 0x10000000
#define SDL_FULLSCREEN 0x80000000
#define SDL_SRCCOLORKEY 0x00001000
#define SDL_SRCALPHA 0x00010000
#define SDL_ALPHA_OPAQUE 255
#define SDL_ALPHA_TRANSPARENT 0
#define SDL_ENABLE 1
#define SDL_DISABLE 0
#define SDL_QUERY -1

typedef struct { Sint16 x, y; Uint16 w, h; } SDL_Rect;
typedef struct { Uint8 r, g, b, unused; } SDL_Color;
typedef struct { int ncolors; SDL_Color *colors; } SDL_Palette;
typedef struct {
    SDL_Palette *palette;
    Uint8 BitsPerPixel, BytesPerPixel;
    Uint32 Rmask, Gmask, Bmask, Amask;
    Uint32 colorkey;
    Uint8 alpha;
} SDL_PixelFormat;
typedef struct SDL_Surface {
    Uint32 flags;
    SDL_PixelFormat *format;
    int w, h;
    Uint16 pitch;
    void *pixels;
    /* the shim's own */
    int rgb;                       /* asked for with more than 8 bits */
    SDL_PixelFormat fmt;
    SDL_Palette pal;
    SDL_Color colors[256];
    Uint8 xlat[256];               /* its indexes in the screen's palette, when xlat_ok */
    int xlat_ok, xlat_identity;
} SDL_Surface;
typedef struct SDL_Cursor SDL_Cursor;

int SDL_Init(Uint32 flags);
int SDL_InitSubSystem(Uint32 flags);
void SDL_QuitSubSystem(Uint32 flags);
Uint32 SDL_WasInit(Uint32 flags);
void SDL_Quit(void);
char *SDL_GetError(void);

void SDL_WM_SetCaption(const char *title, const char *icon);
void SDL_WM_SetIcon(SDL_Surface *icon, Uint8 *mask);
SDL_Surface *SDL_LoadBMP(const char *file);
SDL_Surface *SDL_SetVideoMode(int width, int height, int bpp, Uint32 flags);
SDL_Surface *SDL_GetVideoSurface(void);
int SDL_ShowCursor(int toggle);
SDL_Cursor *SDL_GetCursor(void);
void SDL_SetCursor(SDL_Cursor *cursor);
SDL_Cursor *SDL_CreateCursor(Uint8 *data, Uint8 *mask, int w, int h, int hot_x, int hot_y);

SDL_Surface *SDL_CreateRGBSurface(Uint32 flags, int width, int height, int depth,
                                  Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask);
void SDL_FreeSurface(SDL_Surface *surface);
int SDL_SetColors(SDL_Surface *surface, SDL_Color *colors, int firstcolor, int ncolor);
int SDL_SetColorKey(SDL_Surface *surface, Uint32 flag, Uint32 key);
int SDL_SetAlpha(SDL_Surface *surface, Uint32 flag, Uint8 alpha);
Uint32 SDL_MapRGB(const SDL_PixelFormat *format, Uint8 r, Uint8 g, Uint8 b);
Uint32 SDL_MapRGBA(const SDL_PixelFormat *format, Uint8 r, Uint8 g, Uint8 b, Uint8 a);
void SDL_GetRGB(Uint32 pixel, const SDL_PixelFormat *format, Uint8 *r, Uint8 *g, Uint8 *b);
void SDL_GetRGBA(Uint32 pixel, const SDL_PixelFormat *format, Uint8 *r, Uint8 *g, Uint8 *b, Uint8 *a);
int SDL_FillRect(SDL_Surface *dst, SDL_Rect *dstrect, Uint32 color);
int SDL_BlitSurface(SDL_Surface *src, SDL_Rect *srcrect, SDL_Surface *dst, SDL_Rect *dstrect);
void SDL_UpdateRect(SDL_Surface *screen, Sint32 x, Sint32 y, Uint32 w, Uint32 h);
void SDL_Delay(Uint32 ms);
Uint32 SDL_GetTicks(void);

/* Frames: the emulator's frame marker (-F tl_frame), at each SDL_UpdateRect */
void tl_frame(void);

#ifdef __cplusplus
}
#endif
