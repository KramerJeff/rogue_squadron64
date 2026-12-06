#ifndef MAIN_VI_MODE_TIMING_H
#define MAIN_VI_MODE_TIMING_H

#include "PR/ultratypes.h"

u32  computeElapsedMillis(void);
f32  getViModePeriod(void);
u8   getViModeType(void);
void setViModeType(void);
u8   getOsResetType(void);

#endif
