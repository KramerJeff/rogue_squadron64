#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cuts_load.h"

#define FIXED 0x25AC
#define ENTRIES 0x13D8
#define ENTRY_SIZE 0x4C
#define ENTRY_NAME 0x1C
#define KEY_COUNT 0x25A8

static u32 be32(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

static void swap32(u8 *p, u32 count) {
    u32 i, v;
    for (i = 0; i < count; i++, p += 4) {
        v = be32(p);
        memcpy(p, &v, 4);
    }
}

static void swap16(u8 *p, u32 count) {
    u32 i;
    u16 v;
    for (i = 0; i < count; i++, p += 2) {
        v = (u16)((p[0] << 8) | p[1]);
        memcpy(p, &v, 2);
    }
}

int rs64_cuts_swap(u8 *file, u32 size) {
    u32 keys, i;

    if (size < FIXED) {
        fprintf(stderr, "asset: cuts file too short (0x%X)\n", size);
        return -1;
    }
    keys = be32(file + KEY_COUNT);
    if (keys > (size - FIXED) / 12) {
        fprintf(stderr, "asset: cuts key count %u out of range\n", keys);
        return -1;
    }
    swap32(file + 0x40, 2);
    swap16(file + 0x48, 4);
    swap32(file + 0x50, (ENTRIES - 0x50) / 4);
    for (i = 0; i < 60; i++) {
        swap32(file + ENTRIES + i * ENTRY_SIZE + ENTRY_NAME, (ENTRY_SIZE - ENTRY_NAME) / 4);
    }
    swap32(file + KEY_COUNT, 1 + keys * 3);
    if (getenv("RS64_ASSET_TRACE") != NULL) {
        fprintf(stderr, "asset: cuts %.64s frames %u keys %u\n", (char *)file, *(u32 *)(file + 0x44), keys);
    }
    return 0;
}
