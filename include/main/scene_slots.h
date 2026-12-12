#ifndef MAIN_SCENE_SLOTS_H
#define MAIN_SCENE_SLOTS_H

#include "main/scene_slot_types.h"

extern struct ScenePlayerMtxSlot gPlayerCraftMatrices[];
extern struct CameraObject gPlayerViewCameras[][6];
extern struct SceneViewSlot *gActiveViewSlot; /* the active slot */
extern struct CameraObject gPlayerAuxCameras[][4];
extern struct SceneViewSlot gSceneViewSlots[];

#endif
