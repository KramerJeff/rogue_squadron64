#ifndef MAIN_MAIN_GAME_LOOP_H
#define MAIN_MAIN_GAME_LOOP_H

#include "PR/os.h"
#include "PR/ultratypes.h"

extern OSContPad gPolledControllerPads[];
extern f32 gMissionElapsedTime;

extern u32 gGameSettingsFlags0; /* gGameSettings.unlockAndSettingsFlags[0] */
extern s32 gGameSettingsFlags1; /* gGameSettings.unlockAndSettingsFlags[1] */
extern s32 gGameSettingsCheatCodeFlags;

void mainGameLoop(s32*);

#endif
