#ifndef MISSION_HANGAR_DISPLAY_NPC_H
#define MISSION_HANGAR_DISPLAY_NPC_H

#include "PR/ultratypes.h"

#include "player.h"

/* scale is unused, but the caller passes it */
void applyNpcPositionDrift(struct inner_player_struct *player, f32 *dir, f32 scale);
f32 getConfigFloatValue(void);
void accumulateVectorInObjectFrame(f32 *out, f32 *local, f32 *frame);
struct UnkMat4x3Copy;
void copyCurrentObjectMatrix(struct UnkMat4x3Copy *arg0);

#endif
