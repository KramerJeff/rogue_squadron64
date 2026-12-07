#ifndef MAIN_EFFECT_OBJECTS_H
#define MAIN_EFFECT_OBJECTS_H

#include "PR/ultratypes.h"
#include "common_types.h"
#include "rs_math.h"

void initPlayerVehicleStateTables(void);
void activateSceneNodeAndAudioListener(s32);
void computeAimAnglesFromObjectPositions(Mat4x3, Mat4x3, Vec3f, f32);
void resetSceneNodeShakeStateArray(void);
void computeAimAnglesFromPoints(Vec3f, Vec3f, Vec3f, f32);

/* Definitions in main/effect_objects.c. */
struct UnkEffectObject;
struct inner_player_struct;
struct UnkSceneRegistrant;
struct UnkTransformNode;
struct UnkSceneVec3Words;
void applyPlayerVehicleStateUpdate(struct UnkEffectObject *obj);
void rotateObjectMatrixAboutStoredAxis(struct UnkEffectObject *obj, f32 dt);
void releaseEffectObjectNpcSlots(s32 idx, s32 view, u8 copy);
void releaseEffectObjectNpcSlotsVariant(s32 idx, s32 view, u8 copy);
void spawnRandomizedEffectBurst(struct inner_player_struct *arg0);
void submitActiveEffectObjectRender(s32 idx, f32 unused);
void initEffectObjectDefaults(s32 arg0, u16 arg1);
void deactivateEffectObject(s32 idx);
void destroyEffectObjectTypeNpcSlots(f32 dt);
void refreshEffectObjectCamerasAndState(void);
void dispatchEffectObjectBehavior(s32 arg0, s32 arg1, void *arg2);
void registerSceneNodeAndInvertRotation(u8 *arg0, struct UnkSceneRegistrant *arg1);
void initTransformNodeFromVectors(struct UnkTransformNode *arg0, struct UnkSceneVec3Words *arg1, struct UnkSceneVec3Words *arg2);
void setupSceneNodeTransitionBetweenNodes(s32 idx, struct UnkEffectObject *a, struct UnkEffectObject *b, void *arg3, f32 arg4, f32 arg5);
void requestCinematicNodeEvent(s32 arg0);
void clearSceneNodeMotionFields(void);
void refreshAllSceneNodeInverseTransforms(f32); /* argument unused */

void initEffectObjectFromLevelData(s32, char *);

extern char *D_main_8009EC10; /* name of the effect object the objective waits for */

#endif
