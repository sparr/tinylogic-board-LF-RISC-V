/* The keyboard of key parts for the ports (keys.h). */
#include "keys.h"
#include "tl.h"

static uint32_t now[4], before[4];
static int queue[32], qhead, qtail;

static int bit(const uint32_t *w, int key) { return (w[KEY_WORD(key)] & KEY_MASK(key)) != 0; }

void tl_keys_poll(void) {
    for (int i = 0; i < 4; i++) { before[i] = now[i]; now[i] = TL_KEYS(i); }
    int shift = bit(now, KEY_SHIFT);
    for (int w = 0; w < 4; w++) {
        uint32_t fresh = now[w] & ~before[w] & 0x1FFFFFFF;   /* not the either-side bits */
        while (fresh) {
            int b = __builtin_ctz(fresh); fresh &= fresh - 1;
            int key = KEY_BIT(w, b), c = tl_key_char(key, shift);
            int next = (qtail + 1) & 31;
            if (next != qhead) { queue[qtail] = c ? c : key + TL_KEYCODE; qtail = next; }
        }
    }
}
int tl_key_held(int key) { return bit(now, key); }
int tl_key_pressed(int key) { return bit(now, key) && !bit(before, key); }
int tl_key_released(int key) { return !bit(now, key) && bit(before, key); }

int tl_key_char(int key, int shift) {
    static const char digits[] = "0123456789", sdigits[] = ")!@#$%^&*(";
    static const char punct[] = "`-=[]\\;',./", spunct[] = "~_+{}|:\"<>?";
    if (key >= KEY_A && key < KEY_A + 26) return (shift ? 'A' : 'a') + (key - KEY_A);
    if (key >= KEY_0 && key < KEY_0 + 10) return (shift ? sdigits : digits)[key - KEY_0];
    if (key >= KEY_BACKQUOTE && key <= KEY_SLASH) return (shift ? spunct : punct)[key - KEY_BACKQUOTE];
    if (key >= KEY_KP0 && key < KEY_KP0 + 10) return '0' + (key - KEY_KP0);
    switch (key) {
    case KEY_SPACE: return ' ';
    case KEY_ENTER: case KEY_KPENTER: return '\n';
    case KEY_BKSPC: return '\b';
    case KEY_TAB: return '\t';
    case KEY_KPPERIOD: return '.';
    case KEY_KPSLASH: return '/';
    case KEY_KPSTAR: return '*';
    case KEY_KPMINUS: return '-';
    case KEY_KPPLUS: return '+';
    }
    return 0;
}

int tl_getkey(void) {
    if (qhead == qtail) tl_keys_poll();
    if (qhead == qtail) return -1;
    int k = queue[qhead]; qhead = (qhead + 1) & 31;
    return k;
}
