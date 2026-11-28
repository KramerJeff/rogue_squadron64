#include "common.h"

#include "compiler/gcc/string.h"

#include "game_config.h"

#include "main/02420.h"
#include "main/07800.h"
#include "main/08120.h"
#include "main/bss_80130BD0.h"
#include "main/1A410.h"
#define findMatchingTextureRecursive findMatchingTextureRecursive_hdr
#include "main/1EE30.h"
#undef findMatchingTextureRecursive
u16 findMatchingTextureRecursive(u16, struct material_entry *, struct texture_entry *, u8);
#include "main/64EA0.h"
#include "main/66660.h"
#include "menu_overlay/1197D0.h"

/*
BSS, for when matching it is possible
char D_menu_overlay_800CE6B0[0x40];
nonmatching D_menu_overlay_800CE6F0, 0x2
nonmatching D_menu_overlay_800CE6F2, 0x2
nonmatching D_menu_overlay_800CE6F4, 0xC
*/

// Interim BSS externs
extern char D_menu_overlay_800CE6B0[0x40];
extern u16 D_menu_overlay_800CE6F0;
extern u16 D_menu_overlay_800CE6F2;
extern f32 D_menu_overlay_800CE6F4;

u8  D_menu_overlay_800CC850 = 0;
u32 D_menu_overlay_800CC854 = 0x00000001;
OSId D_menu_overlay_800CC858 = 0xFFFFFFFF;
struct some_texture_context *D_menu_overlay_800CC85C = NULL;
u8  D_menu_overlay_800CC860 = 0;
struct some_texture_context *D_menu_overlay_800CC864 = NULL;
u32 data_junk_1197D0[] = {
    0x8FC200B4,
    0x27C30080,
};

struct UnkFormatMessage {
    u8 pad0[0x8];
    u16 unk8;
    u16 unkA;
    struct ui_element *unkC;
    u8 pad10[0x4];
    u16 *unk14;
    u8 pad18[0x4];
    u32 unk1C;
};

struct FormatGlyphImage {
    u8 pad00[0x3C];
    u16 unk3C;
    u16 unk3E;
};

struct UnkFormatGlyphs {
    char unk0[8];
    char unk8[8];
    s32 unk10;
    struct material_entry mat;   /* 0x14 */
    struct texture_entry tex;    /* 0x38 */
    struct FormatGlyphImage *unk6C;
    void *unk70;
    u8 pad74[4];
};

struct FormatMsgReq {
    u8 pad00[0x14];
    struct some_texture_context *unk14;
    char unk18[0x40];
    OSId unk58;
    u32 unk5C;
}; // size 0x60

struct FormatMsgReply {
    u8 pad00[0x14];
    u32 unk14;
}; // size 0x18

void buildFormatMessageGlyphBuffer(struct some_texture_context *, struct UnkFormatGlyphs *, char *, OSId);
void rasterizeFormatMessageGlyphs(struct UnkFormatMessage *, struct UnkFormatGlyphs *, u16);
void disposeFormatMsgQueueMember(struct UnkFormatMessage *, struct UnkFormatGlyphs *);
int sprintf(char *, const char *, ...);
void buildDebrisMeshFromCells(void *, void *);
void freeJfifDecodeState(void *);
extern char D_menu_overlay_800A5C40[];

struct JfifLoadParams {
    u16 width;      /* 0x00 */
    u16 height;     /* 0x02 */
    u16 flags;      /* 0x04 */
    u16 pad06;
    s32 format;     /* 0x08 */
    s32 unkC;       /* 0x0C */
    u8 pad10[0x18];
    u16 unk28;      /* 0x28 */
    u16 unk2A;      /* 0x2A */
    u8 pad2C[4];
}; // size 0x30

struct FormatGlyphImage *loadJfifAsset(char *, struct JfifLoadParams *, u8 *, OSId);
char *buildPrefixedAssetName(char *);

