#include "common.h"

#include "compiler/gcc/memory.h"

#include "main/bss_801128E0.h"
#include "main/overlay_loading.h"
#include "main/main_heap.h"
#include "main/display_list_builder.h"
#include "main/texture_loader.h"
#include "main/string_utils.h"

struct TexBytes4 {
    u8 b[4];
};

struct TextureDescriptor {
    u16 id;                  /* 0x00 */
    u8  ownsData;            /* 0x02 */
    u8  pad03;               /* 0x03 */
    u16 format;              /* 0x04 */
    struct TexBytes4 unk06;  /* 0x06 */
    u8  pad0A[2];            /* 0x0A */
    u32 size;                /* 0x0C */
    u8 *data;                /* 0x10 */
}; // size 0x14

u8 *parseImageFile(u8 *, u16, u16, u16, u8, u8 *, void *);

u16 D_main_bss_80128EF0;
u16 bass_pad0_1EE30;
struct MaterialPoolEntry   *D_main_bss_80128EF4;
struct MaterialPoolEntry   *D_main_bss_80128EF8;
u16 **D_main_bss_80128EFC;
struct MaterialPoolEntry  **D_main_bss_80128F00;
u16 D_main_bss_80128F04;
u16 bass_pad1_1EE30;
struct D_main_bss_80128F08 *D_main_bss_80128F08;

void initTextureLUTAndAllocBuffers(u16 arg0, u16 arg1) {
    s32 var_v1;

    D_main_bss_80128F04 = arg1;
    D_main_bss_80128EF0 = arg0;
    D_main_bss_80128F08 = rs_malloc(arg0 * sizeof(struct D_main_bss_80128F08), 0U);
    D_main_bss_80128EFC = rs_malloc(D_main_bss_80128F04 * sizeof(u16*), 0U);
    D_main_bss_80128F00 = rs_malloc(D_main_bss_80128EF0 * sizeof(struct MaterialPoolEntry*), 0U);
    for (var_v1 = 0; var_v1 < D_main_bss_80128EF0; var_v1++) {
        D_main_bss_80128F08[var_v1].unk00 = 0;
    }
    for (var_v1 = 0; var_v1 < D_main_bss_80128F04; var_v1++) {
        D_main_bss_80128EFC[var_v1] = NULL;
    }
    D_main_bss_8011A7D8 = D_main_bss_8011A850;
    D_main_bss_8011A7D0 = D_main_bss_8011A854;
}

void destroyTextureLUTs(void) {
    rs_free(D_main_bss_80128F08);
    rs_free(D_main_bss_80128EFC);
}

u16 *packTlutEntriesRgba5551(u16 *dst, u16 flags, u8 *src, s16 count, u8 *trans) {
    s16 i;
    u8 r, g, b;

    if (flags & 0x8000) {
        for (i = 0; i < count; i++, dst++, src += 4) {
            if (src[3] != 0) {
                *dst = GPACK_RGBA5551(src[0], src[1], src[2], 1);
            } else {
                *dst = GPACK_RGBA5551(src[0], src[1], src[2], 0);
            }
        }
    } else if (flags & 0x4000) {
        r = trans[0];
        g = trans[1];
        b = trans[2];
        for (i = 0; i < count; i++, dst++, src += 3) {
            if (r != src[0] || g != src[1] || b != src[2]) {
                *dst = GPACK_RGBA5551(src[0], src[1], src[2], 1);
            } else {
                *dst = GPACK_RGBA5551(src[0], src[1], src[2], 0);
            }
        }
    } else {
        for (i = 0; i < count; i++, dst++, src += 3) {
            *dst = GPACK_RGBA5551(src[0], src[1], src[2], 1);
        }
    }
    return dst;
}

inline u16 allocTextureTlutBlock(u16 slot, u8 *src, u16 flags, u8 *trans) {
    u16 size;

    switch (flags & 0xF) {
        case 0:
            size = 0x10;
            break;
        case 1:
            size = 0x100;
            break;
        default:
            return 0xFFFF;
    }
    if (((u32)src & 0xFF000000) != 0x80000000) {
        return (u32)src;
    }
    if (slot == 0xFFFF) {
        for (slot = 0; slot < D_main_bss_80128F04; slot++) {
            if (D_main_bss_80128EFC[slot] == NULL) {
                break;
            }
        }
        if (slot == D_main_bss_80128F04) {
            return 0xFFFF;
        }
        D_main_bss_8011A7D0 -= size * 2;
        D_main_bss_80128EFC[slot] = (u16 *)D_main_bss_8011A7D0;
        packTlutEntriesRgba5551((u16 *)D_main_bss_8011A7D0, flags, src, size, trans);
    } else {
        packTlutEntriesRgba5551(D_main_bss_80128EFC[slot], flags, src, size, trans);
    }
    return slot;
}

void freeTextureTlutBlock(u16 arg0, u16 arg1) {
    u32 size;
    u16 *base;
    u32 *src;
    u32 *dst;
    u16 i;

    size = 0x100;
    if ((arg1 & 0x3F) == 1) {
        size = 0x10;
    }
    base = D_main_bss_80128EFC[arg0];
    src = (u32 *)base;
    dst = (u32 *)(base + size);
    while ((u8 *)src != D_main_bss_8011A7D0) {
        src--;
        dst--;
        *dst = *src;
    }
    D_main_bss_80128EFC[arg0] = NULL;
    D_main_bss_8011A7D0 += size * 2;
    for (i = 0; i < D_main_bss_80128F04; i++) {
        if (D_main_bss_80128EFC[i] != NULL && D_main_bss_80128EFC[i] < base) {
            D_main_bss_80128EFC[i] += size;
        }
    }
}

void freeTextureDataSlot(u16 arg0) {
    u8 *data;
    u8 *end;
    u8 *dst;
    s32 n;
    s32 i;
    u16 tlut;

    unlinkTextureMaterialList(arg0);
    end = D_main_bss_80128F08[arg0].texture_data + D_main_bss_80128F08[arg0].texture_size;
    data = D_main_bss_80128F08[arg0].texture_data;
    n = D_main_bss_8011A7D8 - end;
    D_main_bss_80128F08[arg0].unk00 = 0;
    if (n != 0) {
        dst = data;
        i = n;
        while (i > 0) {
            *(u32 *)dst = *(u32 *)end;
            end += 4;
            dst += 4;
            i -= 4;
        }
    }
    D_main_bss_8011A7D8 = D_main_bss_80128F08[arg0].texture_data + n;
    for (i = 0; i < D_main_bss_80128EF0; i++) {
        if (D_main_bss_80128F08[i].unk00 != 0 && D_main_bss_80128F08[i].texture_data > D_main_bss_80128F08[arg0].texture_data) {
            D_main_bss_80128F08[i].texture_data -= D_main_bss_80128F08[arg0].texture_size;
        }
    }
    tlut = D_main_bss_80128F08[arg0].unk0E;
    if (tlut != 0xFFFF) {
        for (i = 0; i < D_main_bss_80128EF0; i++) {
            if (D_main_bss_80128F08[i].unk00 != 0 && D_main_bss_80128F08[i].unk0E == tlut) {
                return;
            }
        }
        /* Original game bug, kept to match: i == D_main_bss_80128EF0 here, so this reads one entry past the
         * table (the table holds exactly that many entries). */
        freeTextureTlutBlock(tlut, D_main_bss_80128F08[i].unk00);
    }
}

/*
 * decodeRdpFormatFlags / decodeRdpSizeFlags leave ret unset for a type the switch does not list, as the
 * original does (it ORs the flags into whatever $v1 held on entry; initialising ret adds an instruction).
 * Not reached with game data: the size decoder's only input is an HMT texture's flags_type, whose type nibble
 * is 0-5 (docs/image_files), all listed; its output (1-6 plus flag bits) is the format decoder's only input.
 */
u16 decodeRdpFormatFlags(u16 arg0) {
    u32 ret;
    switch (arg0 & 0x3F) {
        case 1:
            ret = 0;
            break;
        case 2:
            ret = 1;
            break;
        case 3:
            ret = 2;
            break;
        case 4:
            ret = 3;
            break;
        case 5:
            ret = 4;
            break;
        case 6:
            ret = 5;
            break;
    }
    if (arg0 & 0x8000) {
        ret |= 0x8000;
    }
    if (arg0 & 0x4000) {
        ret |= 0x4000;
    }
    if (arg0 & 0x2000) {
        ret |= 0x2000;
    }
    if (arg0 & 0x1000) {
        ret |= 0x1000;
    }
    if (arg0 & 0x800) {
        ret |= 0x800;
    }
    if (arg0 & 0x400) {
        ret |= 0x400;
    }
    if (arg0 & 0x200) {
        ret |= 0x200;
    }
    if (arg0 & 0x100) {
        ret |= 0x100;
    }
    if (arg0 & 0x80) {
        ret |= 0x80;
    }
    if (arg0 & 0x40) {
        ret |= 0x40;
    }
    return ret;
}

