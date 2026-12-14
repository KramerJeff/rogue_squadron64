#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <PR/mbi.h>

#include "gfx.h"

#define MAX_COMMANDS 1000000
#define MAX_DEPTH 32
#define OP(x) ((u32)(u8)(x))

typedef struct {
    const Gfx *start;
    const Gfx *pc;
} ListPos;

static Rs64GfxState state;

const Rs64GfxState *rs64_gfx_debug_state(void) {
    return &state;
}

static void report(Rs64GfxFrame *f, const char *what, u32 op, const ListPos *pos, u32 addr) {
    if (f->errors++ == 0) {
        fprintf(stderr, "gfx: %s: opcode 0x%02x at list offset 0x%x, address 0x%08x\n", what, (unsigned)op,
                (unsigned)((pos->pc - pos->start) * sizeof(Gfx)), (unsigned)addr);
    }
}

static u32 bits(u32 w, int shift, int width) {
    return (w >> shift) & ((1u << width) - 1);
}

static void set_othermode(u32 *mode, u32 w0, u32 w1) {
    u32 shift = bits(w0, 8, 8);
    u32 len = bits(w0, 0, 8);
    u32 mask = (len >= 32 ? 0xFFFFFFFFu : ((1u << len) - 1)) << shift;
    *mode = (*mode & ~mask) | (w1 & mask);
}

static void moveword(u32 w0, u32 w1) {
    u32 index = bits(w0, 0, 8);
    u32 offset = bits(w0, 8, 16);
    if (index == G_MW_SEGMENT) {
        rs64_gfx_segment_set((int)(offset / 4), w1);
    }
}

static void run_state(Rs64GfxFrame *f, u32 op, u32 w0, u32 w1) {
    Rs64GfxDraw *d = &state.draw;
    switch (op) {
        case OP(G_SPNOOP):
        case OP(G_RDPLOADSYNC):
        case OP(G_RDPPIPESYNC):
        case OP(G_RDPTILESYNC):
        case OP(G_RDPFULLSYNC):
            break;
        case OP(G_MOVEWORD):
            moveword(w0, w1);
            break;
        case OP(G_SETGEOMETRYMODE):
            d->geometry_mode |= w1;
            break;
        case OP(G_CLEARGEOMETRYMODE):
            d->geometry_mode &= ~w1;
            break;
        case OP(G_SETOTHERMODE_H):
            set_othermode(&d->othermode_h, w0, w1);
            break;
        case OP(G_SETOTHERMODE_L):
            set_othermode(&d->othermode_l, w0, w1);
            break;
        case OP(G_TEXTURE):
            state.texture_level = bits(w0, 11, 3);
            state.texture_tile = bits(w0, 8, 3);
            state.texture_on = bits(w0, 0, 8) != 0;
            state.texture_scale_s = bits(w1, 16, 16);
            state.texture_scale_t = bits(w1, 0, 16);
            break;
        case OP(G_SETCOMBINE):
            d->combine_hi = bits(w0, 0, 24);
            d->combine_lo = w1;
            break;
        case OP(G_SETPRIMCOLOR):
            d->prim_lod_min = bits(w0, 8, 8);
            d->prim_lod_frac = bits(w0, 0, 8);
            d->prim_color = w1;
            break;
        case OP(G_SETENVCOLOR):
            d->env_color = w1;
            break;
        case OP(G_SETFOGCOLOR):
            d->fog_color = w1;
            break;
        case OP(G_SETBLENDCOLOR):
            d->blend_color = w1;
            break;
        case OP(G_SETFILLCOLOR):
            d->fill_color = w1;
            break;
        case OP(G_SETPRIMDEPTH):
            d->prim_z = bits(w1, 16, 16);
            d->prim_dz = bits(w1, 0, 16);
            break;
        case OP(G_SETSCISSOR):
            d->scissor[0] = bits(w0, 12, 12);
            d->scissor[1] = bits(w0, 0, 12);
            d->scissor_mode = bits(w1, 24, 2);
            d->scissor[2] = bits(w1, 12, 12);
            d->scissor[3] = bits(w1, 0, 12);
            f->height = d->scissor[3] / 4;
            break;
        case OP(G_SETCIMG):
            state.cimg_fmt = bits(w0, 21, 3);
            state.cimg_siz = bits(w0, 19, 2);
            state.cimg_width = bits(w0, 0, 12) + 1;
            state.cimg = w1;
            f->cimg = w1;
            f->width = state.cimg_width;
            break;
        case OP(G_SETZIMG):
            state.zimg = w1;
            break;
        default:
            f->unknown++;
            break;
    }
}

void rs64_gfx_interpret(u32 list, Rs64GfxFrame *f) {
    ListPos stack[MAX_DEPTH];
    ListPos pos;
    int depth = 0;
    u32 count = 0;

    pos.start = pos.pc = rs64_gfx_resolve(list);
    if (pos.pc == NULL) {
        report(f, "display list outside memory", 0, &pos, list);
        return;
    }
    for (;;) {
        u32 w0 = pos.pc->words.w0;
        u32 w1 = pos.pc->words.w1;
        u32 op = w0 >> 24;
        const Gfx *target;

        if (++count > MAX_COMMANDS) {
            report(f, "display list too long", op, &pos, w1);
            break;
        }
        f->commands++;
        if (op == OP(G_ENDDL)) {
            if (depth == 0) {
                break;
            }
            pos = stack[--depth];
            continue;
        }
        if (op == OP(G_DL)) {
            target = rs64_gfx_resolve(w1);
            if (target == NULL) {
                report(f, "display list outside memory", op, &pos, w1);
                pos.pc++;
                continue;
            }
            if (bits(w0, 16, 8) == G_DL_PUSH) {
                if (depth == MAX_DEPTH) {
                    report(f, "display list calls nested too deep", op, &pos, w1);
                    pos.pc++;
                    continue;
                }
                stack[depth] = pos;
                stack[depth].pc++;
                depth++;
            }
            pos.start = pos.pc = target;
            continue;
        }
        run_state(f, op, w0, w1);
        pos.pc++;
    }
}
