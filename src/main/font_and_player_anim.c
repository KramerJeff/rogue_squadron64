#include "common.h"

#include "PR/os.h"

#include "font.h"
#include "main/main_heap.h"
#include "main/string_utils.h"
#include "main/asset_dma_manifest.h"
#include "main/192E0.h"
#include "main/texture_loader.h"
#include "main/bss_80130BD0.h"
#define resolvePlayerAnimChannelKeyValue resolvePlayerAnimChannelKeyValue_hdr
#include "main/font_and_player_anim.h"
#undef resolvePlayerAnimChannelKeyValue
#include "main/lookup_tables_asset_load.h"

s8  D_main_bss_80139960;
u8  bss_pad0_61FC0;
s16 D_main_bss_80139962;
s16 D_main_bss_80139964;
u16 bss_pad1_61FC0;
s16 (*D_main_bss_80139968)(s16);
u16 D_main_bss_80139970[6];
u16 D_main_bss_80139980[6];

int sprintf(char *, const char *, ...);
extern struct material_entry D_main_8003B6BC;
extern struct texture_entry D_main_8003B6E4;

static inline void buildCharLookupTable(u8 arg0) {
    struct someFontThing *font;
    u32 c;
    u32 i;
    u8 v;

    font = D_main_8009FC10[arg0];
    font->unk020 = rs_malloc(0x100, 0);
    for (c = 0; c < 0x100; c++) {
        v = 0xFF;
        if (c - 1 < 6) {
            v = 0;
        } else {
            for (i = 0; i < font->symbolCount; i++) {
                if (font->symbolList[i] == c) {
                    v = i;
                    break;
                }
            }
        }
        font->unk020[c] = v;
    }
}

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B410);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B414);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strMGold);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strMSilver);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strMBronze);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strYellowBnt);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strItalic35);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B450);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strNormal10);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B494);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B4DC);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strStarwars50);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B520);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strSubtitle8);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B594);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strSubtitle20);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B5E0);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strHatten13);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B624);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strCredits);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B664);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B6BC);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B6E0);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B6E4);

void loadCharTextureSet(u32 arg0, u16 arg1, u16 arg2, u16 arg3) {
    char sp18[0x40];
    struct material_entry mat;
    struct texture_entry tex;
    void *bufs[8];
    char suffix[8];
    u8 n;
    s32 size;
    struct someFontThing *font;
    u32 i;
    u32 k;
    u32 div;
    void *handle;
    u16 w;
    u16 r;
    struct ui_element_mk2 *e;

    n = 0;
    mat = D_main_8003B6BC;
    tex = D_main_8003B6E4;
    font = D_main_8009FC10[arg1];
    buildCharLookupTable(arg1);
    font->unk028 = rs_malloc(font->symbolCount * 2, 0);
    font->unk024 = rs_malloc(font->symbolCount * 2, 0);
    for (i = 0; i < 8; i++) {
        bufs[i] = NULL;
    }
    for (i = 0; i < font->unk01D; i++) {
        suffix[0] = 0;
        if (i != 0) {
            sprintf(suffix, "_mm%ld", i);
        }
        sprintf(sp18, "fonts/%s%s", font->fontName, suffix);
        size = get_asset_size_extra(-1, sp18);
        if (size == -1) {
            break;
        }
        if (size == 0) {
            break;
        }
        bufs[i] = rs_malloc(size, 0);
        handle = (void *)findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, sp18, 0);
        setupAssetDma(D_main_bss_80138920, NULL, handle, 0, size, bufs[i]);
        teardownAssetDma(D_main_bss_80138920, handle);
        n = i + 1;
    }
    tex.transparency_color.r = ((struct partial_image_header *)bufs[0])->transparency_color.r;
    tex.transparency_color.g = ((struct partial_image_header *)bufs[0])->transparency_color.g;
    tex.transparency_color.b = ((struct partial_image_header *)bufs[0])->transparency_color.b;
    tex.height = font->unk006;
    tex.texture_name_offset[0] = font->unk0F8;
    mat.material_name[0] = font->unk0F8;
    for (i = 0; i < font->symbolCount; i++) {
        mat.material_name[1] = font->symbolList[i];
        tex.texture_name_offset[1] = font->symbolList[i];
        for (k = 0; k < n; k++) {
            div = 1U << k;
            tex.pixel_offsets[k] = (u8 *)bufs[k] + sizeof(struct partial_image_header) +
                (((((u16)font->unk002 / div) + 1) >> 1) * (u16)font->unk004 / div) * i;
        }
        if (n == 1 && arg1 != 3) {
            w = font->unk018[i];
            if (arg1 == 0 || arg1 == 5) {
                w += 3;
                if ((u16)font->unk002 < w) {
                    w = font->unk002;
                }
            }
            w = (w + 1) & 0xFFFE;
            for (r = 0; r < (u16)font->unk006; r++) {
                zmemcpy((u8 *)tex.pixel_offsets[0] + (r * w) / 2, (u8 *)tex.pixel_offsets[0] + (r * (u16)font->unk002) / 2, w / 2);
            }
            tex.width = w;
        } else {
            tex.width = font->unk002;
        }
        tex.one = n;
        if (font->unk01F == 1) {
            mat.material_name[2] = 'S';
            tex.texture_name_offset[2] = 'S';
            tex.flags_type = 0x4004;
            font->unk028[i] = registerHmtTextureInTable(&mat, &tex, 0);
        } else {
            font->unk028[i] = 0xFFFF;
        }
        if (font->unk01E == 1) {
            mat.material_name[2] = 'A';
            tex.texture_name_offset[2] = 'A';
            tex.flags_type = 0x2004;
            font->unk024[i] = registerHmtTextureInTable(&mat, &tex, 0);
        } else {
            font->unk024[i] = 0xFFFF;
        }
    }
    for (i = 0; i < 8; i++) {
        if (bufs[i] != NULL) {
            rs_free(bufs[i]);
            bufs[i] = NULL;
        }
    }
    for (i = 0; i < 0x14; i++) {
        font->unk084[i] = 1;
        font->unk034[i] = NULL;
    }
    for (i = 0; i < arg2; i++) {
        font->unk034[i] = rs_malloc(sizeof(struct ui_element), 0);
    }
    for (i = 0; i < arg2; i++) {
        e = font->unk034[i];
        rs_memset((u8 *)e, 0, sizeof(struct ui_element));
        e->unknown0A = 1;
        e->texture_count = 1;
        e->width_scale = 1.0f;
        e->height_scale = 1.0f;
        e->flags = 0x12;
        e->rgba.r = 0xFF;
        e->rgba.g = 0xFF;
        e->rgba.b = 0xFF;
        e->rgba.a = 0xFF;
    }
    font->unk02C = arg2;
    font->unk030 = 0;
    font->unk0F4 = (struct some_ui_list_root *)arg0;
    font->unk0FC = NULL;
    *(u16 *)&font->unk0E8 = arg3;
    font->unk0EC = rs_malloc((arg3 * sizeof(struct xy_offset)) * arg2, 0);
    font->unk0F0 = rs_malloc((arg3 * sizeof(u16)) * arg2, 0);
    font->unk102 = font->unk01F;
}

