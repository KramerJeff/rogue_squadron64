#ifndef MISSION_NPC_MOUNTED_ANIMATION_H
#define MISSION_NPC_MOUNTED_ANIMATION_H

#include "PR/ultratypes.h"

void resetMusicZones(void);
struct NpcContext;
s32 musicZoneNpcHandler(struct NpcContext *self, u16 msg, void *arg);

#endif