void buildFormatMessageGlyphBuffer(struct some_texture_context *arg0, struct UnkFormatGlyphs *arg1, char *arg2, OSId arg3) {
    char path[0x30];
    struct JfifLoadParams params;
    u8 err[8];
    struct ui_element *elem;
    s32 size;
    s32 size2;
    s32 pix;
    u16 h;
    u32 i;

    params.width = arg0->width;
    params.height = arg0->height;
    params.unk28 = arg0->unk34;
    params.unk2A = arg0->unk36;
    params.format = arg0->unk10->flags_type.as_u16;
    params.unkC = 0;
    params.flags = 0x50;
    if ((u16)arg0->unk34 != 0 && (u16)arg0->unk36 != 0) {
        params.flags = 0xD0;
    }
    sprintf(path, "backdrop/%s", arg2);
    arg1->unk6C = loadJfifAsset(path, &params, err, arg3);
    if (arg0->unk10->image_pixel_width == 0) {
        arg0->unk10->image_pixel_width = arg1->unk6C->unk3C;
        arg0->unk10->image_pixel_height = arg1->unk6C->unk3E;
        switch (arg0->unk10->flags_type.as_u16) {
            case 2:
                arg0->unk04 = 4;
                break;
            case 3:
                arg0->unk04 = 8;
                break;
            case 4:
                arg0->unk04 = 1;
                break;
            case 5:
                arg0->unk04 = 2;
                break;
        }
        arg0->unk08 = (((arg0->unk10->image_pixel_width + arg0->width) - 1) / arg0->width) * (((arg0->unk10->image_pixel_height + arg0->height) - 1) / arg0->height);
        arg0->unk14 = rs_malloc(arg0->unk08 * 2, 0U);
        for (i = 0; i < arg0->unk08; i++) {
            arg0->unk14[i] = 0xFFFF;
        }
        if (arg0->unk0C == NULL) {
            arg0->unk0C = rs_malloc(sizeof(struct ui_element), 0U);
            rs_memset(arg0->unk0C, 0U, sizeof(struct ui_element));
        }
        elem = arg0->unk0C;
        elem->texture_id_pointer = rs_malloc(arg0->unk08 * 2, 0U);
        elem->texture_count = arg1->unk6C->unk3C / arg0->width;
        h = arg1->unk6C->unk3E / arg0->height;
        elem->width_scale = 1.0f;
        elem->height_scale = 1.0f;
        elem->rgba.r = 0xFF;
        elem->rgba.g = 0xFF;
        elem->rgba.b = 0xFF;
        elem->rgba.a = 0xFF;
        elem->unknown0A = h;
    }
    strcpy(arg1->unk0, "P____");
    strcpy(arg1->unk8, "Q_____");
    arg1->unk0[1] = arg0->unk18 + 'A';
    arg1->unk8[1] = arg0->unk18 + 'A';
    rs_memset(&arg1->mat, 0U, sizeof(struct material_entry));
    rs_memset(&arg1->tex, 0U, sizeof(struct texture_entry));
    rs_strcpy(arg1->mat.material_name, arg1->unk0);
    arg1->tex.texture_name_offset = arg1->unk8;
    arg1->tex.width = arg0->width;
    arg1->tex.height = arg0->height;
    arg1->tex.one = 1;
    arg1->tex.flags_type = arg0->unk10->flags_type.as_u16;
    if (arg0->unk1C & 6) {
        if (arg0->unk1C & 2) {
            arg1->tex.flags_type |= 0x800;
            params.format = 4;
        }
        if (arg0->unk1C & 4) {
            arg1->tex.flags_type |= 0x400;
            params.format = 5;
        }
        params.width = arg0->width >> 1;
        params.height = arg0->height >> 1;
        arg1->tex.bit_depth = 1;
        arg1->unk70 = loadJfifAsset(buildPrefixedAssetName(path), &params, err, arg3);
    }
    size = arg0->width * arg0->height;
    pix = (size * arg0->unk04) / 2;
    if (arg0->unk1C & 6) {
        size2 = size / 4;
    } else {
        size2 = 0;
    }
    arg1->tex.pixel_offsets[0] = rs_malloc(pix, 0U);
    if (arg0->unk1C & 6) {
        arg1->tex.pixel_offsets[1] = rs_malloc(size2, 0U);
    }
    arg1->unk10 = 0;
}

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/1197D0", D_menu_overlay_800A5C40);

struct some_texture_context *allocFormatTextElement(struct some_texture_context *arg0, u16 arg1, u16 arg2, s32 arg3, s16 arg4, s16 arg5) {
    u16 temp_s2;
    u16 temp_s3;
    u16 temp_s4;
    struct ui_element *temp_s0;
    struct some_texture_context *why;
    struct some_texture_context *temp_v0;
    struct partial_image_header *temp_a0_2;

    temp_s2 = arg0->unk10->flags_type.as_u16;
    temp_s3 = arg0->width;
    temp_s4 = arg0->height;
    temp_v0 = rs_malloc(sizeof(struct some_texture_context), 0U);
    rs_memset(temp_v0, 0U, sizeof(struct some_texture_context));
    temp_v0->unk10 = rs_malloc(0x10U, 0U);
    rs_memset(temp_v0->unk10, 0U, 0x10U);
    temp_v0->unk10->flags_type.as_u16 = temp_s2;
    temp_v0->unk18 = D_menu_overlay_800CC850++;
    temp_v0->unk1C = arg3;
    temp_v0->width = temp_s3;
    temp_v0->height = temp_s4;
    D_menu_overlay_800CC850--;
    why = temp_v0;
    why->unk18 = arg0->unk18;
    why->unk10->image_pixel_width = arg1;
    why->unk10->image_pixel_height = arg2;
    why->unk34 = arg4;
    why->unk36 = arg5;
    switch (why->unk10->flags_type.as_u16) {
        case 2:
            why->unk04 = 4;
            break;
        case 3:
            why->unk04 = 8;
            break;
        case 4:
            why->unk04 = 1;
            break;
        case 5:
            why->unk04 = 2;
            break;
        
    }
    temp_a0_2 = why->unk10;
    why->unk08 = (((temp_a0_2->image_pixel_width + why->width) - 1) / why->width) * (((temp_a0_2->image_pixel_height + why->height) - 1) / why->height);
    why->unk14 = rs_malloc(why->unk08 * 2, 0U);
    why->unk0C = rs_malloc(sizeof(struct ui_element), 0U);
    rs_memset(why->unk0C, 0U, sizeof(struct ui_element));
    temp_s0 = why->unk0C;
    temp_s0->texture_id_pointer = rs_malloc(why->unk08 * 2, 0U);
    temp_s0->texture_count = arg1 / why->width;
    temp_s0->unknown0A = arg2 / why->height;
    temp_s0->width_scale = 1.0f;
    temp_s0->height_scale = 1.0f;
    temp_s0->rgba.r = 0xFF;
    temp_s0->rgba.g = 0xFF;
    temp_s0->rgba.b = 0xFF;
    temp_s0->rgba.a = 0xFF;
    return why;
}