extern char *D_main_8009ED70[];
extern char D_main_8003B6E0[]; /* "___" */
extern char D_main_8003B730[]; /* "fonts/%s" */

void loadFontAsset(u8 arg0) {
    char sp10[0x40];
    struct material_entry sp50;
    struct texture_entry sp78;
    u32 var_s2;
    struct partial_image_header *temp_v0;

    sp50 = D_main_8003B6BC;
    rs_memset((u8 *)&sp78, 0U, 0x34U);
    sp78.texture_name_offset = D_main_8003B6E0;
    sp78.one = 1;
    for (var_s2 = 0; var_s2 < 6; var_s2++) {
        sprintf(sp10, D_main_8003B730, D_main_8009ED70[var_s2]);
        temp_v0 = load_asset(sp10);
        sp78.transparency_color.r = temp_v0->transparency_color.r;
        sp78.transparency_color.g = temp_v0->transparency_color.g;
        sp78.transparency_color.b = temp_v0->transparency_color.b;
        sp78.width = temp_v0->image_pixel_width;
        sp78.height = temp_v0->image_pixel_height;
        sp78.texture_name_offset[0] = 'X';
        sp78.texture_name_offset[1] = '0' + var_s2;
        sp50.material_name[0] = 'X';
        sp50.material_name[1] = '0' + var_s2;
        sp50.material_name[2] = 'A';
        sp78.pixel_offsets[0] = (u8 *)temp_v0 + sizeof(struct partial_image_header);
        sp78.texture_name_offset[2] = 'A';
        sp78.flags_type = 0x8002;
        D_main_bss_80139980[var_s2] = registerHmtTextureInTable(&sp50, &sp78, 0U);
        if (arg0 == 0) {
            sp50.material_name[2] = 'S';
            sp78.texture_name_offset[2] = 'S';
            sp78.flags_type = 0x4002;
            D_main_bss_80139970[var_s2] = registerHmtTextureInTable(&sp50, &sp78, 0U);
        } else {
            D_main_bss_80139970[var_s2] = D_main_bss_80139980[var_s2];
        }
        rs_free(temp_v0);
    }
}

void activateAnimationKeyframe(u16 arg0, u16 arg1, u8 arg2) {
    u32 temp_s0;
    u32 var_a0;
    u32 var_t2;
    struct ui_element_mk2 *temp_a1;
    struct someFontThing *temp_s1;

    temp_s1 = D_main_8009FC10[arg0];
    if (temp_s1->unk030 & (1 << arg1)) {
        if ((arg2 == 0xFF) && (temp_s1->unk01F == 0)) {
            arg2 = 0xFE;
        }
        temp_a1 = getPlayerSlotFieldAt34(arg0, arg1);
        if (arg2 == 0xFF) {
            if (temp_s1->unk084[arg1] == 0) {
                for (var_t2 = 0; var_t2 < temp_a1->texture_count; var_t2++) {
                    for (var_a0 = 0; var_a0 < temp_s1->symbolCount; var_a0++) {
                        if (temp_a1->texture_id_pointer[var_t2] == temp_s1->unk024[var_a0]) {
                            temp_a1->texture_id_pointer[var_t2] = temp_s1->unk028[var_a0];
                            break;
                        }
                    }
                    for (var_a0 = 0; var_a0 < 6; var_a0++) {
                        if (temp_a1->texture_id_pointer[var_t2] == D_main_bss_80139980[var_a0]) {
                            temp_a1->texture_id_pointer[var_t2] = D_main_bss_80139970[var_a0];
                            break;
                        }
                    }
                }
                temp_s1->unk084[arg1] = 1;
            }
            temp_a1->flags &= ~1;
        } else {
            if (temp_s1->unk084[arg1] != 0) {
                for (var_t2 = 0; var_t2 < temp_a1->texture_count; var_t2++) {
                    for (var_a0 = 0; var_a0 < temp_s1->symbolCount; var_a0++) {
                        if (temp_a1->texture_id_pointer[var_t2] == temp_s1->unk028[var_a0]) {
                            temp_a1->texture_id_pointer[var_t2] = temp_s1->unk024[var_a0];
                            break;
                        }
                    }
                    for (var_a0 = 0; var_a0 < 6; var_a0++) {
                        if (temp_a1->texture_id_pointer[var_t2] == D_main_bss_80139970[var_a0]) {
                            temp_a1->texture_id_pointer[var_t2] = D_main_bss_80139980[var_a0];
                            break;
                        }
                    }
                }
                temp_s1->unk084[arg1] = 0;
            }
            temp_a1->flags |= 1;
        }
        temp_a1->rgba.a = arg2;
        if (temp_s1->unk0F4 != NULL) {
            temp_s0 = 0;
            if (temp_a1->rgba.a) {
                temp_s0 = temp_a1->texture_count > 0;
            }
            setLookupEntryField5ByKey(temp_s1->unk0F4, temp_a1, temp_s0);
        }
    }
}

