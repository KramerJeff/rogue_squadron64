#ifndef MISSION_SLOT_ACTION_DISPATCH_H
#define MISSION_SLOT_ACTION_DISPATCH_H

#include "PR/ultratypes.h"
#include "common_types.h"

/* Definitions in mission_overlay/slot_action_dispatch.c. */
struct UnkSlotAction5Source;
s32 dispatchSlotAction5IfActive(void *self, struct UnkSlotAction5Source *msg);

#endif
