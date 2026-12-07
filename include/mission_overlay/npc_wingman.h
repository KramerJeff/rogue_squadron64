#ifndef MISSION_NPC_WINGMAN_H
#define MISSION_NPC_WINGMAN_H

#include "PR/ultratypes.h"

struct D_80130BB8_type;

s32 npcWingmanUpdate(struct D_80130BB8_type *self, s32 action, void *arg);
struct UnkWingmanOwner;
s32 npcWingmanState2(struct UnkWingmanOwner *self);
s32 npcWingmanState3(struct UnkWingmanOwner *self);
s32 npcWingmanState4(struct UnkWingmanOwner *self);
s32 npcWingmanState5(struct UnkWingmanOwner *self);
s32 npcWingmanState6(struct UnkWingmanOwner *self);
s32 npcTieVariantUpdate(struct D_80130BB8_type *self, s32 action, void *arg);

#endif
