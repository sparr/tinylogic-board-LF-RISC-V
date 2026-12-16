/* The keyboard's bits (../../additions/keyboard.md): KEYS0 to KEYS3 at FFFFFFE0 to FFFFFFEC.
   KEY_BIT(word, bit) packs a key as word * 32 + bit. key_names lists every key by the name the
   emulator's and the harness's key scripts use. */
#pragma once

#define KEY_BIT(w, b) ((w) * 32 + (b))
#define KEY_WORD(k) ((k) >> 5)
#define KEY_MASK(k) (1u << ((k) & 31))

enum {
    /* KEYS0: A to Z are bits 0 to 25 */
    KEY_A = KEY_BIT(0, 0), KEY_SPACE = KEY_BIT(0, 26), KEY_ENTER = KEY_BIT(0, 27),
    /* KEYS1: 0 to 9 are bits 0 to 9 */
    KEY_0 = KEY_BIT(1, 0), KEY_BACKQUOTE = KEY_BIT(1, 10), KEY_MINUS, KEY_EQUALS, KEY_LBRACKET,
    KEY_RBRACKET, KEY_BACKSLASH, KEY_SEMICOLON, KEY_QUOTE, KEY_COMMA, KEY_PERIOD, KEY_SLASH,
    KEY_BKSPC, KEY_TAB,
    KEY_UP = KEY_BIT(1, 24), KEY_DOWN, KEY_LEFT, KEY_RIGHT,
    /* KEYS2: Fn is bit n */
    KEY_ESC = KEY_BIT(2, 0), KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8, KEY_F9,
    KEY_F10, KEY_F11, KEY_F12, KEY_PRTSC, KEY_SCRLK, KEY_PAUSE, KEY_INS, KEY_DEL,
    KEY_PGUP = KEY_BIT(2, 24), KEY_PGDN, KEY_HOME, KEY_END,
    /* KEYS3: keypad 0 to 9 are bits 0 to 9 */
    KEY_KP0 = KEY_BIT(3, 0), KEY_KPPERIOD = KEY_BIT(3, 10), KEY_KPENTER, KEY_KPSLASH, KEY_KPSTAR,
    KEY_KPMINUS, KEY_KPPLUS, KEY_NUMLK, KEY_CAPS, KEY_CMD, KEY_MENU,
    KEY_LALT = KEY_BIT(3, 21), KEY_LCTRL, KEY_LSHIFT,
    KEY_RALT = KEY_BIT(3, 25), KEY_RCTRL, KEY_RSHIFT,
    /* either side, in bits 29 to 31 of every word; KEYS0's here */
    KEY_ALT = KEY_BIT(0, 29), KEY_CTRL, KEY_SHIFT,
};
#define KEY_LETTER(c) (KEY_A + ((c) - 'A'))
#define KEY_DIGIT(d) (KEY_0 + (d))

