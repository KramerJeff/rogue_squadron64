#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gfx.h"
#include "hd_pack.h"

#define MAX_SIDE 1024
#define TLUT_BASE 0x800

static u64 hash_bytes(u64 h, const void *p, size_t n) {
    const u8 *b = p;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001B3ull;
    }
    return h;
}

static u32 side(u16 lo, u16 hi) {
    u32 n = hi >= lo ? (u32)(hi >> 2) - (lo >> 2) + 1 : 1;
    return n > MAX_SIDE ? MAX_SIDE : n;
}

static u32 rgba(u8 r, u8 g, u8 b, u8 a) {
    u32 v;
    u8 *p = (u8 *)&v;
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = a;
    return v;
}

static u8 five(u32 v) {
    return (u8)((v << 3) | (v >> 2));
}

static u32 from_rgba16(u32 v) {
    return rgba(five((v >> 11) & 31), five((v >> 6) & 31), five((v >> 1) & 31), (v & 1) ? 255 : 0);
}

static u32 from_ia16(u32 v) {
    u8 i = (u8)(v >> 8);
    return rgba(i, i, i, (u8)v);
}

static u32 tlut(const u8 *tmem, u32 entry, u32 type) {
    u32 at = (TLUT_BASE + entry * 8) & 0xFFF;
    u32 v = ((u32)tmem[at] << 8) | tmem[(at + 1) & 0xFFF];
    return type == G_TT_IA16 ? from_ia16(v) : from_rgba16(v);
}

static u32 fetch(const Rs64GfxTile *t, const u8 *tmem, u32 x, u32 y, u32 tt) {
    u32 row = t->tmem * 8u + y * t->line * 8u;
    u32 bits = t->siz == G_IM_SIZ_4b ? 4 : t->siz == G_IM_SIZ_8b ? 8 : t->siz == G_IM_SIZ_16b ? 16 : 32;
    u32 swap = (y & 1) ? 4 : 0;
    u32 at;
    u32 v;
    u8 i;

    if (bits == 32) {
        at = ((row + x * 2) ^ swap) & 0x7FF;
        return rgba(tmem[at], tmem[at + 1], tmem[0x800 + at], tmem[0x800 + at + 1]);
    }
    at = ((row + x * bits / 8) ^ swap) & 0xFFF;
    if (bits == 16) {
        v = ((u32)tmem[at] << 8) | tmem[(at + 1) & 0xFFF];
    } else if (bits == 8) {
        v = tmem[at];
    } else {
        v = (x & 1) ? tmem[at] & 15 : tmem[at] >> 4;
    }
    switch (t->fmt) {
        case G_IM_FMT_RGBA:
            if (bits == 16) {
                return from_rgba16(v);
            }
            break;
        case G_IM_FMT_CI:
            if (tt == G_TT_RGBA16 || tt == G_TT_IA16) {
                return tlut(tmem, bits == 4 ? t->palette * 16u + v : v, tt);
            }
            break;
        case G_IM_FMT_IA:
            if (bits == 16) {
                return from_ia16(v);
            }
            if (bits == 8) {
                return rgba((u8)((v >> 4) * 17), (u8)((v >> 4) * 17), (u8)((v >> 4) * 17), (u8)((v & 15) * 17));
            }
            i = (u8)(((v >> 1) << 5) | ((v >> 1) << 2) | ((v >> 1) >> 1));
            return rgba(i, i, i, (v & 1) ? 255 : 0);
        default:
            break;
    }
    i = bits == 4 ? (u8)(v * 17) : bits == 8 ? (u8)v : (u8)(v >> 8);
    return rgba(i, i, i, i);
}

static Rs64GfxTexture *add_texture(Rs64GfxFrame *f) {
    if (f->texture_count == f->texture_cap) {
        u32 cap = f->texture_cap ? f->texture_cap * 2 : 64;
        Rs64GfxTexture *p = realloc(f->textures, cap * sizeof(*p));
        if (p == NULL) {
            fprintf(stderr, "rs64: out of memory for textures\n");
            abort();
        }
        f->textures = p;
        f->texture_cap = cap;
    }
    return &f->textures[f->texture_count++];
}

static u64 hash_tile_bytes(u64 key, const Rs64GfxTile *t, const u8 *tmem, u32 w, u32 h, u32 tt) {
    u32 bits = t->siz == G_IM_SIZ_4b ? 4 : t->siz == G_IM_SIZ_8b ? 8 : t->siz == G_IM_SIZ_16b ? 16 : 32;
    u32 row_bytes = (w * bits + 7u) / 8u;
    u32 y;
    u32 x;

    for (y = 0; y < h; y++) {
        u32 row = t->tmem * 8u + y * t->line * 8u;
        u32 swap = (y & 1) ? 4 : 0;
        if (bits == 32) {
            for (x = 0; x < w; x++) {
                u32 at = ((row + x * 2) ^ swap) & 0x7FF;
                u8 px[4] = {tmem[at], tmem[(at + 1) & 0x7FF], tmem[0x800 + at], tmem[0x800 + ((at + 1) & 0x7FF)]};
                key = hash_bytes(key, px, 4);
            }
        } else {
            for (x = 0; x < row_bytes; x++) {
                u32 at = ((row + x) ^ swap) & 0xFFF;
                key = hash_bytes(key, &tmem[at], 1);
            }
        }
    }
    if (t->fmt == G_IM_FMT_CI && (tt == G_TT_RGBA16 || tt == G_TT_IA16)) {
        u32 count = bits == 4 ? 16u : 256u;
        u32 base_entry = bits == 4 ? t->palette * 16u : 0u;
        u32 i;
        for (i = 0; i < count; i++) {
            u32 at = (TLUT_BASE + (base_entry + i) * 8u) & 0xFFF;
            u8 ent[2] = {tmem[at], tmem[(at + 1) & 0xFFF]};
            key = hash_bytes(key, ent, 2);
        }
    }
    return key;
}

