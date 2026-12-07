#ifndef MENU_FORMAT_TEXT_ELEMENTS_H
#define MENU_FORMAT_TEXT_ELEMENTS_H

#include "PR/ultratypes.h"
#include "PR/os.h"

#include "textures.h"

struct some_texture_context *allocFormatTextElement(struct some_texture_context*, u16, u16, s32, s16, s16);
struct some_texture_context *loadNamedTextureDescriptor(char*, u16, u16, u8);
struct some_texture_context *allocTextRenderTarget(s16, s16);
void  tickFormatMessageWorker(OSId*);
void  buildLevelSelectTextTextures(f32);
void  decrementTextTextureRefcount(struct some_texture_context*);
void  setChildPosFromI16Pair(struct some_texture_context*, s16, s16);
struct ui_element *getStructField0xC(struct some_texture_context*);
void  initFormatMessageWorker(u8);
void  shutdownFormatMessageWorker(void);
void  initTextTextureTarget(void);
u8    accumulateShipThrottleCharge(struct some_ui_list_root*, UNIDENTIFIED_TYPE*, f32);
f32   computeThrottleChargeFraction(void);
u8    isPlayerShipActive(void);
void  destroyPlayerShipRecord(struct some_ui_list_root*, UNIDENTIFIED_TYPE*);
struct some_texture_context *spawnProjectileObject(u16, u16, u16, u32);
void  copyMorphTargetVertices(struct some_texture_context*, struct some_texture_context*, u16);
char *buildPrefixedAssetName(char*);

/* Definitions in menu_overlay/format_text_elements.c. */
struct some_texture_context;
struct UnkFormatGlyphs;
struct UnkFormatMessage;
struct some_ui_list_root;
struct TextOverlayDims;
struct UnkReticleMesh;
struct HudSpritePair;
void buildFormatMessageGlyphBuffer(struct some_texture_context *arg0, struct UnkFormatGlyphs *arg1, char *arg2, OSId arg3);
struct some_texture_context * buildScaledFormatTextElement(char *arg0, s32 arg1, s16 arg2, s16 arg3, u32 arg4, s32 arg5);
void processAndDisposeFormatMessage(struct UnkFormatMessage *arg0, s32 arg1, s32 arg2);
void rasterizeFormatMessageGlyphs(struct UnkFormatMessage *arg0, struct UnkFormatGlyphs *arg1, u16 arg2);
void disposeFormatMsgQueueMember(struct UnkFormatMessage *arg0, struct UnkFormatGlyphs *arg1);
u8 enqueueFormatMessage(struct some_texture_context *arg0, char *arg1);
s32 pollServiceMessageByte(u8 *arg0);
void updateTextOverlayLookupEntry(struct some_ui_list_root *arg0, struct TextOverlayDims *arg1, f32 arg2);
void spawnHudReticleAtMeshBounds(void *arg0, struct UnkReticleMesh *arg1, f32 arg2, u8 arg3);
void positionHudSpriteOffset(struct some_ui_list_root *arg0, struct some_ui_list_root *arg1, u8 *arg2, f32 arg3);
void createHudSpritePair(void *arg0, struct HudSpritePair *arg1, struct ui_element *arg2, s32 arg3, s32 arg4, f32 arg5, u8 arg6);
void layoutHudSpriteScreenRect(struct some_ui_list_root *arg0, struct some_ui_list_root *arg1, struct HudSpritePair *arg2, f32 arg3);

#endif