#ifndef MAIN_SPEECH_PLAYBACK_H
#define MAIN_SPEECH_PLAYBACK_H

#include "PR/ultratypes.h"

u8   initSpeechSubsystem(u8, u8);
void applySpeechVolumeScalar(f32);
void tickSpeechSubsystem(f32);
void resetSpeechSubsystem(void);
s32  finalizeCurrentSpeechBuffer(void);
void clearSpeechActiveFlags(void);
void holdSpeechQueue(void);
void releaseSpeechQueue(void);
s32  isSpeechIdle(void);

/* Definitions in main/speech_playback.c. */
u8 enqueueSpeechClip(u32 clip, u8 vol);
void playSpeechClip(s32 clip, u8 volume, f32 delay, u16 flags);
void queueSpeechClipWithPriority(u32 clip, u8 volume, f32 delay, u16 flags);
void fadeOutSpeechAndLockQueue(void);
void setSpeechVolume(u8 volume);
u8 isSpeechSlotActive(u8 slot);
void stopSpeechSlotIfActive(u8 slot);
void stopAllSpeechSlots(void);
void stopNewestSpeechSlot(void);
void playSpeechClipGated(u32 clip, u8 volume, f32 delay, u8 onlyWhenQueueEmpty);

#endif