u16 decodeRdpSizeFlags(u16 arg0) {
    u32 ret;
    switch (arg0 & 0xF) {
        case 4:
            ret = 5;
            break;
        case 0:
            ret = 1;
            break;
        case 5:
            ret = 6;
            break;
        case 1:
            ret = 2;
            break;
        case 2:
            ret = 3;
            break;
        case 3:
            ret = 4;
            break;
    }
    if (arg0 & 0x8000) {
        ret |= 0x8000;
    }
    if (arg0 & 0x4000) {
        ret |= 0x4000;
    }
    if (arg0 & 0x2000) {
        ret |= 0x2000;
    }
    if (arg0 & 0x1000) {
        ret |= 0x1000;
    }
    if (arg0 & 0x800) {
        ret |= 0x800;
    }
    if (arg0 & 0x400) {
        ret |= 0x400;
    }
    if (arg0 & 0x200) {
        ret |= 0x200;
    }
    if (arg0 & 0x100) {
        ret |= 0x100;
    }
    if (arg0 & 0x80) {
        ret |= 0x80;
    }
    if (arg0 & 0x40) {
        ret |= 0x40;
    }
    return ret;
}

u8 *swizzleTextureRowsToTmem(u8 *dst, u8 *src, u32 width, u32 stride, u32 height);

/*
 * Copies every mip level of an image into TMEM layout at dst and returns the end. pixels is an array of
 * per-level source pointers, trans the transparent key colour. Each row is padded to the level's stride, and
 * odd rows get the TMEM odd-row word swap (x ^ swap). Matching notes: swap is a row-block local (u8 in the
 * 4-bit copy), the 16-bit loops advance src in the for increment, and alpha is its own variable so that
 * px | alpha is not folded into a branch.
 */
u8 *parseImageFile(u8 *dst, u16 fmt, u16 w, u16 h, u8 levels, u8 *pixels, void *trans) {
    u16 stride;
    s32 lvl;
    s32 y;
    s32 x;
    u8 *src;
    u8 v;
    s32 alpha;
    u8 key;
    u16 key16;
    u16 px;
    u8 k0, k1, k2;

    switch (fmt & 0xF) {
        case 4:
            if (fmt & 0x8000) {
                stride = (w + 7) & ~7;
                for (lvl = 0; lvl < levels; lvl++) {
                    src = ((u8 **)pixels)[lvl];
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 2;
                        for (x = 0; x < w; x++) {
                            dst[x ^ swap] = *src++;
                        }
                        for (; x < stride; x++) {
                            dst[x ^ swap] = 0;
                        }
                        dst += stride;
                    }
                    w >>= 1;
                    h >>= 1;
                    stride = ((stride >> 1) + 7) & ~7;
                }
            } else if (fmt & 0x4000) {
                stride = (w + 7) & ~7;
                for (lvl = 0; lvl < levels; lvl++) {
                    key = ((u8 *)trans)[0] & 0xF0;
                    src = ((u8 **)pixels)[lvl];
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 2;
                        for (x = 0; x < w; x++) {
                            if (x & 1) {
                                v = (*src++ & 0xF) << 4;
                            } else {
                                v = *src & 0xF0;
                            }
                            dst[x ^ swap] = v | ((v != key) ? 0xF : 0);
                        }
                        for (; x < stride; x++) {
                            dst[x ^ swap] = 0;
                        }
                        dst += stride;
                    }
                    w >>= 1;
                    h >>= 1;
                    stride = ((stride >> 1) + 7) & ~7;
                }
            } else {
                stride = (w + 15) & ~15;
                for (lvl = 0; lvl < levels; lvl++) {
                    src = ((u8 **)pixels)[lvl];
                    for (y = 0; y < h; y++) {
                        u8 swap = (y & 1) << 2;
                        for (x = 0; x < (w + 1) >> 1; x++) {
                            dst[x ^ swap] = *src++;
                        }
                        for (; x < stride >> 1; x++) {
                            dst[x ^ swap] = 0;
                        }
                        dst += stride >> 1;
                    }
                    w >>= 1;
                    h >>= 1;
                    stride = ((stride >> 1) + 15) & ~15;
                }
            }
            break;
        case 0:
            stride = (w + 15) & ~15;
            if (((u32)dst & 7) == 0) {
                for (lvl = 0; lvl < levels; lvl++) {
                    dst = swizzleTextureRowsToTmem(dst, ((u8 **)pixels)[lvl], w, stride, h);
                    w >>= 1;
                    h >>= 1;
                    stride = ((stride >> 1) + 15) & ~15;
                }
            } else {
                for (lvl = 0; lvl < levels; lvl++) {
                    src = ((u8 **)pixels)[lvl];
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 2;
                        for (x = 0; x < (w + 1) >> 1; x++) {
                            dst[x ^ swap] = *src++;
                        }
                        for (; x < stride >> 1; x++) {
                            dst[x ^ swap] = 0;
                        }
                        dst += stride >> 1;
                    }
                    w >>= 1;
                    h >>= 1;
                    stride = ((stride >> 1) + 15) & ~15;
                }
            }
            break;
        case 5:
            if (fmt & 0x8000) {
                stride = (w + 3) & ~3;
                for (lvl = 0; lvl < levels; lvl++) {
                    src = ((u8 **)pixels)[lvl];
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 1;
                        for (x = 0; x < w; x++) {
                            dst[((x ^ swap) << 1)] = *src++;
                            dst[((x ^ swap) << 1) + 1] = *src++;
                        }
                        for (; x < stride; x++) {
                            *(u16 *)&dst[((x ^ swap) << 1)] = 0;
                        }
                        dst += stride * 2;
                    }
                    w >>= 1;
                    h >>= 1;
                    stride = ((stride >> 1) + 3) & ~3;
                }
            } else if (fmt & 0x4000) {
                stride = (w + 3) & ~3;
                key = ((u8 *)trans)[0];
                for (lvl = 0; lvl < levels; lvl++) {
                    src = ((u8 **)pixels)[lvl];
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 1;
                        for (x = 0; x < w; x++) {
                            dst[((x ^ swap) << 1)] = *src;
                            dst[((x ^ swap) << 1) + 1] = -(key != *src);
                            src++;
                        }
                        for (; x < stride; x++) {
                            *(u16 *)&dst[((x ^ swap) << 1)] = 0;
                        }
                        dst += stride * 2;
                    }
                    w >>= 1;
                    h >>= 1;
                    stride = ((stride >> 1) + 3) & ~3;
                }
            } else {
                stride = (w + 7) & ~7;
                for (lvl = 0; lvl < levels; lvl++) {
                    src = ((u8 **)pixels)[lvl];
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 2;
                        for (x = 0; x < w; x++) {
                            dst[x ^ swap] = *src++;
                        }
                        for (; x < stride; x++) {
                            dst[x ^ swap] = 0;
                        }
                        dst += stride;
                    }
                    w >>= 1;
                    h >>= 1;
                    stride = ((stride >> 1) + 7) & ~7;
                }
            }
            break;
        case 1:
            stride = (w + 7) & ~7;
            for (lvl = 0; lvl < levels; lvl++) {
                src = ((u8 **)pixels)[lvl];
                for (y = 0; y < h; y++) {
                    s32 swap = (y & 1) << 2;
                    for (x = 0; x < w; x++) {
                        dst[x ^ swap] = *src++;
                    }
                    for (; x < stride; x++) {
                        dst[x ^ swap] = 0;
                    }
                    dst += stride;
                }
                w >>= 1;
                h >>= 1;
                stride = ((stride >> 1) + 7) & ~7;
            }
            break;
        case 2:
            stride = (w + 3) & ~3;
            for (lvl = 0; lvl < levels; lvl++) {
                src = ((u8 **)pixels)[lvl];
                if (fmt & 0x8000) {
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 1;
                        for (x = 0; x < w; x++, src += 2) {
                            px = (src[0] >> 7) | ((src[0] << 9) | (src[1] << 1));
                            *(u16 *)&dst[((x ^ swap) << 1)] = px;
                        }
                        for (; x < stride; x++) {
                            *(u16 *)&dst[((x ^ swap) << 1)] = px;
                        }
                        dst += stride * 2;
                    }
                } else if (fmt & 0x4000) {
                    key16 = GPACK_RGBA5551(((u8 *)trans)[0], ((u8 *)trans)[1], ((u8 *)trans)[2], 0);
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 1;
                        for (x = 0; x < w; x++, src += 2) {
                            px = (src[0] << 9) | (src[1] << 1);
                            alpha = px != key16;
                            *(u16 *)&dst[((x ^ swap) << 1)] = px | alpha;
                        }
                        px = (px != key16) ? px | 1 : px;
                        for (; x < stride; x++) {
                            *(u16 *)&dst[((x ^ swap) << 1)] = px;
                        }
                        dst += stride * 2;
                    }
                } else {
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 1;
                        for (x = 0; x < w; x++, src += 2) {
                            px = (src[0] << 9) | (src[1] << 1) | 1;
                            *(u16 *)&dst[((x ^ swap) << 1)] = px;
                        }
                        for (; x < stride; x++) {
                            *(u16 *)&dst[((x ^ swap) << 1)] = px;
                        }
                        dst += stride * 2;
                    }
                }
                w >>= 1;
                h >>= 1;
                stride = ((stride >> 1) + 3) & ~3;
            }
            break;
        case 3:
            stride = (w + 3) & ~3;
            for (lvl = 0; lvl < levels; lvl++) {
                src = ((u8 **)pixels)[lvl];
                if (fmt & 0x8000) {
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 1;
                        for (x = 0; x < w; x++) {
                            dst[((x ^ swap) << 2)] = *src++;
                            dst[((x ^ swap) << 2) + 1] = *src++;
                            dst[((x ^ swap) << 2) + 2] = *src++;
                            dst[((x ^ swap) << 2) + 3] = *src++;
                        }
                        for (; x < stride; x++) {
                            *(u32 *)&dst[((x ^ swap) << 2)] = 0;
                        }
                        dst += stride * 4;
                    }
                } else if (fmt & 0x4000) {
                    k0 = ((u8 *)trans)[0];
                    k1 = ((u8 *)trans)[1];
                    k2 = ((u8 *)trans)[2];
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 1;
                        for (x = 0; x < w; x++) {
                            dst[((x ^ swap) << 2)] = *src++;
                            dst[((x ^ swap) << 2) + 1] = *src++;
                            dst[((x ^ swap) << 2) + 2] = *src++;
                            /* the original compares the key with the next pixel's bytes */
                            dst[((x ^ swap) << 2) + 3] = (src[0] != k0 || src[1] != k1 || src[2] != k2) ? 0xFF : 0;
                        }
                        for (; x < stride; x++) {
                            *(u32 *)&dst[((x ^ swap) << 2)] = 0;
                        }
                        dst += stride * 4;
                    }
                } else {
                    for (y = 0; y < h; y++) {
                        s32 swap = (y & 1) << 1;
                        for (x = 0; x < w; x++) {
                            dst[((x ^ swap) << 2)] = *src++;
                            dst[((x ^ swap) << 2) + 1] = *src++;
                            dst[((x ^ swap) << 2) + 2] = *src++;
                            dst[((x ^ swap) << 2) + 3] = 0xFF;
                        }
                        for (; x < stride; x++) {
                            *(u32 *)&dst[((x ^ swap) << 2)] = 0xFF;
                        }
                        dst += stride * 4;
                    }
                }
                w >>= 1;
                h >>= 1;
                stride = ((stride >> 1) + 3) & ~3;
            }
            break;
    }
    return dst;
}

