#include "common.h"

#include "PR/os.h"

#include "main/bss_801128E0.h"
#include "game_config.h"
#include "main/01850.h"
#include "main/033C0.h"
#include "main/03F80.h"
#include "main/04080.h"

// In entry_point.s (clears a BSS range)
void func_entry_8000040C(void *, void *);
extern u8 D_main_bss_8010FED8[];

struct PiDmaBatchRequest {
    s32 size;
    u32 devAddr;
    void *vAddr;
}; // same layout as the one in 06170.c

struct FramebufferPartition {
    s32 base;
    s32 size;
};

// The heap region pair at the start of the main BSS (D_main_bss_8010D208 is the second one).
extern struct FramebufferPartition D_main_bss_8010D200[];
// Linker symbol: its address is the size of the main BSS (0x47490).
extern u8 main_bss_BSS_SIZE[];

extern s32 submitDmaRequestBatch(struct PiDmaBatchRequest *, s32, OSMesgQueue *);
extern void installPeriodicCallback(void (*)(void), s32);
extern s32 setDisplayMode(s32, u8, u8, u8, u16, s32);
extern void loadDebugAssets(OSId);
extern void initSiQueue(void);
extern u8 func_entry_80000400[];
extern u8 D_B0101000[];
extern u8 D_80100400[];
extern struct game_config *D_main_bss_8010FCB0;
extern OSId D_main_bss_8010E008;
// Prototypes as the assembly uses them (the shared headers declare several of these with the wrong types).
extern void initMainHeap(u32, struct FramebufferPartition *, u8 *, s32);
extern void coalesceFreeHeapBlocks(u32, struct FramebufferPartition *, u8 *, s32);
extern u8 initServiceRegistry(void);
extern void setViModeType(void);
extern OSId registerServiceWorker(u16, s32, u8, void (*)(s32 *));
extern void startServiceWorker(OSId);
extern void initVideoBootWrapper(s16, s16, u16, u16, s16, s32, s32, s32, s32, s32, s32, s32, s32, s32, u32, s32, s32, s32);
extern u8 advanceVideoFrame(s16, s16, u16, u16, s16, s32, s32, s32, s32, s32, s32, s32, s32, s32, u32, u8, u16, u16);
extern s32 reapplyDisplayMode(s32, u8, u8, u8, u16, s32);
extern void musyxNoopStub(void);
extern struct FramebufferPartition D_main_bss_8010D208;
extern OSMesgQueue D_main_8010D580;
extern OSThread D_main_8010DDA0;
extern OSMesg D_main_8010DFD0;
void preNmiResetThread(void);
extern u32 D_80000318;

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
// D_main_bss_8010D59C, 0x804
// D_main_8010DDA0, 0x1B0
// D_main_bss_8010DF50, 0x80
// D_main_8010DFD0, 0x4
// D_main_bss_8010DFD4, 0x2
// D_main_bss_8010DFD6, 0x2
extern OSMesgQueue D_main_8010DFD8;
// D_main_bss_8010E010, 0x80
// D_main_bss_8010E090, 0x818
// D_main_bss_8010E8A8, 0x4
// D_main_bss_8010E8AC, 0x4
// D_main_bss_8010E8B0, 0x1000
// D_main_bss_8010F8B0, 0x400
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
    if (D_main_bss_8010FCB0->unk1C.unk04 != 0 &&
        setDisplayMode(D_main_bss_8010FCB0->unk1C.unk00, D_main_bss_8010FCB0->unk1C.unk04, D_main_bss_8010FCB0->unk1C.unk05,
                       D_main_bss_8010FCB0->unk1C.unk06, D_main_bss_8010FCB0->unk1C.unk08, D_main_bss_8010FCB0->unk1C.unk0C) == 0) {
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
    size1 = D_main_bss_8010FCB0->unk2C.unk00 << 6;
    size2 = (D_main_bss_8010FCB0->unk2C.unk04 + 0xF) & ~0xF;
    size4 = (D_main_bss_8010FCB0->unk2C.unk08 + 0xF) & ~0xF;
    size3 = (D_main_bss_8010FCB0->unk2C.unk0C + 0xF) & ~0xF;
    if (D_main_bss_8010FCB0->unk2C.unk18 & 0x2000) {
        top = 0x80400000;
    } else {
        top = D_80000318 | 0x80000000;
    }
    prev = top - aligned_z;
    D_main_bss_801163D8[3] = prev;
    if (((D_main_bss_8010FCB0->unk2C.unk18 >> 10) & 1) | (aligned_z == 0)) {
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
    if (D_main_bss_8010FCB0->unk10.unk9 != 0) {
        D_main_bss_801163D8[2] = D_main_bss_801163D8[1] - aligned_color;
    } else {
        D_main_bss_801163D8[2] = 0;
    }
    if (D_main_bss_8010FCB0->unk2C.unk18 & 0x80) {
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

// The pre-NMI thread stack: 0x800 bytes ending at 0x8010DDA0, where the thread struct D_main_8010DDA0 starts. It has no
// symbol yet (splat folds it into D_main_bss_8010D59C), see the 01850 report.
extern u8 D_main_bss_8010D5A0[0x800];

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

INCLUDE_ASM("asm/nonmatchings/main/01850", thread3_video_handle);

#if 0
// NON_MATCHING: score 2 - only the osCreateThread stack-top relocation differs: target names D_main_8010DDA0, the C uses D_main_bss_8010D5A0 + 0x800 (needs that symbol and two reloc_addrs lines, see the report)
void thread3_video_handle(void *arg0) {
    s32 spill;
    u32 n;
    struct FramebufferPartition *base;
    s32 heapTop;
    // original game bug, kept to match: width, height, depth, sx and sy (s1..s5) are read unset when cfg->unk00 != 0
    u16 width, height, depth, sx, sy;
    struct game_config *cfg;

    osCreateMesgQueue(&D_main_8010D580, &D_main_8010DFD0, 1);
    osCreateThread(&D_main_8010DDA0, 0, (void (*)(void *))preNmiResetThread, NULL, D_main_bss_8010D5A0 + sizeof(D_main_bss_8010D5A0), 0x7F);
    osStartThread(&D_main_8010DDA0);
    cfg = getGameConfig(0);
    D_main_bss_8010FCB0 = cfg;
    if (cfg->unk00 == 0) {
        width = cfg->unk10.unk2;
        height = cfg->unk10.unk4;
        depth = cfg->unk10.unk6;
        sx = cfg->unk2C.unk14;
        sy = cfg->unk2C.unk16;
    }
    if ((s16)depth == 0x18) {
        depth = 0x20;
    }
    if (partitionFramebufferMemory(D_main_bss_8010D200, &spill, width, height, depth, ((cfg->unk2C.unk18 >> 9) ^ 1) & 1)) {
        n = 1;
        base = D_main_bss_8010D200;
        heapTop = D_main_bss_801163D8[3];
    } else {
        n = 0;
        base = NULL;
        heapTop = spill;
    }
    initMainHeap(n, base, mainBssEnd(), heapTop);
    if (!initServiceRegistry()) {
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
                         D_main_bss_801163D8[4], (D_main_bss_8010FCB0->unk2C.unk04 + 0xF) & ~0xF,
                         (s32)&D_main_bss_801163D8[6], D_main_bss_801163D8[8],
                         (D_main_bss_8010FCB0->unk2C.unk0C + 0xF) & ~0xF, D_main_bss_801163D8[5],
                         (D_main_bss_8010FCB0->unk2C.unk08 + 0xF) & ~0xF, D_main_bss_8010FCB0->unk2C.unk18,
                         D_main_bss_8010FCB0->unk10.unk8, D_main_bss_8010FCB0->unk2C.unk10,
                         D_main_bss_8010FCB0->unk2C.unk12);
    if (D_main_bss_8010FCB0->unk04 != NULL) {
        startServiceWorker(registerServiceWorker(8, 0x2000, 0xA, (void (*)(s32 *))mainBootstrapWorker));
    }
    while (1) {}
}
#endif

s32 runVideoFrameTick(struct game_config_0x10 *mode, struct game_config_0x2C *fb, struct game_config_0x1C *disp) {
    s32 spill;
    u16 width, height, depth, sx, sy;
    s32 ret;

    musyxNoopStub();
    depth = mode->unk6;
    width = mode->unk2;
    height = mode->unk4;
    sx = fb->unk14;
    sy = fb->unk16;
    if (mode->unk6 == 0x18) {
        depth = 0x20;
    }
    if (partitionFramebufferMemory(&D_main_bss_8010D208, &spill, width, height, depth, ((fb->unk18 >> 9) ^ 1) & 1)) {
        coalesceFreeHeapBlocks(1, &D_main_bss_8010D208, (u8 *)D_main_bss_8010D200 + (u32)main_bss_BSS_SIZE, D_main_bss_801163D8[3]);
    } else {
        coalesceFreeHeapBlocks(0, NULL, (u8 *)D_main_bss_8010D200 + (u32)main_bss_BSS_SIZE, spill);
    }
    if (advanceVideoFrame(width, height, sx, sy, depth, (s32)&D_main_bss_801163D8[0], D_main_bss_801163D8[3],
                          D_main_bss_801163D8[4], (fb->unk04 + 0xF) & ~0xF, (s32)&D_main_bss_801163D8[6],
                          D_main_bss_801163D8[8], (fb->unk0C + 0xF) & ~0xF, D_main_bss_801163D8[5],
                          (fb->unk08 + 0xF) & ~0xF, fb->unk18, mode->unk8, fb->unk10, fb->unk12)) {
        if (D_main_bss_8010D211 != 0 && disp->unk04 != 0) {
            if (reapplyDisplayMode(disp->unk00, disp->unk04, disp->unk05, disp->unk06, disp->unk08, disp->unk0C) != 0) {
                return 0;
            }
            ret = 1;
            D_main_bss_8010FCB0->unk10 = *mode;
            D_main_bss_8010FCB0->unk2C = *fb;
            D_main_bss_8010FCB0->unk1C = *disp;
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

INCLUDE_ASM("asm/nonmatchings/main/01850", rs_main);

#if 0
// NON_MATCHING: score 2 - only the 0x238C2 size relocation differs: the target has a literal lui/addiu (D_238C2 is ignored), the C references D_238C2 (un-ignore it, see the report)
void rs_main(void) {
    clearBootBss();
    clearMainBss();
    osInitialize();
    osCreateThread(&gIdleThread, 0, (void (*)(void *))idle_thread_handle, NULL, D_main_bss_8010FED8, 10);
    osStartThread(&gIdleThread);
}
#endif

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
    initRumblePakSlots();
    while(1);
}

void idle_thread_handle(void) {
    osCreateViManager(0xFE);
    osViBlack(1U);
    osCreateThread(&gVideoThread, 0, thread3_video_handle, NULL, (u32)&D_main_bss_801143B0 + sizeof(D_main_bss_801143B0), 9);
    osStartThread(&gVideoThread);
    osSetThreadPri(NULL, 0);
    while(1);
}
