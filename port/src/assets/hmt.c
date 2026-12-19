#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hmt.h"

void *rs_malloc(u32 size, u16 flags);

#define N64_MATERIAL 0x24
#define N64_TEXTURE 0x34
#define N64_IMAGE_HEADER 4
#define N64_TEXTURE_PIXELS 0x00
#define N64_TEXTURE_NAME 0x24
#define NABOO_MAX_TEXTURES 40
#define ALIGN8(x) (((x) + 7) & ~(size_t)7)

static u32 be32(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

static u16 be16(const u8 *p) {
    return (u16)((p[0] << 8) | p[1]);
}

static void material(struct material_entry *m, const u8 *src) {
    u32 v;
    m->material_type = be16(src);
    m->texture_index = be16(src + 2);
    v = be32(src + 4);
    memcpy(&m->misc_float, &v, 4);
    v = be32(src + 8);
    memcpy(&m->one, &v, 4);
    m->zero = be32(src + 0xC);
    m->alwaysa = src[0x10];
    memcpy(m->pad, src + 0x11, 3);
    memcpy(m->material_name, src + 0x14, 16);
}

static void *resolve(u8 *raw, u32 size, u32 offset, int *bad) {
    if (offset == 0) {
        return NULL;
    }
    if (offset >= size) {
        *bad = 1;
        return NULL;
    }
    return raw + offset;
}

static void texture(struct texture_entry *e, const u8 *src, u8 *raw, u32 size, int *bad) {
    int i;
    for (i = 0; i < 8; i++) {
        e->pixel_offsets[i] = resolve(raw, size, be32(src + i * 4), bad);
    }
    e->plte_offset = resolve(raw, size, be32(src + 0x20), bad);
    e->texture_name_offset = resolve(raw, size, be32(src + 0x24), bad);
    e->width = be16(src + 0x28);
    e->height = be16(src + 0x2A);
    e->one = src[0x2C];
    e->bit_depth = src[0x2D];
    e->flags_type = be16(src + 0x2E);
    memcpy(&e->transparency_color, src + 0x30, 4);
}

struct Rs64HmtFile *rs64_hmt_load(const u8 *file, u32 size, u16 heap_flags) {
    u32 materials;
    u32 tex_off;
    u32 tex_count = 0;
    size_t head;
    size_t section = 0;
    u8 *block;
    u8 *raw;
    struct Rs64HmtFile *h;
    int bad = 0;
    u32 i;

    if (size < 8) {
        return NULL;
    }
    materials = be16(file);
    tex_off = be32(file + 4);
    if (8 + (u64)materials * N64_MATERIAL > size) {
        fprintf(stderr, "rs64: HMT has %u materials past its end (size 0x%X)\n", materials, size);
        return NULL;
    }
    if (tex_off != 0) {
        if ((u64)tex_off + 4 > size) {
            fprintf(stderr, "rs64: HMT texture offset 0x%X past its end (size 0x%X)\n", tex_off, size);
            return NULL;
        }
        tex_count = be16(file + tex_off);
        if ((u64)tex_off + 4 + (u64)tex_count * N64_TEXTURE > size) {
            fprintf(stderr, "rs64: HMT has %u textures past its end (size 0x%X)\n", tex_count, size);
            return NULL;
        }
        section = ALIGN8(offsetof(struct Rs64HmtTextureSection, ents) + tex_count * sizeof(struct texture_entry));
    }
    head = ALIGN8(offsetof(struct Rs64HmtFile, materials) + materials * sizeof(struct material_entry));
    block = rs_malloc((u32)(head + section + size), heap_flags);
    if (block == NULL) {
        return NULL;
    }
    memset(block, 0, head + section);
    raw = block + head + section;
    memcpy(raw, file, size);
    h = (struct Rs64HmtFile *)block;
    h->material_count = (u16)materials;
    for (i = 0; i < materials; i++) {
        material(&h->materials[i], file + 8 + i * N64_MATERIAL);
    }
    if (tex_off != 0) {
        struct Rs64HmtTextureSection *s = (struct Rs64HmtTextureSection *)(block + head);
        s->count = (u16)tex_count;
        for (i = 0; i < tex_count; i++) {
            texture(&s->ents[i], file + tex_off + 4 + i * N64_TEXTURE, raw, size, &bad);
        }
        h->textures = s;
    }
    if (bad) {
        fprintf(stderr, "rs64: HMT texture has an offset past its end (size 0x%X)\n", size);
    }
    if (getenv("RS64_ASSET_TRACE") != NULL) {
        fprintf(stderr, "asset: hmt size 0x%X materials %u textures %u\n", size, materials, tex_count);
    }
    return h;
}

static int naboo_offset_ok(const u8 *file, u32 size, u32 at) {
    u32 v;
    if ((u64)at + 4 > size) {
        return 0;
    }
    v = be32(file + at);
    return v != 0 && (v & 3) == 0 && v <= size;
}

int rs64_hmt_naboo_check(const u8 *file, u32 size) {
    u32 off;
    u32 count;
    u32 i;
    if (size < 8) {
        return 0;
    }
    off = be32(file + 4);
    if (off > size || (off & 3) != 0 || (u64)off + 2 > size) {
        return 0;
    }
    count = be16(file + off);
    if (count > NABOO_MAX_TEXTURES) {
        return 0;
    }
    for (i = 0; i < count; i++, off += N64_TEXTURE) {
        u32 entry = off + N64_IMAGE_HEADER;
        if (off >= size) {
            break;
        }
        if (!naboo_offset_ok(file, size, entry + N64_TEXTURE_PIXELS)) {
            break;
        }
        if (!naboo_offset_ok(file, size, entry + N64_TEXTURE_NAME)) {
            break;
        }
    }
    return i == count;
}

void rs64_hmt_naboo_note(const void *hmt) {
    const struct Rs64HmtFile *h = hmt;
    if (h != NULL) {
        printf("rs64: Naboo Starfighter HMT loaded with %u textures\n", h->textures != NULL ? h->textures->count : 0);
        fflush(stdout);
    }
}
