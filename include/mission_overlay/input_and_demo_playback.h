#ifndef MISSION_INPUT_AND_DEMO_PLAYBACK_H
#define MISSION_INPUT_AND_DEMO_PLAYBACK_H

#include "PR/ultratypes.h"
#include "PR/os.h"

#include "controller_settings.h"
#include "demo.h"

void applyDemoPlaybackSettings(void);
void applyDemoInputToPad(s32, struct demoInput*);
void clearControllerInputState(s32);
void initControllerBindings(void);
void updateControllerInputs(f32);
void loadControllerBindingPreset(s32, s32);
s32  countTrailingZeros16(u16);
void saveSettingsForDemoMission(void);
void restoreSettingsAfterDemo(void);
void loadDemoPlayback(s32);
f32  getDemoRecordedTimestep(f32);

extern struct demoInput *demoInputs;
extern u32 gDemoSavedSettingsFlags0;
extern u32 gDemoSavedSettingsFlags1;
extern u8  gDemoSavedControllerSetting;
extern u8  gDemoSavedVolumes[0x128]; // why is it so big???
extern f32 gStickNormalized[4][2];
extern f32 gControllerCountdowns[4][2];
extern union ControllerSettings gControllerBindings[4];
extern f32 gButtonHoldTime[4][0x10];
extern u16 gPressOnlyButtonMask[4];
extern OSContPad gPrevControllerPads[4];

#endif