u16 loadTextureToMemory(void *pixels, void *plte, u16 width, u16 height, u16 fmt, u8 one, u8 lod, u16 slot,
                        struct rgba *trans, char *name) {
    u8 *dst;
    s32 i;
    u8 *next;

    if (slot == 0xFFFF) {
        for (i = 0; i < D_main_bss_80128EF0; i++) {
            if (D_main_bss_80128F08[i].unk00 != 0 &&
                rs_strncmp(D_main_bss_80128F08[i].texture_name, (u8 *)name, 16) == 0) {
                return i;
            }
        }
        for (i = 0; i < D_main_bss_80128EF0; i++) {
            if (D_main_bss_80128F08[i].unk00 == 0) {
                break;
            }
        }
        dst = D_main_bss_8011A7D8;
    } else {
        i = slot;
        dst = D_main_bss_80128F08[slot].texture_data;
    }
    if (i != D_main_bss_80128EF0) {
    rs_strncpy(D_main_bss_80128F08[i].texture_name, (u8 *)name, 16);
    D_main_bss_80128F08[i].unk02 = one;
    D_main_bss_80128F08[i].unk00 = decodeRdpSizeFlags(fmt);
    D_main_bss_80128F08[i].width = width;
    D_main_bss_80128F08[i].height = height;
    D_main_bss_80128F08[i].texture_data = dst;
    D_main_bss_80128F08[i].unk03 = lod;
    if (trans != NULL) {
        *(struct TexBytes4 *)&D_main_bss_80128F08[i].unk04 = *(struct TexBytes4 *)trans;
    }
    next = parseImageFile(dst, fmt, width, height, one, pixels, trans);
    if (fmt & 0x800) {
        next = parseImageFile(next, 4, width >> lod, height >> lod, 1, (u8 *)pixels + 4, NULL);
    } else if (fmt & 0x400) {
        next = parseImageFile(next, 5, width >> lod, height >> lod, 1, (u8 *)pixels + 4, NULL);
    }
    dst = (u8 *)(((u32)next + 15) & ~15);
    if (fmt & 0x20) {
        switch (fmt & 0xF) {
            case 0:
                dst += 0x20;
                break;
            case 1:
                dst += 0x200;
                break;
        }
    }
    D_main_bss_80128F08[i].texture_size = dst - D_main_bss_80128F08[i].texture_data;
    if (slot == 0xFFFF) {
        D_main_bss_8011A7D8 = dst;
        D_main_bss_80128F08[i].unk0E = allocTextureTlutBlock(0xFFFF, plte, fmt, (u8 *)trans);
    } else {
        allocTextureTlutBlock(D_main_bss_80128F08[i].unk0E, plte, fmt, (u8 *)trans);
    }
    return i;
    }
    return 0xFFFF;
}

extern Gfx *D_main_bss_801163D4;
extern u8 D_main_bss_801143A8;
extern u8 D_main_bss_8011A908;
extern u8 D_main_80038860[];
extern Gfx D_main_80037860[];

#define CHECK_DL_SPACE(g)                   \
    if ((g) >= D_main_bss_801163D4) {       \
        gSPLine3D((g), 0, 0, 0);            \
        (g) = allocateDisplayListBuffer();  \
    }

/* gDPLoadBlock with the lrs clamp written as x > max ? max : x (the gbi.h MIN compares the other way) */
#define LOAD_BLOCK(pkt, lrs)                                                                  \
    {                                                                                         \
        Gfx *_g = (Gfx *)(pkt);                                                               \
        s32 _l;                                                                               \
        _g->words.w0 = _SHIFTL(G_LOADBLOCK, 24, 8);                                           \
        _l = (lrs);                                                                           \
        if (_l > G_TX_LDBLK_MAX_TXL) {                                                        \
            _l = G_TX_LDBLK_MAX_TXL;                                                          \
        }                                                                                     \
        _g->words.w1 = _SHIFTL(G_TX_LOADTILE, 24, 3) | _SHIFTL(_l, 12, 12);                   \
    }

