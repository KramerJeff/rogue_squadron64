#ifndef MISSION_NPC_ACTOR_HELPERS_H
#define MISSION_NPC_ACTOR_HELPERS_H

#include "PR/ultratypes.h"
#include "common_types.h"
#include "mission_overlay/object_context_pool.h"

s32  isVectorWithinConeAndRange(Mat4x3, f32, f32, Vec3f);
s32  isVectorInConeWriteDistance(Mat4x3, f32, f32, Vec3f, f32*);
s32  computeTurnAxisTowardTarget(Mat4x3, f32, f32, Vec3f, UNIDENTIFIED_TYPE*, struct Struct3f*);
f32  computeTurnVectorTowardTarget(Mat4x3, Vec3f, struct Struct3f*);
f32  computeTurnVectorAndDistanceToTarget(Mat4x3, Vec3f, struct Struct3f*, f32*);
void predictTargetLeadPosition(Vec3f, Mat4x3, f32, Vec3f);
struct UnkScriptOwner;
u8   returnZero_800F3258(struct UnkScriptOwner *, s32);
s32  copyPipeDelimitedField(char *, s32, char *);
s32  copyRandomPipeDelimitedField(char *, char *);
u8   updateActorTargetSelection(struct ActorObject *, s32, s32, f32);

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

u8   isPendingChildNpcActive(struct ActorObject *);
u8   validateActorTargetLOS(struct ActorObject *);
u8   computeActorAnchorDeltaAfterLOS(struct ActorObject *);
u16  getObjectNpcTypeId(struct ActorObject *);
u8   evaluateTargetTrackingVisibility(struct ActorObject *, f32, f32);
u8   isSphereVisibleInSceneView(void *, f32);
s32  triggerCueWithSlotEffect(struct ActorObject *, s32, f32 *, f32 *, u8, f32, f32);

s32  dealDamageToNpc(struct ActorObject *, s32);
void initActorTargeting(struct ActorObject *, f32, f32, f32, f32);
void initActorGun(struct ActorObject *, f32, f32, f32, f32, void *, s32, f32, f32, f32);
void tickActorGun(struct ActorObject *, f32, f32, s32);
void initGunFireCycle(struct ActorGun *, f32, f32, f32, f32, void *, f32, f32, f32);
s32  setEffectIntensity(struct ActorObject *, f32);
f32  getEffectIntensity(struct ActorObject *);
struct UnkARVec3;
f32  raycastTerrainAndNpcs(f32 *origin, f32 *dir, u16 self, u16 *outIdx, f32 len, f32 minDist, f32 *outDist, struct UnkARVec3 *outNormal, u8 flags, u8 *outFlags);

struct UnkViewPointSet;
struct UnkActorRenderDesc;
struct ObjectiveCallArgs;
struct UnkRenderDescriptor;
struct UnkNpcHealthStats;
struct NpcContext;
void tickGunFireCycle(struct ActorObject *, struct ActorGun *, f32, f32);
void resolveNpcAttachmentPos(struct ActorObject *, Mat4x3, f32, f32);
void quicksortFloatKeysWithValues(f32 *, u16 *, s32, s32);
s32  gatherAndSortNearbyNpcViewPoints(f32 *, u16, struct UnkViewPointSet *);
u8   checkGunLineOfFire(struct ActorObject *, f32 *, s32, f32 *);
s32  initActorRenderDescriptorIfUninit(struct ActorObject *, u8, struct UnkActorRenderDesc *, u8, struct ObjectiveCallArgs *);
void initActorRenderDescriptorWithNpcVelocity(struct ActorObject *, struct UnkRenderDescriptor *);
s32  setNpcHealth(struct ActorObject *, s32 *, struct UnkNpcHealthStats *);
s32  getNpcCurrentHealth(struct ActorObject *);
s32  getNpcMissingHealth(struct ActorObject *);
f32  getNpcHealthPercentage(struct ActorObject *);
s32  getNpcDetailLevelByIndex(u16);
void setObjectDetailLevel(struct ActorObject *, s32);
s32  getObjectDetailLevel(struct ActorObject *);
void *getObjectMeshTransformOrLocal(struct ActorObject *, u8 *);
void clearPendingChildNpc(struct ActorObject *);
void setObjectFlagBit4(struct NpcContext *);
void clearObjectFlagBit4(struct NpcContext *);
void setActorGunBarrelDelay(struct ActorObject *, f32, s32);
void setGunBarrelDelay(struct ActorGun *, f32);
void generatePerpEmitDirectionWithJitter(struct ActorObject *, f32 *, u8);
u8   checkGunLineOfFireAhead(struct ActorObject *, u8 *, f32, s32, f32 *);
void tallyMidDetailObject(struct NpcContext *);

#endif
