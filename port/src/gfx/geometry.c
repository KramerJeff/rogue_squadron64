#include <stdint.h>
#include <string.h>

#include "gfx.h"

#define MAX_SLOTS 32
#define MAX_MODELVIEW 10

typedef struct {
    float x, y, z, w;
    int loaded;
} Slot;

static float projection[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
static float modelview[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
static float modelview_stack[MAX_MODELVIEW][4][4];
static int modelview_depth;
static float combined[4][4];
static int combined_dirty = 1;
static Slot slots[MAX_SLOTS];
static const u8 *colour_base;
static u32 colour_length;

void rs64_gfx_task_begin(void) {
    modelview_depth = 0;
    rs64_gfx_segments_reset();
}

static void decode_mtx(const u32 *w, float out[4][4]) {
    int i;
    for (i = 0; i < 16; i++) {
        u32 hi = w[i / 2];
        u32 lo = w[8 + i / 2];
        u32 fixed = (i & 1) ? ((hi << 16) | (lo & 0xFFFF)) : ((hi & 0xFFFF0000u) | (lo >> 16));
        out[i / 4][i % 4] = (float)(s32)fixed / 65536.0f;
    }
}

static void mul(float a[4][4], float b[4][4], float out[4][4]) {
    float r[4][4];
    int i, j, k;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            r[i][j] = 0;
            for (k = 0; k < 4; k++) {
                r[i][j] += a[i][k] * b[k][j];
            }
        }
    }
    memcpy(out, r, sizeof(r));
}

static void matrix(Rs64GfxFrame *f, u32 w0, u32 w1) {
    u32 flags = (w0 >> 16) & 0xFF;
    const u32 *src = rs64_gfx_resolve_range(w1, 64);
    float m[4][4];

    if (src == NULL) {
        rs64_gfx_error(f, "matrix outside memory", 0x01, w1);
        return;
    }
    decode_mtx(src, m);
    if (flags & G_MTX_PROJECTION) {
        if (flags & G_MTX_LOAD) {
            memcpy(projection, m, sizeof(m));
        } else {
            mul(m, projection, projection);
        }
    } else {
        if (flags & G_MTX_PUSH) {
            if (modelview_depth == MAX_MODELVIEW) {
                rs64_gfx_error(f, "matrix stack full", 0x01, w1);
            } else {
                memcpy(modelview_stack[modelview_depth++], modelview, sizeof(modelview));
            }
        }
        if (flags & G_MTX_LOAD) {
            memcpy(modelview, m, sizeof(m));
        } else {
            mul(m, modelview, modelview);
        }
    }
    combined_dirty = 1;
}

static void colours(Rs64GfxFrame *f, u32 w0, u32 w1) {
    colour_length = (w0 & 0xFFFF) + 1;
    colour_base = rs64_gfx_resolve_range(w1, colour_length);
    if (colour_base == NULL) {
        colour_length = 0;
        rs64_gfx_error(f, "vertex colours outside memory", 0x02, w1);
    }
}

static void viewport(Rs64GfxState *s, const Gfx *cmd) {
    u32 w[4];
    s16 v[8];
    int i;

    w[0] = cmd[1].words.w0;
    w[1] = cmd[1].words.w1;
    w[2] = cmd[2].words.w0;
    w[3] = cmd[2].words.w1;
    for (i = 0; i < 8; i++) {
        v[i] = (s16)((i & 1) ? (w[i / 2] & 0xFFFF) : (w[i / 2] >> 16));
    }
    for (i = 0; i < 4; i++) {
        s->draw.viewport_scale[i] = i < 2 ? v[i] / 4.0f : v[i];
        s->draw.viewport_trans[i] = i < 2 ? v[4 + i] / 4.0f : v[4 + i];
    }
}

