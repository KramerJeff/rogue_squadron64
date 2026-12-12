#ifndef MAIN_DISPLAY_LIST_BUILDER_H
#define MAIN_DISPLAY_LIST_BUILDER_H

#include "PR/os.h"
#include "PR/ultratypes.h"
#include "PR/mbi.h"

#include "hob.h"

/* RSP/RDP scheduler flags, 0x8011A89B..0x8011A8A0.  One struct in the original (the asm derives the
   field addresses from one register); they are shared between threads and volatile: the target never
   fills a delay slot across an access and reloads them after each test. */
typedef struct {
    /* 0x0 */ volatile u8 dpDone;      /* cleared by the DP interrupt */
    /* 0x1 */ volatile u8 rspBusy;     /* a task is running on the RSP */
    /* 0x2 */ volatile u8 dpNotify;    /* signal gDpDoneMesgQueue on the next DP interrupt */
    /* 0x3 */ volatile u8 gfxSent;     /* set when postSwapRdpReset sends the gfx task */
    /* 0x4 */ volatile u8 yieldState;  /* 0 gfx done, 1 gfx yielded, 2 audio ran alone */
    /* 0x5 */ volatile u8 audioActive; /* an audio task is pending or running */
} SpSchedFlags;

/* 0x8011A89A: one byte followed by the scheduler flags, one struct in the original.
   initRenderSubsystem stores dpDone with a direct `sb %lo(sym+1)`, which gcc 2.7.2 only emits for a
   volatile field at a nonzero offset (at offset 0 of a symbol it forces the address into a register). */
typedef struct {
    /* 0x0 */ u8 frameInProgress; /* set by waitForPrevFrameDone, cleared by bufferArbiterProducerScanWait */
    /* 0x1 */ SpSchedFlags sched;
} SpSchedState;

struct FogRgb {
    u8 r, g, b;
};

/* The frame render state, 0x8011A870..0x8011A8BB: one object in the original. The target reaches some fields as
   offsets from another field's address (the fog colour as 8B8 - 0x45), which only happens within one symbol. */
struct FrameRenderState {
    /* 0x00 */ u8 clearEnabled;        /* setClearEnabled; also read as a word with 01..03 */
    /* 0x01 */ u8 clearDepth;          /* setClearDepth: emitFrameClearDl clearDepth */
    /* 0x02 */ u8 clearColorEnabled;   /* setClearColorEnabled: emitFrameClearDl clearColor */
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
    /* 0x28 */ u8 fogEnabled;          /* 8011A898: setFogEnabled */
    /* 0x29 */ u8 frameIndex;          /* 8011A899: which of the two display list sets is built */
    /* 0x2A */ SpSchedState sched;     /* 8011A89A */
    /* 0x31 */ u8 pad31[3];
    /* 0x34 */ void (*siCallbacks[4])(void); /* 8011A8A4: registerSiCallback table */
    /* 0x44 */ u16 nMats;              /* 8011A8B4: material table size */
    /* 0x46 */ u8 pad46[2];
    /* 0x48 */ u32 bucketCount;        /* 8011A8B8: face depth buckets, (nMats + 1) * 2 */
}; // size 0x4C

/* Post-swap flags, 0x8011A8C8, set together by setPostSwapPendingFlags.  The VI thread clears
   rdpResetPending, so the two functions that wait on it read it with a volatile access; the plain
   set/clear stores show the field itself is not volatile. */
typedef struct {
    /* 0x0 */ u8 rdpResetPending; /* postSwapRdpReset still has to send the gfx task */
    /* 0x1 */ u8 ackPending;      /* waitForPostSwapAck still has to wait for it */
} PostSwapFlags;

struct DisplayListBuffer {
    struct DisplayListBuffer *next; /* 0x000 */
    struct DisplayListBuffer *prev; /* 0x004 */
    Gfx displayList[0x20];          /* 0x008 */
}; // size 0x108

struct gMaterialSlots {
    /* 0x0 */ u16 material_type;
    /* 0x2 */ u16 textureSlot;
}; // size 0x4

struct timeSnapshotFiller_arg0 {
    u32 frameCounter;     /* 0x00 */
    u32 prevFrameCounter; /* 0x04 */
    u32 swapState;        /* 0x08 */
    f32 swapTimeA;        /* 0x0C */
    f32 swapTimeB;        /* 0x10 */
    f32 swapTimeAvgA;     /* 0x14 */
    f32 swapTimeAvgB;     /* 0x18 */
    f32 viPeriodSec;      /* 0x1C */
    f32 frameDeltaSec;    /* 0x20 */
    f32 snapshotDeltaSec; /* 0x24 */
}; // size 0x28

