#ifndef MISSION_PLAYER_CRAFT_PHYSICS_H
#define MISSION_PLAYER_CRAFT_PHYSICS_H

#include "PR/ultratypes.h"

#include "player.h"

void initOnceSpeechClips(void);
void applyCraftCapabilityFlags(struct inner_player_struct*);
void initPlayerCraftMovementMode(struct inner_player_struct*);
void stopPlayerRumblePattern(struct inner_player_struct*);
void loadPlayerStartPosition(struct inner_player_struct*, f32*);
void resetSpeechOncePerLevelFlag(s32);
s32  playSpeechClipOncePerLevel(u32, u16);
void destroySceneNpcsAndUnlink(struct inner_player_struct*);
void decaySpeechCooldownTimer(void*, f32);
f32  getFlightLimitMinY(void);

struct UnkSpatialSoundArg;
void handlePlayerCraftHit(struct inner_player_struct *craft, struct UnkSpatialSoundArg *hit);
struct UnkVec3Words;
void setPlayerCraftPushVelocity(u8 playerIndex, struct UnkVec3Words *velocity);

void playSpeechClipOncePerChange(u32, u16);

#endif
