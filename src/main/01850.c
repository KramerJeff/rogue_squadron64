#include "common.h"

#include "PR/os.h"

#include "main/bss_801128E0.h"
#include "main/01850.h"
#include "main/033C0.h"
#include "main/04080.h"

// In entry_point.s (clears a BSS range)
void func_entry_8000040C(void *, void *);
extern u8 D_main_bss_8010D200[];
extern u8 D_main_bss_8010FED8[];

struct PiDmaBatchRequest {
    s32 size;
    u32 devAddr;
    void *vAddr;
}; // same layout as the one in 06170.c

// Boot configuration block that D_main_bss_8010FCB0 points at (gBootConfig); only the fields used here.
struct BootConfigView {
    u32 unk00;
    void (*entry)(s32 *);
    void (*unk08)(void);
    s32 unk0C;
    u8 pad10[9];
    u8 unk19;
    u8 pad1A[2];
    s32 unk1C;
    u8 unk20;
    u8 unk21;
    u8 unk22;
    u8 pad23;
    u16 unk24;
    u8 pad26[2];
    s32 unk28;
    u32 unk2C;
    u32 unk30;
    u32 unk34;
    u32 unk38;
    u8 pad3C[8];
    u32 flags44;
};

struct FramebufferPartition {
    s32 base;
    s32 size;
};

extern s32 submitDmaRequestBatch(struct PiDmaBatchRequest *, s32, OSMesgQueue *);
extern void installPeriodicCallback(void (*)(void), s32);
extern s32 setDisplayMode(s32, u8, u8, u8, u16, s32);
extern void loadDebugAssets(OSId);
extern void initSiQueue(void);
extern u8 func_entry_80000400[];
extern u8 D_B0101000[];
extern u8 D_80100400[];
extern struct BootConfigView *D_main_bss_8010FCB0;
extern OSId D_main_bss_8010E008;
// Prototypes as the assembly uses them (the shared headers declare several of these with the wrong types).
extern struct BootConfigView *getGameConfig(s32);
extern void initMainHeap(u32, struct FramebufferPartition *, u8 *, s32);
extern void coalesceFreeHeapBlocks(u32, struct FramebufferPartition *, u8 *, s32);
extern u8 initServiceRegistry(void);
extern u8 initDmaSlots(s32, s32 (*)(void));
extern u8 setVideoReadyFlag(void);
extern void setViModeType(void);
extern OSId registerServiceWorker(u16, s32, u8, void (*)(s32 *));
extern void startServiceWorker(OSId);
extern void initVideoBootWrapper(s16, s16, u16, u16, s16, s32, s32, s32, s32, s32, s32, s32, s32, s32, u32, s32, s32, s32);
extern s32 advanceVideoFrame(s16, s16, u16, u16, s16, s32, s32, s32, s32, s32, s32, s32, s32, s32, u32, s32, s32, s32);
extern s32 reapplyDisplayMode(s32, u8, u8, u8, u16, s32);
extern void musyxNoopStub(void);
extern struct FramebufferPartition D_main_8010D208;
extern OSMesgQueue D_main_8010D580;
extern OSThread D_main_8010DDA0;
extern OSMesg D_main_8010DFD0;
void preNmiResetThread(void);
extern u32 D_80000318;
extern s32 D_main_bss_801163D8;
extern s32 D_main_bss_801163DC;
extern s32 D_main_bss_801163E0;
extern s32 D_main_bss_801163E4;
extern s32 D_main_bss_801163E8;
extern s32 D_main_bss_801163EC;
extern s32 D_main_bss_801163F0;
extern s32 D_main_bss_801163F4;
extern s32 D_main_bss_801163F8;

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
    if (D_main_bss_8010FCB0->unk20 != 0 &&
        setDisplayMode(D_main_bss_8010FCB0->unk1C, D_main_bss_8010FCB0->unk20, D_main_bss_8010FCB0->unk21,
                       D_main_bss_8010FCB0->unk22, D_main_bss_8010FCB0->unk24, D_main_bss_8010FCB0->unk28) == 0) {
        D_main_bss_8010D211 = 1;
    }
    D_main_bss_8010FCB0->entry(arg0);
}

INCLUDE_ASM("asm/nonmatchings/main/01850", partitionFramebufferMemory);

