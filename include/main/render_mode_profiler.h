#ifndef MAIN_RENDER_MODE_PROFILER_H
#define MAIN_RENDER_MODE_PROFILER_H

#include "PR/os.h"
#include "PR/mbi.h"

#include "common_types.h"

void setProfilerBarsEnabled(u8);
void recordFrameTimestamp(void);
u32  getTimeLow32(void);
u32  getTimeSinceLastFrame(void);
Gfx *emitProfilerBarSegment(Gfx*, u32, s16, u8, u8, u8);

#endif