// TODO: D_main_8003B730 ("fonts/%s") is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003B730\n"
        "D_main_8003B730:\n"
        ".word 0x666F6E74\n"
        ".word 0x732F2573\n"
        ".word 0x00000000\n"
        ".section .text\n");

f32 samplePlayerAnimChannel(u16 arg0, u16 arg1, f32 arg2) {
    s16 temp_a0;
    s16 var_s2;
    s16 var_s3;
    s16 var_s4;
    f32 midx;
    f32 midy;
    f32 temp_ft1;
    struct someFontThing *temp_s6;
    struct ui_element_mk2 *temp_s1;

    var_s4 = 0x2710;
    temp_s6 = D_main_8009FC10[arg0];
    var_s3 = -0x2710;
    temp_s1 = temp_s6->unk034[arg1];
    for (var_s2 = 0; var_s2 < temp_s1->texture_count; var_s2++) {
        temp_a0 = temp_s1->xy_offset_pointer[var_s2].x + resolvePlayerAnimChannelKeyValue(arg0, temp_s1->texture_id_pointer[var_s2]);
        if (temp_a0 > var_s3) {
            var_s3 = temp_a0;
        }
        if (temp_s1->xy_offset_pointer[var_s2].x < var_s4) {
            var_s4 = temp_s1->xy_offset_pointer[var_s2].x;
        }
    }
    midx = (var_s3 - var_s4) * 0.5f;
    temp_ft1 = 1.0f - arg2;
    midy = temp_ft1 * (f32)((temp_s1->xy_offset_pointer[temp_s1->texture_count - 1].y + (u16)temp_s6->unk006) - temp_s1->xy_offset_pointer[0].y);
    temp_s1->width_scale = arg2;
    temp_s1->height_scale = arg2;
    temp_s1->xpos = temp_s6->unk098[arg1].x + (temp_ft1 * ((var_s3 - var_s4) * 0.5f + var_s4));
    temp_s1->ypos = temp_s6->unk098[arg1].y + midy * 0.5f;
    return midy * 0.5f;
}

extern s8 D_main_8009ED88[];
extern struct xy_offset D_main_8009ED90[];

/* Printable-glyph path of measurePlayerSlotTextLayout, inlined there. */
static inline void placeFontGlyph(struct someFontThing *font, u16 *ids, struct xy_offset *pos, s16 x, s16 y, s32 c) {
    u16 *tbl;

    tbl = (font->unk102 != 0) ? font->unk028 : font->unk024;
    *ids++ = tbl[c];
    pos->x = x;
    pos->y = y;
}

static inline s32 glyphAdvance(struct someFontThing *font, s32 x, u8 c) {
    s32 w = ((*(u8 *)&font->unk014 != 0) ? (u16)font->unk002 : (c + font->unk018)[0]) + font->unk008;

    return x + w;
}

void measurePlayerSlotTextLayout(u16 arg0, struct ui_element_mk2 *arg1, u16 arg2, char *arg3, s16 arg4, s16 arg5) {
    struct someFontThing *font;
    struct xy_offset *pos;
    u32 count;
    u16 *ids;
    s16 y;
    u8 tab;
    struct xy_offset *posBase;
    u16 *idsBase;
    s16 x;
    u8 c;
    s32 g;
    s32 i;
    s16 j;
    s16 k;
    s16 w;
    s32 d;
    char *str;

    tab = 0;
    y = 0;
    count = 0;
    font = D_main_8009FC10[arg0];
    idsBase = arg1->texture_id_pointer;
    posBase = arg1->xy_offset_pointer;
    x = invokeMenuOverlayHeaderCallback(0);
    str = arg3;
    ids = idsBase;
    pos = posBase;
    while (1) {
        c = *str++;
        switch (c) {
            case 0:
                goto end;
            case ' ':
                x += (s8)font->unk01C + (font->unk002 + font->unk008);
                continue;
            case '\t':
                if (font->unk0FC != NULL) {
                    x = ((s16 *)font->unk0FC)[tab];
                    if (tab < *(s16 *)&font->unk100 - 1) {
                        tab++;
                    }
                }
                continue;
            case '~':
                y++;
                x = invokeMenuOverlayHeaderCallback(y);
                tab = 0;
                continue;
            case '\n':
                tab = 0;
                y += font->unk004 + font->unk00A;
                x = invokeMenuOverlayHeaderCallback(y);
                continue;
        }
        if (c >= 0x20) {
            c = font->unk020[c];
            g = c;
            if (g == 0xFF) {
                goto advance;
            }
            placeFontGlyph(font, ids, pos, x, y, g);
            x = glyphAdvance(font, x, c);
        } else if (c >= 7) {
        advance:
            x += font->unk002 + font->unk008;
            continue;
        } else {
            *ids = D_main_bss_80139970[c - 1];
            pos->x = x + D_main_8009ED90[c - 1].x;
            pos->y = y + D_main_8009ED90[c - 1].y;
            x += D_main_8009ED88[c - 1] + font->unk008;
        }
        pos++;
        ids++;
        count++;
        if ((D_main_bss_80139960 & 4) && x > D_main_bss_80139964) {
            while (1) {
                str--;
                c = *str;
                if (font->unk020[c] != 0xFF) {
                    pos--;
                    ids--;
                    count--;
                }
                if (c == ' ') {
                    *str = '\n';
                    break;
                }
            }
        }
    }
end:
    arg1->texture_count = count;
    arg1->xpos = arg4;
    arg1->ypos = arg5;
    if (D_main_bss_80139960 & 0x12) {
        for (i = 0; i < count; i = j) {
            for (j = i; j < count;) {
                if (j++ < count - 1 && posBase[j].x <= posBase[j - 1].x) {
                    break;
                }
            }
            w = posBase[j - 1].x + resolvePlayerAnimChannelKeyValue(arg0, idsBase[j - 1]);
            for (k = i; k < j; k++) {
                d = D_main_bss_80139962 - w;
                posBase[k].x += (D_main_bss_80139960 & 2) ? d / 2 : d;
            }
        }
    }
}

