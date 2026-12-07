#ifndef MISSION_NPC_WINGMAN_H
#define MISSION_NPC_WINGMAN_H

#include "PR/ultratypes.h"

struct NpcContext;

s32 npcWingmanUpdate(struct NpcContext *self, s32 action, void *arg);
struct UnkWingmanOwner;
s32 npcWingmanState2(struct UnkWingmanOwner *self);
s32 npcWingmanState3(struct UnkWingmanOwner *self);
s32 npcWingmanState4(struct UnkWingmanOwner *self);
s32 npcWingmanState5(struct UnkWingmanOwner *self);
s32 npcWingmanState6(struct UnkWingmanOwner *self);
s32 npcTieVariantUpdate(struct NpcContext *self, s32 action, void *arg);

#endif