void zmemcpy(u8 *, u8 *, u32);

struct some_texture_context *loadNamedTextureDescriptor(char *arg0, u16 arg1, u16 arg2, u8 arg3) {
    char name1[8];
    char name2[8];
    char path[0x40];
    struct texture_entry tex;
    struct material_entry mat;
    struct some_texture_context *ctx;
    struct ui_element *elem;
    u8 *src;
    u16 flags;
    s32 fmt;
    u16 id;
    u16 h;
    u32 offs;
    u32 i;
    s32 palette;
    u32 row;
    u32 per_row;

    ctx = rs_malloc(sizeof(struct some_texture_context), 0U);
    rs_memset(ctx, 0U, sizeof(struct some_texture_context));
    sprintf(path, "backdrop/%s", arg0);
    ctx->unk10 = load_asset(path);
    ctx->unk1C = 0;
    ctx->width = arg1;
    ctx->height = arg2;
    ctx->unk04 = 2;
    ctx->unk18 = D_menu_overlay_800CC850++;
    palette = 0x100;
    if (!(ctx->unk10->flags_type.as_u16 & 0xF)) {
        ctx->unk04 = 1;
        palette = 0x10;
    }
    if ((ctx->unk10->flags_type.as_u16 & 0xF) == 2) {
        ctx->unk04 = 4;
    }
    if ((ctx->unk10->flags_type.as_u16 & 0xF) == 3) {
        ctx->unk04 = 8;
    }
    ctx->unk08 = ((ctx->unk10->image_pixel_width + ctx->width) - 1) / ctx->width;
    ctx->unk08 *= ((ctx->unk10->image_pixel_height + ctx->height) - 1) / ctx->height;
    ctx->unk14 = rs_malloc(ctx->unk08 * 2, 0U);
    for (i = 0; i < ctx->unk08; i++) {
        ctx->unk14[i] = 0xFFFF;
    }
    elem = rs_malloc(sizeof(struct ui_element), 0U);
    ctx->unk0C = elem;
    rs_memset(elem, 0U, sizeof(struct ui_element));
    ctx->unk0C->texture_id_pointer = rs_malloc(ctx->unk08 * 2, 0U);
    strcpy(name1, "P____");
    strcpy(name2, "Q_____");
    name1[1] = ctx->unk18 + 'A';
    name2[1] = ctx->unk18 + 'A';
    rs_memset(&mat, 0U, sizeof(struct material_entry));
    rs_memset(&tex, 0U, sizeof(struct texture_entry));
    rs_strcpy(mat.material_name, name1);
    tex.texture_name_offset = name2;
    tex.width = ctx->width;
    tex.height = ctx->height;
    tex.one = 1;
    flags = ctx->unk10->flags_type.as_u16;
    if (arg3) {
        flags |= 0x2000;
    }
    tex.flags_type = flags;
    tex.plte_offset = (u8 *)ctx->unk10 + 0xC;
    tex.pixel_offsets[0] = rs_malloc((ctx->width * ctx->height * ctx->unk04) / 2, 0U);
    src = (u8 *)ctx->unk10 + 0xC + ((ctx->unk10->flags_type.as_u16 & 0x8000) ? palette * 4 : palette * 3);
    fmt = ctx->unk10->flags_type.as_u16 & 0xF;
    if ((fmt == 4 || fmt == 5) || (u16)fmt == 2 || (u16)fmt == 3) {
        src = (u8 *)ctx->unk10 + 0xC;
    }
    for (i = 0; i < ctx->unk08; i++) {
        sprintf(mat.material_name + 2, D_menu_overlay_800A5C40, i);
        sprintf(tex.texture_name_offset + 2, D_menu_overlay_800A5C40, i);
        per_row = ctx->unk10->image_pixel_width / ctx->width;
        offs = (i % per_row) * ctx->width;
        offs += (i / per_row) * ctx->height * ctx->unk10->image_pixel_width;
        offs *= ctx->unk04;
        offs >>= 1;
        for (row = 0; row < ctx->height; row++) {
            zmemcpy((u8 *)tex.pixel_offsets[0] + ((row * ctx->width * ctx->unk04) >> 1),
                    src + (offs + ((row * ctx->unk10->image_pixel_width * ctx->unk04) >> 1)),
                    (ctx->width * ctx->unk04) / 2);
        }
        id = registerHmtTextureInTable(&mat, &tex, 1U);
        ctx->unk14[i] = elem->texture_id_pointer[i] = id;
    }
    rs_free(tex.pixel_offsets[0]);
    elem->texture_count = ctx->unk10->image_pixel_width / ctx->width;
    h = ctx->unk10->image_pixel_height / ctx->height;
    elem->width_scale = 1.0f;
    elem->height_scale = 1.0f;
    elem->rgba.r = 0xFF;
    elem->rgba.g = 0xFF;
    elem->rgba.b = 0xFF;
    elem->rgba.a = 0xFF;
    elem->unknown0A = h;
    rs_free(ctx->unk10);
    ctx->unk10 = NULL;
    return ctx;
}

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/1197D0", strMenuAlpha);



