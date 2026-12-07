#ifndef BSS_80130B10_H
#define BSS_80130B10_H

#include "PR/os.h"
#include "PR/ultratypes.h"

extern OSContPad gPolledControllerPads[];
extern f32 gMissionElapsedTime;

extern u32 gGameSettingsFlags0; /* gGameSettings.unlockAndSettingsFlags[0] */
extern s32 gGameSettingsFlags1; /* gGameSettings.unlockAndSettingsFlags[1] */
extern s32 gGameSettingsCheatCodeFlags;
extern u8 *gParticlePalette;
extern u8 *gParticleSprites;

#endif
