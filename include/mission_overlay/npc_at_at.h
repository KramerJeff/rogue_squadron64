#ifndef MISSION_NPC_AT_AT_H
#define MISSION_NPC_AT_AT_H

#include "PR/ultratypes.h"

struct UnkHmtTex30;

u16 findNearestNpcWithinRange(f32 range, f32 *bestDist, struct UnkHmtTex30 *out, s32 *outIdx);

#endif