struct some_texture_context *allocTextRenderTarget(s16 arg0, s16 arg1) {
    struct material_entry sp10 = {
        .material_type = 1,
        .texture_index = 0,
        .misc_float    = 1.0f,
        .one           = 1.0f,
        .zero          = 0.0f,
        .alwaysa       = 0,
        .pad           = {0},
        .material_name = "P____",
    };
    struct texture_entry sp38 = {
        .pixel_offsets       = {NULL},
        .plte_offset         = NULL,
        .texture_name_offset = "P____",
        .width               = 0,
        .height              = 0,
        .one                 = 1,
        .bit_depth           = 0,
        .flags_type          = 4,
        .transparency_color  = {0, 0, 0, 0},
    };
    s32 temp_lo;
    s32 temp_lo_2;
    s32 temp_s0;
    u16 temp_v0_4;
    u32 var_a1;
    struct ui_element_mk2 *why;
    struct some_texture_context *temp_v0;

    temp_v0 = rs_malloc(sizeof(struct some_texture_context), 0U);
    rs_memset(temp_v0, 0U, sizeof(struct some_texture_context));
    temp_v0->width = 0x40U;
    temp_v0->height = 0x10U;
    temp_lo = arg0 / temp_v0->width;
    temp_v0->unk08 = temp_lo;
    temp_lo_2 = temp_lo * (arg1 / temp_v0->height);
    temp_v0->unk08 = temp_lo_2;
    temp_v0->unk04 = 1U;
    temp_v0->unk14 = rs_malloc(temp_lo_2 * sizeof(u16), 0U);
    why = rs_malloc(sizeof(struct ui_element), 0U);
    temp_v0->unk0C = why;
    rs_memset(why, 0U, sizeof(struct ui_element));
    why->texture_id_pointer = rs_malloc(temp_v0->unk08 * sizeof(u16), 0U);
    temp_s0 = (temp_v0->width * temp_v0->height * temp_v0->unk04) / 2;
    sp38.width = temp_v0->width;
    sp38.height = temp_v0->height;
    sp38.one = 1;
    sp38.bit_depth = 0;
    sp38.pixel_offsets[0] = rs_malloc(temp_s0, 0U);
    rs_memset(sp38.pixel_offsets[0], 0xFF, temp_s0);
    sp38.texture_name_offset[1] = D_menu_overlay_800CC850 + 'A';
    sp10.material_name[1] = D_menu_overlay_800CC850 + 'A';
    why->texture_id_pointer[0] = temp_v0->unk14[0] = registerHmtTextureInTable(&sp10, &sp38, 1U);
    rs_free(sp38.pixel_offsets[0]);
    why->texture_count = arg0 / temp_v0->width;
    why->unknown0A = arg1 / temp_v0->height;
    why->height_scale = 1.0f;
    why->width_scale = 1.0f;
    for (var_a1 = 1; var_a1 < temp_v0->unk08; var_a1++) {
        why->texture_id_pointer[var_a1] = why->texture_id_pointer[0];
        temp_v0->unk14[var_a1] = 0xFFFF;
    }
    temp_v0->unk18 = D_menu_overlay_800CC850++;
    return temp_v0;
}

