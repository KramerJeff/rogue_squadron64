#ifndef MISSION_SCRIPTED_ACTOR_EFFECTS_H
#define MISSION_SCRIPTED_ACTOR_EFFECTS_H

#include "PR/ultratypes.h"

s32 reset_and_free_model_animations(void);
s32 initializeObjectiveHandles(void);
s32 addBooleanCountHandle(void (*)(), u8, u8, u8, u32, u8);
s32 addTimerHandle(void (*)(), f32);

struct UnkType1Actor;
struct UnkType1Src;
s32  initActorAsType1(struct UnkType1Actor *, struct UnkType1Src *, f32, f32, f32, f32, f32);
s32  initActorAsType4(struct UnkType1Actor *, char *, f32, f32, s32);
s32  setType1ActorWobble(struct UnkType1Actor *, f32, f32, f32);
f32  setType1ActorHeightOffset(struct UnkType1Actor *, f32);
s32  setType1ActorParams(struct UnkType1Actor *, f32, u8, u8, u8, s32);
void updateType1AnimRamp(struct UnkType1Actor *, f32, f32, f32, u8);
u8   initActorAsType1WithAnchor(struct UnkType1Actor *, struct UnkType1Src *, f32, f32, f32, f32, f32);
u8   spawnNpcAnchoredEffectSlot(struct UnkType1Actor *, f32, s32);

/* Definitions in mission_overlay/scripted_actor_effects.c. */
struct UnkScriptOwner;
struct UnkScriptActor;
struct UnkOrientState;
struct UnkNpcFrame;
struct UnkEffectActor;
struct UnkEffectCmd;
struct UnkType1Actor;
struct UnkEffectGrid;
struct UnkProcEffectActor;
struct UnkEffectGridOwner;
s32 resolveScriptedNameTokenList(struct UnkScriptOwner *owner, struct UnkScriptActor *actor);
void computeRandomizedOrientationFrame(void *actor, struct UnkOrientState *s, struct UnkNpcFrame *m, f32 dt);
s32 runActorEffectCommand(struct UnkEffectActor *actor, struct UnkEffectCmd *cmd);
void executeActorType2Effect(struct UnkType1Actor *actor, f32 dt);
void executeActorType3Effect(struct UnkType1Actor *actor, f32 dt);
void fillObstacleGridFromHit(s32 ray, f32 *normal, f32 dist, struct UnkEffectGrid *g);
void fillObstacleGridFromPitchedHit(s32 ray, f32 *normal, f32 dist, struct UnkEffectGrid *g);
void probeActorObstacleGrid(struct UnkProcEffectActor *actor);
s32 pickObstacleAvoidanceDirection(struct UnkEffectGridOwner *owner, s32 dtUnused, f32 *outZ, f32 *outX);
void clearActorMoveType(struct UnkType1Actor *actor);
s32 initActorAsType2(struct UnkType1Actor *actor, s32 target, f32 speed, f32 turnRate);
s32 setType2ActorVelocity(struct UnkType1Actor *actor, f32 wanderInterval, f32 wanderIntervalRange, f32 wanderAngle, f32 wanderAngleRange, f32 wanderTurnRate);
s32 initActorAsType3(struct UnkType1Actor *actor, s32 target, f32 speed, f32 turnRate);
s32 setType3ActorParams(struct UnkType1Actor *actor, f32 wanderInterval, f32 wanderIntervalRange, f32 wanderAngle, f32 wanderAngleRange, f32 wanderTurnRate);
void dispatchEffectByActorType(struct UnkType1Actor *actor, f32 dt);
void updateActorFlags(struct UnkType1Actor *actor, s32 set, s32 clear);
void resetType1ActorTilt(struct UnkType1Actor *actor);
f32 getActorSpeed(struct UnkType1Actor *actor);
void syncType1ActorFrameToAnchorIfZeroGate(struct UnkType1Actor *actor, Vec3f push);
void * load_model_animation(char *name);
s32 reset_model_animations(void);
s32 checkObjectiveHandles(f32 dt);

#endif
