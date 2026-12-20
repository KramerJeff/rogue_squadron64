#ifndef RS64_AUDIO_MUSYX_VOICE_H
#define RS64_AUDIO_MUSYX_VOICE_H

#include "PR/ultratypes.h"

typedef struct RS64SampleInfo {
    u32 info;
    u32 addr;
    u32 offset;
    u32 length;
    u32 loop;
    u32 loopLength;
    u8 compType;
} RS64SampleInfo;

typedef struct RS64MusyxVoice {
    u8 active;
    u8 keyOn;
    u16 flags;
    u16 pitch;
    u16 pad06;
    f64 position;
    u32 unk10;
    u32 playPos;
    u16 unk18[8];
    u16 adsrAttack;
    u16 adsrDecay;
    f32 adsrSustain;
    u16 adsrRelease;
    u16 pad32;
    u32 sampleAddr;
    u32 sampleLength;
    u32 sampleLoop;
    u32 sampleLoopLength;
    s16 volRight;
    s16 volLeft;
    s16 volSpan;
    s16 volAux;
    u32 unk4C[3];
    u16 envTime;
    u16 pad5A;
    f32 envLevel;
    u32 envDelta;
    f32 envTarget;
    f32 envStart;
    u8 envState;
    u8 compType;
    u16 pad6E;
    u32 unk70[5];
    u8 unk84;
    u8 stopped;
    u16 pad86;
} RS64MusyxVoice;

extern RS64MusyxVoice *rs64_musyx_voices;

void musyxInitVoiceFromSample(s32 voice, RS64SampleInfo *sample, u8 flags);
void musyxStartVoiceRelease(u8 voice, s32 mode);
void musyxStoreVoiceAdsrParams(u8 voice, u16 *adsr);
void musyxTriggerVoiceAttack(s32 voice);
void musyxStopVoice(s32 voice);
void noopHandler_80092388(s32 voice);
void musyxSetVoicePitchBend(s32 voice, u16 pitch);
void setVoiceModulationParams(s32 voice, s32 vol, s32 pan, s32 span, s32 aux);
void hwBreak(s32 voice);
void beginVoiceFadeRelease(s32 voice);
void deactivateVoice(s32 voice);
u8 hwIsActive(s32 voice);
s32 hwGlobalActivity(void);
u32 hwGetPos(s32 voice);
void writebackDCacheHalfwords(u16 *data, u32 count);
void copyFourHalfwordsWriteback(u16 *data, u32 index);

#endif
