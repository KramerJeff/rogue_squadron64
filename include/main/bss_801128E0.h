#ifndef BSS_801128E0_H
#define BSS_801128E0_H

#include "PR/os.h"
#include "PR/mbi.h"
#include "PR/sptask.h"
#include "PR/ultratypes.h"
#include "main/display_list_builder.h" /* struct D_main_bss_8011D498_type */

// Commented out variables are fake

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
    /* 0x28 */ u32 frameId[3];     /* D_main_bss_8011A890 when the slot was allocated */
    /* 0x34 */ u32 dpTime[3];      /* RDP time (D_main_bss_80128D34) of the frame drawn into the slot */
} FbArbiter;

/* RSP/RDP scheduler flags, 0x8011A89B..0x8011A8A0.  One struct in the original (the asm derives the
   field addresses from one register); they are shared between threads and volatile: the target never
   fills a delay slot across an access and reloads them after each test. */
typedef struct {
    /* 0x0 */ volatile u8 dpDone;      /* cleared by the DP interrupt */
    /* 0x1 */ volatile u8 rspBusy;     /* a task is running on the RSP */
    /* 0x2 */ volatile u8 dpNotify;    /* signal D_main_8011A7E8 on the next DP interrupt */
    /* 0x3 */ volatile u8 gfxSent;     /* set when postSwapRdpReset sends the gfx task */
    /* 0x4 */ volatile u8 yieldState;  /* 0 gfx done, 1 gfx yielded, 2 audio ran alone */
    /* 0x5 */ volatile u8 audioActive; /* an audio task is pending or running */
} SpSchedFlags;

/* 0x8011A89A: one byte followed by the scheduler flags, one struct in the original.
   buildAndRegisterDefaultMaterial stores dpDone with a direct `sb %lo(sym+1)`, which gcc 2.7.2 only emits for a
   volatile field at a nonzero offset (at offset 0 of a symbol it forces the address into a register). */
typedef struct {
    /* 0x0 */ u8 unk0;           /* set by waitForPrevFrameDone, cleared by bufferArbiterProducerScanWait */
    /* 0x1 */ SpSchedFlags sched;
} SpSchedState;

struct FogRgb {
    u8 r, g, b;
};

/* The frame render state, 0x8011A870..0x8011A8BB: one object in the original. The target reaches some fields as
   offsets from another field's address (the fog colour as 8B8 - 0x45), which only happens within one symbol. */
struct FrameRenderState {
    /* 0x00 */ u8 unk00;               /* setRenderStateFlagByteOne; also read as a word with 01..03 */
    /* 0x01 */ u8 unk01;               /* setRenderStateFlagByteTwo: emitFrameRdpInitDl clearDepth */
    /* 0x02 */ u8 unk02;               /* setRenderStateFlagByteThree: emitFrameRdpInitDl clearColor */
    /* 0x03 */ struct FogRgb fog;      /* fog colour */
    /* 0x06 */ u8 pad06[2];
    /* 0x08 */ f32 fogNear;            /* fog start distance */
    /* 0x0C */ f32 fogFar;             /* fog end distance */
    /* 0x10 */ u16 overlayX0;          /* setScreenColorOverlay window */
    /* 0x12 */ u16 overlayY0;
    /* 0x14 */ u16 overlayX1;
    /* 0x16 */ u16 overlayY1;
    /* 0x18 */ u8 overlayR;            /* overlay colour */
    /* 0x19 */ u8 overlayG;
    /* 0x1A */ u8 overlayB;
    /* 0x1B */ u8 pad1B;
    /* 0x1C */ u8 overlayOn;
    /* 0x1D */ u8 overlayMode;
    /* 0x1E */ u8 overlayFrames;
    /* 0x1F */ u8 pad1F;
    /* 0x20 */ u32 frameCounter;       /* 8011A890: frames submitted */
    /* 0x24 */ s32 renderFrame;        /* 8011A894: stamp of the frame being built, never 0 */
    /* 0x28 */ u8 unk28;               /* 8011A898: setMissionLevelInitByte */
    /* 0x29 */ u8 frameIndex;          /* 8011A899: which of the two display list sets is built */
    /* 0x2A */ SpSchedState sched;     /* 8011A89A */
    /* 0x31 */ u8 pad31[3];
    /* 0x34 */ void (*siCallbacks[4])(void); /* 8011A8A4: registerSiCallback table */
    /* 0x44 */ u16 nMats;              /* 8011A8B4: material table size */
    /* 0x46 */ u8 pad46[2];
    /* 0x48 */ u32 bucketCount;        /* 8011A8B8: face depth buckets, (nMats + 1) * 2 */
}; // size 0x4C
extern struct FrameRenderState D_main_bss_8011A870;

/* Post-swap flags, 0x8011A8C8, set together by setPostSwapPendingFlags.  The VI thread clears
   rdpResetPending, so the two functions that wait on it read it with a volatile access; the plain
   set/clear stores show the field itself is not volatile. */
typedef struct {
    /* 0x0 */ u8 rdpResetPending; /* postSwapRdpReset still has to send the gfx task */
    /* 0x1 */ u8 ackPending;      /* waitForPostSwapAck still has to wait for it */
} PostSwapFlags;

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

extern u8          D_main_bss_801143B0[0x2000]; // video thread stack
extern s32         D_main_bss_801163D8[9];      // framebuffer partition addresses (partitionFramebufferMemory)
extern OSMesgQueue D_main_8011A420;
extern u8         *D_main_bss_8011A7D0;
extern u8         *D_main_bss_8011A7D8;
extern OSMesgQueue D_main_bss_8011A800;
extern OSMesgQueue D_main_bss_8011A818;
extern u32         D_main_bss_8011A838;
extern u32         D_main_bss_8011A83C;
extern s16         D_main_bss_8011A848;
extern u8         *D_main_bss_8011A850;
extern u8         *D_main_bss_8011A854;
extern u8          D_main_bss_8011A860[];
extern PostSwapFlags D_main_bss_8011A8C8;
extern s32         D_main_bss_8011A900;
extern s32         D_main_bss_8011A904;
extern u16         D_main_bss_8011A910;
extern u32         D_main_bss_8011A914;
extern u32         D_main_bss_8011A918;
extern u32         D_main_bss_8011A920;
extern u32         D_main_bss_8011DC4C;
extern Gfx        *D_main_bss_8011DC50;
extern u32         D_main_bss_8011DC54;
extern Gfx        *D_main_bss_8011DC58;
extern s32         D_main_bss_80128E90;
extern s32         D_main_bss_80128E94;
extern OSViMode    D_main_bss_80128D50[4];   // the four VI modes swapBufferWithViMode chooses from
extern OSMesgQueue D_main_bss_80128D10;
extern ViModeCopy  D_main_bss_80128C90;      // the current VI mode
extern OSMesgQueue D_main_bss_80128CF0;
extern volatile u8 D_main_bss_80128D2C;      // VI field being shown (osViGetCurrentField)
extern u32         D_main_bss_80128D34;
extern FbArbiter   D_main_bss_80128E98;      // 0x80128E98..0x80128ED7
extern s32         D_main_bss_80128ED8;
extern u32         D_main_bss_80128EDC;
extern u32         D_main_bss_80128EE0;

extern s32 D_main_bss_8011A844;
extern OSTask gspTask; /* the graphics task handed to the scheduler */

extern void *D_main_bss_801143AC;
extern void *D_main_bss_801163B4;
extern struct D_main_bss_8011D498_type D_main_bss_8011D498[4]; /* top of it is the SP task scheduler thread stack */

#endif
