// The renderer's display list builder: DisplayListBuffer chunk allocation (gDLChunkFreeList), the per-frame and
// per-mesh chunk lists (DL, vertex, colour, face-ref, patch), the vertex cache, the material/depth face buckets,
// the scene graph walk (traverseSceneGraphRecursive -> processSceneNode -> the mesh renderers), glyph grids
// (drawGlyphGrid) and the gfx task submission (submitGfxFrame).
// Entry points: initRenderSubsystem / initVideoBootWrapper / advanceVideoFrame (init),
// frameStartReset, setupCameraMatrices (one camera pass), beginFrameDLChunk, submitGfxFrame.
#include "common.h"

#include "PR/sptask.h"
#include "main/bss_801128E0.h"
#define enqueueMeshForDeferredRelease enqueueMeshForDeferredRelease_hdr
#include "main/display_list_builder.h"
#undef enqueueMeshForDeferredRelease
#include "main/video_scheduler.h"
#include "main/texture_loader.h"
#include "main/render_mode_profiler.h"
#include "main/debug_text.h"
#include "main/math_vec_trig.h"
#include "main/192E0.h"
#include "main/string_utils.h"
#include "compiler/gcc/string.h"

extern u32 gBucketClearsPerFrame; // buckets cleared per frame

struct MaterialParams {
    f32 misc_float;
    f32 one;
    u32 zero;
    u8 alwaysa;
    u8 pad[3];
}; // size 0x10

struct MaterialParams gDefaultMaterialParams = { 1.0f, 1.0f, 0, 0, { 0, 0, 0 } };
u8 gScreenOverlayFillPending = 0;
u8 D_main_80037651 = 0;
u16 D_main_80037652 = 0;
u32 D_main_80037654 = 0;
u32 gFrameInitDisplayList[65] = {
    0x00000000, 0x00000000,
    0xB6000000, 0x001F3204,
    0xB7000000, 0x00800005,
    0xBC000404, 0x00000002,
    0xBC000C04, 0x00000002,
    0xBC001404, 0x0000FFFE,
    0xBC001C04, 0x0000FFFE,
    0xBA001701, 0x00000000,
    0xBA000801, 0x00000000,
    0xB9000002, 0x00000000,
    0xBA000402, 0x00000030,
    0xBA001102, 0x00000000,
    0xBA000903, 0x00000C00,
    0xF9000000, 0x00000080,
    0xB8000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000, 0x00000000,
    0x00000000,
};
s32 gMaterialRenderPresetModeTable[1] = { 0 };
s32 gRenderPresetModeTable[3] = { 0xC0, 0, 0x40 };
s32 gMaterialSecondaryPresetModeTable[1] = { 0x80 };
s32 gSecondaryPresetModeTable[4] = { 0x30, 0, 0x10, 0x20 };
u32 gIdentityFixedMtx[16] = { 0x00010000, 0, 1, 0, 0, 0x00010000, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 };

// Interim BSS externs
extern s32 gDepthDrawEntryCount;
extern struct DisplayListBuffer  *gDLChunkFreeList;
extern Gfx **gFaceRefBlock;
extern u8 gFaceRefCount;
extern Gfx *gDLChunkEnd;
extern struct DisplayListBuffer **gCurDLChunkHead;
extern s32 gRenderPassCount;
extern struct DepthDrawEntry gDepthDrawEntries[0x200];
extern Gfx *gColLoadCmd;
extern Gfx *gColLoadBuf;
extern u8 gColLoadCount;
extern Gfx *gVtxLoadCmd;
// The vertex buffer being filled and its fill count. One struct in the original: the asm reaches the
// buffer at -4 from a register holding &count.
struct FaceVtxLoad {
    Gfx *buf;
    u8 count;
};
extern struct FaceVtxLoad gVtxLoad;
extern s32 gTextDLCount;
extern s32 gTextDlRefCount;
extern struct DisplayListBuffer **gCurColChunkList;
extern struct DisplayListBuffer **gCurFaceRefChunkList;
extern struct DisplayListBuffer **gCurPatchChunkList;
extern struct DisplayListBuffer **gCurVtxChunkList;
extern struct DisplayListBuffer **gCurDLChunkTail;
extern u32 *gDLPatchBlock; /* a block of words: segment offset | tag << 24 */
extern u8 gDLPatchCount[]; // I really do not like this being an array, but code usage and BSS variable suggest that that is the case
extern s32 gOrderedDrawCount;

s32 registerSiCallback(void (*callback)()) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (gFrameRenderState.siCallbacks[i] != NULL) continue;
        gFrameRenderState.siCallbacks[i] = callback;
        return 1;
    }
    return 0;
}

void unregisterSiCallback(void (*callback)(void)) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (gFrameRenderState.siCallbacks[i] == callback) {
            gFrameRenderState.siCallbacks[i] = NULL;
            break;
        }
    }
}

void clearSiCallbacks(void) {
    s32 i;

    for (i = 3; i >= 0; i--) {
        gFrameRenderState.siCallbacks[i] = NULL;
    }
}

void heapFreeListInsert(struct DisplayListBuffer *chunks) {
    struct DisplayListBuffer *last;

    if (chunks != NULL) {
        last = chunks;
        if (chunks->next != NULL) {
            do {
                last = last->next;
            } while (last->next != NULL);
        }
        last->next = gDLChunkFreeList;
        if (gDLChunkFreeList != NULL) {
            gDLChunkFreeList->prev = last;
        }
        gDLChunkFreeList = chunks;
        gDLChunkFreeList->prev = NULL;
    }
}

extern struct DisplayListBuffer *gFrameDLChunkHeads[];
extern struct DisplayListBuffer *gFrameDLChunkTails[];
extern struct DisplayListBuffer *gFrameVtxChunks[];
extern struct DisplayListBuffer *gFrameColChunks[];
extern struct DisplayListBuffer *gFramePatchChunks[];
extern struct DisplayListBuffer *gFrameFaceRefChunks[];

// Points the current-frame list pointers at this frame's slots. releaseFrameDLChunks and three emitters end with it.
// The frame index is a struct field, so releaseFrameDLChunks's reads of it after the list stores are in_struct (gcc 2.7.2
// MEM_IN_STRUCT): they conflict with those in_struct array stores and are reloaded after each one, as in the
// target; the read in here does the same and, being in an inlined body, gets an address of its own.
static inline void selectFrameDLLists(void) {
    u32 i = gFrameRenderState.frameIndex;

    gCurDLChunkHead = &gFrameDLChunkHeads[i];
    gCurDLChunkTail = &gFrameDLChunkTails[i];
    gCurVtxChunkList = &gFrameVtxChunks[i];
    gCurColChunkList = &gFrameColChunks[i];
    gCurPatchChunkList = &gFramePatchChunks[i];
    gCurFaceRefChunkList = &gFrameFaceRefChunks[i];
}

void releaseFrameDLChunks(void) {
    heapFreeListInsert(gFrameDLChunkHeads[gFrameRenderState.frameIndex]);
    heapFreeListInsert(gFrameVtxChunks[gFrameRenderState.frameIndex]);
    heapFreeListInsert(gFrameColChunks[gFrameRenderState.frameIndex]);
    heapFreeListInsert(gFramePatchChunks[gFrameRenderState.frameIndex]);
    heapFreeListInsert(gFrameFaceRefChunks[gFrameRenderState.frameIndex]);
    gFrameDLChunkHeads[gFrameRenderState.frameIndex] = NULL;
    gFrameVtxChunks[gFrameRenderState.frameIndex] = NULL;
    gFrameColChunks[gFrameRenderState.frameIndex] = NULL;
    gFramePatchChunks[gFrameRenderState.frameIndex] = NULL;
    gFrameFaceRefChunks[gFrameRenderState.frameIndex] = NULL;
    selectFrameDLLists();
}

s32 countFreeDLChunkBytes(void) {
    s32 bytes;
    struct DisplayListBuffer *chunk;

    bytes = 0;
    chunk = gDLChunkFreeList;
    while (chunk != NULL) {
        chunk = chunk->next;
        bytes += sizeof(struct DisplayListBuffer);
    }
    return bytes;
}

struct DisplayListBuffer *reclaimDisplayListChunk(void) {
    struct DisplayListBuffer *chunk;

    chunk = gDLChunkFreeList;
    if (gDLChunkFreeList == NULL) {
        chunk = evictOldestMaterialNode();
        heapFreeListInsert(chunk);
        chunk = gDLChunkFreeList;
    }
    gDLChunkFreeList = gDLChunkFreeList->next;
    if (gDLChunkFreeList != NULL) {
        gDLChunkFreeList->prev = NULL;
    }
    return chunk;
}

Gfx *allocateDisplayListBuffer(void) {
    struct DisplayListBuffer *chunk;

    chunk = reclaimDisplayListChunk();
    if (*gCurDLChunkHead == NULL) {
        *gCurDLChunkHead = chunk;
    } else {
        (*gCurDLChunkTail)->next = chunk;
        chunk->prev = *gCurDLChunkTail;
    }
    chunk->next = NULL;
    *gCurDLChunkTail = chunk;
    gDLChunkEnd = &chunk->displayList[0x1F];
    return chunk->displayList;
}

Gfx *allocVtxChunk(void) {
    struct DisplayListBuffer *chunk;

    chunk = reclaimDisplayListChunk();
    if (*gCurVtxChunkList != NULL) {
        (*gCurVtxChunkList)->prev = chunk;
    }
    chunk->next = *gCurVtxChunkList;
    *gCurVtxChunkList = chunk;
    return chunk->displayList;
}

Gfx *allocColChunk(void) {
    struct DisplayListBuffer *chunk;

    chunk = reclaimDisplayListChunk();
    if (*gCurColChunkList != NULL) {
        (*gCurColChunkList)->prev = chunk;
    }
    chunk->next = *gCurColChunkList;
    *gCurColChunkList = chunk;
    return chunk->displayList;
}

Gfx *allocFaceRefChunk(void) {
    struct DisplayListBuffer *chunk;

    chunk = reclaimDisplayListChunk();
    if (*gCurFaceRefChunkList != NULL) {
        (*gCurFaceRefChunkList)->prev = chunk;
    }
    chunk->next = *gCurFaceRefChunkList;
    *gCurFaceRefChunkList = chunk;
    return chunk->displayList;
}

Gfx *allocPatchChunk(void) {
    struct DisplayListBuffer *chunk;

    chunk = reclaimDisplayListChunk();
    if (*gCurPatchChunkList != NULL) {
        (*gCurPatchChunkList)->prev = chunk;
    }
    chunk->next = *gCurPatchChunkList;
    *gCurPatchChunkList = chunk;
    return chunk->displayList;
}

struct MeshReleaseEntry {
    struct DisplayListBuffer *a;    /* 0x00 */
    struct DisplayListBuffer *b[2]; /* 0x04 */
    struct DisplayListBuffer *c[2]; /* 0x0C */
    struct DisplayListBuffer *d;    /* 0x14 */
    struct DisplayListBuffer *e;    /* 0x18 */
}; // size 0x1C

struct MeshdefDL {
    u8 pad00[0xC];
    u32 flags;                      /* 0x0C */
    u8 pad10[0x1C];
    u32 flags2;                     /* 0x2C */
    u8 pad30[0xC];
    struct DisplayListBuffer *a;    /* 0x3C */
    u8 pad40[4];
    struct DisplayListBuffer *b[2]; /* 0x44 */
    struct DisplayListBuffer *c[2]; /* 0x4C */
    struct DisplayListBuffer *d;    /* 0x54 */
    struct DisplayListBuffer *e;    /* 0x58 */
};

extern struct MeshReleaseEntry gMeshReleaseQueue[0x40];
extern u16 gMeshReleaseQueueCount;

// The asm addresses fields of gMeshReleaseQueue through their own auto symbols,
// so view the same array through per-field overlays with the same 0x1C stride.
struct MeshReleaseEntryBC {
    struct DisplayListBuffer *b[2];
    struct DisplayListBuffer *c[2];
    u8 pad10[0xC];
};
struct MeshReleaseEntryOne {
    struct DisplayListBuffer *p;
    u8 pad04[0x18];
};
extern struct MeshReleaseEntryBC gMeshReleaseQueueVtxCol[];
extern struct MeshReleaseEntryOne gMeshReleaseQueueFaces[];
extern struct MeshReleaseEntryOne gMeshReleaseQueuePatches[];

void drainMeshReleaseQueue(void) {
    s32 i;
    s32 j;

    for (i = 0; i < gMeshReleaseQueueCount; i++) {
        heapFreeListInsert(gMeshReleaseQueue[i].a);
        for (j = 0; j < 2; j++) {
            heapFreeListInsert(gMeshReleaseQueueVtxCol[i].b[j]);
            heapFreeListInsert(gMeshReleaseQueueVtxCol[i].c[j]);
        }
        heapFreeListInsert(gMeshReleaseQueuePatches[i].p);
        heapFreeListInsert(gMeshReleaseQueueFaces[i].p);
    }
    gMeshReleaseQueueCount = 0;
}

s32 enqueueMeshForDeferredRelease(struct meshdef1 *mesh) {
    struct MeshReleaseEntry *e;
    u32 idx;

    if (mesh->flags & 0x10) {
    idx = gMeshReleaseQueueCount;
    if (idx < 0x40) {
        gMeshReleaseQueueCount++;
        e = &gMeshReleaseQueue[idx];
    } else {
        e = NULL;
    }
    if (e != NULL) {
        e->a = ((struct MeshdefDL *)mesh)->a;
        e->b[0] = ((struct MeshdefDL *)mesh)->b[0];
        e->b[1] = ((struct MeshdefDL *)mesh)->b[1];
        e->c[0] = ((struct MeshdefDL *)mesh)->c[0];
        e->c[1] = ((struct MeshdefDL *)mesh)->c[1];
        e->d = ((struct MeshdefDL *)mesh)->d;
        e->e = ((struct MeshdefDL *)mesh)->e;
        mesh->flags &= ~0x18;
        return 1;
    }
    return 0;
    }
    return 0;
}

void recordDLPatch(Gfx *cmd, s32 meshFlags, u32 tag) {
    if (meshFlags & 0x40000000) {
        if (gDLPatchCount[0] >= 0x40) {
            gDLPatchBlock = (u32 *)allocPatchChunk();
            gDLPatchCount[0] = 0;
        }
        gDLPatchBlock[gDLPatchCount[0]++] = SEGMENT_OFFSET(cmd) | (tag << 0x18);
    }
}

// Takes the mesh as a MeshdefDL directly: a cast copy of a meshdef1 param moves it out of a0 and costs the match.
void applyMeshDLPatches(struct MeshdefDL *m) {
    u32 sel;
    Gfx *p;
    struct DisplayListBuffer *dlB;
    struct DisplayListBuffer *dlA;
    struct DisplayListBuffer *refs;
    s32 i;
    u32 w;
    u32 flags;

    flags = m->flags;
    if (!(flags & 0x10) || !(flags & 0x60)) {
        return;
    }
    refs = m->e;
    m->flags = flags & ~0x60;
    sel = m->flags2 & 0x80000000;
    dlA = m->b[sel ? 0 : 1]; // indexing (not *(sel ? &b[0] : &b[1])) is what matched
    dlB = m->c[sel ? 0 : 1];
    while (dlA->next != NULL) {
        dlA = dlA->next;
    }
    while (dlB->next != NULL) {
        dlB = dlB->next;
    }
    while (refs->next != NULL) {
        refs = refs->next;
    }
    i = 0;
    while (dlA != NULL || dlB != NULL) {
        w = ((u32 *)refs->displayList)[i++];
        p = (Gfx *)((w & 0xFFFFFF) | 0x80000000);
        switch (w >> 24) {
            case 0:
                p->words.w1 = (u32)dlA->displayList;
                dlA = dlA->prev;
                break;
            case 1:
                p->words.w1 = (u32)dlB->displayList;
                dlB = dlB->prev;
                break;
        }
        if (i == 0x40) {
            refs = refs->prev;
            i = 0;
        }
    }
}


Gfx *openVtxLoad(Gfx *gfx, u32 meshFlags) {
    if (gfx >= gDLChunkEnd) {
        gSPLine3D(gfx, 0, 0, 0);
        gfx = allocateDisplayListBuffer();
    }
    recordDLPatch(gfx, meshFlags, 0);
    gVtxLoadCmd = gfx++;
    gVtxLoad.count = 0;
    gVtxLoad.buf = allocVtxChunk();
    return gfx;
}

// Vertex cache slots, 0x4 each: {u16 vertex; u16 stamp;}. bindFaceVerticesToCache addresses the
// stamp half through its own symbol gVtxCacheSlotStamps, so it also has an overlay.
struct VtxCacheSlotVtx {
    u16 vtx;
    u16 stamp;
};
struct VtxCacheSlotStamp {
    u16 stamp;
    u16 pad;
};
extern u8 gVtxCacheSlotOfVertex[];
extern struct VtxCacheSlotVtx gVtxCacheSlots[];
extern struct VtxCacheSlotStamp gVtxCacheSlotStamps[];
extern u16 gVtxCacheStamp;


// Same lookup as lookupCachedFaceVerts below, but this caller reaches the stamp as gVtxCacheSlots+2.
static inline u8 lookupCachedFaceVertsA(u16 *idx, u8 n, u8 *sl) {
    u8 i;
    u8 missing;

    missing = 0;
    for (i = 0; i < n; i++) {
        u16 v = idx[i];
        u8 s = gVtxCacheSlotOfVertex[v];
        if (gVtxCacheSlots[s].stamp == gVtxCacheStamp && gVtxCacheSlots[s].vtx == v) {
            sl[i] = s;
        } else {
            sl[i] = 0xFF;
            missing++;
        }
    }
    return missing;
}

// Writes the G_VTX command for the vertices loaded so far. Inlined, so the count is read at its own address.
static inline void closeFaceVtxLoad(void) {
    gVtxLoadCmd->words.w0 =
        0x04000000 |
        (((gVtxLoad.count << 10) | (((gVtxLoad.count * 8 + 0xF) & 0xFFF0) - 1)) & 0xFFFF);
    gVtxLoadCmd->words.w1 = (u32)gVtxLoad.buf;
}

Gfx *emitFaceDLCommands(Gfx *gfx, u32 *out, u8 *slotOut, u8 n, u16 *idx, u32 meshFlags) {
    u8 slots[4];
    u8 i;
    u8 missing;

    missing = lookupCachedFaceVertsA(idx, n, slots);
    if (missing != 0) {
        if (0x20 - gVtxLoad.count < missing) {
            closeFaceVtxLoad();
            gVtxCacheStamp++;
            if (gVtxCacheStamp == 0) {
                gVtxCacheStamp = 1;
            }
            gfx = openVtxLoad(gfx, meshFlags);
            for (i = 0; i < n; i++) {
                gVtxCacheSlotOfVertex[idx[i]] = gVtxLoad.count;
                gVtxCacheSlots[gVtxLoad.count].vtx = idx[i];
                gVtxCacheSlots[gVtxLoad.count].stamp = gVtxCacheStamp;
                out[i] = (u32)(gVtxLoad.buf + gVtxLoad.count);
                slotOut[i] = gVtxLoad.count;
                gVtxLoad.count++;
            }
            return gfx;
        }
        for (i = 0; i < n; i++) {
            if (slots[i] == 0xFF) {
                gVtxCacheSlotOfVertex[idx[i]] = gVtxLoad.count;
                gVtxCacheSlots[gVtxLoad.count].vtx = idx[i];
                gVtxCacheSlots[gVtxLoad.count].stamp = gVtxCacheStamp;
                out[i] = (u32)(gVtxLoad.buf + gVtxLoad.count);
                slotOut[i] = gVtxLoad.count;
                gVtxLoad.count++;
            } else {
                slotOut[i] = slots[i];
                out[i] = (u32)(gVtxLoad.buf + slots[i]);
            }
        }
        return gfx;
    }
    for (i = 0; i < n; i++) {
        slotOut[i] = slots[i];
        out[i] = (u32)(gVtxLoad.buf + slots[i]);
    }
    return gfx;
}

#define DL_ENSURE_ROOM()                                     \
    if (gDisplayListHead >= gDLChunkEnd) {        \
        gSPLine3D(gDisplayListHead, 0, 0, 0);             \
        gDisplayListHead = allocateDisplayListBuffer();   \
    }

// Screen rectangles to clear at the start of a frame (setClearRectList); NULL means the whole
// gViewportX0..910 viewport.
struct ClearRect {
    u16 x0;
    u16 y0;
    u16 x1;
    u16 y1;
};
struct ClearRectList {
    u32 count;
    struct ClearRect *rects;
};

extern void *gClearRectList;
extern u8 gClearColorR; // clear colour r, g, b
extern u8 gClearColorG;
extern u8 gClearColorB;
extern s32 gDepthBuffer; // depth buffer
extern u16 gViewportX0;
extern u16 gViewportY0;
extern u16 gViewportX1;
extern u16 gColorImageCmdCount;
extern Gfx *gColorImageCmds[];

// The frame globals 8011A838..8011A86E (width, depth bits, depth buffer, clear colour) behave like fields of
// one struct in the original: gcc 2.7 treats their reads as in_struct, so they may alias the Gfx word stores.
// That makes the depth-buffer and 848 reads come after the stores before them, and keeps the colour loads
// above the first stores. Read inside a static inline so each access keeps its own lui/lw (a struct-field
// address written in the function body is CSE'd into a register).
static inline u8 frameStateU8(u8 *p) {
    return ((struct { u8 v; } *)p)->v;
}
static inline s32 frameStateS32(s32 *p) {
    return ((struct { s32 v; } *)p)->v;
}
// A plain (not in_struct) read of a frame state field, at its own constant address: a field read written in the
// function body gets its address in a register that cse shares with the other field addresses.
static inline u32 frameStatePlainU32(u32 *p) {
    return *p;
}
static inline u32 frameStateU32(u32 *p) {
    return ((struct { u32 v; } *)p)->v;
}
static inline u16 frameStateU16(u16 *p) {
    return ((struct { u16 v; } *)p)->v;
}
static inline f32 frameStateF32(f32 *p) {
    return ((struct { f32 v; } *)p)->v;
}
static inline s16 frameStateS16(s16 *p) {
    return ((struct { s16 v; } *)p)->v;
}