#if 0
// NON_MATCHING: score 56 - D_main_bss_801163D8/DC/E0 are read and written through one base register (D_main_bss_801163DC) in the target, i.e. they are one array in the original but separate symbols here; also t0/t1 swapped
s32 partitionFramebufferMemory(struct FramebufferPartition *arg0, s32 *arg1, s16 width, s16 height, s16 depth, u8 zbuffer) {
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
    size1 = D_main_bss_8010FCB0->unk2C << 6;
    size2 = (D_main_bss_8010FCB0->unk30 + 0xF) & ~0xF;
    size4 = (D_main_bss_8010FCB0->unk34 + 0xF) & ~0xF;
    size3 = (D_main_bss_8010FCB0->unk38 + 0xF) & ~0xF;
    if (D_main_bss_8010FCB0->flags44 & 0x2000) {
        top = 0x80400000;
    } else {
        top = D_80000318 | 0x80000000;
    }
    prev = top - aligned_z;
    D_main_bss_801163E4 = prev;
    if (((D_main_bss_8010FCB0->flags44 >> 10) & 1) | (aligned_z == 0)) {
        D_main_bss_801163D8 = prev - aligned_color;
        rem = 0;
        cur = 0;
    } else {
        D_main_bss_801163D8 = top - (aligned_color + 0x100000);
        rem = 0x100000 - aligned_z;
        cur = top - 0x100000;
    }
    D_main_bss_801163DC = D_main_bss_801163D8 - aligned_color;
    if (D_main_bss_8010FCB0->unk19 != 0) {
        D_main_bss_801163E0 = D_main_bss_801163DC - aligned_color;
    } else {
        D_main_bss_801163E0 = 0;
    }
    if (D_main_bss_8010FCB0->flags44 & 0x80) {
        mem = D_main_bss_801163D8;
    } else {
        mem = D_main_bss_801163E0;
        if (mem == 0) {
            mem = D_main_bss_801163DC;
        }
    }
    if (size1 < rem) {
        D_main_bss_801163F0 = cur;
        cur += size1;
        rem -= size1;
    } else {
        mem -= size1;
        D_main_bss_801163F0 = mem;
    }
    if (size1 < rem) {
        D_main_bss_801163F4 = cur;
        cur += size1;
        rem -= size1;
    } else {
        mem -= size1;
        D_main_bss_801163F4 = mem;
    }
    if (size2 < rem) {
        D_main_bss_801163E8 = cur;
        cur += size2;
        rem -= size2;
    } else {
        mem -= size2;
        D_main_bss_801163E8 = mem;
    }
    if (size3 < rem) {
        D_main_bss_801163F8 = cur;
        cur += size3;
        rem -= size3;
    } else {
        mem -= size3;
        D_main_bss_801163F8 = mem;
    }
    if (size4 < rem) {
        D_main_bss_801163EC = cur;
        cur += size4;
    } else {
        mem -= size4;
        D_main_bss_801163EC = mem;
    }
    if (cur != 0) {
        arg0->base = mem;
        arg0->size = cur - mem;
        return 1;
    }
    *arg1 = mem;
    return 0;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/01850", thread3_video_handle);

#if 0
// NON_MATCHING: score 47 - D_main_bss_801163D8 and D_main_bss_801163F0 are one array in the original (target takes &D_main_bss_801163D8 and +0x18 from one base); the original also reads s1..s5 uninitialised when gBootConfig.unk00 != 0, this draft zero-initialises them
void thread3_video_handle(void *arg0) {
    s32 spill;
    u16 width = 0, height = 0, depth = 0, zero_a = 0, zero_b = 0;
    struct BootConfigView *cfg;

    osCreateMesgQueue(&D_main_8010D580, &D_main_8010DFD0, 1);
    osCreateThread(&D_main_8010DDA0, 0, (void (*)(void *))preNmiResetThread, NULL, &D_main_8010DDA0, 0x7F);
    osStartThread(&D_main_8010DDA0);
    cfg = getGameConfig(0);
    D_main_bss_8010FCB0 = cfg;
    if (cfg->unk00 == 0) {
        width = *(u16 *)((u8 *)cfg + 0x12);
        height = *(u16 *)((u8 *)cfg + 0x14);
        depth = *(u16 *)((u8 *)cfg + 0x16);
        zero_a = *(u16 *)((u8 *)cfg + 0x40);
        zero_b = *(u16 *)((u8 *)cfg + 0x42);
    }
    if ((s16)depth == 0x18) {
        depth = 0x20;
    }
    if (partitionFramebufferMemory((struct FramebufferPartition *)D_main_bss_8010D200, &spill, width, height, depth, ((cfg->flags44 >> 9) ^ 1) & 1)) {
        initMainHeap(1, (struct FramebufferPartition *)D_main_bss_8010D200, D_main_bss_8010D200 + 0x47490, D_main_bss_801163E4);
    } else {
        initMainHeap(0, NULL, D_main_bss_8010D200 + 0x47490, spill);
    }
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
    initVideoBootWrapper(width, height, zero_a, zero_b, depth, (s32)&D_main_bss_801163D8, D_main_bss_801163E4, D_main_bss_801163E8,
                         (D_main_bss_8010FCB0->unk30 + 0xF) & ~0xF, (s32)&D_main_bss_801163F0, D_main_bss_801163F8,
                         (D_main_bss_8010FCB0->unk38 + 0xF) & ~0xF, D_main_bss_801163EC,
                         (D_main_bss_8010FCB0->unk34 + 0xF) & ~0xF, D_main_bss_8010FCB0->flags44,
                         *((u8 *)D_main_bss_8010FCB0 + 0x18), *(u16 *)((u8 *)D_main_bss_8010FCB0 + 0x3C),
                         *(u16 *)((u8 *)D_main_bss_8010FCB0 + 0x3E));
    if (D_main_bss_8010FCB0->entry != NULL) {
        startServiceWorker(registerServiceWorker(8, 0x2000, 0xA, (void (*)(s32 *))mainBootstrapWorker));
    }
    while (1) {}
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/01850", runVideoFrameTick);

#if 0
// NON_MATCHING: score 126 - same D_main_bss_801163D8 / D_main_bss_801163F0 array problem as thread3_video_handle, plus s1/s2 swapped
s32 runVideoFrameTick(u8 *arg0, u8 *arg1, u8 *arg2) {
    s32 spill;
    u16 width, height, depth, sx, sy;
    s32 ret;

    musyxNoopStub();
    depth = *(u16 *)(arg0 + 6);
    width = *(u16 *)(arg0 + 2);
    height = *(u16 *)(arg0 + 4);
    sx = *(u16 *)(arg1 + 0x14);
    sy = *(u16 *)(arg1 + 0x16);
    if ((s16)depth == 0x18) {
        depth = 0x20;
    }
    if (partitionFramebufferMemory(&D_main_8010D208, &spill, width, height, depth, ((*(u32 *)(arg1 + 0x18) >> 9) ^ 1) & 1)) {
        coalesceFreeHeapBlocks(1, &D_main_8010D208, D_main_bss_8010D200 + 0x47490, D_main_bss_801163E4);
    } else {
        coalesceFreeHeapBlocks(0, NULL, D_main_bss_8010D200 + 0x47490, spill);
    }
    ret = 0;
    if (advanceVideoFrame(width, height, sx, sy, depth, (s32)&D_main_bss_801163D8, D_main_bss_801163E4,
                          D_main_bss_801163E8, (*(s32 *)(arg1 + 4) + 0xF) & ~0xF, (s32)&D_main_bss_801163F0,
                          D_main_bss_801163F8, (*(s32 *)(arg1 + 0xC) + 0xF) & ~0xF, D_main_bss_801163EC,
                          (*(s32 *)(arg1 + 8) + 0xF) & ~0xF, *(u32 *)(arg1 + 0x18), arg0[8],
                          *(u16 *)(arg1 + 0x10), *(u16 *)(arg1 + 0x12))) {
        ret = 1;
        if (D_main_bss_8010D211 != 0 && arg2[4] != 0) {
            if (reapplyDisplayMode(*(s32 *)arg2, arg2[4], arg2[5], arg2[6], *(u16 *)(arg2 + 8), *(s32 *)(arg2 + 0xC)) != 0) {
                return 0;
            }
            *(u32 *)((u8 *)D_main_bss_8010FCB0 + 0x10) = *(u32 *)arg0;
            *(u32 *)((u8 *)D_main_bss_8010FCB0 + 0x14) = *(u32 *)(arg0 + 4);
            *(s16 *)((u8 *)D_main_bss_8010FCB0 + 0x18) = *(s16 *)(arg0 + 8);
            D_main_bss_8010FCB0->unk2C = *(u32 *)arg1;
            D_main_bss_8010FCB0->unk30 = *(u32 *)(arg1 + 4);
            D_main_bss_8010FCB0->unk34 = *(u32 *)(arg1 + 8);
            D_main_bss_8010FCB0->unk38 = *(u32 *)(arg1 + 0xC);
            *(u32 *)((u8 *)D_main_bss_8010FCB0 + 0x3C) = *(u32 *)(arg1 + 0x10);
            *(u32 *)((u8 *)D_main_bss_8010FCB0 + 0x40) = *(u32 *)(arg1 + 0x14);
            D_main_bss_8010FCB0->flags44 = *(u32 *)(arg1 + 0x18);
            D_main_bss_8010FCB0->unk1C = *(s32 *)arg2;
            *(u32 *)((u8 *)D_main_bss_8010FCB0 + 0x20) = *(u32 *)(arg2 + 4);
            *(u32 *)((u8 *)D_main_bss_8010FCB0 + 0x24) = *(u32 *)(arg2 + 8);
            D_main_bss_8010FCB0->unk28 = *(s32 *)(arg2 + 0xC);
            return 1;
        }
    }
    return ret;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/01850", rs_main);

#if 0
// NON_MATCHING: score 10 - the two clear sizes (0x238C2, 0x47490) are lui+addiu in the target (linker symbols in the original), and the two clears use different start symbols so D_main_bss_8010D200 is not cached in s0
void rs_main(void) {
    func_entry_8000040C(D_main_bss_8010D200, (void *)0x238C2);
    func_entry_8000040C(D_main_bss_8010D200, (void *)0x47490);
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
