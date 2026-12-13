#ifndef MENU_FORMAT_TEXT_ELEMENTS_H
#define MENU_FORMAT_TEXT_ELEMENTS_H

#include "PR/ultratypes.h"
#include "PR/os.h"

#include "textures.h"

struct TextureContext *cloneTextureContextLayout(struct TextureContext*, u16, u16, s32, s16, s16);
struct TextureContext *loadNamedTextureDescriptor(char*, u16, u16, u8);
struct TextureContext *allocBlankTextureContext(s16, s16);
void  runBackdropDecodeWorker(OSId*);
void  buildGradientTextures(f32);
void  releaseTextureContextIndex(struct TextureContext*);
void  setTextureContextPos(struct TextureContext*, s16, s16);
struct ui_element *getTextureContextUiElement(struct TextureContext*);
void  initBackdropDecodeWorker(u8);
void  shutdownBackdropDecodeWorker(void);
void  initScreenFadeSprite(void);
u8    stepScreenFade(struct UiLookupTable*, UNIDENTIFIED_TYPE*, f32);
f32   getScreenFadeBrightness(void);
u8    isScreenFadeActive(void);
void  endScreenFade(struct UiLookupTable*, UNIDENTIFIED_TYPE*);
struct TextureContext *allocTextureContext(u16, u16, u16, u32);
void  copyTextureContextTiles(struct TextureContext*, struct TextureContext*, u16);
char *buildAlphaAssetName(char*);

/* Definitions in menu_overlay/format_text_elements.c. */
struct TextureContext;
struct BackdropDecoder;
struct BackdropTextureView;
struct UiLookupTable;
struct TextOverlayDims;
struct DropShadowTextureView;
struct DropShadow;
void openBackdropDecode(struct TextureContext *ctx, struct BackdropDecoder *dec, char *name, OSId dmaWorker);
struct TextureContext *loadBackdropTextureContext(char *name, s32 format, s16 tileWidth, s16 tileHeight, u32 flags, s32 dmaWorker);
void decodeBackdrop(struct BackdropTextureView *ctx, s32 name, s32 dmaWorker);
void decodeBackdropTiles(struct BackdropTextureView *ctx, struct BackdropDecoder *dec, u16 count);
void closeBackdropDecode(struct BackdropTextureView *ctx, struct BackdropDecoder *dec);
u8 requestBackdropDecode(struct TextureContext *ctx, char *name);
s32 pollBackdropDecodeReply(u8 *token);
void startScreenFade(struct UiLookupTable *uiTable, void *view, f32 rate);
void attachDropShadow(void *uiTable, struct DropShadowTextureView *ctx, f32 size, u8 layer);
void updateDropShadow(struct UiLookupTable *ownerTable, struct UiLookupTable *shadowTable, u8 *ctx, f32 offset);
void createDropShadowSprites(void *uiTable, struct DropShadow *pair, struct ui_element *owner, s32 ownerWidth, s32 ownerHeight, f32 size, u8 layer);
void layoutDropShadowSprites(struct UiLookupTable *ownerTable, struct UiLookupTable *shadowTable, struct DropShadow *pair, f32 offset);

#endif