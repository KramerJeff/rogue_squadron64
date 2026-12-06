#include "common.h"

#include "main/bss_801128E0.h"
#define enqueueMeshForDeferredRelease enqueueMeshForDeferredRelease_hdr
#include "main/display_list_builder.h"
#undef enqueueMeshForDeferredRelease
#include "main/texture_loader.h"
#include "main/render_mode_profiler.h"
#include "main/debug_text.h"
#include "main/math_vec_trig.h"
#include "main/string_utils.h"

struct FogRgb {
    u8 r, g, b;
};
// The frame render state at 0x8011A870..0x8011A8BB: one object in the original. The target reaches some fields
// as offsets from another field's address (the fog colour as 8B8 - 0x45), which only happens within one symbol.
// sched, siCallbacks and nMats are also declared on their own in include/main/bss_801128E0.h (D_main_bss_8011A89A,
// 8011A8A4, 8011A8B4), and this file still uses those names; other files name 890, 898 and 899 separately too.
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
extern u32 D_main_bss_8011A8BC; // buckets cleared per frame

// Interim BSS externs
extern s32 D_main_bss_801143A0;
extern struct DisplayListBuffer  *D_main_bss_801163B0;
extern Gfx **D_main_bss_801163B8;
extern u8 D_main_bss_801163BC;
extern Gfx *D_main_bss_801163D4;
extern struct DisplayListBuffer **D_main_bss_801163FC;
extern s32 D_main_bss_80117C00;
extern struct D_main_bss_80117C08_type D_main_bss_80117C08[0x200];
extern Gfx *D_main_bss_8011A438;
extern Gfx *D_main_bss_8011A43C;
extern u8 D_main_bss_8011A440;
extern Gfx *D_main_bss_8011A448;
// The vertex buffer being filled and its fill count. One struct in the original: the asm reaches the
// buffer at -4 from a register holding &count.
struct FaceVtxLoad {
    Gfx *buf;
    u8 count;
};
extern struct FaceVtxLoad D_main_bss_8011A44C;
extern s32 D_main_bss_8011A460;
extern s32 D_main_bss_8011A4A8;
extern struct DisplayListBuffer **D_main_bss_8011A4AC;
extern struct DisplayListBuffer **D_main_bss_8011A4B8;
extern struct DisplayListBuffer **D_main_bss_8011A4BC;
extern struct DisplayListBuffer **D_main_bss_8011A4C4;
extern struct DisplayListBuffer **D_main_bss_8011A7DC;
extern u32 **D_main_bss_8011D090;
extern u8 D_main_bss_8011D094[]; // I really do not like this being an array, but code usage and BSS variable suggest that that is the case
extern struct D_main_bss_8011D498_type D_main_bss_8011D498[4];
extern s32 D_main_bss_80128C6C;

s32 registerSiCallback(void (*arg0)()) {
    s32 var_a1;

    for (var_a1 = 0; var_a1 < 4; var_a1++) {
        if (D_main_bss_8011A8A4[var_a1] != NULL) continue;
        D_main_bss_8011A8A4[var_a1] = arg0;
        return 1;
    }
    return 0;
}

void findAndZeroTableSlotMatching(void (*arg0)(void)) {
    s32 var_a1;

    for (var_a1 = 0; var_a1 < 4; var_a1++) {
        if (D_main_bss_8011A8A4[var_a1] == arg0) {
            D_main_bss_8011A8A4[var_a1] = NULL;
            break;
        }
    }
}

void clearFourWordTable(void) {
    s32 var_a1;

    for (var_a1 = 3; var_a1 >= 0; var_a1--) {
        D_main_bss_8011A8A4[var_a1] = NULL;
    }
}

void heapFreeListInsert(struct DisplayListBuffer *arg0) {
    struct DisplayListBuffer *var_v1;

    if (arg0 != NULL) {
        var_v1 = arg0;
        if (arg0->next != NULL) {
            do {
                var_v1 = var_v1->next;
            } while (var_v1->next != NULL);
        }
        var_v1->next = D_main_bss_801163B0;
        if (D_main_bss_801163B0 != NULL) {
            D_main_bss_801163B0->prev = var_v1;
        }
        D_main_bss_801163B0 = arg0;
        D_main_bss_801163B0->prev = NULL;
    }
}

extern struct DisplayListBuffer *D_main_bss_801163C8[];
extern struct DisplayListBuffer *D_main_bss_8011A7E0[];
extern struct DisplayListBuffer *D_main_bss_8011A4B0[];
extern struct DisplayListBuffer *D_main_bss_8011A458[];
extern struct DisplayListBuffer *D_main_bss_8011A4A0[];
extern struct DisplayListBuffer *D_main_bss_8011A468[];

// Points the current-frame list pointers at this frame's slots. heapWalker and three emitters end with it.
// The frame index is a struct field, so heapWalker's reads of it after the list stores are in_struct (gcc 2.7.2
// MEM_IN_STRUCT): they conflict with those in_struct array stores and are reloaded after each one, as in the
// target; the read in here does the same and, being in an inlined body, gets an address of its own.
static inline void selectFrameDLLists(void) {
    u32 i = D_main_bss_8011A870.frameIndex;

    D_main_bss_801163FC = &D_main_bss_801163C8[i];
    D_main_bss_8011A7DC = &D_main_bss_8011A7E0[i];
    D_main_bss_8011A4C4 = &D_main_bss_8011A4B0[i];
    D_main_bss_8011A4AC = &D_main_bss_8011A458[i];
    D_main_bss_8011A4BC = &D_main_bss_8011A4A0[i];
    D_main_bss_8011A4B8 = &D_main_bss_8011A468[i];
}

void heapWalker(void) {
    heapFreeListInsert(D_main_bss_801163C8[D_main_bss_8011A870.frameIndex]);
    heapFreeListInsert(D_main_bss_8011A4B0[D_main_bss_8011A870.frameIndex]);
    heapFreeListInsert(D_main_bss_8011A458[D_main_bss_8011A870.frameIndex]);
    heapFreeListInsert(D_main_bss_8011A4A0[D_main_bss_8011A870.frameIndex]);
    heapFreeListInsert(D_main_bss_8011A468[D_main_bss_8011A870.frameIndex]);
    D_main_bss_801163C8[D_main_bss_8011A870.frameIndex] = NULL;
    D_main_bss_8011A4B0[D_main_bss_8011A870.frameIndex] = NULL;
    D_main_bss_8011A458[D_main_bss_8011A870.frameIndex] = NULL;
    D_main_bss_8011A4A0[D_main_bss_8011A870.frameIndex] = NULL;
    D_main_bss_8011A468[D_main_bss_8011A870.frameIndex] = NULL;
    selectFrameDLLists();
}

s32 countDisplayListChunks(void) {
    s32 blah;
    struct DisplayListBuffer *var_v1;

    blah = 0;
    var_v1 = D_main_bss_801163B0;
    while (var_v1 != NULL) {
        var_v1 = var_v1->next;
        blah += sizeof(struct DisplayListBuffer);
    }
    return blah;
}

struct DisplayListBuffer *reclaimDisplayListChunk(void) {
    struct DisplayListBuffer *temp_a0;

    temp_a0 = D_main_bss_801163B0;
    if (D_main_bss_801163B0 == NULL) {
        temp_a0 = findAndUnlinkSmallestEntry();
        heapFreeListInsert(temp_a0);
        temp_a0 = D_main_bss_801163B0;
    }
    D_main_bss_801163B0 = D_main_bss_801163B0->next;
    if (D_main_bss_801163B0 != NULL) {
        D_main_bss_801163B0->prev = NULL;
    }
    return temp_a0;
}

Gfx *allocateDisplayListBuffer(void) {
    struct DisplayListBuffer *temp_v1;

    temp_v1 = reclaimDisplayListChunk();
    if (*D_main_bss_801163FC == NULL) {
        *D_main_bss_801163FC = temp_v1;
    } else {
        (*D_main_bss_8011A7DC)->next = temp_v1;
        temp_v1->prev = *D_main_bss_8011A7DC;
    }
    temp_v1->next = NULL;
    *D_main_bss_8011A7DC = temp_v1;
    D_main_bss_801163D4 = &temp_v1->displayList[0x1F];
    return temp_v1->displayList;
}

Gfx *allocDLBlockToFillRectList(void) {
    struct DisplayListBuffer *temp_a1;

    temp_a1 = reclaimDisplayListChunk();
    if (*D_main_bss_8011A4C4 != NULL) {
        (*D_main_bss_8011A4C4)->prev = temp_a1;
    }
    temp_a1->next = *D_main_bss_8011A4C4;
    *D_main_bss_8011A4C4 = temp_a1;
    return temp_a1->displayList;
}

Gfx *allocDLBlockToListB(void) {
    struct DisplayListBuffer *temp_a1;

    temp_a1 = reclaimDisplayListChunk();
    if (*D_main_bss_8011A4AC != NULL) {
        (*D_main_bss_8011A4AC)->prev = temp_a1;
    }
    temp_a1->next = *D_main_bss_8011A4AC;
    *D_main_bss_8011A4AC = temp_a1;
    return temp_a1->displayList;
}

Gfx *allocDLBlockToListC(void) {
    struct DisplayListBuffer *temp_a1;

    temp_a1 = reclaimDisplayListChunk();
    if (*D_main_bss_8011A4B8 != NULL) {
        (*D_main_bss_8011A4B8)->prev = temp_a1;
    }
    temp_a1->next = *D_main_bss_8011A4B8;
    *D_main_bss_8011A4B8 = temp_a1;
    return temp_a1->displayList;
}

Gfx *allocDLBlockToListD(void) {
    struct DisplayListBuffer *temp_a1;

    temp_a1 = reclaimDisplayListChunk();
    if (*D_main_bss_8011A4BC != NULL) {
        (*D_main_bss_8011A4BC)->prev = temp_a1;
    }
    temp_a1->next = *D_main_bss_8011A4BC;
    *D_main_bss_8011A4BC = temp_a1;
    return temp_a1->displayList;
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
    u32 unk2C;                      /* 0x2C */
    u8 pad30[0xC];
    struct DisplayListBuffer *a;    /* 0x3C */
    u8 pad40[4];
    struct DisplayListBuffer *b[2]; /* 0x44 */
    struct DisplayListBuffer *c[2]; /* 0x4C */
    struct DisplayListBuffer *d;    /* 0x54 */
    struct DisplayListBuffer *e;    /* 0x58 */
};

extern struct MeshReleaseEntry D_main_bss_80112B30[0x40];
extern u16 D_main_bss_80113230;

// The asm addresses fields of D_main_bss_80112B30 through their own auto symbols,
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
extern struct MeshReleaseEntryBC D_main_bss_80112B34[];
extern struct MeshReleaseEntryOne D_main_bss_80112B44[];
extern struct MeshReleaseEntryOne D_main_bss_80112B48[];

void drainMeshReleaseQueue(void) {
    s32 i;
    s32 j;

    for (i = 0; i < D_main_bss_80113230; i++) {
        heapFreeListInsert(D_main_bss_80112B30[i].a);
        for (j = 0; j < 2; j++) {
            heapFreeListInsert(D_main_bss_80112B34[i].b[j]);
            heapFreeListInsert(D_main_bss_80112B34[i].c[j]);
        }
        heapFreeListInsert(D_main_bss_80112B48[i].p);
        heapFreeListInsert(D_main_bss_80112B44[i].p);
    }
    D_main_bss_80113230 = 0;
}

s32 enqueueMeshForDeferredRelease(struct meshdef1 *arg0) {
    struct MeshReleaseEntry *e;
    u32 idx;

    if (arg0->unk0C & 0x10) {
    idx = D_main_bss_80113230;
    if (idx < 0x40) {
        D_main_bss_80113230++;
        e = &D_main_bss_80112B30[idx];
    } else {
        e = NULL;
    }
    if (e != NULL) {
        e->a = ((struct MeshdefDL *)arg0)->a;
        e->b[0] = ((struct MeshdefDL *)arg0)->b[0];
        e->b[1] = ((struct MeshdefDL *)arg0)->b[1];
        e->c[0] = ((struct MeshdefDL *)arg0)->c[0];
        e->c[1] = ((struct MeshdefDL *)arg0)->c[1];
        e->d = ((struct MeshdefDL *)arg0)->d;
        e->e = ((struct MeshdefDL *)arg0)->e;
        arg0->unk0C &= ~0x18;
        return 1;
    }
    return 0;
    }
    return 0;
}

void recordDeferredDrawRefVariant(Gfx *arg0, s32 arg1, u32 arg2) {
    if (arg1 & 0x40000000) {
        if (D_main_bss_8011D094[0] >= 0x40) {
            D_main_bss_8011D090 = allocDLBlockToListD();
            D_main_bss_8011D094[0] = 0;
        }
        D_main_bss_8011D090[D_main_bss_8011D094[0]++] = SEGMENT_OFFSET(arg0) | (arg2 << 0x18);
    }
}

