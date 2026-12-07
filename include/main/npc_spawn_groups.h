#ifndef MAIN_NPC_SPAWN_GROUPS_H
#define MAIN_NPC_SPAWN_GROUPS_H

#include "PR/ultratypes.h"

void allocAndInitParticlePool(void);
void freeParticlePool(void);
void destroyNpcSlotByIndexU16(u16);
void setEmitterPosition(u16, Vec3f);
u16  spawnParticleEmitter(void *);
struct NpcCtxInit;
void initEmitterTemplate(struct NpcCtxInit *, u8 *, s32); /* the third argument is unused */

/* Definitions in main/npc_spawn_groups.c. */
struct D_80130BB8_type;
struct UnkTargetVec3Words;
s32 particleEmitterNpcHandler(struct D_80130BB8_type *self, u16 msgId, void *msgData);
u16 spawnEmitterParticle(u8 *emitter, f32 *velOffset, void *listHead, f32 *basePos);
void addEmitterForceField(u16 emitter, void *field);
void attachEmitterToNpc(u16 emitter, u16 npc, struct UnkTargetVec3Words *offset, f32 inheritScale);
void * resolveNpcContextByIndex(u16 slot);

#endif
