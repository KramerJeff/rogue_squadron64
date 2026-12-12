#ifndef MAIN_VIDEO_SCHEDULER_H
#define MAIN_VIDEO_SCHEDULER_H

#include "PR/os.h"
#include "PR/sptask.h"
#include "PR/ultratypes.h"
#include "common_types.h"

/* The frame buffer arbiter, 0x80128E98..0x80128ED7.  One struct in the original: the asm reaches its
   fields as offsets from one register.  In gcc 2.7.2 a constant-offset field access goes through
   memory_address, so its address gets a pseudo of its own that loop.c can hoist and cse can derive the
   other field addresses from (use_related_value); a variable-index field access stays sym+reg. */
typedef struct {
    /* 0x00 */ u32 fb[3];          /* framebuffer address of each slot */
    /* 0x0C */ u16 age[3];         /* retraces a queued slot has waited */
    /* 0x12 */ u8 state[3];        /* 0 free, 1 drawing, 2 drawn, 3 queued, 4 swap requested, 5 on screen */
    /* 0x15 */ u8 count;           /* number of slots in use */
    /* 0x16 */ u8 shownRetraces;   /* retraces the frame on screen has been shown for */
    /* 0x17 */ u8 minRetraces;     /* retraces a frame stays on screen before the next one may replace it */
    /* 0x18 */ u32 shownStart;     /* osGetTime when the frame on screen was first shown */
    /* 0x1C */ s32 lastShownTime;  /* time the previous frame was on screen, -1 before the first one */
    /* 0x20 */ s32 lastDpTime;     /* its RDP time */
    /* 0x24 */ s32 lastFrameId;    /* its frame counter */
    /* 0x28 */ u32 frameId[3];     /* gFrameRenderStateFrameCounter when the slot was allocated */
    /* 0x34 */ u32 dpTime[3];      /* RDP time (gGfxTaskDpTime) of the frame drawn into the slot */
} FbArbiter;

/* The current VI mode, 0x80128C90.  The game also writes the two vStart words by halves (high half
   = first active line, low half = last), so it is a union with a halfword view. */
typedef union {
    OSViMode mode;
    u16 half[sizeof(OSViMode) / 2];
} ViModeCopy;
#define VI_VSTART0_HI 0x18 /* half index of fldRegs[0].vStart, high half */
#define VI_VSTART0_LO 0x19
#define VI_VSTART1_HI 0x22 /* fldRegs[1].vStart */
#define VI_VSTART1_LO 0x23
#define VI_FLDREGS_HALVES (sizeof(OSViFieldRegs) / 2)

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