// Takes the mesh as a MeshdefDL directly: a cast copy of a meshdef1 param moves it out of a0 and costs the match.
void commitMeshDrawBatchRefs(struct MeshdefDL *m) {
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
    sel = m->unk2C & 0x80000000;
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


Gfx *emitAllocatedDLCommand(Gfx *arg0, u32 arg1) {
    if (arg0 >= D_main_bss_801163D4) {
        gSPLine3D(arg0, 0, 0, 0);
        arg0 = allocateDisplayListBuffer();
    }
    recordDeferredDrawRefVariant(arg0, arg1, 0);
    D_main_bss_8011A448 = arg0++;
    D_main_bss_8011A44C.count = 0;
    D_main_bss_8011A44C.buf = allocDLBlockToFillRectList();
    return arg0;
}

// Vertex cache slots, 0x4 each: {u16 vertex; u16 stamp;}. bindFaceVerticesToCache addresses the
// stamp half through its own symbol D_main_bss_80113242, so it also has an overlay.
struct VtxCacheSlotVtx {
    u16 vtx;
    u16 stamp;
};
struct VtxCacheSlotStamp {
    u16 stamp;
    u16 pad;
};
extern u8 D_main_801132C0[];
extern struct VtxCacheSlotVtx D_main_bss_80113240[];
extern struct VtxCacheSlotStamp D_main_bss_80113242[];
extern u16 D_main_bss_801142C0;


// Same lookup as lookupCachedFaceVerts below, but this caller reaches the stamp as D_main_bss_80113240+2.
static inline u8 lookupCachedFaceVertsA(u16 *idx, u8 n, u8 *sl) {
    u8 i;
    u8 missing;

    missing = 0;
    for (i = 0; i < n; i++) {
        u16 v = idx[i];
        u8 s = D_main_801132C0[v];
        if (D_main_bss_80113240[s].stamp == D_main_bss_801142C0 && D_main_bss_80113240[s].vtx == v) {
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
    D_main_bss_8011A448->words.w0 =
        0x04000000 |
        (((D_main_bss_8011A44C.count << 10) | (((D_main_bss_8011A44C.count * 8 + 0xF) & 0xFFF0) - 1)) & 0xFFFF);
    D_main_bss_8011A448->words.w1 = (u32)D_main_bss_8011A44C.buf;
}

Gfx *emitFaceDLCommands(Gfx *gfx, u32 *out, u8 *slotOut, u8 n, u16 *idx, u32 arg5) {
    u8 slots[4];
    u8 i;
    u8 missing;

    missing = lookupCachedFaceVertsA(idx, n, slots);
    if (missing != 0) {
        if (0x20 - D_main_bss_8011A44C.count < missing) {
            closeFaceVtxLoad();
            D_main_bss_801142C0++;
            if (D_main_bss_801142C0 == 0) {
                D_main_bss_801142C0 = 1;
            }
            gfx = emitAllocatedDLCommand(gfx, arg5);
            for (i = 0; i < n; i++) {
                D_main_801132C0[idx[i]] = D_main_bss_8011A44C.count;
                D_main_bss_80113240[D_main_bss_8011A44C.count].vtx = idx[i];
                D_main_bss_80113240[D_main_bss_8011A44C.count].stamp = D_main_bss_801142C0;
                out[i] = (u32)(D_main_bss_8011A44C.buf + D_main_bss_8011A44C.count);
                slotOut[i] = D_main_bss_8011A44C.count;
                D_main_bss_8011A44C.count++;
            }
            return gfx;
        }
        for (i = 0; i < n; i++) {
            if (slots[i] == 0xFF) {
                D_main_801132C0[idx[i]] = D_main_bss_8011A44C.count;
                D_main_bss_80113240[D_main_bss_8011A44C.count].vtx = idx[i];
                D_main_bss_80113240[D_main_bss_8011A44C.count].stamp = D_main_bss_801142C0;
                out[i] = (u32)(D_main_bss_8011A44C.buf + D_main_bss_8011A44C.count);
                slotOut[i] = D_main_bss_8011A44C.count;
                D_main_bss_8011A44C.count++;
            } else {
                slotOut[i] = slots[i];
                out[i] = (u32)(D_main_bss_8011A44C.buf + slots[i]);
            }
        }
        return gfx;
    }
    for (i = 0; i < n; i++) {
        slotOut[i] = slots[i];
        out[i] = (u32)(D_main_bss_8011A44C.buf + slots[i]);
    }
    return gfx;
}

#define DL_ENSURE_ROOM()                                     \
    if (D_main_bss_8011DC58 >= D_main_bss_801163D4) {        \
        gSPLine3D(D_main_bss_8011DC58, 0, 0, 0);             \
        D_main_bss_8011DC58 = allocateDisplayListBuffer();   \
    }

// Screen rectangles to clear at the start of a frame (setActiveRenderListPtr); NULL means the whole
// D_main_bss_8011A90A..910 viewport.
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

extern void *D_main_bss_801142C4;
extern u8 D_main_bss_8011A86C; // clear colour r, g, b
extern u8 D_main_bss_8011A86D;
extern u8 D_main_bss_8011A86E;
extern s32 D_main_bss_8011A84C; // depth buffer
extern u16 D_main_bss_8011A90A;
extern u16 D_main_bss_8011A90C;
extern u16 D_main_bss_8011A90E;
extern u16 D_main_bss_8010DFD6;
extern Gfx *D_main_bss_8010E010[];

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

void emitFrameRdpInitDl(u8 clearColor, u8 clearDepth) {
    u8 r = frameStateU8(&D_main_bss_8011A86C);
    u8 g = frameStateU8(&D_main_bss_8011A86D);
    u8 b = frameStateU8(&D_main_bss_8011A86E);
    struct ClearRect full;
    struct ClearRectList fullList;
    struct ClearRectList *list;
    struct ClearRect *rect;
    u32 i;
    u16 x0;
    u16 y0;
    u16 x1;
    u16 y1;

    gDPSetRenderMode(D_main_bss_8011DC58++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetCycleType(D_main_bss_8011DC58++, G_CYC_FILL);
    if (frameStateS32(&D_main_bss_8011A84C) != 0) {
        gDPSetDepthImage(D_main_bss_8011DC58++, frameStateS32(&D_main_bss_8011A84C) - 0x80000000);
    }
    if (D_main_bss_801142C4 != NULL) {
        list = D_main_bss_801142C4;
    } else {
        full.x0 = D_main_bss_8011A90A;
        full.y0 = D_main_bss_8011A90C;
        full.x1 = D_main_bss_8011A90E;
        full.y1 = D_main_bss_8011A910;
        fullList.count = 1;
        fullList.rects = &full;
        list = &fullList;
    }
    rect = list->rects;
    for (i = 0; i < list->count; i++) {
        x0 = rect[i].x0;
        if (x0 < D_main_bss_8011A90A) {
            x0 = D_main_bss_8011A90A;
        }
        y0 = rect[i].y0;
        if (y0 < D_main_bss_8011A90C) {
            y0 = D_main_bss_8011A90C;
        }
        x1 = rect[i].x1;
        if (D_main_bss_8011A90E < x1) {
            x1 = D_main_bss_8011A90E;
        }
        y1 = rect[i].y1;
        if (D_main_bss_8011A910 < y1) {
            y1 = D_main_bss_8011A910;
        }
        if (clearDepth) {
            DL_ENSURE_ROOM();
            gDPPipeSync(D_main_bss_8011DC58++);
            DL_ENSURE_ROOM();
            gDPSetColorImage(D_main_bss_8011DC58++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_main_bss_8011A838, frameStateS32(&D_main_bss_8011A84C));
            DL_ENSURE_ROOM();
            gDPSetFillColor(D_main_bss_8011DC58++, 0xFFFCFFFC); // GPACK_ZDZ(G_MAXFIX, 0) twice
            DL_ENSURE_ROOM();
            gDPFillRectangle(D_main_bss_8011DC58++, x0, y0, x1, y1);
        }
        DL_ENSURE_ROOM();
        gDPPipeSync(D_main_bss_8011DC58++);
        D_main_bss_8010E010[D_main_bss_8010DFD6++] = D_main_bss_8011DC58;
        if (frameStateS16(&D_main_bss_8011A848) >= 0x18) {
            DL_ENSURE_ROOM();
            gDPSetColorImage(D_main_bss_8011DC58++, G_IM_FMT_RGBA, G_IM_SIZ_32b, D_main_bss_8011A838, 0);
            DL_ENSURE_ROOM();
            gDPSetFillColor(D_main_bss_8011DC58++, (r << 24) | (g << 16) | (b << 8) | 0xFF);
        } else {
            DL_ENSURE_ROOM();
            gDPSetColorImage(D_main_bss_8011DC58++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_main_bss_8011A838, 0);
            DL_ENSURE_ROOM();
            gDPSetFillColor(D_main_bss_8011DC58++, (GPACK_RGBA5551(r, g, b, 1) << 16) | GPACK_RGBA5551(r, g, b, 1));
        }
        if (clearColor) {
            DL_ENSURE_ROOM();
            gDPFillRectangle(D_main_bss_8011DC58++, x0, y0, x1, y1);
        }
    }
}

s32 setActiveRenderListPtr(void *arg0) {
    D_main_bss_801142C4 = arg0;
    return 1;
}


// gDPFillRectangle written out for the last three rectangles of emitColorFillRect. Matching trick: the word
// stores are non-struct (so the w1 operands are reloaded after the w0 store) and the list pointer is advanced
// between the two stores, as the target does.
#define FILL_RECT_W(ulx, uly, lrx, lry)                                                    \
    {                                                                                      \
        u32 *_w = (u32 *)D_main_bss_8011DC58;                                              \
        _w[0] = (G_FILLRECT << 24) | (((lrx) & 0x3FF) << 14) | (((lry) & 0x3FF) << 2);    \
        D_main_bss_8011DC58 = (Gfx *)_w + 1;                                               \
        _w[1] = (((ulx) & 0x3FF) << 14) | (((uly) & 0x3FF) << 2);                          \
    }

// Fills the screen outside the overlay window (D_main_bss_8011A870.overlayX0..Y1) with the overlay colour.
void emitColorFillRect(void) {
    u8 r = D_main_bss_8011A870.overlayR;
    u8 g = D_main_bss_8011A870.overlayG;
    u8 b = D_main_bss_8011A870.overlayB;

    DL_ENSURE_ROOM();
    gDPPipeSync(D_main_bss_8011DC58++);
    DL_ENSURE_ROOM();
    gDPSetRenderMode(D_main_bss_8011DC58++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    DL_ENSURE_ROOM();
    gDPSetCycleType(D_main_bss_8011DC58++, G_CYC_FILL);
    DL_ENSURE_ROOM();
    if (D_main_bss_8011A848 >= 0x18) {
        gDPSetFillColor(D_main_bss_8011DC58++, (r << 24) | (g << 16) | (b << 8) | 0xFF);
    } else {
        gDPSetFillColor(D_main_bss_8011DC58++, (GPACK_RGBA5551(r, g, b, 1) << 16) | GPACK_RGBA5551(r, g, b, 1));
    }
    if (D_main_bss_8011A870.overlayY0 != 0) {
        DL_ENSURE_ROOM();
        gDPFillRectangle(D_main_bss_8011DC58++, 0, 0, D_main_bss_8011A838, D_main_bss_8011A870.overlayY0);
    }
    if (D_main_bss_8011A870.overlayY1 < D_main_bss_8011A83C) {
        DL_ENSURE_ROOM();
        FILL_RECT_W(0, D_main_bss_8011A870.overlayY1, D_main_bss_8011A838, D_main_bss_8011A83C);
    }
    if (D_main_bss_8011A870.overlayX0 != 0) {
        DL_ENSURE_ROOM();
        FILL_RECT_W(0, D_main_bss_8011A870.overlayY0, D_main_bss_8011A870.overlayX0, D_main_bss_8011A870.overlayY1);
    }
    if (D_main_bss_8011A870.overlayX1 < D_main_bss_8011A838) {
        DL_ENSURE_ROOM();
        FILL_RECT_W(D_main_bss_8011A870.overlayX1, D_main_bss_8011A870.overlayY0, D_main_bss_8011A838, D_main_bss_8011A870.overlayY1);
    }
}

s32 setScreenColorOverlay(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u16 arg4, u8 arg5, u8 arg6, u8 arg7) {
    D_main_bss_8011A870.overlayOn = 1;
    D_main_bss_8011A870.overlayX0 = arg1;
    D_main_bss_8011A870.overlayY0 = arg2;
    D_main_bss_8011A870.overlayX1 = arg3;
    D_main_bss_8011A870.overlayMode = arg0;
    D_main_bss_8011A870.overlayFrames = 0;
    D_main_bss_8011A870.overlayR = arg5;
    D_main_bss_8011A870.overlayG = arg6;
    D_main_bss_8011A870.overlayB = arg7;
    D_main_bss_8011A870.overlayY1 = arg4;
    return 1;
}

s32 disableScreenColorOverlay(void) {
    D_main_bss_8011A870.overlayOn = 0;
    return 1;
}

extern u8 D_main_80037650;
extern u16 D_main_bss_8010DFD4;
extern Gfx *D_main_bss_8011A8C0[];
extern u16 D_main_bss_8011A90A;
extern u16 D_main_bss_8011A90C;
extern u16 D_main_bss_8011A90E;
extern Gfx *D_main_bss_8011DC5C;
extern u16 D_main_bss_8010DFD6;
extern u16 D_main_bss_8010D59C;

s32 frameStartReset(void) {
    s32 var_a1;
    s32 var_v0;

    D_main_bss_8011A90A = 0;
    D_main_bss_8011A90C = 0;
    D_main_bss_8011DC50 = NULL;
    D_main_bss_8011A90E = D_main_bss_8011A838 - 1;
    D_main_bss_8011A910 = D_main_bss_8011A83C - 1;
    heapWalker();
    D_main_bss_80128C6C = 0;
    D_main_bss_801143A0 = 0;
    D_main_bss_8011DC5C = D_main_bss_8011A8C0[D_main_bss_8011A870.frameIndex];
    for (var_a1 = 0; var_a1 < 4; var_a1++) {
        for (var_v0 = 0x3F; var_v0 >= 0; var_v0--) {
            D_main_bss_8011D498[var_a1].unk000[var_v0] = NULL;
        }
        for (var_v0 = 0x1F; var_v0 >= 0; var_v0--) {
            D_main_bss_8011D498[var_a1].unk100[var_v0] = NULL;
        }
    }
    D_main_bss_8011A460 = 0;
    D_main_bss_8011A4A8 = 0;
    D_main_bss_80117C00 = 0;
    D_main_bss_8010DFD4 = 0;
    D_main_bss_8010DFD6 = 0;
    D_main_bss_8010D59C = 0;
    if (D_main_bss_8011A870.overlayOn != 0) {
        if (D_main_bss_8011A870.overlayMode == 1) {
            if (D_main_bss_8011A870.overlayFrames < D_main_bss_80128E98.count) {
                D_main_80037650 = 1;
                D_main_bss_8011A870.overlayFrames++;
            } else {
                D_main_80037650 = 0;
            }
        } else {
            D_main_80037650 = 1;
        }
    }
    tickTextureMaterialExpiry();
    return 1;
}

struct UnkStructPair2C30 {
    u8 pad00[0x2C];
    s32 unk2C;
    s32 unk30;
};

s32 clearStructPair2C30(struct meshdef1 *arg0) {
    ((struct UnkStructPair2C30 *)arg0)->unk2C = 0;
    ((struct UnkStructPair2C30 *)arg0)->unk30 = 0;
    return 1;
}

void waitForPostSwapAck(void);
void clearFrameReadyFlag(void);

s32 waitForPrevFrameDone(void) {
    waitForPostSwapAck();
    D_main_bss_8011A89A.unk0 = 1;
    clearFrameReadyFlag();
    return 1;
}

// Per-frame DL ranges, one 0xC-byte entry per render pass (D_main_bss_80117C00 of them). The asm reaches each
// field through its own symbol, so each field is a separate stride-0xC view.
struct DlRangeWord {
    u16 v;
    u8 pad[10];
}; // size 0xC
extern struct DlRangeWord D_main_bss_8011A470[]; // first draw-ref index
extern struct DlRangeWord D_main_bss_8011A472[]; // end draw-ref index
extern struct DlRangeWord D_main_bss_8011A474[]; // late extra DL range start
extern struct DlRangeWord D_main_bss_8011A476[]; // late extra DL range end
extern struct DlRangeWord D_main_bss_8011A478[]; // early extra DL range start
extern struct DlRangeWord D_main_bss_8011A47A[]; // early extra DL range end
extern Gfx *D_main_bss_8011A4D0[];
extern u64 *D_main_bss_8011A4C0;
extern u8 D_main_80037658[];
// Per-field view of the draw-ref table (the asm reaches each field through its own symbol).
struct DrawRefWord12 {
    u32 v;
    u8 pad[8];
}; // size 0xC
extern struct DrawRefWord12 D_main_bss_80116400[];
extern struct DrawRefWord12 D_main_bss_80116404[];

s32 beginFrameDLChunk(void) {
    struct D_main_bss_80117C08_type *n;
    s32 k;
    s32 st;
    s32 j;
    s32 i;

    D_main_bss_8011DC58 = allocateDisplayListBuffer();
    if (D_main_bss_8011DC50 != NULL) {
        D_main_bss_8011DC50->words.w0 = 0x07000000;
        D_main_bss_8011DC50->words.w1 = (u32)(D_main_bss_8011DC58 - 1);
    } else {
        D_main_bss_8011A4C0 = (u64 *)D_main_bss_8011DC58;
        gSPDisplayList(D_main_bss_8011DC58++, D_main_80037658);
    }
    for (k = 0; k < D_main_bss_80117C00; k++) {
        st = D_main_bss_8011A470[k].v;
        DL_ENSURE_ROOM();
        gSPDisplayList(D_main_bss_8011DC58++, D_main_bss_80116400[st].v - 8);
        st++;
        for (j = D_main_bss_8011A478[k].v; j < D_main_bss_8011A47A[k].v; j++) {
            DL_ENSURE_ROOM();
            gSPDisplayList(D_main_bss_8011DC58++, (u32)D_main_bss_8011A4D0[j] - 8);
        }
        for (; st < D_main_bss_8011A472[k].v; st++) {
            if (D_main_bss_80116404[st].v != 0) {
                DL_ENSURE_ROOM();
                gSPMatrix(D_main_bss_8011DC58++, D_main_bss_80116404[st].v, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
            }
            DL_ENSURE_ROOM();
            gSPDisplayList(D_main_bss_8011DC58++, D_main_bss_80116400[st].v - 8);
        }
        for (i = 0x3F; i >= 0; i--) {
            for (n = D_main_bss_8011D498[k].unk000[i]; n != NULL; n = n->next) {
                if (n->mtx != NULL) {
                    DL_ENSURE_ROOM();
                    gSPMatrix(D_main_bss_8011DC58++, n->mtx, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
                }
                DL_ENSURE_ROOM();
                gSPDisplayList(D_main_bss_8011DC58++, (u32)n->dl - 8);
            }
        }
        for (j = D_main_bss_8011A474[k].v; j < D_main_bss_8011A476[k].v; j++) {
            DL_ENSURE_ROOM();
            gSPDisplayList(D_main_bss_8011DC58++, (u32)D_main_bss_8011A4D0[j] - 8);
        }
        for (i = 0x1F; i >= 0; i--) {
            for (n = D_main_bss_8011D498[k].unk100[i]; n != NULL; n = n->next) {
                DL_ENSURE_ROOM();
                gSPDisplayList(D_main_bss_8011DC58++, (u32)n->dl - 8);
            }
        }
    }
    DL_ENSURE_ROOM();
    D_main_bss_8011DC50 = D_main_bss_8011DC58++;
    return 1;
}

s32 initRenderStateArrays(void) {
    s32 var_a1;
    s32 var_v0;

    beginFrameDLChunk();
    D_main_bss_80128C6C = 0;
    D_main_bss_801143A0 = 0;
    for (var_a1 = 0; var_a1 < 4; var_a1++) {
        for (var_v0 = 0x3F; var_v0 >= 0; var_v0--) {
            D_main_bss_8011D498[var_a1].unk000[var_v0] = NULL;
        }
        for (var_v0 = 0x1F; var_v0 >= 0; var_v0--) {
            D_main_bss_8011D498[var_a1].unk100[var_v0] = NULL;
        }
    }
    D_main_bss_8011A460 = 0;
    D_main_bss_8011A4A8 = 0;
    D_main_bss_80117C00 = 0;
    return 1;
}

s32 drawFrameProfilerBars(void) {
    beginFrameDLChunk();
    D_main_bss_8011DC58 = D_main_bss_8011DC50;
    D_main_bss_8011DC58 = emitProfilerBarSegment(D_main_bss_8011DC58, D_main_bss_8011A914, D_main_bss_8011A910 - 0x28, 0xFF, 0xFF, 0x00);
    D_main_bss_8011DC58 = emitProfilerBarSegment(D_main_bss_8011DC58, D_main_bss_80128EE0, D_main_bss_8011A910 - 0x23, 0x00, 0x00, 0xFF);
    D_main_bss_8011DC58 = emitProfilerBarSegment(D_main_bss_8011DC58, D_main_bss_80128EDC, D_main_bss_8011A910 - 0x1E, 0xFF, 0x00, 0x00);
    D_main_bss_8011DC58 = emitProfilerBarSegment(D_main_bss_8011DC58, D_main_bss_8011A920, D_main_bss_8011A910 - 0x19, 0xFF, 0x00, 0xFF);
    D_main_bss_8011DC58 = emitProfilerBarSegment(D_main_bss_8011DC58, D_main_bss_8011DC54, D_main_bss_8011A910 - 0x14, 0xFF, 0xFF, 0xFF);
    D_main_bss_8011DC58 = emitProfilerBarSegment(D_main_bss_8011DC58, D_main_bss_8011DC4C, D_main_bss_8011A910 - 0x0F, 0x00, 0xFF, 0x00);
    D_main_bss_8011DC58 = emitProfilerBarSegment(D_main_bss_8011DC58, D_main_bss_8011A918, D_main_bss_8011A910 - 0x0A, 0x00, 0xFF, 0xFF);
    D_main_bss_8011DC58 = flushDebugTextOverlay(D_main_bss_8011DC58);
    if (D_main_bss_8011DC58 >= D_main_bss_801163D4) {
        gSPLine3D(D_main_bss_8011DC58, 0, 0, 0);
        D_main_bss_8011DC58 = allocateDisplayListBuffer();
    }
    gDPFullSync(D_main_bss_8011DC58++);
    if (D_main_bss_8011DC58 >= D_main_bss_801163D4) {
        gSPLine3D(D_main_bss_8011DC58, 0, 0, 0);
        D_main_bss_8011DC58 = allocateDisplayListBuffer();
    }
    gSPEndDisplayList(D_main_bss_8011DC58++);
    return 1;
}

extern u16 D_main_bss_8010DFD6;
extern Gfx *D_main_bss_8010E010[];
extern u16 D_main_bss_8010D59C;
extern Gfx *D_main_bss_8010DF50[];

void emitCombinerStateAndPatch(u32 arg0, u8 arg1) {
    u32 mask;
    s32 i;

    for (i = 0; i < D_main_bss_8010DFD6; i++) {
        D_main_bss_8010E010[i]->words.w1 = arg0;
    }
    mask = arg1 ? 0x2000000 : 0x3000000;
    for (i = 0; i < D_main_bss_8010D59C; i++) {
        D_main_bss_8010DF50[i]->words.w1 &= 0xFCFFFFFF;
        D_main_bss_8010DF50[i]->words.w1 |= mask;
    }
}

void computeFrameDeltaTime(void) {
    if (D_main_bss_8011A900 == -1) {
        D_main_bss_8011A904 = 0;
    } else {
        D_main_bss_8011A904 = D_main_bss_80128ED8 - D_main_bss_8011A900;
    }
    D_main_bss_8011A900 = D_main_bss_80128ED8;
}

struct FrameTimeAccum {
    f32 a;
    f32 b;
};
extern struct { u32 v; } D_main_bss_8011A8F0;
extern f32 D_main_bss_8011A8F4;
extern struct FrameTimeAccum D_main_bss_8011A8F8;
void awaitFrameSyncMesgBlock(void);
void signalFrameSyncMesgNonblock(void);
void readBufferSwapState(s32 *, s32 *, s32 *);
f32 getViModePeriod(void);

// The low word of the u64 osClockRate (big-endian: word 1).
#define OS_CLOCK_RATE_LO (((u32 *)&osClockRate)[1])
// The same conversion as a function: gcc 2.7.2 gives the symbol address in an inlined body an rtx of its own, so
// CSE does not keep osClockRate+4 in an s-register across the getViModePeriod calls, as in the target.
static inline f32 cyclesToSec(u32 c) {
    return (f32)c / (f32)OS_CLOCK_RATE_LO;
}

s32 timeSnapshotFiller(struct timeSnapshotFiller_arg0 *arg0) {
    s32 swapA;
    s32 swapB;
    u32 now;
    f32 dt;
    f32 t;
    f32 n;
    f32 *p;

    awaitFrameSyncMesgBlock();
    now = osGetTime();
    if (D_main_bss_8011A8F0.v == -1) {
        arg0->unk24 = 0.0f;
        arg0->unk04 = 0;
        arg0->unk00 = 0;
    } else {
        arg0->unk04 = D_main_bss_8011A870.frameCounter - 1;
        arg0->unk00 = D_main_bss_8011A870.frameCounter;
        arg0->unk24 = cyclesToSec(now - D_main_bss_8011A8F0.v);
    }
    readBufferSwapState((s32 *)&arg0->unk08, &swapA, &swapB);
    D_main_bss_8011A8F8.a += (arg0->unk0C = (f32)(u32)swapA / (f32)OS_CLOCK_RATE_LO);
    p = &arg0->unk10;
    D_main_bss_8011A8F8.b += (*p = (f32)(u32)swapB / (f32)OS_CLOCK_RATE_LO);
    n = D_main_bss_8011A8F4 + 1.0f;
    // A cast at the use (no alias): an in-struct store (gcc 2.7.2 MEM_IN_STRUCT), so it conflicts with and stays after
    // the b store. 8011A8F4 is probably the frame count of one struct with the two sums at 8011A8F8 (see the report).
    ((struct { f32 v; } *)&D_main_bss_8011A8F4)->v = n;
    arg0->unk14 = D_main_bss_8011A8F8.a / n;
    arg0->unk18 = D_main_bss_8011A8F8.b / D_main_bss_8011A8F4;
    arg0->unk1C = getViModePeriod() / 1000.0f;
    D_main_bss_8011A8F0.v = now;
    if (D_main_bss_8011A8C8.ackPending != 0 && D_main_bss_8011A8C8.rdpResetPending != 0) {
        if (D_main_bss_8011A900 == -1) {
            dt = 0.0f;
        } else {
            t = cyclesToSec(D_main_bss_80128ED8 - D_main_bss_8011A900);
            // A volatile read of the arbiter: minRetraces is really updated by the VI retrace thread, so a volatile
            // access is right here. The cast is local; FbArbiter itself is not volatile, since its other accesses in
            // this file are plain. It also stops gcc 2.7.2 keeping &minRetraces in an s-register across
            // getViModePeriod; the target reloads it by its own address.
            if (((volatile FbArbiter *)&D_main_bss_80128E98)->minRetraces - D_main_bss_80128E98.shownRetraces >= 2) {
                t += getViModePeriod() * 0.001f * (D_main_bss_80128E98.minRetraces - D_main_bss_80128E98.shownRetraces);
            } else {
                t += getViModePeriod() * 0.001f;
            }
            dt = t;
        }
    } else {
        dt = cyclesToSec(D_main_bss_8011A904);
    }
    arg0->unk20 = dt;
    signalFrameSyncMesgNonblock();
    return 1;
}

void awaitFrameSyncMesgBlock(void);
void signalFrameSyncMesgNonblock(void);
void bufferArbiterProducerMark(void);
void waitOnVideoQueue(void);
void bufferArbiterMarkSlotReady(void);
extern OSMesgQueue D_main_8011A7E8;

void bufferArbiterProducerScanWait(void) {
    volatile u8 *flag = &D_main_bss_8011A89A.sched.gfxSent;
    u8 *cnt;
    u32 i;

    if (*flag != 0) {
        osRecvMesg(&D_main_bss_8011A818, NULL, 1);
        *flag = 0;
        osYieldThread();
    }
    bufferArbiterMarkSlotReady();
    if (D_main_bss_8011A89A.sched.dpNotify != 0) {
        osRecvMesg(&D_main_8011A7E8, NULL, 1);
        D_main_bss_8011A89A.sched.dpNotify = 0;
        osYieldThread();
    }
    D_main_bss_8011A89A.unk0 = 0;
    bufferArbiterProducerMark();
    cnt = &D_main_bss_80128E98.count;
    do {
        waitOnVideoQueue();
        awaitFrameSyncMesgBlock();
        for (i = 0; i < *cnt; i++) {
            u8 v = D_main_bss_80128E98.state[i];
            if (v == 3) {
                break;
            }
            if (v == 4) {
                break;
            }
        }
        signalFrameSyncMesgNonblock();
    } while (i != D_main_bss_80128E98.count);
}

// Overlay of OSTask_t (PR/sptask.h is not in include/).
struct GspTaskYield {
    u32 type;               /* 0x00 */
    u32 flags;              /* 0x04 */
    u64 *ucode_boot;        /* 0x08 */
    u32 ucode_boot_size;    /* 0x0C */
    u64 *ucode;             /* 0x10 */
    u32 ucode_size;         /* 0x14 */
    u64 *ucode_data;        /* 0x18 */
    u32 ucode_data_size;    /* 0x1C */
    u64 *dram_stack;        /* 0x20 */
    u32 dram_stack_size;    /* 0x24 */
    void *output_buff;      /* 0x28 */
    u32 output_buff_size;   /* 0x2C */
    u64 *data_ptr;          /* 0x30 */
    u32 data_size;          /* 0x34 */
    void *yield_data_ptr;   /* 0x38 */
    u32 yield_data_size;    /* 0x3C */
};
extern struct GspTaskYield gspTask; // really an OSTask
extern u64 *D_main_bss_8011A4C0;
extern s32 D_main_800377C0;
extern s32 D_main_800377C4;
extern u8 rspbootTextStart[];
extern u8 rspbootTextEnd[]; // end of rspboot .text (splat labels it from name_end in symbol_files/main_overlay.txt)
extern u8 D_main_80112AE0;                    // scheduler message: type byte
extern struct GspTaskYield *D_main_bss_80112AE4; // scheduler message: task
extern u8 D_main_bss_801142C2; // the vertex-cache slot byte
s32 bufferArbiterAllocSlot(u8);
s32 getInactiveBufferIndex(void);
void yieldFromSpThread(void);
void yieldFromGfxFrame(void);
void setPostSwapPendingFlags(void);
u8 isPreNmiPending(void);
extern struct SceneMeshNode *D_main_bss_8010E090[];

// Inlined into both submitGfxFrame branches (the target repeats the whole block and its rodata).
static inline void readDpCounters(u8 pending) {
    u32 c[4];

    if (pending != 0) {
        osRecvMesg(&D_main_8011A7E8, NULL, 1);
        yieldFromGfxFrame();
    }
    osDpGetCounters(c);
    D_main_bss_8011A920 = (f32)c[1] * 0.77034;
    D_main_bss_8011DC54 = (u32)((f32)c[2] * 0.77034) - D_main_bss_8011A920;
    D_main_bss_8011DC4C = (f32)c[3] * 0.77034;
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

    D_main_bss_8011A914 = getTimeSinceLastFrame();
    flagE = &D_main_bss_8011A89A.sched.gfxSent;
    if (*flagE != 0) {
        osRecvMesg(&D_main_bss_8011A818, NULL, 1);
        yieldFromSpThread();
    }
    bufferArbiterMarkSlotReady();
    drainMeshReleaseQueue();
    for (i = 0; i < D_main_bss_8010DFD4; i++) {
        commitMeshDrawBatchRefs((struct MeshdefDL *)D_main_bss_8010E090[i]);
    }
    flag = &D_main_bss_8011A89A.sched.dpNotify;
    pending = *flag;
    if (D_main_bss_801163C8[D_main_bss_8011A870.frameIndex] != NULL) {
        slot = bufferArbiterAllocSlot(1);
        if (slot != 0) {
            emitCombinerStateAndPatch(slot, getInactiveBufferIndex());
            osWritebackDCacheAll();
            gspTask.data_ptr = D_main_bss_8011A4C0 - 1;
            gspTask.data_size = 0;
            gspTask.ucode_boot = (u64 *)rspbootTextStart;
            gspTask.ucode_boot_size = rspbootTextEnd - rspbootTextStart;
            gspTask.ucode = (u64 *)D_main_800377C0;
            gspTask.ucode_data = (u64 *)D_main_800377C4;
            msg = &D_main_80112AE0;
            D_main_bss_8011A89A.sched.gfxSent = 1;
            D_main_bss_8011A89A.sched.dpNotify = 1;
            *msg = 1;
            D_main_bss_80112AE4 = &gspTask;
            osSendMesg(&D_main_8011A420, (OSMesg)msg, 0);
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
        D_main_bss_8011A89A.sched.gfxSent = 0;
        bufferArbiterProducerMark();
    }
    while (isPreNmiPending()) {
    }
    D_main_bss_8011A870.frameCounter++;
    D_main_bss_8011A870.frameIndex ^= 1;
    s = D_main_bss_801142C2;
    D_main_bss_801142C2 = s + 1;
    D_main_bss_80113242[s].stamp = 0;
    if ((u8)(s + 1) == 0x20) {
        D_main_bss_801142C2 = 0;
    }
    recordFrameTimestamp();
    return 1;
}

// A and B bump the count through a pointer (the target keeps its address in a register for the load and the
// store); C and D use the global directly (lui/%lo at each access).
void recordDeferredDrawRefA(u32 arg0, Gfx *arg1) {
    u8 *count;

    if (arg0 & 0x40000000) {
        if (D_main_bss_801163BC >= 0x40U) {
            D_main_bss_801163B8 = allocDLBlockToListC();
            D_main_bss_801163BC = 0;
        }
        count = &D_main_bss_801163BC;
        D_main_bss_801163B8[(*count)++] = arg1;
    }
}

void recordDeferredDrawRefB(u32 arg0) {
    u8 *count;

    if (arg0 & 0x40000000) {
        if (D_main_bss_801163BC >= 0x40U) {
            D_main_bss_801163B8 = allocDLBlockToListC();
            D_main_bss_801163BC = 0;
        }
        count = &D_main_bss_801163BC;
        D_main_bss_801163B8[(*count)++] = NULL;
    }
}

void recordDeferredDrawRefC(u32 arg0, Gfx *arg1) {
    if (arg0 & 0x40000000) {
        if (D_main_bss_801163BC >= 0x40U) {
            D_main_bss_801163B8 = allocDLBlockToListC();
            D_main_bss_801163BC = 0;
        }
        D_main_bss_801163B8[D_main_bss_801163BC++] = arg1;
    }
}

void recordDeferredDrawRefD(u32 arg0) {
    if (arg0 & 0x40000000) {
        if (D_main_bss_801163BC >= 0x40U) {
            D_main_bss_801163B8 = allocDLBlockToListC();
            D_main_bss_801163BC = 0;
        }
        D_main_bss_801163B8[D_main_bss_801163BC++] = NULL;
    }
}

Gfx *reserveAndEmitDLEntry(Gfx *arg0, u32 arg1) {
    if (arg0 >= D_main_bss_801163D4) {
        gSPLine3D(arg0, 0, 0, 0);
        arg0 = allocateDisplayListBuffer();
    }
    recordDeferredDrawRefVariant(arg0, arg1, 1);
    D_main_bss_8011A438 = arg0++;
    D_main_bss_8011A440 = 0;
    D_main_bss_8011A43C = allocDLBlockToListB();
    return arg0;
}

Gfx *reserveAlignedDLSpace(Gfx *arg0, u8 *arg1, u8 arg2, u32 **arg3, u32 arg4) {
    s32 v;
    u8 *cnt;
    u32 *g;

    cnt = &D_main_bss_8011A440;

    if (*cnt + arg2 > 0x40) {
        g = (u32 *)D_main_bss_8011A438;
        g[0] = ((((D_main_bss_8011A440 * 4) + 0xF) & 0xFFF0) - 1 & 0xFFFF) | 0x02000000;
        g[1] = (u32)D_main_bss_8011A43C;
        arg0 = reserveAndEmitDLEntry(arg0, arg4);
    }
    v = *cnt * 4;
    arg1[1] = v;
    if (arg2 == 1) {
        arg1[2] = arg1[3] = arg1[0] = v;
    } else {
        arg1[2] = v + 4;
        arg1[3] = v + 8;
        if (arg2 == 3) {
            arg1[0] = arg1[1];
        } else {
            arg1[0] = v + 0xC;
        }
    }
    *arg3 = (u32 *)D_main_bss_8011A43C + D_main_bss_8011A440;
    D_main_bss_8011A440 += arg2;
    return arg0;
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
    u32 unk2C;   /* 0x2C */
};
struct MaterialParams {
    f32 misc_float;
    f32 one;
    u32 zero;
    u8 alwaysa;
    u8 pad[3];
}; // size 0x10
extern void *D_main_bss_801163B4;
extern struct MaterialParams D_main_80037640;
void transformAndEmitFaceVertices(u32 *, u16 *, u32 *, void *, u32, struct MaterialParams *, s32,
                                  struct FaceMeshCtx *);


// reserveAlignedDLSpace with the count update before the *arg3 store: inlined, this gives the target order.
static inline Gfx *reserveAlignedDLSpaceI(Gfx *arg0, u8 *arg1, u8 arg2, u32 **arg3, u32 arg4) {
    s32 v;
    u8 *cnt;
    u32 *g;

    cnt = &D_main_bss_8011A440;

    if (*cnt + arg2 > 0x40) {
        g = (u32 *)D_main_bss_8011A438;
        g[0] = ((((D_main_bss_8011A440 * 4) + 0xF) & 0xFFF0) - 1 & 0xFFFF) | 0x02000000;
        g[1] = (u32)D_main_bss_8011A43C;
        arg0 = reserveAndEmitDLEntry(arg0, arg4);
    }
    v = *cnt * 4;
    arg1[1] = v;
    if (arg2 == 1) {
        arg1[2] = arg1[3] = arg1[0] = v;
    } else {
        arg1[2] = v + 4;
        arg1[3] = v + 8;
        if (arg2 == 3) {
            arg1[0] = arg1[1];
        } else {
            arg1[0] = v + 0xC;
        }
    }
    v = D_main_bss_8011A440;
    // needed to match: an in_struct store (gcc 2.7 MEM_IN_STRUCT), so the caller's ctx->flags load stays after
    // it; 8011A438/43C/440 were probably one struct in the original, like FaceVtxLoad
    ((struct { u8 v; } *)&D_main_bss_8011A440)->v += arg2;
    *arg3 = (u32 *)D_main_bss_8011A43C + v;
    return arg0;
}

u32 heapFreeListDequeue(struct TexFace *face, struct FaceMeshCtx *ctx, u32 prev, s32 arg5) {
    u32 out[4];
    u8 slots[4];
    u32 offs;
    u32 *dst;
    Gfx *p;
    u32 flags;
    u16 *idx;
    u32 *col;
    s32 n;
    s32 cnt;
    s32 i;
    s32 m;
    u8 a;

    recordDeferredDrawRefA(ctx->unk2C, (Gfx *)face);
    p = D_main_bss_8011DC58;
    idx = (u16 *)((u8 *)face + ((face->offs >> 16) & 0xFC));
    col = (u32 *)((u8 *)face + ((face->offs >> 10) & 0xFC));
    flags = face->flags;
    if ((prev ^ flags) & 0x80) {
        if (p >= D_main_bss_801163D4) {
            gSPLine3D(p, 0, 0, 0);
            p = allocateDisplayListBuffer();
        }
        if (flags & 0x80) {
            gSPClearGeometryMode(p++, G_CULL_BACK);
        } else {
            gSPSetGeometryMode(p++, G_CULL_BACK);
        }
    }
    if ((flags & 2) && !(ctx->flags & 0x10000) && D_main_bss_8011A870.unk28 != 0) {
        if (p >= D_main_bss_801163D4) {
            gSPLine3D(p, 0, 0, 0);
            p = allocateDisplayListBuffer();
        }
        gDPSetPrimColor(p++, 0x80, 0, 0, 0, 0, ((u8 *)col)[3]);
    }
    p = emitFaceDLCommands(p, out, slots, (flags & 8) ? 4 : 3, idx, ctx->unk2C);
    p = reserveAlignedDLSpaceI(p, (u8 *)&offs, (flags & 0x30) ? ((flags & 8) ? 4 : 3) : 1, &dst, ctx->unk2C);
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
    if (p + cnt > D_main_bss_801163D4) {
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
                                     D_main_bss_801163B4 != NULL
                                         ? (struct MaterialParams *)D_main_bss_801163B4 + face->matIdx
                                         : &D_main_80037640,
                                     arg5, ctx);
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
    D_main_bss_8011DC58 = p;
    return flags;
}

void emitTexturedFaceGeometry(struct TexFace *face, u32 *out, u32 *src, struct FaceVtx *vtx,
                              struct FaceVtx *srcVtx, s32 arg5, struct FaceMeshCtx *ctx, u8 mask, u8 count) {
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
                                         D_main_bss_801163B4 != NULL
                                             ? (struct MaterialParams *)D_main_bss_801163B4 + face->matIdx
                                             : &D_main_80037640,
                                         arg5, ctx);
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

void transformVec3ByMat34(f32 (*)[3], f32 *, f32 *);
void rotateVec3ByMat3x3(f32 (*)[3], f32 *, f32 *);
f32 cosf(f32);

void transformLightByType(struct SceneLight *arg0, f32 (*arg1)[3]) {
    f32 v[3];
    f32 out[3];

    switch (arg0->type) {
        case 1:
            rotateVec3ByMat3x3(arg1, arg0->dir, arg0->viewDir);
            normalize_vector(arg0->viewDir);
            break;
        case 2:
            transformVec3ByMat34(arg1, arg0->pos, arg0->viewPos);
            if (arg0->range != 0.0f) {
                v[0] = arg0->range;
                v[2] = 0.0f;
                v[1] = 0.0f;
                rotateVec3ByMat3x3(arg1, v, out);
                arg0->viewRange = vec3Length(out);
            }
            break;
        case 3:
            transformVec3ByMat34(arg1, arg0->pos, arg0->viewPos);
            rotateVec3ByMat3x3(arg1, arg0->dir, arg0->viewDir);
            normalize_vector(arg0->viewDir);
            if (arg0->range != 0.0f) {
                v[0] = arg0->range;
                v[2] = 0.0f;
                v[1] = 0.0f;
                rotateVec3ByMat3x3(arg1, v, out);
                arg0->viewRange = vec3Length(out);
            }
            arg0->coneCos = cosf(arg0->coneAngle * 0.017453292f / 2.0f);
            break;
    }
}

extern f32 D_main_bss_8011D088;
extern s32 D_main_8003775C[];
extern s32 D_main_8003776C[];
extern s32 D_main_bss_8011A858;
extern s32 D_main_bss_8011A85C;
extern u8 D_main_bss_8011A861;
extern u8 D_main_bss_8011A908;

// The real gbi macros matter here: their plain { } block (not do { } while (0)) gives the target's scheduling.
Gfx *appendRdpStateDl(Gfx *p, u32 flags, u8 *arg2, u8 *arg3) {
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
        gDPSetPrimDepth(p++, (u32)D_main_bss_8011D088, 0);
        clrGeom |= 1;
    } else {
        gDPSetDepthSource(p++, G_ZS_PIXEL);
        setGeom |= 1;
    }
    if (flags & 0x1C00000) {
        mode |= D_main_8003775C[(flags & 0x1C00000) >> 22];
    } else {
        mode |= D_main_bss_8011A858;
    }
    if (flags & 0xE000000) {
        mode |= D_main_8003776C[(flags & 0xE000000) >> 25];
    } else {
        mode |= D_main_bss_8011A85C;
    }
    if (!(flags & 0x10000) && D_main_bss_8011A870.unk28 != 0) {
        setGeom |= 0x10000;
        D_main_bss_8011A908 = 0x82;
    } else {
        clrGeom |= 0x10000;
        D_main_bss_8011A908 = 1;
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
                D_main_bss_8011A861 = 1;
                break;
            case 0x20000000:
                D_main_bss_8011A861 = 2;
                break;
            case 0x10000000:
                D_main_bss_8011A861 = 0;
                break;
        }
    } else {
        D_main_bss_8011A861 = D_main_bss_8011A860[0];
    }
    *arg3 = 0x7F;
    *arg2 = 0xFF;
    return p;
}

extern s32 D_main_80037760[];
extern s32 D_main_80037770[];
extern s32 D_main_bss_8011A858;
extern s32 D_main_bss_8011A85C;

s32 selectRenderPresetByIndex(u8 arg0) {
    D_main_bss_8011A858 = D_main_80037760[arg0];
    return 1;
}

s32 selectSecondaryPresetByIndex(u8 arg0) {
    D_main_bss_8011A85C = D_main_80037770[arg0];
    return 1;
}

extern u8 D_main_bss_801143A8;
// In render_mode_profiler.c, still in assembly there.
Gfx *emitMaterialRenderModeDL(Gfx *, s32, s32);
Gfx *emitMaterialRenderModeDLAlt(Gfx *, s32, s32);

// Starts a new display list chunk when the current one is full. allocateDisplayListBuffer is auto-inlined (-O3).
#define DL_ENSURE()                                            if (D_main_bss_8011DC58 >= D_main_bss_801163D4) {              gSPLine3D(D_main_bss_8011DC58, 0, 0, 0);                   D_main_bss_8011DC58 = allocateDisplayListBuffer();     }

void emitMaterialTexturedDL(u16 id, s32 arg1, s32 flags, u8 *p3, u8 *p4) {
    if ((D_main_bss_8011A444[id].material_type & 1) && !(flags & 8)) {
        DL_ENSURE();
        gDPPipeSync(D_main_bss_8011DC58++);
        D_main_bss_8011DC58 = findOrCreateMaterial(D_main_bss_8011DC58, D_main_bss_8011A444[id].D_80128F08_index, flags);
        if (*p3 != D_main_bss_8011A908 || *p4 != D_main_bss_801143A8) {
            D_main_bss_8011DC58 = emitMaterialRenderModeDL(D_main_bss_8011DC58, arg1, flags);
            *p3 = D_main_bss_8011A908;
            *p4 = D_main_bss_801143A8;
        }
    } else {
        DL_ENSURE();
        D_main_bss_801143A8 = 0;
        gDPPipeSync(D_main_bss_8011DC58++);
        if (*p3 != D_main_bss_8011A908 || *p4 != 0) {
            DL_ENSURE();
            gDPSetAlphaCompare(D_main_bss_8011DC58++, G_AC_NONE);
            D_main_bss_8011DC58 = emitMaterialRenderModeDL(D_main_bss_8011DC58, arg1, flags);
            *p3 = D_main_bss_8011A908;
            *p4 = D_main_bss_801143A8;
        }
        DL_ENSURE();
        gDPSetCombineMode(D_main_bss_8011DC58++, G_CC_SHADE, G_CC_SHADE);
        DL_ENSURE();
        gSPTexture(D_main_bss_8011DC58++, 0, 0, 0, 0, G_OFF);
    }
}

void emitMaterialTexturedDLAlt(u16 id, s32 arg1, s32 flags, u8 *p3) {
    flags |= 1;
    if ((D_main_bss_8011A444[id].material_type & 1) && !(flags & 8)) {
        DL_ENSURE();
        gDPPipeSync(D_main_bss_8011DC58++);
        D_main_bss_8011DC58 = findOrCreateMaterial(D_main_bss_8011DC58, D_main_bss_8011A444[id].D_80128F08_index, flags);
        if (*p3 != D_main_bss_8011A908) {
            D_main_bss_8011DC58 = emitMaterialRenderModeDLAlt(D_main_bss_8011DC58, arg1, flags);
            *p3 = D_main_bss_8011A908;
        }
    } else {
        if (!(D_main_bss_8011A908 & 0x80)) {
            D_main_bss_8011A908 = 1;
        }
        DL_ENSURE();
        gDPSetAlphaCompare(D_main_bss_8011DC58++, G_AC_NONE);
        if (*p3 != D_main_bss_8011A908) {
            DL_ENSURE();
            gDPPipeSync(D_main_bss_8011DC58++);
            D_main_bss_8011DC58 = emitMaterialRenderModeDLAlt(D_main_bss_8011DC58, arg1, flags);
            *p3 = D_main_bss_8011A908;
        }
        DL_ENSURE();
        if (!(arg1 & 0x10000) && D_main_bss_8011A870.unk28) {
            gDPSetCombine(D_main_bss_8011DC58++, 0xFFFFFF, 0xFFFE7638);
        } else {
            gDPSetCombineMode(D_main_bss_8011DC58++, G_CC_SHADE, G_CC_SHADE);
        }
        DL_ENSURE();
        gSPTexture(D_main_bss_8011DC58++, 0, 0, 0, 0, G_OFF);
    }
}

extern u8 D_main_bss_8011A454;
// The face depth buckets: one list head per depth and a frame stamp per depth (a head is stale when its stamp is
// not D_main_bss_8011A454). Both arrays are allocated by buildAndRegisterDefaultMaterial.
struct FaceBucketNode;
struct FaceBuckets {
    struct FaceBucketNode **heads; /* 0x0 */
    u8 *stamps;                    /* 0x4 */
};
extern struct FaceBuckets D_main_bss_8010E8A8;
extern s32 D_main_bss_80114380;
extern u8 D_main_bss_8010F8B0[0x400];
extern s32 D_main_bss_801143A4;

// The bucket wrap test of the per-frame bucket clearing loops. The count is read at its own constant address
// (through the inline's constant argument) and after the bucket index, as in the target; a field read written in
// the loop gets its address into a register that loop.c hoists.
static inline s32 isBucketCount(u32 n, u32 *count) {
    return n == *count;
}

void resetSceneLightsAndMaterials(void) {
    u32 *cnt = &D_main_bss_8011A870.bucketCount;
    u32 i;

    D_main_bss_8011A454 = 1;
    for (i = 0; i < *cnt; i++) {
        D_main_bss_8010E8A8.stamps[i] = 0;
    }
    D_main_bss_80114380 = 0;
    for (i = 0; i < 0x400; i++) {
        D_main_bss_8010F8B0[i] = 0;
    }
    D_main_bss_801143A4 = 0;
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
extern struct FaceBucketNode *D_main_bss_8010E8B0[0x200];

struct FaceGroup {
    struct FaceGroup *next; /* 0x00 */
    u8 pad04[4];
    struct LitFace *faces;  /* 0x08 */
    u32 count;              /* 0x0C */
};
// Face record as transformSceneLights walks it.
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
extern u32 D_main_bss_80114300[0x20];

void transformSceneLights(struct LitMesh *mesh, f32 *m, f32 (*lm)[3], u8 *opaque, u8 *depth) {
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
        D_main_bss_80114300[d] = 0;
    }
    for (l = mesh->lights; l != NULL; l = l->next) {
        transformLightByType(l, lm);
    }
    D_main_bss_8011A454++;
    if (D_main_bss_8011A454 == 0) {
        D_main_bss_8011A454 = 1;
    }
    for (k = 0; k < D_main_bss_8011A8BC; k++) {
        D_main_bss_8010E8A8.stamps[D_main_bss_80114380++] = 0;
        if (isBucketCount(D_main_bss_80114380, &D_main_bss_8011A870.bucketCount)) {
            D_main_bss_80114380 = 0;
        }
        D_main_bss_8010F8B0[D_main_bss_801143A4++] = 0;
        if (D_main_bss_801143A4 == 0x400) {
            D_main_bss_801143A4 = 0;
        }
    }
    *opaque = 0;
    *depth = 0;
    pool = (struct FaceBucketNode *)D_main_bss_801143B0;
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
                    if (D_main_bss_8010F8B0[d] == D_main_bss_8011A454) {
                        node->next = D_main_bss_8010E8B0[d];
                    } else {
                        node->next = NULL;
                        D_main_bss_8010F8B0[d] = D_main_bss_8011A454;
                    }
                    D_main_bss_8010E8B0[d] = node;
                } else {
                    *opaque = 1;
                    d = face->matIdx;
                    if ((D_main_bss_8011A444[d].material_type & 1) && (face->flags & 4)) {
                        d = (D_main_bss_8011A444[d].D_80128F08_index + 1) * 2;
                    } else {
                        d = 0;
                    }
                    if ((face->flags & 0x10) || (face->flags & 0x60) == 0x60) {
                        d |= 1;
                    }
                    node = pool++;
                    node->face = (struct SortFace *)face;
                    if (D_main_bss_8010E8A8.stamps[d] == D_main_bss_8011A454) {
                        node->next = D_main_bss_8010E8A8.heads[d];
                    } else {
                        node->next = NULL;
                        D_main_bss_8010E8A8.stamps[d] = D_main_bss_8011A454;
                    }
                    D_main_bss_8010E8A8.heads[d] = node;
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
        u8 s = D_main_801132C0[v];
        if (D_main_bss_80113242[s].stamp == D_main_bss_801142C0 && D_main_bss_80113240[s].vtx == v) {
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
        D_main_bss_801142C0++;
        if (D_main_bss_801142C0 == 0) {
            D_main_bss_801142C0 = 1;
        }
        for (i = 0; i < n; i++) {
            D_main_801132C0[idx[i]] = i;
            D_main_bss_80113240[i].vtx = idx[i];
            D_main_bss_80113242[i].stamp = D_main_bss_801142C0;
        }
        *mask = 0xF;
        return n;
    }
    *mask = 0;
    for (i = 0, bit = 1; i < n; i++) {
        if (slots[i] == 0xFF) {
            D_main_801132C0[idx[i]] = base;
            D_main_bss_80113240[base].vtx = idx[i];
            D_main_bss_80113242[base++].stamp = D_main_bss_801142C0;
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

// K&R definition with four parameters. processSceneNode passes its own ctx as arg3 (the original leaves ctx in
// a3 from its own entry, so the explicit argument costs no instruction).
s32 renderLitTexturedMeshFaces(world, inv, mesh, arg3)
    f32 (*world)[3];
    f32 (*inv)[3];
    struct SceneMeshNode *mesh;
    s32 arg3;
{
    u8 mask;
    struct DisplayListBuffer *chunk;
    struct SceneLight *l;
    u32 f2;
    u32 sel;
    u32 i;
    u16 vpos;
    struct TexFace **fp;
    struct DisplayListBuffer *vb;
    struct DisplayListBuffer *cb;
    u16 cpos;
    u16 ccnt;
    u8 vcnt;
    u8 skipA;
    u8 skipB;
    Gfx *newC;
    Gfx *newV;

    mesh->frame = D_main_bss_8011A870.renderFrame;
    for (i = 0; i < 0x20; i++) {
        D_main_bss_80114300[i] = 0;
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
                                                     (struct FaceVtx *)vb->displayList + vpos, NULL, arg3,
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
                            D_main_bss_801142C0++;
                            if (D_main_bss_801142C0 == 0) {
                                D_main_bss_801142C0 = 1;
                            }
                        }
                    }
                }
            }
            return 1;
        }
        D_main_bss_8011A4C4 = &mesh->vtx[sel];
        D_main_bss_8011A4AC = &mesh->col[sel];
        newV = allocDLBlockToFillRectList();
        newC = allocDLBlockToListB();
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
                        newC = allocDLBlockToListB();
                        cb = cb->prev;
                    }
                    if (vpos + vcnt > 0x20) {
                        vpos = 0;
                        newV = allocDLBlockToFillRectList();
                        vb = vb->prev;
                    }
                    emitTexturedFaceGeometry(fp[i], (u32 *)newC + cpos, (u32 *)cb->displayList + cpos,
                                             (struct FaceVtx *)newV + vpos, (struct FaceVtx *)vb->displayList + vpos,
                                             arg3, (struct FaceMeshCtx *)mesh, mask, vcnt);
                    cpos += ccnt;
                    vpos += vcnt;
                } else {
                    cpos = 0;
                    newC = allocDLBlockToListB();
                    cb = cb->prev;
                    vpos = 0;
                    newV = allocDLBlockToFillRectList();
                    vb = vb->prev;
                    D_main_bss_801142C0++;
                    if (D_main_bss_801142C0 == 0) {
                        D_main_bss_801142C0 = 1;
                    }
                }
            }
        }
        D_main_bss_801142C0++;
        if (D_main_bss_801142C0 == 0) {
            D_main_bss_801142C0 = 1;
        }
        D_main_bss_8011A4C4 = &D_main_bss_8011A4B0[D_main_bss_8011A870.frameIndex];
        D_main_bss_8011A4AC = &D_main_bss_8011A458[D_main_bss_8011A870.frameIndex];
    }
    return 1;
}

