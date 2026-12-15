#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dat_load.h"

void *rs_malloc(u32 size, u16 flags);

#define ITEM_HEAD 0x10
#define MAX_ITEM 0x10000

static u32 be32(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

static void swap32(u8 *p) {
    u32 v = be32(p);
    memcpy(p, &v, 4);
}

static void swap16(u8 *p) {
    u16 v = (u16)((p[0] << 8) | p[1]);
    memcpy(p, &v, 2);
}

static int fits(u32 offset, u32 length, u32 size) {
    return offset <= size && length <= size - offset;
}

static void mark_string(u8 *mask, const u8 *item, u32 offset, u32 size) {
    u32 i;
    if (offset < ITEM_HEAD || offset >= size) {
        return;
    }
    for (i = offset; i < size; i++) {
        mask[i] = 1;
        if (item[i] == 0) {
            break;
        }
    }
}

static int item(u8 *it, u32 room, int type) {
    static u8 mask[MAX_ITEM];
    u32 size, w;
    u16 sub;

    if (room < ITEM_HEAD) {
        return -1;
    }
    size = be32(it + 8);
    if (size < ITEM_HEAD || size > room || size > MAX_ITEM) {
        return -1;
    }
    sub = (u16)((it[0] << 8) | it[1]);
    memset(mask, 0, size);
    mark_string(mask, it, be32(it + 0xC), size);
    if (type == 0 && size >= 0x60 && !(be32(it + 0x4C) & 2)) {
        mark_string(mask, it, be32(it + 0x5C), size);
    }
    if (type == 7 && sub == 0x18 && size >= 0x5C) {
        mark_string(mask, it, be32(it + 0x58), size);
    }
    if (type == 7 && sub == 0x19 && size >= 0x84) {
        mark_string(mask, it, be32(it + 0x68), size);
        mark_string(mask, it, be32(it + 0x80), size);
    }
    swap16(it);
    swap16(it + 4);
    swap16(it + 6);
    swap32(it + 8);
    swap32(it + 0xC);
    for (w = ITEM_HEAD; w + 4 <= size; w += 4) {
        if (!(mask[w] | mask[w + 1] | mask[w + 2] | mask[w + 3])) {
            swap32(it + w);
        }
    }
    return 0;
}

static int hash(u8 *file, u32 size) {
    u32 table = be32(file + 0x44);
    u32 i, at;

    if (table == 0) {
        return 0;
    }
    if (!fits(table, 0x400, size)) {
        return -1;
    }
    for (i = 0; i < 0x100; i++) {
        u32 off = be32(file + table + i * 4);
        swap32(file + table + i * 4);
        if (off == 0) {
            continue;
        }
        at = table + off;
        for (;;) {
            if (!fits(at, 8, size)) {
                return -1;
            }
            if (be32(file + at) == 0xFFFFFFFF) {
                swap32(file + at);
                swap32(file + at + 4);
                break;
            }
            swap32(file + at);
            swap32(file + at + 4);
            at += 8;
        }
    }
    return 0;
}

int rs64_dat_swap(u8 *file, u32 size) {
    static const int types[5] = {0, 2, 3, 6, 7};
    u32 count, list, i, at;
    int t;

    if (size < 0x48) {
        return -1;
    }
    for (t = 0; t < 5; t++) {
        count = be32(file + types[t] * 8);
        list = be32(file + types[t] * 8 + 4);
        if (count == 0) {
            continue;
        }
        if (count > size / 4 || !fits(list, count * 4, size)) {
            fprintf(stderr, "asset: dat type %d list out of range\n", types[t]);
            return -1;
        }
        for (i = 0; i < count; i++) {
            at = list + be32(file + list + i * 4);
            if (at < list || at >= size || item(file + at, size - at, types[t]) != 0) {
                fprintf(stderr, "asset: dat type %d item %u out of range\n", types[t], i);
                return -1;
            }
        }
        for (i = 0; i < count; i++) {
            swap32(file + list + i * 4);
        }
    }
    if (hash(file, size) != 0) {
        fprintf(stderr, "asset: dat hash table out of range\n");
        return -1;
    }
    for (i = 0; i < 18; i++) {
        swap32(file + i * 4);
    }
    if (getenv("RS64_ASSET_TRACE") != NULL) {
        fprintf(stderr, "asset: dat size 0x%X items %u %u %u %u %u\n", size, *(u32 *)file, *(u32 *)(file + 0x10),
                *(u32 *)(file + 0x18), *(u32 *)(file + 0x30), *(u32 *)(file + 0x38));
    }
    return 0;
}

char *rs64_arena_string(const char *s) {
    char *copy;
    if (s == NULL) {
        return NULL;
    }
    copy = rs_malloc((u32)strlen(s) + 1, 0);
    if (copy != NULL) {
        strcpy(copy, s);
    }
    return copy;
}
