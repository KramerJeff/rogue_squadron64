#ifndef MISSION_NPC_ACTOR_HELPERS_H
#define MISSION_NPC_ACTOR_HELPERS_H

#include "PR/ultratypes.h"
#include "common_types.h"

s32  isVectorWithinConeAndRange(Mat4x3, f32, f32, Vec3f);
s32  isVectorInConeWriteDistance(Mat4x3, f32, f32, Vec3f, f32*);
s32  computeTurnAxisTowardTarget(Mat4x3, f32, f32, Vec3f, UNIDENTIFIED_TYPE*, struct Struct3f*);
f32  computeTurnVectorTowardTarget(Mat4x3, Vec3f, struct Struct3f*);
f32  computeTurnVectorAndDistanceToTarget(Mat4x3, Vec3f, struct Struct3f*, f32*);
void computeAnchorRelativePositionByDistanceRatio(Vec3f, Mat4x3, f32, Vec3f);
struct UnkScriptOwner;
u8   returnZero_800F3258(struct UnkScriptOwner *, s32);
s32  copyPipeDelimitedField(char *, s32, char *);
s32  copyRandomPipeDelimitedField(char *, char *);
struct UnkLosActor;
u8   func_mission_overlay_800EFDE0(struct UnkLosActor *, s32, s32, f32);

typedef struct {
    f32 v[3];
} AimConeVec3;

/* Query for acquireNpcTargetsInAimCone. */
struct UnkAimCone {
    AimConeVec3 pos;  /* 0x00 */
    AimConeVec3 dir;  /* 0x0C */
    f32 angleDeg;     /* 0x18: cone half-angle in degrees */
    f32 maxRange;     /* 0x1C */
    f32 minRange;     /* 0x20 */
    u8 *slotTypes;    /* 0x24: 0xFF-terminated list of NPC slot types */
    u16 self;         /* 0x28: NPC index to skip */
    u8 skipFlagged;   /* 0x2A: skip NPCs with context flag 0x100 */
    u8 pad2B;
    u16 ids[32];      /* 0x2C: hits, nearest first */
}; /* size 0x6C */

s32  acquireNpcTargetsInAimCone(struct UnkAimCone *);

/* The argument of these is an actor object; its pending child NPC state is at 0x114. */
struct UnkPendingChildHolder;
struct UnkLosActor;
struct UnkObjectNpcOwner;
u8   isPendingChildNpcActive(struct UnkPendingChildHolder *);
u8   validateActorTargetLOS(struct UnkLosActor *);
u8   computeActorAnchorDeltaAfterLOS(struct UnkLosActor *);
u16  getObjectNpcTypeId(struct UnkObjectNpcOwner *);
u8   evaluateTargetTrackingVisibility(struct UnkLosActor *, f32, f32);
u8   isPointInsideTriggerVolume(void *, f32);
struct UnkNpcRenderSource;
s32  triggerCueWithSlotEffect(struct UnkNpcRenderSource *, s32, f32 *, f32 *, u8, f32, f32);

struct UnkNpcHealth;
s32  dealDamageToNpc(struct UnkNpcHealth *, s32);
struct UnkActorMotion;
void initActorMotionParams(struct UnkActorMotion *, f32, f32, f32, f32);
void initObjectAnimSubstruct(u8 *, f32, f32, f32, f32, void *, s32, f32, f32, f32);
void applyToObjectSubstructByFlag(u8 *, f32, f32, s32);
struct UnkAnimSubFull;
void initAnimSubstructFromParams(struct UnkAnimSubFull *, f32, f32, f32, f32, void *, f32, f32, f32);
struct UnkEffectIntensity;
s32  setEffectIntensity(struct UnkEffectIntensity *, f32);
f32  getEffectIntensity(struct UnkEffectIntensity *);
struct UnkARVec3;
f32  raycastTerrainAndNpcs(f32 *origin, f32 *dir, u16 self, u16 *outIdx, f32 len, f32 minDist, f32 *outDist, struct UnkARVec3 *outNormal, u8 flags, u8 *outFlags);

struct UnkAnimTickOwner;
struct UnkAnimTick;
struct UnkViewPointSet;
struct UnkProgressOwner;
struct UnkActorRenderOwner;
struct UnkActorRenderDesc;
struct UnkObjectiveArgs;
struct UnkRenderDescriptor;
struct UnkNpcHealthStats;
struct UnkNpcDetail;
struct UnkPendingChildOwner;
struct UnkObjectFlags14;
struct UnkAnimSubstruct;
struct UnkEmitter;
struct D_80130BB8_type;
void tickObjectAnimSubstruct(struct UnkAnimTickOwner *, struct UnkAnimTick *, f32, f32);
void resolveNpcAttachmentPos(void *, Mat4x3, f32, f32);
void quicksortFloatKeysWithValues(f32 *, u16 *, s32, s32);
s32  gatherAndSortNearbyNpcViewPoints(f32 *, u16, struct UnkViewPointSet *);
u8   tickProgressChannel(struct UnkProgressOwner *, f32 *, s32, f32 *);
s32  initActorRenderDescriptorIfUninit(struct UnkActorRenderOwner *, u8, struct UnkActorRenderDesc *, u8, struct UnkObjectiveArgs *);
void initActorRenderDescriptorWithNpcVelocity(struct UnkNpcRenderSource *, struct UnkRenderDescriptor *);
s32  setNpcHealth(struct UnkNpcHealth *, s32 *, struct UnkNpcHealthStats *);
s32  getNpcCurrentHealth(struct UnkNpcHealth *);
s32  getNpcMissingHealth(struct UnkNpcHealth *);
f32  getNpcHealthPercentage(struct UnkNpcHealth *);
s32  getNpcDetailLevelByIndex(u16);
void setObjectDetailLevel(struct UnkNpcDetail *, s32);
s32  getObjectDetailLevel(struct UnkNpcDetail *);
void *getObjectMeshTransformOrLocal(struct UnkNpcRenderSource *, u8 *);
void clearPendingChildNpc(struct UnkPendingChildOwner *);
void setObjectFlagBit4(struct UnkObjectFlags14 *);
void clearObjectFlagBit4(struct UnkObjectFlags14 *);
void setObjectSubstructF10IfReady(u8 *, f32, s32);
void setAnimSubstructValueIfActive(struct UnkAnimSubstruct *, f32);
void generatePerpEmitDirectionWithJitter(struct UnkEmitter *, f32 *, u8);
u8   stepAndTickProgressChannel(void *, u8 *, f32, s32, f32 *);
void tallyMidDetailObject(struct D_80130BB8_type *);

#endif
