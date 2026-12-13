#ifndef MAIN_CONTROLLER_INPUT_H
#define MAIN_CONTROLLER_INPUT_H

#include "PR/ultratypes.h"

extern u32 gPreviousButtonsPressed[];
extern u32 gNewButtonsPressed[];

void setNewAndPreviousButtonsPressed(void);
u32  getControllerButtonAndStick(u8);
void initNewAndPreviousButtonsPressed(void);
s32  isControllerConnected(u8);
u32  readControllerInputs(u8);
u32  getControllerNewButtonsPressed(u8);
void waitForButtonsReleased(u8);
void unsetControllerNewButtonsPressed(u8, u32);
f32  getControllerStickXPercentageGated(u8);
f32  getControllerStickYPercentageGated(u8);
f32  getControllerStickXPercentage(u8);
f32  getControllerStickYPercentage(u8);

#endif
