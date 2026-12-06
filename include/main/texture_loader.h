#ifndef MAIN_TEXTURE_LOADER_H
#define MAIN_TEXTURE_LOADER_H

#include "common_types.h"
#include "PR/ultratypes.h"

#include "textures.h"

#include "main/display_list_builder.h"

struct MaterialPoolEntry {
    struct MaterialPoolEntry *next;    /* 0x00 */
    struct MaterialPoolEntry *prev;    /* 0x04 */
    u16   unk08;                       /* 0x08 */
    u16   unk0A;                       /* 0x0A */
    u8    unk0C;                       /* 0x0C */
    u8    unk0D;                       /* 0x0D */
    u8    unk0E;                       /* 0x0E */
    u8    unk0F;                       /* 0x0F */
    u32   unk10;                       /* 0x10 */
    struct DisplayListBuffer *unk14;   /* 0x14 */
}; // size 0x18

struct D_main_bss_80128F08 {
    u16   unk00;            /* 0x00 */
    u8    unk02;            /* 0x02 */
    u8    unk03;            /* 0x03 */
    u32   unk04;            /* 0x04 */
    u16   width;            /* 0x08 */
    u16   height;           /* 0x0A */
    u16   texture_size;     /* 0x0C */
    u16   unk0E;            /* 0x0E */
    u8   *texture_data;     /* 0x10 */
    u8    texture_name[16]; /* 0x14 */
}; // size 0x24

void  initTextureLUTAndAllocBuffers(u16, u16);
void  destroyTextureLUTs(void);
void  freeTextureDataSlot(u16);
u16   decodeRdpFormatFlags(u16);
u16   decodeRdpSizeFlags(u16);
void  resetMaterialPool(void);
u8    buildMaterialFreeList(void);
s32   createMaterialPool(void);
u16   getTextureLUTFieldAt8(u16);
u16   getTextureLUTFieldAtA(u16);
s32   releaseTextureLutEntry(u16);
s32   initTextureMaterialPools(void);
s32   getTextureDimsBySlot(u16, u16*, u16*);
s32   unlinkTextureMaterialList(u16);
void  tickTextureMaterialExpiry(void);
struct DisplayListBuffer *findAndUnlinkSmallestEntry(void);
struct MaterialPoolEntry *popMaterialNodeIntoBucket(u16);
u16   parseHmtMaterials(s32, struct material_entry*, struct texture_entry*, u8, u8);
u16   registerHmtTextureInTable(struct material_entry*, struct texture_entry*, u8);
u16   findMatchingTextureRecursive(u16, struct material_entry *, struct texture_entry *, u8);
u16   findTextureByName(char*);
u8   *getTextureDataByMaterialId(u16);
s32   returnOne_80023334(u16, void *); /* arguments unused */
s32   returnOne_8002335C(u16, void *); /* arguments unused */
u16   getTextureAttrBySlot(u16);
s32   unpackTlutToRgbaBytes(u16, u8*, u8, u8, u8);
s32   shiftTlutEntryWithinChunk(u16, u8, u8, s8);
s32   getLoadedTextureCount(void);

/* Definitions in main/texture_loader.c. */
struct rgba;
struct TextureDescriptor;
u16 * packTlutEntriesRgba5551(u16 *dst, u16 flags, u8 *src, s16 count, u8 *trans);
void freeTextureTlutBlock(u16 arg0, u16 arg1);
u16 loadTextureToMemory(void *pixels, void *plte, u16 width, u16 height, u16 fmt, u8 one, u8 lod, u16 slot, struct rgba *trans, char *name);
Gfx * emitMaterialRenderStateDL(Gfx *gfx, u16 idx, u32 key, u8 *out);
Gfx * allocOrEvictMaterialNode(Gfx *gfx, u16 id, u32 key);
Gfx * findOrCreateMaterial(Gfx *gfx, u16 id, u32 key);
s32 copyTextureDescriptorWithData(u16 arg0, struct TextureDescriptor *arg1, u8 **arg2);
s32 fillTextureDescriptorNoCopy(u16 arg0, struct TextureDescriptor *arg1);
s32 loadAndDecodeTexture(struct TextureDescriptor *desc, u8 **buf, u8 *arg2, u8 *pal);
s32 uploadTextureDescriptorData(struct TextureDescriptor *arg0, u8 *arg1);
u16 * getTextureTlutEntry(u16 arg0);
u16 texPackTlutAtAllocSlot(u8 *src, u8 fmt, u8 alpha, u8 *trans);
u16 texPackTlutSlotOrAlloc(u16 slot, u8 *src, u8 fmt, u8 alpha, u8 *trans);
s32 texPackTlutAtIndex(u16 arg0, u8 *arg1, u8 arg2, u8 arg3, u8 arg4, u8 *arg5);

#endif
