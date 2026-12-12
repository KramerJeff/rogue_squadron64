#ifndef MAIN_VIDEO_SCHEDULER_H
#define MAIN_VIDEO_SCHEDULER_H

#include "PR/os.h"
#include "PR/sptask.h"
#include "PR/ultratypes.h"
#include "common_types.h"

#include "main/video_types.h"

extern s32         gPendingViSetFlags;
extern s32         gPendingViClearFlags;
extern OSViMode    gViModes[4];   // the four VI modes swapBufferWithViMode chooses from
extern OSMesgQueue gFbArbiterLockMesgQueue;
extern ViModeCopy  gCurrentViMode;      // the current VI mode
extern OSMesgQueue gRetraceWaitMesgQueue;
extern volatile u8 gViCurrentField;      // VI field being shown (osViGetCurrentField)
extern u32         gGfxTaskDpTime;
extern FbArbiter   gFbArbiter;      // 0x80128E98..0x80128ED7
extern s32         gLastRetraceTime;
extern u32         gDpDoneTime;
extern u32         gRspGfxTime;

extern OSTask gspTask; /* the graphics task handed to the scheduler */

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
