/* ff1-recomp's front end for the guide's CPU with one Big Memory (../PLAN.md), in place of
   main.c, input.c, and audio.c: the ROM from the image's archive, the picture on the 320x200 pixel
   screen, the NES buttons from keys, game frames timed by the clock, and no sound. */
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "overworld_map.h"
#include "game.h"
#include "input.h"
#include "ppu.h"
#include "audio.h"
#include "romdata.h"
#include "rom.h"
#include "palette_data.h"

#include "tl.h"
#include "keys.h"

Config g_config;
void Config_Apply(Config* cfg) {
    cfg->window_w = NES_SCREEN_W * cfg->scale;
    cfg->window_h = NES_SCREEN_H * cfg->scale;
}

static GameContext g_ctx;

/* Frames: the emulator's frame marker (-F tl_frame), at each picture shown */
__attribute__((noinline)) void tl_frame(void) { __asm__ volatile(""); }

/* Sound: none (audio.h) */
int Audio_Init(void) { return 0; }
void Audio_Frame(void) {}
void Audio_Shutdown(void) {}

/* The first of the NES picture's 240 rows shown on the screen's 200: 0 to 40, 20 at first */
#define PAN_MAX (PPU_HEIGHT - TL_SCREEN_H)
static int g_pan = PAN_MAX / 2;

/* Input (input.h): arrows; Z, Space, or Ctrl for A; X, Backspace, or Alt for B; Shift or Tab for
   Select; Enter for Start. Page Up and Page Down pan the picture up and down 2 rows a frame,
   Home centres it. */
static uint8_t g_prev_held;
void Input_Init(void) { g_prev_held = 0; }
void Input_Poll(InputState* out) {
    tl_keys_poll();
    uint8_t b = 0;
    if (tl_key_held(KEY_RIGHT)) b |= BTN_RIGHT;
    if (tl_key_held(KEY_LEFT)) b |= BTN_LEFT;
    if (tl_key_held(KEY_DOWN)) b |= BTN_DOWN;
    if (tl_key_held(KEY_UP)) b |= BTN_UP;
    if (tl_key_held(KEY_LETTER('Z')) || tl_key_held(KEY_SPACE) || tl_key_held(KEY_CTRL)) b |= BTN_A;
    if (tl_key_held(KEY_LETTER('X')) || tl_key_held(KEY_BKSPC) || tl_key_held(KEY_ALT)) b |= BTN_B;
    if (tl_key_held(KEY_SHIFT) || tl_key_held(KEY_TAB)) b |= BTN_SELECT;
    if (tl_key_held(KEY_ENTER) || tl_key_held(KEY_KPENTER)) b |= BTN_START;
    if (tl_key_held(KEY_PGUP) && (g_pan -= 2) < 0) g_pan = 0;
    if (tl_key_held(KEY_PGDN) && (g_pan += 2) > PAN_MAX) g_pan = PAN_MAX;
    if (tl_key_held(KEY_HOME)) g_pan = PAN_MAX / 2;
    uint8_t changed = (uint8_t)(b ^ g_prev_held);
    out->held = b;
    out->pressed = (uint8_t)(changed & b);
    out->released = (uint8_t)(changed & ~b);
    g_prev_held = b;
}

/* The picture: 200 of the NES picture's 240 rows, from row g_pan, in the middle of the 320x200
   pixel screen. Its dots are palette RAM entries 0 to 31, and 32 to 63 for the same entries in
   grey (the monochrome columns of FF1's effects). The screen's palette follows palette RAM and the
   color emphasis as Ppu_ToRGBA does; only entries that change are stored. */
