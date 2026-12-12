#ifndef MAIN_MAIN_GAME_LOOP_H
#define MAIN_MAIN_GAME_LOOP_H

#include "PR/os.h"
#include "PR/ultratypes.h"

extern OSContPad gPolledControllerPads[];
extern f32 gMissionElapsedTime;

void mainGameLoop(s32*);

#endif
