#ifndef MENU_FORMAT_TEXT_ELEMENTS_H
#define MENU_FORMAT_TEXT_ELEMENTS_H

#include "PR/ultratypes.h"
#include "PR/os.h"

#include "textures.h"

struct some_texture_context *cloneTextureContextLayout(struct some_texture_context*, u16, u16, s32, s16, s16);
struct some_texture_context *loadNamedTextureDescriptor(char*, u16, u16, u8);
struct some_texture_context *allocBlankTextureContext(s16, s16);
void  runBackdropDecodeWorker(OSId*);
void  buildGradientTextures(f32);
void  releaseTextureContextIndex(struct some_texture_context*);
void  setTextureContextPos(struct some_texture_context*, s16, s16);
struct ui_element *getTextureContextUiElement(struct some_texture_context*);
void  initBackdropDecodeWorker(u8);
void  shutdownBackdropDecodeWorker(void);
void  initScreenFadeSprite(void);
u8    stepScreenFade(struct some_ui_list_root*, UNIDENTIFIED_TYPE*, f32);
f32   getScreenFadeBrightness(void);
u8    isScreenFadeActive(void);
void  endScreenFade(struct some_ui_list_root*, UNIDENTIFIED_TYPE*);
struct some_texture_context *allocTextureContext(u16, u16, u16, u32);
void  copyTextureContextTiles(struct some_texture_context*, struct some_texture_context*, u16);
char *buildAlphaAssetName(char*);

/* Definitions in menu_overlay/format_text_elements.c. */
struct some_texture_context;
struct UnkFormatGlyphs;
struct UnkFormatMessage;
struct some_ui_list_root;
struct TextOverlayDims;
struct UnkReticleMesh;
struct DropShadow;
void openBackdropDecode(struct some_texture_context *ctx, struct UnkFormatGlyphs *dec, char *name, OSId dmaWorker);
struct some_texture_context *loadBackdropTextureContext(char *name, s32 format, s16 tileWidth, s16 tileHeight, u32 flags, s32 dmaWorker);
void decodeBackdrop(struct UnkFormatMessage *ctx, s32 name, s32 dmaWorker);
void decodeBackdropTiles(struct UnkFormatMessage *ctx, struct UnkFormatGlyphs *dec, u16 count);
void closeBackdropDecode(struct UnkFormatMessage *ctx, struct UnkFormatGlyphs *dec);
u8 requestBackdropDecode(struct some_texture_context *ctx, char *name);
s32 pollBackdropDecodeReply(u8 *token);
void startScreenFade(struct some_ui_list_root *uiTable, struct TextOverlayDims *dims, f32 rate);
void attachDropShadow(void *uiTable, struct UnkReticleMesh *ctx, f32 size, u8 layer);
void updateDropShadow(struct some_ui_list_root *ownerTable, struct some_ui_list_root *shadowTable, u8 *ctx, f32 offset);
void createDropShadowSprites(void *uiTable, struct DropShadow *pair, struct ui_element *owner, s32 ownerWidth, s32 ownerHeight, f32 size, u8 layer);
void layoutDropShadowSprites(struct some_ui_list_root *ownerTable, struct some_ui_list_root *shadowTable, struct DropShadow *pair, f32 offset);

#endif