#define OUT_X ((TL_SCREEN_W - PPU_WIDTH) / 2)
static uint32_t emphasize(uint32_t v, int channel_bit) {
    uint8_t e = g_ppu.emphasis & 7;
    if (e == 0 || (e != 7 && (e & channel_bit))) return v;
    return v * 3 / 4;
}
static void present(void) {
    static uint8_t row[PPU_WIDTH] __attribute__((aligned(4)));
    static uint32_t shown[64];
    static int borders;
    if (!borders) { memset(shown, 0xFF, sizeof shown); borders = 1; }
    for (int i = 0; i < 64; i++) {
        uint8_t color = g_ppu.palette[i & 31] & 0x3F;
        if (i >= 32) color &= 0x30;
        const uint8_t* c = nes_master_palette[color];
        uint32_t rgb = emphasize(c[0], 1) << 16 | emphasize(c[1], 2) << 8 | emphasize(c[2], 4);
        if (rgb != shown[i]) { tl_set_colour(i, rgb); shown[i] = rgb; }
    }
    for (int oy = 0; oy < TL_SCREEN_H; oy++) {
        int y = oy + g_pan;
        int bg_on = y >= g_ppu.bg_top && y < g_ppu.bg_top + g_ppu.bg_rows;
        int sy = y + g_ppu.shake_y;
        int x0 = g_ppu.mono_x0[y], x1 = g_ppu.mono_x1[y];
        const uint8_t* src = row;
        if (!bg_on || sy < 0 || sy >= PPU_HEIGHT) memset(row, 0, PPU_WIDTH);
        else if (g_ppu.shake_x == 0 && x1 <= x0) src = g_ppu.pixels[sy];
        else
            for (int x = 0; x < PPU_WIDTH; x++) {
                int sx = x + g_ppu.shake_x;
                uint8_t index = sx >= 0 && sx < PPU_WIDTH ? g_ppu.pixels[sy][sx] : 0;
                row[x] = (uint8_t)(x >= x0 && x < x1 ? index + 32 : index);
            }
        tl_show8(src, PPU_WIDTH, 1, PPU_WIDTH, OUT_X, oy);
    }
    tl_frame();
}

/* Game logic in whole NES frames (60.0988 a second) from the clock, at most TL_MAX_FRAMES
   between pictures (main.c allows 4): a picture takes several NES frames' time here, and the
   logic is cheap, so the game keeps its speed and shows fewer pictures. Built with
   TL_EVERY_FRAME, one logic frame a picture. */
#define TL_MAX_FRAMES 20
static void run_loop(void) {
    InputState input = { 0, 0, 0 };
    uint32_t prev = tl_ms();
    uint64_t accum_ns = 0;
    for (;;) {
#ifdef TL_EVERY_FRAME
        Input_Poll(&input);
        Game_Update(&g_ctx, &input);
#else
        uint32_t now = tl_ms();
        accum_ns += (uint64_t)(uint32_t)(now - prev) * 1000000u;
        prev = now;
        if (accum_ns > NES_FRAME_NS * TL_MAX_FRAMES) accum_ns = NES_FRAME_NS * TL_MAX_FRAMES;
        if (accum_ns < NES_FRAME_NS) continue;
        while (accum_ns >= NES_FRAME_NS) {
            accum_ns -= NES_FRAME_NS;
            Input_Poll(&input);
            Game_Update(&g_ctx, &input);
        }
#endif
        Game_Draw(&g_ctx);
        present();
    }
}

int main(void) {
    printf("FINAL FANTASY\n"
           "Arrows: move\n"
           "Z, Space, or Ctrl: A (confirm)\n"
           "X, Backspace, or Alt: B (cancel)\n"
           "Enter: Start (menu)\n"
           "Shift or Tab: Select\n"
           "Page Up, Page Down: pan the picture\n"
           "Home: centre it\n");
    g_config.scale = 1;
    g_config.fullscreen = 0;
    Config_Apply(&g_config);
    static const char* const roms[] = { "FinalFantasy.nes", NULL };
    RomStatus st = RomData_Find(NULL, roms);
    if (st != ROM_OK) {
        printf("This game needs a ROM of Final Fantasy (USA) for the NES, as FinalFantasy.nes.\n%s\n", Rom_StatusText(st));
        return 1;
    }
    if (OWMap_Init() != 0) {
        printf("OWMap_Init failed\n");
        return 1;
    }
    Game_SetSavePath("ff1.sav");
    Input_Init();
    memset(TL_SCREEN, 0, TL_SCREEN_W * TL_SCREEN_H);
#ifdef TL_NEW
    Game_Init(&g_ctx);   /* skip the title, with ff1-recomp's debug party */
#else
    Game_PowerOn(&g_ctx);
#endif
    run_loop();
    return 0;
}
