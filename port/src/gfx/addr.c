#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "rs64_native.h"
#include "gfx.h"

extern char __executable_start[];
extern char _end[];

static u32 segments[16];
static u32 segments_set;

void rs64_gfx_segment_set(int segment, u32 base) {
    segments[segment & 15] = base;
    segments_set |= 1u << (segment & 15);
}

void rs64_gfx_segments_reset(void) {
    segments_set = 0;
}

static void *resolve_direct(u32 addr) {
    uintptr_t base = (uintptr_t)rs64_rdram_base();
    uintptr_t end = (uintptr_t)rs64_rdram_end();
    uintptr_t image;

    if (addr >= base && addr < end) {
        return (void *)(uintptr_t)addr;
    }
    image = ((uintptr_t)__executable_start >> 16 >> 16 << 16 << 16) | addr;
    if (image >= (uintptr_t)__executable_start && image < (uintptr_t)_end) {
        return (void *)image;
    }
    return NULL;
}

void *rs64_gfx_resolve(u32 addr) {
    void *p = resolve_direct(addr);
    int segment;

    if (p != NULL) {
        return p;
    }
    if (addr < 0x10000000u) {
        segment = (addr >> 24) & 15;
        if (segments_set & (1u << segment)) {
            return resolve_direct(segments[segment] + (addr & 0xFFFFFF));
        }
    }
    return NULL;
}

void *rs64_gfx_resolve_range(u32 addr, u32 size) {
    u8 *p = rs64_gfx_resolve(addr);

    if (p == NULL || size == 0) {
        return p;
    }
    if ((u32)(addr + size - 1) < addr || (u8 *)rs64_gfx_resolve(addr + size - 1) != p + size - 1) {
        return NULL;
    }
    return p;
}

int rs64_gfx_window_aliases_arena(uintptr_t first, uintptr_t last) {
    uintptr_t base = (uintptr_t)rs64_rdram_base();
    uintptr_t end = (uintptr_t)rs64_rdram_end();
    uintptr_t lo = first & 0xFFFFFFFFu;
    uintptr_t hi = last & 0xFFFFFFFFu;

    if (last < first || (first >> 16 >> 16) != (last >> 16 >> 16)) {
        return 1;
    }
    return lo < end && hi >= base;
}

int rs64_gfx_image_aliases_arena(void) {
    return rs64_gfx_window_aliases_arena((uintptr_t)__executable_start, (uintptr_t)_end - 1);
}

int rs64_gfx_image_placement(uintptr_t first, uintptr_t last, int tries) {
    if (!rs64_gfx_window_aliases_arena(first, last)) {
        return RS64_IMAGE_OK;
    }
    if (tries < RS64_IMAGE_MAX_TRIES) {
        return RS64_IMAGE_RETRY;
    }
    return (first >> 16 >> 16) != (last >> 16 >> 16) ? RS64_IMAGE_CROSSES : RS64_IMAGE_ALIASES;
}

int rs64_gfx_image_reexec(char **argv, const char *exe, uintptr_t first, uintptr_t last) {
    const char *tries;
    char count[16];
    int n;
    int verdict;

    tries = getenv("RS64_IMAGE_TRIES");
    n = tries != NULL ? atoi(tries) : 0;
    verdict = rs64_gfx_image_placement(first, last, n);
    if (verdict != RS64_IMAGE_RETRY) {
        unsetenv("RS64_IMAGE_TRIES");
        return verdict;
    }
    snprintf(count, sizeof(count), "%d", n + 1);
    setenv("RS64_IMAGE_TRIES", count, 1);
    execv(exe, argv);
    return RS64_IMAGE_EXEC_FAILED;
}

int rs64_gfx_reexec_if_aliased(char **argv) {
    return rs64_gfx_image_reexec(argv, "/proc/self/exe", (uintptr_t)__executable_start, (uintptr_t)_end - 1);
}

const char *rs64_gfx_image_placement_error(int verdict, int err) {
    static char exec_failed[160];

    switch (verdict) {
    case RS64_IMAGE_OK:
        return NULL;
    case RS64_IMAGE_CROSSES:
        return "the program image keeps crossing a 4 GiB boundary, so display lists in it cannot be addressed";
    case RS64_IMAGE_EXEC_FAILED:
        snprintf(exec_failed, sizeof(exec_failed), "could not re-run the program to move its image: %s", strerror(err));
        return exec_failed;
    default:
        return "the program image's low 32 bits keep landing on the RDRAM arena, so its display lists cannot be told apart";
    }
}
