#include <stdint.h>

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

int rs64_gfx_image_window_ok(void) {
    uintptr_t first = (uintptr_t)__executable_start;
    uintptr_t last = (uintptr_t)_end - 1;
    return (first >> 16 >> 16) == (last >> 16 >> 16);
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
