#include <stdio.h>
#include <string.h>

#include "gfx.h"

#define TMEM_SIZE 4096
#define TMEM_HALF 2048
#define GUARD 64
#define GUARD_BYTE 0x5A

#define OP_SETTIMG 0xFD
#define OP_SETTILE 0xF5
#define OP_SETTILESIZE 0xF2
#define OP_LOADBLOCK 0xF3
#define OP_LOADTILE 0xF4
#define OP_LOADTLUT 0xF0

static struct {
    u8 bytes[TMEM_SIZE];
    u8 guard[GUARD];
} tmem = {{0}, {[0 ... GUARD - 1] = GUARD_BYTE}};
static Rs64GfxTile tiles[8];
static u32 timg_addr;
static u8 timg_fmt, timg_siz;
static u16 timg_width;
static u32 epoch = 1;

#define TAG_SLOTS 1024
#define TMEM_TAG_SLOTS 64
static struct {
    u32 addr;
    char key[128];
} addr_tags[TAG_SLOTS];
static struct {
    u16 tmem;
    char key[128];
} tmem_tags[TMEM_TAG_SLOTS];
static char pending_asset_key[128];

void rs64_gfx_set_pending_asset_key(const char *asset_key) {
    if (asset_key != NULL) {
        snprintf(pending_asset_key, sizeof(pending_asset_key), "%s", asset_key);
    } else {
        pending_asset_key[0] = '\0';
    }
}

void rs64_gfx_commit_pending_asset_tag(u32 rdram_addr) {
    if (pending_asset_key[0] != '\0') {
        rs64_gfx_tag_texture_addr(rdram_addr, pending_asset_key);
        pending_asset_key[0] = '\0';
    }
}

void rs64_gfx_tag_texture_addr(u32 rdram_addr, const char *asset_key) {
    u32 slot = (rdram_addr >> 4) % TAG_SLOTS;
    if (rdram_addr == 0 || asset_key == NULL) {
        return;
    }
    addr_tags[slot].addr = rdram_addr;
    snprintf(addr_tags[slot].key, sizeof(addr_tags[slot].key), "%s", asset_key);
}

static const char *lookup_addr_tag(u32 rdram_addr) {
    u32 slot = (rdram_addr >> 4) % TAG_SLOTS;
    if (addr_tags[slot].addr == rdram_addr && addr_tags[slot].key[0] != '\0') {
        return addr_tags[slot].key;
    }
    return NULL;
}

static void tag_tmem_slot(u16 tmem_word, u32 rdram_addr) {
    const char *k = lookup_addr_tag(rdram_addr);
    u32 idx = tmem_word % TMEM_TAG_SLOTS;
    tmem_tags[idx].tmem = tmem_word;
    if (k != NULL) {
        snprintf(tmem_tags[idx].key, sizeof(tmem_tags[idx].key), "%s", k);
    } else {
        tmem_tags[idx].key[0] = '\0';
    }
}

const char *rs64_gfx_tmem_tag(u16 tmem_word) {
    u32 idx = tmem_word % TMEM_TAG_SLOTS;
    if (tmem_tags[idx].tmem == tmem_word && tmem_tags[idx].key[0] != '\0') {
        return tmem_tags[idx].key;
    }
    return NULL;
}

static u32 bits(u32 w, int shift, int width) {
    return (w >> shift) & ((1u << width) - 1);
}

const Rs64GfxTile *rs64_gfx_tile(int tile) {
    return &tiles[tile & 7];
}

const u8 *rs64_gfx_tmem(void) {
    return tmem.bytes;
}

int rs64_gfx_tmem_guard_intact(void) {
    int i;
    for (i = 0; i < GUARD; i++) {
        if (tmem.guard[i] != GUARD_BYTE) {
            return 0;
        }
    }
    return 1;
}

u32 rs64_gfx_texture_epoch(void) {
    return epoch;
}

void rs64_gfx_texture_epoch_bump(void) {
    epoch++;
    if (epoch == 0) {
        epoch = 1;
    }
}

static void put(u32 offset, u8 value) {
    if (offset < TMEM_SIZE) {
        tmem.bytes[offset] = value;
    }
}

static void put_texel(u32 base, u32 byte, int siz, const u8 *src, int odd) {
    u32 at;
    if (siz == G_IM_SIZ_32b) {
        at = base + byte / 2;
        if (odd) {
            at ^= 4;
        }
        if (at + 2 > TMEM_HALF) {
            return;
        }
        put(at, src[0]);
        put(at + 1, src[1]);
        put(TMEM_HALF + at, src[2]);
        put(TMEM_HALF + at + 1, src[3]);
        return;
    }
    at = base + byte;
    if (odd) {
        at ^= 4;
    }
    put(at, src[0]);
}

static u32 texel_bytes(int siz) {
    return siz == G_IM_SIZ_32b ? 4 : siz == G_IM_SIZ_16b ? 2 : 1;
}

