#ifndef FONT_H
#define FONT_H

#include "common_types.h"

#include "hud.h"

struct Font {
    u16   symbolCount;                   /* 0x000 */
    s16   glyphWidth;                    /* 0x002 */
    s16   glyphHeight;                   /* 0x004 */
    s16   textureHeight;                 /* 0x006 */
    s16   glyphSpacing;                  /* 0x008 */
    s16   lineSpacing;                   /* 0x00A */
    char *symbolList;                    /* 0x00C */
    char *fontName;                      /* 0x010 */
    UNIDENTIFIED_TYPE *unk014;           /* 0x014 */
    u8   *glyphWidths;                   /* 0x018 */
    u8    spaceExtra;                    /* 0x01C */
    u8    mipLevelCount;                 /* 0x01D */
    u8    makeTexturesA;                 /* 0x01E */
    u8    makeTexturesS;                 /* 0x01F */
    u8   *charToGlyph;                   /* 0x020 */
    u16  *glyphTextureIdsA;              /* 0x024 */
    u16  *glyphTextureIdsS;              /* 0x028 */
    u16   slotCount;                     /* 0x02C */
    u16   pad02E;                        /* 0x02E */
    u32   usedSlotMask;                  /* 0x030 */
    struct ui_element_mk2 *slots[0x14];  /* 0x034 */
    u8    slotUsesSetS[0x14];            /* 0x084 */
    struct xy_offset slotPos[0x14];      /* 0x098 */
    u32   maxGlyphs;                     /* 0x0E8 */
    UNIDENTIFIED_TYPE *glyphPosPool;     /* 0x0EC */
    UNIDENTIFIED_TYPE *glyphIdPool;      /* 0x0F0 */
    struct some_ui_list_root *uiList;    /* 0x0F4 */
    u8    materialPrefix;                /* 0x0F8 */
    u8    pad0F9[3];                     /* 0x0F9 */
    UNIDENTIFIED_TYPE *tabStops;         /* 0x0FC */
    u16   tabStopCount;                  /* 0x100 */
    u8    useSetS;                       /* 0x102 */
    u8    unk103;                        /* 0x103 */
}; // size = 0x104

extern struct Font *gFonts[0xC];

#endif
