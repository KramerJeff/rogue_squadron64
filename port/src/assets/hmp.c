#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hmp_load.h"

void *rs_malloc(u32 size, u16 flags);

#define N64_HEADER 0x28
#define N64_TILE 0x1E
#define N64_LIGHT 0x20
#define LIGHT_HEAD 0xC

static u32 be32(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

static u16 be16(const u8 *p) {
    return (u16)((p[0] << 8) | p[1]);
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
        v = be16(p);
        memcpy(p, &v, 2);
    }
}

static int fits(u32 offset, u32 length, u32 size) {
    return offset <= size && length <= size - offset;
}

struct hmp_header *rs64_hmp_load(const u8 *file, u32 size) {
    size_t head = offsetof(struct hmp_header, tile_indices);
    struct hmp_header *h;
    u8 *body;
    u32 tiles, lights, count, cells, i;

    if (size < N64_HEADER) {
        return NULL;
    }
    tiles = be32(file + 0x1C);
    lights = be32(file + 0x20);
    cells = (u32)be16(file + 0x24) * be16(file + 0x26);
    if (!fits(N64_HEADER, cells * 2, size) || !fits(tiles, (u32)be16(file + 0x18) * N64_TILE, size) ||
        tiles < N64_HEADER || lights < N64_HEADER || !fits(lights, LIGHT_HEAD, size)) {
        fprintf(stderr, "asset: hmp offsets out of range\n");
        return NULL;
    }
    count = be32(file + lights);
    if (count > (size - lights - LIGHT_HEAD) / N64_LIGHT) {
        fprintf(stderr, "asset: hmp light count %u out of range\n", count);
        return NULL;
    }
    h = rs_malloc((u32)(head + size - N64_HEADER), 0);
    if (h == NULL) {
        return NULL;
    }
    body = (u8 *)h + head - N64_HEADER;
    memcpy(body + N64_HEADER, file + N64_HEADER, size - N64_HEADER);
    memcpy(h, file, 0x18);
    swap32((u8 *)h, 6);
    h->tile_count = be16(file + 0x18);
    h->texture_count = be16(file + 0x1A);
    h->width = be16(file + 0x24);
    h->height = be16(file + 0x26);
    h->tiles = (struct hmp_tile *)(body + tiles);
    h->light_data = (struct lighting_data *)(body + lights);
    swap16((u8 *)h->tile_indices, cells);
    for (i = 0; i < h->tile_count; i++) {
        swap16(body + tiles + i * N64_TILE, 1);
    }
    swap32(body + lights, 1);
    for (i = 0; i < count; i++) {
        u8 *l = body + lights + LIGHT_HEAD + i * N64_LIGHT;
        swap32(l, 3);
        swap32(l + 0x10, 4);
    }
    if (getenv("RS64_ASSET_TRACE") != NULL) {
        fprintf(stderr, "asset: hmp %ux%u tiles %u textures %u lights %u\n", h->width, h->height, h->tile_count,
                h->texture_count, count);
    }
    return h;
}

void rs64_hmp_tex_swap(void *tex, u32 size) {
    swap16(tex, size / 2);
}