static void load_block(Rs64GfxFrame *f, u32 w0, u32 w1) {
    const Rs64GfxTile *t = &tiles[bits(w1, 24, 3)];
    u32 uls = bits(w0, 12, 12);
    u32 ult = bits(w0, 0, 12);
    u32 lrs = bits(w1, 12, 12);
    u32 dxt = bits(w1, 0, 12);
    u32 count = lrs >= uls ? lrs - uls + 1 : 0;
    u32 size = timg_siz == G_IM_SIZ_4b ? (count + 1) / 2 : count * texel_bytes(timg_siz);
    u32 start = (ult * timg_width + uls) * texel_bytes(timg_siz);
    u32 base = t->tmem * 8u;
    u32 limit = timg_siz == G_IM_SIZ_32b ? (TMEM_HALF - (base & (TMEM_HALF - 1))) * 2 : TMEM_SIZE - base % TMEM_SIZE;
    const u8 *src;
    u32 i;

    if (size > limit) {
        size = limit;
    }
    src = rs64_gfx_resolve_range(timg_addr + start, size);
    if (src == NULL) {
        rs64_gfx_error(f, "texture load outside memory", OP_LOADBLOCK, timg_addr + start);
        return;
    }
    base %= TMEM_SIZE;
    if (timg_siz == G_IM_SIZ_32b) {
        base &= TMEM_HALF - 1;
    }
    for (i = 0; i < size; i += timg_siz == G_IM_SIZ_32b ? 4 : 1) {
        u32 word = (timg_siz == G_IM_SIZ_32b ? i / 2 : i) / 8;
        int odd = dxt != 0 && ((word * dxt) >> 11) & 1;
        put_texel(base, i, timg_siz, src + i, odd);
    }
    tag_tmem_slot(t->tmem, timg_addr + start);
}

static void load_tile(Rs64GfxFrame *f, u32 w0, u32 w1) {
    const Rs64GfxTile *t = &tiles[bits(w1, 24, 3)];
    u32 uls = bits(w0, 12, 12) >> 2;
    u32 ult = bits(w0, 0, 12) >> 2;
    u32 lrs = bits(w1, 12, 12) >> 2;
    u32 lrt = bits(w1, 0, 12) >> 2;
    u32 bpt = texel_bytes(timg_siz);
    u32 row_bytes;
    u32 rows;
    u32 base = (t->tmem * 8u) % TMEM_SIZE;
    u32 line = t->line * 8u;
    u32 r;
    u32 i;

    if (lrs < uls || lrt < ult) {
        return;
    }
    row_bytes = (lrs - uls + 1) * bpt;
    rows = lrt - ult + 1;
    if (timg_siz == G_IM_SIZ_32b) {
        base &= TMEM_HALF - 1;
    }
    for (r = 0; r < rows; r++) {
        u32 at = (ult + r) * timg_width * bpt + uls * bpt;
        u32 row_base = base + r * line;
        const u8 *src;
        if (row_base >= (timg_siz == G_IM_SIZ_32b ? TMEM_HALF : TMEM_SIZE)) {
            break;
        }
        src = rs64_gfx_resolve_range(timg_addr + at, row_bytes);
        if (src == NULL) {
            rs64_gfx_error(f, "texture load outside memory", OP_LOADTILE, timg_addr + at);
            return;
        }
        for (i = 0; i < row_bytes; i += timg_siz == G_IM_SIZ_32b ? 4 : 1) {
            put_texel(row_base, i, timg_siz, src + i, r & 1);
        }
    }
    tag_tmem_slot(t->tmem, timg_addr);
}

static void load_tlut(Rs64GfxFrame *f, u32 w0, u32 w1) {
    const Rs64GfxTile *t = &tiles[bits(w1, 24, 3)];
    u32 first = bits(w0, 12, 12) >> 2;
    u32 last = bits(w1, 12, 12) >> 2;
    u32 count;
    u32 base = (t->tmem * 8u) % TMEM_SIZE;
    const u8 *src;
    u32 i;
    int k;

    if (last < first) {
        return;
    }
    count = last - first + 1;
    if (base + count * 8 > TMEM_SIZE) {
        count = (TMEM_SIZE - base) / 8;
    }
    src = rs64_gfx_resolve_range(timg_addr + first * 2, count * 2);
    if (src == NULL) {
        rs64_gfx_error(f, "palette load outside memory", OP_LOADTLUT, timg_addr + first * 2);
        return;
    }
    for (i = 0; i < count; i++) {
        for (k = 0; k < 4; k++) {
            put(base + i * 8 + k * 2, src[i * 2]);
            put(base + i * 8 + k * 2 + 1, src[i * 2 + 1]);
        }
    }
}

int rs64_gfx_texture_command(Rs64GfxFrame *f, u32 op, u32 w0, u32 w1) {
    Rs64GfxTile *t;

    switch (op) {
        case OP_SETTIMG:
            timg_fmt = bits(w0, 21, 3);
            timg_siz = bits(w0, 19, 2);
            timg_width = bits(w0, 0, 12) + 1;
            timg_addr = w1;
            return 1;
        case OP_SETTILE:
            t = &tiles[bits(w1, 24, 3)];
            t->fmt = bits(w0, 21, 3);
            t->siz = bits(w0, 19, 2);
            t->line = bits(w0, 9, 9);
            t->tmem = bits(w0, 0, 9);
            t->palette = bits(w1, 20, 4);
            t->cmt = bits(w1, 18, 2);
            t->maskt = bits(w1, 14, 4);
            t->shiftt = bits(w1, 10, 4);
            t->cms = bits(w1, 8, 2);
            t->masks = bits(w1, 4, 4);
            t->shifts = bits(w1, 0, 4);
            break;
        case OP_SETTILESIZE:
            t = &tiles[bits(w1, 24, 3)];
            t->uls = bits(w0, 12, 12);
            t->ult = bits(w0, 0, 12);
            t->lrs = bits(w1, 12, 12);
            t->lrt = bits(w1, 0, 12);
            break;
        case OP_LOADBLOCK:
            load_block(f, w0, w1);
            break;
        case OP_LOADTILE:
            load_tile(f, w0, w1);
            break;
        case OP_LOADTLUT:
            load_tlut(f, w0, w1);
            break;
        default:
            return 0;
    }
    rs64_gfx_texture_epoch_bump();
    return 1;
}