static void vertices(Rs64GfxFrame *f, u32 w0, u32 w1) {
    u32 count = (w0 >> 10) & 0x3F;
    const s16 *src;
    u32 i;
    int k;

    if (count > MAX_SLOTS) {
        rs64_gfx_error(f, "too many vertices", 0x04, w1);
        count = MAX_SLOTS;
    }
    src = rs64_gfx_resolve_range(w1, count * 8);
    if (src == NULL) {
        rs64_gfx_error(f, "vertices outside memory", 0x04, w1);
        count = 0;
    }
    if (combined_dirty) {
        mul(modelview, projection, combined);
        combined_dirty = 0;
    }
    for (i = 0; i < MAX_SLOTS; i++) {
        float in[4];
        float out[4];
        if (i >= count) {
            slots[i].loaded = 0;
            continue;
        }
        in[0] = src[i * 4 + 0];
        in[1] = src[i * 4 + 1];
        in[2] = src[i * 4 + 2];
        in[3] = 1.0f;
        for (k = 0; k < 4; k++) {
            out[k] = in[0] * combined[0][k] + in[1] * combined[1][k] + in[2] * combined[2][k] + in[3] * combined[3][k];
        }
        slots[i].x = out[0];
        slots[i].y = out[1];
        slots[i].z = out[2];
        slots[i].w = out[3];
        slots[i].loaded = 1;
    }
}

Rs64GfxDraw *rs64_gfx_open_draw(Rs64GfxFrame *f, const Rs64GfxDraw *proto) {
    Rs64GfxDraw *d;
    if (f->draw_count != 0) {
        Rs64GfxDraw same;
        d = &f->draws[f->draw_count - 1];
        same = *proto;
        same.first_vertex = d->first_vertex;
        same.vertex_count = d->vertex_count;
        if (d->first_vertex + d->vertex_count == f->vertex_count && memcmp(&same, d, sizeof(same)) == 0) {
            return d;
        }
    }
    d = rs64_gfx_frame_add_draw(f);
    *d = *proto;
    d->first_vertex = f->vertex_count;
    d->vertex_count = 0;
    return d;
}

int rs64_gfx_slot_clip(int slot, float out[4]) {
    if (slot < 0 || slot >= MAX_SLOTS || !slots[slot].loaded) {
        return 0;
    }
    out[0] = slots[slot].x;
    out[1] = slots[slot].y;
    out[2] = slots[slot].z;
    out[3] = slots[slot].w;
    return 1;
}

void rs64_gfx_projection_scale(float *sx, float *sy) {
    *sx = projection[0][0];
    *sy = projection[1][1];
}

static int slot_of(u32 ref) {
    u32 slot = (ref & 0xFF) / 5;
    if ((ref & 0xFF) % 5 != 0 || slot >= MAX_SLOTS || !slots[slot].loaded) {
        return -1;
    }
    return (int)slot;
}

static void emit(Rs64GfxFrame *f, Rs64GfxState *s, const int idx[3], const u32 off[3], const u32 st[3], int textured) {
    Rs64GfxDraw *d;
    Rs64GfxVertex *v;
    int i;

    rs64_gfx_bind_textures(f, s);
    d = rs64_gfx_open_draw(f, &s->draw);
    v = rs64_gfx_frame_add_vertices(f, 3);

    for (i = 0; i < 3; i++) {
        const Slot *p = &slots[idx[i]];
        v[i].x = p->x;
        v[i].y = p->y;
        v[i].z = p->z;
        v[i].w = p->w;
        v[i].s = textured ? (float)(s16)(st[i] >> 16) : 0.0f;
        v[i].t = textured ? (float)(s16)(st[i] & 0xFFFF) : 0.0f;
        if (colour_base != NULL && off[i] + 4 <= colour_length) {
            v[i].r = colour_base[off[i] + 0];
            v[i].g = colour_base[off[i] + 1];
            v[i].b = colour_base[off[i] + 2];
            v[i].a = colour_base[off[i] + 3];
        } else {
            v[i].r = v[i].g = v[i].b = v[i].a = 0xFF;
            rs64_gfx_error(f, "vertex colour outside the colour block", 0xBF, off[i]);
        }
    }
    d->vertex_count += 3;
}

static int culled(const Rs64GfxState *s, int a, int b, int c) {
    u32 mode = s->draw.geometry_mode & G_CULL_BOTH;
    const Slot *p = &slots[a];
    const Slot *q = &slots[b];
    const Slot *r = &slots[c];
    float det;

    if (mode == 0) {
        return 0;
    }
    if (mode == G_CULL_BOTH) {
        return 1;
    }
    det = p->x * (q->y * r->w - r->y * q->w) - p->y * (q->x * r->w - r->x * q->w) + p->w * (q->x * r->y - r->x * q->y);
    return mode == G_CULL_BACK ? det > 0.0f : det < 0.0f;
}

