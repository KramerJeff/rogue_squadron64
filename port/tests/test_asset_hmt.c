#include "PR/ultratypes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "textures.h"
#include "../src/assets/hmt.h"

void *rs_malloc(u32 size, u16 flags) {
    return calloc(1, size);
}

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static void put32(u8 *p, u32 v) {
    p[0] = v >> 24;
    p[1] = v >> 16;
    p[2] = v >> 8;
    p[3] = v;
}

static void put16(u8 *p, u16 v) {
    p[0] = v >> 8;
    p[1] = v;
}

static void putf(u8 *p, f32 f) {
    union { f32 f; u32 u; } v;
    v.f = f;
    put32(p, v.u);
}

static void material(u8 *m, u16 type, u16 index, const char *name) {
    put16(m, type);
    put16(m + 2, index);
    putf(m + 4, 0.2f);
    putf(m + 8, 1.0f);
    m[0x10] = 0x0A;
    strcpy((char *)m + 0x14, name);
}

static u8 *build(u32 *size) {
    u8 *f = calloc(1, 0xB0);
    u8 *t = f + 0x54;
    put16(f, 2);
    put32(f + 4, 0x50);
    material(f + 8, 1, 0, "mat0");
    material(f + 8 + 0x24, 2, 0, "mat1");
    put16(f + 0x50, 1);
    put32(t + 0x00, 0x88);
    put32(t + 0x04, 0x98);
    put32(t + 0x20, 0xA0);
    put32(t + 0x24, 0xA8);
    put16(t + 0x28, 16);
    put16(t + 0x2A, 8);
    t[0x2C] = 1;
    t[0x2D] = 4;
    put16(t + 0x2E, 0x0004);
    t[0x30] = 7;
    memset(f + 0x88, 0xA1, 0x10);
    memset(f + 0x98, 0xB1, 0x8);
    memset(f + 0xA0, 0xC1, 0x8);
    strcpy((char *)f + 0xA8, "tex0");
    *size = 0xB0;
    return f;
}

static void test_hmt(void) {
    u32 size;
    u8 *f = build(&size);
    struct Rs64HmtFile *h = rs64_hmt_load(f, size, 0);
    struct texture_entry *e;
    check(h != NULL, "hmt_loaded");
    if (h == NULL) {
        return;
    }
    check(h->material_count == 2, "hmt_material_count");
    check(h->materials[0].material_type == 1 && h->materials[0].texture_index == 0, "hmt_material0");
    check(h->materials[0].misc_float == 0.2f && h->materials[0].one == 1.0f && h->materials[0].alwaysa == 0x0A,
          "hmt_material0_floats");
    check(strcmp(h->materials[0].material_name, "mat0") == 0, "hmt_material0_name");
    check(h->materials[1].material_type == 2 && strcmp(h->materials[1].material_name, "mat1") == 0, "hmt_material1");
    check(h->textures != NULL && h->textures->count == 1, "hmt_texture_count");
    e = &h->textures->ents[0];
    check(e->width == 16 && e->height == 8 && e->one == 1 && e->bit_depth == 4 && e->flags_type == 4, "hmt_tex_dims");
    check(e->transparency_color.r == 7, "hmt_tex_colour");
    check(e->pixel_offsets[0] != NULL && ((u8 *)e->pixel_offsets[0])[0] == 0xA1, "hmt_tex_mip0");
    check(e->pixel_offsets[1] != NULL && ((u8 *)e->pixel_offsets[1])[7] == 0xB1, "hmt_tex_mip1");
    check(e->pixel_offsets[2] == NULL, "hmt_tex_unused_mip");
    check(e->plte_offset != NULL && ((u8 *)e->plte_offset)[0] == 0xC1, "hmt_tex_palette");
    check(e->texture_name_offset != NULL && strcmp(e->texture_name_offset, "tex0") == 0, "hmt_tex_name");
    free(h);
    free(f);
}

static void test_no_textures(void) {
    u8 f[0x2C] = {0};
    struct Rs64HmtFile *h;
    put16(f, 1);
    material(f + 8, 2, 0, "only");
    h = rs64_hmt_load(f, sizeof(f), 0);
    check(h != NULL && h->textures == NULL && h->material_count == 1, "hmt_no_textures");
    free(h);
}

static void test_bad_offset(void) {
    u32 size;
    u8 *f = build(&size);
    put32(f + 4, 0x400);
    check(rs64_hmt_load(f, size, 0) == NULL, "hmt_texture_offset_past_end");
    free(f);
}

int main(void) {
    test_hmt();
    test_no_textures();
    test_bad_offset();
    return failures != 0;
}
