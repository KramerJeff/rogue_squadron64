#ifndef MAIN_DEBRIS_NPCS_H
#define MAIN_DEBRIS_NPCS_H

#include "PR/ultratypes.h"
#include "common_types.h"

void scaleVec3ByRandomRange(Vec3f, f32, f32);
void sendSlotActionTwelve(u16);

struct D_80130BB8_type;
struct GlowNode;
struct UnkDatMesh;
struct UnkDatAttachOwner;
struct UnkDatCamera;
struct UnkVec3;
u16  spawnDestructionDebris(u16, void *, f32, f32, f32);
s32  npcDebris1Update(struct D_80130BB8_type *, u16, void *);
s32  orientedNpcHandler(struct D_80130BB8_type *, u16, void *);
s32  walkDatTreeAndAllocSubtypeBuffers(struct GlowNode *, void *, void *, s32, s32, s32);
s32  dispatchDatSubtypeByRandomIndex(struct GlowNode *, struct UnkDatMesh **);
void walkDatTreeAndVisitChildren(struct GlowNode *, struct UnkDatAttachOwner *, struct UnkDatCamera *);
void loadSfxAsset(void);
void composeRandomRotationMatrix(Vec3f, Vec3f, f32, s32, s32, s32);
void composeRandomRotationMatrixVariant(Vec3f, Vec3f, f32, s32, s32, s32, s32);
void spawnDebris1Npc(void *pos, void *dir, f32, f32, f32);
void spawnOrientedEffectIfBudgetOk(struct UnkVec3 *, struct UnkVec3 *, void *color, f32, f32);
void spawnOrientedEffectIfBudgetOkAlt(struct UnkVec3 *, struct UnkVec3 *, void *color, f32, f32, f32);
void spawnOrientedNpc(s32, struct UnkVec3 *, struct UnkVec3 *, void *color, f32, f32, f32, f32);
void gameStateByteGatedNpcHelper(s32, void *frame, void *color, f32, f32, f32);
u16  spawnMultiEventNpcWrapper(u16, f32, s32, s32, s32, u8, u8);
u16  spawnNpcChildForActivePlayerCell(u16, f32, s32, s32, u8, s32, u8);
void walkDatTreeAndCollectSubtypes(struct GlowNode *, void *); /* the second argument is unused */
void walkDatTreeAndScaleLeafByFloat(struct GlowNode *, void *mesh, f32);

#endif
