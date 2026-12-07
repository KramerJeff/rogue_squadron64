#include "common.h"

#include "PR/os.h"
#include "PR/sptask.h"

#include "main/bss_801128E0.h"
#include "main/bss_8010D200.h"
#include "game_config.h"
#include "main/boot_threads.h"
#include "main/display_list_builder.h"
#include "main/main_heap.h"
#include "main/service_workers.h"
#include "main/controller_si_polling.h"
#include "main/overlay_dma_flags.h"
#include "main/asset_dma_manifest.h"

// In entry_point.s (clears a BSS range)
void func_entry_8000040C(void *, void *);
extern u8 D_main_bss_8010FED8[];

struct PiDmaBatchRequest {
    s32 size;
    u32 devAddr;
    void *vAddr;
}; // same layout as the one in pi_dma_worker.c


// Linker symbol: its address is the size of the main BSS (0x47490).
extern u8 main_bss_BSS_SIZE[];

extern s32 submitDmaRequestBatch(struct PiDmaBatchRequest *, s32, OSMesgQueue *);
extern void installPeriodicCallback(void (*)(void), s32);
extern s32 sndInit(s32, u8, u8, u8, u16, s32);
extern void loadDebugAssets(OSId);
extern void initSiQueue(void);
extern u8 func_entry_80000400[];
extern u8 D_B0101000[];
extern u8 D_80100400[];
extern OSId D_main_bss_8010E008;
// Prototypes as the assembly uses them (the shared headers declare several of these with the wrong types).
extern void setViModeType(void);
extern s32 reinitMusyXSound(s32, u8, u8, u8, u16, s32);
extern void quitMusyXAfterAudioTask(void);
extern struct FramebufferPartition D_main_bss_8010D208;
extern OSMesgQueue D_main_8010D580;
extern OSThread D_main_8010DDA0;
extern OSMesg D_main_8010DFD0;
void preNmiResetThread(void);


// Interim BSS externs
// This stuff very messy because I don't want to keep going back to 8010D200.bss.s
// to find all this

// D_main_bss_8010D208, 0x8
extern u8 D_main_bss_8010D210;
extern u8 D_main_bss_8010D211; // set once the boot display mode has been applied
extern OSThread gIdleThread;
extern OSThread gVideoThread;
// D_main_8010D580, 0x18
extern OSMesg D_main_8010D598;
// gFieldScissorCmdCount, 0x804
// D_main_8010DDA0, 0x1B0
// gFieldScissorCmds, 0x80
// D_main_8010DFD0, 0x4
// gMeshCommitCount, 0x2
// gColorImageCmdCount, 0x2
extern OSMesgQueue D_main_8010DFD8;
// gColorImageCmds, 0x80
// gMeshCommitQueue, 0x818
// gMaterialBuckets, 0x4
// D_main_bss_8010E8AC, 0x4
// gDepthBucketHeads, 0x1000
// gDepthBucketStamps, 0x400
// D_main_bss_8010FED8, 0x08

u8 isPreNmiPending(void) {
    return D_main_bss_8010D210;
}

s32 returnZeroStub(void) {
    return 0;
}

void mainBootstrapWorker(s32 *arg0) {
    struct PiDmaBatchRequest req;
    OSMesgQueue mq;
    OSMesg msg;
    s32 size;

    osStopThread(&gVideoThread);
    D_main_bss_8010E008 = *arg0;
    loadDebugAssets(D_main_bss_8010E008);
    size = (u32)D_main_bss_8010D200 - (u32)func_entry_80000400 - 0x100000;
    if (size > 0) {
        osCreateMesgQueue(&mq, &msg, 1);
        req.size = (size + 0xF) & ~0xF;
        req.devAddr = (u32)D_B0101000;
        req.vAddr = D_80100400;
        submitDmaRequestBatch(&req, 1, &mq);
        osRecvMesg(&mq, NULL, 1);
        osInvalICache(req.vAddr, req.size);
    }
    initSiQueue();
    if (D_main_bss_8010FCB0->unk08 != 0) {
        installPeriodicCallback(D_main_bss_8010FCB0->unk08, D_main_bss_8010FCB0->unk0C);
    }
    D_main_bss_8010D211 = 0;
    if (D_main_bss_8010FCB0->soundConfig.voices != 0 &&
        sndInit(D_main_bss_8010FCB0->soundConfig.mixFrq, D_main_bss_8010FCB0->soundConfig.voices, D_main_bss_8010FCB0->soundConfig.maxMusicVoices,
                       D_main_bss_8010FCB0->soundConfig.maxSfxVoices, D_main_bss_8010FCB0->soundConfig.mixerParam, D_main_bss_8010FCB0->soundConfig.initFlags) == 0) {
        D_main_bss_8010D211 = 1;
    }
    D_main_bss_8010FCB0->unk04(arg0);
}

