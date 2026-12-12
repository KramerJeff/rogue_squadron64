#ifndef MAIN_EFFECT_OBJECTS_H
#define MAIN_EFFECT_OBJECTS_H

#include "PR/ultratypes.h"
#include "common_types.h"
#include "rs_math.h"

void initSceneViewSlots(void);
void transitionFromDropCamera(s32);
void computeAimAnglesFromObjectPositions(Mat4x3, Mat4x3, Vec3f, f32);
void resetSceneNodeShakeStateArray(void);
void computeAimAnglesFromPoints(Vec3f, Vec3f, Vec3f, f32);

/* Definitions in main/effect_objects.c. */
struct CameraObject;
struct inner_player_struct;
struct UnkSceneRegistrant;
struct UnkTransformNode;
struct UnkSceneVec3Words;
void keepCameraAboveTerrain(struct CameraObject *obj);
void orbitCameraAroundTarget(struct CameraObject *obj, f32 dt);
void switchToPlayerViewCamera(s32 idx, s32 view, u8 copy);
void switchToPlayerAuxCamera(s32 idx, s32 view, u8 copy);
void startCrashOrbitCamera(struct inner_player_struct *player);
void updateNpcTrackCameraEye(s32 idx, f32 unused);
void startNpcTrackCamera(s32 player, u16 npcIndex);
void resetPlayerViewCamerasForCraft(s32 idx);
void updateSceneViewCameras(f32 dt);
void renderSceneViewSlots(void);
void setupPlayerViewCamerasByCraft(s32 player, s32 craftType, void *frame);
void setViewCameraAndInvertRotation(u8 *camBlock, struct UnkSceneRegistrant *camera);
void initTransformNodeFromVectors(struct UnkTransformNode *node, struct UnkSceneVec3Words *pos, struct UnkSceneVec3Words *angles);
void startCameraTransition(s32 idx, struct CameraObject *from, struct CameraObject *to, void *lookTarget, f32 duration, f32 delay);
void requestCableCam(s32 player);
void clearSceneViewLists(void);
void updateCamerasAndViewMatrices(f32 dt);

void startLevelDatCamera(s32, char *);

extern char *gCutsceneCameraItemName; /* name of the effect object the objective waits for */
extern char *gCableCamItemName;

#endif
