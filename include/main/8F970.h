#ifndef MAIN_8F970_H
#define MAIN_8F970_H

#include "PR/ultratypes.h"
#include "echo_config.h"

void waitForMusyXAudioTaskDone(void);
void hwDisableIrq(void);
void hwEnableIrq(void);
void shutdownAudioEngine(void);
void hwBreak(s32);
u8   hwIsActive(s32);
s32  hwGlobalActivity();
void setEchoConfig(struct EchoConfig*);
void musyxInitVoiceFromSample(s32, void*, u8);
void freeAudioScratchBuffer(void);
f32  sqrtf_recomp(f32);

#endif