void measurePlayerSlotTextLayout(u16,struct ui_element_mk2 *, u16, char *, s16, s16);

/* Body of setPlayerSlotAnimationFlag, which is defined later but inlined into the
   startPlayerSlotAnimationChannel* functions. */
static inline struct ui_element_mk2 *setPlayerSlotAnimationFlagInline(u16 arg0, char *arg1, u16 arg2, s16 arg3, s16 arg4) {
    struct someFontThing *temp_s0;
    struct ui_element_mk2 *temp_s1;

    temp_s0 = D_main_8009FC10[arg0];
    temp_s0->unk030 |= 1 << arg2;
    temp_s0->unk084[arg2] = temp_s0->unk01F;
    temp_s1 = temp_s0->unk034[arg2];
    temp_s1->xy_offset_pointer = (struct xy_offset *)temp_s0->unk0EC + *(u16 *)&temp_s0->unk0E8 * arg2;
    temp_s1->texture_id_pointer = (u16 *)temp_s0->unk0F0 + *(u16 *)&temp_s0->unk0E8 * arg2;
    measurePlayerSlotTextLayout(arg0, temp_s1, *(u16 *)&temp_s0->unk0E8, arg1, arg3, arg4);
    if (temp_s0->unk0F4 != NULL) {
        setLookupEntryField5ByKey(temp_s0->unk0F4, temp_s0->unk034[arg2], temp_s1->texture_count != 0);
    }
    if (temp_s0->unk01F == 0) {
        temp_s1->flags |= 1;
    }
    temp_s0->unk098[arg2].x = arg3;
    temp_s0->unk098[arg2].y = arg4;
    return temp_s0->unk034[arg2];
}

/* 0x18-byte two-channel cross-fade state (startPlayerSlotAnimationChannelExt) */
struct AnimPhaseState {
    u8 unk0;
    s8 unk1;
    u8 pad2[2];
    f32 unk4;
    u8 unk8;
    u8 unk9;
    u16 unkA;
    u16 unkC;
    u8 unkE;
    u8 padF;
    char *unk10;
    struct some_ui_list_root *unk14;
};

/* 0x458-byte animated channel (initPlayerSlotAnimationChannelFull) */
struct AnimChannelFull {
    struct ui_element elem;            /* 0x000 */
    f32 unk30;                         /* 0x030 reveal / scroll timer */
    f32 unk34;                         /* 0x034 cursor blink timer */
    f32 unk38;                         /* 0x038 scale */
    u8 unk3C;                          /* 0x03C font slot */
    u8 unk3D;                          /* 0x03D channel */
    u16 unk3E;                         /* 0x03E glyphs revealed */
    u16 unk40;                         /* 0x040 */
    u16 unk42;                         /* 0x042 */
    s16 unk44;                         /* 0x044 glyph count */
    u8 unk46;                          /* 0x046 glyphs per second */
    u8 unk47;                          /* 0x047 */
    u8 unk48;                          /* 0x048 alpha */
    u8 pad49;                          /* 0x049 */
    struct xy_offset unk4A[256];       /* 0x04A */
    u8 pad44A[2];                      /* 0x44A */
    struct ui_element_mk2 *unk44C;     /* 0x44C */
    struct some_ui_list_root *unk450;  /* 0x450 */
    u8 unk454;                         /* 0x454 */
    u8 unk455;                         /* 0x455 */
    u8 unk456;                         /* 0x456 */
};


struct AnimPhaseState *startPlayerSlotAnimationChannelExt(u16 arg0, char *arg1, u16 arg2, u16 arg3, s16 arg4, s16 arg5) {
    struct someFontThing *temp_s2;
    struct AnimPhaseState *temp_v0;

    temp_s2 = D_main_8009FC10[arg0];
    setPlayerSlotAnimationFlagInline(arg0, arg1, arg3, arg4, arg5);
    setPlayerSlotAnimationFlagInline(arg0, arg1, arg3 + 1, arg4, arg5);
    temp_v0 = rs_malloc(sizeof(struct AnimPhaseState), 0);
    temp_v0->unk0 = 0;
    temp_v0->unk1 = 0;
    temp_v0->unk4 = 0;
    temp_v0->unk8 = arg0;
    temp_v0->unk9 = arg3;
    temp_v0->unkA = arg4;
    temp_v0->unkC = arg5;
    temp_v0->unkE = arg2;
    temp_v0->unk10 = arg1;
    temp_v0->unk14 = temp_s2->unk0F4;
    advancePlayerAnimationPhase(temp_v0, 1.0f, 0.0f);
    return temp_v0;
}