int rs64_gfx_texture_for_tile(Rs64GfxFrame *f, int tile) {
    const Rs64GfxTile *t = rs64_gfx_tile(tile);
    const u8 *tmem = rs64_gfx_tmem();
    u32 tt = rs64_gfx_debug_state()->draw.othermode_h & (3u << G_MDSFT_TEXTLUT);
    u32 w = side(t->uls, t->lrs);
    u32 h = side(t->ult, t->lrt);
    u16 tag_w = 0;
    u16 tag_h = 0;
    const char *tag = rs64_gfx_tmem_tag_info(t->tmem, &tag_w, &tag_h);
    u8 clamp_s = (t->cms & G_TX_CLAMP) || t->masks == 0;
    u8 clamp_t = (t->cmt & G_TX_CLAMP) || t->maskt == 0;
    u8 mirror_s = (t->cms & G_TX_MIRROR) != 0;
    u8 mirror_t = (t->cmt & G_TX_MIRROR) != 0;
    u64 key;
    Rs64GfxTexture *tex;
    u32 x;
    u32 y;
    u32 i;

    if (tag != NULL && rs64_hd_pack_is_open()) {
        Rs64HdPackMeta meta;
        if (rs64_hd_pack_lookup(tag, &meta) && rs64_hd_pack_format_supported(meta.vk_format)) {
            u16 n64_w = tag_w != 0 ? tag_w : (meta.n64_width != 0 ? meta.n64_width : (u16)w);
            u16 n64_h = tag_h != 0 ? tag_h : (meta.n64_height != 0 ? meta.n64_height : (u16)h);
            u8 wrap_flags[4];
            u16 logical_dims[2];
            wrap_flags[0] = clamp_s;
            wrap_flags[1] = clamp_t;
            wrap_flags[2] = mirror_s;
            wrap_flags[3] = mirror_t;
            logical_dims[0] = n64_w;
            logical_dims[1] = n64_h;
            key = 0x9E3779B97F4A7C15ull;
            key = hash_bytes(key, tag, strlen(tag) + 1u);
            key = hash_bytes(key, wrap_flags, sizeof(wrap_flags));
            key = hash_bytes(key, logical_dims, sizeof(logical_dims));
            for (i = 0; i < f->texture_count; i++) {
                if (f->textures[i].key == key) {
                    return (int)i;
                }
            }
            tex = add_texture(f);
            memset(tex, 0, sizeof(*tex));
            tex->key = key;
            tex->width = meta.gpu_width;
            tex->height = meta.gpu_height;
            tex->n64_width = n64_w;
            tex->n64_height = n64_h;
            tex->clamp_s = clamp_s;
            tex->clamp_t = clamp_t;
            tex->mirror_s = mirror_s;
            tex->mirror_t = mirror_t;
            snprintf(tex->hd_key, sizeof(tex->hd_key), "%s", tag);
            return (int)(tex - f->textures);
        }
    }

    key = 0xCBF29CE484222325ull;
    key = hash_bytes(key, t, sizeof(*t));
    key = hash_bytes(key, &tt, sizeof(tt));
    key = hash_tile_bytes(key, t, tmem, w, h, tt);
    for (i = 0; i < f->texture_count; i++) {
        if (f->textures[i].key == key) {
            return (int)i;
        }
    }
    tex = add_texture(f);
    memset(tex, 0, sizeof(*tex));
    tex->key = key;
    tex->n64_width = (u16)w;
    tex->n64_height = (u16)h;
    tex->width = (u16)w;
    tex->height = (u16)h;
    tex->clamp_s = clamp_s;
    tex->clamp_t = clamp_t;
    tex->mirror_s = mirror_s;
    tex->mirror_t = mirror_t;
    tex->rgba = malloc(w * h * sizeof(u32));
    if (tex->rgba == NULL) {
        fprintf(stderr, "rs64: out of memory for a %ux%u texture\n", (unsigned)w, (unsigned)h);
        abort();
    }
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            tex->rgba[y * w + x] = fetch(t, tmem, x, y, tt);
        }
    }
    return (int)(tex - f->textures);
}

void rs64_gfx_bind_textures(Rs64GfxFrame *f, Rs64GfxState *s) {
    static u32 last_epoch;
    static u32 last_mode;
    static u8 last_tile, last_on;
    u32 mode = s->draw.othermode_h & ((3u << G_MDSFT_TEXTLUT) | (3u << G_MDSFT_CYCLETYPE));
    int n;
    int i;

    if (last_epoch == rs64_gfx_texture_epoch() && last_mode == mode && last_tile == s->texture_tile &&
        last_on == s->texture_on) {
        return;
    }
    last_epoch = rs64_gfx_texture_epoch();
    last_mode = mode;
    last_tile = s->texture_tile;
    last_on = s->texture_on;
    n = !s->texture_on ? 0 : (mode & (3u << G_MDSFT_CYCLETYPE)) == G_CYC_2CYCLE ? 2 : 1;
    s->draw.texture_count = n;
    for (i = 0; i < 2; i++) {
        int tile = (s->texture_tile + i) & 7;
        s->draw.texture[i] = i < n ? rs64_gfx_texture_for_tile(f, tile) : -1;
        s->draw.tile[i] = i < n ? *rs64_gfx_tile(tile) : (Rs64GfxTile){0};
    }
}
