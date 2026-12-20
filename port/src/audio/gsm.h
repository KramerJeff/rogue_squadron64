#ifndef RS64_AUDIO_GSM_H
#define RS64_AUDIO_GSM_H

#include <stdint.h>

#include "PR/ultratypes.h"

void decodeGsmRpe(s16 xmaxc, s16 Mc, u8 *xMc, void *erp);
void filterGsmLongTermSynthesis(intptr_t S, s16 Nc, s16 bc, void *erp);
void synthesizeGsmShortTermPhases(intptr_t S, intptr_t drp, intptr_t s);
unsigned int rs64_gsm_frames(void);

#endif