void emitFrameClearDl(u8 clearColor, u8 clearDepth) {
    u8 r = frameStateU8(&gClearColorR);
    u8 g = frameStateU8(&gClearColorG);
    u8 b = frameStateU8(&gClearColorB);
    struct ClearRect full;
    struct ClearRectList fullList;
    struct ClearRectList *list;
    struct ClearRect *rect;
    u32 i;
    u16 x0;
    u16 y0;
    u16 x1;
    u16 y1;

    gDPSetRenderMode(gDisplayListHead++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetCycleType(gDisplayListHead++, G_CYC_FILL);
    if (frameStateS32(&gDepthBuffer) != 0) {
        gDPSetDepthImage(gDisplayListHead++, frameStateS32(&gDepthBuffer) - 0x80000000);
    }
    if (gClearRectList != NULL) {
        list = gClearRectList;
    } else {
        full.x0 = gViewportX0;
        full.y0 = gViewportY0;
        full.x1 = gViewportX1;
        full.y1 = gViewportY1;
        fullList.count = 1;
        fullList.rects = &full;
        list = &fullList;
    }
    rect = list->rects;
    for (i = 0; i < list->count; i++) {
        x0 = rect[i].x0;
        if (x0 < gViewportX0) {
            x0 = gViewportX0;
        }
        y0 = rect[i].y0;
        if (y0 < gViewportY0) {
            y0 = gViewportY0;
        }
        x1 = rect[i].x1;
        if (gViewportX1 < x1) {
            x1 = gViewportX1;
        }
        y1 = rect[i].y1;
        if (gViewportY1 < y1) {
            y1 = gViewportY1;
        }
        if (clearDepth) {
            DL_ENSURE_ROOM();
            gDPPipeSync(gDisplayListHead++);
            DL_ENSURE_ROOM();
            gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, gScreenWidth, frameStateS32(&gDepthBuffer));
            DL_ENSURE_ROOM();
            gDPSetFillColor(gDisplayListHead++, 0xFFFCFFFC); // GPACK_ZDZ(G_MAXFIX, 0) twice
            DL_ENSURE_ROOM();
            gDPFillRectangle(gDisplayListHead++, x0, y0, x1, y1);
        }
        DL_ENSURE_ROOM();
        gDPPipeSync(gDisplayListHead++);
        gColorImageCmds[gColorImageCmdCount++] = gDisplayListHead;
        if (frameStateS16(&gFramebufferBpp) >= 0x18) {
            DL_ENSURE_ROOM();
            gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_32b, gScreenWidth, 0);
            DL_ENSURE_ROOM();
            gDPSetFillColor(gDisplayListHead++, (r << 24) | (g << 16) | (b << 8) | 0xFF);
        } else {
            DL_ENSURE_ROOM();
            gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, gScreenWidth, 0);
            DL_ENSURE_ROOM();
            gDPSetFillColor(gDisplayListHead++, (GPACK_RGBA5551(r, g, b, 1) << 16) | GPACK_RGBA5551(r, g, b, 1));
        }
        if (clearColor) {
            DL_ENSURE_ROOM();
            gDPFillRectangle(gDisplayListHead++, x0, y0, x1, y1);
        }
    }
}

s32 setClearRectList(void *rects) {
    gClearRectList = rects;
    return 1;
}


// gDPFillRectangle written out for the last three rectangles of emitScreenOverlayFill. Matching trick: the word
// stores are non-struct (so the w1 operands are reloaded after the w0 store) and the list pointer is advanced
// between the two stores, as the target does.
#define FILL_RECT_W(ulx, uly, lrx, lry)                                                    \
    {                                                                                      \
        u32 *_w = (u32 *)gDisplayListHead;                                              \
        _w[0] = (G_FILLRECT << 24) | (((lrx) & 0x3FF) << 14) | (((lry) & 0x3FF) << 2);    \
        gDisplayListHead = (Gfx *)_w + 1;                                               \
        _w[1] = (((ulx) & 0x3FF) << 14) | (((uly) & 0x3FF) << 2);                          \
    }

