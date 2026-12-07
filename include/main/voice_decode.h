#ifndef MAIN_VOICE_DECODE_H
#define MAIN_VOICE_DECODE_H

#include "PR/ultratypes.h"

/* Definitions in main/voice_decode.c. */
struct VoiceDecodeState;
s32 decodeAndFillVoiceBlock(struct VoiceDecodeState *, u8 *out);

#endif
