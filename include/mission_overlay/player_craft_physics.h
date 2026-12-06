#ifndef MISSION_PLAYER_CRAFT_PHYSICS_H
#define MISSION_PLAYER_CRAFT_PHYSICS_H

#include "PR/ultratypes.h"

#include "player.h"

void populateCutsceneSubtitleTextIds(void);
void applyCraftCapabilityFlags(struct inner_player_struct*);
void initPlayerCraftMovementMode(struct inner_player_struct*);
void cancelSceneQueueHandle(struct inner_player_struct*);
void loadPlayerStartPosition(struct inner_player_struct*, f32*);
void resetSpeechOncePerLevelFlag(s32);
s32  playSpeechClipOncePerLevel(u32, u16);
void destroySceneNpcsAndUnlink(struct inner_player_struct*);
void decayWeaponCooldownTimer(void*, f32);
f32  getWeaponChargeLevel(void);

void playSpeechClipOncePerChange(u32, u16);

#endif