u8 partitionFramebufferMemory(struct FramebufferPartition *arg0, s32 *arg1, s16 width, s16 height, s16 depth, u8 zbuffer) {
    s32 aligned_color;
    s32 aligned_z;
    u32 size1;
    u32 size2;
    u32 size3;
    u32 size4;
    s32 top;
    s32 prev;
    s32 cur;
    u32 rem;
    u32 oneMiB; // a named temp for 0x100000 makes gcc give aligned_color/aligned_z the target's registers
    u32 mem;

    if (depth >= 0x18) {
        aligned_color = width * height * 4;
    } else {
        aligned_color = width * height * 2;
    }
    if (zbuffer != 0) {
        aligned_z = width * height * 2;
    } else {
        aligned_z = 0;
    }
    aligned_z = (aligned_z + 0x3F) & ~0x3F;
    aligned_color = (aligned_color + 0x3F) & ~0x3F;
    size1 = D_main_bss_8010FCB0->memoryConfig.unk00 << 6;
    size2 = (D_main_bss_8010FCB0->memoryConfig.bufferSize04 + 0xF) & ~0xF;
    size4 = (D_main_bss_8010FCB0->memoryConfig.bufferSize08 + 0xF) & ~0xF;
    size3 = (D_main_bss_8010FCB0->memoryConfig.bufferSize0C + 0xF) & ~0xF;
    if (D_main_bss_8010FCB0->memoryConfig.unk18 & 0x2000) {
        top = 0x80400000;
    } else {
        top = osMemSize | 0x80000000;
    }
    prev = top - aligned_z;
    D_main_bss_801163D8[3] = prev;
    if (((D_main_bss_8010FCB0->memoryConfig.unk18 >> 10) & 1) | (aligned_z == 0)) {
        D_main_bss_801163D8[0] = prev - aligned_color;
        rem = 0;
        cur = 0;
    } else {
        oneMiB = 0x100000;
        D_main_bss_801163D8[0] = top - (aligned_color + oneMiB);
        rem = oneMiB - aligned_z;
        cur = top - oneMiB;
    }
    D_main_bss_801163D8[1] = D_main_bss_801163D8[0] - aligned_color;
    if (D_main_bss_8010FCB0->videoMode.unk9 != 0) {
        D_main_bss_801163D8[2] = D_main_bss_801163D8[1] - aligned_color;
    } else {
        D_main_bss_801163D8[2] = 0;
    }
    if (D_main_bss_8010FCB0->memoryConfig.unk18 & 0x80) {
        mem = D_main_bss_801163D8[0];
    } else {
        mem = D_main_bss_801163D8[2];
        if (mem == 0) {
            mem = D_main_bss_801163D8[1];
        }
    }
    if (size1 < rem) {
        D_main_bss_801163D8[6] = cur;
        cur += size1;
        rem -= size1;
    } else {
        mem -= size1;
        D_main_bss_801163D8[6] = mem;
    }
    if (size1 < rem) {
        D_main_bss_801163D8[7] = cur;
        cur += size1;
        rem -= size1;
    } else {
        mem -= size1;
        D_main_bss_801163D8[7] = mem;
    }
    if (size2 < rem) {
        D_main_bss_801163D8[4] = cur;
        cur += size2;
        rem -= size2;
    } else {
        mem -= size2;
        D_main_bss_801163D8[4] = mem;
    }
    if (size3 < rem) {
        D_main_bss_801163D8[8] = cur;
        cur += size3;
        rem -= size3;
    } else {
        mem -= size3;
        D_main_bss_801163D8[8] = mem;
    }
    if (size4 < rem) {
        D_main_bss_801163D8[5] = cur;
        cur += size4;
    } else {
        mem -= size4;
        D_main_bss_801163D8[5] = mem;
    }
    if (cur != 0) {
        arg0->base = mem;
        arg0->size = cur - mem;
        return 1;
    }
    *arg1 = mem;
    return 0;
}

