#include <math.h>
#include <string.h>

#include "hob.h"
#include "lit_faces.h"

#define LIGHT_AMBIENT 0
#define LIGHT_DIRECTIONAL 1
#define LIGHT_POINT 2

struct light_sums {
    f32 diffuse[3];
    f32 ambient[3];
    f32 specular[3];
};

f32 normalizeVec3InPlace(f32 v[3]) {
    f32 len = v[0] * v[0];
    f32 t = v[1] * v[1];
    len = len + t;
    t = v[2] * v[2];
    len = len + t;
    len = sqrtf(len);
    v[0] = v[0] / len;
    v[1] = v[1] / len;
    v[2] = v[2] / len;
    return len;
}

static void fetch_vec(const void *table, u32 index, int isFloat, f32 out[3]) {
    if (isFloat) {
        memcpy(out, (const u8 *)table + index * 12, 12);
    } else {
        const s16 *s = (const s16 *)((const u8 *)table + index * 8);
        out[0] = (f32)s[0] * 0.00390625f;
        out[1] = (f32)s[1] * 0.00390625f;
        out[2] = (f32)s[2] * 0.00390625f;
    }
}

static void add_scaled(f32 sum[3], const f32 color[3], f32 k) {
    sum[0] = sum[0] + color[0] * k;
    sum[1] = sum[1] + color[1] * k;
    sum[2] = sum[2] + color[2] * k;
}

static f32 highlight(f32 shininess, f32 d) {
    f32 t = shininess * d;
    t = shininess - t;
    t = t + d;
    return d / t;
}

static void light_vertex(struct light_sums *s, const struct Rs64Light *l, const struct meshdef1 *mesh, u32 normal,
                         u32 vertex, f32 shininess) {
    f32 n[3], p[3], d, len, scale, falloff;

    switch (l->type) {
    case LIGHT_AMBIENT:
        s->ambient[0] = s->ambient[0] + l->color[0];
        s->ambient[1] = s->ambient[1] + l->color[1];
        s->ambient[2] = s->ambient[2] + l->color[2];
        break;
    case LIGHT_DIRECTIONAL:
        fetch_vec(mesh->vertex_pointers[1], normal, mesh->flags & 2, n);
        d = n[0] * l->viewDir[0];
        d = d + n[1] * l->viewDir[1];
        d = d + n[2] * l->viewDir[2];
        if (d <= 0.0f) {
            break;
        }
        add_scaled(s->diffuse, l->color, d);
        add_scaled(s->specular, l->color, highlight(shininess, d));
        break;
    case LIGHT_POINT:
        fetch_vec(mesh->vertex_pointers[1], normal, mesh->flags & 2, n);
        fetch_vec(mesh->vertex_pointers[0], vertex, mesh->flags & 1, p);
        p[0] = p[0] - l->viewPos[0];
        p[1] = p[1] - l->viewPos[1];
        p[2] = p[2] - l->viewPos[2];
        len = normalizeVec3InPlace(p);
        if (l->range != 0.0f && !(len <= l->viewRange)) {
            break;
        }
        d = n[0] * p[0];
        d = d + n[1] * p[1];
        d = d + n[2] * p[2];
        if (d <= 0.0f) {
            break;
        }
        if (l->range == 0.0f) {
            scale = d;
            falloff = 1.0f;
        } else {
            falloff = (l->viewRange - len) / l->viewRange;
            scale = d * falloff;
        }
        add_scaled(s->diffuse, l->color, scale);
        add_scaled(s->specular, l->color, highlight(shininess, d) * falloff);
        break;
    }
}

static f32 channel(u8 base, f32 light) {
    f32 c = (f32)base;
    if (light <= 1.0f) {
        c = c * light;
    }
    return c;
}

static f32 add_highlight(f32 light, f32 specular, f32 k, f32 *term) {
    *term = specular * k;
    *term = *term * 256.0f;
    light = light + *term;
    if (!(light <= 256.0f)) {
        light = 256.0f;
    }
    return light;
}

void transformAndEmitFaceVertices(u32 *dstWords, u16 *idx, u32 *colWords, void *normalIdx, u32 flags, void *material,
                                  intptr_t renderCtx, void *meshv) {
    const struct meshdef1 *mesh = meshv;
    const struct Rs64LitMaterial *mat = material;
    const struct Rs64LitRenderCtx *ctx = (const struct Rs64LitRenderCtx *)renderCtx;
    const u16 *normals = normalIdx;
    u8 *dst = (u8 *)dstWords;
    const u8 *colors = (const u8 *)colWords;
    f32 shininess = (f32)(s32)mat->shininess;
    s32 i = 0;

    if (flags & 0x30) {
        dst += 8;
        i = 2;
        if (flags & 8) {
            dst += 4;
            i = 3;
        }
    }
    for (; i >= 0; i--, dst -= 4) {
        const u8 *base = (flags & 0x10) ? colors + i * 4 : colors;
        u16 normal = (flags & 0x20) ? normals[i] : normals[0];
        u32 slot = normal & 0x3FF;
        u32 bit = 1u << (slot & 0x1F);
        u8 *entry = D_main_bss_8011DC68 + slot * RS64_LIGHT_CACHE_ENTRY_SIZE;
        struct light_sums s;
        f32 cachedShininess, r, g, b, lr, lg, lb, term;
        u16 cachedNormal;
        int hit = 0;

        if (gLightCacheValidMask[slot >> 5] & bit) {
            memcpy(&cachedNormal, entry + 0x28, 2);
            memcpy(&cachedShininess, entry + 0x24, 4);
            hit = cachedNormal == normal && cachedShininess == shininess;
        }
        if (hit) {
            memcpy(&s, entry, sizeof(s));
        } else {
            const struct Rs64Light *l;
            int pass;
            gLightCacheValidMask[slot >> 5] |= bit;
            memcpy(entry + 0x28, &normal, 2);
            memcpy(entry + 0x24, &shininess, 4);
            memset(&s, 0, sizeof(s));
            for (pass = 0; pass < 2; pass++) {
                for (l = pass == 0 ? ctx->lights : (const struct Rs64Light *)mesh->unk10; l != NULL; l = l->next) {
                    light_vertex(&s, l, mesh, normal, idx[i], shininess);
                }
            }
            memcpy(entry, &s, sizeof(s));
        }
        lr = s.diffuse[0] * mat->diffuse + s.ambient[0] * mat->ambient;
        lg = s.diffuse[1] * mat->diffuse + s.ambient[1] * mat->ambient;
        lb = s.diffuse[2] * mat->diffuse + s.ambient[2] * mat->ambient;
        r = channel(base[0], lr);
        g = channel(base[1], lg);
        b = channel(base[2], lb);
        if (mat->specular != 0.0f) {
            lr = add_highlight(lr, s.specular[0], mat->specular, &term);
            lg = add_highlight(lg, s.specular[1], mat->specular, &term);
            lb = add_highlight(lb, s.specular[2], mat->specular, &term);
            r = term;
        }
        (void)lr;
        (void)lg;
        (void)lb;
        dst[0] = (u8)(s32)lrintf(r);
        dst[1] = (u8)(s32)lrintf(g);
        dst[2] = (u8)(s32)lrintf(b);
        dst[3] = base[3];
    }
}
