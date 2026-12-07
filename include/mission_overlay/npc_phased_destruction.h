#ifndef MISSION_NPC_PHASED_DESTRUCTION_H
#define MISSION_NPC_PHASED_DESTRUCTION_H

#include "PR/ultratypes.h"

struct PhasedNpc;

s32 tickCraftWithPhasedDestruction(struct PhasedNpc *npc, u16 action, void *arg);

#endif
