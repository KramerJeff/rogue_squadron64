#ifndef BSS_80130B10_H
#define BSS_80130B10_H

#include "PR/os.h"
#include "PR/ultratypes.h"

extern OSContPad gPolledControllerPads[];
extern f32 gMissionElapsedTime;

extern u32 D_main_bss_80130B4C; /* gGameSettings.unlockAndSettingsFlags[0] */
extern s32 D_main_bss_80130B50; /* gGameSettings.unlockAndSettingsFlags[1] */
extern s32 D_main_bss_80130B58;
extern u8 *gParticlePalette;
extern u8 *gParticleSprites;

#endif
