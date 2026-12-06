#ifndef MAIN_FONT_AND_PLAYER_ANIM_H
#define MAIN_FONT_AND_PLAYER_ANIM_H

#include "PR/ultratypes.h"
#include "common_types.h"
#include "hud.h"

void loadCharTextureSet(u32, u16, u16, u16);
void loadFontAsset(u8);
void activateAnimationKeyframe(u16, u16, u8);
f32 samplePlayerAnimChannel(u16, u16, f32); // returns the y offset it applied
struct ui_element_mk2 *buildPlayerCraftAssetTemplate(s16, s16);
s16  resolvePlayerAnimChannelKeyValue(u16, u16);
void initAllPlayerSlots(void);
void resetPlayerSlotChannelTransform(u16);
char *getPlayerSlotLookupBase(u8);
struct ui_element_mk2 *getPlayerSlotFieldAt34(u16, u16);
void resetPlayerSlotAllChannels(u16, u8);
struct ui_element *setPlayerSlotAnimationFlag(u16, char*, u16, s16, s16);
void setMenuOverlayHeaderState(s8, s16, s16);
void setMenuOverlayHeaderCallback(s16 (*)(s16));
void setPlayerSlotEntryRGB(u16, u16, struct rgba*);
void clearPlayerSlotPointerAndFlag(u16);
u16  findCharEntryValueByKey(u16, u8);
u16  findCharEntryAltValueByKey(u16, u8);
s16  findCharEntryByteByKey(u16, u8);
s16  getPlayerSlotEntryBaseShort(u16);
s16  samplePlayerSlotChannelScaledShort(u16, u16);
s16  getPlayerSlotSpanShort(u16);
void setPlayerSlotEnabledFlag(u16, u8);
s16 invokeMenuOverlayHeaderCallback(s16);
struct UnkInitOnceStruct;
u8   isAnimInstanceActive(s8 *);
u8   isStructUninitialized(struct UnkInitOnceStruct *);

/* Definitions in main/font_and_player_anim.c. */
struct AnimPhaseState;
struct AnimChannelFull;
struct ui_element_mk2;
struct UnkAnimChannelRef;
struct UnkAnimChannelCount;
struct UnkInitOnceStruct;
struct AnimPhaseState * startPlayerSlotAnimationChannelExt(u16 arg0, char *arg1, u16 arg2, u16 arg3, s16 arg4, s16 arg5);
u8 startPlayerSlotAnimationChannel(struct AnimPhaseState *arg0, char *arg1);
void advancePlayerAnimationPhase(struct AnimPhaseState *arg0, f32 arg1, f32 arg2);
struct AnimChannelFull * initPlayerSlotAnimationChannelFull(u16 arg0, s8 arg1, u16 arg2, s16 arg3, s16 arg4, u8 arg5, f32 arg6);
void startPlayerSlotAnimationChannelFlagged(struct AnimChannelFull *arg0, char *arg1, s8 arg2);
u8 startPlayerSlotAnimationChannelLooping(struct AnimChannelFull *arg0, f32 arg1);
void setPlayerSlotPointerAndFlag(u16 arg0, UNIDENTIFIED_TYPE *arg1, u8 arg2);
struct ui_element_mk2 * getPlayerAnimChannelEntryByIds(struct UnkAnimChannelRef *arg0);
struct ui_element_mk2 * getPlayerAnimChannelEntryReversed(struct UnkAnimChannelRef *arg0);
s32 identityReturnArg(s32 arg0);
s32 getPlayerSlotAnimChannelCount(struct UnkAnimChannelCount *arg0);
void markStructInitializedOnce(struct UnkInitOnceStruct *arg0);

#endif