Gfx *loadTextureTile(Gfx *gfx, struct D_main_bss_80128F08 *tex, u8 lod, u8 first, u8 loadTlut, u16 *tmemp,
                     u8 **datap) {
    u16 w;
    u16 tmem;
    u8 *data;
    u8 cms;
    s32 masks;
    s32 maskt;
    s32 cmt;
    u32 tile;
    u16 stride;
    u16 h;

    data = *datap;
    tmem = *tmemp;
    if (tex->unk00 & 0x200) {
        tile = (tex->width >> lod) - 1;
        masks = 0;
        while (tile != 0) {
            tile >>= 1;
            masks++;
        }
        cms = (tex->unk00 >> 7) & 1;
    } else {
        cms = 0;
        masks = 0;
    }
    cmt = 0;
    if (tex->unk00 & 0x100) {
        tile = (tex->height >> lod) - 1;
        maskt = 0;
        while (tile != 0) {
            tile >>= 1;
            maskt++;
        }
        cmt = (tex->unk00 >> 6) & 1;
    } else {
        maskt = 0;
    }
    if (first != 0) {
        if (tex->unk00 & 0x800) {
            goto fmt5;
        }
        if (tex->unk00 & 0x400) {
            goto fmt6;
        }
    }
    switch (tex->unk00 & 0x3F) {
        case 1:
            if (loadTlut) {
                CHECK_DL_SPACE(gfx);
                gDPLoadSync(gfx++);
                CHECK_DL_SPACE(gfx);
                gDPSetTextureImage(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, D_main_bss_80128EFC[tex->unk0E]);
                CHECK_DL_SPACE(gfx);
                gDPTileSync(gfx++);
                CHECK_DL_SPACE(gfx);
                gDPSetTile(gfx++, 0, 0, 0, 0x1F0, G_TX_LOADTILE, 0, 0, 0, 0, 0, 0, 0);
                CHECK_DL_SPACE(gfx);
                gDPLoadTLUTCmd(gfx++, G_TX_LOADTILE, 15);
                CHECK_DL_SPACE(gfx);
                gDPPipeSync(gfx++);
                CHECK_DL_SPACE(gfx);
                gDPSetTextureLUT(gfx++, G_TT_RGBA16);
            }
            stride = ((tex->width >> lod) + 15) & ~15;
            h = tex->height >> lod;
            w = tex->width >> lod;
            for (tile = first; tile < tex->unk02 + first; tile++) {
                s32 size;
                CHECK_DL_SPACE(gfx);
                gDPLoadSync(gfx++);
                CHECK_DL_SPACE(gfx);
                gDPSetTextureImage(gfx++, G_IM_FMT_CI, G_IM_SIZ_16b, 1, data);
                CHECK_DL_SPACE(gfx);
                gDPSetTile(gfx++, G_IM_FMT_CI, G_IM_SIZ_16b, 0, tmem, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0,
                           G_TX_CLAMP, 0, 0);
                CHECK_DL_SPACE(gfx);
                size = stride * h;
                LOAD_BLOCK(gfx++, (size >> 2) - 1);
                CHECK_DL_SPACE(gfx);
                gDPPipeSync(gfx++);
                CHECK_DL_SPACE(gfx);
                /* the u8 casts add RTL that keeps loop.c from hoisting the cms term out of this loop only */
                gDPSetTile(gfx++, G_IM_FMT_CI, G_IM_SIZ_4b, stride >> 4, tmem, tile, 15, (u8)cmt, (u8)maskt, lod, cms,
                           (u8)masks, lod);
                CHECK_DL_SPACE(gfx);
                gDPSetTileSize(gfx++, tile, 0, 0, (w - 1) << 2, (h - 1) << 2);
                data += size >> 1;
                tmem += size >> 4;
                stride = ((stride >> 1) + 15) & ~15;
                w >>= 1;
                h >>= 1;
                masks--;
                maskt--;
                lod++;
            }
            break;
        case 5:
        fmt5:
            h = tex->height >> lod;
            if (tex->unk00 & 0xC000) {
                stride = ((tex->width >> lod) + 7) & ~7;
                for (tile = first; tile < tex->unk02 + first; tile++) {
                    s32 size;
                    CHECK_DL_SPACE(gfx);
                    gDPLoadSync(gfx++);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTile(gfx++, G_IM_FMT_IA, G_IM_SIZ_16b, 0, tmem, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0,
                               G_TX_CLAMP, 0, 0);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTextureImage(gfx++, G_IM_FMT_IA, G_IM_SIZ_16b, 1, data);
                    CHECK_DL_SPACE(gfx);
                    size = stride * h;
                    LOAD_BLOCK(gfx++, (size >> 1) - 1);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTile(gfx++, G_IM_FMT_IA, G_IM_SIZ_8b, stride >> 3, tmem, tile, 0, cmt, maskt, lod, cms,
                               masks, lod);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTileSize(gfx++, tile, 0, 0, (stride - 1) << 2, (h - 1) << 2);
                    data += size;
                    tmem += size >> 3;
                    stride = ((stride >> 1) + 7) & ~7;
                    h >>= 1;
                    masks--;
                    maskt--;
                    lod++;
                }
            } else {
                stride = ((tex->width >> lod) + 15) & ~15;
                for (tile = first; tile < tex->unk02 + first; tile++) {
                    s32 size;
                    CHECK_DL_SPACE(gfx);
                    gDPLoadSync(gfx++);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTextureImage(gfx++, G_IM_FMT_I, G_IM_SIZ_16b, 1, data);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTile(gfx++, G_IM_FMT_I, G_IM_SIZ_16b, 0, tmem, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0,
                               G_TX_CLAMP, 0, 0);
                    CHECK_DL_SPACE(gfx);
                    size = stride * h;
                    LOAD_BLOCK(gfx++, (size >> 2) - 1);
                    CHECK_DL_SPACE(gfx);
                    gDPPipeSync(gfx++);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTile(gfx++, G_IM_FMT_I, G_IM_SIZ_4b, stride >> 4, tmem, tile, 0, cmt, maskt, lod, cms,
                               masks, lod);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTileSize(gfx++, tile, 0, 0, (stride - 1) << 2, (h - 1) << 2);
                    data += size >> 1;
                    tmem += size >> 4;
                    stride = ((stride >> 1) + 15) & ~15;
                    h >>= 1;
                    masks--;
                    maskt--;
                    lod++;
                }
            }
            if (loadTlut) {
                CHECK_DL_SPACE(gfx);
                gDPSetTextureLUT(gfx++, G_TT_NONE);
            }
            break;
        case 2:
            if (loadTlut) {
                CHECK_DL_SPACE(gfx);
                gDPLoadSync(gfx++);
                CHECK_DL_SPACE(gfx);
                gDPSetTextureImage(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, D_main_bss_80128EFC[tex->unk0E]);
                CHECK_DL_SPACE(gfx);
                gDPTileSync(gfx++);
                CHECK_DL_SPACE(gfx);
                gDPSetTile(gfx++, 0, 0, 0, 0x100, G_TX_LOADTILE, 0, 0, 0, 0, 0, 0, 0);
                CHECK_DL_SPACE(gfx);
                gDPLoadTLUTCmd(gfx++, G_TX_LOADTILE, 255);
                CHECK_DL_SPACE(gfx);
                gDPSetTextureLUT(gfx++, G_TT_RGBA16);
            }
            stride = ((tex->width >> lod) + 7) & ~7;
            h = tex->height >> lod;
            for (tile = first; tile < tex->unk02 + first; tile++) {
                s32 size;
                CHECK_DL_SPACE(gfx);
                gDPLoadSync(gfx++);
                CHECK_DL_SPACE(gfx);
                gDPSetTile(gfx++, G_IM_FMT_CI, G_IM_SIZ_16b, 0, tmem, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0,
                           G_TX_CLAMP, 0, 0);
                CHECK_DL_SPACE(gfx);
                gDPSetTextureImage(gfx++, G_IM_FMT_CI, G_IM_SIZ_16b, 1, data);
                CHECK_DL_SPACE(gfx);
                size = stride * h;
                LOAD_BLOCK(gfx++, (size >> 1) - 1);
                CHECK_DL_SPACE(gfx);
                gDPSetTile(gfx++, G_IM_FMT_CI, G_IM_SIZ_8b, stride >> 3, tmem, tile, 0, cmt, maskt, lod, cms,
                           masks, lod);
                CHECK_DL_SPACE(gfx);
                gDPSetTileSize(gfx++, tile, 0, 0, (stride - 1) << 2, (h - 1) << 2);
                data += size;
                tmem += size >> 3;
                stride = ((stride >> 1) + 7) & ~7;
                h >>= 1;
                masks--;
                maskt--;
                lod++;
            }
            break;
        case 6:
        fmt6:
            h = tex->height >> lod;
            if (tex->unk00 & 0xC000) {
                stride = ((tex->width >> lod) + 3) & ~3;
                for (tile = first; tile < tex->unk02 + first; tile++) {
                    s32 size;
                    CHECK_DL_SPACE(gfx);
                    gDPLoadSync(gfx++);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTile(gfx++, G_IM_FMT_IA, G_IM_SIZ_16b, 0, tmem, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0,
                               G_TX_CLAMP, 0, 0);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTextureImage(gfx++, G_IM_FMT_IA, G_IM_SIZ_16b, 1, data);
                    CHECK_DL_SPACE(gfx);
                    size = stride * h;
                    LOAD_BLOCK(gfx++, size - 1);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTile(gfx++, G_IM_FMT_IA, G_IM_SIZ_16b, stride >> 2, tmem, tile, 0, cmt, maskt, lod, cms,
                               masks, lod);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTileSize(gfx++, tile, 0, 0, (stride - 1) << 2, (h - 1) << 2);
                    data += size << 1;
                    tmem += size >> 2;
                    stride = ((stride >> 1) + 3) & ~3;
                    h >>= 1;
                    masks--;
                    maskt--;
                    // original game bug, kept to match: no lod++ here, so every mip level after the first
                    // gets the first level's shift values in its SetTile

                }
            } else {
                stride = ((tex->width >> lod) + 7) & ~7;
                for (tile = first; tile < tex->unk02 + first; tile++) {
                    s32 size;
                    CHECK_DL_SPACE(gfx);
                    gDPLoadSync(gfx++);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTile(gfx++, G_IM_FMT_I, G_IM_SIZ_16b, 0, tmem, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0,
                               G_TX_CLAMP, 0, 0);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTextureImage(gfx++, G_IM_FMT_I, G_IM_SIZ_16b, 1, data);
                    CHECK_DL_SPACE(gfx);
                    size = stride * h;
                    LOAD_BLOCK(gfx++, (size >> 1) - 1);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTile(gfx++, G_IM_FMT_I, G_IM_SIZ_8b, stride >> 3, tmem, tile, 0, cmt, maskt, lod, cms,
                               masks, lod);
                    CHECK_DL_SPACE(gfx);
                    gDPSetTileSize(gfx++, tile, 0, 0, (stride - 1) << 2, (h - 1) << 2);
                    data += size;
                    tmem += size >> 3;
                    stride = ((stride >> 1) + 7) & ~7;
                    h >>= 1;
                    masks--;
                    maskt--;
                    lod++;
                }
            }
            if (loadTlut) {
                CHECK_DL_SPACE(gfx);
                gDPSetTextureLUT(gfx++, G_TT_NONE);
            }
            break;
        case 3:
            stride = ((tex->width >> lod) + 3) & ~3;
            h = tex->height >> lod;
            for (tile = first; tile < tex->unk02 + first; tile++) {
                s32 size;
                CHECK_DL_SPACE(gfx);
                gDPLoadSync(gfx++);
                CHECK_DL_SPACE(gfx);
                gDPSetTile(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 0, tmem, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0,
                           G_TX_CLAMP, 0, 0);
                CHECK_DL_SPACE(gfx);
                gDPSetTextureImage(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, data);
                CHECK_DL_SPACE(gfx);
                size = stride * h;
                LOAD_BLOCK(gfx++, size - 1);
                CHECK_DL_SPACE(gfx);
                gDPSetTile(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, stride >> 2, tmem, tile, 0, cmt, maskt, lod, cms,
                           masks, lod);
                CHECK_DL_SPACE(gfx);
                gDPSetTileSize(gfx++, tile, 0, 0, (stride - 1) << 2, (h - 1) << 2);
                data += size << 1;
                tmem += size >> 2;
                stride = ((stride >> 1) + 3) & ~3;
                h >>= 1;
                masks--;
                maskt--;
                lod++;
            }
            if (loadTlut) {
                CHECK_DL_SPACE(gfx);
                gDPSetTextureLUT(gfx++, G_TT_NONE);
            }
            break;
        case 4:
            stride = ((tex->width >> lod) + 3) & ~3;
            h = tex->height >> lod;
            for (tile = first; tile < tex->unk02 + first; tile++) {
                s32 size;
                CHECK_DL_SPACE(gfx);
                gDPLoadSync(gfx++);
                CHECK_DL_SPACE(gfx);
                gDPSetTile(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_32b, 0, tmem, G_TX_LOADTILE, 0, G_TX_CLAMP, 0, 0,
                           G_TX_CLAMP, 0, 0);
                CHECK_DL_SPACE(gfx);
                gDPSetTextureImage(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_32b, 1, data);
                CHECK_DL_SPACE(gfx);
                size = stride * h;
                LOAD_BLOCK(gfx++, size - 1);
                CHECK_DL_SPACE(gfx);
                gDPSetTile(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_32b, stride >> 2, tmem, tile, 0, cmt, maskt, lod, cms,
                           masks, lod);
                CHECK_DL_SPACE(gfx);
                gDPSetTileSize(gfx++, tile, 0, 0, (stride - 1) << 2, (h - 1) << 2);
                data += size << 1;
                tmem += size >> 2;
                stride = ((stride >> 1) + 3) & ~3;
                h >>= 1;
                masks--;
                maskt--;
                lod++;
            }
            if (loadTlut) {
                CHECK_DL_SPACE(gfx);
                gDPSetTextureLUT(gfx++, G_TT_NONE);
            }
            break;
    }
    *tmemp = tmem;
    *datap = data;
    return gfx;
}