/* The pre-NMI thread stack: 0x800 bytes before the thread struct D_main_8010DDA0 (symbol in provisional.ld). */
extern u8 preNmiThreadStack[0x800];
#define PRE_NMI_STACK_TOP (preNmiThreadStack + sizeof(preNmiThreadStack))

// End of the main BSS (the heap end). Inside an inline gcc 2.7.2 does not CSE the symbol address, so D_main_bss_8010D200
// is loaded again here as in the target.
static inline u8 *mainBssEnd(void) {
    u8 *start = (u8 *)D_main_bss_8010D200;
    s32 size;

    // the block keeps the size load after the start address, as in the target
    do {
        size = (s32)main_bss_BSS_SIZE;
    } while (0);
    return start + size;
}

void thread3_video_handle(void *arg0) {
    s32 spill;
    u32 n;
    struct FramebufferPartition *base;
    s32 heapTop;
    // original game bug, kept to match: width, height, depth, sx and sy (s1..s5) are read unset when cfg->unk00 != 0
    u16 width, height, depth, sx, sy;
    struct game_config *cfg;

    osCreateMesgQueue(&D_main_8010D580, &D_main_8010DFD0, 1);
    osCreateThread(&D_main_8010DDA0, 0, (void (*)(void *))preNmiResetThread, NULL, PRE_NMI_STACK_TOP, 0x7F);
    osStartThread(&D_main_8010DDA0);
    cfg = getGameConfig(0);
    D_main_bss_8010FCB0 = cfg;
    if (cfg->unk00 == 0) {
        width = cfg->videoMode.width;
        height = cfg->videoMode.height;
        depth = cfg->videoMode.unk6;
        sx = cfg->memoryConfig.unk14;
        sy = cfg->memoryConfig.unk16;
    }
    if ((s16)depth == 0x18) {
        depth = 0x20;
    }
    if (partitionFramebufferMemory(D_main_bss_8010D200, &spill, width, height, depth, ((cfg->memoryConfig.unk18 >> 9) ^ 1) & 1)) {
        n = 1;
        base = D_main_bss_8010D200;
        heapTop = D_main_bss_801163D8[3];
    } else {
        n = 0;
        base = NULL;
        heapTop = spill;
    }
    initMainHeap(n, (struct HeapFixedRegion *)base, (struct heapBlockHeader *)mainBssEnd(), (struct heapBlockHeader *)heapTop);
    if (!(u8)initServiceRegistry()) {
        while (1) {}
    }
    if (!initDmaSlots(0, returnZeroStub)) {
        while (1) {}
    }
    if (!setVideoReadyFlag()) {
        while (1) {}
    }
    setViModeType();
    initVideoBootWrapper(width, height, sx, sy, depth, (s32)&D_main_bss_801163D8[0], D_main_bss_801163D8[3],
                         D_main_bss_801163D8[4], (D_main_bss_8010FCB0->memoryConfig.bufferSize04 + 0xF) & ~0xF,
                         (s32)&D_main_bss_801163D8[6], D_main_bss_801163D8[8],
                         (D_main_bss_8010FCB0->memoryConfig.bufferSize0C + 0xF) & ~0xF, D_main_bss_801163D8[5],
                         (D_main_bss_8010FCB0->memoryConfig.bufferSize08 + 0xF) & ~0xF, D_main_bss_8010FCB0->memoryConfig.unk18,
                         D_main_bss_8010FCB0->videoMode.unk8, D_main_bss_8010FCB0->memoryConfig.unk10,
                         D_main_bss_8010FCB0->memoryConfig.unk12);
    if (D_main_bss_8010FCB0->unk04 != NULL) {
        startServiceWorker(registerServiceWorker(8, 0x2000, 0xA, (void (*)(s32 *))mainBootstrapWorker));
    }
    while (1) {}
}