// Fills the screen outside the overlay window (gFrameRenderState.overlayX0..Y1) with the overlay colour.
void emitScreenOverlayFill(void) {
    u8 r = gFrameRenderState.overlayR;
    u8 g = gFrameRenderState.overlayG;
    u8 b = gFrameRenderState.overlayB;

    DL_ENSURE_ROOM();
    gDPPipeSync(gDisplayListHead++);
    DL_ENSURE_ROOM();
    gDPSetRenderMode(gDisplayListHead++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    DL_ENSURE_ROOM();
    gDPSetCycleType(gDisplayListHead++, G_CYC_FILL);
    DL_ENSURE_ROOM();
    if (gFramebufferBpp >= 0x18) {
        gDPSetFillColor(gDisplayListHead++, (r << 24) | (g << 16) | (b << 8) | 0xFF);
    } else {
        gDPSetFillColor(gDisplayListHead++, (GPACK_RGBA5551(r, g, b, 1) << 16) | GPACK_RGBA5551(r, g, b, 1));
    }
    if (gFrameRenderState.overlayY0 != 0) {
        DL_ENSURE_ROOM();
        gDPFillRectangle(gDisplayListHead++, 0, 0, gScreenWidth, gFrameRenderState.overlayY0);
    }
    if (gFrameRenderState.overlayY1 < gScreenHeight) {
        DL_ENSURE_ROOM();
        FILL_RECT_W(0, gFrameRenderState.overlayY1, gScreenWidth, gScreenHeight);
    }
    if (gFrameRenderState.overlayX0 != 0) {
        DL_ENSURE_ROOM();
        FILL_RECT_W(0, gFrameRenderState.overlayY0, gFrameRenderState.overlayX0, gFrameRenderState.overlayY1);
    }
    if (gFrameRenderState.overlayX1 < gScreenWidth) {
        DL_ENSURE_ROOM();
        FILL_RECT_W(gFrameRenderState.overlayX1, gFrameRenderState.overlayY0, gScreenWidth, gFrameRenderState.overlayY1);
    }
}

s32 setScreenColorOverlay(s32 mode, s32 x0, s32 y0, s32 x1, u16 y1, u8 r, u8 g, u8 b) {
    gFrameRenderState.overlayOn = 1;
    gFrameRenderState.overlayX0 = x0;
    gFrameRenderState.overlayY0 = y0;
    gFrameRenderState.overlayX1 = x1;
    gFrameRenderState.overlayMode = mode;
    gFrameRenderState.overlayFrames = 0;
    gFrameRenderState.overlayR = r;
    gFrameRenderState.overlayG = g;
    gFrameRenderState.overlayB = b;
    gFrameRenderState.overlayY1 = y1;
    return 1;
}

s32 disableScreenColorOverlay(void) {
    gFrameRenderState.overlayOn = 0;
    return 1;
}

extern u16 gMeshCommitCount;
extern Gfx *gFrameMtxBuffers[];
extern u16 gViewportX0;
extern u16 gViewportY0;
extern u16 gViewportX1;
extern Gfx *gMtxBufferHead;
extern u16 gColorImageCmdCount;
extern u16 gFieldScissorCmdCount;

s32 frameStartReset(void) {
    s32 pass;
    s32 bucket;

    gViewportX0 = 0;
    gViewportY0 = 0;
    gFrameDLChunkLink = NULL;
    gViewportX1 = gScreenWidth - 1;
    gViewportY1 = gScreenHeight - 1;
    releaseFrameDLChunks();
    gOrderedDrawCount = 0;
    gDepthDrawEntryCount = 0;
    gMtxBufferHead = gFrameMtxBuffers[gFrameRenderState.frameIndex];
    for (pass = 0; pass < 4; pass++) {
        for (bucket = 0x3F; bucket >= 0; bucket--) {
            gRenderPassBuckets[pass].meshBuckets[bucket] = NULL;
        }
        for (bucket = 0x1F; bucket >= 0; bucket--) {
            gRenderPassBuckets[pass].textBuckets[bucket] = NULL;
        }
    }
    gTextDLCount = 0;
    gTextDlRefCount = 0;
    gRenderPassCount = 0;
    gMeshCommitCount = 0;
    gColorImageCmdCount = 0;
    gFieldScissorCmdCount = 0;
    if (gFrameRenderState.overlayOn != 0) {
        if (gFrameRenderState.overlayMode == 1) {
            if (gFrameRenderState.overlayFrames < gFbArbiter.count) {
                gScreenOverlayFillPending = 1;
                gFrameRenderState.overlayFrames++;
            } else {
                gScreenOverlayFillPending = 0;
            }
        } else {
            gScreenOverlayFillPending = 1;
        }
    }
    tickTextureMaterialExpiry();
    return 1;
}

struct UnkStructPair2C30 {
    u8 pad00[0x2C];
    s32 flags2;
    s32 frame;
};

s32 resetMeshFrameStamp(struct meshdef1 *mesh) {
    ((struct UnkStructPair2C30 *)mesh)->flags2 = 0;
    ((struct UnkStructPair2C30 *)mesh)->frame = 0;
    return 1;
}

void waitForPostSwapAck(void);
void discardFramebufferHeap(void);

s32 waitForPrevFrameDone(void) {
    waitForPostSwapAck();
    gFrameRenderState.sched.frameInProgress = 1;
    discardFramebufferHeap();
    return 1;
}

// Per-frame DL ranges, one 0xC-byte entry per render pass (gRenderPassCount of them). The asm reaches each
// field through its own symbol, so each field is a separate stride-0xC view.
struct DlRangeWord {
    u16 v;
    u8 pad[10];
}; // size 0xC
extern struct DlRangeWord gPassOrderedDrawStart[]; // first draw-ref index
extern struct DlRangeWord gPassOrderedDrawEnd[]; // end draw-ref index
extern struct DlRangeWord gPassLateTextStart[]; // late extra DL range start
extern struct DlRangeWord gPassLateTextEnd[]; // late extra DL range end
extern struct DlRangeWord gPassEarlyTextStart[]; // early extra DL range start
extern struct DlRangeWord gPassEarlyTextEnd[]; // early extra DL range end
extern Gfx *gTextDLs[];
extern u64 *gFrameDLStart;
// Per-field view of the draw-ref table (the asm reaches each field through its own symbol).
struct DrawRefWord12 {
    u32 v;
    u8 pad[8];
}; // size 0xC
extern struct DrawRefWord12 gOrderedDrawDl[];
extern struct DrawRefWord12 gOrderedDrawMtx[];

s32 beginFrameDLChunk(void) {
    struct DepthDrawEntry *n;
    s32 k;
    s32 st;
    s32 j;
    s32 i;

    gDisplayListHead = allocateDisplayListBuffer();
    if (gFrameDLChunkLink != NULL) {
        gFrameDLChunkLink->words.w0 = 0x07000000;
        gFrameDLChunkLink->words.w1 = (u32)(gDisplayListHead - 1);
    } else {
        gFrameDLStart = (u64 *)gDisplayListHead;
        gSPDisplayList(gDisplayListHead++, gFrameInitDisplayList);
    }
    for (k = 0; k < gRenderPassCount; k++) {
        st = gPassOrderedDrawStart[k].v;
        DL_ENSURE_ROOM();
        gSPDisplayList(gDisplayListHead++, gOrderedDrawDl[st].v - 8);
        st++;
        for (j = gPassEarlyTextStart[k].v; j < gPassEarlyTextEnd[k].v; j++) {
            DL_ENSURE_ROOM();
            gSPDisplayList(gDisplayListHead++, (u32)gTextDLs[j] - 8);
        }
        for (; st < gPassOrderedDrawEnd[k].v; st++) {
            if (gOrderedDrawMtx[st].v != 0) {
                DL_ENSURE_ROOM();
                gSPMatrix(gDisplayListHead++, gOrderedDrawMtx[st].v, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
            }
            DL_ENSURE_ROOM();
            gSPDisplayList(gDisplayListHead++, gOrderedDrawDl[st].v - 8);
        }
        for (i = 0x3F; i >= 0; i--) {
            for (n = gRenderPassBuckets[k].meshBuckets[i]; n != NULL; n = n->next) {
                if (n->mtx != NULL) {
                    DL_ENSURE_ROOM();
                    gSPMatrix(gDisplayListHead++, n->mtx, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
                }
                DL_ENSURE_ROOM();
                gSPDisplayList(gDisplayListHead++, (u32)n->dl - 8);
            }
        }
        for (j = gPassLateTextStart[k].v; j < gPassLateTextEnd[k].v; j++) {
            DL_ENSURE_ROOM();
            gSPDisplayList(gDisplayListHead++, (u32)gTextDLs[j] - 8);
        }
        for (i = 0x1F; i >= 0; i--) {
            for (n = gRenderPassBuckets[k].textBuckets[i]; n != NULL; n = n->next) {
                DL_ENSURE_ROOM();
                gSPDisplayList(gDisplayListHead++, (u32)n->dl - 8);
            }
        }
    }
    DL_ENSURE_ROOM();
    gFrameDLChunkLink = gDisplayListHead++;
    return 1;
}

s32 initRenderStateArrays(void) {
    s32 pass;
    s32 bucket;

    beginFrameDLChunk();
    gOrderedDrawCount = 0;
    gDepthDrawEntryCount = 0;
    for (pass = 0; pass < 4; pass++) {
        for (bucket = 0x3F; bucket >= 0; bucket--) {
            gRenderPassBuckets[pass].meshBuckets[bucket] = NULL;
        }
        for (bucket = 0x1F; bucket >= 0; bucket--) {
            gRenderPassBuckets[pass].textBuckets[bucket] = NULL;
        }
    }
    gTextDLCount = 0;
    gTextDlRefCount = 0;
    gRenderPassCount = 0;
    return 1;
}

s32 drawFrameProfilerBars(void) {
    beginFrameDLChunk();
    gDisplayListHead = gFrameDLChunkLink;
    gDisplayListHead = emitProfilerBarSegment(gDisplayListHead, gCpuFrameTime, gViewportY1 - 0x28, 0xFF, 0xFF, 0x00);
    gDisplayListHead = emitProfilerBarSegment(gDisplayListHead, gRspGfxTime, gViewportY1 - 0x23, 0x00, 0x00, 0xFF);
    gDisplayListHead = emitProfilerBarSegment(gDisplayListHead, gDpDoneTime, gViewportY1 - 0x1E, 0xFF, 0x00, 0x00);
    gDisplayListHead = emitProfilerBarSegment(gDisplayListHead, gDpBufBusyTime, gViewportY1 - 0x19, 0xFF, 0x00, 0xFF);
    gDisplayListHead = emitProfilerBarSegment(gDisplayListHead, gDpPipeBusyTime, gViewportY1 - 0x14, 0xFF, 0xFF, 0xFF);
    gDisplayListHead = emitProfilerBarSegment(gDisplayListHead, gDpTmemBusyTime, gViewportY1 - 0x0F, 0x00, 0xFF, 0x00);
    gDisplayListHead = emitProfilerBarSegment(gDisplayListHead, D_main_bss_8011A918, gViewportY1 - 0x0A, 0x00, 0xFF, 0xFF);
    gDisplayListHead = flushDebugTextOverlay(gDisplayListHead);
    if (gDisplayListHead >= gDLChunkEnd) {
        gSPLine3D(gDisplayListHead, 0, 0, 0);
        gDisplayListHead = allocateDisplayListBuffer();
    }
    gDPFullSync(gDisplayListHead++);
    if (gDisplayListHead >= gDLChunkEnd) {
        gSPLine3D(gDisplayListHead, 0, 0, 0);
        gDisplayListHead = allocateDisplayListBuffer();
    }
    gSPEndDisplayList(gDisplayListHead++);
    return 1;
}

extern u16 gColorImageCmdCount;
extern Gfx *gColorImageCmds[];
extern u16 gFieldScissorCmdCount;
extern Gfx *gFieldScissorCmds[];

void patchFrameBufferCommands(u32 framebuffer, u8 bufferIndex) {
    u32 mask;
    s32 i;

    for (i = 0; i < gColorImageCmdCount; i++) {
        gColorImageCmds[i]->words.w1 = framebuffer;
    }
    mask = bufferIndex ? 0x2000000 : 0x3000000;
    for (i = 0; i < gFieldScissorCmdCount; i++) {
        gFieldScissorCmds[i]->words.w1 &= 0xFCFFFFFF;
        gFieldScissorCmds[i]->words.w1 |= mask;
    }
}

void computeFrameDeltaTime(void) {
    if (gPrevFrameRetraceTime == -1) {
        gFrameRetraceDelta = 0;
    } else {
        gFrameRetraceDelta = gLastRetraceTime - gPrevFrameRetraceTime;
    }
    gPrevFrameRetraceTime = gLastRetraceTime;
}

struct FrameTimeAccum {
    f32 a;
    f32 b;
};
extern struct { u32 v; } gTimeSnapshotPrevTime;
extern f32 gTimeSnapshotCount;
extern struct FrameTimeAccum gTimeSnapshotSums;
void lockFbArbiter(void);
void unlockFbArbiter(void);
void getLastFrameTimes(s32 *, s32 *, s32 *);
f32 getViModePeriod(void);

// The low word of the u64 osClockRate (big-endian: word 1).
#define OS_CLOCK_RATE_LO (((u32 *)&osClockRate)[1])
// The same conversion as a function: gcc 2.7.2 gives the symbol address in an inlined body an rtx of its own, so
// CSE does not keep osClockRate+4 in an s-register across the getViModePeriod calls, as in the target.
static inline f32 cyclesToSec(u32 c) {
    return (f32)c / (f32)OS_CLOCK_RATE_LO;
}

s32 timeSnapshotFiller(struct timeSnapshotFiller_arg0 *out) {
    s32 swapA;
    s32 swapB;
    u32 now;
    f32 dt;
    f32 t;
    f32 n;
    f32 *p;

    lockFbArbiter();
    now = osGetTime();
    if (gTimeSnapshotPrevTime.v == (u32)-1) {
        out->snapshotDeltaSec = 0.0f;
        out->prevFrameCounter = 0;
        out->frameCounter = 0;
    } else {
        out->prevFrameCounter = gFrameRenderState.frameCounter - 1;
        out->frameCounter = gFrameRenderState.frameCounter;
        out->snapshotDeltaSec = cyclesToSec(now - gTimeSnapshotPrevTime.v);
    }
    getLastFrameTimes((s32 *)&out->swapState, &swapA, &swapB);
    gTimeSnapshotSums.a += (out->swapTimeA = (f32)(u32)swapA / (f32)OS_CLOCK_RATE_LO);
    p = &out->swapTimeB;
    gTimeSnapshotSums.b += (*p = (f32)(u32)swapB / (f32)OS_CLOCK_RATE_LO);
    n = gTimeSnapshotCount + 1.0f;
    // A cast at the use (no alias): an in-struct store (gcc 2.7.2 MEM_IN_STRUCT), so it conflicts with and stays after
    // the b store. 8011A8F4 is probably the frame count of one struct with the two sums at 8011A8F8 (see the report).
    ((struct { f32 v; } *)&gTimeSnapshotCount)->v = n;
    out->swapTimeAvgA = gTimeSnapshotSums.a / n;
    out->swapTimeAvgB = gTimeSnapshotSums.b / gTimeSnapshotCount;
    out->viPeriodSec = getViModePeriod() / 1000.0f;
    gTimeSnapshotPrevTime.v = now;
    if (gPostSwapFlags.ackPending != 0 && gPostSwapFlags.rdpResetPending != 0) {
        if (gPrevFrameRetraceTime == -1) {
            dt = 0.0f;
        } else {
            t = cyclesToSec(gLastRetraceTime - gPrevFrameRetraceTime);
            // A volatile read of the arbiter: minRetraces is really updated by the VI retrace thread, so a volatile
            // access is right here. The cast is local; FbArbiter itself is not volatile, since its other accesses in
            // this file are plain. It also stops gcc 2.7.2 keeping &minRetraces in an s-register across
            // getViModePeriod; the target reloads it by its own address.
            if (((volatile FbArbiter *)&gFbArbiter)->minRetraces - gFbArbiter.shownRetraces >= 2) {
                t += getViModePeriod() * 0.001f * (gFbArbiter.minRetraces - gFbArbiter.shownRetraces);
            } else {
                t += getViModePeriod() * 0.001f;
            }
            dt = t;
        }
    } else {
        dt = cyclesToSec(gFrameRetraceDelta);
    }
    out->frameDeltaSec = dt;
    unlockFbArbiter();
    return 1;
}

void lockFbArbiter(void);
void unlockFbArbiter(void);
void bufferArbiterProducerMark(void);
void waitOnVideoQueue(void);
void bufferArbiterMarkSlotReady(void);
extern OSMesgQueue gDpDoneMesgQueue;

void bufferArbiterProducerScanWait(void) {
    volatile u8 *flag = &gFrameRenderState.sched.sched.gfxSent;
    u8 *cnt;
    u32 i;

    if (*flag != 0) {
        osRecvMesg(&gGfxTaskDoneMesgQueue, NULL, 1);
        *flag = 0;
        osYieldThread();
    }
    bufferArbiterMarkSlotReady();
    if (gFrameRenderState.sched.sched.dpNotify != 0) {
        osRecvMesg(&gDpDoneMesgQueue, NULL, 1);
        gFrameRenderState.sched.sched.dpNotify = 0;
        osYieldThread();
    }
    gFrameRenderState.sched.frameInProgress = 0;
    bufferArbiterProducerMark();
    cnt = &gFbArbiter.count;
    do {
        waitOnVideoQueue();
        lockFbArbiter();
        for (i = 0; i < *cnt; i++) {
            u8 v = gFbArbiter.state[i];
            if (v == 3) {
                break;
            }
            if (v == 4) {
                break;
            }
        }
        unlockFbArbiter();
    } while (i != gFbArbiter.count);
}

extern u64 *gFrameDLStart;
extern s32 gGfxUcodeText;
extern s32 gGfxUcodeData;
extern u8 rspbootTextStart[];
extern u8 rspbootTextEnd[]; // end of rspboot .text (splat labels it from name_end in symbol_files/main_overlay.txt)
extern u8 gFrameGfxTaskMsg;                    // scheduler message: type byte
extern OSTask *gFrameGfxTaskMsgTask; // scheduler message: task
extern u8 gVtxCacheClearIndex; // the vertex-cache slot byte
s32 bufferArbiterAllocSlot(u8);
s32 getInactiveBufferIndex(void);
void yieldFromSpThread(void);
void yieldFromGfxFrame(void);
void setPostSwapPendingFlags(void);
u8 isPreNmiPending(void);
extern struct SceneMeshNode *gMeshCommitQueue[];

// Inlined into both submitGfxFrame branches (the target repeats the whole block and its rodata).
static inline void readDpCounters(u8 pending) {
    u32 c[4];

    if (pending != 0) {
        osRecvMesg(&gDpDoneMesgQueue, NULL, 1);
        yieldFromGfxFrame();
    }
    osDpGetCounters(c);
    gDpBufBusyTime = (f32)c[1] * 0.77034;
    gDpPipeBusyTime = (u32)((f32)c[2] * 0.77034) - gDpBufBusyTime;
    gDpTmemBusyTime = (f32)c[3] * 0.77034;
}

s32 submitGfxFrame(void) {
    s32 i;
    s32 slot;
    u8 pending;
    u8 *msg;
    u8 s;
    // Volatile pointers to the scheduler flags, which the RSP/DP interrupt side really shares (SpSchedFlags is
    // volatile for that reason). As locals the address is kept in a register and the else-branch store stays out
    // of the beqz delay slot; two locals so each has one known value.
    volatile u8 *flag;
    volatile u8 *flagE;

    gCpuFrameTime = getTimeSinceLastFrame();
    flagE = &gFrameRenderState.sched.sched.gfxSent;
    if (*flagE != 0) {
        osRecvMesg(&gGfxTaskDoneMesgQueue, NULL, 1);
        yieldFromSpThread();
    }
    bufferArbiterMarkSlotReady();
    drainMeshReleaseQueue();
    for (i = 0; i < gMeshCommitCount; i++) {
        applyMeshDLPatches((struct MeshdefDL *)gMeshCommitQueue[i]);
    }
    flag = &gFrameRenderState.sched.sched.dpNotify;
    pending = *flag;
    if (gFrameDLChunkHeads[gFrameRenderState.frameIndex] != NULL) {
        slot = bufferArbiterAllocSlot(1);
        if (slot != 0) {
            patchFrameBufferCommands(slot, getInactiveBufferIndex());
            osWritebackDCacheAll();
            gspTask.t.data_ptr = gFrameDLStart - 1;
            gspTask.t.data_size = 0;
            gspTask.t.ucode_boot = (u64 *)rspbootTextStart;
            gspTask.t.ucode_boot_size = rspbootTextEnd - rspbootTextStart;
            gspTask.t.ucode = (u64 *)gGfxUcodeText;
            gspTask.t.ucode_data = (u64 *)gGfxUcodeData;
            msg = &gFrameGfxTaskMsg;
            gFrameRenderState.sched.sched.gfxSent = 1;
            gFrameRenderState.sched.sched.dpNotify = 1;
            *msg = 1;
            gFrameGfxTaskMsgTask = &gspTask;
            osSendMesg(&gSpSchedMesgQueue, (OSMesg)msg, 0);
            readDpCounters(pending);
            osDpSetStatus(0x1C0);
            bufferArbiterProducerMark();
            computeFrameDeltaTime();
        } else {
            readDpCounters(pending);
            bufferArbiterProducerMark();
            setPostSwapPendingFlags();
        }
    } else {
        *flag = 0;
        gFrameRenderState.sched.sched.gfxSent = 0;
        bufferArbiterProducerMark();
    }
    while (isPreNmiPending()) {
    }
    gFrameRenderState.frameCounter++;
    gFrameRenderState.frameIndex ^= 1;
    s = gVtxCacheClearIndex;
    gVtxCacheClearIndex = s + 1;
    gVtxCacheSlotStamps[s].stamp = 0;
    if ((u8)(s + 1) == 0x20) {
        gVtxCacheClearIndex = 0;
    }
    recordFrameTimestamp();
    return 1;
}

// A and B bump the count through a pointer (the target keeps its address in a register for the load and the
// store); C and D use the global directly (lui/%lo at each access).
void recordDeferredDrawRefA(u32 meshFlags, Gfx *ref) {
    u8 *count;

    if (meshFlags & 0x40000000) {
        if (gFaceRefCount >= 0x40U) {
            gFaceRefBlock = (Gfx **)allocFaceRefChunk();
            gFaceRefCount = 0;
        }
        count = &gFaceRefCount;
        gFaceRefBlock[(*count)++] = ref;
    }
}

void recordDeferredDrawRefB(u32 meshFlags) {
    u8 *count;

    if (meshFlags & 0x40000000) {
        if (gFaceRefCount >= 0x40U) {
            gFaceRefBlock = (Gfx **)allocFaceRefChunk();
            gFaceRefCount = 0;
        }
        count = &gFaceRefCount;
        gFaceRefBlock[(*count)++] = NULL;
    }
}

void recordDeferredDrawRefC(u32 meshFlags, Gfx *ref) {
    if (meshFlags & 0x40000000) {
        if (gFaceRefCount >= 0x40U) {
            gFaceRefBlock = (Gfx **)allocFaceRefChunk();
            gFaceRefCount = 0;
        }
        gFaceRefBlock[gFaceRefCount++] = ref;
    }
}

void recordDeferredDrawRefD(u32 meshFlags) {
    if (meshFlags & 0x40000000) {
        if (gFaceRefCount >= 0x40U) {
            gFaceRefBlock = (Gfx **)allocFaceRefChunk();
            gFaceRefCount = 0;
        }
        gFaceRefBlock[gFaceRefCount++] = NULL;
    }
}

Gfx *openColLoad(Gfx *gfx, u32 meshFlags) {
    if (gfx >= gDLChunkEnd) {
        gSPLine3D(gfx, 0, 0, 0);
        gfx = allocateDisplayListBuffer();
    }
    recordDLPatch(gfx, meshFlags, 1);
    gColLoadCmd = gfx++;
    gColLoadCount = 0;
    gColLoadBuf = allocColChunk();
    return gfx;
}

Gfx *reserveColLoadSlots(Gfx *gfx, u8 *offsets, u8 n, u32 **dst, u32 meshFlags) {
    s32 v;
    u8 *cnt;
    u32 *g;

    cnt = &gColLoadCount;

    if (*cnt + n > 0x40) {
        g = (u32 *)gColLoadCmd;
        g[0] = ((((gColLoadCount * 4) + 0xF) & 0xFFF0) - 1 & 0xFFFF) | 0x02000000;
        g[1] = (u32)gColLoadBuf;
        gfx = openColLoad(gfx, meshFlags);
    }
    v = *cnt * 4;
    offsets[1] = v;
    if (n == 1) {
        offsets[2] = offsets[3] = offsets[0] = v;
    } else {
        offsets[2] = v + 4;
        offsets[3] = v + 8;
        if (n == 3) {
            offsets[0] = offsets[1];
        } else {
            offsets[0] = v + 0xC;
        }
    }
    *dst = (u32 *)gColLoadBuf + gColLoadCount;
    gColLoadCount += n;
    return gfx;
}

// A face record as the textured/lit face emitters read it.
struct TexFace {
    u32 flags;  /* 0x00 */
    u32 offs;   /* 0x04 index list (>>16), colour (>>10) and normal (&0xFC0 >>4) offsets */
    u16 matIdx; /* 0x08 */
};
struct FaceVtx {
    s16 x, y, z;
    s16 w;
}; // size 0x8
struct FaceMeshCtx {
    u8 pad00[0xC];
    u32 flags;   /* 0x0C */
    u8 pad10[0x14];
    void *verts; /* 0x24 */
    u8 pad28[4];
    u32 flags2;  /* 0x2C */
};
void transformAndEmitFaceVertices(u32 *, u16 *, u32 *, void *, u32, struct MaterialParams *, s32,
                                  struct FaceMeshCtx *);


// reserveColLoadSlots with the count update before the *dst store: inlined, this gives the target order.
static inline Gfx *reserveAlignedDLSpaceI(Gfx *gfx, u8 *offsets, u8 n, u32 **dst, u32 meshFlags) {
    s32 v;
    u8 *cnt;
    u32 *g;

    cnt = &gColLoadCount;

    if (*cnt + n > 0x40) {
        g = (u32 *)gColLoadCmd;
        g[0] = ((((gColLoadCount * 4) + 0xF) & 0xFFF0) - 1 & 0xFFFF) | 0x02000000;
        g[1] = (u32)gColLoadBuf;
        gfx = openColLoad(gfx, meshFlags);
    }
    v = *cnt * 4;
    offsets[1] = v;
    if (n == 1) {
        offsets[2] = offsets[3] = offsets[0] = v;
    } else {
        offsets[2] = v + 4;
        offsets[3] = v + 8;
        if (n == 3) {
            offsets[0] = offsets[1];
        } else {
            offsets[0] = v + 0xC;
        }
    }
    v = gColLoadCount;
    // needed to match: an in_struct store (gcc 2.7 MEM_IN_STRUCT), so the caller's ctx->flags load stays after
    // it; 8011A438/43C/440 were probably one struct in the original, like FaceVtxLoad
    ((struct { u8 v; } *)&gColLoadCount)->v += n;
    *dst = (u32 *)gColLoadBuf + v;
    return gfx;
}

u32 emitTexturedFaceDl(struct TexFace *face, struct FaceMeshCtx *ctx, u32 prev, s32 renderCtx) {
    u32 out[4];
    u8 slots[4];
    u32 offs;
    u32 *dst;
    Gfx *p;
    u32 flags;
    u16 *idx;
    u32 *col;
    s32 cnt;
    s32 i;
    s32 m;
    u8 a;

    recordDeferredDrawRefA(ctx->flags2, (Gfx *)face);
    p = gDisplayListHead;
    idx = (u16 *)((u8 *)face + ((face->offs >> 16) & 0xFC));
    col = (u32 *)((u8 *)face + ((face->offs >> 10) & 0xFC));
    flags = face->flags;
    if ((prev ^ flags) & 0x80) {
        if (p >= gDLChunkEnd) {
            gSPLine3D(p, 0, 0, 0);
            p = allocateDisplayListBuffer();
        }
        if (flags & 0x80) {
            gSPClearGeometryMode(p++, G_CULL_BACK);
        } else {
            gSPSetGeometryMode(p++, G_CULL_BACK);
        }
    }
    if ((flags & 2) && !(ctx->flags & 0x10000) && gFrameRenderState.fogEnabled != 0) {
        if (p >= gDLChunkEnd) {
            gSPLine3D(p, 0, 0, 0);
            p = allocateDisplayListBuffer();
        }
        gDPSetPrimColor(p++, 0x80, 0, 0, 0, 0, ((u8 *)col)[3]);
    }
    p = emitFaceDLCommands(p, out, slots, (flags & 8) ? 4 : 3, idx, ctx->flags2);
    p = reserveAlignedDLSpaceI(p, (u8 *)&offs, (flags & 0x30) ? ((flags & 8) ? 4 : 3) : 1, &dst, ctx->flags2);
    if (ctx->flags & 1) {
        f32 *pos = ctx->verts;
        m = (flags & 8) ? 4 : 3;
        for (i = 0; i < m; i++) {
            f32 *v = &pos[idx[i] * 3];
            ((struct FaceVtx *)out[i])->x = v[0] * 256.0f;
            ((struct FaceVtx *)out[i])->y = v[1] * 256.0f;
            ((struct FaceVtx *)out[i])->z = v[2] * 256.0f;
        }
    } else {
        struct FaceVtx *pv = ctx->verts;
        *(struct FaceVtx *)out[0] = pv[idx[0]];
        *(struct FaceVtx *)out[1] = pv[idx[1]];
        *(struct FaceVtx *)out[2] = pv[idx[2]];
        if (flags & 8) {
            *(struct FaceVtx *)out[3] = pv[idx[3]];
        }
    }
    cnt = (flags & 4) ? 4 : 2;
    if (p + cnt > gDLChunkEnd) {
        gSPLine3D(p, 0, 0, 0);
        p = allocateDisplayListBuffer();
    }
    p[1].words.w0 = offs;
    p->words.w1 = ((slots[0] * 5) << 16) | ((slots[1] * 5) << 8) | (slots[2] * 5);
    // The w1 update is written in each arm; jump2 cross-jumps the two copies into the target's join.
    if (flags & 8) {
        p->words.w0 = 0xB4000004;
        a = slots[3];
        p->words.w1 |= (a * 5) << 24;
    } else {
        p->words.w0 = 0xBF000000;
        a = slots[0];
        p->words.w1 |= (a * 5) << 24;
    }
    if (flags & 4) {
        s16 *st;
        f32 *uv;

        p->words.w0 |= 2;
        st = (s16 *)&p[2];
        uv = (f32 *)((u8 *)face + (face->offs & 0x3F) * 4);
        if (((u32 *)face)[2] & 1) {
            m = (flags & 8) ? 4 : 3;
            for (i = 0; i < m; i++) {
                st[0] = uv[0] * 4096.0f;
                st[1] = uv[1] * 4096.0f;
                st += 2;
                uv += 2;
            }
        } else {
            ((u32 *)p)[4] = ((u32 *)uv)[0];
            ((u32 *)p)[5] = ((u32 *)uv)[1];
            ((u32 *)p)[6] = ((u32 *)uv)[2];
            if (flags & 8) {
                ((u32 *)p)[7] = ((u32 *)uv)[3];
            }
        }
    }
    p += cnt;
    if ((flags & 0x40) && !(ctx->flags & 0x100000)) {
        transformAndEmitFaceVertices(dst, idx, col, (u8 *)face + ((face->offs & 0xFC0) >> 4), flags,
                                     gMaterialParamsTable != NULL
                                         ? (struct MaterialParams *)gMaterialParamsTable + face->matIdx
                                         : &gDefaultMaterialParams,
                                     renderCtx, ctx);
    } else {
        dst[0] = col[0];
        if (flags & 0x10) {
            dst[1] = col[1];
            dst[2] = col[2];
            if (flags & 8) {
                dst[3] = col[3];
            }
        } else if (flags & 0x20) {
            dst[1] = col[0];
            dst[2] = col[0];
            if (flags & 8) {
                dst[3] = col[0];
            }
        }
    }
    gDisplayListHead = p;
    return flags;
}

void emitTexturedFaceGeometry(struct TexFace *face, u32 *out, u32 *src, struct FaceVtx *vtx,
                              struct FaceVtx *srcVtx, s32 renderCtx, struct FaceMeshCtx *ctx, u8 mask, u8 count) {
    u32 flags;
    u16 *idx;
    u32 *col;
    s32 n;
    s32 i;
    s32 bit;

    idx = (u16 *)((u8 *)face + ((face->offs >> 16) & 0xFC));
    col = (u32 *)((u8 *)face + ((face->offs >> 10) & 0xFC));
    flags = face->flags;
    if (ctx->flags & 0x40) {
        n = (flags & 8) ? 4 : 3;
        bit = 1;
        if (ctx->flags & 1) {
            f32 *pos = ctx->verts;
            s32 j = 0;
            for (i = 0; i < n; i++, bit <<= 1) {
                if (mask & bit) {
                    f32 *p = &pos[idx[i] * 3];
                    vtx[j].x = p[0] * 256.0f;
                    vtx[j].y = p[1] * 256.0f;
                    vtx[j].z = p[2] * 256.0f;
                    j++;
                }
            }
        } else {
            struct FaceVtx *pv = ctx->verts;
            for (i = 0; i < n; i++, bit <<= 1) {
                if (mask & bit) {
                    *vtx = pv[idx[i]];
                    vtx++;
                }
            }
        }
    } else if (srcVtx != NULL) {
        for (i = 0; i < count; i++) {
            *vtx++ = srcVtx[i];
        }
    }
    if (ctx->flags & 0x20) {
        if ((flags & 0x40) && !(ctx->flags & 0x100000)) {
            transformAndEmitFaceVertices(out, idx, col, (u8 *)face + ((face->offs & 0xFC0) >> 4), flags,
                                         gMaterialParamsTable != NULL
                                             ? (struct MaterialParams *)gMaterialParamsTable + face->matIdx
                                             : &gDefaultMaterialParams,
                                         renderCtx, ctx);
            return;
        }
        out[0] = col[0];
        if (flags & 0x10) {
            out[1] = col[1];
            out[2] = col[2];
            if (flags & 8) {
                out[3] = col[3];
            }
        } else if (flags & 0x20) {
            out[1] = col[0];
            out[2] = col[0];
            if (flags & 8) {
                out[3] = col[0];
            }
        }
    } else if (src != NULL) {
        i = (flags & 0x30) ? ((flags & 8) ? 3 : 2) : 0;
        for (; i >= 0; i--) {
            out[i] = src[i];
        }
    }
}

struct SceneLight {
    struct SceneLight *next; /* 0x00 */
    u8 pad04[4];
    u8 type;          /* 0x08 */
    u8 pad09[3];
    f32 pos[3];       /* 0x0C */
    f32 dir[3];       /* 0x18 */
    u8 pad24[0xC];
    f32 range;        /* 0x30 */
    f32 coneAngle;    /* 0x34 */
    f32 viewPos[3];   /* 0x38 */
    f32 viewDir[3];   /* 0x44 */
    f32 viewRange;    /* 0x50 */
    f32 coneCos;      /* 0x54 */
};

f32 cosf(f32);

void transformLightByType(struct SceneLight *light, f32 (*mtx)[3]) {
    f32 v[3];
    f32 out[3];

    switch (light->type) {
        case 1:
            rotateVec3ByMat3x3(mtx, light->dir, light->viewDir);
            normalize_vector(light->viewDir);
            break;
        case 2:
            transformVec3ByMat34(mtx, light->pos, light->viewPos);
            if (light->range != 0.0f) {
                v[0] = light->range;
                v[2] = 0.0f;
                v[1] = 0.0f;
                rotateVec3ByMat3x3(mtx, v, out);
                light->viewRange = vec3Length(out);
            }
            break;
        case 3:
            transformVec3ByMat34(mtx, light->pos, light->viewPos);
            rotateVec3ByMat3x3(mtx, light->dir, light->viewDir);
            normalize_vector(light->viewDir);
            if (light->range != 0.0f) {
                v[0] = light->range;
                v[2] = 0.0f;
                v[1] = 0.0f;
                rotateVec3ByMat3x3(mtx, v, out);
                light->viewRange = vec3Length(out);
            }
            light->coneCos = cosf(light->coneAngle * 0.017453292f / 2.0f);
            break;
    }
}

extern f32 gPrimDepth;
extern s32 gRenderPresetModeBits;
extern s32 gSecondaryPresetModeBits;
extern u8 gAntialiasMode;
extern u8 gCurMaterialRenderMode;

// The real gbi macros matter here: their plain { } block (not do { } while (0)) gives the target's scheduling.
Gfx *appendRdpStateDl(Gfx *p, u32 flags, u8 *alphaCache, u8 *modeCache) {
    u32 clrGeom;
    u32 setGeom;
    u32 mode;
    u32 sel;

    gDPPipeSync(p++);
    if (flags & 0x200000) {
        mode = 0;
        setGeom = 0x1000;
        clrGeom = 0;
    } else {
        mode = 0x80000;
        setGeom = 0;
        clrGeom = 0x1000;
    }
    if (!(flags & 0x8000)) {
        mode |= 0x2000;
    }
    if (flags & 0x80000) {
        gDPSetDepthSource(p++, G_ZS_PRIM);
        gDPSetPrimDepth(p++, (u32)gPrimDepth, 0);
        clrGeom |= 1;
    } else {
        gDPSetDepthSource(p++, G_ZS_PIXEL);
        setGeom |= 1;
    }
    if (flags & 0x1C00000) {
        mode |= gMaterialRenderPresetModeTable[(flags & 0x1C00000) >> 22];
    } else {
        mode |= gRenderPresetModeBits;
    }
    if (flags & 0xE000000) {
        mode |= gMaterialSecondaryPresetModeTable[(flags & 0xE000000) >> 25];
    } else {
        mode |= gSecondaryPresetModeBits;
    }
    if (!(flags & 0x10000) && gFrameRenderState.fogEnabled != 0) {
        setGeom |= 0x10000;
        gCurMaterialRenderMode = 0x82;
    } else {
        clrGeom |= 0x10000;
        gCurMaterialRenderMode = 1;
    }
    if (setGeom != 0) {
        gSPSetGeometryMode(p++, setGeom);
    }
    if (clrGeom != 0) {
        gSPClearGeometryMode(p++, clrGeom);
    }
    p[0].words.w0 = 0xBE000000;
    p[0].words.w1 = mode;
    p[1].words.w0 = 0xFFF7CF0F;
    p[1].words.w1 = 0;
    p += 2;
    // Zero tested before the switch (target tree starts with beqz), cases in this order for the branch senses.
    sel = flags & 0x30000000;
    if (sel != 0) {
        switch (sel) {
            case 0x30000000:
                gAntialiasMode = 1;
                break;
            case 0x20000000:
                gAntialiasMode = 2;
                break;
            case 0x10000000:
                gAntialiasMode = 0;
                break;
        }
    } else {
        gAntialiasMode = gVideoFlags[0];
    }
    *modeCache = 0x7F;
    *alphaCache = 0xFF;
    return p;
}

extern s32 gRenderPresetModeBits;
extern s32 gSecondaryPresetModeBits;

s32 selectRenderPresetByIndex(u8 index) {
    gRenderPresetModeBits = gRenderPresetModeTable[index];
    return 1;
}

s32 selectSecondaryPresetByIndex(u8 index) {
    gSecondaryPresetModeBits = gSecondaryPresetModeTable[index];
    return 1;
}

extern u8 gAlphaCompareOn;
// In render_mode_profiler.c, still in assembly there.
Gfx *emitMaterialRenderModeDL(Gfx *, s32, s32);
Gfx *emitMaterialRenderModeDLAlt(Gfx *, s32, s32);

// Starts a new display list chunk when the current one is full. allocateDisplayListBuffer is auto-inlined (-O3).
#define DL_ENSURE()                                            if (gDisplayListHead >= gDLChunkEnd) {              gSPLine3D(gDisplayListHead, 0, 0, 0);                   gDisplayListHead = allocateDisplayListBuffer();     }

void emitMaterialTexturedDL(u16 id, s32 meshFlags, s32 flags, u8 *modeCache, u8 *alphaCache) {
    if ((gMaterialSlots[id].material_type & 1) && !(flags & 8)) {
        DL_ENSURE();
        gDPPipeSync(gDisplayListHead++);
        gDisplayListHead = findOrCreateMaterial(gDisplayListHead, gMaterialSlots[id].textureSlot, flags);
        if (*modeCache != gCurMaterialRenderMode || *alphaCache != gAlphaCompareOn) {
            gDisplayListHead = emitMaterialRenderModeDL(gDisplayListHead, meshFlags, flags);
            *modeCache = gCurMaterialRenderMode;
            *alphaCache = gAlphaCompareOn;
        }
    } else {
        DL_ENSURE();
        gAlphaCompareOn = 0;
        gDPPipeSync(gDisplayListHead++);
        if (*modeCache != gCurMaterialRenderMode || *alphaCache != 0) {
            DL_ENSURE();
            gDPSetAlphaCompare(gDisplayListHead++, G_AC_NONE);
            gDisplayListHead = emitMaterialRenderModeDL(gDisplayListHead, meshFlags, flags);
            *modeCache = gCurMaterialRenderMode;
            *alphaCache = gAlphaCompareOn;
        }
        DL_ENSURE();
        gDPSetCombineMode(gDisplayListHead++, G_CC_SHADE, G_CC_SHADE);
        DL_ENSURE();
        gSPTexture(gDisplayListHead++, 0, 0, 0, 0, G_OFF);
    }
}

void emitMaterialTexturedDLAlt(u16 id, s32 meshFlags, s32 flags, u8 *modeCache) {
    flags |= 1;
    if ((gMaterialSlots[id].material_type & 1) && !(flags & 8)) {
        DL_ENSURE();
        gDPPipeSync(gDisplayListHead++);
        gDisplayListHead = findOrCreateMaterial(gDisplayListHead, gMaterialSlots[id].textureSlot, flags);
        if (*modeCache != gCurMaterialRenderMode) {
            gDisplayListHead = emitMaterialRenderModeDLAlt(gDisplayListHead, meshFlags, flags);
            *modeCache = gCurMaterialRenderMode;
        }
    } else {
        if (!(gCurMaterialRenderMode & 0x80)) {
            gCurMaterialRenderMode = 1;
        }
        DL_ENSURE();
        gDPSetAlphaCompare(gDisplayListHead++, G_AC_NONE);
        if (*modeCache != gCurMaterialRenderMode) {
            DL_ENSURE();
            gDPPipeSync(gDisplayListHead++);
            gDisplayListHead = emitMaterialRenderModeDLAlt(gDisplayListHead, meshFlags, flags);
            *modeCache = gCurMaterialRenderMode;
        }
        DL_ENSURE();
        if (!(meshFlags & 0x10000) && gFrameRenderState.fogEnabled) {
            gDPSetCombine(gDisplayListHead++, 0xFFFFFF, 0xFFFE7638);
        } else {
            gDPSetCombineMode(gDisplayListHead++, G_CC_SHADE, G_CC_SHADE);
        }
        DL_ENSURE();
        gSPTexture(gDisplayListHead++, 0, 0, 0, 0, G_OFF);
    }
}

extern u8 gBucketStamp;
// The face depth buckets: one list head per depth and a frame stamp per depth (a head is stale when its stamp is
// not gBucketStamp). Both arrays are allocated by initRenderSubsystem.
struct FaceBucketNode;
struct FaceBuckets {
    struct FaceBucketNode **heads; /* 0x0 */
    u8 *stamps;                    /* 0x4 */
};
extern struct FaceBuckets gMaterialBuckets;
extern s32 gMaterialBucketClearIndex;
extern u8 gDepthBucketStamps[0x400];
extern s32 gDepthBucketClearIndex;

// The bucket wrap test of the per-frame bucket clearing loops. The count is read at its own constant address
// (through the inline's constant argument) and after the bucket index, as in the target; a field read written in
// the loop gets its address into a register that loop.c hoists.
static inline s32 isBucketCount(u32 n, u32 *count) {
    return n == *count;
}

void resetFaceBuckets(void) {
    u32 *cnt = &gFrameRenderState.bucketCount;
    u32 i;

    gBucketStamp = 1;
    for (i = 0; i < *cnt; i++) {
        gMaterialBuckets.stamps[i] = 0;
    }
    gMaterialBucketClearIndex = 0;
    for (i = 0; i < 0x400; i++) {
        gDepthBucketStamps[i] = 0;
    }
    gDepthBucketClearIndex = 0;
}

// Face as the depth/material bucketing walks it.
struct SortFace {
    struct SortFace *next; /* 0x00 */
    u8 pad04[4];
    s16 x, y, z;           /* 0x08 */
    u8 pad0E[2];
    u16 flags;             /* 0x10 */
    u16 matIdx;            /* 0x12 */
};
struct SortFaceList {
    u8 pad00[0x20];
    struct SortFace *head; /* 0x20 */
};
struct FaceBucketNode {
    struct FaceBucketNode *next; /* 0x00 */
    struct SortFace *face;       /* 0x04 */
}; // size 0x8
extern struct FaceBucketNode *gDepthBucketHeads[0x200];

struct FaceGroup {
    struct FaceGroup *next; /* 0x00 */
    u8 pad04[4];
    struct LitFace *faces;  /* 0x08 */
    u32 count;              /* 0x0C */
};
// Face record as sortLitMeshFaces walks it.
struct LitFace {
    u32 flags;     /* 0x00 */
    u16 offset;    /* 0x04 vertex index list offset (& 0xFC); its high byte & 0x3F is the record size in words */
    u8 pad06[2];
    u16 matIdx;    /* 0x08 */
};
struct LitMesh {
    u8 pad00[0xC];
    u32 flags;                 /* 0x0C */
    struct SceneLight *lights; /* 0x10 */
    u8 pad14[0xC];
    struct FaceGroup *groups;  /* 0x20 */
    void *verts;               /* 0x24 */
};
extern u32 gLightCacheValidMask[0x20];

void sortLitMeshFaces(struct LitMesh *mesh, f32 *m, f32 (*lm)[3], u8 *opaque, u8 *depth) {
    f32 v[3];
    struct SceneLight *l;
    struct FaceGroup *g;
    struct LitFace *face;
    struct FaceBucketNode *pool;
    struct FaceBucketNode *node;
    u32 j;
    u32 k;
    u16 idx;
    s32 d;
    s32 b;
    s32 iz;

    // needed to match: the counter shares d's pseudo, which puts it in a0
    for (d = 0x1F; d >= 0; d--) {
        gLightCacheValidMask[d] = 0;
    }
    for (l = mesh->lights; l != NULL; l = l->next) {
        transformLightByType(l, lm);
    }
    gBucketStamp++;
    if (gBucketStamp == 0) {
        gBucketStamp = 1;
    }
    for (k = 0; k < gBucketClearsPerFrame; k++) {
        gMaterialBuckets.stamps[gMaterialBucketClearIndex++] = 0;
        if (isBucketCount(gMaterialBucketClearIndex, &gFrameRenderState.bucketCount)) {
            gMaterialBucketClearIndex = 0;
        }
        gDepthBucketStamps[gDepthBucketClearIndex++] = 0;
        if (gDepthBucketClearIndex == 0x400) {
            gDepthBucketClearIndex = 0;
        }
    }
    *opaque = 0;
    *depth = 0;
    pool = (struct FaceBucketNode *)gVideoThreadStack;
    for (g = mesh->groups; g != NULL; g = g->next) {
        face = g->faces;
        for (j = 0; j < g->count; j++) {
            if (!(face->flags & 0x100)) {
                if (face->flags & 2) {
                    *depth = 1;
                    idx = *(u16 *)((face->offset & 0xFC) + (u32)face);
                    if (mesh->flags & 1) {
                        f32 *fv = (f32 *)(idx * 12 + (u32)mesh->verts);
                        iz = m[6] * fv[0] + m[7] * fv[1] + m[8] * fv[2] + m[11];
                    } else {
                        v[0] = ((struct FaceVtx *)mesh->verts)[idx].x * 0.00390625f;
                        v[1] = ((struct FaceVtx *)mesh->verts)[idx].y * 0.00390625f;
                        v[2] = ((struct FaceVtx *)mesh->verts)[idx].z * 0.00390625f;
                        iz = m[6] * v[0] + m[7] * v[1] + m[8] * v[2] + m[11];
                    }
                    d = (s32)((f32)iz * 256.0f / 64.0f);
                    if (d >= 0) {
                        b = 0x1FF;
                        if (d < 0x200) {
                            b = d;
                        }
                    } else {
                        b = 0;
                    }
                    d = b;
                    if ((face->flags & 0x10) || (face->flags & 0x60) == 0x60) {
                        d |= 0x200;
                    }
                    node = pool++;
                    node->face = (struct SortFace *)face;
                    if (gDepthBucketStamps[d] == gBucketStamp) {
                        node->next = gDepthBucketHeads[d];
                    } else {
                        node->next = NULL;
                        gDepthBucketStamps[d] = gBucketStamp;
                    }
                    gDepthBucketHeads[d] = node;
                } else {
                    *opaque = 1;
                    d = face->matIdx;
                    if ((gMaterialSlots[d].material_type & 1) && (face->flags & 4)) {
                        d = (gMaterialSlots[d].textureSlot + 1) * 2;
                    } else {
                        d = 0;
                    }
                    if ((face->flags & 0x10) || (face->flags & 0x60) == 0x60) {
                        d |= 1;
                    }
                    node = pool++;
                    node->face = (struct SortFace *)face;
                    if (gMaterialBuckets.stamps[d] == gBucketStamp) {
                        node->next = gMaterialBuckets.heads[d];
                    } else {
                        node->next = NULL;
                        gMaterialBuckets.stamps[d] = gBucketStamp;
                    }
                    gMaterialBuckets.heads[d] = node;
                }
            }
            face = (struct LitFace *)((u8 *)face + (*(u8 *)&face->offset & 0x3F) * 4);
        }
    }
}

struct MeshFace {
    u32 flags;  /* 0x00 */
    u16 offset; /* 0x04 vertex index list offset, low 2 bits masked */
};

static inline u8 lookupCachedFaceVerts(u16 *idx, u8 n, u8 *sl) {
    u8 i;
    u8 missing;

    missing = 0;
    for (i = 0; i < n; i++) {
        u16 v = idx[i];
        u8 s = gVtxCacheSlotOfVertex[v];
        if (gVtxCacheSlotStamps[s].stamp == gVtxCacheStamp && gVtxCacheSlots[s].vtx == v) {
            sl[i] = s;
        } else {
            sl[i] = 0xFF;
            missing++;
        }
    }
    return missing;
}

u8 bindFaceVerticesToCache(struct MeshFace *face, u8 *mask, u8 base) {
    u8 slots[4];
    u8 n;
    u8 i;
    s32 bit;
    u8 ret;
    u16 *idx;

    n = (face->flags & 8) ? 4 : 3;
    idx = (u16 *)((u8 *)face + (face->offset & 0xFC));
    ret = lookupCachedFaceVerts(idx, n, slots);
    if (ret == 0) {
        return 0;
    }
    if (base + ret > 0x20) {
        gVtxCacheStamp++;
        if (gVtxCacheStamp == 0) {
            gVtxCacheStamp = 1;
        }
        for (i = 0; i < n; i++) {
            gVtxCacheSlotOfVertex[idx[i]] = i;
            gVtxCacheSlots[i].vtx = idx[i];
            gVtxCacheSlotStamps[i].stamp = gVtxCacheStamp;
        }
        *mask = 0xF;
        return n;
    }
    *mask = 0;
    for (i = 0, bit = 1; i < n; i++) {
        if (slots[i] == 0xFF) {
            gVtxCacheSlotOfVertex[idx[i]] = base;
            gVtxCacheSlots[base].vtx = idx[i];
            gVtxCacheSlotStamps[base++].stamp = gVtxCacheStamp;
            *mask |= bit;
        }
        bit <<= 1;
    }
    return ret;
}

// A scene mesh node. Lit textured meshes use lights and the vtx/col/faces chunks, flat meshes mats and all the
// chunk lists; processSceneNode walks next/lod and reads lodDist.
struct SceneMeshNode {
    struct SceneMeshNode *next;       /* 0x00 */
    u8 pad04[4];
    struct SceneMeshNode *lod;        /* 0x08 */
    u32 flags;                        /* 0x0C */
    struct SceneLight *lights;        /* 0x10 lit meshes */
    u8 pad14[8];
    f32 lodDist;                      /* 0x1C */
    struct UnlitMat *mats;            /* 0x20 flat meshes */
    u8 pad24[8];
    u32 flags2;                       /* 0x2C bit 31 selects the buffer pair */
    s32 frame;                        /* 0x30 */
    Gfx *dlA;                         /* 0x34 */
    Gfx *dlB;                         /* 0x38 */
    struct DisplayListBuffer *a;      /* 0x3C */
    struct DisplayListBuffer *aTail;  /* 0x40 */
    struct DisplayListBuffer *vtx[2]; /* 0x44 cached vertex chunks */
    struct DisplayListBuffer *col[2]; /* 0x4C cached colour chunks */
    struct DisplayListBuffer *faces;  /* 0x54 face pointer chunks, -1 separates groups */
    struct DisplayListBuffer *e;      /* 0x58 */
};

// K&R definition with four parameters. processSceneNode passes its own ctx as renderCtx (the original leaves ctx in
// a3 from its own entry, so the explicit argument costs no instruction).
s32 renderLitTexturedMeshFaces(f32 (*world)[3] UNUSED, f32 (*inv)[3], struct SceneMeshNode *mesh, s32 renderCtx) {
    u8 mask UB_INIT(0);
    struct DisplayListBuffer *chunk;
    struct SceneLight *l;
    u32 f2;
    u32 sel;
    u32 i;
    u16 vpos;
    struct TexFace **fp;
    struct DisplayListBuffer *vb UB_INIT(0);
    struct DisplayListBuffer *cb UB_INIT(0);
    u16 cpos;
    u16 ccnt UB_INIT(0);
    u8 vcnt UB_INIT(0);
    u8 skipA;
    u8 skipB;
    Gfx *newC;
    Gfx *newV;

    mesh->frame = gFrameRenderState.renderFrame;
    for (i = 0; i < 0x20; i++) {
        gLightCacheValidMask[i] = 0;
    }
    for (l = mesh->lights; l != NULL; l = l->next) {
        transformLightByType(l, inv);
    }
    // needed to match: one local for the read and the flip makes the srl precede the xor
    f2 = mesh->flags2;
    sel = f2 >> 31;
    chunk = mesh->faces;
    f2 ^= 0x80000000;
    mesh->flags2 = f2;
    if (chunk != NULL) {
        while (chunk->next != NULL) {
            chunk = chunk->next;
        }
        if (mesh->vtx[sel] != NULL) {
            if (mesh->flags & 0x40) {
                vb = mesh->vtx[sel];
                while (vb->next != NULL) {
                    vb = vb->next;
                }
            }
            if (mesh->flags & 0x20) {
                cb = mesh->col[sel];
                while (cb->next != NULL) {
                    cb = cb->next;
                }
            }
            cpos = 0;
            vpos = 0;
            skipA = (mesh->flags >> 8) & 1;
            skipB = (mesh->flags >> 7) & 1;
            for (; chunk != NULL; chunk = chunk->prev) {
                fp = (struct TexFace **)chunk->displayList;
                for (i = 0; i < 0x40; i++) {
                    if (fp[i] == NULL) {
                        break;
                    }
                    if (fp[i] != (struct TexFace *)-1) {
                        if (mesh->flags & 0x20) {
                            ccnt = (fp[i]->flags & 0x30) ? ((fp[i]->flags & 8) ? 4 : 3) : 1;
                        }
                        if (mesh->flags & 0x40) {
                            vcnt = bindFaceVerticesToCache((struct MeshFace *)fp[i], &mask, vpos);
                        }
                        if ((mesh->flags & 0x20) && cpos + ccnt > 0x40) {
                            cpos = 0;
                            cb = cb->prev;
                        }
                        if ((mesh->flags & 0x40) && vpos + vcnt > 0x20) {
                            vpos = 0;
                            vb = vb->prev;
                        }
                        if ((skipA && (fp[i]->flags & 0x200)) || (skipB && (fp[i]->flags & 0x400)) || skipA == skipB) {
                            emitTexturedFaceGeometry(fp[i], (u32 *)cb->displayList + cpos, NULL,
                                                     (struct FaceVtx *)vb->displayList + vpos, NULL, renderCtx,
                                                     (struct FaceMeshCtx *)mesh, mask, vcnt);
                        }
                        cpos += ccnt;
                        vpos += vcnt;
                    } else {
                        if (mesh->flags & 0x20) {
                            cpos = 0;
                            cb = cb->prev;
                        }
                        if (mesh->flags & 0x40) {
                            vb = vb->prev;
                            vpos = 0;
                            gVtxCacheStamp++;
                            if (gVtxCacheStamp == 0) {
                                gVtxCacheStamp = 1;
                            }
                        }
                    }
                }
            }
            return 1;
        }
        gCurVtxChunkList = &mesh->vtx[sel];
        gCurColChunkList = &mesh->col[sel];
        newV = allocVtxChunk();
        newC = allocColChunk();
        vb = mesh->vtx[sel ^ 1];
        while (vb->next != NULL) {
            vb = vb->next;
        }
        cb = mesh->col[sel ^ 1];
        while (cb->next != NULL) {
            cb = cb->next;
        }
        cpos = 0;
        vpos = 0;
        for (; chunk != NULL; chunk = chunk->prev) {
            fp = (struct TexFace **)chunk->displayList;
            for (i = 0; i < 0x40; i++) {
                if (fp[i] == NULL) {
                    break;
                }
                if (fp[i] != (struct TexFace *)-1) {
                    ccnt = (fp[i]->flags & 0x30) ? ((fp[i]->flags & 8) ? 4 : 3) : 1;
                    vcnt = bindFaceVerticesToCache((struct MeshFace *)fp[i], &mask, vpos);
                    if (cpos + ccnt > 0x40) {
                        cpos = 0;
                        newC = allocColChunk();
                        cb = cb->prev;
                    }
                    if (vpos + vcnt > 0x20) {
                        vpos = 0;
                        newV = allocVtxChunk();
                        vb = vb->prev;
                    }
                    emitTexturedFaceGeometry(fp[i], (u32 *)newC + cpos, (u32 *)cb->displayList + cpos,
                                             (struct FaceVtx *)newV + vpos, (struct FaceVtx *)vb->displayList + vpos,
                                             renderCtx, (struct FaceMeshCtx *)mesh, mask, vcnt);
                    cpos += ccnt;
                    vpos += vcnt;
                } else {
                    cpos = 0;
                    newC = allocColChunk();
                    cb = cb->prev;
                    vpos = 0;
                    newV = allocVtxChunk();
                    vb = vb->prev;
                    gVtxCacheStamp++;
                    if (gVtxCacheStamp == 0) {
                        gVtxCacheStamp = 1;
                    }
                }
            }
        }
        gVtxCacheStamp++;
        if (gVtxCacheStamp == 0) {
            gVtxCacheStamp = 1;
        }
        gCurVtxChunkList = &gFrameVtxChunks[gFrameRenderState.frameIndex];
        gCurColChunkList = &gFrameColChunks[gFrameRenderState.frameIndex];
    }
    return 1;
}

struct SceneRenderCtx;
extern struct DrawRefWord12 gOrderedDrawNode[];
// Per-field views of the two draw-list tables (the asm reaches each field through its own symbol).
struct DrawRefWord20 {
    u32 v;
    u8 pad[0x10];
}; // size 0x14
struct DrawRefByte20 {
    u8 v;
    u8 pad[0x13];
}; // size 0x14
extern struct DrawRefWord20 gDepthDrawEntryDl[];
extern struct DrawRefWord20 gDepthDrawEntryMtx[];
extern struct DrawRefWord20 gDepthDrawEntryNode[];
extern struct DrawRefByte20 gDepthDrawEntryDepthOnly[];

// A depth/material bucket entry as the draw loops read it (sortLitMeshFaces fills it).
struct TexFaceNode {
    struct TexFaceNode *next; /* 0x00 */
    struct TexFace *face;     /* 0x04 */
};

// Closes the colour batch that openColLoad opened (the G_MOVEWORD-style 0x02 command at 8011A438).
static inline void closeFaceColLoad(void) {
    gColLoadCmd->words.w0 = ((((gColLoadCount * 4) + 0xF) & 0xFFF0) - 1 & 0xFFFF) | 0x02000000;
    gColLoadCmd->words.w1 = ((struct { u32 v; } *)&gColLoadBuf)->v;
}

s32 submitSceneNodeRender(f32 (*world)[3], f32 (*inv)[3], struct SceneMeshNode *mesh, struct SceneRenderCtx *ctx,
                          u8 record) {
    u8 opaque;
    u8 depth;
    u8 alphaCache;
    u8 modeCache;
    u32 flags;
    s32 j;
    struct TexFaceNode *node;
    u32 prev;
    s32 last;
    u32 i;
    u16 mat;
    s32 n;
    s32 c;
    u32 t; // scratch: the frame stamp, then the mesh flags (one register, so the store stays above the load)
    f32 z;

    t = gFrameRenderState.renderFrame;
    mesh->frame = t;
    t = mesh->flags;
    if (t & 8) {
        gCurDLChunkHead = &mesh->a;
        gCurDLChunkTail = &mesh->aTail;
        gCurVtxChunkList = &mesh->vtx[0];
        gCurColChunkList = &mesh->col[0];
        gCurPatchChunkList = &mesh->e;
        gCurFaceRefChunkList = &mesh->faces;
        mesh->a = NULL;
        mesh->vtx[0] = NULL;
        mesh->vtx[1] = NULL;
        mesh->col[0] = NULL;
        mesh->col[1] = NULL;
        mesh->faces = NULL;
        mesh->e = NULL;
        gDLPatchCount[0] = 0x40;
        gFaceRefCount = 0x40;
        mesh->flags2 |= 0xC0000000;
        mesh->flags |= 0x10;
    } else {
        mesh->flags2 &= ~0x40000000;
    }
    flags = mesh->flags;
    sortLitMeshFaces((struct LitMesh *)mesh, (f32 *)world, inv, &opaque, &depth);
    if (opaque) {
        gDisplayListHead = allocateDisplayListBuffer();
        mesh->dlA = gDisplayListHead;
        if (record) {
            gOrderedDrawDl[gOrderedDrawCount].v = (u32)gDisplayListHead;
            gOrderedDrawMtx[gOrderedDrawCount].v = (u32)gMtxBufferHead;
            gOrderedDrawNode[gOrderedDrawCount++].v = (u32)mesh;
        }
        gDisplayListHead = appendRdpStateDl(gDisplayListHead, flags, &alphaCache, &modeCache);
        gDisplayListHead = openVtxLoad(gDisplayListHead, mesh->flags2);
        gDisplayListHead = openColLoad(gDisplayListHead, mesh->flags2);
        last = -1;
        for (i = 0; i < gFrameRenderState.bucketCount; i++) {
            if (gMaterialBuckets.stamps[i] == gBucketStamp) {
                node = (struct TexFaceNode *)gMaterialBuckets.heads[i];
                mat = node->face->matIdx;
                if (mat != last) {
                    emitMaterialTexturedDL(mat, flags, (i & ~1) ? 0 : 8, &modeCache, &alphaCache);
                    last = mat;
                }
                DL_ENSURE_ROOM();
                if (i & 1) {
                    gSPSetGeometryMode(gDisplayListHead++, 0x200);
                } else {
                    gSPClearGeometryMode(gDisplayListHead++, 0x200);
                }
                prev = ~node->face->flags;
                do {
                    prev = emitTexturedFaceDl(node->face, (struct FaceMeshCtx *)mesh, prev, (s32)ctx);
                    node = node->next;
                } while (node != NULL);
            }
        }
        closeFaceVtxLoad();
        gVtxCacheStamp++;
        if (gVtxCacheStamp == 0) {
            gVtxCacheStamp = 1;
        }
        closeFaceColLoad();
        DL_ENSURE_ROOM();
        gSPEndDisplayList(gDisplayListHead++);
    } else {
        mesh->dlA = NULL;
    }
    if (depth) {
        if (opaque) {
            recordDeferredDrawRefA(mesh->flags2, (Gfx *)-1);
        }
        gDisplayListHead = allocateDisplayListBuffer();
        mesh->dlB = gDisplayListHead;
        if (record) {
            z = world[3][2];
            // An empty do/while(0) (a compiled-out debug macro): its loop notes are a sched1/sched2 barrier that keeps
            // the 256.0f load after the world[3][2] load, as in the target. Without it sched2 fills the reload's
            // latency slot with the constant (score 2); putting z's use inside a loop instead doubles the constant's
            // refs and swaps f0/f2 (score 7).
            // TODO(revisit): matching trick accepted by the owner 2026-12-06 (ISSUES.md section 11).
            // Matching trick, no legitimate form found yet: tried (2026-12-06) the j line inside the clamp's
            // do/while (7, also with 256.0f * z), the z load inside it too (40), z loaded before `if (record)` (14),
            // the clamp as a static inline taking world[3][2] (102, two shapes) or j (60); the permuter cannot run
            // on this matched giant (no target .s, and its base score is about 52000 here).
            // 2026-12-06 investigation: the constant is the first independent insn of the block after the record
            // branch, so only a barrier can order it; a hand-built permuter run (base 215) found only this same line.
            do {
            } while (0);
            j = (s32)(z * 256.0f / 512.0f);
            // do/while(0) block boundary: raises j over prev in global-alloc so world is spilled to sp24 as in the
            // target (score 60 without it).
            do {
            if (j >= 0) {
                c = 0x3F;
                if (j < 0x40) {
                    c = j;
                }
            } else {
                c = 0;
            }
            } while (0);
            n = gDepthDrawEntryCount;
            ((struct { s32 v; } *)&gDepthDrawEntryCount)->v = n + 1;
            gDepthDrawEntries[n].next = gRenderPassBuckets[gRenderPassCount].meshBuckets[c];
            gRenderPassBuckets[gRenderPassCount].meshBuckets[c] = &gDepthDrawEntries[n];
            gDepthDrawEntryDl[n].v = (u32)gDisplayListHead;
            gDepthDrawEntryMtx[n].v = (u32)gMtxBufferHead;
            gDepthDrawEntryNode[n].v = (u32)mesh;
            gDepthDrawEntryDepthOnly[n].v = opaque == 0;
        }
        gDisplayListHead = appendRdpStateDl(gDisplayListHead, flags, &alphaCache, &modeCache);
        gDisplayListHead = openVtxLoad(gDisplayListHead, mesh->flags2);
        gDisplayListHead = openColLoad(gDisplayListHead, mesh->flags2);
        last = -1;
        for (j = 0x3FF; j >= 0; j--) {
            if (gDepthBucketStamps[j] == gBucketStamp) {
                node = (struct TexFaceNode *)gDepthBucketHeads[j];
                prev = ~node->face->flags;
                do {
                    i = node->face->matIdx;
                    if (i != (u32)last) {
                        DL_ENSURE_ROOM();
                        gDPPipeSync(gDisplayListHead++);
                        emitMaterialTexturedDLAlt(i, flags, (node->face->flags & 4) ? 0 : 8, &modeCache);
                        DL_ENSURE_ROOM();
                        if (j & 0x200) {
                            gSPSetGeometryMode(gDisplayListHead++, 0x200);
                        } else {
                            gSPClearGeometryMode(gDisplayListHead++, 0x200);
                        }
                        last = i;
                    }
                    prev = emitTexturedFaceDl(node->face, (struct FaceMeshCtx *)mesh, prev, (s32)ctx);
                    node = node->next;
                } while (node != NULL);
            }
        }
        closeFaceVtxLoad();
        gVtxCacheStamp++;
        if (gVtxCacheStamp == 0) {
            gVtxCacheStamp = 1;
        }
        closeFaceColLoad();
        DL_ENSURE_ROOM();
        gSPEndDisplayList(gDisplayListHead++);
    } else {
        mesh->dlB = NULL;
    }
    recordDeferredDrawRefB(mesh->flags2);
    selectFrameDLLists();
    return 1;
}

// Material record walked in step with the patch slots of an unlit mesh.
struct UnlitMat {
    struct UnlitMat *next; /* 0x00 */
    u8 pad04[4];
    u16 u08;               /* 0x08 */
    u16 u0A;               /* 0x0A */
    u16 u0C;               /* 0x0C */
    u8 pad0E[2];
    u8 b10, b11, b12, b13; /* 0x10 */
    u8 b14, b15;           /* 0x14 */
    u16 u16_;              /* 0x16 */
    u16 u18, u1A;          /* 0x18 */
    u16 u1C, u1E;          /* 0x1C */
    u16 u20;               /* 0x20 */
    s16 s22;               /* 0x22 */
    s8 *p24;               /* 0x24 */
    u8 *p28;               /* 0x28 */
    u16 matIdx;            /* 0x2C */
    u16 flags;             /* 0x2E */
};


s32 renderFlatMeshFaceGroup(f32 (*world)[3] UNUSED, f32 (*inv)[3] UNUSED, struct SceneMeshNode *node) {
    u8 rs[2];
    struct UnlitMat *m;
    u32 flags;
    Gfx *p;
    u16 last;
    u16 lut UB_INIT(0);

    node->frame = gFrameRenderState.renderFrame;
    if (node->flags & 8) {
        gCurDLChunkHead = &node->a;
        gCurDLChunkTail = &node->aTail;
        gCurVtxChunkList = &node->vtx[0];
        gCurColChunkList = &node->col[0];
        gCurPatchChunkList = &node->e;
        gCurFaceRefChunkList = &node->faces;
        node->a = NULL;
        node->vtx[0] = NULL;
        node->vtx[1] = NULL;
        node->col[0] = NULL;
        node->col[1] = NULL;
        node->faces = NULL;
        node->e = NULL;
        gDLPatchCount[0] = 0x40;
        gFaceRefCount = 0x40;
        node->flags2 |= 0xC0000000;
        node->flags |= 0x10;
    } else {
        node->flags2 &= ~0x40000000;
    }
    flags = node->flags;
    p = allocateDisplayListBuffer();
    gDisplayListHead = p;
    node->dlA = p;
    node->dlB = NULL;
    gOrderedDrawDl[gOrderedDrawCount].v = (u32)p;
    gOrderedDrawMtx[gOrderedDrawCount].v = (u32)gMtxBufferHead;
    gOrderedDrawNode[gOrderedDrawCount++].v = (u32)node;
    gDisplayListHead = appendRdpStateDl(p, flags, &rs[0], &rs[1]);
    DL_ENSURE();
    gSPSetGeometryMode(gDisplayListHead++, 0x2200);
    last = 0xFFFF;
    for (m = node->mats; m != NULL; m = m->next) {
        if (last != m->matIdx) {
            if (gMaterialSlots[m->matIdx].material_type & 1) {
                lut = getTextureSlotWidth(gMaterialSlots[m->matIdx].textureSlot);
            } else {
                lut = 0;
            }
            emitMaterialTexturedDL(m->matIdx, flags, 0, &rs[1], &rs[0]);
            last = m->matIdx;
        }
        if (gDisplayListHead + 5 > gDLChunkEnd) {
            gSPLine3D(gDisplayListHead, 0, 0, 0);
            gDisplayListHead = allocateDisplayListBuffer();
        }
        if (m->b10 == 2 && m->u16_ == 0 && (*(u32 *)&m->b10 & 0xFFFFFF) == 0x20202 && m->b14 == m->b10 &&
            (m->u18 | m->u1A | m->u1C | m->u1E) == 0) {
            s8 *st = m->p24;
            s32 b = (u8)m->u20;
            u8 *c = m->p28;
            u32 *g = (u32 *)gDisplayListHead;
            g[0] = 0x05000000 | (b << 16) | ((m->flags & 1) ? 0x300 : 0x200);
            g[1] = (st[0] << 20) | ((st[4] << 4) & 0xFFFF);
            g[2] = (st[0x14] << 20) | ((st[0x18] << 4) & 0xFFFF);
            g[3] = (c[0] << 24) | (c[1] << 16) | (c[2] << 8) | c[3];
            g[4] = (c[0x10] << 24) | (c[0x11] << 16) | (c[0x12] << 8) | c[0x13];
            g[5] = (c[0x50] << 24) | (c[0x51] << 16) | (c[0x52] << 8) | c[0x53];
            g[6] = (c[0x60] << 24) | (c[0x61] << 16) | (c[0x62] << 8) | c[0x63];
            g[7] = ((lut - 1) << 5) & 0xFFFF;
            g[8] = (m->u08 << 16) | m->u0A;
            g[9] = (m->u0C << 16) | ((m->s22 * 4) & 0xFFFF);
        } else {
            s32 t = m->u20;
            s32 sh = m->b15;
            u32 *g = (u32 *)gDisplayListHead;
            g[0] = 0x05000000 | ((t & 0xFF) << 16) | ((sh & 0xF) << 12) | ((m->flags & 1) << 8) | m->b10;
            g[1] = (m->b11 << 24) | (m->b12 << 16) | (m->b13 << 8) | m->b14;
            g[2] = (u32)m->p24;
            g[3] = (u32)m->p28;
            g[4] = ((m->u20 * m->u20) << 16) | (((((t - 1) >> sh) + 1) * (((t - 1) >> sh) + 1) * 4) & 0xFFFF);
            g[5] = (m->u16_ << 16) | m->u18;
            g[6] = (m->u1A << 16) | m->u1C;
            g[7] = (m->u1E << 16) | ((((lut - 1) << (m->b10 + 5)) / (m->u20 - 1)) & 0xFFFF);
            g[8] = (m->u08 << 16) | m->u0A;
            g[9] = (m->u0C << 16) | ((m->s22 << m->b10) & 0xFFFF);
        }
        recordDeferredDrawRefA(node->flags2, gDisplayListHead);
        gDisplayListHead += 5;
    }
    DL_ENSURE();
    gSPEndDisplayList(gDisplayListHead++);
    recordDeferredDrawRefB(node->flags2);
    selectFrameDLLists();
    return 1;
}

struct UnlitMesh {
    u8 pad00[0xC];
    u32 flags;                    /* 0x0C */
    u8 pad10[0x10];
    struct UnlitMat *mats;        /* 0x20 */
    u8 pad24[0xC];
    s32 frame;                    /* 0x30 */
    u8 pad34[0x20];
    struct DisplayListBuffer *dl; /* 0x54 */
};

s32 renderUnlitMeshFaces(s32 world UNUSED, s32 inv UNUSED, struct UnlitMesh *mesh) {
    struct DisplayListBuffer *chunk;
    struct UnlitMat *m;
    u32 si;
    Gfx **base;
    u16 last;
    u16 lut UB_INIT(0);

    mesh->frame = gFrameRenderState.renderFrame;
    chunk = mesh->dl;
    if (chunk != NULL) {
        while (chunk->next != NULL) {
            chunk = chunk->next;
        }
        m = mesh->mats;
        last = 0xFFFF;
        for (; chunk != NULL; chunk = chunk->prev) {
            base = (Gfx **)chunk->displayList;
            for (si = 0; si < 0x40; si++) {
                if (base[si] == NULL) {
                    break;
                }
                if (m->flags & 2) {
                    m->flags &= ~2;
                    if (last != m->matIdx) {
                        if (gMaterialSlots[m->matIdx].material_type & 1) {
                            lut = getTextureSlotWidth(gMaterialSlots[m->matIdx].textureSlot);
                        } else {
                            lut = 0;
                        }
                        last = m->matIdx;
                    }
                    if (m->b10 == 2 && m->u16_ == 0 && (*(u32 *)&m->b10 & 0xFFFFFF) == 0x20202 &&
                        m->b14 == m->b10 && m->u18 == 0 && m->u1A == 0 && m->u1C == 0 && m->u1E == 0) {
                        s8 *st = m->p24;
                        s32 b = (u8)m->u20;
                        u8 *c = m->p28;
                        u32 *g = (u32 *)base[si];
                        g[0] = 0x05000000 | (b << 16) | ((m->flags & 1) ? 0x300 : 0x200);
                        g[1] = (st[0] << 20) | ((st[4] << 4) & 0xFFFF);
                        g[2] = (st[0x14] << 20) | ((st[0x18] << 4) & 0xFFFF);
                        g[3] = (c[0] << 24) | (c[1] << 16) | (c[2] << 8) | c[3];
                        g[4] = (c[0x10] << 24) | (c[0x11] << 16) | (c[0x12] << 8) | c[0x13];
                        g[5] = (c[0x50] << 24) | (c[0x51] << 16) | (c[0x52] << 8) | c[0x53];
                        g[6] = (c[0x60] << 24) | (c[0x61] << 16) | (c[0x62] << 8) | c[0x63];
                        g[7] = ((lut - 1) << 5) & 0xFFFF;
                        g[8] = (m->u08 << 16) | m->u0A;
                        g[9] = (m->u0C << 16) | ((m->s22 * 4) & 0xFFFF);
                    } else {
                        s32 t = m->u20;
                        s32 sh = m->b15;
                        u32 *g = (u32 *)base[si];
                        g[0] = 0x05000000 | ((t & 0xFF) << 16) | ((sh & 0xF) << 12) | ((m->flags & 1) << 8) |
                               m->b10;
                        g[1] = (m->b11 << 24) | (m->b12 << 16) | (m->b13 << 8) | m->b14;
                        g[2] = (u32)m->p24;
                        g[3] = (u32)m->p28;
                        g[4] = ((m->u20 * m->u20) << 16) | (((((t - 1) >> sh) + 1) * (((t - 1) >> sh) + 1) * 4) & 0xFFFF);
                        g[5] = (m->u16_ << 16) | m->u18;
                        g[6] = (m->u1A << 16) | m->u1C;
                        g[7] = (m->u1E << 16) | ((((lut - 1) << (m->b10 + 5)) / (m->u20 - 1)) & 0xFFFF);
                        g[8] = (m->u08 << 16) | m->u0A;
                        g[9] = (m->u0C << 16) | ((m->s22 << m->b10) & 0xFFFF);
                    }
                }
                m = m->next;
            }
        }
    }
    mesh->flags &= ~0x200;
    return 1;
}


void sortSpriteFaces(struct SortFaceList *list, f32 *m, u8 *opaqueA, u8 *opaqueB, u8 *depthA, u8 *depthB,
                          u16 *minDepth, u16 *maxDepth) {
    f32 v[3];
    struct SortFace *f;
    struct FaceBucketNode *pool;
    struct FaceBucketNode *node;
    u32 i;
    s32 d;
    s32 b;

    gBucketStamp++;
    if (gBucketStamp == 0) {
        gBucketStamp = 1;
    }
    for (i = 0; i < gBucketClearsPerFrame; i++) {
        gMaterialBuckets.stamps[gMaterialBucketClearIndex++] = 0;
        if (isBucketCount(gMaterialBucketClearIndex, &gFrameRenderState.bucketCount)) {
            gMaterialBucketClearIndex = 0;
        }
        gDepthBucketStamps[gDepthBucketClearIndex++] = 0;
        if (gDepthBucketClearIndex == 0x400) {
            gDepthBucketClearIndex = 0;
        }
    }
    *opaqueA = 0;
    *opaqueB = 0;
    *depthA = 0;
    *depthB = 0;
    *minDepth = 0xFFFF;
    *maxDepth = 0;
    pool = (struct FaceBucketNode *)gVideoThreadStack;
    for (f = list->head; f != NULL; f = f->next) {
        if (f->flags & 0x100) {
            if (f->flags & 3) {
                *depthB = 1;
            } else {
                *depthA = 1;
            }
            v[0] = f->x * 0.00390625f;
            v[1] = f->y * 0.00390625f;
            v[2] = f->z * 0.00390625f;
            d = (s32)((f32)(s32)(m[6] * v[0] + m[7] * v[1] + m[8] * v[2] + m[11]) * 256.0f / 64.0f);
            if (d >= 0) {
                b = 0x1FF;
                if (d < 0x200) {
                    b = d;
                }
            } else {
                b = 0;
            }
            d = b;
            if (d < *minDepth) {
                *minDepth = d;
            }
            if (*maxDepth < d) {
                *maxDepth = d;
            }
            node = pool++;
            node->face = f;
            if (gDepthBucketStamps[d] == gBucketStamp) {
                node->next = gDepthBucketHeads[d];
            } else {
                node->next = NULL;
                gDepthBucketStamps[d] = gBucketStamp;
            }
            gDepthBucketHeads[d] = node;
        } else {
            if (f->flags & 3) {
                *opaqueB = 1;
            } else {
                *opaqueA = 1;
            }
            d = f->matIdx;
            if (gMaterialSlots[d].material_type & 1) {
                d = (gMaterialSlots[d].textureSlot + 1) * 2;
            } else {
                d = 0;
            }
            node = pool++;
            node->face = f;
            if (gMaterialBuckets.stamps[d] == gBucketStamp) {
                node->next = gMaterialBuckets.heads[d];
            } else {
                node->next = NULL;
                gMaterialBuckets.stamps[d] = gBucketStamp;
            }
            gMaterialBuckets.heads[d] = node;
        }
    }
}

// A single camera-facing quad (billboard) as buildOrientedFaceGeometry reads it.
struct OrientedFace {
    u8 pad00[8];
    s16 pos[3];  /* 0x08 */
    u8 pad0E[2];
    u16 flags;   /* 0x10 */
    u8 pad12[2];
    s16 dir[3];  /* 0x14 */
    u8 pad1A[2];
    f32 rot;     /* 0x1C */
    f32 width;   /* 0x20 */
    f32 height;  /* 0x24 */
    u16 u;       /* 0x28 */
    u16 v;       /* 0x2A */
    u8 rgba[4];  /* 0x2C */
};
extern f32 gProjZOffset;
extern f32 gProjZScale;
extern f32 gNearPlane;
f32 sinf(f32);

// sqrt.s without the NaN check, not volatile, so the compiler may schedule other instructions across it (approved 2026-12-04).
static inline f32 sqrtfAsmMovable(f32 x) { f32 r; __asm__("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

// Closes the current vertex load and opens a new one when the vertex buffer is full.
static inline Gfx *flushOrientedFaceVerts(Gfx *gfx) {
    if (0x20 - gVtxLoad.count < 1) {
        gVtxLoadCmd->words.w0 =
            0x04000000 |
            (((gVtxLoad.count << 10) | (((gVtxLoad.count * 8 + 0xF) & 0xFFF0) - 1)) & 0xFFFF);
        gVtxLoadCmd->words.w1 = (u32)gVtxLoad.buf;
        gVtxCacheStamp++;
        if (gVtxCacheStamp == 0) {
            gVtxCacheStamp = 1;
        }
        gfx = openVtxLoad(gfx, 0);
    }
    return gfx;
}

// Appends one vertex to the vertex load and returns its slot.
static inline u8 appendOrientedFaceVert(struct FaceVtx *v) {
    ((struct FaceVtx *)gVtxLoad.buf)[gVtxLoad.count] = *v;
    return gVtxLoad.count++;
}

#define PUSH_ORIENTED_VERT(k) \
    gfx = flushOrientedFaceVerts(gfx); \
    slot[k] = appendOrientedFaceVert(&vert);

Gfx *buildOrientedFaceGeometry(Gfx *gfx, struct OrientedFace *face, f32 (*mtx)[3]) {
    f32 pos[3];
    f32 tmp[3];
    f32 dir[3];
    f32 localDir[3];
    struct FaceVtx vert;
    u16 slot[4];
    u16 flags;
    f32 angle;
    f32 c;
    f32 s;
    f32 w;
    f32 h;
    f32 hw;
    f32 hh;
    f32 z;
    Gfx *depthCmd;

    tmp[0] = face->pos[0] * 0.00390625f;
    tmp[1] = face->pos[1] * 0.00390625f;
    tmp[2] = face->pos[2] * 0.00390625f;
    transformVec3ByMat34(mtx, tmp, pos);
    flags = face->flags;
    if (flags & 2) {
        localDir[0] = face->dir[0] * 0.00390625f;
        localDir[1] = face->dir[1] * 0.00390625f;
        localDir[2] = face->dir[2] * 0.00390625f;
        rotateVec3ByMat3x3(mtx, localDir, dir);
        dir[2] = 0.0f;
        if (dir[0] == 0.0f && dir[1] == 0.0f) {
            return gfx;
        }
        normalize_vector(dir);
        tmp[0] = 0.0f;
        tmp[1] = -1.0f;
        tmp[2] = 0.0f;
        c = vec3Dot(tmp, dir);
        s = sqrtfAsmMovable(1.0f - c * c);
        if (vec2Cross2D(tmp, dir) > 0.0f) {
            s = -s;
        }
    } else {
        angle = 0.0f;
        if (flags & 1) {
            angle += face->rot * 0.017453292f;
        }
        if (flags & 0x400) {
            angle += 1.5707964f;
        }
        s = sinf(angle);
        c = cosf(angle);
    }
    vert.z = pos[2] * 256.0f;
    w = face->width;
    hw = w * (face->u * 0.00390625f + 0.5f);
    h = face->height;
    hh = h * (face->v * 0.00390625f + 0.5f);
    vert.x = (pos[0] - hw * c - hh * s) * 256.0f;
    vert.y = (pos[1] + hw * s - hh * c) * 256.0f;
    PUSH_ORIENTED_VERT(0);
    vert.x = (pos[0] + (w - hw) * c - hh * s) * 256.0f;
    vert.y = (pos[1] - (w - hw) * s - hh * c) * 256.0f;
    PUSH_ORIENTED_VERT(1);
    vert.x = (pos[0] + (w - hw) * c + (h - hh) * s) * 256.0f;
    vert.y = (pos[1] - (w - hw) * s + (h - hh) * c) * 256.0f;
    PUSH_ORIENTED_VERT(2);
    vert.x = (pos[0] - hw * c + (h - hh) * s) * 256.0f;
    vert.y = (pos[1] + hw * s + (h - hh) * c) * 256.0f;
    PUSH_ORIENTED_VERT(3);

    if (gfx >= gDLChunkEnd) {
        gSPLine3D(gfx, 0, 0, 0);
        gfx = allocateDisplayListBuffer();
    }
    if (face->flags & 0x200) {
        gDPSetPrimColor(gfx++, 0x80, 0, face->rgba[0], face->rgba[1], face->rgba[2], face->rgba[3]);
    } else {
        gDPSetPrimColor(gfx++, 0x80, 0, 0xFF, 0xFF, 0xFF, 0xFF);
    }
    if (gfx >= gDLChunkEnd) {
        gSPLine3D(gfx, 0, 0, 0);
        gfx = allocateDisplayListBuffer();
    }
    depthCmd = gfx++;
    depthCmd->words.w0 = 0xEE000000;
    if (pos[2] <= gNearPlane) {
        z = gNearPlane * 256.0f;
    } else {
        z = pos[2] * 256.0f;
    }
    depthCmd->words.w1 =
        (u32)((((gProjZScale * z + gProjZOffset) / z) * 511.0f + 511.0f) * 32.0f) << 16;
    if (gDLChunkEnd < gfx + 4) {
        gSPLine3D(gfx, 0, 0, 0);
        gfx = allocateDisplayListBuffer();
    }
    gfx[0].words.w0 = 0xB4000006;
    gfx[0].words.w1 = ((slot[3] * 5) << 24) | (((slot[0] * 5) & 0xFF) << 16) | (((slot[1] * 5) & 0xFF) << 8) |
                      ((slot[2] * 5) & 0xFF);
    gfx[1].words.w0 = 0;
    gfx[1].words.w1 = 0;
    gfx[2].words.w0 = 0;
    gfx[2].words.w1 = 0x10000000;
    gfx[3].words.w0 = 0x10001000;
    gfx[3].words.w1 = 0x1000;
    return gfx + 4;
}

#undef PUSH_ORIENTED_VERT

// A sprite face (a camera-facing quad) as renderLitMeshFaceGroup reads it; buildOrientedFaceGeometry draws the
// oriented ones (flags & 3).
struct SpriteFace {
    u8 pad00[8];
    struct FaceVtx vtx; /* 0x08 */
    u16 flags;          /* 0x10 */
    u16 matIdx;         /* 0x12 */
    u8 pad14[0xC];
    f32 width;          /* 0x20 */
    f32 height;         /* 0x24 */
    u8 pad28[4];
    u8 rgba[4];         /* 0x2C */
};
struct SpriteFaceNode {
    struct SpriteFaceNode *next; /* 0x00 */
    struct SpriteFace *face;     /* 0x04 */
};
Gfx *buildOrientedFaceGeometry(Gfx *, struct OrientedFace *, f32 (*)[3]);

// Appends one vertex to the vertex load (closing the load and opening a new one when it is full) and returns its
// slot through *slot.
static inline Gfx *pushSpriteFaceVert(Gfx *gfx, struct FaceVtx *v, u16 *slot) {
    if (0x20 - gVtxLoad.count < 1) {
        closeFaceVtxLoad();
        gVtxCacheStamp++;
        if (gVtxCacheStamp == 0) {
            gVtxCacheStamp = 1;
        }
        gfx = openVtxLoad(gfx, 0);
    }
    ((struct FaceVtx *)gVtxLoad.buf)[gVtxLoad.count] = *v;
    *slot = gVtxLoad.count++;
    return gfx;
}
static inline Gfx *pushSpriteFaceVert2(Gfx *gfx, struct FaceVtx *v) {
    if (0x20 - gVtxLoad.count < 1) {
        closeFaceVtxLoad();
        gVtxCacheStamp++;
        if (gVtxCacheStamp == 0) {
            gVtxCacheStamp = 1;
        }
        gfx = openVtxLoad(gfx, 0);
    }
    ((struct FaceVtx *)gVtxLoad.buf)[gVtxLoad.count] = *v;
    return gfx;
}

#define SPRITE_PACKET(pk, colour, fogp, lutExpr)                                                           \
    pk[0].words.w0 = 0xBD000000 | (((slot * 5) & 0xFF) << 8) | (mode & 0xFF);                              \
    pk[0].words.w1 = colour;                                                                               \
    pk[1].words.w0 = (fogp->r << 24) | (fogp->g << 16) | (fogp->b << 8);                                   \
    t = (u32)(f->width * 256.0f);                                                                          \
    pk[1].words.w1 = (t << 16) | ((u32)(f->height * 256.0f) & 0xFFFF);                                     \
    pk[2].words.w0 = lutExpr;                                                                              \
    pk[2].words.w1 = 0;
#define SPRITE_MODE()                              \
    t = (f->flags >> 10) & 1;                      \
    if (f->flags & 0x800) {                        \
        mode = t | 2;                              \
    } else {                                       \
        mode = t;                                  \
    }                                              \
    if (f->flags & 0x1000) {                       \
        mode |= 4;                                 \
    }

s32 renderLitMeshFaceGroup(f32 (*world)[3], f32 (*inv)[3] UNUSED, struct SceneMeshNode *node) {
    u8 opaqueA;
    u8 opaqueB;
    u8 depthA;
    u8 depthB;
    u16 minDepth;
    u16 maxDepth;
    u8 alphaCache;
    u8 modeCache;
    u16 slot;
    u32 flags;
    u32 i;
    s32 j;
    s32 bucket;
    s32 n;
    struct SpriteFaceNode *fn;
    struct SpriteFace *f;
    u32 mode;
    u32 t; // scratch: the low mode bit, then the 8.8 width
    struct FogRgb *fog;
    u32 lut;
    s32 last;
    struct FogRgb *fogd;
    Gfx *g;
    Gfx *gd;

    node->frame = gFrameRenderState.renderFrame;
    if (node->flags & 8) {
        gCurDLChunkHead = &node->a;
        gCurDLChunkTail = &node->aTail;
        gCurVtxChunkList = &node->vtx[0];
        gCurColChunkList = &node->col[0];
        gCurPatchChunkList = &node->e;
        gCurFaceRefChunkList = &node->faces;
        node->a = NULL;
        node->vtx[0] = NULL;
        node->vtx[1] = NULL;
        node->col[0] = NULL;
        node->col[1] = NULL;
        node->faces = NULL;
        node->e = NULL;
        gDLPatchCount[0] = 0x40;
        gFaceRefCount = 0x40;
        node->flags2 |= 0xC0000000;
        node->flags |= 0x10;
    } else {
        node->flags2 &= ~0x40000000;
    }
    flags = node->flags;
    flags |= 0x280000;
    sortSpriteFaces((struct SortFaceList *)node, (f32 *)world, &opaqueA, &opaqueB, &depthA, &depthB, &minDepth,
                         &maxDepth);
    if (opaqueB || opaqueA) {
        gDisplayListHead = allocateDisplayListBuffer();
        node->dlA = gDisplayListHead;
        gOrderedDrawDl[gOrderedDrawCount].v = (u32)gDisplayListHead;
        gOrderedDrawMtx[gOrderedDrawCount].v = (u32)gMtxBufferHead;
        gOrderedDrawNode[gOrderedDrawCount++].v = (u32)node;
        gDisplayListHead = appendRdpStateDl(gDisplayListHead, flags, &alphaCache, &modeCache);
        DL_ENSURE_ROOM();
        gSPClearGeometryMode(gDisplayListHead++, 0x2200);
        if (opaqueA) {
            gDisplayListHead = openVtxLoad(gDisplayListHead, 0);
            // The fog colour address comes from the &bucketCount register of the loop test (use_related_value).
            for (i = 0; i < gFrameRenderState.bucketCount; i++) {
                fog = &gFrameRenderState.fog;
                if (gMaterialBuckets.stamps[i] == gBucketStamp) {
                    fn = (struct SpriteFaceNode *)gMaterialBuckets.heads[i];
                    DL_ENSURE_ROOM();
                    gDPPipeSync(gDisplayListHead++);
                    emitMaterialTexturedDL(fn->face->matIdx, flags, 4, &modeCache, &alphaCache);
                    // The LUT word is built in its own do/while(0) block (macro style): its loop-depth weight lifts
                    // lut above last in global-alloc priority, so lut/tex get s5 and last s6 as in the target.
                    do {
                        lut = (i >> 1) - 1;
                        lut = (getTextureSlotWidth(lut) << 21) | ((getTextureSlotHeight(lut) << 5) & 0xFFE0);
                    } while (0);
                    do {
                        f = fn->face;
                        if (!(f->flags & 3)) {
                            gDisplayListHead = pushSpriteFaceVert(gDisplayListHead, &f->vtx, &slot);
                            SPRITE_MODE();
                            if (gDLChunkEnd < gDisplayListHead + 3) {
                                gSPLine3D(gDisplayListHead, 0, 0, 0);
                                gDisplayListHead = allocateDisplayListBuffer();
                            }
                            if (f->flags & 0x200) {
                                g = gDisplayListHead;
                                SPRITE_PACKET(g,
                                              (f->rgba[0] << 24) | (f->rgba[1] << 16) | (f->rgba[2] << 8) | f->rgba[3],
                                              fog, lut);
                            } else {
                                g = gDisplayListHead;
                                SPRITE_PACKET(g, 0xFFFFFFFF, fog, lut);
                            }
                            gDisplayListHead += 3;
                        }
                        fn = fn->next;
                    } while (fn != NULL);
                }
            }
            closeFaceVtxLoad();
            gVtxCacheStamp++;
            if (gVtxCacheStamp == 0) {
                gVtxCacheStamp = 1;
            }
        }
        if (opaqueB) {
            DL_ENSURE_ROOM();
            gSPMatrix(gDisplayListHead++, gIdentityFixedMtx, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
            gDisplayListHead = openVtxLoad(gDisplayListHead, 0);
            for (i = 0; i < gFrameRenderState.bucketCount; i++) {
                if (gMaterialBuckets.stamps[i] == gBucketStamp) {
                    fn = (struct SpriteFaceNode *)gMaterialBuckets.heads[i];
                    DL_ENSURE_ROOM();
                    gDPPipeSync(gDisplayListHead++);
                    emitMaterialTexturedDL(fn->face->matIdx, flags, 0x14, &modeCache, &alphaCache);
                    do {
                        if (fn->face->flags & 3) {
                            gDisplayListHead = buildOrientedFaceGeometry(gDisplayListHead, (struct OrientedFace *)fn->face, world);
                        }
                        fn = fn->next;
                    } while (fn != NULL);
                }
            }
            closeFaceVtxLoad();
            gVtxCacheStamp++;
            if (gVtxCacheStamp == 0) {
                gVtxCacheStamp = 1;
            }
        }
        DL_ENSURE_ROOM();
        gSPEndDisplayList(gDisplayListHead++);
    } else {
        node->dlA = NULL;
    }
    if (depthB || depthA) {
        gDisplayListHead = allocateDisplayListBuffer();
        node->dlB = gDisplayListHead;
        j = (s32)(world[3][2] * 256.0f / 512.0f);
        if (j >= 0) {
            bucket = 0x3F;
            if (j < 0x40) {
                bucket = j;
            }
        } else {
            bucket = 0;
        }
        n = gDepthDrawEntryCount;
        gDepthDrawEntryCount = n + 1;
        gDepthDrawEntries[n].next = gRenderPassBuckets[gRenderPassCount].meshBuckets[bucket];
        gRenderPassBuckets[gRenderPassCount].meshBuckets[bucket] = &gDepthDrawEntries[n];
        gDepthDrawEntryDl[n].v = (u32)gDisplayListHead;
        gDepthDrawEntryMtx[n].v = (u32)gMtxBufferHead;
        gDepthDrawEntryNode[n].v = (u32)node;
        gDepthDrawEntryDepthOnly[n].v = !(opaqueB || opaqueA);
        flags |= 0x280000;
        gDisplayListHead = appendRdpStateDl(gDisplayListHead, flags, &alphaCache, &modeCache);
        DL_ENSURE_ROOM();
        gSPClearGeometryMode(gDisplayListHead++, 0x2200);
        if (depthA) {
            gDisplayListHead = openVtxLoad(gDisplayListHead, 0);
            last = -1;
            for (j = maxDepth; j >= minDepth; j--) {
                fogd = &gFrameRenderState.fog;
                if (gDepthBucketStamps[j] == gBucketStamp) {
                    fn = (struct SpriteFaceNode *)gDepthBucketHeads[j];
                    do {
                        f = fn->face;
                        if (!(f->flags & 3)) {
                            i = f->matIdx;
                            if (i != (u32)last) {
                                DL_ENSURE_ROOM();
                                gDPPipeSync(gDisplayListHead++);
                                emitMaterialTexturedDLAlt(i, flags, 4, &modeCache);
                                last = i;
                            }
                            gDisplayListHead = pushSpriteFaceVert2(gDisplayListHead, &f->vtx);
                            slot = gVtxLoad.count;
                            gVtxLoad.count = slot + 1;
                            lut = gMaterialSlots[last].textureSlot;
                            SPRITE_MODE();
                            if (gDLChunkEnd < gDisplayListHead + 3) {
                                gSPLine3D(gDisplayListHead, 0, 0, 0);
                                gDisplayListHead = allocateDisplayListBuffer();
                            }
                            if (f->flags & 0x200) {
                                gd = gDisplayListHead;
                                SPRITE_PACKET(gd,
                                              (f->rgba[0] << 24) | (f->rgba[1] << 16) | (f->rgba[2] << 8) | f->rgba[3],
                                              fogd,
                                              (getTextureSlotWidth(lut) << 21) |
                                                  ((getTextureSlotHeight(lut) << 5) & 0xFFE0));
                            } else {
                                gd = gDisplayListHead;
                                SPRITE_PACKET(gd, 0xFFFFFFFF, fogd,
                                              (getTextureSlotWidth(lut) << 21) |
                                                  ((getTextureSlotHeight(lut) << 5) & 0xFFE0));
                            }
                            gDisplayListHead += 3;
                        }
                        fn = fn->next;
                    } while (fn != NULL);
                }
            }
            closeFaceVtxLoad();
            gVtxCacheStamp++;
            if (gVtxCacheStamp == 0) {
                gVtxCacheStamp = 1;
            }
        }
        if (depthB) {
            DL_ENSURE_ROOM();
            gSPMatrix(gDisplayListHead++, gIdentityFixedMtx, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
            gDisplayListHead = openVtxLoad(gDisplayListHead, 0);
            last = -1;
            for (j = maxDepth; j >= minDepth; j--) {
                if (gDepthBucketStamps[j] == gBucketStamp) {
                    fn = (struct SpriteFaceNode *)gDepthBucketHeads[j];
                    do {
                        f = fn->face;
                        if (f->flags & 3) {
                            i = f->matIdx;
                            if (i != (u32)last) {
                                DL_ENSURE_ROOM();
                                gDPPipeSync(gDisplayListHead++);
                                emitMaterialTexturedDLAlt(i, flags, 0x14, &modeCache);
                                last = i;
                            }
                            gDisplayListHead = buildOrientedFaceGeometry(gDisplayListHead, (struct OrientedFace *)f, world);
                        }
                        fn = fn->next;
                    } while (fn != NULL);
                }
            }
            closeFaceVtxLoad();
            gVtxCacheStamp++;
            if (gVtxCacheStamp == 0) {
                gVtxCacheStamp = 1;
            }
        }
        DL_ENSURE_ROOM();
        gSPEndDisplayList(gDisplayListHead++);
    } else {
        node->dlB = NULL;
    }
    selectFrameDLLists();
    return 1;
}

#undef SPRITE_PACKET
#undef SPRITE_MODE

struct SceneGraphNode {
    struct SceneGraphNode *next;  /* 0x00 */
    u8 pad04[8];
    struct SceneGraphNode *child; /* 0x0C */
    struct SceneMeshNode *meshes; /* 0x10 */
    u8 pad14[8];
    f32 mtx[4][3];                /* 0x1C */
};

struct SceneRenderCtx {
    u8 pad00[4];
    struct SceneLight *lights; /* 0x04 */
    u8 pad08[0x24];
    f32 mtx[4][3];             /* 0x2C */
};

extern f32 gSceneNodeInvScratch[4][3];
extern struct SceneMeshNode *gCurSceneMesh;
extern struct SceneLight *gCurSceneLight;

void mat3x4Multiply(f32 (*)[3], f32 (*)[3], f32 (*)[3]);
void convertMat3x4ToN64Mtx(Gfx *, f32 (*)[3]);
s32 processSceneNode(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *, struct SceneRenderCtx *);

extern f32 gProjZOffset;
extern f32 gProjZScale;
extern f32 gNearPlane;
extern f32 gPrimDepth;
s32 submitSceneNodeRender(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *, struct SceneRenderCtx *, u8);
s32 renderLitTexturedMeshFaces(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *, s32);
s32 renderFlatMeshFaceGroup(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *);
s32 renderLitMeshFaceGroup(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *);

s32 processMeshdef1ForLod(struct meshdef1 *mesh, f32 (*world)[3], struct SceneRenderCtx *ctx) {
    f32 local[4][3];
    f32 inv[4][3];
    struct SceneLight *light;
    f32 scale;

    if (mesh->flags & 0x80000) {
        if (mesh->some_float <= gNearPlane) {
            scale = gNearPlane * 256.0f;
        } else {
            scale = mesh->some_float * 256.0f;
        }
        gPrimDepth = (u16)((((gProjZScale * scale + gProjZOffset) / scale) * 511.0f + 511.0f) * 32.0f);
    }
    if (mesh->flags & 0xC0000000) {
        return 0;
    }
    mesh->flags = (mesh->flags | 8) & ~0x10;
    if (world == NULL) {
        setMat34Identity(local);
        submitSceneNodeRender(local, NULL, (struct SceneMeshNode *)mesh, NULL, 0);
    } else {
        mat3x3InverseInto(inv, world);
        mat3x3InverseInto(local, ctx->mtx);
        mat3x4Multiply(local, world, local);
        for (light = ctx->lights; light != NULL; light = *(struct SceneLight **)light) {
            transformLightByType(light, inv);
        }
        submitSceneNodeRender(local, inv, (struct SceneMeshNode *)mesh, ctx, 0);
    }
    return 1;
}

extern struct SceneMeshNode *gMeshCommitQueue[];

// Returns s32 with explicit (u8) casts: the draw path returns ok without an andi, every other path masks.
// The draw block sits inside the first frame test (that is where the target lays it out) and is reached by goto.
s32 processSceneNode(f32 (*world)[3], f32 (*inv)[3], struct SceneMeshNode *node, struct SceneRenderCtx *ctx) {
    struct SceneMeshNode *lod;
    s32 ok = 1;
    s32 r;
    s32 b;
    s32 c;
    s32 i;
    f32 scale;

    if (node->flags & 4) {
        lod = node->lod;
        if (gFrameRenderState.renderFrame == lod->frame) {
        draw:
            if (lod->dlA != NULL) {
                gOrderedDrawDl[gOrderedDrawCount].v = (u32)lod->dlA;
                gOrderedDrawMtx[gOrderedDrawCount].v = (u32)gMtxBufferHead;
                gOrderedDrawNode[gOrderedDrawCount++].v = (u32)node;
            }
            if (lod->dlB != NULL) {
                b = (s32)(world[3][2] * 256.0f) / 512;
                if (b >= 0) {
                    c = 0x3F;
                    if (b < 0x40) {
                        c = b;
                    }
                } else {
                    c = 0;
                }
                i = gDepthDrawEntryCount;
                gDepthDrawEntries[i].next = gRenderPassBuckets[gRenderPassCount].meshBuckets[c];
                gRenderPassBuckets[gRenderPassCount].meshBuckets[c] = &gDepthDrawEntries[i];
                // Written in reverse field order: that order is what gives the target's load/store schedule.
                gDepthDrawEntryDl[i].v = (u32)lod->dlB;
                gDepthDrawEntryMtx[i].v = (u32)gMtxBufferHead;
                gDepthDrawEntryNode[i].v = (u32)node;
                gDepthDrawEntryCount = i + 1;
                gDepthDrawEntryDepthOnly[i].v = lod->dlA == NULL;
            }
            return ok;
        }
        gMeshCommitQueue[gMeshCommitCount++] = lod;
        if (lod->flags & 0x10) {
            if (!(lod->flags & 0x260)) {
                goto draw;
            }
            lod->flags2 &= ~0x40000000;
            if (lod->flags & 0xC0000000) {
                if ((s32)node->flags >= 0) {
                    goto mark;
                }
                if ((u8)renderUnlitMeshFaces((s32)world, (s32)inv, (struct UnlitMesh *)node) == 0) {
                    return 0;
                }
            } else {
                if ((u8)renderLitTexturedMeshFaces(world, inv, lod, (s32)ctx) == 0) {
                    return 0;
                }
            }
        mark:
            lod->flags2 |= 0x20000000;
            goto draw;
        }
        if (lod->flags & 0x80000) {
            if (lod->lodDist <= gNearPlane) {
                scale = gNearPlane * 256.0f;
            } else {
                scale = lod->lodDist * 256.0f;
            }
            gPrimDepth = (u16)((((gProjZScale * scale + gProjZOffset) / scale) * 511.0f + 511.0f) * 32.0f);
        }
        if ((s32)lod->flags < 0) {
            ok = renderFlatMeshFaceGroup(world, inv, lod);
        } else if (lod->flags & 0x40000000) {
            ok = renderLitMeshFaceGroup(world, inv, lod);
        } else {
            ok = submitSceneNodeRender(world, inv, lod, ctx, 1);
        }
        if ((u8)ok) {
            lod->flags2 |= 0x20000000;
        }
        return (u8)ok;
    }
    // Nested, not (flags & 8) && (flags & 0x10): fold would merge that into one (flags & 0x18) == 0x18 test.
    if (node->flags & 8) {
        if (node->flags & 0x10) {
            if (node->flags & 0x260) {
                if (node->flags2 & 0x20000000) {
                    node->flags2 &= ~0x20000000;
                    return 1;
                }
                node->flags2 &= ~0x40000000;
                if (node->flags & 0xC0000000) {
                    if ((s32)node->flags < 0) {
                        if ((u8)renderUnlitMeshFaces((s32)world, (s32)inv, (struct UnlitMesh *)node) == 0) {
                            return 0;
                        }
                    }
                } else {
                    if ((u8)renderLitTexturedMeshFaces(world, inv, node, (s32)ctx) == 0) {
                        return 0;
                    }
                }
            }
            lod = node;
            goto draw;
        }
    }
    if (node->flags2 & 0x20000000) {
        node->flags2 &= ~0x20000000;
        // In-struct read (gcc 2.7.2 MEM_IN_STRUCT): it conflicts with the flags2 store above, so it stays after it.
        if (gFrameRenderState.renderFrame == node->frame) {
            lod = node->lod;
            goto draw;
        }
    }
    if (node->flags & 0x80000) {
        if (node->lodDist <= gNearPlane) {
            scale = gNearPlane * 256.0f;
        } else {
            scale = node->lodDist * 256.0f;
        }
        gPrimDepth = (u16)((((gProjZScale * scale + gProjZOffset) / scale) * 511.0f + 511.0f) * 32.0f);
    }
    if ((s32)node->flags < 0) {
        r = (u8)renderFlatMeshFaceGroup(world, inv, node);
    } else if (node->flags & 0x40000000) {
        r = (u8)renderLitMeshFaceGroup(world, inv, node);
    } else {
        r = (u8)submitSceneNodeRender(world, inv, node, ctx, 1);
    }
    return r;
}

u8 traverseSceneGraphRecursive(struct SceneGraphNode *node, f32 (*parent)[3], f32 (*parentInv)[3], struct SceneRenderCtx *ctx) {
    f32 world[4][3];
    f32 inv[4][3];
    u8 ok = 1;

    do {
        mat3x4Multiply(parent, node->mtx, world);
        if (parentInv != NULL) {
            mat3x3InverseInto(gSceneNodeInvScratch, node->mtx);
            mat3x4Multiply(gSceneNodeInvScratch, parentInv, inv);
        } else {
            mat3x3InverseInto(inv, node->mtx);
        }
        if (node->meshes != NULL) {
            convertMat3x4ToN64Mtx(gMtxBufferHead, world);
            for (gCurSceneLight = ctx->lights; gCurSceneLight != NULL; gCurSceneLight = *(struct SceneLight **)gCurSceneLight) {
                transformLightByType(gCurSceneLight, inv);
            }
            for (gCurSceneMesh = node->meshes; gCurSceneMesh != NULL && ok; gCurSceneMesh = gCurSceneMesh->next) {
                ok = processSceneNode(world, inv, gCurSceneMesh, ctx);
            }
            gMtxBufferHead += 8;
        }
        if (node->child != NULL && ok) {
            ok = traverseSceneGraphRecursive(node->child, world, inv, ctx);
        }
        node = node->next;
    } while (node != NULL && ok);
    return ok;
}

// The if/else arms for s and t (not "t = 0; if (...)") are what make the target re-extend x0/y0 and reload the
// screen size afterwards; u16 s/t give the 0xFFE0 mask inside gDPTextureRectangle.
void drawTextGlyphRect(s32 unused UNUSED, s16 x0, s16 y0, s16 x1, s16 y1, u16 dsdx, u16 dtdy) {
    u16 s;
    u16 t;
    Gfx *p;

    if ((y1 < 0) | (x1 < 0)) {
        return;
    }
    if (y0 < (s16)(gScreenHeight * 4) && x0 < (s16)(gScreenWidth * 4)) {
        if (y0 < 0) {
            t = (u32)-y0 >> 1;
            y0 = 0;
        } else {
            t = 0;
        }
        if (x0 < 0) {
            s = (u32)-x0 >> 1;
            x0 = 0;
        } else {
            s = 0;
        }
        if ((u32)y1 > gScreenHeight * 4) {
            y1 = gScreenHeight * 4;
        }
        if ((u32)x1 > gScreenWidth * 4) {
            x1 = gScreenWidth * 4;
        }
        if (gDisplayListHead + 1 >= gDLChunkEnd) {
            gSPLine3D(gDisplayListHead, 0, 0, 0);
            gDisplayListHead = allocateDisplayListBuffer();
        }
        p = gDisplayListHead;
        gDPTextureRectangle(p, x0, y0, x1, y1, G_TX_RENDERTILE, s << 5, t << 5, dsdx, dtdy);
        gDisplayListHead = p + 2;
    }
}

// Camera block passed by 4D900, 6E500 and 1381D0; traverseSceneGraphRecursive takes it as its render ctx.
struct CameraSetup {
    struct SceneGraphNode *scene; /* 0x00 */
    struct SceneLight *lights;    /* 0x04 */
    struct SubtitleNode *late;    /* 0x08 */
    struct SubtitleNode *early;   /* 0x0C */
    s32 width;                    /* 0x10 */
    s32 height;                   /* 0x14 */
    s32 centerX;                  /* 0x18 */
    s32 centerY;                  /* 0x1C */
    f32 fov;                      /* 0x20 */
    f32 nearPlane;                /* 0x24 */
    f32 farPlane;                 /* 0x28 */
    f32 mtx[4][3];                /* 0x2C */
};
struct GlyphPos {
    s16 x;
    s16 y;
};
// A grid of text glyphs (material indices, 0xFFFF = blank) drawn as textured rectangles.
struct SubtitleNode {
    struct SubtitleNode *next; /* 0x00 */
    u8 pad04[4];
    u16 cols;                  /* 0x08 */
    u16 rows;                  /* 0x0A */
    u16 *glyphs;               /* 0x0C */
    struct GlyphPos *pos;      /* 0x10 per-glyph offsets, used when flags & 0x10 */
    u32 flags;                 /* 0x14 */
    f32 x;                     /* 0x18 */
    f32 y;                     /* 0x1C */
    f32 depth;                 /* 0x20 */
    f32 scaleX;                /* 0x24 */
    f32 scaleY;                /* 0x28 */
    u8 r, g, b, a;             /* 0x2C */
};
// Glyph cell queued in a material bucket (same pool and buckets as the face sort).
struct GlyphBucketNode {
    struct GlyphBucketNode *next; /* 0x0 */
    u16 col;                      /* 0x4 */
    u16 row;                      /* 0x6 */
};
// Depth-sorted DL list nodes of the 32-bucket half of gRenderPassBuckets[k] (gRenderPassTextBuckets is its +0x100).
struct TextDlRef {
    struct TextDlRef *next; /* 0x0 */
    Gfx *dl;                /* 0x4 */
};
struct TextDlRefDl {
    Gfx *dl;
    u8 pad[4];
};
struct TextDepthBuckets {
    struct TextDlRef *heads[0x20];
    u8 pad[0x100];
}; // size 0x180
extern struct TextDepthBuckets gRenderPassTextBuckets[];
extern struct TextDlRef gTextDlRefs[];
extern struct TextDlRefDl gTextDlRefDls[];

// Through an inline so the conversion result is a separate pseudo, copied into w/h as in the target.
static inline u32 glyphPixels(u16 size, f32 scale) {
    return size * scale * 4.0f;
}

// Draws a glyph grid as texture rectangles in its own DL chunk: glyphs are bucketed by texture (the face-sort
// pool and buckets), then each bucket emits its material and rectangles. flags & 1 queues the chunk in the
// depth-sorted list (gRenderPassTextBuckets) instead of the extra DL ranges (gTextDLs).
void drawGlyphGrid(struct SubtitleNode *node, struct CameraSetup *cam) {
    u8 alphaCache;
    u8 modeCache;
    u16 dsdx; // declared first: the spill slots of dsdx, dtdy, hi, baseX, baseY follow pseudo creation order
    u16 dtdy;
    struct GlyphBucketNode *pool;
    struct GlyphBucketNode *b;
    Gfx *start;
    u32 mode;
    u32 flags;
    u32 k;
    u32 n;
    u16 row;
    u16 col;
    u16 d;
    u16 lo;
    u16 hi;
    u16 mat;
    u16 tex;
    u32 w UB_INIT(0);
    u32 h UB_INIT(0);
    u16 baseX;
    u16 baseY;
    f32 scale;
    struct GlyphPos *pos UB_INIT(0);
    s16 x; // s16, not s32: no zero-extension of baseX/baseY for loop.c to hoist out of the glyph loops
    s16 y;

    gBucketStamp++;
    if (gBucketStamp == 0) {
        gBucketStamp = 1;
    }
    for (k = 0; k < gBucketClearsPerFrame; k++) {
        gMaterialBuckets.stamps[gMaterialBucketClearIndex++] = 0;
        if (isBucketCount(gMaterialBucketClearIndex, &gFrameRenderState.bucketCount)) {
            gMaterialBucketClearIndex = 0;
        }
        gDepthBucketStamps[gDepthBucketClearIndex++] = 0;
        if (gDepthBucketClearIndex == 0x400) {
            gDepthBucketClearIndex = 0;
        }
    }
    pool = (struct GlyphBucketNode *)gVideoThreadStack;
    lo = 0xFFFF;
    hi = 0;
    n = 0;
    for (row = 0; row < node->rows; row++) {
        for (col = 0; col < node->cols; n++, col++) { // n++ first: sched1 then loads cols before col++
            if (node->glyphs[n] != 0xFFFF) {
                // the ternary, not "d = 0; if (...)", gives the target's v0/v1 choice for the glyph and table base
                d = (gMaterialSlots[node->glyphs[n]].material_type & 1)
                        ? gMaterialSlots[node->glyphs[n]].textureSlot + 1
                        : 0;
                if (d < lo) {
                    lo = d;
                }
                if (hi < d) {
                    hi = d;
                }
                b = pool++;
                b->col = col;
                b->row = row;
                if (gMaterialBuckets.stamps[d] == gBucketStamp) {
                    b->next = (struct GlyphBucketNode *)gMaterialBuckets.heads[d];
                } else {
                    b->next = NULL;
                    gMaterialBuckets.stamps[d] = gBucketStamp;
                }
                gMaterialBuckets.heads[d] = (struct FaceBucketNode *)b;
            }
        }
    }
    start = gDisplayListHead = allocateDisplayListBuffer();
    flags = node->flags;
    mode = 0x210000;
    if (!(flags & 4)) {
        mode = 0x230000;
    }
    if (!(flags & 8)) {
        mode |= 0x40000;
    }
    if (flags & 0x20) {
        mode |= 0x8000;
    }
    mode |= flags & 0x1C00000;
    mode |= flags & 0xE000000;
    if (flags & 0xC) {
        DL_ENSURE_ROOM();
        if (node->depth <= gNearPlane) {
            scale = gNearPlane * 256.0f;
        } else {
            scale = node->depth * 256.0f;
        }
        gPrimDepth = (u16)((((gProjZScale * scale + gProjZOffset) / scale) * 511.0f + 511.0f) * 32.0f);
        mode |= 0x80000;
    }
    gDisplayListHead = appendRdpStateDl(gDisplayListHead, mode, &alphaCache, &modeCache);
    DL_ENSURE_ROOM();
    if (node->flags & 2) {
        gDPSetPrimColor(gDisplayListHead++, 0x80, 0, node->r, node->g, node->b, node->a);
    } else {
        gDPSetPrimColor(gDisplayListHead++, 0x80, 0, 0xFF, 0xFF, 0xFF, 0xFF);
    }
    baseX = (s32)((node->x + cam->centerX) * 4.0f);
    baseY = (s32)((node->y + cam->centerY) * 4.0f);
    dsdx = 1024.0f / node->scaleX;
    dtdy = 1024.0f / node->scaleY;
    if (node->flags & 0x10) {
        pos = node->pos;
    } else {
        n = 0;
        while (node->glyphs[n] == 0xFFFF) {
            n++;
        }
        tex = gMaterialSlots[node->glyphs[n]].textureSlot;
        w = glyphPixels(getTextureSlotWidth(tex), node->scaleX);
        h = glyphPixels(getTextureSlotHeight(tex), node->scaleY);
    }
    if (!(node->flags & 1)) { // a fresh read of node->flags, not the earlier flags variable (register choice)
        gTextDLs[gTextDLCount++] = start;
        for (d = lo; d <= hi; d++) {
            if (gMaterialBuckets.stamps[d] == gBucketStamp) {
                b = (struct GlyphBucketNode *)gMaterialBuckets.heads[d];
                n = b->col + b->row * node->cols;
                mat = node->glyphs[n];
                DL_ENSURE_ROOM();
                gDPPipeSync(gDisplayListHead++);
                emitMaterialTexturedDL(mat, mode, 4, &modeCache, &alphaCache);
                for (; b != NULL; b = b->next) {
                    if (node->flags & 0x10) {
                        n = b->col + b->row * node->cols;
                        tex = gMaterialSlots[mat].textureSlot;
                        w = glyphPixels(getTextureSlotWidth(tex), node->scaleX);
                        h = glyphPixels(getTextureSlotHeight(tex), node->scaleY);
                        x = baseX + (s32)(pos[n].x * node->scaleX * 4.0f);
                        y = baseY + (s32)(pos[n].y * node->scaleY * 4.0f);
                    } else {
                        x = baseX + w * b->col;
                        y = baseY + h * b->row;
                    }
                    drawTextGlyphRect((s32)gDisplayListHead, x, y, x + w, y + h, dsdx, dtdy);
                }
            }
        }
    } else {
        n = 0;
        if (node->flags & 0xC) {
            n = (s32)(node->depth * 256.0f / 1024.0f);
            n = (n > 0x1F) ? 0x1F : n;
        }
        k = gTextDlRefCount++;
        gTextDlRefs[k].next = gRenderPassTextBuckets[gRenderPassCount].heads[n];
        gRenderPassTextBuckets[gRenderPassCount].heads[n] = &gTextDlRefs[k];
        gTextDlRefDls[k].dl = start;
        for (d = lo; d <= hi; d++) {
            if (gMaterialBuckets.stamps[d] == gBucketStamp) {
                b = (struct GlyphBucketNode *)gMaterialBuckets.heads[d];
                n = b->col + b->row * node->cols;
                mat = node->glyphs[n];
                DL_ENSURE_ROOM();
                gDPPipeSync(gDisplayListHead++);
                emitMaterialTexturedDLAlt(mat, mode, 4, &modeCache);
                for (; b != NULL; b = b->next) {
                    if (node->flags & 0x10) {
                        n = b->col + b->row * node->cols;
                        tex = gMaterialSlots[mat].textureSlot;
                        w = glyphPixels(getTextureSlotWidth(tex), node->scaleX);
                        h = glyphPixels(getTextureSlotHeight(tex), node->scaleY);
                        x = baseX + (s32)(pos[n].x * node->scaleX * 4.0f);
                        y = baseY + (s32)(pos[n].y * node->scaleY * 4.0f);
                    } else {
                        x = baseX + w * b->col;
                        y = baseY + h * b->row;
                    }
                    drawTextGlyphRect((s32)gDisplayListHead, x, y, x + w, y + h, dsdx, dtdy);
                }
            }
        }
    }
    DL_ENSURE_ROOM();
    gSPEndDisplayList(gDisplayListHead++);
}
// Integer and fraction halves of an N64 Mtx.
struct MtxHalves {
    s16 i[16];
    u16 f[16];
};

extern f32 gViewAspectScale;
extern f32 gFarPlane;
extern u8 gFieldRenderFlag;
extern f32 gCameraInvMtx[4][3];
void guPerspective(Mtx *, u16 *, f32, f32, f32, f32, f32);
void guScale(Mtx *, f32, f32, f32);
void guMtxCatL(Mtx *, Mtx *, Mtx *);
void drawGlyphGrid(struct SubtitleNode *, struct CameraSetup *);

// In setupCameraMatrices the fog distance, fog colour, 864 flag, 870 word and the second scissor's bounds are read
// through the frameState views (above) after the Gfx stores before them, as struct fields would be. The first
// scissor's 83C is a plain read: an inline call is pre-expanded at the start of the statement, which would load it
// before the 838 conversion.
s32 setupCameraMatrices(struct CameraSetup *cam) {
    Mtx flip;
    u16 vp[8];
    u16 perspNorm;
    f32 fogNear;
    f32 fogFar;
    f32 scale;
    f32 t;
    f32 range;
    Gfx *g;
    struct SubtitleNode *n;

    guPerspective((Mtx *)gMtxBufferHead, &perspNorm, cam->fov,
                  ((f32)cam->width / (f32)cam->height) * ((f32)(u32)gDisplayFullHeight / (f32)gScreenWidth) *
                      gViewAspectScale,
                  cam->nearPlane * 256.0f, cam->farPlane * 256.0f, 1.0f);
    guScale(&flip, 1.0f, 1.0f, -1.0f);
    guMtxCatL(&flip, (Mtx *)gMtxBufferHead, (Mtx *)gMtxBufferHead);
    gProjZScale = (f32)((((struct MtxHalves *)gMtxBufferHead)->i[10] << 16) |
                                ((struct MtxHalves *)gMtxBufferHead)->f[10]) / 65536.0f;
    gProjZOffset = (f32)((((struct MtxHalves *)gMtxBufferHead)->i[14] << 16) |
                                ((struct MtxHalves *)gMtxBufferHead)->f[14]) / 65536.0f;
    gNearPlane = cam->nearPlane;
    gFarPlane = cam->farPlane;
    gViewportX0 = cam->centerX - cam->width / 2;
    gViewportY0 = cam->centerY - cam->height / 2;
    gViewportX1 = cam->centerX + cam->width / 2 - 1;
    gViewportY1 = cam->centerY + cam->height / 2 - 1;
    gPassOrderedDrawStart[gRenderPassCount].v = gOrderedDrawCount;
    // Viewport (vscale, vtrans) written straight into the display list after a 0x03800000 movemem header.
    vp[0] = (cam->width * 4) >> 1;
    vp[1] = (cam->height * 4) >> 1;
    vp[2] = 0x1FF;
    vp[3] = 0;
    vp[4] = cam->centerX * 4;
    vp[5] = cam->centerY * 4;
    vp[6] = 0x1FF;
    vp[7] = 0;
    gDisplayListHead = allocateDisplayListBuffer();
    gOrderedDrawDl[gOrderedDrawCount].v = (u32)gDisplayListHead;
    gOrderedDrawMtx[gOrderedDrawCount].v = 0;
    gOrderedDrawNode[gOrderedDrawCount++].v = 0;
    gDPPipeSync(gDisplayListHead++);
    gDPLoadSync(gDisplayListHead++);
    gDPTileSync(gDisplayListHead++);
    gSPMatrix(gDisplayListHead++, gMtxBufferHead, G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    gMtxBufferHead += 8;
    gSPPerspNormalize(gDisplayListHead++, perspNorm);
    g = gDisplayListHead;
    g[0].words.w0 = 0x03800000;
    g[0].words.w1 = 0;
    g[1].words.w0 = (vp[0] << 16) | vp[1];
    g[1].words.w1 = (vp[2] << 16) | vp[3];
    g[2].words.w0 = (vp[4] << 16) | vp[5];
    g[2].words.w1 = (vp[6] << 16) | vp[7];
    gDisplayListHead = g + 3;

    if (frameStateF32(&gFrameRenderState.fogNear) <= gNearPlane) {
        scale = gNearPlane * 256.0f;
    } else {
        scale = frameStateF32(&gFrameRenderState.fogNear) * 256.0f;
    }
    t = (gProjZScale * scale + gProjZOffset) / scale;
    if (t < -1.0f) {
        fogNear = 0.0f;
    } else {
        fogNear = (t + 1.0f) / 2.0f;
    }
    if (gFrameRenderState.fogFar <= gNearPlane) {
        scale = gNearPlane * 256.0f;
    } else {
        scale = gFrameRenderState.fogFar * 256.0f;
    }
    t = (gProjZScale * scale + gProjZOffset) / scale;
    if (t < -1.0f) {
        fogFar = 0.0f;
    } else {
        fogFar = (t + 1.0f) / 2.0f;
    }
    if (fogFar <= fogNear) {
        fogNear = fogFar - 0.0001;
    }
    range = fogFar - fogNear;
    gMoveWd(gDisplayListHead++, 8, 0, (s32)((0.5f / range) * 65536.0f));
    gMoveWd(gDisplayListHead++, 0xA, 0, (s32)(((0.5f - fogNear) / range) * 65536.0f));
    gDPSetFogColor(gDisplayListHead++, frameStateU8(&gFrameRenderState.fog.r),
                   frameStateU8(&gFrameRenderState.fog.g), frameStateU8(&gFrameRenderState.fog.b), 0xFF);
    if (frameStateU8(&gFieldRenderFlag)) {
        gFieldScissorCmds[gFieldScissorCmdCount++] = gDisplayListHead;
    }
    gDPSetScissor(gDisplayListHead++, G_SC_NON_INTERLACE, 0, 0, frameStateU32(&gScreenWidth), gScreenHeight);
    // The word test is unk01 and unk02 together.
    if (frameStateU8(&gFrameRenderState.clearEnabled) && (frameStateU32((u32 *)&gFrameRenderState) & 0xFFFF00)) {
        emitFrameClearDl(gFrameRenderState.clearColorEnabled, gFrameRenderState.clearDepth);
    } else {
        gDPSetDepthImage(gDisplayListHead++, frameStateS32(&gDepthBuffer) - 0x80000000);
        gColorImageCmds[gColorImageCmdCount++] = gDisplayListHead;
        if (frameStateS16(&gFramebufferBpp) >= 0x18) {
            gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_32b, frameStateU32(&gScreenWidth), 0);
        } else {
            gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, frameStateU32(&gScreenWidth), 0);
        }
    }
    if (gScreenOverlayFillPending) {
        gScreenOverlayFillPending = 0;
        emitScreenOverlayFill();
    }
    DL_ENSURE_ROOM();
    gDPPipeSync(gDisplayListHead++);
    DL_ENSURE_ROOM();
    if (gFieldRenderFlag) {
        gFieldScissorCmds[gFieldScissorCmdCount++] = gDisplayListHead;
    }
    gDPSetScissor(gDisplayListHead++, G_SC_NON_INTERLACE,
                  (s16)gViewportX0 < 0 ? 0 : gViewportX0,
                  (s16)gViewportY0 < 0 ? 0 : gViewportY0,
                  frameStateU16(&gViewportX1) < frameStateU32(&gScreenWidth) ? frameStateU16(&gViewportX1) : frameStateU32(&gScreenWidth) - 1,
                  frameStateU16(&gViewportY1) < frameStateU32(&gScreenHeight) ? frameStateU16(&gViewportY1) : frameStateU32(&gScreenHeight) - 1);
    gSPEndDisplayList(gDisplayListHead++);
    if (cam->scene != NULL) {
        s32 pad[4] UNUSED; // unused: the target frame has 16 bytes of locals allocated after perspNorm
        mat3x3InverseInto(gCameraInvMtx, cam->mtx);
        if (!traverseSceneGraphRecursive(cam->scene, cam->mtx, NULL, (struct SceneRenderCtx *)cam)) {
            return 0;
        }
    }
    gPassOrderedDrawEnd[gRenderPassCount].v = gOrderedDrawCount;
    n = cam->early;
    if (n != NULL) {
        gPassEarlyTextStart[gRenderPassCount].v = gTextDLCount;
        do {
            drawGlyphGrid(n, cam);
            n = n->next;
        } while (n != NULL);
        gPassEarlyTextEnd[gRenderPassCount].v = gTextDLCount;
    } else {
        gPassEarlyTextStart[gRenderPassCount].v = 0;
        gPassEarlyTextEnd[gRenderPassCount].v = 0;
    }
    n = cam->late;
    if (n != NULL) {
        gPassLateTextStart[gRenderPassCount].v = gTextDLCount;
        do {
            drawGlyphGrid(n, cam);
            n = n->next;
        } while (n != NULL);
        gPassLateTextEnd[gRenderPassCount].v = gTextDLCount;
    } else {
        gPassLateTextStart[gRenderPassCount].v = 0;
        gPassLateTextEnd[gRenderPassCount].v = 0;
    }
    gRenderPassCount++;
    if (++gFrameRenderState.renderFrame == 0) {
        gFrameRenderState.renderFrame = 1;
    }
    return 1;
}

extern u8 gClearColorR;
extern u8 gClearColorG;
extern u8 gClearColorB;

s32 setClearColor(s32 r, s32 g, s32 b) {
    gClearColorR = r;
    gClearColorG = g;
    gClearColorB = b;
    return 1;
}

s32 setClearEnabled(s32 value) {
    gFrameRenderState.clearEnabled = value;
    return 1;
}

s32 setClearDepth(s32 value) {
    gFrameRenderState.clearDepth = value;
    return 1;
}

s32 setClearColorEnabled(s32 value) {
    gFrameRenderState.clearColorEnabled = value;
    return 1;
}

s32 setFogParams(s32 r, s32 g, s32 b, f32 fogNear, f32 fogScale) {
    gFrameRenderState.fog.r = r;
    gFrameRenderState.fog.g = g;
    gFrameRenderState.fog.b = b;
    gFrameRenderState.fogNear = fogNear;
    gFrameRenderState.fogFar = 32.0f / fogScale + fogNear;
    return 1;
}

s32 setFogColor(s32 r, s32 g, s32 b) {
    gFrameRenderState.fog.r = r;
    gFrameRenderState.fog.g = g;
    gFrameRenderState.fog.b = b;
    return 1;
}


s32 setFogEnabled(s8 enabled) {
    gFrameRenderState.fogEnabled = enabled;
    return 1;
}

s32 resetMaterialPoolWrapper(void) {
    resetMaterialPool();
    return 1;
}

extern f32 gViewAspectScale;

void setViewAspectScale(f32 scale) {
    gViewAspectScale = scale;
}

void *rs_malloc(u32, u16);
extern s32 gDepthBuffer;
extern u8 gViAntialiasFlag;
extern u8 gViInterlaceFlag;
extern u8 gFieldRenderFlag;
extern u8 gViFieldModesFlag;
extern u8 gViDitherFilterFlag;
extern u8 gViDivotFlag;
extern u8 gViGammaFlag;
extern Gfx *gFrameMtxBuffer1;
extern u8 gVtxCacheClearIndex;

// In_struct stores (gcc 2.7.2 MEM_IN_STRUCT), each at its own constant address.
static inline void setU8S(u8 *p, u8 v) {
    ((struct { u8 v; } *)p)->v = v;
}
static inline void setS32S(s32 *p, s32 v) {
    ((struct { s32 v; } *)p)->v = v;
}
static inline void setF32S(f32 *p, f32 v) {
    ((struct { f32 v; } *)p)->v = v;
}

u8 initRenderSubsystem(s16 width, s16 height, s16 top, s16 bottom, s16 bpp, s32 fbs UNUSED, s32 depthBuffer,
                                   struct DisplayListBuffer *pool, u32 poolSize, Gfx **dlBufs, u8 *textureArena,
                                   s32 textureArenaSize, s32 outBuf, s32 outSize, u32 flags, u8 minRetraces UNUSED, u16 nMats,
                                   u16 lutSize) {
    struct material_entry mat;
    u32 pad[2] UNUSED; // unused; the target frame has 8 more bytes
    struct DisplayListBuffer *p;
    struct DisplayListBuffer *prev;
    struct DisplayListBuffer *end;
    s32 i;
    u32 u;
    u32 *pc;
    Gfx *mtxBuf1;
    u32 clearDepth;
    u8 dpNotify0;
    u8 k;
    u8 *rm;
    u8 *cur;

    gScreenWidth = width;
    gScreenHeight = height;
    gDisplayFullHeight = height + top + bottom;
    gFramebufferBpp = bpp;
    if (!(flags & 0x200)) {
        gDepthBuffer = depthBuffer;
    } else {
        gDepthBuffer = 0;
    }
    rm = gVideoFlags; // the target keeps &[0] and &[1] in two registers
    cur = rm + 1;
    rm[1] = (flags & 1) ? 1 : (flags & 2);
    gViAntialiasFlag = (flags >> 2) & 1;
    gViGammaFlag = (flags >> 5) & 1;
    gViDitherFilterFlag = (flags >> 3) & 1;
    gViDivotFlag = (flags >> 4) & 1;
    gViInterlaceFlag = (flags >> 6) & 1;
    gFieldRenderFlag = (flags >> 7) & 1;
    gViFieldModesFlag = (flags >> 8) & 1;
    gTextureArenaStart = textureArena;
    gTextureArenaEnd = textureArena + textureArenaSize;
    gFrameRenderState.nMats = nMats;
    rm[0] = *cur = *cur;
    gViewAspectScale = 1.3333334f;
    gMaterialSlots = rs_malloc(nMats * 4, 0);
    if (!(flags & 0x1000)) {
        gMaterialParamsTable = rs_malloc(frameStateU16(&gFrameRenderState.nMats) * 0x10, 0);
    } else {
        gMaterialParamsTable = NULL;
    }
    if (!(flags & 0x800)) {
        gMaterialNames = rs_malloc(frameStateU16(&gFrameRenderState.nMats) * 0x10, 0);
    } else {
        gMaterialNames = NULL;
    }
    for (i = 0; i < ((struct { u16 v; } *)&gFrameRenderState.nMats)->v; i++) {
        gMaterialSlots[i].material_type = 0;
    }
    mat.material_type = 2;
    strcpy(mat.material_name, "mat_default");
    if (registerHmtTextureInTable(&mat, NULL, 1) == 0xFFFF) {
        return 0;
    }
    pc = &gFrameRenderState.bucketCount;
    *pc = (gFrameRenderState.nMats + 1) * 2;
    gBucketClearsPerFrame = *pc / 255 + 2;
    gMaterialBuckets.heads = rs_malloc((gFrameRenderState.nMats + 1) * 8, 0);
    gMaterialBuckets.stamps = rs_malloc(*pc, 0);
    setU8S(&gFrameRenderState.frameIndex, 0);
    gFrameMtxBuffers[0] = dlBufs[0];
    mtxBuf1 = dlBufs[1];
    clearDepth = flags >> 9;
    clearDepth ^= 1;
    clearDepth &= 1;
    gFrameRenderState.sched.sched.dpNotify = 0;
    dpNotify0 = gFrameRenderState.sched.sched.dpNotify;
    gClearRectList = NULL;
    setU8S(&gBucketStamp, 1);
    setU8S(&gFrameRenderState.clearEnabled, 1);
    setU8S(&gFrameRenderState.clearColorEnabled, 1);
    setU8S(&gFrameRenderState.fog.r, 0xFF);
    setU8S(&gFrameRenderState.fog.g, 0xFF);
    setU8S(&gFrameRenderState.fog.b, 0xFF);
    setU8S(&gFrameRenderState.clearDepth, clearDepth);
    setS32S(&gRenderPresetModeBits, 0x40);
    gFrameRenderState.sched.sched.dpDone = dpNotify0;
    gFrameRenderState.sched.sched.gfxSent = 0;
    setU8S(&gClearColorR, 0);
    setU8S(&gClearColorG, 0);
    setU8S(&gClearColorB, 0);
    setF32S(&gFrameRenderState.fogNear, 400.0f);
    setF32S(&gFrameRenderState.fogFar, 720.0f);
    setU8S(&gFrameRenderState.fogEnabled, 0);
    setU8S(&gFrameRenderState.overlayOn, 0);
    setS32S(&gSecondaryPresetModeBits, 0);
    gspTask.t.output_buff = (void *)outBuf;
    gspTask.t.output_buff_size = (u64 *)(outBuf + (outSize - 0x10));
    setS32S((s32 *)&gFrameMtxBuffer1, (s32)mtxBuf1);
    gFrameRenderState.sched.sched.rspBusy = gFrameRenderState.sched.sched.gfxSent;
    gFrameRenderState.sched.sched.yieldState = 0;
    u = 0;
    if (frameStatePlainU32(&gFrameRenderState.bucketCount) != 0) {
        do {
            gMaterialBuckets.stamps[u] = 0;
            u++;
        } while (u < frameStatePlainU32(&gFrameRenderState.bucketCount));
    }
    gMaterialBucketClearIndex = 0;
    u = 0;
    do {
        gDepthBucketStamps[u] = 0;
        u++;
    } while (u < 0x400);
    gDepthBucketClearIndex = 0;
    initTextureLUTAndAllocBuffers(lutSize, lutSize);
    end = pool + poolSize / sizeof(struct DisplayListBuffer);
    for (p = pool, prev = NULL; p < end; p = p->next) {
        p->prev = prev;
        prev = p;
        p->next = p + 1;
    }
    p[-1].next = NULL;
    gDLChunkFreeList = pool;
    for (k = 0; k < 2; k++) {
        gFrameDLChunkHeads[k] = NULL;
        gFrameVtxChunks[k] = NULL;
        gFrameColChunks[k] = NULL;
        gFramePatchChunks[k] = NULL;
        gFrameFaceRefChunks[k] = NULL;
    }
    gMeshReleaseQueueCount = 0;
    gFrameRenderState.renderFrame = 1;
    rs_memset(gVtxCacheSlotOfVertex, 0, 0x1000);
    for (i = 0x1F; i >= 0; i--) {
        gVtxCacheSlotStamps[i].stamp = 0;
    }
    gVtxCacheStamp = 1;
    gVtxCacheClearIndex = 0;
    gFrameRenderState.frameCounter = 0;
    gTimeSnapshotPrevTime.v = -1;
    gPrevFrameRetraceTime = -1;
    gFrameRetraceDelta = 0;
    gFrameRenderState.sched.frameInProgress = 0;
    return 1;
}

void clearPendingViChanges(void);
void clearPostSwapPendingFlags(void);
u8 initRenderSubsystem(s16, s16, s16, s16, s16, s32, s32, struct DisplayListBuffer *, u32, Gfx **, u8 *, s32,
                                   s32, s32, u32, u8, u16, u16);
void swapBufferWithViMode(void);
void loadDebugAssets(OSId);
extern OSId gBootWorkerId;

// Same body as bufferArbiterProducerScanWait but without the count pointer: inlined into
// advanceVideoFrame the original reads the arbiter count directly (no free s-register there).
static inline void bufferArbiterProducerScanWaitInline(void) {
    volatile u8 *flag = &gFrameRenderState.sched.sched.gfxSent;
    u32 i;

    if (*flag != 0) {
        osRecvMesg(&gGfxTaskDoneMesgQueue, NULL, 1);
        *flag = 0;
        osYieldThread();
    }
    bufferArbiterMarkSlotReady();
    if (gFrameRenderState.sched.sched.dpNotify != 0) {
        osRecvMesg(&gDpDoneMesgQueue, NULL, 1);
        gFrameRenderState.sched.sched.dpNotify = 0;
        osYieldThread();
    }
    gFrameRenderState.sched.frameInProgress = 0;
    bufferArbiterProducerMark();
    do {
        waitOnVideoQueue();
        lockFbArbiter();
        for (i = 0; i < gFbArbiter.count; i++) {
            u8 v = gFbArbiter.state[i];
            if (v == 3) {
                break;
            }
            if (v == 4) {
                break;
            }
        }
        unlockFbArbiter();
    } while (i != gFbArbiter.count);
}

u8 advanceVideoFrame(s16 widthArg, s16 heightArg, u16 topArg, u16 bottomArg, s16 bppArg, s32 fbs, s32 depthBuffer, s32 dlPool, s32 dlPoolSize, s32 mtxBufs, s32 textureArena,
    s32 textureArenaSize, s32 outBuf, s32 outSize, u32 flags, u8 minRetracesArg, u16 nMatsArg, u16 lutSizeArg) {
    s16 width = widthArg;
    s16 height = heightArg;
    s16 top = topArg;
    s16 bottom = bottomArg;
    s16 bpp = bppArg;
    u8 minRetraces = minRetracesArg;
    u16 nMats = nMatsArg;
    u16 lutSize = lutSizeArg;
    bufferArbiterProducerScanWaitInline();
    swapBufferWithViMode();
    waitOnVideoQueue();
    clearPendingViChanges();
    clearPostSwapPendingFlags();
    initVideoSubsystem(width, height, top, bottom, bpp, (flags >> 2) & 1, (flags >> 3) & 1, (flags >> 4) & 1,
                       (flags >> 5) & 1, (flags >> 6) & 1, (flags >> 7) & 1, (flags >> 8) & 1, bpp >= 0x18, (u32 *)fbs,
                       minRetraces, 1);
    if (initRenderSubsystem(width, height, top, bottom, bpp, fbs, depthBuffer, (struct DisplayListBuffer *)dlPool, dlPoolSize,
                                        (Gfx **)mtxBufs, (u8 *)textureArena, textureArenaSize,
                                        outBuf, outSize, flags, minRetraces, nMats, lutSize)) {
        if (buildMaterialFreeList()) {
            loadDebugAssets(gBootWorkerId);
            return 1;
        }
    }
    return 0;
}

s32 initVideoBootWrapper(s16 widthArg, s16 heightArg, u16 topArg, u16 bottomArg, s16 bppArg, s32 fbs, s32 depthBuffer, s32 dlPool, s32 dlPoolSize, s32 mtxBufs, s32 textureArena,
    s32 textureArenaSize, s32 outBuf, s32 outSize, u32 flags, s32 minRetracesArg, s32 nMatsArg, s32 lutSizeArg) {
    s16 width = widthArg;
    s16 height = heightArg;
    s16 top = topArg;
    s16 bottom = bottomArg;
    s16 bpp = bppArg;
    u8 minRetraces = minRetracesArg;
    u16 nMats = nMatsArg;
    u16 lutSize = lutSizeArg;
    clearPendingViChanges();
    clearPostSwapPendingFlags();
    initVideoSubsystem(width, height, top, bottom, bpp, (flags >> 2) & 1, (flags >> 3) & 1, (flags >> 4) & 1,
                       (flags >> 5) & 1, (flags >> 6) & 1, (flags >> 7) & 1, (flags >> 8) & 1, bpp >= 0x18, (u32 *)fbs,
                       minRetraces, 0);
    if (initRenderSubsystem(width, height, top, bottom, bpp, fbs, depthBuffer, (struct DisplayListBuffer *)dlPool, dlPoolSize,
                                        (Gfx **)mtxBufs, (u8 *)textureArena, textureArenaSize,
                                         outBuf, outSize, flags, minRetraces, nMats, lutSize)) {
        createMaterialPool();
        gspTask.t.yield_data_ptr = rs_malloc(0x1000, 0x80);
        gspTask.t.yield_data_size = 0xC00;
        return 1;
    }
    return 0;
}

void rs_free(void *);
void selectAndApplyViMode(void);

s32 freeRenderSubsystemResources(void) {
    destroyTextureLUTs();
    rs_free(gMaterialSlots);
    if (gMaterialParamsTable != NULL) {
        rs_free(gMaterialParamsTable);
    }
    if (gMaterialNames != NULL) {
        rs_free(gMaterialNames);
    }
    rs_free(gMaterialBuckets.heads);
    rs_free(gMaterialBuckets.stamps);
    selectAndApplyViMode();
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/main/display_list_builder", fake_func_800186D8);

INCLUDE_RODATA("asm/nonmatchings/main/display_list_builder", junk_800007E8);