void tickFormatMessageWorker(OSId *arg0) {
    struct FormatMsgReply reply;
    struct UnkFormatGlyphs glyphs;
    struct FormatMsgReq *msg;
    struct some_texture_context *ctx;
    u16 *entry;
    u32 i;
    u32 j;

    while (1) {
        i = 0;
        msg = recvServiceMessage(*arg0);
        buildFormatMessageGlyphBuffer(msg->unk14, &glyphs, msg->unk18, *arg0);
        for (; i < msg->unk14->unk08; i++) {
            ctx = msg->unk14;
            for (j = 0; j < 1; j++) {
                sprintf(glyphs.mat.material_name + 2, D_menu_overlay_800A5C40, glyphs.unk10);
                sprintf(glyphs.tex.texture_name_offset + 2, D_menu_overlay_800A5C40, glyphs.unk10);
                buildDebrisMeshFromCells(glyphs.unk6C, glyphs.tex.pixel_offsets[0]);
                if (ctx->unk1C & 6) {
                    buildDebrisMeshFromCells(glyphs.unk70, glyphs.tex.pixel_offsets[1]);
                }
                entry = (u16 *)(glyphs.unk10 * 2 + (s32)ctx->unk14);
                *entry = (*entry == 0xFFFF) ? registerHmtTextureInTable(&glyphs.mat, &glyphs.tex, 0U)
                                            : findMatchingTextureRecursive(*entry, &glyphs.mat, &glyphs.tex, 0);
                ctx->unk0C->texture_id_pointer[glyphs.unk10] = ctx->unk14[glyphs.unk10];
                glyphs.unk10++;
            }
            yieldThreadRet1(*arg0);
        }
        if (msg->unk14->unk1C & 6) {
            rs_free(glyphs.tex.pixel_offsets[1]);
            freeJfifDecodeState(glyphs.unk70);
        }
        rs_free(glyphs.tex.pixel_offsets[0]);
        freeJfifDecodeState(glyphs.unk6C);
        reply.unk14 = msg->unk5C;
        sendServiceMessage(*arg0, msg->unk58, (struct D_80111100_type *)&reply, 0);
        rs_free(msg);
    }
}

void buildLevelSelectTextTextures(f32 arg0) {
    // u8 sp10[0x40][8];
    u8 sp10[0x200];
    u8 sp210[0x40][8];
    u8 sp410[8][0x40];
    struct material_entry sp610 = {
        .material_type = 1,
        .texture_index = 0,
        .misc_float    = 1.0f,
        .one           = 1.0f,
        .zero          = 0.0f,
        .alwaysa       = 0,
        .pad           = {0},
        .material_name = "GRAD1",
    };
    struct material_entry sp638 = {
        .material_type = 1,
        .texture_index = 0,
        .misc_float    = 1.0f,
        .one           = 1.0f,
        .zero          = 0.0f,
        .alwaysa       = 0,
        .pad           = {0},
        .material_name = "GRAD2",
    };
    struct texture_entry sp660 = {
        .pixel_offsets       = {NULL},
        .plte_offset         = NULL,
        .texture_name_offset = "GRAD1A",
        .width               = 0x40,
        .height              = 0x8,
        .one                 = 1,
        .bit_depth           = 0,
        .flags_type          = 0x0405,
        .transparency_color  = {0, 0, 0, 0},
    };
    struct texture_entry sp698 = {
        .pixel_offsets       = {NULL},
        .plte_offset         = NULL,
        .texture_name_offset = "GRAD2A",
        .width               = 0x8,
        .height              = 0x40,
        .one                 = 1,
        .bit_depth           = 0,
        .flags_type          = 0x0405,
        .transparency_color  = {0, 0, 0, 0},
    };
    f32 var_fv1;
    u32 var_s1;
    u32 var_s2;

    for (var_s1 = 0; var_s1 < 0x40; var_s1++) {
        for (var_s2 = 0; var_s2 < 8; var_s2++) {
            // sp10[var_s1][var_s2] = 0xFF;
            sp10[(var_s1*8) + var_s2] = 0xFF; // But why???
            var_fv1 = quadraticEaseInOut(var_s1 / 64.0f) * 1746.0f;
            if (arg0 < var_fv1) {
                var_fv1 = arg0;
            }
            sp210[var_s1][var_s2] = var_fv1;
            sp410[var_s2][var_s1] = var_fv1;
        }
    }
    sp698.pixel_offsets[0] = sp10;
    sp698.pixel_offsets[1] = sp210;
    sp660.pixel_offsets[0] = sp10;
    sp660.pixel_offsets[1] = sp410;
    D_menu_overlay_800CE6F0 = registerHmtTextureInTable(&sp610, &sp660, 1U);
    D_menu_overlay_800CE6F2 = registerHmtTextureInTable(&sp638, &sp698, 1U);
}

struct some_texture_context *buildScaledFormatTextElement(s32 arg0, s32 arg1, s16 arg2, s16 arg3, u32 arg4, s32 arg5) {
    struct UnkFormatGlyphs glyphs;
    struct some_texture_context *ctx;
    struct ui_element *elem;
    u16 h;
    u32 i;

    ctx = ((struct some_texture_context *(*)(s32, s32, s32, u32))spawnProjectileObject)(arg1, arg2, arg3, arg4);
    buildFormatMessageGlyphBuffer(ctx, &glyphs, (char *)arg0, arg5);
    rasterizeFormatMessageGlyphs((struct UnkFormatMessage *)ctx, &glyphs, ((struct UnkFormatMessage *)ctx)->unkA);
    elem = ctx->unk0C;
    elem->texture_count = glyphs.unk6C->unk3C / arg2;
    h = glyphs.unk6C->unk3E / arg3;
    elem->width_scale = 1.0f;
    elem->height_scale = 1.0f;
    elem->rgba.r = 0xFF;
    elem->rgba.g = 0xFF;
    elem->rgba.b = 0xFF;
    elem->rgba.a = 0xFF;
    elem->unknown0A = h;
    for (i = 0; i < ctx->unk08; i++) {
        elem->texture_id_pointer[i] = ctx->unk14[i];
    }
    disposeFormatMsgQueueMember((struct UnkFormatMessage *)ctx, &glyphs);
    return ctx;
}