static int triangles(Rs64GfxFrame *f, Rs64GfxState *s, const Gfx *cmd, u32 op) {
    u32 w0 = cmd[0].words.w0;
    u32 w1 = cmd[0].words.w1;
    u32 offsets = cmd[1].words.w0;
    int textured = (w0 & 2) != 0;
    int quad = op == 0xB4;
    u32 st[4] = {0, 0, 0, 0};
    int slot[4];
    u32 off[4];
    int k;

    if (textured) {
        st[0] = cmd[2].words.w0;
        st[1] = cmd[2].words.w1;
        st[2] = cmd[3].words.w0;
        st[3] = cmd[3].words.w1;
    }
    for (k = 0; k < 4; k++) {
        int shift = k == 3 ? 24 : 16 - k * 8;
        slot[k] = slot_of(w1 >> shift);
        off[k] = (offsets >> shift) & 0xFF;
    }
    if (slot[0] < 0 || slot[1] < 0 || slot[2] < 0 || (quad && slot[3] < 0)) {
        rs64_gfx_error(f, "triangle uses a vertex slot that is not loaded", op, w1);
        return textured ? 4 : 2;
    }
    if ((s->draw.geometry_mode & G_LIGHTING) && !f->lit_reported) {
        f->lit_reported = 1;
        rs64_gfx_error(f, "lit geometry drawn in vertex colour", op, w1);
    }
    {
        int a[3] = {slot[0], slot[1], slot[2]};
        u32 o[3] = {off[0], off[1], off[2]};
        u32 t[3] = {st[0], st[1], st[2]};
        if (!culled(s, a[0], a[1], a[2])) {
            emit(f, s, a, o, t, textured);
        }
    }
    if (quad) {
        int a[3] = {slot[0], slot[2], slot[3]};
        u32 o[3] = {off[0], off[2], off[3]};
        u32 t[3] = {st[0], st[2], st[3]};
        if (!culled(s, a[0], a[1], a[2])) {
            emit(f, s, a, o, t, textured);
        }
    }
    return textured ? 4 : 2;
}

static int inline_fits(Rs64GfxFrame *f, const Gfx *cmd, u32 slots, u32 op) {
    u32 addr = (u32)(uintptr_t)cmd;
    if (rs64_gfx_resolve_range(addr, slots * sizeof(Gfx)) != cmd) {
        rs64_gfx_error(f, "command data runs past the end of memory", op, addr);
        return 0;
    }
    return 1;
}

static void texture_size(Rs64GfxState *s, const Gfx *cmd) {
    u32 hi = cmd[1].words.w0;
    u32 lo = cmd[2].words.w0;

    s->texture_scale_s = (hi & 0xFFFF0000u) | (lo >> 16);
    s->texture_scale_t = (hi << 16) | (lo & 0xFFFF);
    s->draw.texture_scale_s = s->texture_scale_s;
    s->draw.texture_scale_t = s->texture_scale_t;
}

int rs64_gfx_geometry(Rs64GfxFrame *f, Rs64GfxState *s, const Gfx *cmd) {
    u32 w0 = cmd->words.w0;
    u32 w1 = cmd->words.w1;
    u32 op = w0 >> 24;

    switch (op) {
        case 0x01:
            matrix(f, w0, w1);
            return 1;
        case 0x02:
            colours(f, w0, w1);
            return 1;
        case 0x03:
            if (w0 == 0x03800000 && w1 == 0) {
                if (!inline_fits(f, cmd, 3, op)) {
                    return 1;
                }
                viewport(s, cmd);
                return 3;
            }
            if (w0 == 0x03820000 && w1 == 0) {
                if (!inline_fits(f, cmd, 3, op)) {
                    return 1;
                }
                texture_size(s, cmd);
                return 3;
            }
            return 0;
        case 0x04:
            vertices(f, w0, w1);
            return 1;
        case 0xBE:
            if (!inline_fits(f, cmd, 2, op)) {
                return 1;
            }
            s->draw.othermode_l = (s->draw.othermode_l & cmd[1].words.w0) | w1;
            return 2;
        case 0xBF:
        case 0xB4:
            if (!inline_fits(f, cmd, (w0 & 2) ? 4 : 2, op)) {
                return 1;
            }
            return triangles(f, s, cmd, op);
        default:
            return 0;
    }
}
