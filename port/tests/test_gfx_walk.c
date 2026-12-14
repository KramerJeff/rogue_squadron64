#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <PR/ultratypes.h>
#include <PR/mbi.h>

#include "rs64_native.h"
#include "../src/gfx/gfx.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static u32 addr32(void *p) {
    return (u32)(uintptr_t)p;
}

static Gfx *arena_list(int slot) {
    Gfx *g = (Gfx *)(rs64_rdram_base() + 0x100000 + slot * 0x1000);
    memset(g, 0, 0x1000);
    return g;
}

static Gfx image_list[3];

static void walk_follows_call_and_branch(Rs64GfxFrame *f) {
    Gfx *top = arena_list(0);
    Gfx *sub = arena_list(1);
    Gfx *tail = arena_list(2);
    Gfx *p;

    p = sub;
    gDPSetPrimColor(p++, 0, 0, 0x11, 0x22, 0x33, 0x44);
    gSPEndDisplayList(p++);
    p = tail;
    gDPSetEnvColor(p++, 0x55, 0x66, 0x77, 0x88);
    gSPEndDisplayList(p++);
    p = top;
    gSPDisplayList(p++, addr32(sub));
    gSPBranchList(p++, addr32(tail));
    gDPSetPrimColor(p++, 0, 0, 0xEE, 0xEE, 0xEE, 0xEE);
    gSPEndDisplayList(p++);

    rs64_gfx_frame_reset(f);
    rs64_gfx_interpret(addr32(top), f);
    check(rs64_gfx_debug_state()->draw.prim_color == 0x11223344, "call sets prim colour");
    check(rs64_gfx_debug_state()->draw.env_color == 0x55667788, "branch sets env colour");
    check(f->errors == 0, "call and branch have no errors");
}

static void segment_addresses_resolve(Rs64GfxFrame *f) {
    Gfx *top = arena_list(3);
    Gfx *seg = arena_list(4);
    Gfx *p;

    p = seg + 2;
    gDPSetFogColor(p++, 1, 2, 3, 4);
    gSPEndDisplayList(p++);
    p = top;
    gSPSegment(p++, 6, addr32(seg));
    gSPDisplayList(p++, 0x06000010);
    gSPEndDisplayList(p++);

    rs64_gfx_frame_reset(f);
    rs64_gfx_interpret(addr32(top), f);
    check(rs64_gfx_debug_state()->draw.fog_color == 0x01020304, "segment 6 list runs");
    check(f->errors == 0, "segment call has no errors");
}

static void bad_address_is_reported_and_skipped(Rs64GfxFrame *f) {
    Gfx *top = arena_list(5);
    Gfx *p = top;

    gSPSegment(p++, 0, 0);
    gSPDisplayList(p++, 0x00F00000);
    gDPSetBlendColor(p++, 9, 8, 7, 6);
    gSPEndDisplayList(p++);

    rs64_gfx_frame_reset(f);
    rs64_gfx_interpret(addr32(top), f);
    check(f->errors == 1, "bad call counted once");
    check(rs64_gfx_debug_state()->draw.blend_color == 0x09080706, "command after bad call runs");
}

static void endless_list_stops(Rs64GfxFrame *f) {
    Gfx *top = arena_list(6);
    Gfx *p = top;

    gSPBranchList(p++, addr32(top));

    rs64_gfx_frame_reset(f);
    rs64_gfx_interpret(addr32(top), f);
    check(f->errors == 1, "endless list stops with one error");
}

static void deep_calls_stop(Rs64GfxFrame *f) {
    Gfx *top = arena_list(7);
    Gfx *p = top;

    gSPDisplayList(p++, addr32(top));
    gSPEndDisplayList(p++);

    rs64_gfx_frame_reset(f);
    rs64_gfx_interpret(addr32(top), f);
    check(f->errors == 1, "self call stops at the depth limit with one error");
}

static void image_window_address_resolves(Rs64GfxFrame *f) {
    Gfx *p = image_list;

    gDPSetFillColor(p++, 0xCAFEF00D);
    gSPEndDisplayList(p++);

    check(rs64_gfx_image_window_ok(), "image fits one 4 GiB window");
    rs64_gfx_frame_reset(f);
    rs64_gfx_interpret(addr32(image_list), f);
    check(rs64_gfx_debug_state()->draw.fill_color == 0xCAFEF00D, "list in the image runs");
    check(f->errors == 0, "image list has no errors");
}

static void state_commands_apply(Rs64GfxFrame *f) {
    Gfx *top = arena_list(8);
    Gfx *p = top;
    const Rs64GfxState *s;

    gSPClearGeometryMode(p++, 0xFFFFFFFF);
    gSPSetGeometryMode(p++, G_ZBUFFER | G_SHADE);
    gDPSetCycleType(p++, G_CYC_2CYCLE);
    gDPSetRenderMode(p++, G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2);
    gSPTexture(p++, 0x8000, 0x4000, 2, 1, 1);
    gDPSetCombineMode(p++, G_CC_MODULATERGBA, G_CC_MODULATERGBA);
    gDPSetPrimDepth(p++, 0x1234, 0x0056);
    gDPSetScissor(p++, G_SC_NON_INTERLACE, 0, 0, 320, 240);
    gDPSetColorImage(p++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, 0x10200000);
    gDPSetDepthImage(p++, 0x10300000);
    gDPPipeSync(p++);
    gDPFullSync(p++);
    gSPNoOp(p++);
    gSPEndDisplayList(p++);

    rs64_gfx_frame_reset(f);
    rs64_gfx_interpret(addr32(top), f);
    s = rs64_gfx_debug_state();
    check(s->draw.geometry_mode == (G_ZBUFFER | G_SHADE), "geometry mode");
    check((s->draw.othermode_h & (3 << G_MDSFT_CYCLETYPE)) == G_CYC_2CYCLE, "cycle type");
    check(s->draw.othermode_l == (G_RM_AA_ZB_OPA_SURF | G_RM_AA_ZB_OPA_SURF2), "render mode");
    check(s->texture_scale_s == 0x8000 && s->texture_scale_t == 0x4000, "texture scale");
    check(s->texture_level == 2 && s->texture_tile == 1 && s->texture_on, "texture level, tile, on");
    check(s->draw.combine_hi != 0 || s->draw.combine_lo != 0, "combine words");
    check(s->draw.prim_z == 0x1234 && s->draw.prim_dz == 0x0056, "prim depth");
    check(s->draw.scissor[2] == 320 * 4 && s->draw.scissor[3] == 240 * 4, "scissor");
    check(s->cimg == 0x10200000 && s->cimg_width == 320 && s->cimg_siz == G_IM_SIZ_16b, "colour image");
    check(f->cimg == 0x10200000 && f->width == 320, "frame colour image and width");
    check(s->zimg == 0x10300000, "depth image");
    check(f->errors == 0 && f->unknown == 0, "state commands are all known");
}

int main(void) {
    static Rs64GfxFrame frame;

    check(sizeof(Gfx) == 8, "display list commands are 8 bytes");
    walk_follows_call_and_branch(&frame);
    segment_addresses_resolve(&frame);
    bad_address_is_reported_and_skipped(&frame);
    endless_list_stops(&frame);
    deep_calls_stop(&frame);
    image_window_address_resolves(&frame);
    state_commands_apply(&frame);
    return failures != 0;
}