struct SceneRenderCtx;
extern struct DrawRefWord12 D_main_bss_80116408[];
// Per-field views of the two draw-list tables (the asm reaches each field through its own symbol).
struct DrawRefWord20 {
    u32 v;
    u8 pad[0x10];
}; // size 0x14
struct DrawRefByte20 {
    u8 v;
    u8 pad[0x13];
}; // size 0x14
extern struct DrawRefWord20 D_main_bss_80117C0C[];
extern struct DrawRefWord20 D_main_bss_80117C10[];
extern struct DrawRefWord20 D_main_bss_80117C14[];
extern struct DrawRefByte20 D_main_bss_80117C18[];

// A depth/material bucket entry as the draw loops read it (transformSceneLights fills it).
struct TexFaceNode {
    struct TexFaceNode *next; /* 0x00 */
    struct TexFace *face;     /* 0x04 */
};

// Closes the colour batch that reserveAndEmitDLEntry opened (the G_MOVEWORD-style 0x02 command at 8011A438).
static inline void closeFaceColLoad(void) {
    D_main_bss_8011A438->words.w0 = ((((D_main_bss_8011A440 * 4) + 0xF) & 0xFFF0) - 1 & 0xFFFF) | 0x02000000;
    D_main_bss_8011A438->words.w1 = ((struct { u32 v; } *)&D_main_bss_8011A43C)->v;
}

