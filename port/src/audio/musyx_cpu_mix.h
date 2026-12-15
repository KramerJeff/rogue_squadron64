#ifndef RS64_AUDIO_MUSYX_CPU_MIX_H
#define RS64_AUDIO_MUSYX_CPU_MIX_H

#include "PR/ultratypes.h"

typedef struct RS64MixJob {
    u32 src;
    u32 dst;
    u32 count;
    u32 pad0C;
    u32 step;
    s32 scale;
    u32 end;
    u32 loop;
} RS64MixJob;

typedef struct RS64MixState {
    s32 acc;
    s32 delta;
    s16 next;
    u16 frac;
    u8 pad0C[2];
    u8 first;
    u8 pad0F;
} RS64MixState;

extern u16 D_main_800A1790[256];
extern s32 D_main_800A1990[1424];

void resampleVoicePointTableSamples(RS64MixJob *job, RS64MixState *state);
void resampleVoiceLutSamples(RS64MixJob *job, RS64MixState *state, u8 first);
void resampleVoiceConstantSamples(RS64MixJob *job, RS64MixState *state, u8 first);
void resampleVoiceLutSamplesPacked(RS64MixJob *job, RS64MixState *state, u8 first);
void copyVoiceSamplesS16(RS64MixJob *job);
void copyVoiceSamplesLut(RS64MixJob *job);
void zeroAudioBufferWords(void *dst, u32 count);
void decodeAdpcmSampleBlock(const u8 *src, s16 *dst);
void expandBytesToPcm16ViaTable(const u8 *src, u16 *dst, u32 count);

#endif