#ifdef KEYMAP_NAMES
static const struct { const char *name; int key; } key_names[] = {
    {"A", KEY_LETTER('A')}, {"B", KEY_LETTER('B')}, {"C", KEY_LETTER('C')}, {"D", KEY_LETTER('D')},
    {"E", KEY_LETTER('E')}, {"F", KEY_LETTER('F')}, {"G", KEY_LETTER('G')}, {"H", KEY_LETTER('H')},
    {"I", KEY_LETTER('I')}, {"J", KEY_LETTER('J')}, {"K", KEY_LETTER('K')}, {"L", KEY_LETTER('L')},
    {"M", KEY_LETTER('M')}, {"N", KEY_LETTER('N')}, {"O", KEY_LETTER('O')}, {"P", KEY_LETTER('P')},
    {"Q", KEY_LETTER('Q')}, {"R", KEY_LETTER('R')}, {"S", KEY_LETTER('S')}, {"T", KEY_LETTER('T')},
    {"U", KEY_LETTER('U')}, {"V", KEY_LETTER('V')}, {"W", KEY_LETTER('W')}, {"X", KEY_LETTER('X')},
    {"Y", KEY_LETTER('Y')}, {"Z", KEY_LETTER('Z')},
    {"0", KEY_DIGIT(0)}, {"1", KEY_DIGIT(1)}, {"2", KEY_DIGIT(2)}, {"3", KEY_DIGIT(3)},
    {"4", KEY_DIGIT(4)}, {"5", KEY_DIGIT(5)}, {"6", KEY_DIGIT(6)}, {"7", KEY_DIGIT(7)},
    {"8", KEY_DIGIT(8)}, {"9", KEY_DIGIT(9)},
    {"SPACE", KEY_SPACE}, {"ENTER", KEY_ENTER}, {"`", KEY_BACKQUOTE}, {"-", KEY_MINUS},
    {"=", KEY_EQUALS}, {"[", KEY_LBRACKET}, {"]", KEY_RBRACKET}, {"\\", KEY_BACKSLASH},
    {";", KEY_SEMICOLON}, {"'", KEY_QUOTE}, {",", KEY_COMMA}, {".", KEY_PERIOD}, {"/", KEY_SLASH},
    {"BKSPC", KEY_BKSPC}, {"TAB", KEY_TAB},
    {"UP", KEY_UP}, {"DOWN", KEY_DOWN}, {"LEFT", KEY_LEFT}, {"RIGHT", KEY_RIGHT},
    {"ESC", KEY_ESC}, {"F1", KEY_F1}, {"F2", KEY_F2}, {"F3", KEY_F3}, {"F4", KEY_F4},
    {"F5", KEY_F5}, {"F6", KEY_F6}, {"F7", KEY_F7}, {"F8", KEY_F8}, {"F9", KEY_F9},
    {"F10", KEY_F10}, {"F11", KEY_F11}, {"F12", KEY_F12}, {"PRTSC", KEY_PRTSC},
    {"SCRLK", KEY_SCRLK}, {"PAUSE", KEY_PAUSE}, {"INS", KEY_INS}, {"DEL", KEY_DEL},
    {"PGUP", KEY_PGUP}, {"PGDN", KEY_PGDN}, {"HOME", KEY_HOME}, {"END", KEY_END},
    {"KP0", KEY_KP0}, {"KP1", KEY_KP0 + 1}, {"KP2", KEY_KP0 + 2}, {"KP3", KEY_KP0 + 3},
    {"KP4", KEY_KP0 + 4}, {"KP5", KEY_KP0 + 5}, {"KP6", KEY_KP0 + 6}, {"KP7", KEY_KP0 + 7},
    {"KP8", KEY_KP0 + 8}, {"KP9", KEY_KP0 + 9}, {"KP.", KEY_KPPERIOD}, {"KPENTER", KEY_KPENTER},
    {"KP/", KEY_KPSLASH}, {"KP*", KEY_KPSTAR}, {"KP-", KEY_KPMINUS}, {"KP+", KEY_KPPLUS},
    {"NUMLK", KEY_NUMLK}, {"CAPS", KEY_CAPS}, {"CMD", KEY_CMD}, {"MENU", KEY_MENU},
    {"LALT", KEY_LALT}, {"LCTRL", KEY_LCTRL}, {"LSHIFT", KEY_LSHIFT},
    {"RALT", KEY_RALT}, {"RCTRL", KEY_RCTRL}, {"RSHIFT", KEY_RSHIFT},
};

/* The four words for a set of held keys, with ALT, CTRL, and SHIFT (bits 29 to 31 of every word)
   set from either side, as the chip's OR gates do. A script may also name ALT, CTRL, or SHIFT. */
static void key_words(const int *held, int n, uint32_t w[4]) {
    w[0] = w[1] = w[2] = w[3] = 0;
    for (int i = 0; i < n; i++) w[KEY_WORD(held[i])] |= KEY_MASK(held[i]);
    uint32_t mods = (w[3] >> 21 | w[3] >> 25 | w[0] >> 29) & 7;   /* ALT, CTRL, SHIFT, by side or either */
    for (int i = 0; i < 4; i++) w[i] = (w[i] & 0x1FFFFFFF) | mods << 29;
}

/* A key script line, "<frame> [key name ...]": from that frame on, those keys are held and no
   others. Gives the frame and fills w; returns 0 at the end of the file or on a bad name. */
static int read_key_line(FILE *f, long *frame, uint32_t w[4], const char *path) {
    char line[512];
    while (fgets(line, sizeof line, f)) {
        char *tok = strtok(line, " \t\r\n");
        if (!tok || tok[0] == '#') continue;
        *frame = strtol(tok, 0, 10);
        int held[64], n = 0;
        while ((tok = strtok(0, " \t\r\n")) && tok[0] != '#') {
            int k = -1;
            for (unsigned i = 0; i < sizeof key_names / sizeof key_names[0]; i++)
                if (!strcmp(key_names[i].name, tok)) k = key_names[i].key;
            if (k < 0) { fprintf(stderr, "%s: no key called %s\n", path, tok); return 0; }
            if (n < 64) held[n++] = k;
        }
        key_words(held, n, w);
        return 1;
    }
    return 0;
}
#endif