u8 startPlayerSlotAnimationChannel(struct AnimPhaseState *arg0, char *arg1) {
    arg0->unk0 = 1 - arg0->unk0;
    setPlayerSlotAnimationFlagInline(arg0->unk8, arg1, arg0->unk0 + arg0->unk9, arg0->unkA, arg0->unkC);
    setPlayerSlotAnimationFlagInline(arg0->unk8, arg0->unk10, arg0->unk9 - (arg0->unk0 - 1), arg0->unkA, arg0->unkC);
    if (arg0->unk1 != 0) {
        arg0->unk4 = (arg0->unk1 != -1) ? 255.0f : 0.0f;
    }
    arg0->unk1 = (arg0->unk4 == 255.0f) ? -1 : 1;
    arg0->unk10 = arg1;
    return arg0->unk0 + arg0->unk9;
}


void advancePlayerAnimationPhase(struct AnimPhaseState *arg0, f32 arg1, f32 arg2) {
    if (arg0->unk1 != 0) {
        arg0->unk4 += (f32)(arg0->unk1 * arg0->unkE) * arg2 * 30.0f;
        if (arg0->unk4 < 0.0f || 255.0f < arg0->unk4) {
            arg0->unk1 = 0;
            if (arg0->unk4 < 0.0f) {
                arg0->unk4 = 0.0f;
            }
            if (255.0f < arg0->unk4) {
                arg0->unk4 = 255.0f;
            }
        }
    }
    activateAnimationKeyframe(arg0->unk8, arg0->unk9, arg1 * (255.0f - arg0->unk4));
    activateAnimationKeyframe(arg0->unk8, arg0->unk9 + 1, arg1 * arg0->unk4);
}

extern char D_main_8003B764[]; /* "" */

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B764);

struct AnimChannelFull *initPlayerSlotAnimationChannelFull(u16 arg0, s8 arg1, u16 arg2, s16 arg3, s16 arg4, u8 arg5, f32 arg6) {
    struct someFontThing *temp_s7;
    struct AnimChannelFull *temp_v0;

    temp_s7 = D_main_8009FC10[arg0];
    temp_v0 = rs_malloc(sizeof(struct AnimChannelFull), 0);
    rs_memset((u8 *)temp_v0, 0, sizeof(struct AnimChannelFull));
    temp_v0->unk3C = arg0;
    temp_v0->unk3D = arg2;
    temp_v0->unk40 = arg3;
    temp_v0->unk46 = arg1;
    temp_v0->unk42 = arg4;
    temp_v0->unk48 = arg5;
    temp_v0->unk38 = arg6;
    temp_v0->unk450 = temp_s7->unk0F4;
    temp_v0->unk44C = buildPlayerCraftAssetTemplate(temp_s7->unk002, temp_s7->unk006);
    temp_v0->unk44C->rgba.a = 0;
    temp_v0->elem.flags = 0x12;
    temp_v0->elem.texture_count = 1;
    temp_v0->elem.unknown0A = 1;
    temp_v0->elem.width_scale = 1.0f;
    temp_v0->elem.height_scale = 1.0f;
    if (temp_s7->unk01F == 0) {
        temp_v0->elem.flags |= 1;
    }
    if (temp_s7->unk0F4 != NULL) {
        insertLookupEntry(temp_s7->unk0F4, (struct ui_element_mk2 *)temp_v0, 10);
        insertLookupEntry(temp_s7->unk0F4, temp_v0->unk44C, 10);
        setLookupEntryField5ByKey(temp_s7->unk0F4, (struct ui_element_mk2 *)temp_v0, 0);
        setLookupEntryField5ByKey(temp_s7->unk0F4, temp_v0->unk44C, 0);
    }
    setPlayerSlotAnimationFlagInline(temp_v0->unk3C, D_main_8003B764, temp_v0->unk3D, temp_v0->unk40, temp_v0->unk42);
    return temp_v0;
}

void startPlayerSlotAnimationChannelFlagged(struct AnimChannelFull *arg0, char *arg1, s8 arg2) {
    struct ui_element_mk2 *temp_s0;

    if (arg0->unk454 == 0) {
        arg0->unk30 = 0;
        arg0->unk34 = 0;
        arg0->unk47 = arg2;
        arg0->unk455 = 0;
        setPlayerSlotAnimationFlagInline(arg0->unk3C, arg1, arg0->unk3D, arg0->unk40, arg0->unk42);
        temp_s0 = D_main_8009FC10[arg0->unk3C]->unk034[arg0->unk3D];
        setLookupEntryField5ByKey(arg0->unk450, temp_s0, 0);
        arg0->unk44 = temp_s0->texture_count;
        arg0->unk456 = 1;
    }
}

/* Scales a colour channel and saturates it at 255 (inlined six times below). */
static inline u8 clampColor255(u8 c, f32 s) {
    f32 f = c * s;
    u8 v = 255;

    if (!(255.0f < f)) {
        v = f;
    }
    return v;
}

