/* dfrotz (Frotz's dumb front end) on the guide's CPU: the arguments it starts with, and the
   keyboard as stdin. The text screen is stdout (../../common/README.md). */
#include <stdio.h>
#include "tl.h"
#include "keys.h"

#ifndef TL_STORY
#define TL_STORY "zork1.z3"
#endif
#ifndef TL_COLUMNS
#define TL_COLUMNS "40"
#endif

/* -m: no MORE prompts; -p: plain ASCII; -w: the text screen's width; the story file from the archive */
/* the controls, on the text screen at start-up */
__attribute__((constructor)) static void tl_usage(void) {
    printf("Type commands and press Enter.\n"
           "Backspace corrects.\n"
           "Try: LOOK, INVENTORY, NORTH (N),\n"
           "TAKE LAMP, SAVE, RESTORE, QUIT.\n");
}

const char *const tl_args[] = { "dfrotz", "-m", "-p", "-w", TL_COLUMNS, TL_STORY, 0 };

/* Frames: the emulator's frame marker (-F tl_frame), once each keyboard poll while waiting */
__attribute__((noinline)) void tl_frame(void) { __asm__ volatile(""); }

/* A line typed on the keyboard, echoed to the text screen as it is typed. Backspace drops the
   last character from the line; the text screen cannot erase it, so nothing is printed. */
static char line[256];
static int llen, lpos;

int tl_stdin_getc(void) {
    if (lpos < llen) return (unsigned char)line[lpos++];
    llen = lpos = 0;
    fflush(stdout);
    for (;;) {
        int k = tl_getkey();
        if (k < 0) { tl_frame(); continue; }
        if (k >= TL_KEYCODE) continue;
        if (k == '\b') { if (llen) llen--; continue; }
        if (k == '\t') k = ' ';
        if (k != '\n' && llen == (int)sizeof line - 1) continue;
        line[llen++] = (char)k;
        putchar(k);
        if (k == '\n') break;
    }
    fflush(stdout);
    return (unsigned char)line[lpos++];
}