void processAndDisposeFormatMessage(struct UnkFormatMessage *arg0, s32 arg1, s32 arg2) {
    struct UnkFormatGlyphs glyphs;

    buildFormatMessageGlyphBuffer((struct some_texture_context *)arg0, &glyphs, (char *)arg1, arg2);
    rasterizeFormatMessageGlyphs(arg0, &glyphs, arg0->unkA);
    disposeFormatMsgQueueMember(arg0, &glyphs);
}

void decrementTextTextureRefcount(void) {
    D_menu_overlay_800CC850--;
}

void setChildPosFromI16Pair(struct some_texture_context *arg0, s16 arg1, s16 arg2) {
    arg0->unk0C->xpos = arg1;
    arg0->unk0C->ypos = arg2;
}

struct ui_element *getStructField0xC(struct some_texture_context *arg0) {
    return arg0->unk0C;
}


void rasterizeFormatMessageGlyphs(struct UnkFormatMessage *arg0, struct UnkFormatGlyphs *arg1, u16 arg2) {
    u16 *entry;
    u32 i;

    for (i = 0; i < arg2; i++) {
        sprintf(arg1->mat.material_name + 2, D_menu_overlay_800A5C40, arg1->unk10);
        sprintf(arg1->tex.texture_name_offset + 2, D_menu_overlay_800A5C40, arg1->unk10);
        buildDebrisMeshFromCells(arg1->unk6C, arg1->tex.pixel_offsets[0]);
        if (arg0->unk1C & 6) {
            buildDebrisMeshFromCells(arg1->unk70, arg1->tex.pixel_offsets[1]);
        }
        entry = (u16 *)(arg1->unk10 * 2 + (s32)arg0->unk14);
        *entry = (*entry == 0xFFFF) ? registerHmtTextureInTable(&arg1->mat, &arg1->tex, 0U)
                                    : findMatchingTextureRecursive(*entry, &arg1->mat, &arg1->tex, 0);
        arg0->unkC->texture_id_pointer[arg1->unk10] = arg0->unk14[arg1->unk10];
        arg1->unk10++;
    }
}


void disposeFormatMsgQueueMember(struct UnkFormatMessage *arg0, struct UnkFormatGlyphs *arg1) {
    if (arg0->unk1C & 6) {
        rs_free(arg1->tex.pixel_offsets[1]);
        freeJfifDecodeState(arg1->unk70);
    }
    rs_free(arg1->tex.pixel_offsets[0]);
    freeJfifDecodeState(arg1->unk6C);
}

void initFormatMessageWorker(u8 arg0) {
    u32 temp_v0;

    D_menu_overlay_800CC854 = 1;
    D_menu_overlay_800CC858 = registerServiceWorker(8, 0x800, arg0, tickFormatMessageWorker);
    startServiceWorker(D_menu_overlay_800CC858);
}

void shutdownFormatMessageWorker(void) {
    unregisterServiceWorker(D_menu_overlay_800CC858);
}

u8 enqueueFormatMessage(struct some_texture_context *arg0, char *arg1) {
    struct FormatMsgReq *msg;

    msg = rs_malloc(sizeof(struct FormatMsgReq), 0U);
    rs_memset(msg, 0U, sizeof(struct FormatMsgReq));
    msg->unk14 = arg0;
    msg->unk58 = D_main_bss_80138920;
    msg->unk5C = D_menu_overlay_800CC854;
    rs_strcpy(msg->unk18, arg1);
    sendServiceMessage(D_main_bss_80138920, D_menu_overlay_800CC858, (struct D_80111100_type *)msg, 0);
    D_menu_overlay_800CC854++;
    return msg->unk5C;
}

struct UnkServiceByteMsg {
    u8 pad00[0x17];
    u8 unk17;
};

s32 pollServiceMessageByte(u8 *arg0) {
    struct UnkServiceByteMsg *msg = tryRecvServiceMessage(D_main_bss_80138920);

    if (msg != NULL) {
        *arg0 = msg->unk17;
    }
    return msg != NULL;
}

void initTextTextureTarget(void) {
    D_menu_overlay_800CC864 = allocTextRenderTarget(0x40, 0x10);
}

struct TextOverlayDims {
    u8 pad00[0x10];
    s32 unk10;
    s32 unk14;
};

INCLUDE_ASM("asm/nonmatchings/menu_overlay/1197D0", updateTextOverlayLookupEntry);

