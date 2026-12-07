#ifndef MISSION_RADAR_DISPLAY_H
#define MISSION_RADAR_DISPLAY_H

#include "PR/ultratypes.h"

#include "radar.h"

void rasterizeRadarTerrainColumn(struct Radar*, s32);
void rasterizeRadarTerrainRow(struct Radar*, s32);
void clearRadarObjectiveMarkers(void);
void recenterRadarOnPlayerCraft(void);
void advanceRadarArcFadeTimer(struct Radar*, f32);
u8   hasCockpitRadarPanel(struct Radar*);
struct UnkRegisteredObject;
void registerRadarObjectiveMarker(struct UnkRegisteredObject *marker);

#endif
