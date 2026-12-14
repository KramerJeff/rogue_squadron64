#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "anim_load.h"

void *rs_malloc(u32 size, u16 flags);
void rs_free(void *p);

#define N64_TRACK 0x10
#define N64_KEY 0x1C
#define ALIGN8(x) (((x) + 7) & ~(size_t)7)

static u32 be32(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

static u16 be16(const u8 *p) {
    return (u16)((p[0] << 8) | p[1]);
}

static int fits(u32 offset, u32 length, u32 size) {
    return offset <= size && length <= size - offset;
}

static s16 *data(u8 *raw, u32 size, u32 offset, int *bad) {
    if (offset == 0) {
        return NULL;
    }
    if (offset >= size || (offset & 1)) {
        *bad = 1;
        return NULL;
    }
    return (s16 *)(raw + offset);
}

struct Rs64AnimHeader *rs64_anim_load(const u8 *file, u32 size, u16 heap_flags) {
    struct Rs64AnimHeader *h;
    struct Rs64AnimTrack *tracks;
    struct Rs64AnimKey *keys;
    u32 count, toff, nkeys, i, j, koff;
    size_t keys_at, raw_at, total;
    u8 *raw;
    int bad = 0;

    if (size < 8) {
        return NULL;
    }
    count = be32(file);
    toff = be32(file + 4);
    if (count > size / N64_TRACK || (count != 0 && !fits(toff, count * N64_TRACK, size))) {
        fprintf(stderr, "asset: anim tracks out of range\n");
        return NULL;
    }
    nkeys = 0;
    for (i = 0; i < count; i++) {
        const u8 *t = file + toff + i * N64_TRACK;
        u32 n = be16(t + 0xE);
        if (be32(t) != 0 && !fits(be32(t), n * N64_KEY, size)) {
            fprintf(stderr, "asset: anim keys of track %u out of range\n", i);
            return NULL;
        }
        nkeys += be32(t) != 0 ? n : 0;
    }
    keys_at = ALIGN8(sizeof(*h) + count * sizeof(*tracks));
    raw_at = ALIGN8(keys_at + nkeys * sizeof(*keys));
    total = raw_at + size;
    h = rs_malloc((u32)total, heap_flags);
    if (h == NULL) {
        return NULL;
    }
    memset(h, 0, total);
    tracks = (struct Rs64AnimTrack *)(h + 1);
    keys = (struct Rs64AnimKey *)((u8 *)h + keys_at);
    raw = (u8 *)h + raw_at;
    for (i = 0; i + 1 < size; i += 2) {
        u16 v = be16(file + i);
        memcpy(raw + i, &v, 2);
    }
    h->count = count;
    h->tracks = count != 0 ? tracks : NULL;
    for (i = 0; i < count; i++) {
        const u8 *t = file + toff + i * N64_TRACK;
        koff = be32(t);
        tracks[i].flags = (s32)be32(t + 4);
        tracks[i].vec[0] = (s16)be16(t + 8);
        tracks[i].vec[1] = (s16)be16(t + 0xA);
        tracks[i].vec[2] = (s16)be16(t + 0xC);
        tracks[i].nodeCount = be16(t + 0xE);
        if (koff == 0) {
            continue;
        }
        tracks[i].keys = keys;
        for (j = 0; j < tracks[i].nodeCount; j++, keys++) {
            const u8 *k = file + koff + j * N64_KEY;
            keys->count = (s32)be32(k);
            keys->flags = (s32)be32(k + 4);
            keys->times = data(raw, size, be32(k + 8), &bad);
            keys->pos = data(raw, size, be32(k + 0xC), &bad);
            keys->scl = data(raw, size, be32(k + 0x10), &bad);
            keys->rot = data(raw, size, be32(k + 0x14), &bad);
            keys->piv = data(raw, size, be32(k + 0x18), &bad);
        }
    }
    if (bad) {
        fprintf(stderr, "asset: anim key data out of range\n");
        rs_free(h);
        return NULL;
    }
    if (getenv("RS64_ASSET_TRACE") != NULL) {
        fprintf(stderr, "asset: anim size 0x%X tracks %u keys %u\n", size, count, nkeys);
    }
    return h;
}

void *rs64_anim_replace(void *file, u32 size, u16 heap_flags) {
    struct Rs64AnimHeader *h = rs64_anim_load(file, size, heap_flags);
    if (h == NULL) {
        return file;
    }
    rs_free(file);
    return h;
}