u8 startPlayerSlotAnimationChannelLooping(struct AnimChannelFull *arg0, f32 arg1) {
    struct ui_element_mk2 *cursor;
    struct ui_element_mk2 *src;
    struct ui_element *e;
    struct someFontThing *font;
    u8 ret;
    u16 i;
    u16 n;
    u16 y0;
    s8 alpha;
    f32 k;
    f32 ox;
    f32 oy;

    cursor = arg0->unk44C;
    ret = 0;
    if (arg0->unk454 != 0) {
        if (arg0->unk30 == 0.0f) {
            ret = 3;
        }
        arg0->unk30 += arg1;
        if (!(0.05f < arg0->unk30)) {
            goto end;
        }
        arg0->unk30 = 0.0f;
        src = D_main_8009FC10[arg0->unk3C]->unk034[arg0->unk3D];
        y0 = src->xy_offset_pointer[0].y;
        i = 0;
        if (ret != 3) {
            ret = 4;
        }
        while (src->xy_offset_pointer[i].y == y0) {
            i++;
            if (src->texture_count == i) {
                arg0->unk454 = 0;
                if (arg0->unk450 != NULL) {
                    setLookupEntryField5ByKey(arg0->unk450, D_main_8009FC10[arg0->unk3C]->unk034[arg0->unk3D], 0);
                    setLookupEntryField5ByKey(arg0->unk450, cursor, 0);
                    setLookupEntryField5ByKey(arg0->unk450, (struct ui_element_mk2 *)arg0, 0);
                }
                return 5;
            }
        }
        src->texture_id_pointer += i;
        src->xy_offset_pointer += i;
        src->texture_count -= i;
        y0 = src->xy_offset_pointer[0].y;
        i = 0;
        while (src->xy_offset_pointer[i].y == y0) {
            if (src->texture_count == i) {
                do { } while (0); /* needed to match (found by the permuter): loop 2 register choice */
                goto end;
            }
            i++;
        }
        n = i;
        e = &arg0->elem;
    } else {
        if (arg0->unk456 == 0) {
            goto end;
        }
        src = D_main_8009FC10[arg0->unk3C]->unk034[arg0->unk3D];
        if (arg0->unk30 == 0.0f) {
            ret = 1;
        }
        arg0->unk30 += arg1;
        arg0->unk3E = arg0->unk30 * arg0->unk46;
        if (arg0->unk3E == 0) {
            arg0->unk3E = 1;
        }
        if (arg0->unk3E > arg0->unk44) {
            arg0->unk3E = arg0->unk44;
        }
        n = src->texture_count = arg0->unk3E;
        e = &arg0->elem;
        if (arg0->unk47 < n) {
            n = arg0->unk47;
        }
    }
    font = D_main_8009FC10[arg0->unk3C];
    k = arg0->unk38 - 1.0f;
    ox = ((u16)font->unk002 * k) / (arg0->unk38 + arg0->unk38);
    oy = ((u16)font->unk006 * k) / (arg0->unk38 + arg0->unk38);
    for (i = 0; i < n; i++) {
        if (arg0->unk454 == 0) {
            arg0->unk4A[i].x = (src->xy_offset_pointer[src->texture_count - n + i].x - ox) / arg0->unk38 + 0.5f;
            arg0->unk4A[i].y = (src->xy_offset_pointer[src->texture_count - n + i].y - oy) / arg0->unk38 + 0.5f;
        } else {
            arg0->unk4A[i].x = (src->xy_offset_pointer[i].x - ox) / arg0->unk38 + 0.5f;
            arg0->unk4A[i].y = (src->xy_offset_pointer[i].y - oy) / arg0->unk38 + 0.5f;
        }
    }
    e->xy_offset_pointer = arg0->unk4A;
    e->texture_count = n;
    e->texture_id_pointer = (arg0->unk454 != 0) ? src->texture_id_pointer : src->texture_id_pointer + (src->texture_count - n);
    e->xpos = src->xpos;
    e->ypos = src->ypos;
    e->rgba.r = clampColor255(src->rgba.r, 1.2f);
    e->rgba.g = clampColor255(src->rgba.g, 1.2f);
    e->rgba.b = clampColor255(src->rgba.b, 1.2f);
    e->rgba.a = arg0->unk48;
    e->width_scale = arg0->unk38;
    e->height_scale = arg0->unk38;
    cursor->xpos = src->xpos + src->xy_offset_pointer[src->texture_count - 1].x;
    cursor->ypos = src->ypos + src->xy_offset_pointer[src->texture_count - 1].y;
    cursor->rgba.r = clampColor255(src->rgba.r, 1.8f);
    cursor->rgba.g = clampColor255(src->rgba.g, 1.8f);
    cursor->rgba.b = clampColor255(src->rgba.b, 1.8f);
    alpha = 0;
    if (arg0->unk454 == 0) {
        alpha = 0x80;
    }
    cursor->rgba.a = alpha;
    if (arg0->unk450 != NULL) {
        setLookupEntryField5ByKey(arg0->unk450, cursor, cursor->rgba.a != 0);
        setLookupEntryField5ByKey(arg0->unk450, (struct ui_element_mk2 *)arg0, e->texture_count != 0);
        setLookupEntryField5ByKey(arg0->unk450, src, arg0->unk3E != 0);
    }
    if (arg0->unk454 == 0 && arg0->unk3E == arg0->unk44) {
        if (arg0->unk450 != NULL) {
            setLookupEntryField5ByKey(arg0->unk450, cursor, 0);
        }
        if (arg0->unk455 == 0) {
            arg0->unk455 = 1;
            ret = 2;
        }
        if (arg0->unk47 != 0) {
            arg0->unk34 += arg1;
            if (0.033333335f < arg0->unk34) {
                arg0->unk34 = 0.0f;
                arg0->unk47--;
            }
        } else {
            arg0->unk456 = 0;
        }
    }
end:
    return ret;
}

extern struct material_entry D_main_8003B7C8;
extern struct texture_entry D_main_8003B7F4;

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B7C8);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", strZAFnt);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B7EC);

INCLUDE_RODATA("asm/nonmatchings/main/font_and_player_anim", D_main_8003B7F4);

struct ui_element_mk2 *buildPlayerCraftAssetTemplate(s16 arg0, s16 arg1) {
    struct material_entry sp10;
    struct texture_entry sp38;
    struct ui_element_mk2 *temp_v0;

