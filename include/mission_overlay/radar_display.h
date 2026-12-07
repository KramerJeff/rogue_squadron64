#ifndef MISSION_RADAR_DISPLAY_H
#define MISSION_RADAR_DISPLAY_H

#include "PR/ultratypes.h"

#include "radar.h"

void plotRadarBlipColumn(struct Radar*, s32);
void plotRadarBlipRow(struct Radar*, s32);
void resetCraftSelectionCounter(void);
void getAvailableShipsForLevel(void);
void accumulateClampedFloatField(struct Radar*, f32);
u8   getDisplayItemStateByte(struct Radar*);
struct UnkRegisteredObject;
void registerObjectAndResolveDatItem(struct UnkRegisteredObject *arg0);

#endif