Gfx *emitMaterialRenderStateDL(Gfx *gfx, u16 idx, u32 key, u8 *out) {
    struct D_main_bss_80128F08 *tex;
    u32 mode;
    u16 tmem;
    u8 *data;
    u8 rm;

    tex = &D_main_bss_80128F08[idx];
    tmem = 0;
    data = tex->texture_data;
    gfx = loadTextureTile(gfx, tex, 0, 0, 1, &tmem, &data);
    if (tex->unk00 & 0x1C00) {
        gfx = loadTextureTile(gfx, tex, tex->unk03, 1, 0, &tmem, &data);
    }
    CHECK_DL_SPACE(gfx);
    if (tex->unk02 >= 2) {
        gDPSetTextureLOD(gfx++, G_TL_LOD);
        mode = 4;
    } else {
        gDPSetTextureLOD(gfx++, G_TL_TILE);
        mode = 0;
    }
    if (key & 1) {
        mode |= 1;
    }
    if (tex->unk00 & 0xA000) {
        mode |= 2;
    }
    if (tex->unk00 & 0xC00) {
        mode |= 0x12;
    }
    if (key & 2) {
        mode |= 8;
    }
    if (key & 4) {
        mode |= 0x100;
    }
    CHECK_DL_SPACE(gfx);
    if (tex->unk00 & 0x4000) {
        gDPSetAlphaCompare(gfx++, G_AC_THRESHOLD);
        D_main_bss_801143A8 = 1;
        mode |= 0x40;
    } else {
        gDPSetAlphaCompare(gfx++, G_AC_NONE);
        D_main_bss_801143A8 = 0;
    }
    *out = rm = D_main_80038860[mode & 0x7F];
    if (D_main_bss_8011A908 & 0x80) {
        mode |= 0x80;
    } else {
        D_main_bss_8011A908 = rm;
        if ((rm & 0x7F) != 2) {
            if (tex->unk00 & 0x1C00) {
                mode |= 0x80;
                D_main_bss_8011A908 = 2;
                *out = 2;
            }
        } else {
            mode |= 0x80;
        }
    }
    CHECK_DL_SPACE(gfx);
    *gfx++ = D_main_80037860[(u16)mode];
    CHECK_DL_SPACE(gfx);
    gSPTexture(gfx++, 0, 0, tex->unk02 - 1, 0, G_ON);
    if (gfx + 2 >= D_main_bss_801163D4) {
        gSPLine3D(gfx, 0, 0, 0);
        gfx = allocateDisplayListBuffer();
    }
    gfx->words.w0 = 0x03820000;
    gfx->words.w1 = 0;
    ((u32 *)gfx)[2] = ((((u32)((tex->width - 1) << 9)) >> 16) << 16) | (((u32)((tex->height - 1) << 9)) >> 16);
    ((u32 *)gfx)[3] = ((((u32)((tex->width - 1) << 9)) >> 16) << 16) | (((u32)((tex->height - 1) << 9)) >> 16);
    ((u32 *)gfx)[4] = (((tex->width - 1) << 9) << 16) | (((tex->height - 1) << 9) & 0xFFFF);
    ((u32 *)gfx)[5] = (((tex->width - 1) << 9) << 16) | (((tex->height - 1) << 9) & 0xFFFF);
    return gfx + 3;
}

void resetMaterialPool(void) {
    u32 var_a0;

    for (var_a0 = 0; var_a0 < D_main_bss_80128EF0; var_a0++) {
        D_main_bss_80128F00[var_a0] = NULL;
    }

    D_main_bss_80128EF8 = D_main_bss_80128EF4;
    D_main_bss_80128EF4[0].prev = NULL;
    for (var_a0 = 1; var_a0 < 0x200; var_a0++) {
        D_main_bss_80128EF4[var_a0 - 1].next = &D_main_bss_80128EF4[var_a0];
        D_main_bss_80128EF4[var_a0].prev = &D_main_bss_80128EF4[var_a0 - 1];
    }
    D_main_bss_80128EF4[var_a0 - 1].next = NULL;
}

