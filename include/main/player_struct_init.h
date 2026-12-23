#ifndef MAIN_PLAYER_STRUCT_INIT_H
#define MAIN_PLAYER_STRUCT_INIT_H

#include "PR/os.h"
#include "PR/ultratypes.h"

extern s32  gDataManifestSlot;
extern OSId gMainLoopWorkerId;

extern s16 gHudHighResVariant;
extern s16 gHighResTextureVariant;
extern u32 gFrameCounter;
extern s32 gMissionDifficulty;
extern u8  D_main_bss_80138058[];
extern u8  gDebugFreeCameraActive;

void initPlayerStructs(void);

#endif
