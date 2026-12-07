#ifndef MISSION_PLAYER_AWING_H
#define MISSION_PLAYER_AWING_H

#include "PR/ultratypes.h"

u16 findLockOnTarget(void *, void *, u16, f32, f32, f32);
struct LockFrame;
struct LockV3;
u16 acquireLockOnTarget(struct LockFrame *arg0, struct LockV3 *arg1, u16 arg2, f32 arg3, f32 arg4, f32 arg5, u8 arg6);

#endif