u8 buildMaterialFreeList(void) {
    u32 var_a0;

    for (var_a0 = 0; var_a0 < D_main_bss_80128EF0; var_a0++) {
        D_main_bss_80128F00[var_a0] = NULL;
    }

    D_main_bss_80128EF8 = D_main_bss_80128EF4;
    D_main_bss_80128EF4[0].prev = NULL;
    for (var_a0 = 1; var_a0 < 0x200; var_a0++) {
        D_main_bss_80128EF4[var_a0 - 1].next = &D_main_bss_80128EF4[var_a0];
        D_main_bss_80128EF4[var_a0].prev = &D_main_bss_80128EF4[var_a0 - 1];
    }
    D_main_bss_80128EF4[var_a0 - 1].next = NULL;
    return 1;
}

s32 createMaterialPool(void) {
    D_main_bss_80128EF4 = rs_malloc(sizeof(struct MaterialPoolEntry) * 0x200, 0x80U);
    if (D_main_bss_80128EF4 != NULL) {
        return buildMaterialFreeList();
    } else {
        return 0;
    }
}

s32 unlinkTextureMaterialList(u16 arg0) {
    struct MaterialPoolEntry *temp_s1;
    struct MaterialPoolEntry *var_s0;

    var_s0 = D_main_bss_80128F00[arg0];
    while (var_s0 != NULL) {
        temp_s1 = var_s0->next;
        heapFreeListInsert(var_s0->unk14);
        if (var_s0->prev != NULL) {
            var_s0->prev->next = var_s0->next;
        } else {
            D_main_bss_80128F00[arg0] = var_s0->next;
        }
        if (var_s0->next != NULL) {
            var_s0->next->prev = var_s0->prev;
        }
        var_s0->next = D_main_bss_80128EF8;
        if (D_main_bss_80128EF8 != NULL) {
            D_main_bss_80128EF8->prev = var_s0;
        }
        var_s0->prev = NULL;
        D_main_bss_80128EF8 = var_s0;
        var_s0 = temp_s1;
    }
    return 1;
}

void tickTextureMaterialExpiry(void) {
    u32 var_s2;
    struct MaterialPoolEntry *temp_s3;
    struct MaterialPoolEntry *var_s0;

    for(var_s2 = 0; var_s2 < D_main_bss_80128EF0; var_s2++) {
        var_s0 = D_main_bss_80128F00[var_s2];
        while (var_s0 != NULL) {
            temp_s3 = var_s0->next;
            if (var_s0->unk08 < 0x708U) {
                var_s0->unk08++;
            } else {
                heapFreeListInsert(var_s0->unk14);
                if (var_s0->prev != NULL) {
                    var_s0->prev->next = var_s0->next;
                } else {
                    D_main_bss_80128F00[var_s2] = var_s0->next;
                }
                if (var_s0->next != NULL) {
                    var_s0->next->prev = var_s0->prev;
                }
                var_s0->next = D_main_bss_80128EF8;
                if (D_main_bss_80128EF8 != NULL) {
                    D_main_bss_80128EF8->prev = var_s0;
                }
                var_s0->prev = NULL;
                D_main_bss_80128EF8 = var_s0;
            }
            var_s0 = temp_s3;
        }
    }
}

extern struct DisplayListBuffer **D_main_bss_801163FC;
extern struct DisplayListBuffer *D_main_bss_801163C8[];

inline struct MaterialPoolEntry *resetMaterialExpiryById(u16 arg0, u32 arg1) {
    struct MaterialPoolEntry *var_v1;

    if (D_main_bss_801163FC == &D_main_bss_801163C8[D_main_bss_8011A870.frameIndex]) {
        for (var_v1 = D_main_bss_80128F00[arg0]; var_v1 != NULL; var_v1 = var_v1->next) {
            if (var_v1->unk10 == (arg1 & 7)) {
                if ((((var_v1->unk0C & 0x7F) == 2) && (D_main_bss_8011A908 & 0x80)) ||
                    ((var_v1->unk0C == var_v1->unk0E) && !(D_main_bss_8011A908 & 0x80))) {
                    var_v1->unk08 = 0;
                    return var_v1;
                }
            }
        }
    }
    return NULL;
}

struct DisplayListBuffer *findAndUnlinkSmallestEntry(void) {
    u32 var_a3;
    struct MaterialPoolEntry *var_a1;
    struct MaterialPoolEntry *var_v1;

    var_a1 = NULL;
    for (var_a3 = 0; var_a3 < D_main_bss_80128EF0; var_a3++) {
        var_v1 = D_main_bss_80128F00[var_a3];
        while (var_v1 != NULL) {
            if ((var_v1->unk08 != 0) && ((var_a1 == NULL) || (var_v1->unk08 >= var_a1->unk08))) {
                var_a1 = var_v1;
            }
            var_v1 = var_v1->next;
        }
    }
    if (var_a1 != NULL) {
        if (var_a1->prev != NULL) {
            var_a1->prev->next = var_a1->next;
        } else {
            D_main_bss_80128F00[var_a1->unk0A] = var_a1->next;
        }
        if (var_a1->next != NULL) {
            var_a1->next->prev = var_a1->prev;
        }
        var_a1->prev = NULL;
        var_a1->next = D_main_bss_80128EF8;
        if (D_main_bss_80128EF8 != NULL) {
            D_main_bss_80128EF8->prev = var_a1;
        }
        D_main_bss_80128EF8 = var_a1;
        return var_a1->unk14;
    } else {
        return NULL;
    }
}

inline struct MaterialPoolEntry *popMaterialNodeIntoBucket(u16 arg0) {
    struct MaterialPoolEntry *temp_a1;

    temp_a1 = D_main_bss_80128EF8;
    if (D_main_bss_80128EF8 != NULL) {
        D_main_bss_80128EF8 = D_main_bss_80128EF8->next;
        if (D_main_bss_80128EF8 != NULL) {
            D_main_bss_80128EF8->prev = NULL;
        }
        temp_a1->next = D_main_bss_80128F00[arg0];
        if (temp_a1->next != NULL) {
            temp_a1->next->prev = temp_a1;
        }
        D_main_bss_80128F00[arg0] = temp_a1;
    }
    return temp_a1;
}

extern struct DisplayListBuffer **D_main_bss_8011A7DC;
extern struct DisplayListBuffer *D_main_bss_8011A7E0[];

Gfx *allocOrEvictMaterialNode(Gfx *gfx, u16 id, u32 key) {
    struct DisplayListBuffer *tail;
    u8 state;
    struct MaterialPoolEntry *node;
    Gfx *savedEnd;
    Gfx *dl;
    Gfx *g;
    u32 *w;

    if (D_main_bss_801163FC == &D_main_bss_801163C8[D_main_bss_8011A870.frameIndex]) {
        node = popMaterialNodeIntoBucket(id);
        if (node == NULL) {
            struct DisplayListBuffer *evicted = findAndUnlinkSmallestEntry();
            if (evicted != NULL) {
                heapFreeListInsert(evicted);
                node = popMaterialNodeIntoBucket(id);
            }
        }
        if (node != NULL) {
            savedEnd = D_main_bss_801163D4;
            D_main_bss_801163FC = &node->unk14;
            node->unk14 = NULL;
            D_main_bss_8011A7DC = &tail;
            dl = allocateDisplayListBuffer();
            g = emitMaterialRenderStateDL(dl, id, key, &node->unk0E);
            if (g >= D_main_bss_801163D4) {
                gSPLine3D(g, 0, 0, 0);
                g = allocateDisplayListBuffer();
            }
            w = (u32 *)g;
            *w++ = 0xB8000000;
            *w = 0;
            D_main_bss_801163D4 = savedEnd;
            D_main_bss_801163FC = &D_main_bss_801163C8[D_main_bss_8011A870.frameIndex];
            D_main_bss_8011A7DC = &D_main_bss_8011A7E0[D_main_bss_8011A870.frameIndex];
            node->unk0C = D_main_bss_8011A908;
            node->unk0D = D_main_bss_801143A8;
            node->unk08 = 0;
            node->unk0A = id;
            node->unk10 = key & 7;
            if (gfx >= D_main_bss_801163D4) {
                gSPLine3D(gfx, 0, 0, 0);
                gfx = allocateDisplayListBuffer();
            }
            gSPDisplayList(gfx++, dl - 1);
            return gfx;
        }
    }
    return emitMaterialRenderStateDL(gfx, id, key, &state);
}

