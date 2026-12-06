#ifndef MAIN_SPEECH_PLAYBACK_H
#define MAIN_SPEECH_PLAYBACK_H

#include "PR/ultratypes.h"

u8   initSpeechSubsystem(u8, u8);
void applySpeechVolumeScalar(f32);
void tickSpeechSubsystem(f32);
void resetSpeechSubsystem(void);
s32  finalizeCurrentSpeechBuffer(void);
void clearSpeechActiveFlags(void);
void beginSpeechTimingWindow(void);
void endSpeechTimingWindow(void);
s32  isSpeechBusyOrQueued(void);

/* Definitions in main/speech_playback.c. */
u8 enqueueSpeechClip(u32 clip, u8 vol);
void playSpeechClip(s32 clip, u8 arg1, f32 time, u16 flags);
void queueSpeechClipWithPriority(u32 clip, u8 arg1, f32 time, u16 flags);
void initSpeechPlaybackState(void);
void setSpeechVolume(u8 arg0);
u8 isSpeechSlotActive(u8 arg0);
void stopSpeechSlotIfActive(u8 slot);
void stopAllSpeechSlots(void);
void advanceSpeechRingAndStopHead(void);
void playSpeechClipGated(u32 arg0, u8 arg1, f32 arg2, u8 arg3);

#endif
