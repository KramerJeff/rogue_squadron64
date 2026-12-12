#ifndef MISSION_MUSIC_ZONES_H
#define MISSION_MUSIC_ZONES_H

#include "PR/ultratypes.h"

void resetMusicZones(void);
struct NpcContext;
s32 musicZoneNpcHandler(struct NpcContext *self, u16 msg, void *arg);

#endif