s32 runVideoFrameTick(struct game_config_0x10 *mode, struct game_config_0x2C *fb, struct game_config_0x1C *disp) {
    s32 spill;
    u16 width, height, depth, sx, sy;
    s32 ret;

    quitMusyXAfterAudioTask();
    depth = mode->unk6;
    width = mode->width;
    height = mode->height;
    sx = fb->unk14;
    sy = fb->unk16;
    if (mode->unk6 == 0x18) {
        depth = 0x20;
    }
    if (partitionFramebufferMemory(&D_main_bss_8010D208, &spill, width, height, depth, ((fb->unk18 >> 9) ^ 1) & 1)) {
        rebuildMainHeap(1, (struct HeapFixedRegion *)&D_main_bss_8010D208,
                               (struct heapBlockHeader *)((u8 *)D_main_bss_8010D200 + (u32)main_bss_BSS_SIZE),
                               (struct heapBlockHeader *)D_main_bss_801163D8[3]);
    } else {
        rebuildMainHeap(0, NULL, (struct heapBlockHeader *)((u8 *)D_main_bss_8010D200 + (u32)main_bss_BSS_SIZE),
                               (struct heapBlockHeader *)spill);
    }
    if (advanceVideoFrame(width, height, sx, sy, depth, (s32)&D_main_bss_801163D8[0], D_main_bss_801163D8[3],
                          D_main_bss_801163D8[4], (fb->bufferSize04 + 0xF) & ~0xF, (s32)&D_main_bss_801163D8[6],
                          D_main_bss_801163D8[8], (fb->bufferSize0C + 0xF) & ~0xF, D_main_bss_801163D8[5],
                          (fb->bufferSize08 + 0xF) & ~0xF, fb->unk18, mode->unk8, fb->unk10, fb->unk12)) {
        if (D_main_bss_8010D211 != 0 && disp->voices != 0) {
            if (reinitMusyXSound(disp->mixFrq, disp->voices, disp->maxMusicVoices, disp->maxSfxVoices, disp->mixerParam, disp->initFlags) != 0) {
                return 0;
            }
            ret = 1;
            D_main_bss_8010FCB0->videoMode = *mode;
            D_main_bss_8010FCB0->memoryConfig = *fb;
            D_main_bss_8010FCB0->soundConfig = *disp;
            return ret;
        }
        return 1;
    }
    return 0;
}

// 0x238C2: a size symbol of unknown origin (ignored in symbol_files/ignored_symbols.txt, so the target has a literal).
extern u8 D_238C2[];

// The two BSS clears are inline helpers: inside an inline gcc 2.7.2 does not CSE the start address into s0.
static inline void clearMainBss(void) {
    func_entry_8000040C(D_main_bss_8010D200, main_bss_BSS_SIZE);
}

static inline void clearBootBss(void) {
    func_entry_8000040C(D_main_bss_8010D200, D_238C2);
}

void rs_main(void) {
    clearBootBss();
    clearMainBss();
    osInitialize();
    osCreateThread(&gIdleThread, 0, (void (*)(void *))idle_thread_handle, NULL, D_main_bss_8010FED8, 10);
    osStartThread(&gIdleThread);
}

void preNmiResetThread(void) {
    osCreateMesgQueue(&D_main_8010DFD8, &D_main_8010D598, 1);
    osSetEventMesg(0xEU, &D_main_8010DFD8, NULL);
    osRecvMesg(&D_main_8010DFD8, NULL, 1);
    D_main_bss_8010D210 = 1;
    switch (osTvType) {                             /* irregular */
    case OS_TV_PAL:
        osViSetMode(&osViModeTable[OS_VI_PAL_LPN1]);
        break;
    case OS_TV_NTSC:
        osViSetMode(&osViModeTable[OS_VI_NTSC_LPN1]);
        break;
    case OS_TV_MPAL:
        osViSetMode(&osViModeTable[OS_VI_MPAL_LPN1]);
        break;
    }
    osViBlack(1U);
    noopHandler_80004FD0();
    disableRumbleAndStopMotors();
    while(1);
}

void idle_thread_handle(void) {
    osCreateViManager(0xFE);
    osViBlack(1U);
    osCreateThread(&gVideoThread, 0, thread3_video_handle, NULL, (u8 *)&gVideoThreadStack + sizeof(gVideoThreadStack), 9);
    osStartThread(&gVideoThread);
    osSetThreadPri(NULL, 0);
    while(1);
}
