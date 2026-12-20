#ifndef RS64_AUDIO_PITCH_H
#define RS64_AUDIO_PITCH_H

#include "PR/ultratypes.h"

s32 musyxComputeNotePlaybackRate(u8 note, s32 sampleInfo);
s32 divideByMixerBaseFrequency(u16 value);
u16 scaleFixedPointByRatioA(u16 value);
u16 scaleFixedPointByRatioB(u16 value);
u16 scaleByPitchTableA(u16 value, u8 index);
u16 scaleByPitchTableB(u16 value, u8 index);
void computeNoteRatePairFromTableA(u16 bend, u32 *lo, u32 *hi, u16 pitch);
void computeNoteRatePairFromTableB(u16 bend, u32 *lo, u32 *hi, u16 pitch);
void computeVoiceVolumePanCoefficients(s16 *left, s16 *right, s32 volume, s32 pan, s32 span, s16 *spanOut,
                                       s32 aux, s16 *auxOut);

#endif
