#ifndef RS64_AUDIO_GSM_H
#define RS64_AUDIO_GSM_H

#include "PR/ultratypes.h"

void decodeGsmRpe(s16 xmaxc, s16 Mc, u8 *xMc, void *erp);
void filterGsmLongTermSynthesis(s32 S, s16 Nc, s16 bc, void *erp);
void synthesizeGsmShortTermPhases(s32 S, s32 drp, s32 s);

#endif
