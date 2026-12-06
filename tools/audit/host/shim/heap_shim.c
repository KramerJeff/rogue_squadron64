/* Host replacements for the game's heap and copy helpers (main/main_heap.c, main/192E0.s zmemcpy).
 *
 * rs_malloc gives each block exactly the requested size, so AddressSanitizer sees every byte past the end. The
 * game rounds every block up to 16 bytes and puts a 16-byte header after it, so an overrun of a few bytes there
 * lands in rounding slack or in the next block's header. Set RS64_HEAP_ROUND=1 to allocate the rounded size
 * instead: a report that disappears with it overruns only the rounding slack.
 *
 * Fresh blocks are filled with 0xA5 (RS64_HEAP_FILL=<byte> to change): the game heap does not clear memory, and a
 * fixed non-zero pattern makes reads of unset bytes visible in the output comparisons.
 *
 * Types: u32 is unsigned long and u16 unsigned short on i386, so these signatures match the game's prototypes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_round = -1;
static int g_fill = -1;
unsigned long host_heap_live;
unsigned long host_heap_allocs;

static void heap_config(void) {
    const char *e;

    if (g_round >= 0) {
        return;
    }
    e = getenv("RS64_HEAP_ROUND");
    g_round = (e != NULL && *e == '1');
    e = getenv("RS64_HEAP_FILL");
    g_fill = (e != NULL) ? (int)strtol(e, NULL, 0) & 0xFF : 0xA5;
}

void *rs_malloc(unsigned long size, unsigned short flags) {
    unsigned char *p;
    unsigned long n;

    (void)flags;
    heap_config();
    if (size == 0) {
        return NULL; /* as main_heap.c: a zero-size request returns NULL */
    }
    n = g_round ? ((size + 0xF) & ~0xFUL) : size;
    p = malloc(n);
    if (p == NULL) {
        fprintf(stderr, "rs_malloc: host malloc(%lu) failed\n", n);
        abort();
    }
    memset(p, g_fill, n);
    host_heap_live++;
    host_heap_allocs++;
    return p;
}

void rs_free(void *p) {
    if (p != NULL) { /* rs_free(NULL) is a no-op in main_heap.c */
        free(p);
        host_heap_live--;
    }
}

/* Harness-owned buffers that stand for game allocations of an exact size. */
void *host_malloc_exact(unsigned long n) {
    void *p = malloc(n ? n : 1);

    if (p == NULL) {
        abort();
    }
    memset(p, 0xA5, n ? n : 1);
    return p;
}

void host_free(void *p) {
    free(p);
}

/* zmemcpy (hand-written, main/192E0.s): a forward byte copy, with a 16-byte ld/sd fast path when source and
 * destination share their alignment mod 16. Copied byte by byte here so every access is checked. */
void zmemcpy(unsigned char *dst, unsigned char *src, unsigned long n) {
    while (n != 0) {
        *dst++ = *src++;
        n--;
    }
}
