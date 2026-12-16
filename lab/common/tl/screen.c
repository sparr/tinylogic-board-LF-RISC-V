/* The copy of a picture in memory to the pixel screen (tl.h). */
#include <string.h>
#include "tl.h"

void tl_show8(const uint8_t *src, int w, int h, int stride, int x, int y) {
    uint8_t *row = TL_SCREEN + y * TL_SCREEN_W + x;
    if (((x | w | stride) & 3) == 0 && ((uintptr_t)src & 3) == 0) {
        /* four dots a word, eight words a step */
        for (; h > 0; h--, src += stride, row += TL_SCREEN_W) {
            const uint32_t *s = (const uint32_t *)src;
            uint32_t *d = (uint32_t *)row;
            int n = w >> 2, i = 0;
            for (; i + 8 <= n; i += 8) {
                uint32_t a = s[i], b = s[i + 1], c = s[i + 2], e = s[i + 3];
                uint32_t f = s[i + 4], g = s[i + 5], k = s[i + 6], l = s[i + 7];
                d[i] = a; d[i + 1] = b; d[i + 2] = c; d[i + 3] = e;
                d[i + 4] = f; d[i + 5] = g; d[i + 6] = k; d[i + 7] = l;
            }
            for (; i < n; i++) d[i] = s[i];
        }
        return;
    }
    for (; h > 0; h--, src += stride, row += TL_SCREEN_W) memcpy(row, src, (size_t)w);
}