#if 0
// NON_MATCHING: score 29 - scheduling/regalloc only: target stores D_860/D_85C early, loads arg2*30 literal before 0.5 (rodata order), a1/a3 vs t1/a1; insensitive to statement order, volatile, inline helper
void updateTextOverlayLookupEntry(struct some_ui_list_root *arg0, struct TextOverlayDims *arg1, f32 arg2) {
    struct ui_element *temp_s0;

    if (D_menu_overlay_800CC85C == NULL) {
        temp_s0 = D_menu_overlay_800CC864->unk0C;
        temp_s0->width_scale = (f32) arg1->unk10 * 0.015625f;
        D_menu_overlay_800CC860 = 0;
        D_menu_overlay_800CC85C = D_menu_overlay_800CC864;
        temp_s0->height_scale = (f32) arg1->unk14 * 0.0625f;
        temp_s0->xpos = -((f32) arg1->unk10 * 0.5f);
        D_menu_overlay_800CE6F4 = arg2 * 30.0f;
        temp_s0->zero = -100.0f;
        temp_s0->flags |= 0x02400003;
        temp_s0->ypos = -((f32) arg1->unk14 * 0.5f);
        insertLookupEntry(arg0, (struct ui_element_mk2 *) temp_s0, 0U);
        setLookupEntryField5ByKey(arg0, (struct ui_element_mk2 *) temp_s0, 1U);
    }
    if (!(gBootConfig.unk2C.unk18 & 0x80)) {
        beginSceneRenderFrame(8);
    }
}
#endif

// arg1 is unused, so its exact type is honestly immaterial
// Based on the usage of this fuction arg1 a `???`
s32 accumulateShipThrottleCharge(struct some_ui_list_root *arg0, UNIDENTIFIED_TYPE *arg1, f32 arg2) {
    f32 temp_fv1;
    struct ui_element *why;
    struct ui_element *temp_v1;

    if (D_menu_overlay_800CC85C != NULL) {
        temp_v1 = D_menu_overlay_800CC85C->unk0C;
        temp_fv1 = (D_menu_overlay_800CE6F4 * arg2) + temp_v1->rgba.a;
        if (temp_fv1 > 255.0f) {
            temp_v1->rgba.a = 0xFF;
            D_menu_overlay_800CC860++;
            if (D_menu_overlay_800CC860 >= 7) {
                return 1;
            }
        } else {
            why = temp_v1;
            why->rgba.a = temp_fv1;
        }
    }
    return 0;
}

f32 computeThrottleChargeFraction(void) {
    f32 var_ft0;

    var_ft0 = 1.0f;
    if (D_menu_overlay_800CC85C != NULL) {
        var_ft0 = 1.0f - (D_menu_overlay_800CC85C->unk0C->rgba.a / 255.0f);
    }
    return var_ft0;
}

s32 isPlayerShipActive(void) {
    return D_menu_overlay_800CC85C != NULL;
}

void destroyPlayerShipRecord(struct some_ui_list_root *arg0, UNIDENTIFIED_TYPE *arg1) {
    if (D_menu_overlay_800CC85C != NULL) {
        removeLookupTableEntry(arg0, D_menu_overlay_800CC85C->unk0C);
        D_menu_overlay_800CC85C = NULL;
        D_menu_overlay_800CC850 -= 1;
        if (!(gBootConfig.unk2C.unk18 & 0x80)) {
            requestViFeatureChange(8);
        }
    }
}

struct some_texture_context *spawnProjectileObject(u16 arg0, u16 arg1, u16 arg2, u32 arg3) {
    struct some_texture_context *temp_v0;

    temp_v0 = rs_malloc(sizeof(struct some_texture_context), 0U);
    rs_memset(temp_v0, 0U, sizeof(struct some_texture_context));
    temp_v0->unk10 = rs_malloc(0x10U, 0U);
    rs_memset(temp_v0->unk10, 0U, 0x10U);
    temp_v0->unk10->flags_type.as_u16 = arg0;
    temp_v0->unk1C = arg3;
    temp_v0->width = arg1;
    temp_v0->height = arg2;
    temp_v0->unk18 = D_menu_overlay_800CC850++;
    return temp_v0;
}

void copyMorphTargetVertices(struct some_texture_context *arg0, struct some_texture_context *arg1, u16 arg2) {
    u32 var_a3;

    for (var_a3 = 0; var_a3 < arg0->unk08; var_a3++) {
        arg0->unk0C->texture_id_pointer[var_a3] = \
        arg0->unk14[var_a3] = arg1->unk14[var_a3 + arg2];
    }
}

extern char strMenuAlpha[];

char *buildPrefixedAssetName(char *arg0) {
    s32 temp_s3;
    char *temp_v0;
    u32 var_s1;

    temp_v0 = strMenuAlpha;
    rs_strcpy(D_menu_overlay_800CE6B0, arg0);
    temp_s3 = strlen(D_menu_overlay_800CE6B0);
    for (var_s1 = 0; var_s1 < strlen(temp_v0) + 1; var_s1++) {
        D_menu_overlay_800CE6B0[temp_s3 + var_s1] = temp_v0[var_s1];
    }
    return D_menu_overlay_800CE6B0;
}

