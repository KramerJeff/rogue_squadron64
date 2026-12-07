#ifndef MAIN_DISPLAY_LIST_BUILDER_H
#define MAIN_DISPLAY_LIST_BUILDER_H

#include "PR/ultratypes.h"
#include "PR/mbi.h"

#include "hob.h"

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

struct D_main_bss_80117C08_type {
    struct D_main_bss_80117C08_type *next; /* 0x00 */
    Gfx  *dl;                                     /* 0x04 */
    Mtx  *mtx;                                    /* 0x08 */
    UNIDENTIFIED_TYPE *node;                      /* 0x0C scene node that produced dl */
    u8    depthOnly;                              /* 0x10 1 when the mesh has no ordered-draw part */
    u8    pad11[3];                               /* 0x11 I do not trust the compiler to put this padding here */
}; // size 0x14

struct D_main_bss_8011D498_type {
    struct D_main_bss_80117C08_type *meshBuckets[0x40]; /* 0x000 depth buckets of gDepthDrawEntries */
    struct D_main_bss_80117C08_type *textBuckets[0x20]; /* 0x100 depth buckets of text DL refs (TextDlRef) */
}; // size 0x180

extern struct gMaterialSlots *gMaterialSlots;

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
