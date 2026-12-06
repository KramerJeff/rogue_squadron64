#ifndef MAIN_VOICE_SUBTITLES_H
#define MAIN_VOICE_SUBTITLES_H

#include "PR/ultratypes.h"

void initVoiceSubtitleSystem(void);
void tickVoiceSubtitleDisplay(f32);
void setSubtitleOverlayScreenPos(s16, s16);
void freeSubtitleOverlay(void);
void setActiveVoiceLine(u16, u32);
void clearActiveVoiceLine(void);
struct subtitle_owner;
void linkHudNodeAndComputeScreenPos(struct subtitle_owner *);

#endif
