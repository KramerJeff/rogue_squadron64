#ifndef MAIN_VIDEO_SCHEDULER_H
#define MAIN_VIDEO_SCHEDULER_H

#include "common_types.h"

void awaitFrameSyncMesgBlock(void);
void signalFrameSyncMesgNonblock(void);
void viRetraceHandlerThread(void);
void yieldCurrentThread(void);
s32  getInactiveBufferIndex(void);
void spTaskSchedulerThread(void);
void yieldFromSpThread(void);
void yieldFromGfxFrame(void);
s32  requestViFeatureChange(s32);
s32  beginSceneRenderFrame(s32);
void clearPendingViChanges(void);
void applyPendingViChanges(void);
void swapBufferWithViMode(void);
void selectAndApplyViMode(void);
s32  computeFramebufferByteSize(void);
void readBufferSwapState(s32*, s32*, s32*);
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

void initVideoSubsystem(s16 width, s16 height, u16 top, u16 bottom, s16 bpp, u8, u8, u8, u8, u8, u8, u8, u8 is32bit,
                        u32 *fbs, u8 minRetraces, u8 noThreads);

#endif
