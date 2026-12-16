/* xu4 0.9's event loop for the guide's CPU (../PLAN.md), in place of event_sdl.c: keys from the
   keyboard of key parts, with repeat; touch on xu4's mouse areas; and
   the game's timer from the clock. */
#include <stdio.h>
#include <stdlib.h>
#include "u4.h"
#include "context.h"
#include "error.h"
#include "event.h"
#include "screen.h"
#include "settings.h"

#include "tl.h"
#include "keys.h"

extern int eventTimerGranularity;

static uint32_t last_tick;
static int repeat_delay = 500, repeat_interval = 30;

/* the controls, on the text screen at start-up */
__attribute__((constructor)) static void tl_usage(void) {
    printf("ULTIMA IV\n"
           "Arrows: move   Space: pass\n"
           "Letters are commands, as on the PC:\n"
           "A attack  B board  C cast  D descend\n"
           "E enter  F fire  G get  H hole up\n"
           "I ignite  J jimmy  K klimb  L locate\n"
           "M mix  N new order  O open  P peer\n"
           "Q save  R ready  S search  T talk\n"
           "U use  V volume  W wear  X exit\n"
           "Y yell  Z stats\n"
           "Touch: move that way, or pick an item\n"
           "Delete: Esc\n");
}

void eventHandlerInit() { last_tick = tl_ms(); }
void eventHandlerDelete() {}
void eventHandlerSleep(int msec) {
    uint32_t start = tl_ms();
    while ((int)(tl_ms() - start) < msec) {}
}

int eventKeyboardSetKeyRepeat(int delay, int interval) {
    repeat_delay = delay;
    repeat_interval = interval;
    return 0;
}

/* a timer tick is due */
int eventHandlerTimerQueueEmpty() { return (int)(tl_ms() - last_tick) < eventTimerGranularity; }

static MouseArea *eventMouseAreaForPoint(int x, int y) {
    MouseArea *areas = eventHandlerGetMouseAreaSet();
    if (!areas) return NULL;
    for (int i = 0; areas[i].npoints != 0; i++)
        if (screenPointInMouseArea(x, y, &(areas[i]))) return &(areas[i]);
    return NULL;
}

/* xu4's code for a key: characters, U4_* for arrows and the like, Alt and a letter as U4_ALT */
static int u4key(int key) {
    int shift = tl_key_held(KEY_SHIFT) || tl_key_held(KEY_CAPS);
    if (key >= KEY_A && key < KEY_A + 26 && tl_key_held(KEY_ALT)) return 'a' + key - KEY_A + U4_ALT;
    switch (key) {
    case KEY_UP: return U4_UP;
    case KEY_DOWN: return U4_DOWN;
    case KEY_LEFT: return U4_LEFT;
    case KEY_RIGHT: return U4_RIGHT;
    case KEY_BKSPC: return U4_BACKSPACE;
    case KEY_DEL: return U4_ESC;   /* Esc never reaches the board */
    case KEY_ENTER: case KEY_KPENTER: return U4_ENTER;
    case KEY_ESC: return U4_ESC;
    case KEY_TAB: return U4_TAB;
    }
    if (key >= KEY_F1 && key <= KEY_F12) return U4_FKEY + key - KEY_F1;
    if (key >= KEY_KP0 && key < KEY_KP0 + 10) return '0' + key - KEY_KP0;
    return tl_key_char(key, shift);
}

static void handle_key(int key, void (*updateScreen)(void)) {
    int processed = 0;
    if (!key || eventHandlerIsKeyIgnored(key)) return;
    processed = eventHandlerUniversalKeyHandler(key);
    if (!processed)
        processed = (*eventHandlerGetKeyHandler())(key, eventHandlerGetKeyHandlerData());
    if (processed) {
        if (updateScreen) (*updateScreen)();
        screenRedrawScreen();
    }
}

void eventHandlerMain(void (*updateScreen)(void)) {
    static int held = -1;          /* the key repeating, and when it next repeats */
    static uint32_t next_repeat;
    static int touching;

    eventHandlerSetExitFlag(0);
    if (updateScreen) (*updateScreen)();
    screenRedrawScreen();

    while (!eventHandlerGetExitFlag()) {
        uint32_t now = tl_ms();
        tl_keys_poll();

        /* the newest key pressed repeats while held */
        for (int k = 0; k < 128; k++) {
            if (!tl_key_pressed(k) || k == KEY_SHIFT || k == KEY_LSHIFT || k == KEY_RSHIFT || k == KEY_CTRL ||
                k == KEY_LCTRL || k == KEY_RCTRL || k == KEY_ALT || k == KEY_LALT || k == KEY_RALT || k == KEY_CAPS)
                continue;
            held = k;
            next_repeat = now + repeat_delay;
            handle_key(u4key(k), updateScreen);
            if (eventHandlerGetExitFlag()) return;
        }
        if (held >= 0) {
            if (!tl_key_held(held)) held = -1;
            else if (repeat_delay && (int)(now - next_repeat) >= 0) {
                next_repeat = now + repeat_interval;
                handle_key(u4key(held), updateScreen);
                if (eventHandlerGetExitFlag()) return;
            }
        }

        /* touch: a press on a mouse area gives its command */
        uint32_t t = TL_TOUCH;
        int down = (int)(t >> 31);
        if (down && !touching && settings->mouseOptions.enabled) {
            int x = (int)(t & 0xFFFF), y = (int)(t >> 16 & 0xFF);
            MouseArea *area = eventMouseAreaForPoint(x, y);
            /* the right button's command (on the map, a move that way), or with Ctrl the left's */
            int cmd = area ? area->command[tl_key_held(KEY_CTRL) ? 0 : 2] : 0;
            if (area && !cmd) cmd = area->command[0];
            if (cmd) {
                (*eventHandlerGetKeyHandler())(cmd, eventHandlerGetKeyHandlerData());
                if (updateScreen) (*updateScreen)();
                screenRedrawScreen();
            }
        }
        touching = down;

        /* timer ticks: as many as are due, as SDL's timer queues them, but no more than 4 behind */
        if ((int)(tl_ms() - last_tick) > 4 * eventTimerGranularity)
            last_tick = tl_ms() - 4 * eventTimerGranularity;
        while ((int)(tl_ms() - last_tick) >= eventTimerGranularity && !eventHandlerGetExitFlag()) {
            last_tick += eventTimerGranularity;
            eventHandlerCallTimerCallbacks();
        }
    }
}
