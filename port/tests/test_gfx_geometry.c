#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <PR/ultratypes.h>
#include <PR/mbi.h>

#include "rs64_native.h"
#include "../src/gfx/gfx.h"

typedef struct {
    s16 x, y, z, w;
} TestVtx;

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static int near(float a, float b) {
    return fabsf(a - b) < 0.001f;
}

static u32 addr32(void *p) {
    return (u32)(uintptr_t)p;
}

static u8 *arena(int slot) {
    u8 *p = rs64_rdram_base() + 0x200000 + slot * 0x1000;
    memset(p, 0, 0x1000);
    return p;
}

static void encode_mtx(u32 *out, float m[4][4]) {
    int i;
    for (i = 0; i < 16; i += 2) {
        s32 a = (s32)(m[i / 4][i % 4] * 65536.0f);
        s32 b = (s32)(m[(i + 1) / 4][(i + 1) % 4] * 65536.0f);
        out[i / 2] = ((u32)a & 0xFFFF0000u) | ((u32)b >> 16);
        out[8 + i / 2] = ((u32)a << 16) | ((u32)b & 0xFFFFu);
    }
}

static u32 *identity(int slot) {
    float m[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
    u32 *p = (u32 *)arena(slot);
    encode_mtx(p, m);
    return p;
}

static u32 *translate_x(int slot, float x) {
    float m[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {x, 0, 0, 1}};
    u32 *p = (u32 *)arena(slot);
    encode_mtx(p, m);
    return p;
}

static void cmd(Gfx **p, u32 w0, u32 w1) {
    (*p)->words.w0 = w0;
    (*p)->words.w1 = w1;
    (*p)++;
}

static void matrix(Gfx **p, u32 *m, u32 flags) {
    cmd(p, 0x01000040 | (flags << 16), addr32(m));
}

static void vertices(Gfx **p, TestVtx *v, u32 count) {
    cmd(p, 0x04000000 | (((count << 10) | (((count * 8 + 0xF) & 0xFFF0) - 1)) & 0xFFFF), addr32(v));
}

static void colours(Gfx **p, u8 *block, u32 count) {
    cmd(p, 0x02000000 | ((((count * 4) + 0xF) & 0xFFF0) - 1), addr32(block));
}

static void tri(Gfx **p, int a, int b, int c, u32 offsets) {
    cmd(p, 0xBF000000, ((a * 5) << 24) | ((a * 5) << 16) | ((b * 5) << 8) | (c * 5));
    cmd(p, offsets, 0);
}

static TestVtx *three_vertices(int slot) {
    TestVtx *v = (TestVtx *)arena(slot);
    v[0].x = 100;
    v[0].y = 200;
    v[0].z = 300;
    v[1].x = -50;
    v[1].y = 25;
    v[1].z = 0;
    v[2].x = 7;
    v[2].y = -8;
    v[2].z = 9;
    v[3].x = 1;
    v[3].y = 2;
    v[3].z = 3;
    return v;
}

static u8 *four_colours(int slot) {
    static const u8 rgba[16] = {255, 0, 0, 255, 0, 255, 0, 128, 0, 0, 255, 64, 10, 20, 30, 40};
    u8 *c = arena(slot);
    memcpy(c, rgba, sizeof(rgba));
    return c;
}

static void begin(Gfx **p, int listSlot, Gfx **list) {
    *list = (Gfx *)arena(listSlot);
    *p = *list + 1;
    matrix(p, identity(10), G_MTX_PROJECTION | G_MTX_LOAD);
    matrix(p, identity(11), G_MTX_LOAD);
}

static void run(Gfx *list, Rs64GfxFrame *f) {
    rs64_gfx_frame_reset(f);
    rs64_gfx_interpret(addr32(list), f);
}

static void identity_triangle_passes_through(Rs64GfxFrame *f) {
    Gfx *list, *p;
    TestVtx *v = three_vertices(0);
    u8 *c = four_colours(1);
    Rs64GfxVertex *o;

    begin(&p, 2, &list);
    colours(&p, c, 4);
    vertices(&p, v, 3);
    tri(&p, 0, 1, 2, (0 << 16) | (4 << 8) | 8);
    gSPEndDisplayList(p++);
    run(list, f);

    check(f->errors == 0, "identity: no errors");
    check(f->vertex_count == 3 && f->draw_count == 1, "identity: one draw of three vertices");
    if (f->vertex_count < 3) {
        return;
    }
    o = f->vertices;
    check(near(o[0].x, 100) && near(o[0].y, 200) && near(o[0].z, 300) && near(o[0].w, 1), "identity: first position");
    check(near(o[1].x, -50) && near(o[1].y, 25) && near(o[1].z, 0), "identity: second position");
    check(near(o[2].x, 7) && near(o[2].y, -8) && near(o[2].z, 9), "identity: third position");
    check(o[0].r == 255 && o[0].g == 0 && o[0].b == 0 && o[0].a == 255, "identity: first colour");
    check(o[1].g == 255 && o[1].a == 128, "identity: second colour");
    check(o[2].b == 255 && o[2].a == 64, "identity: third colour");
    check(f->draws[0].first_vertex == 0 && f->draws[0].vertex_count == 3, "identity: draw range");
}

static void matrix_mul_then_load(Rs64GfxFrame *f) {
    Gfx *list, *p;
    TestVtx *v = three_vertices(3);
    u8 *c = four_colours(4);

    begin(&p, 5, &list);
    colours(&p, c, 4);
    matrix(&p, translate_x(12, 10.0f), G_MTX_PUSH);
    vertices(&p, v, 3);
    tri(&p, 0, 1, 2, 0);
    matrix(&p, identity(13), G_MTX_LOAD);
    vertices(&p, v, 3);
    tri(&p, 0, 1, 2, 0);
    gSPEndDisplayList(p++);
    run(list, f);

    check(f->errors == 0, "mul: no errors");
    check(f->vertex_count == 6, "mul: two triangles");
    if (f->vertex_count < 6) {
        return;
    }
    check(near(f->vertices[0].x, 110), "mul: first triangle shifted by 10");
    check(near(f->vertices[3].x, 100), "mul: triangle after a load is not shifted");
}

static void task_start_empties_matrix_stack(Rs64GfxFrame *f) {
    Gfx *list, *p;
    int i;

    rs64_gfx_task_begin();
    begin(&p, 6, &list);
    for (i = 0; i < 11; i++) {
        matrix(&p, identity(12), G_MTX_PUSH);
    }
    gSPEndDisplayList(p++);
    run(list, f);
    check(f->errors == 1, "stack: the eleventh push is reported");

    rs64_gfx_task_begin();
    begin(&p, 6, &list);
    matrix(&p, identity(12), G_MTX_PUSH);
    gSPEndDisplayList(p++);
    run(list, f);
    check(f->errors == 0, "stack: a new task starts with an empty stack");
}

static void task_start_clears_segments(Rs64GfxFrame *f) {
    Gfx *list, *p;
    Gfx *seg = (Gfx *)arena(13);

    gSPEndDisplayList(seg + 1);
    rs64_gfx_segment_set(6, addr32(seg));
    rs64_gfx_task_begin();
    begin(&p, 6, &list);
    gSPDisplayList(p++, 0x06000000);
    gSPEndDisplayList(p++);
    run(list, f);
    check(f->errors == 1, "segments: a segment set by an earlier task is unset");
}

static void tri2_inline_data(Rs64GfxFrame *f) {
    Gfx *list, *p;
    TestVtx *v = three_vertices(6);
    u8 *c = four_colours(7);
    Rs64GfxVertex *o;

    begin(&p, 8, &list);
    colours(&p, c, 4);
    vertices(&p, v, 4);
    cmd(&p, 0xB4000006, (15 << 24) | (0 << 16) | (5 << 8) | 10);
    cmd(&p, (12 << 24) | (0 << 16) | (4 << 8) | 8, 0);
    cmd(&p, 0x00000000, 0x10000000);
    cmd(&p, 0x10001000, 0x00001000);
    gDPSetEnvColor(p++, 1, 2, 3, 4);
    gSPEndDisplayList(p++);
    run(list, f);

    check(f->errors == 0, "tri2: no errors");
    check(f->vertex_count == 6, "tri2: two triangles");
    check(rs64_gfx_debug_state()->draw.env_color == 0x01020304, "tri2: command after the inline data runs");
    if (f->vertex_count < 6) {
        return;
    }
    o = f->vertices;
    check(near(o[0].s, 0) && near(o[0].t, 0), "tri2: first corner texture");
    check(near(o[1].s, 0x1000) && near(o[1].t, 0), "tri2: second corner texture");
    check(near(o[2].s, 0x1000) && near(o[2].t, 0x1000), "tri2: third corner texture");
    check(near(o[3].x, 100) && near(o[4].x, 7) && near(o[5].x, 1), "tri2: second triangle is 1-3-4");
    check(near(o[5].s, 0) && near(o[5].t, 0x1000), "tri2: fourth corner texture");
    check(o[5].r == 10 && o[5].a == 40, "tri2: fourth corner colour");
}

static void viewport_recorded(Rs64GfxFrame *f) {
    Gfx *list, *p;
    TestVtx *v = three_vertices(9);
    u8 *c = four_colours(14);
    const Rs64GfxDraw *d;

    begin(&p, 15, &list);
    cmd(&p, 0x03800000, 0);
    cmd(&p, (640 << 16) | 480, (0x1FF << 16) | 0);
    cmd(&p, (640 << 16) | 480, (0x1FF << 16) | 0);
    colours(&p, c, 4);
    vertices(&p, v, 3);
    tri(&p, 0, 1, 2, 0);
    gSPEndDisplayList(p++);
    run(list, f);

    check(f->errors == 0, "viewport: no errors");
    check(f->draw_count == 1, "viewport: one draw");
    if (f->draw_count < 1) {
        return;
    }
    d = &f->draws[0];
    check(near(d->viewport_scale[0], 160) && near(d->viewport_scale[1], 120), "viewport: scale in pixels");
    check(near(d->viewport_trans[0], 160) && near(d->viewport_trans[1], 120), "viewport: centre in pixels");
    check(near(d->viewport_scale[2], 0x1FF) && near(d->viewport_trans[2], 0x1FF), "viewport: depth");
}

static void state_change_splits_draws(Rs64GfxFrame *f) {
    Gfx *list, *p;
    TestVtx *v = three_vertices(16);
    u8 *c = four_colours(17);

    begin(&p, 18, &list);
    colours(&p, c, 4);
    vertices(&p, v, 3);
    tri(&p, 0, 1, 2, 0);
    tri(&p, 2, 1, 0, 0);
    gDPSetPrimColor(p++, 0, 0, 9, 9, 9, 9);
    tri(&p, 0, 1, 2, 0);
    gSPEndDisplayList(p++);
    run(list, f);

    check(f->errors == 0, "split: no errors");
    check(f->draw_count == 2, "split: two draws");
    if (f->draw_count < 2) {
        return;
    }
    check(f->draws[0].vertex_count == 6 && f->draws[1].first_vertex == 6 && f->draws[1].vertex_count == 3,
          "split: draw ranges");
    check(f->draws[1].prim_color == 0x09090909, "split: second draw has the new prim colour");
}

static void unloaded_slot_is_reported(Rs64GfxFrame *f) {
    Gfx *list, *p;
    TestVtx *v = three_vertices(19);
    u8 *c = four_colours(20);

    begin(&p, 21, &list);
    colours(&p, c, 4);
    vertices(&p, v, 3);
    tri(&p, 0, 1, 7, 0);
    tri(&p, 0, 1, 2, 0);
    gSPEndDisplayList(p++);
    run(list, f);

    check(f->errors == 1, "slot: one error");
    check(f->vertex_count == 3, "slot: the good triangle is still drawn");
}

static void blocks_past_memory_end_are_rejected(Rs64GfxFrame *f) {
    Gfx *list, *p;
    u8 *end = rs64_rdram_end();
    u8 *c = four_colours(22);

    begin(&p, 23, &list);
    colours(&p, c, 4);
    vertices(&p, (TestVtx *)(end - 8), 3);
    matrix(&p, (u32 *)(end - 32), G_MTX_LOAD);
    colours(&p, end - 4, 4);
    gSPEndDisplayList(p++);
    run(list, f);

    check(f->errors == 3, "range: three errors");
    check(f->vertex_count == 0, "range: nothing drawn");
}

static void sprite_inline_data_is_skipped(Rs64GfxFrame *f) {
    Gfx *list, *p;

    begin(&p, 24, &list);
    vertices(&p, three_vertices(25), 3);
    cmd(&p, 0xBD000503, 0xD7DDEDFF);
    cmd(&p, 0xFFFFFF00, 0x00590059);
    cmd(&p, 0x02000200, 0x00000000);
    gDPSetEnvColor(p++, 5, 6, 7, 8);
    gSPEndDisplayList(p++);
    run(list, f);

    check(f->errors == 0 && f->unknown == 0, "sprite: inline slots are not commands");
    check(rs64_gfx_debug_state()->draw.env_color == 0x05060708, "sprite: command after it runs");
}

static TestVtx *square(int slot) {
    TestVtx *v = (TestVtx *)arena(slot);
    v[1].x = 100;
    v[2].y = 100;
    v[3].x = 100;
    v[3].y = 100;
    return v;
}

static void cull_list(Rs64GfxFrame *f, u32 mode) {
    Gfx *list, *p;

    begin(&p, 26, &list);
    colours(&p, four_colours(27), 4);
    vertices(&p, square(28), 4);
    gSPClearGeometryMode(p++, G_CULL_BOTH);
    gSPSetGeometryMode(p++, mode);
    tri(&p, 0, 1, 2, 0);
    tri(&p, 0, 2, 1, 0);
    gSPEndDisplayList(p++);
    run(list, f);
}

static void back_faces_are_culled(Rs64GfxFrame *f) {
    cull_list(f, G_CULL_BACK);
    check(f->errors == 0, "cull back: no errors");
    check(f->vertex_count == 3, "cull back: only the clockwise triangle is drawn");
    if (f->vertex_count == 3) {
        check(near(f->vertices[1].y, 100) && near(f->vertices[2].x, 100), "cull back: the drawn one is 0-2-1");
    }
}

static void front_faces_are_culled(Rs64GfxFrame *f) {
    cull_list(f, G_CULL_FRONT);
    check(f->vertex_count == 3, "cull front: only the counter-clockwise triangle is drawn");
    if (f->vertex_count == 3) {
        check(near(f->vertices[1].x, 100) && near(f->vertices[2].y, 100), "cull front: the drawn one is 0-1-2");
    }
}

static void no_cull_draws_both(Rs64GfxFrame *f) {
    cull_list(f, 0);
    check(f->vertex_count == 6, "no cull: both triangles are drawn");
}

static void quads_cull_each_half(Rs64GfxFrame *f) {
    Gfx *list, *p;

    begin(&p, 29, &list);
    colours(&p, four_colours(30), 4);
    vertices(&p, square(31), 4);
    gSPSetGeometryMode(p++, G_CULL_BACK);
    cmd(&p, 0xB4000004, (2 * 5 << 24) | (0 << 16) | (1 * 5 << 8) | (3 * 5));
    cmd(&p, 0, 0);
    cmd(&p, 0xB4000004, (1 * 5 << 24) | (0 << 16) | (2 * 5 << 8) | (3 * 5));
    cmd(&p, 0, 0);
    gSPEndDisplayList(p++);
    run(list, f);

    check(f->vertex_count == 6, "cull quad: the clockwise quad is drawn and the counter-clockwise one is not");
    if (f->vertex_count == 6) {
        check(near(f->vertices[1].y, 100) && near(f->vertices[5].x, 100), "cull quad: the drawn one is 0-2-3-1");
    }
}

int main(void) {
    static Rs64GfxFrame frame;


    identity_triangle_passes_through(&frame);
    matrix_mul_then_load(&frame);
    task_start_empties_matrix_stack(&frame);
    task_start_clears_segments(&frame);
    tri2_inline_data(&frame);
    viewport_recorded(&frame);
    state_change_splits_draws(&frame);
    unloaded_slot_is_reported(&frame);
    blocks_past_memory_end_are_rejected(&frame);
    sprite_inline_data_is_skipped(&frame);
    back_faces_are_culled(&frame);
    front_faces_are_culled(&frame);
    no_cull_draws_both(&frame);
    quads_cull_each_half(&frame);
    return failures != 0;
}