struct DepthDrawEntry {
    struct DepthDrawEntry *next; /* 0x00 */
    Gfx  *dl;                                     /* 0x04 */
    Mtx  *mtx;                                    /* 0x08 */
    UNIDENTIFIED_TYPE *node;                      /* 0x0C scene node that produced dl */
    u8    depthOnly;                              /* 0x10 1 when the mesh has no ordered-draw part */
    u8    pad11[3];                               /* 0x11 I do not trust the compiler to put this padding here */
}; // size 0x14

struct RenderPassBuckets {
    struct DepthDrawEntry *meshBuckets[0x40]; /* 0x000 depth buckets of gDepthDrawEntries */
    struct DepthDrawEntry *textBuckets[0x20]; /* 0x100 depth buckets of text DL refs (TextDlRef) */
}; // size 0x180

extern struct gMaterialSlots *gMaterialSlots;

extern struct FrameRenderState gFrameRenderState;
extern u8          gVideoThreadStack[0x2000]; // video thread stack
extern s32         gVideoBufferAddresses[9];      // framebuffer partition addresses (partitionFramebufferMemory)
extern OSMesgQueue gSpSchedMesgQueue;
extern u8         *gTlutArenaLow;
extern u8         *gTextureArenaNext;
extern OSMesgQueue gAudioTaskDoneMesgQueue;
extern OSMesgQueue gGfxTaskDoneMesgQueue;
extern u32         gScreenWidth;
extern u32         gScreenHeight;
extern s16         gFramebufferBpp;
extern u8         *gTextureArenaStart;
extern u8         *gTextureArenaEnd;
extern u8          gVideoFlags[];
extern PostSwapFlags gPostSwapFlags;
extern s32         gPrevFrameRetraceTime;
extern s32         gFrameRetraceDelta;
extern u16         gViewportY1;
extern u32         gCpuFrameTime;
extern u32         D_main_bss_8011A918;
extern u32         gDpBufBusyTime;
extern u32         gDpTmemBusyTime;
extern Gfx        *gFrameDLChunkLink;
extern u32         gDpPipeBusyTime;
extern Gfx        *gDisplayListHead;

extern s32 gDisplayFullHeight;

extern void *gMaterialNames;
extern void *gMaterialParamsTable;
extern struct RenderPassBuckets gRenderPassBuckets[4]; /* top of it is the SP task scheduler thread stack */

s32  registerSiCallback(void (*)(void));
void unregisterSiCallback(void (*)(void));
void clearSiCallbacks(void);
void heapFreeListInsert(struct DisplayListBuffer*);
void releaseFrameDLChunks(void);
s32  countFreeDLChunkBytes(void);
struct DisplayListBuffer *reclaimDisplayListChunk(void);
Gfx *allocateDisplayListBuffer(void);
Gfx *allocVtxChunk(void);
Gfx *allocColChunk(void);
Gfx *allocFaceRefChunk(void);
Gfx *allocPatchChunk(void);
void drainMeshReleaseQueue(void);
s32  enqueueMeshForDeferredRelease(struct meshdef1*);
void recordDLPatch(Gfx*, s32, u32);
Gfx *openVtxLoad(Gfx*, u32);
void emitScreenOverlayFill(void);
s32  disableScreenColorOverlay(void);
s32  frameStartReset(void);
s32  resetMeshFrameStamp(struct meshdef1*);
s32  waitForPrevFrameDone(void);
s32  beginFrameDLChunk(void);
s32  initRenderStateArrays(void);
s32  drawFrameProfilerBars(void);
void computeFrameDeltaTime(void);
s32  timeSnapshotFiller(struct timeSnapshotFiller_arg0*);
void bufferArbiterProducerScanWait(void);
s32  submitGfxFrame(void);
Gfx *openColLoad(Gfx*, u32);
s32  selectRenderPresetByIndex(u8);
s32  selectSecondaryPresetByIndex(u8);
s32  setFogEnabled(s8);
s32  resetMaterialPoolWrapper(void);
s32  freeRenderSubsystemResources(void);
s32  setClearRectList(void *);
s32  setScreenColorOverlay(s32, s32, s32, s32, u16, u8, u8, u8);
struct SceneRenderCtx;
s32  processMeshdef1ForLod(struct meshdef1 *, f32 (*)[3], struct SceneRenderCtx *);
s32  setClearColor(s32, s32, s32);
s32  setClearEnabled(s32);
s32  setClearDepth(s32);
s32  setClearColorEnabled(s32);
s32  setFogParams(s32, s32, s32, f32, f32);
s32  setFogColor(s32, s32, s32);
void setViewAspectScale(f32);

s32 initVideoBootWrapper(s16, s16, u16, u16, s16, s32, s32, s32, s32, s32, s32, s32, s32, s32, u32, s32, s32, s32);
u8 advanceVideoFrame(s16, s16, u16, u16, s16, s32, s32, s32, s32, s32, s32, s32, s32, s32, u32, u8, u16, u16);
struct CameraSetup;
s32 setupCameraMatrices(struct CameraSetup *);

#endif