Gfx *findOrCreateMaterial(Gfx *gfx, u16 id, u32 key) {
    struct MaterialPoolEntry *mat;

    mat = resetMaterialExpiryById(id, key);
    if (mat == NULL) {
        gfx = allocOrEvictMaterialNode(gfx, id, key);
    } else {
        if (gfx >= D_main_bss_801163D4) {
            gSPLine3D(gfx, 0, 0, 0);
            gfx = allocateDisplayListBuffer();
        }
        gSPDisplayList(gfx++, (Gfx *)mat->unk14 - 1);
        D_main_bss_8011A908 = mat->unk0C;
        D_main_bss_801143A8 = mat->unk0D;
    }
    return gfx;
}

u16 getTextureLUTFieldAt8(u16 arg0) {
    return D_main_bss_80128F08[arg0].width;
}

u16 getTextureLUTFieldAtA(u16 arg0) {
    return D_main_bss_80128F08[arg0].height;
}

s32 releaseTextureLutEntry(u16 arg0) {
    u16 var_a1;
    u16 temp_a0_2;
    u16 temp_v0_2;
    s32 ret;

    if (arg0 != 0) {
        temp_v0_2 = D_main_bss_8011A444[arg0].material_type;
        if (temp_v0_2 != 0) {
            D_main_bss_8011A444[arg0].material_type = 0;
            if (temp_v0_2 & 1) {
                temp_a0_2 = D_main_bss_8011A444[arg0].D_80128F08_index;
                for (var_a1 = 0; var_a1 < D_main_bss_8011A870.nMats; var_a1++) {
                    if (!((D_main_bss_8011A444[var_a1].material_type == 0) || (D_main_bss_8011A444[var_a1].D_80128F08_index != temp_a0_2))) return 1;
                }
                freeTextureDataSlot(temp_a0_2);
                return 1;
            }
            ret = 1;
        } else {
            ret = 0;
        }
    } else {
        ret = 0;
    }
    return ret;
}

s32 initTextureMaterialPools(void) {
    s32 var_v1;
    u16 *var_a0_2;
    u16 why, why_the_second;

    why = D_main_bss_80128EF0;
    why_the_second = D_main_bss_80128F04;
    D_main_bss_80128EF0 = why;
    D_main_bss_80128F04 = why_the_second;
    D_main_bss_80128F08 = rs_malloc(D_main_bss_80128EF0 * 9 * sizeof(struct D_main_bss_80128F08*), 0U);
    D_main_bss_80128EFC = rs_malloc(D_main_bss_80128F04 * sizeof(u16*), 0U);
    D_main_bss_80128F00 = rs_malloc(D_main_bss_80128EF0 * sizeof(struct MaterialPoolEntry*), 0U);
    for (var_v1 = 0; var_v1 < D_main_bss_80128EF0; var_v1++) {
        D_main_bss_80128F08[var_v1].unk00 = 0;
    }
    for (var_v1 = 0; var_v1 < D_main_bss_80128F04; var_v1++) {
        D_main_bss_80128EFC[var_v1] = 0;
    }
    D_main_bss_8011A7D8 = D_main_bss_8011A850;
    D_main_bss_8011A7D0 = D_main_bss_8011A854;
    buildMaterialFreeList();
    var_a0_2 = &D_main_bss_8011A870.nMats; // ???
    for (var_v1 = 1; var_v1 < *var_a0_2; var_v1++) {
        D_main_bss_8011A444[var_v1].material_type = 0;
    }
    return 1;
}

s32 getTextureDimsBySlot(u16 arg0, u16 *arg1, u16 *arg2) {
    u32 temp_a0_2;

    if (D_main_bss_8011A444[arg0].material_type & 1) {
        temp_a0_2 = D_main_bss_8011A444[arg0].D_80128F08_index;
        *arg1 = D_main_bss_80128F08[temp_a0_2].width;
        *arg2 = D_main_bss_80128F08[temp_a0_2].height;
        return 1;
    } else {
        return 0;
    }
}

struct MaterialParams {
    f32 misc_float;
    f32 one;
    u32 zero;
    u8  alwaysa;
    u8  pad[3];
}; // size 0x10

extern f32 D_main_800009F0; // 1.0f in this file's .rodata
extern struct MaterialParams *D_main_bss_801163B4;
extern u8 *D_main_bss_801143AC;

u16 parseHmtMaterials(s32 slot, struct material_entry *mat, struct texture_entry *tex, u8 arg3, u8 arg4) {
    u16 texIndex;

    if ((slot != D_main_bss_8011A870.nMats) & (slot != 0xFFFF)) {
        if (arg3 != 0) {
            mat->misc_float = D_main_800009F0;
            mat->one = D_main_800009F0;
            mat->zero = 0;
            mat->alwaysa = 0;
            mat->material_type = 2;
        }
        if (tex != NULL) {
            texIndex = loadTextureToMemory(tex->pixel_offsets, tex->plte_offset, tex->width, tex->height,
                                           tex->flags_type, tex->one, tex->bit_depth,
                                           arg4 ? D_main_bss_8011A444[slot].D_80128F08_index : 0xFFFF,
                                           &tex->transparency_color, tex->texture_name_offset);
            if (texIndex == 0xFFFF) {
                return 0xFFFF;
            }
            mat->texture_index = texIndex;
            mat->material_type |= 1;
        }
        if (D_main_bss_801163B4 != NULL) {
            D_main_bss_801163B4[slot] = *(struct MaterialParams *)&mat->misc_float;
        }
        if (D_main_bss_801143AC != NULL) {
            rs_strncpy(D_main_bss_801143AC + slot * 16, (u8 *)mat->material_name, 16);
        }
        D_main_bss_8011A444[slot].material_type = mat->material_type;
        D_main_bss_8011A444[slot].D_80128F08_index = mat->texture_index;
        return slot;
    }
    return 0xFFFF;
}

u16 registerHmtTextureInTable(struct material_entry *arg0, struct texture_entry *arg1, u8 arg2) {
    s32 var_a0;
    struct D_main_bss_8011A444 *var_v1;

    for (var_a0 = 0; var_a0 < D_main_bss_8011A870.nMats; var_a0++) {
        var_v1 = &D_main_bss_8011A444[var_a0];
        if (var_v1->material_type == 0) break;
    }
    return parseHmtMaterials(var_a0, arg0, arg1, arg2, 0U);
}

struct TexDims {
    s16 width;
    s16 height;
};

u16 findMatchingTextureRecursive(u16 slot, struct material_entry *mat, struct texture_entry *tex, u8 arg3) {
    struct TexDims dims;
    u16 type;
    u16 w, h;
    u32 fmt;

    type = D_main_bss_8011A444[slot].material_type;
    if (type == 0) {
        return 0xFFFF;
    }
    if (type & 1) {
        if (tex != NULL) {
            w = D_main_bss_80128F08[D_main_bss_8011A444[slot].D_80128F08_index].width;
            h = D_main_bss_80128F08[D_main_bss_8011A444[slot].D_80128F08_index].height;
            dims.width = w;
            dims.height = h;
            if (dims.width == (s16)tex->width && dims.height == (s16)tex->height) {
                fmt = tex->flags_type;
                if (fmt == decodeRdpFormatFlags(D_main_bss_80128F08[D_main_bss_8011A444[slot].D_80128F08_index].unk00)) {
                    return parseHmtMaterials(slot, mat, tex, arg3, 1);
                }
            }
        }
    } else if (tex == NULL) {
        return parseHmtMaterials(slot, mat, tex, arg3, 0);
    }
    if ((u8)releaseTextureLutEntry(slot) == 0) {
        return 0xFFFF;
    }
    return parseHmtMaterials(slot, mat, tex, arg3, 0);
}


u16 findTextureByName(char *arg0) {
    u16 i;
    u16 type;

    for (i = 0; i < D_main_bss_8011A870.nMats; i++) {
        type = D_main_bss_8011A444[i].material_type;
        if (type != 0) {
            if (D_main_bss_801143AC != NULL) {
                if (type & 2) {
                    if (rs_strncmp(D_main_bss_801143AC + i * 16, (u8 *)arg0, 16) == 0) {
                        return i;
                    }
                } else {
                    if (rs_strncmp(D_main_bss_80128F08[D_main_bss_8011A444[i].D_80128F08_index].texture_name, (u8 *)arg0, 16) == 0) {
                        return i;
                    }
                }
            } else if (type & 1) {
                if (rs_strncmp(D_main_bss_80128F08[D_main_bss_8011A444[i].D_80128F08_index].texture_name, (u8 *)arg0, 16) == 0) {
                    return i;
                }
            }
        }
    }
    return 0xFFFF;
}

