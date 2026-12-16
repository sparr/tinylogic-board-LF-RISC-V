/* malloc for the ports: one heap from the end of the file archive to the bottom of the stack
   (link.ld). Blocks carry their size in a word before and after them, so a freed block joins its
   free neighbours, and free blocks are kept in lists by size, each searched first fit.

   A block: [size | 1 if used] [payload ...] [size]. Sizes are multiples of 8 and count both
   size words; payloads are 8-byte aligned. A free block keeps the next and previous free blocks of
   its list in its first two payload words. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define NBINS 26
typedef struct free_s { struct free_s *next, *prev; } free_t;
static free_t *bins[NBINS];
static uint8_t *heap_lo, *heap_hi;

extern char __files[], __stack_top[], __stack_size[];

static inline uint32_t *hdr(void *p) { return (uint32_t *)p - 1; }
static inline uint32_t bsize(uint32_t *h) { return *h & ~7u; }
static inline void set(uint32_t *h, uint32_t size, int used) {
    *h = size | used; *(uint32_t *)((uint8_t *)h + size - 4) = size | used;
}
static int bin_of(uint32_t size) { int b = 0; while (b < NBINS - 1 && (16u << b) <= size) b++; return b; }

static void unlink_free(uint32_t *h) {
    free_t *f = (free_t *)(h + 1);
    if (f->prev) f->prev->next = f->next; else bins[bin_of(bsize(h))] = f->next;
    if (f->next) f->next->prev = f->prev;
}
static void link_free(uint32_t *h) {
    free_t *f = (free_t *)(h + 1); int b = bin_of(bsize(h));
    f->prev = 0; f->next = bins[b];
    if (bins[b]) bins[b]->prev = f;
    bins[b] = f;
}

/* The heap starts after the file archive, whose header ("TLFS", count, total size) the board
   loaded at __files. */
void tl_heap_init(void) {
    uint32_t *a = (uint32_t *)__files;
    uint8_t *lo = (uint8_t *)__files;
    if (a[0] == 0x53464C54u) lo += a[2];
    lo = (uint8_t *)(((uintptr_t)lo + 15) & ~(uintptr_t)15);
    uint8_t *hi = (uint8_t *)((uintptr_t)(__stack_top - (uintptr_t)__stack_size) & ~(uintptr_t)7);
    /* a used word at each end, so no block joins past them; blocks start 4 bytes past an
       8-byte boundary, so their payloads are 8-byte aligned */
    uint32_t *h = (uint32_t *)(lo + 4);
    uint32_t size = (uint32_t)((hi - 4) - (uint8_t *)h) & ~7u;
    *(uint32_t *)lo = 1; *(uint32_t *)((uint8_t *)h + size) = 1;
    heap_lo = (uint8_t *)h; heap_hi = (uint8_t *)h + size;
    set(h, size, 0); link_free(h);
}

void *malloc(size_t n) {
    if (n > 0x7FFFFFF0u) return 0;
    uint32_t need = (uint32_t)((n + 8 + 7) & ~7u);
    if (need < 16) need = 16;
    for (int b = bin_of(need); b < NBINS; b++)
        for (free_t *f = bins[b]; f; f = f->next) {
            uint32_t *h = (uint32_t *)f - 1, size = bsize(h);
            if (size < need) continue;
            unlink_free(h);
            if (size - need >= 16) {   /* split, and keep the rest free */
                uint32_t *r = (uint32_t *)((uint8_t *)h + need);
                set(r, size - need, 0); link_free(r); size = need;
            }
            set(h, size, 1);
            return h + 1;
        }
    return 0;
}

void free(void *p) {
    if (!p) return;
    uint32_t *h = hdr(p), size = bsize(h);
    uint32_t *next = (uint32_t *)((uint8_t *)h + size);
    if (!(*next & 1)) { unlink_free(next); size += bsize(next); }
    uint32_t prevf = *(h - 1);
    if (!(prevf & 1)) { uint32_t *prev = (uint32_t *)((uint8_t *)h - (prevf & ~7u)); unlink_free(prev); size += bsize(prev); h = prev; }
    set(h, size, 0); link_free(h);
}

void *calloc(size_t n, size_t size) {
    if (size && n > 0x7FFFFFF0u / size) return 0;
    size_t t = n * size; void *p = malloc(t);
    if (p) memset(p, 0, t);
    return p;
}

void *realloc(void *p, size_t n) {
    if (!p) return malloc(n);
    if (!n) { free(p); return 0; }
    uint32_t *h = hdr(p), size = bsize(h), need = (uint32_t)((n + 8 + 7) & ~7u);
    if (need < 16) need = 16;
    if (need <= size) return p;
    uint32_t *next = (uint32_t *)((uint8_t *)h + size);
    if (!(*next & 1) && size + bsize(next) >= need) {   /* grow into the free block after it */
        uint32_t total = size + bsize(next);
        unlink_free(next);
        if (total - need >= 16) {
            uint32_t *r = (uint32_t *)((uint8_t *)h + need);
            set(r, total - need, 0); link_free(r); total = need;
        }
        set(h, total, 1);
        return p;
    }
    void *q = malloc(n);
    if (!q) return 0;
    memcpy(q, p, size - 8); free(p);
    return q;
}

/* For a port that reports memory: the heap's size, and the bytes in free blocks. */
size_t tl_heap_size(void) { return (size_t)(heap_hi - heap_lo); }
size_t tl_heap_free(void) {
    size_t t = 0;
    for (int b = 0; b < NBINS; b++) for (free_t *f = bins[b]; f; f = f->next) t += bsize((uint32_t *)f - 1);
    return t;
}
