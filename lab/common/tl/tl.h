/* The devices of the guide's CPU with one Big Memory, as the ports use them (../README.md). */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* The pixel screen, as video memory: 320x200 dots, 8 bits a dot, dots in order y * 320 + x, 4 to
   a word, at address bit 30 with bit 31 clear. A dot's byte is a colour number, shown through the
   screen's palette (TL_PALETTE). */
#define TL_SCREEN ((uint8_t *)0x40000000)
#define TL_SCREEN_W 320
#define TL_SCREEN_H 200

/* Loads. The real-time clock, local time, a second at a time: the second in bits 0 to 5, the
   minute in 6 to 11, the hour in 12 to 16, the day of the month (from 1) in 17 to 21, the month
   (from 1) in 22 to 25, and the year mod 64 in 26 to 31. */
#define TL_RTC (*(volatile uint32_t *)0xFFFFFFD0)
/* milliseconds, counting up from any value and wrapping at 2^32 */
#define TL_CLOCK (*(volatile uint32_t *)0xFFFFFFD4)
/* touch on the pixel screen: x in bits 0 to 15, y in bits 16 to 23, bit 31 while pressed */
#define TL_TOUCH (*(volatile uint32_t *)0xFFFFFFD8)
/* the keyboard of key parts (../../additions/keyboard.md): four words, one bit a key */
#define TL_KEYS(n) (*(volatile uint32_t *)(0xFFFFFFE0 + 4 * (n)))
/* the dial (load) and NUMBER_SCREEN (store) */
#define TL_NUMBER (*(volatile uint32_t *)0xFFFFFFF0)

/* Stores. The vector screen: the beam moves to, or draws a line to, x in bits 0 to 15 and y in
   bits 16 to 31. */
#define TL_VECTOR_MOVE (*(volatile uint32_t *)0xFFFFFFD0)
#define TL_VECTOR_DRAW (*(volatile uint32_t *)0xFFFFFFD4)
/* the pixel screen's palette: colour number in bits 24 to 31, 0xRRGGBB in bits 0 to 23 */
#define TL_PALETTE (*(volatile uint32_t *)0xFFFFFFD8)
/* the text screen: one character a store */
#define TL_TEXT (*(volatile uint32_t *)0xFFFFFFF4)

static inline uint32_t tl_ms(void) { return TL_CLOCK; }
static inline void tl_set_colour(int i, uint32_t rgb) { TL_PALETTE = (uint32_t)i << 24 | (rgb & 0xFFFFFF); }

/* Copy w by h dots, rows stride bytes apart, to the screen with the top left at (x, y). Nothing is
   clipped: the rectangle has to be on the screen. */
void tl_show8(const uint8_t *src, int w, int h, int stride, int x, int y);

#ifdef __cplusplus
}
#endif