s32 submitSceneNodeRender(f32 (*world)[3], f32 (*inv)[3], struct SceneMeshNode *mesh, struct SceneRenderCtx *ctx,
                          u8 arg4) {
    u8 opaque;
    u8 depth;
    u8 r0;
    u8 r1;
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

    t = D_main_bss_8011A870.renderFrame;
    mesh->frame = t;
    t = mesh->flags;
    if (t & 8) {
        D_main_bss_801163FC = &mesh->a;
        D_main_bss_8011A7DC = &mesh->aTail;
        D_main_bss_8011A4C4 = &mesh->vtx[0];
        D_main_bss_8011A4AC = &mesh->col[0];
        D_main_bss_8011A4BC = &mesh->e;
        D_main_bss_8011A4B8 = &mesh->faces;
        mesh->a = NULL;
        mesh->vtx[0] = NULL;
        mesh->vtx[1] = NULL;
        mesh->col[0] = NULL;
        mesh->col[1] = NULL;
        mesh->faces = NULL;
        mesh->e = NULL;
        D_main_bss_8011D094[0] = 0x40;
        D_main_bss_801163BC = 0x40;
        mesh->flags2 |= 0xC0000000;
        mesh->flags |= 0x10;
    } else {
        mesh->flags2 &= ~0x40000000;
    }
    flags = mesh->flags;
    transformSceneLights((struct LitMesh *)mesh, (f32 *)world, inv, &opaque, &depth);
    if (opaque) {
        D_main_bss_8011DC58 = allocateDisplayListBuffer();
        mesh->dlA = D_main_bss_8011DC58;
        if (arg4) {
            D_main_bss_80116400[D_main_bss_80128C6C].v = (u32)D_main_bss_8011DC58;
            D_main_bss_80116404[D_main_bss_80128C6C].v = (u32)D_main_bss_8011DC5C;
            D_main_bss_80116408[D_main_bss_80128C6C++].v = (u32)mesh;
        }
        D_main_bss_8011DC58 = appendRdpStateDl(D_main_bss_8011DC58, flags, &r0, &r1);
        D_main_bss_8011DC58 = emitAllocatedDLCommand(D_main_bss_8011DC58, mesh->flags2);
        D_main_bss_8011DC58 = reserveAndEmitDLEntry(D_main_bss_8011DC58, mesh->flags2);
        last = -1;
        for (i = 0; i < D_main_bss_8011A870.bucketCount; i++) {
            if (D_main_bss_8010E8A8.stamps[i] == D_main_bss_8011A454) {
                node = (struct TexFaceNode *)D_main_bss_8010E8A8.heads[i];
                mat = node->face->matIdx;
                if (mat != last) {
                    emitMaterialTexturedDL(mat, flags, (i & ~1) ? 0 : 8, &r1, &r0);
                    last = mat;
                }
                DL_ENSURE_ROOM();
                if (i & 1) {
                    gSPSetGeometryMode(D_main_bss_8011DC58++, 0x200);
                } else {
                    gSPClearGeometryMode(D_main_bss_8011DC58++, 0x200);
                }
                prev = ~node->face->flags;
                do {
                    prev = heapFreeListDequeue(node->face, (struct FaceMeshCtx *)mesh, prev, (s32)ctx);
                    node = node->next;
                } while (node != NULL);
            }
        }
        closeFaceVtxLoad();
        D_main_bss_801142C0++;
        if (D_main_bss_801142C0 == 0) {
            D_main_bss_801142C0 = 1;
        }
        closeFaceColLoad();
        DL_ENSURE_ROOM();
        gSPEndDisplayList(D_main_bss_8011DC58++);
    } else {
        mesh->dlA = NULL;
    }
    if (depth) {
        if (opaque) {
            recordDeferredDrawRefA(mesh->flags2, (Gfx *)-1);
        }
        D_main_bss_8011DC58 = allocateDisplayListBuffer();
        mesh->dlB = D_main_bss_8011DC58;
        if (arg4) {
            z = world[3][2];
            // An empty do/while(0) (a compiled-out debug macro): its loop notes are a sched1/sched2 barrier that keeps
            // the 256.0f load after the world[3][2] load, as in the target. Without it sched2 fills the reload's
            // latency slot with the constant (score 2); putting z's use inside a loop instead doubles the constant's
            // refs and swaps f0/f2 (score 7).
            // TODO(revisit): matching trick accepted by the owner 2026-12-06 (ISSUES.md section 11).
            // Matching trick, no legitimate form found yet: tried (2026-12-06) the j line inside the clamp's
            // do/while (7, also with 256.0f * z), the z load inside it too (40), z loaded before `if (arg4)` (14),
            // the clamp as a static inline taking world[3][2] (102, two shapes) or j (60); the permuter cannot run
            // on this matched giant (no target .s, and its base score is about 52000 here).
            // 2026-12-06 investigation: the constant is the first independent insn of the block after the arg4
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
            n = D_main_bss_801143A0;
            ((struct { s32 v; } *)&D_main_bss_801143A0)->v = n + 1;
            D_main_bss_80117C08[n].next = D_main_bss_8011D498[D_main_bss_80117C00].unk000[c];
            D_main_bss_8011D498[D_main_bss_80117C00].unk000[c] = &D_main_bss_80117C08[n];
            D_main_bss_80117C0C[n].v = (u32)D_main_bss_8011DC58;
            D_main_bss_80117C10[n].v = (u32)D_main_bss_8011DC5C;
            D_main_bss_80117C14[n].v = (u32)mesh;
            D_main_bss_80117C18[n].v = opaque == 0;
        }
        D_main_bss_8011DC58 = appendRdpStateDl(D_main_bss_8011DC58, flags, &r0, &r1);
        D_main_bss_8011DC58 = emitAllocatedDLCommand(D_main_bss_8011DC58, mesh->flags2);
        D_main_bss_8011DC58 = reserveAndEmitDLEntry(D_main_bss_8011DC58, mesh->flags2);
        last = -1;
        for (j = 0x3FF; j >= 0; j--) {
            if (D_main_bss_8010F8B0[j] == D_main_bss_8011A454) {
                node = (struct TexFaceNode *)D_main_bss_8010E8B0[j];
                prev = ~node->face->flags;
                do {
                    i = node->face->matIdx;
                    if (i != last) {
                        DL_ENSURE_ROOM();
                        gDPPipeSync(D_main_bss_8011DC58++);
                        emitMaterialTexturedDLAlt(i, flags, (node->face->flags & 4) ? 0 : 8, &r1);
                        DL_ENSURE_ROOM();
                        if (j & 0x200) {
                            gSPSetGeometryMode(D_main_bss_8011DC58++, 0x200);
                        } else {
                            gSPClearGeometryMode(D_main_bss_8011DC58++, 0x200);
                        }
                        last = i;
                    }
                    prev = heapFreeListDequeue(node->face, (struct FaceMeshCtx *)mesh, prev, (s32)ctx);
                    node = node->next;
                } while (node != NULL);
            }
        }
        closeFaceVtxLoad();
        D_main_bss_801142C0++;
        if (D_main_bss_801142C0 == 0) {
            D_main_bss_801142C0 = 1;
        }
        closeFaceColLoad();
        DL_ENSURE_ROOM();
        gSPEndDisplayList(D_main_bss_8011DC58++);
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


s32 renderFlatMeshFaceGroup(f32 (*world)[3], f32 (*inv)[3], struct SceneMeshNode *node) {
    u8 rs[2];
    struct UnlitMat *m;
    u32 flags;
    Gfx *p;
    u16 last;
    u16 lut;

    node->frame = D_main_bss_8011A870.renderFrame;
    if (node->flags & 8) {
        D_main_bss_801163FC = &node->a;
        D_main_bss_8011A7DC = &node->aTail;
        D_main_bss_8011A4C4 = &node->vtx[0];
        D_main_bss_8011A4AC = &node->col[0];
        D_main_bss_8011A4BC = &node->e;
        D_main_bss_8011A4B8 = &node->faces;
        node->a = NULL;
        node->vtx[0] = NULL;
        node->vtx[1] = NULL;
        node->col[0] = NULL;
        node->col[1] = NULL;
        node->faces = NULL;
        node->e = NULL;
        D_main_bss_8011D094[0] = 0x40;
        D_main_bss_801163BC = 0x40;
        node->flags2 |= 0xC0000000;
        node->flags |= 0x10;
    } else {
        node->flags2 &= ~0x40000000;
    }
    flags = node->flags;
    p = allocateDisplayListBuffer();
    D_main_bss_8011DC58 = p;
    node->dlA = p;
    node->dlB = NULL;
    D_main_bss_80116400[D_main_bss_80128C6C].v = (u32)p;
    D_main_bss_80116404[D_main_bss_80128C6C].v = (u32)D_main_bss_8011DC5C;
    D_main_bss_80116408[D_main_bss_80128C6C++].v = (u32)node;
    D_main_bss_8011DC58 = appendRdpStateDl(p, flags, &rs[0], &rs[1]);
    DL_ENSURE();
    gSPSetGeometryMode(D_main_bss_8011DC58++, 0x2200);
    last = 0xFFFF;
    for (m = node->mats; m != NULL; m = m->next) {
        if (last != m->matIdx) {
            if (D_main_bss_8011A444[m->matIdx].material_type & 1) {
                lut = getTextureLUTFieldAt8(D_main_bss_8011A444[m->matIdx].D_80128F08_index);
            } else {
                lut = 0;
            }
            emitMaterialTexturedDL(m->matIdx, flags, 0, &rs[1], &rs[0]);
            last = m->matIdx;
        }
        if (D_main_bss_8011DC58 + 5 > D_main_bss_801163D4) {
            gSPLine3D(D_main_bss_8011DC58, 0, 0, 0);
            D_main_bss_8011DC58 = allocateDisplayListBuffer();
        }
        if (m->b10 == 2 && m->u16_ == 0 && (*(u32 *)&m->b10 & 0xFFFFFF) == 0x20202 && m->b14 == m->b10 &&
            (m->u18 | m->u1A | m->u1C | m->u1E) == 0) {
            s8 *st = m->p24;
            s32 b = (u8)m->u20;
            u8 *c = m->p28;
            u32 *g = (u32 *)D_main_bss_8011DC58;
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
            u32 *g = (u32 *)D_main_bss_8011DC58;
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
        recordDeferredDrawRefA(node->flags2, D_main_bss_8011DC58);
        D_main_bss_8011DC58 += 5;
    }
    DL_ENSURE();
    gSPEndDisplayList(D_main_bss_8011DC58++);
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
    s32 unk30;                    /* 0x30 */
    u8 pad34[0x20];
    struct DisplayListBuffer *dl; /* 0x54 */
};

s32 renderUnlitMeshFaces(s32 arg0, s32 arg1, struct UnlitMesh *mesh) {
    struct DisplayListBuffer *chunk;
    struct UnlitMat *m;
    u32 si;
    Gfx **base;
    u16 last;
    u16 lut;

    mesh->unk30 = D_main_bss_8011A870.renderFrame;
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
                        if (D_main_bss_8011A444[m->matIdx].material_type & 1) {
                            lut = getTextureLUTFieldAt8(D_main_bss_8011A444[m->matIdx].D_80128F08_index);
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


void resetVertexCacheSlot(struct SortFaceList *list, f32 *m, u8 *opaqueA, u8 *opaqueB, u8 *depthA, u8 *depthB,
                          u16 *minDepth, u16 *maxDepth) {
    f32 v[3];
    struct SortFace *f;
    struct FaceBucketNode *pool;
    struct FaceBucketNode *node;
    u32 i;
    s32 d;
    s32 b;

    D_main_bss_8011A454++;
    if (D_main_bss_8011A454 == 0) {
        D_main_bss_8011A454 = 1;
    }
    for (i = 0; i < D_main_bss_8011A8BC; i++) {
        D_main_bss_8010E8A8.stamps[D_main_bss_80114380++] = 0;
        if (isBucketCount(D_main_bss_80114380, &D_main_bss_8011A870.bucketCount)) {
            D_main_bss_80114380 = 0;
        }
        D_main_bss_8010F8B0[D_main_bss_801143A4++] = 0;
        if (D_main_bss_801143A4 == 0x400) {
            D_main_bss_801143A4 = 0;
        }
    }
    *opaqueA = 0;
    *opaqueB = 0;
    *depthA = 0;
    *depthB = 0;
    *minDepth = 0xFFFF;
    *maxDepth = 0;
    pool = (struct FaceBucketNode *)D_main_bss_801143B0;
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
            if (D_main_bss_8010F8B0[d] == D_main_bss_8011A454) {
                node->next = D_main_bss_8010E8B0[d];
            } else {
                node->next = NULL;
                D_main_bss_8010F8B0[d] = D_main_bss_8011A454;
            }
            D_main_bss_8010E8B0[d] = node;
        } else {
            if (f->flags & 3) {
                *opaqueB = 1;
            } else {
                *opaqueA = 1;
            }
            d = f->matIdx;
            if (D_main_bss_8011A444[d].material_type & 1) {
                d = (D_main_bss_8011A444[d].D_80128F08_index + 1) * 2;
            } else {
                d = 0;
            }
            node = pool++;
            node->face = f;
            if (D_main_bss_8010E8A8.stamps[d] == D_main_bss_8011A454) {
                node->next = D_main_bss_8010E8A8.heads[d];
            } else {
                node->next = NULL;
                D_main_bss_8010E8A8.stamps[d] = D_main_bss_8011A454;
            }
            D_main_bss_8010E8A8.heads[d] = node;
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
extern f32 D_main_bss_801163C0;
extern f32 D_main_bss_8011A7D4;
extern f32 D_main_bss_8011A8CC;
f32 sinf(f32);

// sqrt.s without the NaN check, not volatile, so the compiler may schedule other instructions across it (approved 2026-12-04).
static inline f32 sqrtfAsmMovable(f32 x) { f32 r; __asm__("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

// Closes the current vertex load and opens a new one when the vertex buffer is full.
static inline Gfx *flushOrientedFaceVerts(Gfx *gfx) {
    if (0x20 - D_main_bss_8011A44C.count < 1) {
        D_main_bss_8011A448->words.w0 =
            0x04000000 |
            (((D_main_bss_8011A44C.count << 10) | (((D_main_bss_8011A44C.count * 8 + 0xF) & 0xFFF0) - 1)) & 0xFFFF);
        D_main_bss_8011A448->words.w1 = (u32)D_main_bss_8011A44C.buf;
        D_main_bss_801142C0++;
        if (D_main_bss_801142C0 == 0) {
            D_main_bss_801142C0 = 1;
        }
        gfx = emitAllocatedDLCommand(gfx, 0);
    }
    return gfx;
}

// Appends one vertex to the vertex load and returns its slot.
static inline u8 appendOrientedFaceVert(struct FaceVtx *v) {
    ((struct FaceVtx *)D_main_bss_8011A44C.buf)[D_main_bss_8011A44C.count] = *v;
    return D_main_bss_8011A44C.count++;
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

    if (gfx >= D_main_bss_801163D4) {
        gSPLine3D(gfx, 0, 0, 0);
        gfx = allocateDisplayListBuffer();
    }
    if (face->flags & 0x200) {
        gDPSetPrimColor(gfx++, 0x80, 0, face->rgba[0], face->rgba[1], face->rgba[2], face->rgba[3]);
    } else {
        gDPSetPrimColor(gfx++, 0x80, 0, 0xFF, 0xFF, 0xFF, 0xFF);
    }
    if (gfx >= D_main_bss_801163D4) {
        gSPLine3D(gfx, 0, 0, 0);
        gfx = allocateDisplayListBuffer();
    }
    depthCmd = gfx++;
    depthCmd->words.w0 = 0xEE000000;
    if (pos[2] <= D_main_bss_8011A8CC) {
        z = D_main_bss_8011A8CC * 256.0f;
    } else {
        z = pos[2] * 256.0f;
    }
    depthCmd->words.w1 =
        (u32)((((D_main_bss_8011A7D4 * z + D_main_bss_801163C0) / z) * 511.0f + 511.0f) * 32.0f) << 16;
    if (D_main_bss_801163D4 < gfx + 4) {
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
extern u8 D_main_80037780[];
Gfx *buildOrientedFaceGeometry(Gfx *, struct OrientedFace *, f32 (*)[3]);

// Appends one vertex to the vertex load (closing the load and opening a new one when it is full) and returns its
// slot through *slot.
static inline Gfx *pushSpriteFaceVert(Gfx *gfx, struct FaceVtx *v, u16 *slot) {
    if (0x20 - D_main_bss_8011A44C.count < 1) {
        closeFaceVtxLoad();
        D_main_bss_801142C0++;
        if (D_main_bss_801142C0 == 0) {
            D_main_bss_801142C0 = 1;
        }
        gfx = emitAllocatedDLCommand(gfx, 0);
    }
    ((struct FaceVtx *)D_main_bss_8011A44C.buf)[D_main_bss_8011A44C.count] = *v;
    *slot = D_main_bss_8011A44C.count++;
    return gfx;
}
static inline Gfx *pushSpriteFaceVert2(Gfx *gfx, struct FaceVtx *v) {
    if (0x20 - D_main_bss_8011A44C.count < 1) {
        closeFaceVtxLoad();
        D_main_bss_801142C0++;
        if (D_main_bss_801142C0 == 0) {
            D_main_bss_801142C0 = 1;
        }
        gfx = emitAllocatedDLCommand(gfx, 0);
    }
    ((struct FaceVtx *)D_main_bss_8011A44C.buf)[D_main_bss_8011A44C.count] = *v;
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

s32 renderLitMeshFaceGroup(f32 (*world)[3], f32 (*inv)[3], struct SceneMeshNode *node) {
    u8 opaqueA;
    u8 opaqueB;
    u8 depthA;
    u8 depthB;
    u16 minDepth;
    u16 maxDepth;
    u8 r0;
    u8 r1;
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

    node->frame = D_main_bss_8011A870.renderFrame;
    if (node->flags & 8) {
        D_main_bss_801163FC = &node->a;
        D_main_bss_8011A7DC = &node->aTail;
        D_main_bss_8011A4C4 = &node->vtx[0];
        D_main_bss_8011A4AC = &node->col[0];
        D_main_bss_8011A4BC = &node->e;
        D_main_bss_8011A4B8 = &node->faces;
        node->a = NULL;
        node->vtx[0] = NULL;
        node->vtx[1] = NULL;
        node->col[0] = NULL;
        node->col[1] = NULL;
        node->faces = NULL;
        node->e = NULL;
        D_main_bss_8011D094[0] = 0x40;
        D_main_bss_801163BC = 0x40;
        node->flags2 |= 0xC0000000;
        node->flags |= 0x10;
    } else {
        node->flags2 &= ~0x40000000;
    }
    flags = node->flags;
    flags |= 0x280000;
    resetVertexCacheSlot((struct SortFaceList *)node, (f32 *)world, &opaqueA, &opaqueB, &depthA, &depthB, &minDepth,
                         &maxDepth);
    if (opaqueB || opaqueA) {
        D_main_bss_8011DC58 = allocateDisplayListBuffer();
        node->dlA = D_main_bss_8011DC58;
        D_main_bss_80116400[D_main_bss_80128C6C].v = (u32)D_main_bss_8011DC58;
        D_main_bss_80116404[D_main_bss_80128C6C].v = (u32)D_main_bss_8011DC5C;
        D_main_bss_80116408[D_main_bss_80128C6C++].v = (u32)node;
        D_main_bss_8011DC58 = appendRdpStateDl(D_main_bss_8011DC58, flags, &r0, &r1);
        DL_ENSURE_ROOM();
        gSPClearGeometryMode(D_main_bss_8011DC58++, 0x2200);
        if (opaqueA) {
            D_main_bss_8011DC58 = emitAllocatedDLCommand(D_main_bss_8011DC58, 0);
            // The fog colour address comes from the &bucketCount register of the loop test (use_related_value).
            for (i = 0; i < D_main_bss_8011A870.bucketCount; i++) {
                fog = &D_main_bss_8011A870.fog;
                if (D_main_bss_8010E8A8.stamps[i] == D_main_bss_8011A454) {
                    fn = (struct SpriteFaceNode *)D_main_bss_8010E8A8.heads[i];
                    DL_ENSURE_ROOM();
                    gDPPipeSync(D_main_bss_8011DC58++);
                    emitMaterialTexturedDL(fn->face->matIdx, flags, 4, &r1, &r0);
                    // The LUT word is built in its own do/while(0) block (macro style): its loop-depth weight lifts
                    // lut above last in global-alloc priority, so lut/tex get s5 and last s6 as in the target.
                    do {
                        lut = (i >> 1) - 1;
                        lut = (getTextureLUTFieldAt8(lut) << 21) | ((getTextureLUTFieldAtA(lut) << 5) & 0xFFE0);
                    } while (0);
                    do {
                        f = fn->face;
                        if (!(f->flags & 3)) {
                            D_main_bss_8011DC58 = pushSpriteFaceVert(D_main_bss_8011DC58, &f->vtx, &slot);
                            SPRITE_MODE();
                            if (D_main_bss_801163D4 < D_main_bss_8011DC58 + 3) {
                                gSPLine3D(D_main_bss_8011DC58, 0, 0, 0);
                                D_main_bss_8011DC58 = allocateDisplayListBuffer();
                            }
                            if (f->flags & 0x200) {
                                g = D_main_bss_8011DC58;
                                SPRITE_PACKET(g,
                                              (f->rgba[0] << 24) | (f->rgba[1] << 16) | (f->rgba[2] << 8) | f->rgba[3],
                                              fog, lut);
                            } else {
                                g = D_main_bss_8011DC58;
                                SPRITE_PACKET(g, 0xFFFFFFFF, fog, lut);
                            }
                            D_main_bss_8011DC58 += 3;
                        }
                        fn = fn->next;
                    } while (fn != NULL);
                }
            }
            closeFaceVtxLoad();
            D_main_bss_801142C0++;
            if (D_main_bss_801142C0 == 0) {
                D_main_bss_801142C0 = 1;
            }
        }
        if (opaqueB) {
            DL_ENSURE_ROOM();
            gSPMatrix(D_main_bss_8011DC58++, D_main_80037780, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
            D_main_bss_8011DC58 = emitAllocatedDLCommand(D_main_bss_8011DC58, 0);
            for (i = 0; i < D_main_bss_8011A870.bucketCount; i++) {
                if (D_main_bss_8010E8A8.stamps[i] == D_main_bss_8011A454) {
                    fn = (struct SpriteFaceNode *)D_main_bss_8010E8A8.heads[i];
                    DL_ENSURE_ROOM();
                    gDPPipeSync(D_main_bss_8011DC58++);
                    emitMaterialTexturedDL(fn->face->matIdx, flags, 0x14, &r1, &r0);
                    do {
                        if (fn->face->flags & 3) {
                            D_main_bss_8011DC58 = buildOrientedFaceGeometry(D_main_bss_8011DC58, fn->face, world);
                        }
                        fn = fn->next;
                    } while (fn != NULL);
                }
            }
            closeFaceVtxLoad();
            D_main_bss_801142C0++;
            if (D_main_bss_801142C0 == 0) {
                D_main_bss_801142C0 = 1;
            }
        }
        DL_ENSURE_ROOM();
        gSPEndDisplayList(D_main_bss_8011DC58++);
    } else {
        node->dlA = NULL;
    }
    if (depthB || depthA) {
        D_main_bss_8011DC58 = allocateDisplayListBuffer();
        node->dlB = D_main_bss_8011DC58;
        j = (s32)(world[3][2] * 256.0f / 512.0f);
        if (j >= 0) {
            bucket = 0x3F;
            if (j < 0x40) {
                bucket = j;
            }
        } else {
            bucket = 0;
        }
        n = D_main_bss_801143A0;
        D_main_bss_801143A0 = n + 1;
        D_main_bss_80117C08[n].next = D_main_bss_8011D498[D_main_bss_80117C00].unk000[bucket];
        D_main_bss_8011D498[D_main_bss_80117C00].unk000[bucket] = &D_main_bss_80117C08[n];
        D_main_bss_80117C0C[n].v = (u32)D_main_bss_8011DC58;
        D_main_bss_80117C10[n].v = (u32)D_main_bss_8011DC5C;
        D_main_bss_80117C14[n].v = (u32)node;
        D_main_bss_80117C18[n].v = !(opaqueB || opaqueA);
        flags |= 0x280000;
        D_main_bss_8011DC58 = appendRdpStateDl(D_main_bss_8011DC58, flags, &r0, &r1);
        DL_ENSURE_ROOM();
        gSPClearGeometryMode(D_main_bss_8011DC58++, 0x2200);
        if (depthA) {
            D_main_bss_8011DC58 = emitAllocatedDLCommand(D_main_bss_8011DC58, 0);
            last = -1;
            for (j = maxDepth; j >= minDepth; j--) {
                fogd = &D_main_bss_8011A870.fog;
                if (D_main_bss_8010F8B0[j] == D_main_bss_8011A454) {
                    fn = (struct SpriteFaceNode *)D_main_bss_8010E8B0[j];
                    do {
                        f = fn->face;
                        if (!(f->flags & 3)) {
                            i = f->matIdx;
                            if (i != last) {
                                DL_ENSURE_ROOM();
                                gDPPipeSync(D_main_bss_8011DC58++);
                                emitMaterialTexturedDLAlt(i, flags, 4, &r1);
                                last = i;
                            }
                            D_main_bss_8011DC58 = pushSpriteFaceVert2(D_main_bss_8011DC58, &f->vtx);
                            slot = D_main_bss_8011A44C.count;
                            D_main_bss_8011A44C.count = slot + 1;
                            lut = D_main_bss_8011A444[last].D_80128F08_index;
                            SPRITE_MODE();
                            if (D_main_bss_801163D4 < D_main_bss_8011DC58 + 3) {
                                gSPLine3D(D_main_bss_8011DC58, 0, 0, 0);
                                D_main_bss_8011DC58 = allocateDisplayListBuffer();
                            }
                            if (f->flags & 0x200) {
                                gd = D_main_bss_8011DC58;
                                SPRITE_PACKET(gd,
                                              (f->rgba[0] << 24) | (f->rgba[1] << 16) | (f->rgba[2] << 8) | f->rgba[3],
                                              fogd,
                                              (getTextureLUTFieldAt8(lut) << 21) |
                                                  ((getTextureLUTFieldAtA(lut) << 5) & 0xFFE0));
                            } else {
                                gd = D_main_bss_8011DC58;
                                SPRITE_PACKET(gd, 0xFFFFFFFF, fogd,
                                              (getTextureLUTFieldAt8(lut) << 21) |
                                                  ((getTextureLUTFieldAtA(lut) << 5) & 0xFFE0));
                            }
                            D_main_bss_8011DC58 += 3;
                        }
                        fn = fn->next;
                    } while (fn != NULL);
                }
            }
            closeFaceVtxLoad();
            D_main_bss_801142C0++;
            if (D_main_bss_801142C0 == 0) {
                D_main_bss_801142C0 = 1;
            }
        }
        if (depthB) {
            DL_ENSURE_ROOM();
            gSPMatrix(D_main_bss_8011DC58++, D_main_80037780, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
            D_main_bss_8011DC58 = emitAllocatedDLCommand(D_main_bss_8011DC58, 0);
            last = -1;
            for (j = maxDepth; j >= minDepth; j--) {
                if (D_main_bss_8010F8B0[j] == D_main_bss_8011A454) {
                    fn = (struct SpriteFaceNode *)D_main_bss_8010E8B0[j];
                    do {
                        f = fn->face;
                        if (f->flags & 3) {
                            i = f->matIdx;
                            if (i != last) {
                                DL_ENSURE_ROOM();
                                gDPPipeSync(D_main_bss_8011DC58++);
                                emitMaterialTexturedDLAlt(i, flags, 0x14, &r1);
                                last = i;
                            }
                            D_main_bss_8011DC58 = buildOrientedFaceGeometry(D_main_bss_8011DC58, f, world);
                        }
                        fn = fn->next;
                    } while (fn != NULL);
                }
            }
            closeFaceVtxLoad();
            D_main_bss_801142C0++;
            if (D_main_bss_801142C0 == 0) {
                D_main_bss_801142C0 = 1;
            }
        }
        DL_ENSURE_ROOM();
        gSPEndDisplayList(D_main_bss_8011DC58++);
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

extern f32 D_main_bss_80112AF0[4][3];
extern struct SceneMeshNode *D_main_bss_80112B20;
extern struct SceneLight *D_main_bss_80112B24;

void mat3x4Multiply(f32 (*)[3], f32 (*)[3], f32 (*)[3]);
void convertMat3x4ToN64Mtx(Gfx *, f32 (*)[3]);
s32 processSceneNode(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *, struct SceneRenderCtx *);

extern f32 D_main_bss_801163C0;
extern f32 D_main_bss_8011A7D4;
extern f32 D_main_bss_8011A8CC;
extern f32 D_main_bss_8011D088;
s32 submitSceneNodeRender(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *, struct SceneRenderCtx *, u8);
s32 renderLitTexturedMeshFaces(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *, s32);
s32 renderFlatMeshFaceGroup(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *);
s32 renderLitMeshFaceGroup(f32 (*)[3], f32 (*)[3], struct SceneMeshNode *);

s32 processMeshdef1ForLod(struct meshdef1 *arg0, f32 (*arg1)[3], struct SceneRenderCtx *arg2) {
    f32 local[4][3];
    f32 inv[4][3];
    struct SceneLight *light;
    f32 scale;

    if (arg0->unk0C & 0x80000) {
        if (arg0->some_float <= D_main_bss_8011A8CC) {
            scale = D_main_bss_8011A8CC * 256.0f;
        } else {
            scale = arg0->some_float * 256.0f;
        }
        D_main_bss_8011D088 = (u16)((((D_main_bss_8011A7D4 * scale + D_main_bss_801163C0) / scale) * 511.0f + 511.0f) * 32.0f);
    }
    if (arg0->unk0C & 0xC0000000) {
        return 0;
    }
    arg0->unk0C = (arg0->unk0C | 8) & ~0x10;
    if (arg1 == NULL) {
        clearVec4QuadStruct(local);
        submitSceneNodeRender(local, NULL, (struct SceneMeshNode *)arg0, NULL, 0);
    } else {
        mat3x3InverseInto(inv, arg1);
        mat3x3InverseInto(local, arg2->mtx);
        mat3x4Multiply(local, arg1, local);
        for (light = arg2->lights; light != NULL; light = *(struct SceneLight **)light) {
            transformLightByType(light, inv);
        }
        submitSceneNodeRender(local, inv, (struct SceneMeshNode *)arg0, arg2, 0);
    }
    return 1;
}

extern struct SceneMeshNode *D_main_bss_8010E090[];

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
        if (D_main_bss_8011A870.renderFrame == lod->frame) {
        draw:
            if (lod->dlA != NULL) {
                D_main_bss_80116400[D_main_bss_80128C6C].v = (u32)lod->dlA;
                D_main_bss_80116404[D_main_bss_80128C6C].v = (u32)D_main_bss_8011DC5C;
                D_main_bss_80116408[D_main_bss_80128C6C++].v = (u32)node;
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
                i = D_main_bss_801143A0;
                D_main_bss_80117C08[i].next = D_main_bss_8011D498[D_main_bss_80117C00].unk000[c];
                D_main_bss_8011D498[D_main_bss_80117C00].unk000[c] = &D_main_bss_80117C08[i];
                // Written in reverse field order: that order is what gives the target's load/store schedule.
                D_main_bss_80117C0C[i].v = (u32)lod->dlB;
                D_main_bss_80117C10[i].v = (u32)D_main_bss_8011DC5C;
                D_main_bss_80117C14[i].v = (u32)node;
                D_main_bss_801143A0 = i + 1;
                D_main_bss_80117C18[i].v = lod->dlA == NULL;
            }
            return ok;
        }
        D_main_bss_8010E090[D_main_bss_8010DFD4++] = lod;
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
            if (lod->lodDist <= D_main_bss_8011A8CC) {
                scale = D_main_bss_8011A8CC * 256.0f;
            } else {
                scale = lod->lodDist * 256.0f;
            }
            D_main_bss_8011D088 = (u16)((((D_main_bss_8011A7D4 * scale + D_main_bss_801163C0) / scale) * 511.0f + 511.0f) * 32.0f);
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
        if (D_main_bss_8011A870.renderFrame == node->frame) {
            lod = node->lod;
            goto draw;
        }
    }
    if (node->flags & 0x80000) {
        if (node->lodDist <= D_main_bss_8011A8CC) {
            scale = D_main_bss_8011A8CC * 256.0f;
        } else {
            scale = node->lodDist * 256.0f;
        }
        D_main_bss_8011D088 = (u16)((((D_main_bss_8011A7D4 * scale + D_main_bss_801163C0) / scale) * 511.0f + 511.0f) * 32.0f);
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
            mat3x3InverseInto(D_main_bss_80112AF0, node->mtx);
            mat3x4Multiply(D_main_bss_80112AF0, parentInv, inv);
        } else {
            mat3x3InverseInto(inv, node->mtx);
        }
        if (node->meshes != NULL) {
            convertMat3x4ToN64Mtx(D_main_bss_8011DC5C, world);
            for (D_main_bss_80112B24 = ctx->lights; D_main_bss_80112B24 != NULL; D_main_bss_80112B24 = *(struct SceneLight **)D_main_bss_80112B24) {
                transformLightByType(D_main_bss_80112B24, inv);
            }
            for (D_main_bss_80112B20 = node->meshes; D_main_bss_80112B20 != NULL && ok; D_main_bss_80112B20 = D_main_bss_80112B20->next) {
                ok = processSceneNode(world, inv, D_main_bss_80112B20, ctx);
            }
            D_main_bss_8011DC5C += 8;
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
void drawTextGlyphRect(s32 unused, s16 x0, s16 y0, s16 x1, s16 y1, u16 dsdx, u16 dtdy) {
    u16 s;
    u16 t;
    Gfx *p;

    if ((y1 < 0) | (x1 < 0)) {
        return;
    }
    if (y0 < (s16)(D_main_bss_8011A83C * 4) && x0 < (s16)(D_main_bss_8011A838 * 4)) {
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
        if (y1 > D_main_bss_8011A83C * 4) {
            y1 = D_main_bss_8011A83C * 4;
        }
        if (x1 > D_main_bss_8011A838 * 4) {
            x1 = D_main_bss_8011A838 * 4;
        }
        if (D_main_bss_8011DC58 + 1 >= D_main_bss_801163D4) {
            gSPLine3D(D_main_bss_8011DC58, 0, 0, 0);
            D_main_bss_8011DC58 = allocateDisplayListBuffer();
        }
        p = D_main_bss_8011DC58;
        gDPTextureRectangle(p, x0, y0, x1, y1, G_TX_RENDERTILE, s << 5, t << 5, dsdx, dtdy);
        D_main_bss_8011DC58 = p + 2;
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
// Depth-sorted DL list nodes of the 32-bucket half of D_main_bss_8011D498[k] (D_main_bss_8011D598 is its +0x100).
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
extern struct TextDepthBuckets D_main_bss_8011D598[];
extern struct TextDlRef D_main_bss_8011A5D0[];
extern struct TextDlRefDl D_main_bss_8011A5D4[];

// Through an inline so the conversion result is a separate pseudo, copied into w/h as in the target.
static inline u32 glyphPixels(u16 size, f32 scale) {
    return size * scale * 4.0f;
}

// Draws a glyph grid as texture rectangles in its own DL chunk: glyphs are bucketed by texture (the face-sort
// pool and buckets), then each bucket emits its material and rectangles. flags & 1 queues the chunk in the
// depth-sorted list (D_main_bss_8011D598) instead of the extra DL ranges (D_main_bss_8011A4D0).
void drawSubtitleText(struct SubtitleNode *node, struct CameraSetup *cam) {
    u8 r0;
    u8 r1;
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
    u32 w;
    u32 h;
    u16 baseX;
    u16 baseY;
    f32 scale;
    struct GlyphPos *pos;
    s16 x; // s16, not s32: no zero-extension of baseX/baseY for loop.c to hoist out of the glyph loops
    s16 y;

    D_main_bss_8011A454++;
    if (D_main_bss_8011A454 == 0) {
        D_main_bss_8011A454 = 1;
    }
    for (k = 0; k < D_main_bss_8011A8BC; k++) {
        D_main_bss_8010E8A8.stamps[D_main_bss_80114380++] = 0;
        if (isBucketCount(D_main_bss_80114380, &D_main_bss_8011A870.bucketCount)) {
            D_main_bss_80114380 = 0;
        }
        D_main_bss_8010F8B0[D_main_bss_801143A4++] = 0;
        if (D_main_bss_801143A4 == 0x400) {
            D_main_bss_801143A4 = 0;
        }
    }
    pool = (struct GlyphBucketNode *)D_main_bss_801143B0;
    lo = 0xFFFF;
    hi = 0;
    n = 0;
    for (row = 0; row < node->rows; row++) {
        for (col = 0; col < node->cols; n++, col++) { // n++ first: sched1 then loads cols before col++
            if (node->glyphs[n] != 0xFFFF) {
                // the ternary, not "d = 0; if (...)", gives the target's v0/v1 choice for the glyph and table base
                d = (D_main_bss_8011A444[node->glyphs[n]].material_type & 1)
                        ? D_main_bss_8011A444[node->glyphs[n]].D_80128F08_index + 1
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
                if (D_main_bss_8010E8A8.stamps[d] == D_main_bss_8011A454) {
                    b->next = (struct GlyphBucketNode *)D_main_bss_8010E8A8.heads[d];
                } else {
                    b->next = NULL;
                    D_main_bss_8010E8A8.stamps[d] = D_main_bss_8011A454;
                }
                D_main_bss_8010E8A8.heads[d] = (struct FaceBucketNode *)b;
            }
        }
    }
    start = D_main_bss_8011DC58 = allocateDisplayListBuffer();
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
        if (node->depth <= D_main_bss_8011A8CC) {
            scale = D_main_bss_8011A8CC * 256.0f;
        } else {
            scale = node->depth * 256.0f;
        }
        D_main_bss_8011D088 = (u16)((((D_main_bss_8011A7D4 * scale + D_main_bss_801163C0) / scale) * 511.0f + 511.0f) * 32.0f);
        mode |= 0x80000;
    }
    D_main_bss_8011DC58 = appendRdpStateDl(D_main_bss_8011DC58, mode, &r0, &r1);
    DL_ENSURE_ROOM();
    if (node->flags & 2) {
        gDPSetPrimColor(D_main_bss_8011DC58++, 0x80, 0, node->r, node->g, node->b, node->a);
    } else {
        gDPSetPrimColor(D_main_bss_8011DC58++, 0x80, 0, 0xFF, 0xFF, 0xFF, 0xFF);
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
        tex = D_main_bss_8011A444[node->glyphs[n]].D_80128F08_index;
        w = glyphPixels(getTextureLUTFieldAt8(tex), node->scaleX);
        h = glyphPixels(getTextureLUTFieldAtA(tex), node->scaleY);
    }
    if (!(node->flags & 1)) { // a fresh read of node->flags, not the earlier flags variable (register choice)
        D_main_bss_8011A4D0[D_main_bss_8011A460++] = start;
        for (d = lo; d <= hi; d++) {
            if (D_main_bss_8010E8A8.stamps[d] == D_main_bss_8011A454) {
                b = (struct GlyphBucketNode *)D_main_bss_8010E8A8.heads[d];
                n = b->col + b->row * node->cols;
                mat = node->glyphs[n];
                DL_ENSURE_ROOM();
                gDPPipeSync(D_main_bss_8011DC58++);
                emitMaterialTexturedDL(mat, mode, 4, &r1, &r0);
                for (; b != NULL; b = b->next) {
                    if (node->flags & 0x10) {
                        n = b->col + b->row * node->cols;
                        tex = D_main_bss_8011A444[mat].D_80128F08_index;
                        w = glyphPixels(getTextureLUTFieldAt8(tex), node->scaleX);
                        h = glyphPixels(getTextureLUTFieldAtA(tex), node->scaleY);
                        x = baseX + (s32)(pos[n].x * node->scaleX * 4.0f);
                        y = baseY + (s32)(pos[n].y * node->scaleY * 4.0f);
                    } else {
                        x = baseX + w * b->col;
                        y = baseY + h * b->row;
                    }
                    drawTextGlyphRect((s32)D_main_bss_8011DC58, x, y, x + w, y + h, dsdx, dtdy);
                }
            }
        }
    } else {
        n = 0;
        if (node->flags & 0xC) {
            n = (s32)(node->depth * 256.0f / 1024.0f);
            n = (n > 0x1F) ? 0x1F : n;
        }
        k = D_main_bss_8011A4A8++;
        D_main_bss_8011A5D0[k].next = D_main_bss_8011D598[D_main_bss_80117C00].heads[n];
        D_main_bss_8011D598[D_main_bss_80117C00].heads[n] = &D_main_bss_8011A5D0[k];
        D_main_bss_8011A5D4[k].dl = start;
        for (d = lo; d <= hi; d++) {
            if (D_main_bss_8010E8A8.stamps[d] == D_main_bss_8011A454) {
                b = (struct GlyphBucketNode *)D_main_bss_8010E8A8.heads[d];
                n = b->col + b->row * node->cols;
                mat = node->glyphs[n];
                DL_ENSURE_ROOM();
                gDPPipeSync(D_main_bss_8011DC58++);
                emitMaterialTexturedDLAlt(mat, mode, 4, &r1);
                for (; b != NULL; b = b->next) {
                    if (node->flags & 0x10) {
                        n = b->col + b->row * node->cols;
                        tex = D_main_bss_8011A444[mat].D_80128F08_index;
                        w = glyphPixels(getTextureLUTFieldAt8(tex), node->scaleX);
                        h = glyphPixels(getTextureLUTFieldAtA(tex), node->scaleY);
                        x = baseX + (s32)(pos[n].x * node->scaleX * 4.0f);
                        y = baseY + (s32)(pos[n].y * node->scaleY * 4.0f);
                    } else {
                        x = baseX + w * b->col;
                        y = baseY + h * b->row;
                    }
                    drawTextGlyphRect((s32)D_main_bss_8011DC58, x, y, x + w, y + h, dsdx, dtdy);
                }
            }
        }
    }
    DL_ENSURE_ROOM();
    gSPEndDisplayList(D_main_bss_8011DC58++);
}
// Integer and fraction halves of an N64 Mtx.
struct MtxHalves {
    s16 i[16];
    u16 f[16];
};

extern s32 D_main_bss_8011A844;
extern f32 D_main_bss_8011A840;
extern f32 D_main_bss_8011A4C8;
extern u8 D_main_bss_8011A864;
extern f32 D_main_bss_801142D0[4][3];
void guPerspective(Mtx *, u16 *, f32, f32, f32, f32, f32);
void guScale(Mtx *, f32, f32, f32);
void guMtxCatL(Mtx *, Mtx *, Mtx *);
void drawSubtitleText(struct SubtitleNode *, struct CameraSetup *);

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

    guPerspective((Mtx *)D_main_bss_8011DC5C, &perspNorm, cam->fov,
                  ((f32)cam->width / (f32)cam->height) * ((f32)(u32)D_main_bss_8011A844 / (f32)D_main_bss_8011A838) *
                      D_main_bss_8011A840,
                  cam->nearPlane * 256.0f, cam->farPlane * 256.0f, 1.0f);
    guScale(&flip, 1.0f, 1.0f, -1.0f);
    guMtxCatL(&flip, (Mtx *)D_main_bss_8011DC5C, (Mtx *)D_main_bss_8011DC5C);
    D_main_bss_8011A7D4 = (f32)((((struct MtxHalves *)D_main_bss_8011DC5C)->i[10] << 16) |
                                ((struct MtxHalves *)D_main_bss_8011DC5C)->f[10]) / 65536.0f;
    D_main_bss_801163C0 = (f32)((((struct MtxHalves *)D_main_bss_8011DC5C)->i[14] << 16) |
                                ((struct MtxHalves *)D_main_bss_8011DC5C)->f[14]) / 65536.0f;
    D_main_bss_8011A8CC = cam->nearPlane;
    D_main_bss_8011A4C8 = cam->farPlane;
    D_main_bss_8011A90A = cam->centerX - cam->width / 2;
    D_main_bss_8011A90C = cam->centerY - cam->height / 2;
    D_main_bss_8011A90E = cam->centerX + cam->width / 2 - 1;
    D_main_bss_8011A910 = cam->centerY + cam->height / 2 - 1;
    D_main_bss_8011A470[D_main_bss_80117C00].v = D_main_bss_80128C6C;
    // Viewport (vscale, vtrans) written straight into the display list after a 0x03800000 movemem header.
    vp[0] = (cam->width * 4) >> 1;
    vp[1] = (cam->height * 4) >> 1;
    vp[2] = 0x1FF;
    vp[3] = 0;
    vp[4] = cam->centerX * 4;
    vp[5] = cam->centerY * 4;
    vp[6] = 0x1FF;
    vp[7] = 0;
    D_main_bss_8011DC58 = allocateDisplayListBuffer();
    D_main_bss_80116400[D_main_bss_80128C6C].v = (u32)D_main_bss_8011DC58;
    D_main_bss_80116404[D_main_bss_80128C6C].v = 0;
    D_main_bss_80116408[D_main_bss_80128C6C++].v = 0;
    gDPPipeSync(D_main_bss_8011DC58++);
    gDPLoadSync(D_main_bss_8011DC58++);
    gDPTileSync(D_main_bss_8011DC58++);
    gSPMatrix(D_main_bss_8011DC58++, D_main_bss_8011DC5C, G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    D_main_bss_8011DC5C += 8;
    gSPPerspNormalize(D_main_bss_8011DC58++, perspNorm);
    g = D_main_bss_8011DC58;
    g[0].words.w0 = 0x03800000;
    g[0].words.w1 = 0;
    g[1].words.w0 = (vp[0] << 16) | vp[1];
    g[1].words.w1 = (vp[2] << 16) | vp[3];
    g[2].words.w0 = (vp[4] << 16) | vp[5];
    g[2].words.w1 = (vp[6] << 16) | vp[7];
    D_main_bss_8011DC58 = g + 3;

    if (frameStateF32(&D_main_bss_8011A870.fogNear) <= D_main_bss_8011A8CC) {
        scale = D_main_bss_8011A8CC * 256.0f;
    } else {
        scale = frameStateF32(&D_main_bss_8011A870.fogNear) * 256.0f;
    }
    t = (D_main_bss_8011A7D4 * scale + D_main_bss_801163C0) / scale;
    if (t < -1.0f) {
        fogNear = 0.0f;
    } else {
        fogNear = (t + 1.0f) / 2.0f;
    }
    if (D_main_bss_8011A870.fogFar <= D_main_bss_8011A8CC) {
        scale = D_main_bss_8011A8CC * 256.0f;
    } else {
        scale = D_main_bss_8011A870.fogFar * 256.0f;
    }
    t = (D_main_bss_8011A7D4 * scale + D_main_bss_801163C0) / scale;
    if (t < -1.0f) {
        fogFar = 0.0f;
    } else {
        fogFar = (t + 1.0f) / 2.0f;
    }
    if (fogFar <= fogNear) {
        fogNear = fogFar - 0.0001;
    }
    range = fogFar - fogNear;
    gMoveWd(D_main_bss_8011DC58++, 8, 0, (s32)((0.5f / range) * 65536.0f));
    gMoveWd(D_main_bss_8011DC58++, 0xA, 0, (s32)(((0.5f - fogNear) / range) * 65536.0f));
    gDPSetFogColor(D_main_bss_8011DC58++, frameStateU8(&D_main_bss_8011A870.fog.r),
                   frameStateU8(&D_main_bss_8011A870.fog.g), frameStateU8(&D_main_bss_8011A870.fog.b), 0xFF);
    if (frameStateU8(&D_main_bss_8011A864)) {
        D_main_bss_8010DF50[D_main_bss_8010D59C++] = D_main_bss_8011DC58;
    }
    gDPSetScissor(D_main_bss_8011DC58++, G_SC_NON_INTERLACE, 0, 0, frameStateU32(&D_main_bss_8011A838), D_main_bss_8011A83C);
    // The word test is unk01 and unk02 together.
    if (frameStateU8(&D_main_bss_8011A870.unk00) && (frameStateU32((u32 *)&D_main_bss_8011A870) & 0xFFFF00)) {
        emitFrameRdpInitDl(D_main_bss_8011A870.unk02, D_main_bss_8011A870.unk01);
    } else {
        gDPSetDepthImage(D_main_bss_8011DC58++, frameStateS32(&D_main_bss_8011A84C) - 0x80000000);
        D_main_bss_8010E010[D_main_bss_8010DFD6++] = D_main_bss_8011DC58;
        if (frameStateS16(&D_main_bss_8011A848) >= 0x18) {
            gDPSetColorImage(D_main_bss_8011DC58++, G_IM_FMT_RGBA, G_IM_SIZ_32b, frameStateU32(&D_main_bss_8011A838), 0);
        } else {
            gDPSetColorImage(D_main_bss_8011DC58++, G_IM_FMT_RGBA, G_IM_SIZ_16b, frameStateU32(&D_main_bss_8011A838), 0);
        }
    }
    if (D_main_80037650) {
        D_main_80037650 = 0;
        emitColorFillRect();
    }
    DL_ENSURE_ROOM();
    gDPPipeSync(D_main_bss_8011DC58++);
    DL_ENSURE_ROOM();
    if (D_main_bss_8011A864) {
        D_main_bss_8010DF50[D_main_bss_8010D59C++] = D_main_bss_8011DC58;
    }
    gDPSetScissor(D_main_bss_8011DC58++, G_SC_NON_INTERLACE,
                  (s16)D_main_bss_8011A90A < 0 ? 0 : D_main_bss_8011A90A,
                  (s16)D_main_bss_8011A90C < 0 ? 0 : D_main_bss_8011A90C,
                  frameStateU16(&D_main_bss_8011A90E) < frameStateU32(&D_main_bss_8011A838) ? frameStateU16(&D_main_bss_8011A90E) : frameStateU32(&D_main_bss_8011A838) - 1,
                  frameStateU16(&D_main_bss_8011A910) < frameStateU32(&D_main_bss_8011A83C) ? frameStateU16(&D_main_bss_8011A910) : frameStateU32(&D_main_bss_8011A83C) - 1);
    gSPEndDisplayList(D_main_bss_8011DC58++);
    if (cam->scene != NULL) {
        s32 pad[4]; // unused: the target frame has 16 bytes of locals allocated after perspNorm
        mat3x3InverseInto(D_main_bss_801142D0, cam->mtx);
        if (!traverseSceneGraphRecursive(cam->scene, cam->mtx, NULL, (struct SceneRenderCtx *)cam)) {
            return 0;
        }
    }
    D_main_bss_8011A472[D_main_bss_80117C00].v = D_main_bss_80128C6C;
    n = cam->early;
    if (n != NULL) {
        D_main_bss_8011A478[D_main_bss_80117C00].v = D_main_bss_8011A460;
        do {
            drawSubtitleText(n, cam);
            n = n->next;
        } while (n != NULL);
        D_main_bss_8011A47A[D_main_bss_80117C00].v = D_main_bss_8011A460;
    } else {
        D_main_bss_8011A478[D_main_bss_80117C00].v = 0;
        D_main_bss_8011A47A[D_main_bss_80117C00].v = 0;
    }
    n = cam->late;
    if (n != NULL) {
        D_main_bss_8011A474[D_main_bss_80117C00].v = D_main_bss_8011A460;
        do {
            drawSubtitleText(n, cam);
            n = n->next;
        } while (n != NULL);
        D_main_bss_8011A476[D_main_bss_80117C00].v = D_main_bss_8011A460;
    } else {
        D_main_bss_8011A474[D_main_bss_80117C00].v = 0;
        D_main_bss_8011A476[D_main_bss_80117C00].v = 0;
    }
    D_main_bss_80117C00++;
    if (++D_main_bss_8011A870.renderFrame == 0) {
        D_main_bss_8011A870.renderFrame = 1;
    }
    return 1;
}

extern u8 D_main_bss_8011A86C;
extern u8 D_main_bss_8011A86D;
extern u8 D_main_bss_8011A86E;

s32 setFrameLevelStateBytes(s32 arg0, s32 arg1, s32 arg2) {
    D_main_bss_8011A86C = arg0;
    D_main_bss_8011A86D = arg1;
    D_main_bss_8011A86E = arg2;
    return 1;
}

s32 setRenderStateFlagByteOne(s32 arg0) {
    D_main_bss_8011A870.unk00 = arg0;
    return 1;
}

s32 setRenderStateFlagByteTwo(s32 arg0) {
    D_main_bss_8011A870.unk01 = arg0;
    return 1;
}

s32 setRenderStateFlagByteThree(s32 arg0) {
    D_main_bss_8011A870.unk02 = arg0;
    return 1;
}

s32 setViewStateBytesAndFadeScale(s32 arg0, s32 arg1, s32 arg2, f32 arg3, f32 arg4) {
    D_main_bss_8011A870.fog.r = arg0;
    D_main_bss_8011A870.fog.g = arg1;
    D_main_bss_8011A870.fog.b = arg2;
    D_main_bss_8011A870.fogNear = arg3;
    D_main_bss_8011A870.fogFar = 32.0f / arg4 + arg3;
    return 1;
}

s32 setViewStateTripletBytes(s32 arg0, s32 arg1, s32 arg2) {
    D_main_bss_8011A870.fog.r = arg0;
    D_main_bss_8011A870.fog.g = arg1;
    D_main_bss_8011A870.fog.b = arg2;
    return 1;
}


s32 setMissionLevelInitByte(s8 arg0) {
    D_main_bss_8011A870.unk28 = arg0;
    return 1;
}

s32 resetMaterialPoolWrapper(void) {
    resetMaterialPool();
    return 1;
}

extern f32 D_main_bss_8011A840;

void setRenderViewScaleFloat(f32 arg0) {
    D_main_bss_8011A840 = arg0;
}

void *rs_malloc(u32, u16);
extern void *D_main_bss_801163B4;
extern void *D_main_bss_801143AC;
extern s32 D_main_bss_8011A844;
extern s32 D_main_bss_8011A84C;
extern u8 D_main_bss_8011A862;
extern u8 D_main_bss_8011A863;
extern u8 D_main_bss_8011A864;
extern u8 D_main_bss_8011A865;
extern u8 D_main_bss_8011A866;
extern u8 D_main_bss_8011A867;
extern u8 D_main_bss_8011A868;
extern Gfx *D_main_bss_8011A8C4;
extern u8 D_main_bss_801142C2;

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

u8 buildAndRegisterDefaultMaterial(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4, s32 arg5, s32 arg6,
                                   struct DisplayListBuffer *pool, u32 poolSize, Gfx **dlBufs, u8 *arg10,
                                   s32 arg11, s32 outBuf, s32 outSize, u32 flags, u8 arg15, u16 nMats,
                                   u16 lutSize) {
    struct material_entry mat;
    u32 pad[2]; // unused; the target frame has 8 more bytes
    struct DisplayListBuffer *p;
    struct DisplayListBuffer *prev;
    struct DisplayListBuffer *end;
    s32 i;
    u32 u;
    u32 *pc;
    Gfx *t9;
    u32 k71;
    u8 r89;
    u32 j;
    u8 k;
    u8 *rm;
    u8 *cur;

    D_main_bss_8011A838 = arg0;
    D_main_bss_8011A83C = arg1;
    D_main_bss_8011A844 = arg1 + arg2 + arg3;
    D_main_bss_8011A848 = arg4;
    if (!(flags & 0x200)) {
        D_main_bss_8011A84C = arg6;
    } else {
        D_main_bss_8011A84C = 0;
    }
    rm = D_main_bss_8011A860; // the target keeps &[0] and &[1] in two registers
    cur = rm + 1;
    rm[1] = (flags & 1) ? 1 : (flags & 2);
    D_main_bss_8011A862 = (flags >> 2) & 1;
    D_main_bss_8011A868 = (flags >> 5) & 1;
    D_main_bss_8011A866 = (flags >> 3) & 1;
    D_main_bss_8011A867 = (flags >> 4) & 1;
    D_main_bss_8011A863 = (flags >> 6) & 1;
    D_main_bss_8011A864 = (flags >> 7) & 1;
    D_main_bss_8011A865 = (flags >> 8) & 1;
    D_main_bss_8011A850 = arg10;
    D_main_bss_8011A854 = arg10 + arg11;
    D_main_bss_8011A8B4 = nMats;
    rm[0] = *cur = *cur;
    D_main_bss_8011A840 = 1.3333334f;
    D_main_bss_8011A444 = rs_malloc(nMats * 4, 0);
    if (!(flags & 0x1000)) {
        D_main_bss_801163B4 = rs_malloc(D_main_bss_8011A8B4 * 0x10, 0);
    } else {
        D_main_bss_801163B4 = NULL;
    }
    if (!(flags & 0x800)) {
        D_main_bss_801143AC = rs_malloc(D_main_bss_8011A8B4 * 0x10, 0);
    } else {
        D_main_bss_801143AC = NULL;
    }
    for (i = 0; i < ((struct { u16 v; } *)&D_main_bss_8011A8B4)->v; i++) {
        D_main_bss_8011A444[i].material_type = 0;
    }
    mat.material_type = 2;
    strcpy(mat.material_name, "mat_default");
    if (registerHmtTextureInTable(&mat, NULL, 1) == 0xFFFF) {
        return 0;
    }
    pc = &D_main_bss_8011A870.bucketCount;
    *pc = (D_main_bss_8011A8B4 + 1) * 2;
    D_main_bss_8011A8BC = *pc / 255 + 2;
    D_main_bss_8010E8A8.heads = rs_malloc((D_main_bss_8011A8B4 + 1) * 8, 0);
    D_main_bss_8010E8A8.stamps = rs_malloc(*pc, 0);
    setU8S(&D_main_bss_8011A870.frameIndex, 0);
    D_main_bss_8011A8C0[0] = dlBufs[0];
    t9 = dlBufs[1];
    k71 = flags >> 9;
    k71 ^= 1;
    k71 &= 1;
    D_main_bss_8011A89A.sched.dpNotify = 0;
    r89 = D_main_bss_8011A89A.sched.dpNotify;
    D_main_bss_801142C4 = NULL;
    setU8S(&D_main_bss_8011A454, 1);
    setU8S(&D_main_bss_8011A870.unk00, 1);
    setU8S(&D_main_bss_8011A870.unk02, 1);
    setU8S(&D_main_bss_8011A870.fog.r, 0xFF);
    setU8S(&D_main_bss_8011A870.fog.g, 0xFF);
    setU8S(&D_main_bss_8011A870.fog.b, 0xFF);
    setU8S(&D_main_bss_8011A870.unk01, k71);
    setS32S(&D_main_bss_8011A858, 0x40);
    D_main_bss_8011A89A.sched.dpDone = r89;
    D_main_bss_8011A89A.sched.gfxSent = 0;
    setU8S(&D_main_bss_8011A86C, 0);
    setU8S(&D_main_bss_8011A86D, 0);
    setU8S(&D_main_bss_8011A86E, 0);
    setF32S(&D_main_bss_8011A870.fogNear, 400.0f);
    setF32S(&D_main_bss_8011A870.fogFar, 720.0f);
    setU8S(&D_main_bss_8011A870.unk28, 0);
    setU8S(&D_main_bss_8011A870.overlayOn, 0);
    setS32S(&D_main_bss_8011A85C, 0);
    gspTask.output_buff = (void *)outBuf;
    gspTask.output_buff_size = outBuf + (outSize - 0x10);
    setS32S((s32 *)&D_main_bss_8011A8C4, (s32)t9);
    D_main_bss_8011A89A.sched.rspBusy = D_main_bss_8011A89A.sched.gfxSent;
    D_main_bss_8011A89A.sched.yieldState = 0;
    u = 0;
    if (frameStatePlainU32(&D_main_bss_8011A870.bucketCount) != 0) {
        do {
            D_main_bss_8010E8A8.stamps[u] = 0;
            u++;
        } while (u < frameStatePlainU32(&D_main_bss_8011A870.bucketCount));
    }
    D_main_bss_80114380 = 0;
    u = 0;
    do {
        D_main_bss_8010F8B0[u] = 0;
        u++;
    } while (u < 0x400);
    D_main_bss_801143A4 = 0;
    initTextureLUTAndAllocBuffers(lutSize, lutSize);
    end = pool + poolSize / sizeof(struct DisplayListBuffer);
    for (p = pool, prev = NULL; p < end; p = p->next) {
        p->prev = prev;
        prev = p;
        p->next = p + 1;
    }
    p[-1].next = NULL;
    D_main_bss_801163B0 = pool;
    for (k = 0; k < 2; k++) {
        D_main_bss_801163C8[k] = NULL;
        D_main_bss_8011A4B0[k] = NULL;
        D_main_bss_8011A458[k] = NULL;
        D_main_bss_8011A4A0[k] = NULL;
        D_main_bss_8011A468[k] = NULL;
    }
    D_main_bss_80113230 = 0;
    D_main_bss_8011A870.renderFrame = 1;
    rs_memset(D_main_801132C0, 0, 0x1000);
    for (i = 0x1F; i >= 0; i--) {
        D_main_bss_80113242[i].stamp = 0;
    }
    D_main_bss_801142C0 = 1;
    D_main_bss_801142C2 = 0;
    D_main_bss_8011A870.frameCounter = 0;
    D_main_bss_8011A8F0.v = -1;
    D_main_bss_8011A900 = -1;
    D_main_bss_8011A904 = 0;
    D_main_bss_8011A89A.unk0 = 0;
    return 1;
}

void clearPendingViChanges(void);
void clearPostSwapPendingFlags(void);
void initVideoSubsystem(s16, s16, u16, u16, s16, s32, s32, s32, s32, s32, s32, s32, s32, s32, u8, s32);
u8 buildAndRegisterDefaultMaterial(s16, s16, s16, s16, s16, s32, s32, struct DisplayListBuffer *, u32, Gfx **, u8 *, s32,
                                   s32, s32, u32, u8, u16, u16);
void swapBufferWithViMode(void);
void loadDebugAssets(OSId);
extern OSId D_main_bss_8010E008;

// Same body as bufferArbiterProducerScanWait but without the count pointer: inlined into
// advanceVideoFrame the original reads the arbiter count directly (no free s-register there).
static inline void bufferArbiterProducerScanWaitInline(void) {
    volatile u8 *flag = &D_main_bss_8011A89A.sched.gfxSent;
    u32 i;

    if (*flag != 0) {
        osRecvMesg(&D_main_bss_8011A818, NULL, 1);
        *flag = 0;
        osYieldThread();
    }
    bufferArbiterMarkSlotReady();
    if (D_main_bss_8011A89A.sched.dpNotify != 0) {
        osRecvMesg(&D_main_8011A7E8, NULL, 1);
        D_main_bss_8011A89A.sched.dpNotify = 0;
        osYieldThread();
    }
    D_main_bss_8011A89A.unk0 = 0;
    bufferArbiterProducerMark();
    do {
        waitOnVideoQueue();
        awaitFrameSyncMesgBlock();
        for (i = 0; i < D_main_bss_80128E98.count; i++) {
            u8 v = D_main_bss_80128E98.state[i];
            if (v == 3) {
                break;
            }
            if (v == 4) {
                break;
            }
        }
        signalFrameSyncMesgNonblock();
    } while (i != D_main_bss_80128E98.count);
}

s32 advanceVideoFrame(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8,
                      s32 arg9, s32 arg10, s32 arg11, s32 arg12, s32 arg13, u32 arg14, u8 arg15, u16 arg16,
                      u16 arg17) {
    bufferArbiterProducerScanWaitInline();
    swapBufferWithViMode();
    waitOnVideoQueue();
    clearPendingViChanges();
    clearPostSwapPendingFlags();
    initVideoSubsystem(arg0, arg1, arg2, arg3, arg4, (arg14 >> 2) & 1, (arg14 >> 3) & 1, (arg14 >> 4) & 1,
                       (arg14 >> 5) & 1, (arg14 >> 6) & 1, (arg14 >> 7) & 1, (arg14 >> 8) & 1, arg4 >= 0x18, arg5,
                       arg15, 1);
    if (buildAndRegisterDefaultMaterial(arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9, arg10, arg11,
                                        arg12, arg13, arg14, arg15, arg16, arg17)) {
        if (buildMaterialFreeList()) {
            loadDebugAssets(D_main_bss_8010E008);
            return 1;
        }
    }
    return 0;
}

s32 initVideoBootWrapper(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8,
                         s32 arg9, s32 arg10, s32 arg11, s32 arg12, s32 arg13, u32 arg14, u8 arg15, u16 arg16,
                         u16 arg17) {
    clearPendingViChanges();
    clearPostSwapPendingFlags();
    initVideoSubsystem(arg0, arg1, arg2, arg3, arg4, (arg14 >> 2) & 1, (arg14 >> 3) & 1, (arg14 >> 4) & 1,
                       (arg14 >> 5) & 1, (arg14 >> 6) & 1, (arg14 >> 7) & 1, (arg14 >> 8) & 1, arg4 >= 0x18, arg5,
                       arg15, 0);
    if (buildAndRegisterDefaultMaterial(arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9, arg10, arg11,
                                         arg12, arg13, arg14, arg15, arg16, arg17)) {
        createMaterialPool();
        gspTask.yield_data_ptr = rs_malloc(0x1000, 0x80);
        gspTask.yield_data_size = 0xC00;
        return 1;
    }
    return 0;
}

extern void *D_main_bss_801163B4;
extern void *D_main_bss_801143AC;
void rs_free(void *);
void selectAndApplyViMode(void);

s32 freeRenderSubsystemResources(void) {
    destroyTextureLUTs();
    rs_free(D_main_bss_8011A444);
    if (D_main_bss_801163B4 != NULL) {
        rs_free(D_main_bss_801163B4);
    }
    if (D_main_bss_801143AC != NULL) {
        rs_free(D_main_bss_801143AC);
    }
    rs_free(D_main_bss_8010E8A8.heads);
    rs_free(D_main_bss_8010E8A8.stamps);
    selectAndApplyViMode();
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/main/display_list_builder", fake_func_800186D8);

INCLUDE_RODATA("asm/nonmatchings/main/display_list_builder", junk_800007E8);
