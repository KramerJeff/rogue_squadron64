#ifndef MAIN_EXPLOSION_EFFECTS_H
#define MAIN_EXPLOSION_EFFECTS_H

#include "PR/ultratypes.h"
#include "common_types.h"

struct D_80130BB8_type;
struct UnkMotionNpc;
struct UnkDebrisBurstOwner;
struct UnkSpawnedNpcOwner;

void initWaterSprayParticles(void);
u16  spawnDestructionEffectBurst(f32 *, u16, f32, f32, f32, f32);
u16  spawnDistanceScaledDebrisBurst(f32 *, f32, f32);
u16  spawnDirectionalDebrisBurst(f32 *, u16, f32, f32, f32, f32);
u16  distanceAndDopplerNpcHelper(f32 *, f32, f32); /* still asm */
s32  explosionEffectNpcHandler(struct D_80130BB8_type *, u16, void *);
void triggerDistanceScaledExplosion(f32 *, f32, f32, f32);
s32  triggerObjectDestructionEffects(f32 *, f32 *, u16, s32); /* the last argument is unused */
void transformLimbStrideAnchorsLocal(u16, Vec3f, Vec3f);
void buildRandomCameraFacingOrientation(f32 *, f32 *, f32, s32, s32, u8);
void spawnScaledOrientedEffectTriple(f32 *, f32);
s32  heavyRandomBurstNpcHandler(struct D_80130BB8_type *, u16, void *);
void buildNpcAnchoredCameraEffectTransform(u16, void *, s32, f32);
void computeWalkerLimbStrideTargets(u16, Vec3f, Vec3f, Vec3f, f32);
void extrapolateNpcPositionForCurrentMode(struct UnkMotionNpc *);
u16  spawnDirectionalDebrisBurstAnchored(u16, f32 *, s32, f32, f32, s32);
void spawnRandomParticleWithParent(void *pos, u16, f32, u8);
f32  distanceFromCameraToPoint(Vec3f);
u16  spawnEffectNpcWithRampedScale(void *pos, u16, f32, f32, f32);
u16  spawnEffectNpcWithRampedScaleExt(void *pos, u16, f32, f32, f32, f32, f32, f32, f32, f32);
struct UnkTrailSource;
void spawnGatedDistanceEffectPair(u16, struct UnkTrailSource *, f32, f32, f32, f32, f32, s32, f32);
void spawnSpeedGatedTrailEffect(u16, struct UnkTrailSource *, f32, f32, f32, f32, f32, s32, f32);
void vec3ExtrapolateFirstOrder(f32 *, s32, f32 *, f32);
void buildNpcAnchoredCameraEffectTransformWrapper(u16, void *, f32);
u16  spawnWaterSprayNpc(u16, f32 *);
void spawnWaterSprayDebrisAndBurst(f32 *, f32, f32, f32, f32, f32);
void forwardToNpcGeneratorSpawn(u16, s32, f32);
void spawnDebrisBurstFromTemplate(struct UnkDebrisBurstOwner *, u8);
void initSpawnedNpcHealthAndDetail(struct UnkSpawnedNpcOwner *);

#endif
