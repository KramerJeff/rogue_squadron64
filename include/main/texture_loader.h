#ifndef MAIN_TEXTURE_LOADER_H
#define MAIN_TEXTURE_LOADER_H

#include "common_types.h"
#include "PR/ultratypes.h"

#include "textures.h"

#include "main/display_list_builder.h"

struct MaterialPoolEntry {
    struct MaterialPoolEntry *next;    /* 0x00 */
    struct MaterialPoolEntry *prev;    /* 0x04 */
    u16   age;                         /* 0x08 frames since last use; expires at 1800 */
    u16   textureSlot;                 /* 0x0A list in gTextureMaterialLists */
    u8    renderMode;                  /* 0x0C gCurMaterialRenderMode after the DL */
    u8    alphaCompare;                /* 0x0D gAlphaCompareOn after the DL */
    u8    tableRenderMode;             /* 0x0E mode-table value emitMaterialRenderStateDL returned */
    u8    unk0F;                       /* 0x0F */
    u32   key;                         /* 0x10 material key & 7 */
    struct DisplayListBuffer *dl;      /* 0x14 the cached render-state DL */
}; // size 0x18

struct gTextureDataSlots {
    u16   format;           /* 0x00 texture format 1-6 (imageTypeToTextureFormat) | wrap/mirror/key flags; 0 = free */
    u8    levels;           /* 0x02 mip level count */
    u8    subImageShift;    /* 0x03 size shift of the second image (format flags 0x1C00) */
    u32   transColor;       /* 0x04 transparent key colour (struct rgba) */
    u16   width;            /* 0x08 */
    u16   height;           /* 0x0A */
    u16   texture_size;     /* 0x0C */
    u16   tlutSlot;         /* 0x0E gTextureTluts index, 0xFFFF = none */
    u8   *texture_data;     /* 0x10 */
    u8    texture_name[16]; /* 0x14 */
}; // size 0x24

void  initTextureLUTAndAllocBuffers(u16, u16);
void  destroyTextureLUTs(void);
void  freeTextureDataSlot(u16);
u16   textureFormatToImageType(u16);
u16   imageTypeToTextureFormat(u16);
void  resetMaterialPool(void);
u8    buildMaterialFreeList(void);
s32   createMaterialPool(void);
u16   getTextureSlotWidth(u16);
u16   getTextureSlotHeight(u16);
s32   releaseMaterialSlot(u16);
s32   initTextureMaterialPools(void);
s32   getTextureDimsBySlot(u16, u16*, u16*);
s32   unlinkTextureMaterialList(u16);
void  tickTextureMaterialExpiry(void);
struct DisplayListBuffer *evictOldestMaterialNode(void);
struct MaterialPoolEntry *popMaterialNodeIntoBucket(u16);
u16   parseHmtMaterials(s32, struct material_entry*, struct texture_entry*, u8, u8);
u16   registerHmtTextureInTable(struct material_entry*, struct texture_entry*, u8);
u16   reloadMaterialSlot(u16, struct material_entry *, struct texture_entry *, u8);
u16   findTextureByName(char*);
u8   *getTextureDataByMaterialId(u16);
s32   returnOne_80023334(u16, void *); /* arguments unused */
s32   returnOne_8002335C(u16, void *); /* arguments unused */
u16   getMaterialTlutSlot(u16);
s32   unpackTlutToRgbaBytes(u16, u8*, u8, u8, u8);
s32   rotateTlutEntries(u16, u8, u8, s8);
s32   getTextureArenaFreeBytes(void);

/* Definitions in main/texture_loader.c. */
struct rgba;
struct TextureDescriptor;
u16 * packTlutEntriesRgba5551(u16 *dst, u16 flags, u8 *src, s16 count, u8 *trans);
void freeTextureTlutBlock(u16 tlutSlot, u16 format);
u16 loadTextureToMemory(void *pixels, void *plte, u16 width, u16 height, u16 fmt, u8 levels, u8 lod, u16 slot, struct rgba *trans, char *name);
Gfx * emitMaterialRenderStateDL(Gfx *gfx, u16 idx, u32 key, u8 *out);
Gfx * allocOrEvictMaterialNode(Gfx *gfx, u16 id, u32 key);
Gfx * findOrCreateMaterial(Gfx *gfx, u16 id, u32 key);
s32 copyTextureDescriptorWithData(u16 materialId, struct TextureDescriptor *desc, u8 **buf);
s32 fillTextureDescriptorNoCopy(u16 materialId, struct TextureDescriptor *desc);
s32 loadAndDecodeTexture(struct TextureDescriptor *desc, u8 **buf, u8 *pixels, u8 *pal);
s32 uploadTextureDescriptorData(struct TextureDescriptor *desc, u8 *data);
u16 * getTextureTlutEntry(u16 tlutSlot);
u16 texPackTlutAtAllocSlot(u8 *src, u8 fmt, u8 alpha, u8 *trans);
u16 texPackTlutSlotOrAlloc(u16 slot, u8 *src, u8 fmt, u8 alpha, u8 *trans);
s32 texPackTlutAtIndex(u16 tlutSlot, u8 *colors, u8 start, u8 count, u8 hasAlpha, u8 *trans);

#endif
