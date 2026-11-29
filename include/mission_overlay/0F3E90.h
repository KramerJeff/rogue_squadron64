#ifndef MISSION_0F3E90_H
#define MISSION_0F3E90_H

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

#endif
