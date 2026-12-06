#ifndef MISSION_NPC_WINGMAN_H
#define MISSION_NPC_WINGMAN_H

#include "PR/ultratypes.h"

struct D_80130BB8_type;

s32 npcWingmanUpdate(struct D_80130BB8_type *self, s32 action, void *arg);
s32 npcTieVariantUpdate(struct D_80130BB8_type *self, s32 action, void *arg);

#endif