    sp10 = D_main_8003B7C8;
    sp38 = D_main_8003B7F4;
    temp_v0 = rs_malloc(sizeof(struct ui_element_mk2), 0U);
    rs_memset((u8 *)temp_v0, 0U, sizeof(struct ui_element_mk2));
    sp38.width = arg0;
    sp38.height = arg1;
    sp38.pixel_offsets[0] = rs_malloc(arg0 * arg1, 0U);
    rs_memset(sp38.pixel_offsets[0], 0xFFU, arg0 * arg1);
    temp_v0->unk30 = registerHmtTextureInTable(&sp10, &sp38, 0U);
    rs_free(sp38.pixel_offsets[0]);
    temp_v0->texture_count = temp_v0->unknown0A = 1;
    temp_v0->flags = 3;
    temp_v0->prev = temp_v0->next = NULL;
    temp_v0->xy_offset_pointer = NULL;
    temp_v0->texture_id_pointer = &temp_v0->unk30;
    temp_v0->rgba.r = temp_v0->rgba.g = temp_v0->rgba.b = temp_v0->rgba.a = 0xFF;
    temp_v0->xpos = temp_v0->ypos = 0.0f;
    temp_v0->width_scale = temp_v0->height_scale = 1.0f;
    temp_v0->zero = 0.0f;
    return temp_v0;
}

extern s8 D_main_8009ED88[];

s16 resolvePlayerAnimChannelKeyValue(u16 arg0, u16 arg1) {
    u16 var_a2;
    u16 var_a0;
    struct someFontThing *temp_a0;

    temp_a0 = D_main_8009FC10[arg0];
    for (var_a2 = 0; var_a2 < temp_a0->symbolCount; var_a2++) {
        if (temp_a0->unk024[var_a2] == arg1 || temp_a0->unk028[var_a2] == arg1) {
            if (*(u8 *)&temp_a0->unk014 != 0) {
                return temp_a0->unk002;
            }
            return temp_a0->unk018[var_a2];
        }
    }
    for (var_a0 = 0; var_a0 < 6; var_a0++) {
        if (D_main_bss_80139970[var_a0] == arg1) {
            return D_main_8009ED88[var_a0];
        }
    }
    return 0;
}

void initAllPlayerSlots(void) {
    u32 var_a0;
    u32 var_a2;
    struct someFontThing *temp_v1;

    for (var_a2 = 0; var_a2 < 0xC; var_a2++) {
        temp_v1 = D_main_8009FC10[var_a2];
        temp_v1->unk020 = NULL;
        temp_v1->unk024 = NULL;
        temp_v1->unk028 = NULL;
        temp_v1->unk02C = 0;
        temp_v1->unk030 = 0;
        for (var_a0 = 0; var_a0 < 0x14; var_a0++) {
            temp_v1->unk034[var_a0] = NULL;
            temp_v1->unk084[var_a0] = 0;
        }
        temp_v1->unk0F8 = var_a2 + 'A';
        temp_v1->unk0EC = NULL;
        temp_v1->unk0F0 = NULL;
        temp_v1->unk0F4 = NULL;
        temp_v1->unk0FC = NULL;
    }
    D_main_bss_80139960 = 1;
    D_main_bss_80139962 = 0x140;
    D_main_bss_80139964 = 0x140;
}

void resetPlayerSlotChannelTransform(u16 arg0) {
    struct someFontThing *temp_v0;

    temp_v0 = D_main_8009FC10[arg0];
    temp_v0->unk028 = NULL;
    temp_v0->unk024 = NULL;
    temp_v0->unk020 = NULL;
    temp_v0->unk030 = 0;
}

char *getPlayerSlotLookupBase(u8 arg0) {
    return D_main_8009FC10[arg0]->unk020;
}

struct ui_element_mk2 *getPlayerSlotFieldAt34(u16 arg0, u16 arg1) {
    return D_main_8009FC10[arg0]->unk034[arg1];
}

void resetPlayerSlotAllChannels(u16 arg0, u8 arg1) {
    u32 var_s0;
    struct someFontThing *temp_s1;

    temp_s1 = D_main_8009FC10[arg0];
    if (temp_s1->unk0F4 == 0) return;
    for (var_s0 = 0; var_s0 < temp_s1->unk02C; var_s0++) {
            insertLookupEntry(temp_s1->unk0F4, temp_s1->unk034[var_s0], arg1);
    }
}


struct ui_element *setPlayerSlotAnimationFlag(u16 arg0, char *arg1, u16 arg2, s16 arg3, s16 arg4) {
    struct someFontThing *temp_s0;
    struct ui_element_mk2 *temp_s1;

    temp_s0 = D_main_8009FC10[arg0];
    temp_s0->unk030 |= 1 << arg2;
    temp_s0->unk084[arg2] = temp_s0->unk01F;
    temp_s1 = temp_s0->unk034[arg2];
    temp_s1->xy_offset_pointer = (struct xy_offset *)temp_s0->unk0EC + *(u16 *)&temp_s0->unk0E8 * arg2;
    temp_s1->texture_id_pointer = (u16 *)temp_s0->unk0F0 + *(u16 *)&temp_s0->unk0E8 * arg2;
    measurePlayerSlotTextLayout(arg0, temp_s1, *(u16 *)&temp_s0->unk0E8, arg1, arg3, arg4);
    if (temp_s0->unk0F4 != NULL) {
        setLookupEntryField5ByKey(temp_s0->unk0F4, temp_s0->unk034[arg2], temp_s1->texture_count != 0);
    }
    if (temp_s0->unk01F == 0) {
        temp_s1->flags |= 1;
    }
    temp_s0->unk098[arg2].x = arg3;
    temp_s0->unk098[arg2].y = arg4;
    return (struct ui_element *)temp_s0->unk034[arg2];
}

void setMenuOverlayHeaderState(s8 arg0, s16 arg1, s16 arg2) {
    D_main_bss_80139960 = arg0;
    D_main_bss_80139962 = arg1;
    D_main_bss_80139964 = arg2;
}

void setMenuOverlayHeaderCallback(s16 (*arg0)(s16)) {
    D_main_bss_80139968 = arg0;
}

