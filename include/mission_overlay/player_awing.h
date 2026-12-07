#ifndef MISSION_PLAYER_AWING_H
#define MISSION_PLAYER_AWING_H

#include "PR/ultratypes.h"

u16 findLockOnTarget(void *, void *, u16, f32, f32, f32);
struct LockFrame;
struct LockV3;
u16 acquireLockOnTarget(struct LockFrame *frame, struct LockV3 *outPos, u16 prevTarget, f32 range, f32 minDot, f32 shotSpeed,
                        u8 hemisphere);

#endif
