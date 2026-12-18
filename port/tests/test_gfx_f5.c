#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <PR/ultratypes.h>
#include <PR/mbi.h>

#include "rs64_native.h"
#include "../src/gfx/gfx.h"

static int failures;
static Rs64GfxFrame frame;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static u32 addr32(const void *p) {
    return (u32)(uintptr_t)p;
}

static u8 *arena(int slot) {
    u8 *p = rs64_rdram_base() + 0xA00000 + slot * 0x4000;
    memset(p, 0, 0x4000);
    return p;
}

static void cmd(Gfx **p, u32 w0, u32 w1) {
    (*p)->words.w0 = w0;
    (*p)->words.w1 = w1;
    (*p)++;
}

static Gfx *begin(int slot) {
    return (Gfx *)arena(slot) + 1;
}

static void run(Gfx *list) {
    rs64_gfx_frame_reset(&frame);
    rs64_gfx_interpret(addr32(list - 1), &frame);
}

static void op_stats_count_and_flag_unknown(void) {
    Gfx *list = begin(0);
    Gfx *p = list;
    u32 before_sync = rs64_gfx_op_count(0xE7);
    u32 before_odd = rs64_gfx_op_count(0x0D);

    cmd(&p, (u32)0xE7 << 24, 0);
    cmd(&p, (u32)0xE7 << 24, 0);
    cmd(&p, 0x0D000000, 0);
    cmd(&p, 0xB8000000, 0);
    run(list);
    check(rs64_gfx_op_count(0xE7) == before_sync + 2, "op stats: two syncs counted");
    check(rs64_gfx_op_handled(0xE7), "op stats: a sync is handled");
    check(rs64_gfx_op_count(0x0D) == before_odd + 1, "op stats: an unknown opcode is counted");
    check(!rs64_gfx_op_handled(0x0D), "op stats: an unknown opcode is not handled");
}

static void texture_size_sets_texture_scale(void) {
    Gfx *list = begin(1);
    Gfx *p = list;
    u32 w = 32;
    u32 h = 16;
    u32 s = (w - 1) << 9;
    u32 tt = (h - 1) << 9;
    u32 before = rs64_gfx_op_count(0x3E);
    const Rs64GfxState *st;

    cmd(&p, 0x03820000, 0);
    cmd(&p, ((s >> 16) << 16) | (tt >> 16), ((s >> 16) << 16) | (tt >> 16));
    cmd(&p, (s << 16) | (tt & 0xFFFF), (s << 16) | (tt & 0xFFFF));
    cmd(&p, 0xFA000000, 0x11223344);
    cmd(&p, 0xB8000000, 0);
    run(list);
    st = rs64_gfx_debug_state();
    check(frame.unknown == 0 && frame.errors == 0, "texture size: no unknown commands");
    check(rs64_gfx_op_count(0x3E) == before, "texture size: its data slots are not read as commands");
    check(st->texture_scale_s == s && st->texture_scale_t == tt, "texture size: sets the texture scale");
    check(st->draw.texture_scale_s == s && st->draw.texture_scale_t == tt, "texture size: draws carry the scale");
    check(st->draw.prim_color == 0x11223344, "texture size: the next command runs");
}

static void large_texture_size_keeps_high_half(void) {
    Gfx *list = begin(2);
    Gfx *p = list;
    u32 s = (256u - 1) << 9;
    u32 tt = (200u - 1) << 9;

    cmd(&p, 0x03820000, 0);
    cmd(&p, ((s >> 16) << 16) | (tt >> 16), ((s >> 16) << 16) | (tt >> 16));
    cmd(&p, (s << 16) | (tt & 0xFFFF), (s << 16) | (tt & 0xFFFF));
    cmd(&p, 0xB8000000, 0);
    run(list);
    check(rs64_gfx_debug_state()->texture_scale_s == s && rs64_gfx_debug_state()->texture_scale_t == tt,
          "texture size: sizes over 128 keep the high half");
}

static void othermode_h_masked(void) {
    Gfx *list = begin(3);
    Gfx *p = list;

    cmd(&p, 0xBA000020, 0xFFFFFFFF);
    cmd(&p, 0xB9000020, 0x12345678);
    cmd(&p, 0xBE000000, 0x000820F0);
    cmd(&p, 0xFFF7CF0F, 0);
    cmd(&p, 0xFB000000, 0x55667788);
    cmd(&p, 0xB8000000, 0);
    run(list);
    check(frame.unknown == 0 && frame.errors == 0, "othermode mask: no unknown commands");
    check(rs64_gfx_debug_state()->draw.othermode_h == ((0xFFFFFFFFu & 0xFFF7CF0Fu) | 0x000820F0u),
          "othermode mask: keeps the masked high bits and sets the new ones");
    check(rs64_gfx_debug_state()->draw.othermode_l == 0x12345678, "othermode mask: leaves other mode low alone");
    check(rs64_gfx_debug_state()->draw.env_color == 0x55667788, "othermode mask: the next command runs");
}

int main(void) {
    op_stats_count_and_flag_unknown();
    texture_size_sets_texture_scale();
    large_texture_size_keeps_high_half();
    othermode_h_masked();
    return failures != 0;
}