void setPlayerSlotEntryRGB(u16 arg0, u16 arg1, struct rgba *arg2) {
    struct ui_element_mk2 *temp_v1;

    temp_v1 = D_main_8009FC10[arg0]->unk034[arg1];
    temp_v1->rgba.r = arg2->r;
    temp_v1->rgba.g = arg2->g;
    temp_v1->rgba.b = arg2->b;
}

void setPlayerSlotPointerAndFlag(u16 arg0, UNIDENTIFIED_TYPE *arg1, u8 arg2) {
    struct someFontThing *temp;

    temp = D_main_8009FC10[arg0];
    temp->unk0FC = arg1;
    temp->unk100 = arg2;
}

void clearPlayerSlotPointerAndFlag(u16 arg0) {
    struct someFontThing *temp_v0;

    temp_v0 = D_main_8009FC10[arg0];
    temp_v0->unk0FC = NULL;
    temp_v0->unk100 = 0;
}

u8 isAnimInstanceActive(s8 *arg0) {
    return arg0[1] != 0;
}

struct UnkAnimChannelRef {
    u8 unk0;
    u8 pad1[7];
    u8 unk8;
    u8 unk9;
};

struct ui_element_mk2 *getPlayerAnimChannelEntryByIds(struct UnkAnimChannelRef *arg0) {
    return D_main_8009FC10[arg0->unk8]->unk034[arg0->unk0 + arg0->unk9];
}

struct ui_element_mk2 *getPlayerAnimChannelEntryReversed(struct UnkAnimChannelRef *arg0) {
    s32 last = arg0->unk0 - 1;
    u16 idx = arg0->unk9 - last;

    return D_main_8009FC10[arg0->unk8]->unk034[idx];
}

s32 identityReturnArg(s32 arg0) {
    return arg0;
}

struct UnkAnimChannelCount {
    u8 pad000[0x44C];
    s32 unk44C;
};

s32 getPlayerSlotAnimChannelCount(struct UnkAnimChannelCount *arg0) {
    return arg0->unk44C;
}

struct UnkInitOnceStruct {
    u8 pad000[0x30];
    s32 unk030;
    u8 pad034[0x420];
    u8 unk454;
    u8 unk455;
    u8 unk456;
};

void markStructInitializedOnce(struct UnkInitOnceStruct *arg0) {
    if (arg0->unk454 == 0) {
        arg0->unk456 = 0;
        arg0->unk454 = 1;
        arg0->unk030 = 0;
    }
}

u8 isStructUninitialized(struct UnkInitOnceStruct *arg0) {
    return (*(u32 *)&arg0->unk454 & 0xFF00FF00) == 0;
}

u16 findCharEntryValueByKey(u16 arg0, u8 arg1) {
    s32 var_a2;
    u16 var_v1;
    struct someFontThing *temp_a0;

    temp_a0 = D_main_8009FC10[arg0];
    for (var_v1 = 0; var_v1 < temp_a0->symbolCount; var_v1++) {
        if (temp_a0->symbolList[var_v1] == arg1) return temp_a0->unk028[var_v1];
    }
    return 0xFFFF;
}

u16 findCharEntryAltValueByKey(u16 arg0, u8 arg1) {
    u16 var_v1;
    struct someFontThing *temp_a0;

    temp_a0 = D_main_8009FC10[arg0];
    for (var_v1 = 0; var_v1 < temp_a0->symbolCount; var_v1++) {
        if (temp_a0->symbolList[var_v1] == arg1) return temp_a0->unk024[var_v1];
    }
    for (var_v1 = 0; var_v1 < 6; var_v1++) {
        if (arg1 == (u8)(var_v1 + 1)) return D_main_bss_80139980[var_v1];
    }
    return 0xFFFF;
}

s16 findCharEntryByteByKey(u16 arg0, u8 arg1) {
    s32 var_a2;
    u16 var_v1;
    struct someFontThing *temp_a0;

    temp_a0 = D_main_8009FC10[arg0];
    for (var_v1 = 0; var_v1 < temp_a0->symbolCount; var_v1++) {
        if (temp_a0->symbolList[var_v1] == arg1) return temp_a0->unk018[var_v1];
    }
    return 0;
}

s16 getPlayerSlotEntryBaseShort(u16 arg0) {
    return D_main_8009FC10[arg0]->unk006;
}

s16 samplePlayerSlotChannelScaledShort(u16 arg0, u16 arg1) {
    struct someFontThing *temp_a2;
    struct ui_element_mk2 *temp_a1;
    struct xy_offset *temp_a0;
    s16 temp;

    temp_a2 = D_main_8009FC10[arg0];
    temp_a1 = temp_a2->unk034[arg1];
    temp_a0 = temp_a1->xy_offset_pointer;
    temp = temp_a2->unk006 + (temp_a0[temp_a1->texture_count - 1].y - temp_a0[0].y);
    return temp * temp_a1->height_scale;
}

s16 getPlayerSlotSpanShort(u16 arg0) {
    struct someFontThing *temp_v1;

    temp_v1 = D_main_8009FC10[arg0];
    return temp_v1->unk004 + temp_v1->unk00A;
}

void setPlayerSlotEnabledFlag(u16 arg0, u8 arg1) {
    D_main_8009FC10[arg0]->unk102 = arg1 == 0;
}

s16 invokeMenuOverlayHeaderCallback(s16 arg0) {
    s16 var_v0;

    if (D_main_bss_80139960 & 8) {
        var_v0 = D_main_bss_80139968(arg0);
    } else {
        var_v0 = 0;
    }
    return var_v0;
}

INCLUDE_ASM("asm/nonmatchings/main/font_and_player_anim", fake_func_80064294);

/* alignment padding after the last literal (D_main_8003B828) */
__asm__(".section .rodata\n"
        ".word 0x19C00016\n"
        ".section .text\n");
