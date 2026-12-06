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
s32  setType1ActorVelocity(struct UnkType1Actor *, f32, f32, f32);
f32  setType1ActorField40(struct UnkType1Actor *, f32);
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
s32 resolveScriptedNameTokenList(struct UnkScriptOwner *arg0, struct UnkScriptActor *actor);
void computeRandomizedOrientationFrame(void *arg0, struct UnkOrientState *s, struct UnkNpcFrame *m, f32 dt);
s32 updateNpcEffectIntensity(struct UnkEffectActor *arg0, struct UnkEffectCmd *cmd);
void executeActorType2Effect(struct UnkType1Actor *arg0, f32 arg1);
void executeActorType3Effect(struct UnkType1Actor *arg0, f32 arg1);
void buildSineWaveEffectGeometryA(s32 arg0, f32 *arg1, f32 arg2, struct UnkEffectGrid *g);
void buildSineWaveEffectGeometryB(s32 arg0, f32 *arg1, f32 arg2, struct UnkEffectGrid *g);
void renderNpcAnchoredProceduralEffect(struct UnkProcEffectActor *arg0);
s32 spawnAndUpdateEffectActors(struct UnkEffectGridOwner *arg0, s32 arg1, f32 *outZ, f32 *outX);
void clearObjectField112(struct UnkType1Actor *arg0);
s32 initActorAsType2(struct UnkType1Actor *arg0, s32 arg1, f32 arg2, f32 arg3);
s32 setType2ActorVelocity(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5);
s32 initActorAsType3(struct UnkType1Actor *arg0, s32 arg1, f32 arg2, f32 arg3);
s32 setType3ActorParams(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5);
void dispatchEffectByActorType(struct UnkType1Actor *arg0, f32 arg1);
void updateObjectFlags110(struct UnkType1Actor *arg0, s32 arg1, s32 arg2);
void resetType1FxFields(struct UnkType1Actor *arg0);
f32 getActorCurrentValueByType(struct UnkType1Actor *arg0);
void syncType1ActorFrameToAnchorIfZeroGate(struct UnkType1Actor *arg0, Vec3f arg1);
void * load_model_animation(char *name);
s32 reset_model_animations(void);
s32 checkObjectiveHandles(f32 arg0);

#endif
