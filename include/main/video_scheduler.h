#ifndef MAIN_VIDEO_SCHEDULER_H
#define MAIN_VIDEO_SCHEDULER_H

#include "common_types.h"

void lockFbArbiter(void);
void unlockFbArbiter(void);
void viRetraceHandlerThread(void);
void yieldCurrentThread(void);
s32  getInactiveBufferIndex(void);
void spTaskSchedulerThread(void);
void yieldFromSpThread(void);
void yieldFromGfxFrame(void);
s32  requestViFlagsSet(s32 flags);
s32  requestViFlagsClear(s32 flags);
void clearPendingViChanges(void);
void applyPendingViChanges(void);
void swapBufferWithViMode(void);
void selectAndApplyViMode(void);
s32  computeFramebufferByteSize(void);
void getLastFrameTimes(s32 *frameId, s32 *shownTime, s32 *dpTime);
void bufferArbiterProducerMark(void);
void waitOnVideoQueue(void);
void bufferArbiterMarkSlotReady(void);
s32  bufferArbiterAllocSlot(u8);
s32  acquireFreeBufferSlot(void);
void postSwapRdpReset(void);
void setPostSwapPendingFlags(void);
void waitForPostSwapAck(void);
void clearPostSwapPendingFlags(void);
void dpInterruptHandlerThread(void);

void initVideoSubsystem(s16 width, s16 height, u16 top, u16 bottom, s16 bpp, u8 antialias, u8 ditherFilter, u8 divot,
                        u8 gamma, u8 interlace, u8 sharedFramebuffer, u8 fieldModes, u8 is32bit,
                        u32 *fbs, u8 minRetraces, u8 noThreads);

#endif
