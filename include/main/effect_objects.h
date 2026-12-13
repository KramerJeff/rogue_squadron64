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

// One entry of a craftCameraDefTables table: the starting state of one effect object.
struct UnkEffectPieceDef {
    u16 viewMode;   /* -> obj->unk04 */
    u16 motionMode; /* -> obj->unk02 */
    u16 flags;      /* -> obj->unk00 */
    u16 pad06;
    f32 speed;      /* -> obj->unk98, unk9C, unkA0 */
    f32 pos[3];
    f32 ang[3];
    f32 vel[3];
    f32 acc[3];
}; // size 0x3C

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

extern struct UnkEffectPieceDef gXWingCameraDefs[6];
extern char *gCableCamItemName;

#endif
