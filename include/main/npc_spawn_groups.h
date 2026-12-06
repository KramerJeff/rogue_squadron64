#ifndef MAIN_NPC_SPAWN_GROUPS_H
#define MAIN_NPC_SPAWN_GROUPS_H

#include "PR/ultratypes.h"

void allocAndInitParticlePool(void);
void freeNpcBurstSpawnerTables(void);
void destroyNpcSlotByIndexU16(u16);
void setNpcForwardVectorByIndex(u16, Vec3f);
u16  spawnRandomBurstNpcVariantWrapper(void *);
struct NpcCtxInit;
void initNpcContextFromTransform(struct NpcCtxInit *, u8 *, s32); /* the third argument is unused */

/* Definitions in main/npc_spawn_groups.c. */
struct D_80130BB8_type;
struct UnkTargetVec3Words;
s32 randomBurstNpcHandlerVariant(struct D_80130BB8_type *self, u16 arg1, void *arg2);
u16 spawnNpcFormationWithRandomOrientation(u8 *d, f32 *arg1, void *arg2, f32 *arg3);
void attachChildNpcByIndex(u16 arg0, void *arg1);
void assignNpcTargetAndPosition(u16 arg0, u16 arg1, struct UnkTargetVec3Words *arg2, f32 arg3);
void * resolveNpcContextByIndex(u16 arg0);

#endif
