/* Doom8088's system layer for the guide's CPU (../PLAN.md), in place of i_main.c, i_system.c,
   and i_audio.c: keys from the keyboard of key parts, time from the clock, messages to the text
   screen, and no sound. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "doomdef.h"
#include "doomtype.h"
#include "d_event.h"
#include "d_main.h"
#include "i_sound.h"
#include "i_system.h"
#include "w_wad.h"
#include "z_zone.h"

#include "tl.h"
#include "../../elite/platform/keymap.h"

void I_InitGraphicsHardwareSpecificCode(void);
void I_ShutdownGraphics(void);

volatile int32_t tl_frames;

void I_SetScreenMode(uint16_t mode) { (void)mode; }
void I_InitGraphics(void) { I_InitGraphicsHardwareSpecificCode(); }

/* Time: 35 tics a second from the clock, so the game keeps its speed and runs as many tics as
   have passed (up to four) between frames. Built with TL_FRAME_TICS, one tic each frame instead:
   d_main.c then runs one tic a frame (singletics), whatever the time, as -timedemo always does. */
#if defined TL_FRAME_TICS
void I_InitTimer(void) {}
int32_t I_GetTime(void) { return tl_frames; }
#else
static uint32_t ms_last, tics_ms;   /* the clock at the last call, and ms since the last whole second */
static int32_t tics;
static boolean started;
void I_InitTimer(void) { ms_last = tl_ms(); started = true; }
int32_t I_GetTime(void)
{
    /* counted in steps from the clock's value at the start, so it may start anywhere and wrap */
    if (!started) I_InitTimer();
    uint32_t now = tl_ms();
    tics_ms += now - ms_last;
    ms_last = now;
    while (tics_ms >= 1000) { tics_ms -= 1000; tics += TICRATE; }
    return tics + (int32_t)(tics_ms * TICRATE / 1000);
}
#endif

/* Keys. Doom8088's own bindings, with DEL for its Esc (the menu), since Esc never reaches the
   board, and either Shift to run. Letters go to the game as themselves, for cheats and menus. */
static const struct { int key, doomkey; } bindings[] = {
    {KEY_DEL, KEYD_START}, {KEY_BKSPC, KEYD_START},
    {KEY_ENTER, KEYD_A}, {KEY_KPENTER, KEYD_A}, {KEY_SPACE, KEYD_A},
    {KEY_SHIFT, KEYD_SPEED},
    {KEY_UP, KEYD_UP}, {KEY_DOWN, KEYD_DOWN}, {KEY_LEFT, KEYD_LEFT}, {KEY_RIGHT, KEYD_RIGHT},
    {KEY_TAB, KEYD_SELECT}, {KEY_CTRL, KEYD_B}, {KEY_ALT, KEYD_STRAFE},
    {KEY_COMMA, KEYD_L}, {KEY_PERIOD, KEYD_R},
    {KEY_MINUS, KEYD_MINUS}, {KEY_KPMINUS, KEYD_MINUS}, {KEY_EQUALS, KEYD_PLUS}, {KEY_KPPLUS, KEYD_PLUS},
    {KEY_LBRACKET, KEYD_BRACKET_LEFT}, {KEY_RBRACKET, KEYD_BRACKET_RIGHT},
};
static uint32_t lastkeys[4];

static void post(int doomkey, int down)
{
    event_t ev;
    ev.type = down ? ev_keydown : ev_keyup;
    ev.data1 = doomkey;
    D_PostEvent(&ev);
}

void I_InitKeyboard(void) {}

void I_StartTic(void)
{
    uint32_t now[4];
    for (int w = 0; w < 4; w++) now[w] = TL_KEYS(w);
    for (unsigned i = 0; i < sizeof bindings / sizeof *bindings; i++) {
        int k = bindings[i].key; uint32_t m = KEY_MASK(k);
        if ((now[KEY_WORD(k)] ^ lastkeys[KEY_WORD(k)]) & m) post(bindings[i].doomkey, now[KEY_WORD(k)] & m);
    }
    uint32_t letters = (now[0] ^ lastkeys[0]) & 0x3FFFFFF;
    for (int b = 0; letters; b++, letters >>= 1)
        if (letters & 1) post('a' + b, now[0] >> b & 1);
    for (int w = 0; w < 4; w++) lastkeys[w] = now[w];
}

/* Leaving: stop the CPU */
void I_Quit(void)
{
    I_ShutdownGraphics();
    printf("\n");
    exit(0);
}

void I_Error(const char *error, ...)
{
    va_list ap;
    va_start(ap, error);
    vprintf(error, ap);
    va_end(ap);
    printf("\n");
    exit(1);
}

/* Sound: none */
void I_InitSound(void) {}
void I_InitSound2(void) {}
void I_ShutdownSound(void) {}
int16_t I_StartSound(sfxenum_t id, int16_t channel, int16_t vol, int16_t sep)
{
    (void)id; (void)vol; (void)sep;
    return channel;
}
void I_SetMusicVolume(int16_t volume) { (void)volume; }
void I_PlaySong(musicenum_t handle, boolean looping) { (void)handle; (void)looping; }
void I_StopSong(musicenum_t handle) { (void)handle; }

/* The command line, chosen when building (build.sh's DOOM_ARGS) */
#ifndef DOOM_ARGS
#define DOOM_ARGS
#endif
int main(void)
{
    printf("DOOM\n"
           "Arrows: move and turn\n"
           "Ctrl: fire\n"
           "Enter or Space: use, open doors\n"
           "Shift: run\n"
           "Alt + arrows, or , and .: strafe\n"
           "[ and ]: change weapon\n"
           "Tab: map, - and = zoom it\n"
           "Delete or Backspace: menu\n"
           "Menus: arrows, Enter\n");
    static const char *const argv[] = { "doom8088", DOOM_ARGS 0 };
    D_DoomMain(sizeof argv / sizeof *argv - 1, argv);
    return 0;
}