s32 copyTextureDescriptorWithData(u16 arg0, struct TextureDescriptor *arg1, u8 **arg2) {
    u16 idx;

    if (D_main_bss_8011A444[arg0].material_type & 1) {
        idx = D_main_bss_8011A444[arg0].D_80128F08_index;
        arg1->id = arg0;
        arg1->size = D_main_bss_80128F08[idx].texture_size;
        arg1->data = D_main_bss_80128F08[idx].texture_data;
        arg1->unk06 = *(struct TexBytes4 *)&D_main_bss_80128F08[idx].unk04;
        arg1->format = decodeRdpFormatFlags(D_main_bss_80128F08[idx].unk00);
        if (*arg2 == NULL) {
            *arg2 = rs_malloc(arg1->size, 0);
            if (*arg2 == NULL) {
                return 0;
            }
            arg1->ownsData = 1;
        } else {
            arg1->ownsData = 0;
        }
        memcpy(arg2, arg1->data, arg1->size);
        return 1;
    }
    return 0;
}

s32 fillTextureDescriptorNoCopy(u16 arg0, struct TextureDescriptor *arg1) {
    u16 idx;

    if (D_main_bss_8011A444[arg0].material_type & 1) {
        idx = D_main_bss_8011A444[arg0].D_80128F08_index;
        arg1->id = arg0;
        arg1->size = D_main_bss_80128F08[idx].texture_size;
        arg1->data = D_main_bss_80128F08[idx].texture_data;
        arg1->unk06 = *(struct TexBytes4 *)&D_main_bss_80128F08[idx].unk04;
        arg1->format = decodeRdpFormatFlags(D_main_bss_80128F08[idx].unk00);
        arg1->ownsData = 0;
        return 1;
    }
    return 0;
}


s32 loadAndDecodeTexture(struct TextureDescriptor *desc, u8 **buf, u8 *arg2, u8 *pal) {
    u16 fmt;
    s16 idx;
    u16 width;
    u16 height;
    u8 lod;
    u8 *next;
    u8 *data;

    if (*buf == NULL) {
        *buf = rs_malloc(desc->size, 0);
        if (*buf == NULL) {
            return 0;
        }
        desc->ownsData = 1;
    } else {
        desc->ownsData = 0;
    }
    idx = D_main_bss_8011A444[desc->id].D_80128F08_index;
    data = *buf;
    fmt = desc->format;
    lod = D_main_bss_80128F08[idx].unk03;
    width = D_main_bss_80128F08[idx].width;
    height = D_main_bss_80128F08[idx].height;
    next = parseImageFile(data, fmt, width, height, D_main_bss_80128F08[idx].unk02, arg2, &desc->unk06);
    if (fmt & 0x800) {
        parseImageFile(next, 4, width >> lod, height >> lod, 1, arg2 + 4, NULL);
    } else if (fmt & 0x400) {
        parseImageFile(next, 5, width >> lod, height >> lod, 1, arg2 + 4, NULL);
    }
    allocTextureTlutBlock(D_main_bss_80128F08[idx].unk0E, pal, desc->format, (u8 *)&desc->unk06);
    return 1;
}

s32 uploadTextureDescriptorData(struct TextureDescriptor *arg0, u8 *arg1) {
    if (D_main_bss_8011A444[arg0->id].material_type & 1) {
        memcpy(arg0->data, arg1, arg0->size);
        if (arg0->ownsData & 1) {
            rs_free(arg1);
        }
        return 1;
    }
    return 0;
}

u8 *getTextureDataByMaterialId(u16 arg0) {
    return D_main_bss_80128F08[D_main_bss_8011A444[arg0].D_80128F08_index].texture_data;
}

s32 returnOne_80023334(u16 arg0, void *arg1) {
    return 1;
}

u16 *getTextureTlutEntry(u16 arg0) {
    return D_main_bss_80128EFC[arg0];
}

s32 returnOne_8002335C(u16 arg0, void *arg1) {
    return 1;
}

u16 getTextureAttrBySlot(u16 arg0) {
    if (D_main_bss_8011A444[arg0].material_type & 1) {
        return D_main_bss_80128F08[D_main_bss_8011A444[arg0].D_80128F08_index].unk0E;
    } else {
        return 0xFFFF;
    }
}

u16 texPackTlutAtAllocSlot(u8 *src, u8 fmt, u8 alpha, u8 *trans) {
    u16 flags;

    flags = fmt != 0x10;
    if (trans != NULL) {
        flags |= 0x4000;
    }
    if (alpha != 0) {
        flags |= 0x8000;
    }
    return allocTextureTlutBlock(0xFFFF, src, flags, trans);
}

u16 texPackTlutSlotOrAlloc(u16 slot, u8 *src, u8 fmt, u8 alpha, u8 *trans) {
    u16 flags;

    flags = fmt != 0x10;
    if (trans != NULL) {
        flags |= 0x4000;
    }
    if (alpha != 0) {
        flags |= 0x8000;
    }
    return allocTextureTlutBlock(slot, src, flags, trans);
}

s32 texPackTlutAtIndex(u16 arg0, u8 *arg1, u8 arg2, u8 arg3, u8 arg4, u8 *arg5) {
    u8 *src;
    u16 flags;
    u16 t;

    t = (arg5 != NULL) ? 0x4000 : 0;
    flags = t;
    if (arg4 != 0) {
        src = arg1 + arg2 * 4;
        flags = t | 0x8000;
    } else {
        src = arg1 + arg2 * 3;
    }
    packTlutEntriesRgba5551(&D_main_bss_80128EFC[arg0][arg2], flags, src, arg3, arg5);
    return 1;
}

s32 unpackTlutToRgbaBytes(u16 arg0, u8 *arg1, u8 arg2, u8 arg3, u8 arg4) {
    s32 var_a2;
    u16 *temp_v0;
    u32 temp_a0;
    u8 temp_v0_2;
    u8 *why;
    u16 huh, wtf;

    temp_v0 = &D_main_bss_80128EFC[arg0][arg2];
    if (arg4 != 0) {
        for (var_a2 =0; var_a2 < arg3; var_a2++) {
            temp_a0 = temp_v0[var_a2];
            temp_v0_2 = temp_a0 >> 0xB;
            *arg1++ = (temp_v0_2 << 3) | (temp_v0_2 >> 2);

            temp_v0_2 = (temp_a0 >> 6) & 0x1F;
            *arg1++ = (temp_v0_2 << 3) | (temp_v0_2 >> 2);

            temp_a0 >>= 1;
            temp_a0 &= 0x1F;
            temp_v0_2 = temp_a0 << 3;
            temp_a0 >>= 2;
            *arg1++ = temp_v0_2 | temp_a0;

            why = arg1++;
            huh = temp_v0[var_a2];
            wtf = huh;
            wtf &= 1;
            *why = -wtf;
        }
    } else {
        for (var_a2 =0; var_a2 < arg3; var_a2++) {
            temp_a0 = temp_v0[var_a2];
            temp_v0_2 = temp_a0 >> 0xB;
            *arg1++ = (temp_v0_2 << 3) | (temp_v0_2 >> 2);

            temp_v0_2 = (temp_a0 >> 6) & 0x1F;
            *arg1++ = (temp_v0_2 << 3) | (temp_v0_2 >> 2);

            temp_a0 >>= 1;
            temp_a0 &= 0x1F;
            temp_v0_2 = temp_a0 << 3;
            temp_a0 >>= 2;
            *arg1++ = temp_v0_2 | temp_a0;
        }
    }
    return 1;
}

s32 shiftTlutEntryWithinChunk(u16 arg0, u8 arg1, u8 arg2, s8 arg3) {
    u16 blah;
    u16 var_a3;
    u16 *temp_a0;

    temp_a0 = D_main_bss_80128EFC[arg0];
    if (arg3 < 0) {
        blah = temp_a0[arg1];
        for (var_a3 = arg1 + 1; var_a3 < arg1 + arg2; var_a3++) {
            temp_a0[var_a3 - 1] = temp_a0[var_a3];
        }
        temp_a0[var_a3 - 1] = blah;
    } else {
        // ???
        blah = temp_a0[var_a3 = (arg1 + arg2) - 1];
        for (; var_a3 > arg1; var_a3--) {
            temp_a0[var_a3] = temp_a0[var_a3 - 1];
        }
        temp_a0[var_a3] = blah;
    }
    return 1;
}

s32 getLoadedTextureCount(void) {
    return D_main_bss_8011A7D0 - D_main_bss_8011A7D8;
}

INCLUDE_ASM("asm/nonmatchings/main/texture_loader", fake_func_80023968);

INCLUDE_RODATA("asm/nonmatchings/main/texture_loader", D_main_800009F0);