struct UnkReticleBounds {
    u8 pad0[4];
    u16 unk4;
    u16 unk6;
};

struct UnkReticleMesh {
    u8 pad00[0xC];
    s32 unkC;
    struct UnkReticleBounds *unk10;
    u8 pad14[0xC];
    u8 unk20[1];
};

struct HudSpritePair;
void createHudSpritePair(void *, struct HudSpritePair *, s32, s32, s32, f32, u8);
typedef void (*createHudSpritePair_raw)(void *, void *, s32, s32, s32, s32, s32);

void spawnHudReticleAtMeshBounds(void *arg0, struct UnkReticleMesh *arg1, s32 arg2, u8 arg3) {
    struct UnkReticleBounds *bounds = arg1->unk10;
    s32 c = arg1->unkC;

    ((createHudSpritePair_raw)createHudSpritePair)(arg0, arg1->unk20, c, bounds->unk4, bounds->unk6, arg2, arg3);
}

void layoutHudSpriteScreenRect(struct some_ui_list_root *, struct some_ui_list_root *, struct HudSpritePair *, f32);
typedef void (*layoutHudSpriteScreenRect_raw)(s32, s32, s32);

void positionHudSpriteOffset(s32 arg0, s32 arg1, s32 arg2) {
    ((layoutHudSpriteScreenRect_raw)layoutHudSpriteScreenRect)(arg0, arg1, arg2 + 0x20);
}

struct HudSpritePair {
    struct ui_element *unk0;
    struct ui_element *unk4;
    struct ui_element *unk8;
    f32 unkC;
    u16 unk10;
    u16 unk12;
};

void createHudSpritePair(void *arg0, struct HudSpritePair *arg1, s32 arg2, s32 arg3, s32 arg4, f32 arg5, u8 arg6) {
    struct ui_element *a;
    struct ui_element *b;

    a = rs_malloc(sizeof(struct ui_element), 0U);
    arg1->unk0 = a;
    b = rs_malloc(sizeof(struct ui_element), 0U);
    arg1->unk4 = b;
    rs_memset(a, 0U, sizeof(struct ui_element));
    rs_memset(b, 0U, sizeof(struct ui_element));
    arg1->unk8 = (struct ui_element *)arg2;
    arg1->unk10 = arg3;
    arg1->unkC = arg5;
    arg1->unk12 = arg4;
    a->texture_id_pointer = &D_menu_overlay_800CE6F0;
    b->texture_id_pointer = &D_menu_overlay_800CE6F2;
    b->unknown0A = 1;
    b->texture_count = 1;
    a->unknown0A = 1;
    a->texture_count = 1;
    b->flags = 0x23;
    a->flags = 0x23;
    insertLookupEntry((struct some_ui_list_root *)arg0, (struct ui_element_mk2 *)a, arg6);
    insertLookupEntry((struct some_ui_list_root *)arg0, (struct ui_element_mk2 *)b, arg6);
}



void layoutHudSpriteScreenRect(struct some_ui_list_root *arg0, struct some_ui_list_root *arg1, struct HudSpritePair *arg2, f32 arg3) {
    struct ui_element *a;
    struct ui_element *b;
    struct ui_element *ref;
    u8 alpha;
    u8 field;
    u32 var_v0;

    a = arg2->unk0;
    b = arg2->unk4;
    ref = arg2->unk8;
    a->width_scale = ((f32) arg2->unk10 + arg2->unkC) * 0.015625f;
    a->height_scale = arg2->unkC * 0.125f * 1.25f;
    b->width_scale = arg2->unkC * 0.125f;
    b->height_scale = ((f32) arg2->unk12 + (arg2->unkC * 0.0f * 0.5f)) * 0.015625f;
    a->width_scale *= ref->width_scale;
    b->width_scale *= ref->width_scale;
    a->height_scale *= ref->height_scale;
    b->height_scale *= ref->height_scale;
    a->xpos = ref->xpos + arg3;
    a->ypos = ref->ypos + arg3 + ((f32) arg2->unk12 * ref->height_scale);
    b->xpos = ref->xpos + arg3 + ((f32) arg2->unk10 * ref->width_scale);
    b->ypos = ref->ypos + arg3;
    alpha = ref->rgba.a;
    b->rgba.a = alpha;
    a->rgba.a = alpha;
    if (alpha) {
        var_v0 = getLookupEntryField5(arg0, (struct ui_element_mk2 *)ref);
    } else {
        var_v0 = 0;
    }
    field = var_v0;
    setLookupEntryField5ByKey(arg1, (struct ui_element_mk2 *)a, field);
    setLookupEntryField5ByKey(arg1, (struct ui_element_mk2 *)b, field);
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/1197D0", fake_func_800B47C4);

const u32 rodata_junk_1197D0[] = {
    0x4602003E,
    0x00000000,
    0x45000003,
};
