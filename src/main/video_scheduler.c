#include "common.h"

#include "main/bss_801128E0.h"
#include "main/video_scheduler.h"
#include "main/display_list_builder.h"

// Interim Data externs
// These may not be placed correctly in this file, they may belong in display_list_builder.c instead
extern volatile s8 D_main_80037808;
extern s32 D_main_800377C0;
extern s32 D_main_800377C4;

/* FbArbiter, SpSchedFlags, PostSwapFlags and ViModeCopy are in main/bss_801128E0.h. */

extern OSMesgQueue D_main_bss_8011A408;
extern OSMesg D_main_bss_8011A830;
extern OSMesgQueue D_main_8011A7E8;
extern OSMesg D_main_bss_8011DC64;
extern u32 D_main_bss_80128D30;
extern u64 *D_main_bss_8011A4C0;
extern u8 D_main_80128CE0;
// local copy of libultra's OSTask_t (PR/sptask.h is not in include/)
typedef struct {
    u32 type;
    u32 flags;
    u64 *ucode_boot;
    u32 ucode_boot_size;
    u64 *ucode;
    u32 ucode_size;
    u64 *ucode_data;
    u32 ucode_data_size;
    u64 *dram_stack;
    u32 dram_stack_size;
    u64 *output_buff;
    u64 *output_buff_size;
    u64 *data_ptr;
    u32 data_size;
    u64 *yield_data_ptr;
    u32 yield_data_size;
} RsOSTask_t;
typedef union {
    RsOSTask_t t;
    long long force_structure_alignment;
} RsOSTask;
extern RsOSTask *D_main_bss_80128CE4;
extern RsOSTask gspTask;
extern u8 rspbootTextStart[];
extern u8 rspbootTextEnd[]; // end of rspboot .text (splat labels it from name_end in symbol_files/main_overlay.txt)
void clearFrameReadyFlag(void);
u32 getTimeSinceLastFrame(void);
void emitCombinerStateAndPatch(u32 arg0, u8 arg1);

void awaitFrameSyncMesgBlock(void) {
    osRecvMesg(&D_main_bss_80128D10, NULL, 1);
}

void signalFrameSyncMesgNonblock(void) {
    osSendMesg(&D_main_bss_80128D10, NULL, 0);
}

extern OSMesgQueue D_main_bss_80114388;
extern OSMesg D_main_bss_8011A4CC;
extern OSMesg D_main_bss_80128D08;

void viRetraceHandlerThread(void) {
    s32 i;
    s32 j;
    s32 best;
    u32 now;
    u16 age;
    void (**cb)(void);

    osCreateMesgQueue(&D_main_bss_80114388, &D_main_bss_8011A4CC, 1);
    osViSetEvent(&D_main_bss_80114388, NULL, 1);
    osCreateMesgQueue(&D_main_bss_80128CF0, &D_main_bss_80128D08, 1);
    while (1) {
        osRecvMesg(&D_main_bss_80114388, NULL, 1);
        D_main_bss_80128D2C = osViGetCurrentField();
        now = osGetTime();
        applyPendingViChanges();
        osRecvMesg(&D_main_bss_80128D10, NULL, 1);
        D_main_bss_80128ED8 = now;
        D_main_bss_80128E98.shownRetraces++;
        for (i = 0; i < D_main_bss_80128E98.count; i++) {
            if (D_main_bss_80128E98.state[i] == 4) {
                for (j = 0; j < D_main_bss_80128E98.count; j++) {
                    if (D_main_bss_80128E98.state[j] == 5) {
                        D_main_bss_80128E98.state[j] = 0;
                        D_main_bss_80128E98.lastShownTime = (u32)osGetTime() - D_main_bss_80128E98.shownStart;
                        D_main_bss_80128E98.lastFrameId = D_main_bss_80128E98.frameId[i];
                        D_main_bss_80128E98.lastDpTime = D_main_bss_80128E98.dpTime[i];
                        break;
                    }
                }
                D_main_bss_80128E98.state[i] = 5;
                D_main_bss_80128E98.shownRetraces = 0;
                D_main_bss_80128E98.shownStart = osGetTime();
            }
        }
        best = -1;
        for (i = 0; i < D_main_bss_80128E98.count; i++) {
            if (D_main_bss_80128E98.state[i] == 3) {
                age = ++D_main_bss_80128E98.age[i];
                if (best == -1 || D_main_bss_80128E98.age[best] < age) {
                    best = i;
                }
            }
        }
        if (best != -1) {
            for (j = 0; j < D_main_bss_80128E98.count; j++) {
                if (D_main_bss_80128E98.state[j] == 5) {
                    if (D_main_bss_80128E98.shownRetraces < D_main_bss_80128E98.minRetraces - 1) {
                        goto skip;
                    }
                    break;
                }
            }
            D_main_bss_80128E98.state[best] = 4;
            osViSwapBuffer((void *)D_main_bss_80128E98.fb[best]);
        }
    skip:
        postSwapRdpReset();
        osSendMesg(&D_main_bss_80128D10, NULL, 0);
        if ((u8)D_main_80037808 != 0) {
            osSendMesg(&D_main_bss_80128CF0, NULL, 1);
        }
        osYieldThread();
        cb = D_main_bss_8011A870.siCallbacks;
        for (i = 0; i < 4; i++) {
            if (*cb != NULL) {
                (*cb)();
            }
            cb++;
        }
    }
}

void yieldCurrentThread(void) {
    osYieldThread();
}

s32 getInactiveBufferIndex(void) {
    return D_main_bss_80128D2C ^ 1;
}

typedef struct {
    u8 type;
    RsOSTask *task;
} RsSpMsg;
extern OSMesg D_main_8011A8D0;
extern OSMesg D_main_bss_80114384;
extern OSMesg D_main_bss_80128C68;
extern u8 D_main_bss_80128C70;
extern u32 D_main_bss_80128C78;
extern RsOSTask *D_main_bss_80128D38;
extern RsOSTask *D_main_bss_80128D3C;
extern RsOSTask *D_main_bss_80128D40;
extern u8 D_main_bss_80128D44;
u32 getTimeLow32(void);
void osSpTaskLoad(RsOSTask *tp);
void osSpTaskStartGo(RsOSTask *tp);
void osSpTaskYield(void);
u32 osSpTaskYielded(RsOSTask *tp);
void spTaskSchedulerThread(void) {
    RsSpMsg *msg;
    u8 *evt;
    u32 r;

    evt = &D_main_bss_80128C70;
    *evt = 0x81;
    osCreateMesgQueue(&D_main_8011A420, &D_main_8011A8D0, 8);
    osSetEventMesg(OS_EVENT_SP, &D_main_8011A420, (OSMesg)evt);
    osCreateMesgQueue(&D_main_bss_8011A818, &D_main_bss_80114384, 1);
    osCreateMesgQueue(&D_main_bss_8011A800, &D_main_bss_80128C68, 1);
    D_main_bss_80128D3C = NULL;
    D_main_bss_80128D44 = 0;
    D_main_bss_80128D40 = NULL;
    D_main_bss_8011A870.sched.sched.audioActive = 0;
    D_main_bss_80128D34 = -1;
    while (1) {
        osRecvMesg(&D_main_8011A420, (OSMesg *)&msg, 1);
        switch (msg->type) {
            case 1:
                if (D_main_bss_8011A870.sched.sched.rspBusy == 0 && D_main_bss_8011A870.sched.sched.audioActive == 0) {
                    D_main_bss_80128D44 = 1;
                    D_main_bss_80128D38 = msg->task;
                    D_main_bss_8011A870.sched.sched.rspBusy = 1;
                    D_main_bss_80128C78 = getTimeLow32();
                    osSpTaskLoad(D_main_bss_80128D38);
                    osSpTaskStartGo(D_main_bss_80128D38);
                    D_main_bss_80128D30 = osGetTime();
                } else {
                    D_main_bss_80128D3C = msg->task;
                }
                break;
            case 2:
                if (D_main_bss_8011A870.sched.sched.audioActive == 0) {
                    D_main_bss_8011A870.sched.sched.audioActive = 1;
                    if (D_main_bss_8011A870.sched.sched.rspBusy != 0) {
                        osSpTaskYield();
                        D_main_bss_80128D40 = msg->task;
                    } else {
                        D_main_bss_8011A870.sched.sched.yieldState = 2;
                        D_main_bss_8011A870.sched.sched.rspBusy = 1;
                        osSpTaskLoad(msg->task);
                        osSpTaskStartGo(msg->task);
                    }
                }
                break;
            case 0x81:
                if (D_main_bss_80128D40 != NULL) {
                    do {
                        r = osSpTaskYielded(&gspTask);
                    } while (r >= 2);
                    osSpTaskLoad(D_main_bss_80128D40);
                    osSpTaskStartGo(D_main_bss_80128D40);
                    D_main_bss_80128D40 = NULL;
                    if (r == 0) {
                        D_main_bss_8011A870.sched.sched.yieldState = 0;
                    } else {
                        D_main_bss_8011A870.sched.sched.yieldState = 1;
                    }
                    break;
                }
                if (D_main_bss_8011A870.sched.sched.yieldState == 1) {
                    D_main_bss_8011A870.sched.sched.audioActive = 0;
                    osSendMesg(&D_main_bss_8011A800, NULL, 1);
                    osSpTaskLoad(D_main_bss_80128D38);
                    osSpTaskStartGo(D_main_bss_80128D38);
                    D_main_bss_8011A870.sched.sched.yieldState = 0;
                    break;
                }
                if (D_main_bss_8011A870.sched.sched.yieldState == 0) {
                    if (D_main_bss_80128D44 != 0) {
                        D_main_bss_80128EE0 = getTimeLow32() - D_main_bss_80128C78;
                        D_main_bss_80128D44 = 0;
                        osSendMesg(&D_main_bss_8011A818, NULL, 0);
                    }
                    if (D_main_bss_8011A870.sched.sched.audioActive != 0) {
                        D_main_bss_8011A870.sched.sched.audioActive = 0;
                        osSendMesg(&D_main_bss_8011A800, NULL, 0);
                    }
                } else {
                    D_main_bss_8011A870.sched.sched.audioActive = 0;
                    osSendMesg(&D_main_bss_8011A800, NULL, 0);
                    D_main_bss_8011A870.sched.sched.yieldState = 0;
                }
                if (D_main_bss_80128D3C != NULL) {
                    D_main_bss_80128D38 = D_main_bss_80128D3C;
                    D_main_bss_80128D3C = NULL;
                    D_main_bss_80128C78 = getTimeLow32();
                    osSpTaskLoad(D_main_bss_80128D38);
                    osSpTaskStartGo(D_main_bss_80128D38);
                    D_main_bss_80128D44 = 1;
                    D_main_bss_80128D30 = osGetTime();
                } else {
                    D_main_bss_8011A870.sched.sched.rspBusy = 0;
                }
                break;
        }
    }
}

void yieldFromSpThread(void) {
    osYieldThread();
}

void yieldFromGfxFrame(void) {
    osYieldThread();
}

extern u8 D_main_80128C80;
extern s32 D_main_bss_80128C84;

void postViThreadCommand(s32 arg0) {
    u8 *msg = &D_main_80128C80;

    *msg = 2;
    D_main_bss_80128C84 = arg0;
    osSendMesg(&D_main_8011A420, (OSMesg)msg, 1);
}

extern OSViMode osViModeTable[];
/* per-TV-type (getViModeType) indices into osViModeTable */
extern u8 D_main_8003780C[];
extern u8 D_main_80037810[];
extern u8 D_main_80037814[];
extern u8 D_main_80037818[];
extern u8 D_main_8003781C[];
extern u8 D_main_80037820[];
extern u8 D_main_80037824[];
extern u8 D_main_80037828[];
extern u8 D_main_8003782C[];
extern u8 D_main_80037830[];
extern OSThread D_main_bss_8011CD28; /* VI retrace thread */
extern OSThread D_main_bss_8011CED8; /* DP interrupt thread */
extern OSThread D_main_bss_8011DA98; /* SP task scheduler thread */
extern u8 viRetraceThreadStack[0x2000]; /* VI retrace thread stack (symbol in provisional.ld) */
#define VI_RETRACE_STACK_TOP (viRetraceThreadStack + sizeof(viRetraceThreadStack))
extern u8 D_main_bss_8011C928[0x400];  /* DP interrupt thread stack */
extern u8 D_main_bss_8011D498[];       /* top of the SP task scheduler thread stack */
extern OSMesg D_main_bss_80128D28;
u8 getViModeType(void);
void rs_memset(u8 *, u8, u32);

/* needed to match: inlined, so the two &D_main_bss_80128D10 are not cse'd into one saved register */
static inline void initFrameSyncQueue(void) {
    osCreateMesgQueue(&D_main_bss_80128D10, &D_main_bss_80128D28, 1);
    osSendMesg(&D_main_bss_80128D10, NULL, 0);
}

/* initVideoSubsystem: flagN is bit N of the callers' (advanceVideoFrame, initVideoBootWrapper) flags word */
void initVideoSubsystem(s16 width, s16 height, u16 top, u16 bottom, s16 bpp, u8 flag2, u8 ditherFilter, u8 divot,
                        u8 gamma, u8 interlace, u8 flag7, u8 flag8, u8 is32bit, u32 *fbs, u8 minRetraces,
                        u8 noThreads) {
    OSViMode modes[4];
    u32 fb;
    s32 shift;
    f32 yScaleMul;
    f32 scale;
    u16 bot;
    u16 i;
    u16 *vs; /* vStart as two halves: [0] first line, [1] last line */
    OSViMode *mode;

    D_main_bss_80128E98.state[0] = 0;
    D_main_bss_80128E98.state[1] = 0;
    D_main_bss_80128E98.state[2] = 0;
    D_main_bss_80128E98.fb[0] = fbs[0];
    D_main_bss_80128E98.fb[1] = flag7 ? fbs[0] : fbs[1];
    D_main_bss_80128E98.fb[2] = fbs[2];
    if (D_main_bss_80128E98.fb[2] != 0) {
        D_main_bss_80128E98.count = 3;
    } else {
        D_main_bss_80128E98.count = 2;
    }
    D_main_bss_80128E98.minRetraces = minRetraces;
    D_main_bss_80128E98.lastShownTime = -1;
    initFrameSyncQueue();
    if (!noThreads) {
        clearFourWordTable();
        osCreateThread(&D_main_bss_8011CD28, 0, (void (*)(void *))viRetraceHandlerThread, NULL,
                       VI_RETRACE_STACK_TOP, 0x75);
        osStartThread(&D_main_bss_8011CD28);
        osCreateThread(&D_main_bss_8011DA98, 0, (void (*)(void *))spTaskSchedulerThread, NULL, D_main_bss_8011D498,
                       0x7A);
        osStartThread(&D_main_bss_8011DA98);
        osCreateThread(&D_main_bss_8011CED8, 0, (void (*)(void *))dpInterruptHandlerThread, NULL,
                       D_main_bss_8011C928 + sizeof(D_main_bss_8011C928), 0x7A);
        osStartThread(&D_main_bss_8011CED8);
    }
    fb = bufferArbiterAllocSlot(0);
    /* needed to match: the size written out in each arm (no shared variable) */
    if (bpp < 24) {
        rs_memset((u8 *)fb, 0, width * height * 2);
        osWritebackDCache((void *)fb, width * height * 2);
    } else {
        rs_memset((u8 *)fb, 0, width * height * 4);
        osWritebackDCache((void *)fb, width * height * 4);
    }
    bufferArbiterMarkSlotReady();
    bufferArbiterProducerMark();
    if (getViModeType() == 1) {
        yScaleMul = 0.84f;
        scale = 1.1904762f;
        shift = 0x17;
        bot = bottom;
        if (bottom != 0) {
            bot = bottom + 2;
        }
    } else {
        shift = 0;
        yScaleMul = 1.0f;
        bot = bottom;
        scale = 1.0f;
    }
    if (is32bit) {
        if (interlace) {
            modes[1] = osViModeTable[D_main_80037830[getViModeType()]];
            modes[3] = osViModeTable[D_main_8003782C[getViModeType()]];
            modes[0] = modes[1];
            modes[2] = modes[3];
            for (i = 0; i < 4; i++) {
                vs = (u16 *)&modes[i].fldRegs[0].vStart;
                vs[0] += (u32)(top * scale);
                vs[1] -= (u32)(bot * scale);
                vs[0] -= shift * 2;
                vs[1] += shift * 2;
                vs = (u16 *)&modes[i].fldRegs[1].vStart;
                vs[0] += (u32)(top * scale);
                vs[1] -= (u32)(bot * scale);
                vs[0] -= shift * 2;
                vs[1] += shift * 2;
                modes[i].fldRegs[0].origin = width * 4;
                modes[i].fldRegs[1].origin = width * 8;
                modes[i].comRegs.xScale = (width << 10) / 640;
                modes[i].fldRegs[0].yScale &= 0xFFFF0000;
                modes[i].fldRegs[1].yScale &= 0xFFFF0000;
                if (flag7) {
                    modes[i].comRegs.width = width * 2;
                    modes[i].fldRegs[0].yScale |=
                        (u16)(u32)(yScaleMul * ((height << 9) / (0xF0 - ((top + bottom) >> 1))));
                    modes[i].fldRegs[1].yScale |=
                        (u16)(u32)(yScaleMul * ((height << 9) / (0xF0 - ((top + bottom) >> 1))));
                } else {
                    modes[i].comRegs.width = width;
                    modes[i].fldRegs[0].yScale |=
                        (u16)(u32)(yScaleMul * ((height << 10) / (0xF0 - ((top + bottom) >> 1))));
                    modes[i].fldRegs[1].yScale |=
                        (u16)(u32)(yScaleMul * ((height << 10) / (0xF0 - ((top + bottom) >> 1))));
                }
            }
        } else {
            modes[1] = osViModeTable[D_main_80037818[getViModeType()]];
            modes[3] = modes[1];
            modes[0] = osViModeTable[D_main_80037814[getViModeType()]];
            modes[2] = modes[0];
            for (i = 0; i < 4; i++) {
                vs = (u16 *)&modes[i].fldRegs[0].vStart;
                vs[0] += (u16)(u32)(top * scale) * 2;
                vs[1] -= (u16)(u32)(bot * scale) * 2;
                vs[0] -= shift * 2;
                vs[1] += shift * 2;
                vs = (u16 *)&modes[i].fldRegs[1].vStart;
                vs[0] += (u16)(u32)(top * scale) * 2;
                vs[1] -= (u16)(u32)(bot * scale) * 2;
                vs[0] -= shift * 2;
                vs[1] += shift * 2;
                /* needed to match: the chained ternary store (each arm stores, then the field is reloaded) */
                modes[i].fldRegs[1].origin = modes[i].fldRegs[0].origin = (top != 0) ? width * 4 : 0;
                modes[i].comRegs.width = width;
                modes[i].comRegs.xScale = (width << 10) / 640;
                modes[i].fldRegs[1].yScale = modes[i].fldRegs[0].yScale =
                    (u16)(u32)(yScaleMul * ((height << 10) / (0xF0 - (top + bottom))));
            }
            if (width > 320) {
                modes[0].comRegs.ctrl &= ~0x100;
                modes[2].comRegs.ctrl &= ~0x100;
            }
        }
    } else {
        if (interlace) {
            modes[1] = osViModeTable[D_main_80037828[getViModeType()]];
            modes[0] = osViModeTable[D_main_80037824[getViModeType()]];
            modes[3] = osViModeTable[D_main_80037820[getViModeType()]];
            modes[2] = osViModeTable[D_main_8003781C[getViModeType()]];
            for (i = 0; i < 4; i++) {
                vs = (u16 *)&modes[i].fldRegs[0].vStart;
                vs[0] += (u32)(top * scale);
                vs[1] -= (u32)(bot * scale);
                vs[0] -= shift * 2;
                vs[1] += shift * 2;
                vs = (u16 *)&modes[i].fldRegs[1].vStart;
                vs[0] += (u32)(top * scale);
                vs[1] -= (u32)(bot * scale);
                vs[0] -= shift * 2;
                vs[1] += shift * 2;
                modes[i].fldRegs[0].origin = width * 2;
                modes[i].fldRegs[1].origin = width * 4;
                modes[i].comRegs.xScale = (width << 10) / 640;
                modes[i].fldRegs[0].yScale &= 0xFFFF0000;
                modes[i].fldRegs[1].yScale &= 0xFFFF0000;
                if (flag7) {
                    modes[i].comRegs.width = width * 2;
                    modes[i].fldRegs[0].yScale |=
                        (u16)(u32)(yScaleMul * ((height << 9) / (0xF0 - ((top + bottom) >> 1))));
                    modes[i].fldRegs[1].yScale |=
                        (u16)(u32)(yScaleMul * ((height << 9) / (0xF0 - ((top + bottom) >> 1))));
                } else {
                    modes[i].comRegs.width = width;
                    modes[i].fldRegs[0].yScale |=
                        (u16)(u32)(yScaleMul * ((height << 10) / (0xF0 - ((top + bottom) >> 1))));
                    modes[i].fldRegs[1].yScale |=
                        (u16)(u32)(yScaleMul * ((height << 10) / (0xF0 - ((top + bottom) >> 1))));
                }
            }
        } else {
            modes[1] = osViModeTable[D_main_80037810[getViModeType()]];
            modes[3] = modes[1];
            modes[0] = osViModeTable[D_main_8003780C[getViModeType()]];
            modes[2] = modes[0];
            for (i = 0; i < 4; i++) {
                vs = (u16 *)&modes[i].fldRegs[0].vStart;
                vs[0] += (u16)(u32)(top * scale) * 2;
                vs[1] -= (u16)(u32)(bot * scale) * 2;
                vs[0] -= shift * 2;
                vs[1] += shift * 2;
                vs = (u16 *)&modes[i].fldRegs[1].vStart;
                vs[0] += (u16)(u32)(top * scale) * 2;
                vs[1] -= (u16)(u32)(bot * scale) * 2;
                vs[0] -= shift * 2;
                vs[1] += shift * 2;
                modes[i].fldRegs[1].origin = modes[i].fldRegs[0].origin = (top != 0) ? width * 2 : 0;
                modes[i].comRegs.width = width;
                modes[i].comRegs.xScale = (width << 10) / 640;
                modes[i].fldRegs[1].yScale = modes[i].fldRegs[0].yScale =
                    (u16)(u32)(yScaleMul * ((height << 10) / (0xF0 - (top + bottom))));
            }
            if (width > 320) {
                modes[0].comRegs.ctrl &= ~0x100;
                modes[2].comRegs.ctrl &= ~0x100;
            }
        }
    }
    waitOnVideoQueue();
    for (i = 0; i < 4; i++) {
        D_main_bss_80128D50[i] = modes[i];
    }
    /* same choice as swapBufferWithViMode, with flag2/flag7/flag8 in place of D_main_bss_8011A860[2]/[4]/[5] */
    if (!flag8 || flag7) {
        mode = &D_main_bss_80128D50[0];
        if (!flag2) {
            mode++;
        }
    } else {
        mode = &D_main_bss_80128D50[3];
        if (flag2) {
            mode--;
        }
    }
    osViSetMode(mode);
    if (!is32bit) {
        osViSetSpecialFeatures(ditherFilter ? OS_VI_DITHER_FILTER_ON : OS_VI_DITHER_FILTER_OFF);
    }
    osViSetSpecialFeatures(divot ? OS_VI_DIVOT_ON : OS_VI_DIVOT_OFF);
    osViSetSpecialFeatures(gamma ? OS_VI_GAMMA_ON : OS_VI_GAMMA_OFF);
}

s32 requestViFeatureChange(s32 arg0) {
    D_main_bss_80128E90 = arg0;
    return 1;
}

s32 beginSceneRenderFrame(s32 arg0) {
    D_main_bss_80128E94 = arg0;
    return 1;
}

void clearPendingViChanges(void) {
    D_main_bss_80128E90 = 0;
    D_main_bss_80128E94 = 0;
}

void applyPendingViChanges(void) {
    OSViMode *var_a0;

    if (D_main_bss_80128E94 & 1) {
        D_main_bss_8011A860[2] = 0;
    }
    if (D_main_bss_80128E94 & 8) {
        D_main_bss_8011A860[5] = 0;
    }
    if (D_main_bss_80128E90 & 1) {
        D_main_bss_8011A860[2] = 1;
    }
    if (D_main_bss_80128E90 & 8) {
        D_main_bss_8011A860[5] = 1;
    }
    if ((D_main_bss_80128E94 | D_main_bss_80128E90) & 9) {
        if ((D_main_bss_8011A860[5] == 0) || (D_main_bss_8011A860[4] != 0)) {
            if (D_main_bss_8011A860[2] == 0) {
                var_a0 = &D_main_bss_80128D50[1];
            } else {
                var_a0 = &D_main_bss_80128D50[0];
            }
        } else {
            if (D_main_bss_8011A860[2] != 0) {
                var_a0 = &D_main_bss_80128D50[2];
            } else {
                var_a0 = &D_main_bss_80128D50[3];
            }
        }
        osViSetMode(var_a0);
        if (!((D_main_bss_80128E90 | D_main_bss_80128E94) & 2)) {
            if (D_main_bss_8011A860[8] != 0) {
                osViSetSpecialFeatures(OS_VI_GAMMA_ON);
            } else {
                osViSetSpecialFeatures(OS_VI_GAMMA_OFF);
            }
        }
        if (!((D_main_bss_80128E90 | D_main_bss_80128E94) & 4)) {
            if (D_main_bss_8011A860[6] != 0) {
                osViSetSpecialFeatures(OS_VI_DITHER_FILTER_ON);
            } else {
                osViSetSpecialFeatures(OS_VI_DITHER_FILTER_OFF);
            }
        }
        if (!((D_main_bss_80128E90 | D_main_bss_80128E94) & 0x10)) {
            if (D_main_bss_8011A860[7] != 0) {
                osViSetSpecialFeatures(OS_VI_DIVOT_ON);
            } else {
                osViSetSpecialFeatures(OS_VI_DIVOT_OFF);
            }
        }
    }
    if (D_main_bss_80128E94 & 2) {
        osViSetSpecialFeatures(OS_VI_GAMMA_OFF);
        D_main_bss_8011A860[8] = 0;
    }
    if (D_main_bss_80128E94 & 4) {
        osViSetSpecialFeatures(OS_VI_DITHER_FILTER_OFF);
        D_main_bss_8011A860[6] = 0;
    }
    if (D_main_bss_80128E94 & 0x10) {
        osViSetSpecialFeatures(OS_VI_DIVOT_OFF);
        D_main_bss_8011A860[7] = 0;
    }
    if (D_main_bss_80128E90 & 2) {
        osViSetSpecialFeatures(OS_VI_GAMMA_ON);
        D_main_bss_8011A860[8] = 1;
    }
    if (D_main_bss_80128E90 & 4) {
        osViSetSpecialFeatures(OS_VI_DITHER_FILTER_ON);
        D_main_bss_8011A860[6] = 1;
    }
    if (D_main_bss_80128E90 & 0x10) {
        osViSetSpecialFeatures(OS_VI_DIVOT_ON);
        D_main_bss_8011A860[7] = 1;
    }
    D_main_bss_80128E94 = 0;
    D_main_bss_80128E90 = 0;
}

void swapBufferWithViMode(void) {
    OSViMode *mode = D_main_bss_80128D50;
    u16 *vs;

    if ((D_main_bss_8011A860[5] == 0) || (D_main_bss_8011A860[4] != 0)) {
        if (D_main_bss_8011A860[2] == 0) {
            mode += 1;
        }
    } else if (D_main_bss_8011A860[2] != 0) {
        mode += 2;
    } else {
        mode += 3;
    }
    D_main_bss_80128C90.mode = *mode;
    /* both fields: low half of vStart = high half (vs walks one OSViFieldRegs at a time) */
    vs = D_main_bss_80128C90.half + VI_VSTART0_HI;
    vs[1] = vs[0];
    vs += VI_FLDREGS_HALVES;
    vs[1] = vs[0];
    osViSetMode(&D_main_bss_80128C90.mode);
}

void selectAndApplyViMode(void) {
    OSViMode *mode = D_main_bss_80128D50;
    OSViMode *vm = &D_main_bss_80128C90.mode; /* needed to match: taken before the branches, so cse
                                                 does not rebuild it from a vStart field address */

    if ((D_main_bss_8011A860[5] == 0) || (D_main_bss_8011A860[4] != 0)) {
        if (D_main_bss_8011A860[2] == 0) {
            mode += 1;
        }
    } else if (D_main_bss_8011A860[2] != 0) {
        mode += 2;
    } else {
        mode += 3;
    }
    D_main_bss_80128C90.mode = *mode;
    D_main_bss_80128C90.half[VI_VSTART0_LO] = D_main_bss_80128C90.half[VI_VSTART0_HI];
    D_main_bss_80128C90.half[VI_VSTART1_LO] = D_main_bss_80128C90.half[VI_VSTART1_HI];
    osViSetMode(vm);
    waitOnVideoQueue();
}

s32 computeFramebufferByteSize(void) {
    s32 ret;
    if (D_main_bss_8011A848 < 0x18) {
        ret = D_main_bss_8011A838 * D_main_bss_8011A83C * 2;
    } else {
        ret = D_main_bss_8011A838 * D_main_bss_8011A83C * 4;
    }
    return ret;
}

void readBufferSwapState(s32 *arg0, s32 *arg1, s32 *arg2) {
    if (D_main_bss_80128E98.lastShownTime == -1) {
        *arg0 = 0;
        *arg1 = 0;
        *arg2 = 0;
    } else {
        *arg1 = D_main_bss_80128E98.lastShownTime;
        *arg2 = D_main_bss_80128E98.lastDpTime;
        *arg0 = D_main_bss_80128E98.lastFrameId;
    }
}

void bufferArbiterProducerMark(void) {
    s32 i;
    s32 j;
    u32 t;

    osRecvMesg(&D_main_bss_80128D10, NULL, 1);
    for (i = 0; i < D_main_bss_80128E98.count; i++) {
        if (D_main_bss_80128E98.state[i] == 2) {
            /* needed to match: D34 read twice, so the store-flag form is made after cse */
            t = (D_main_bss_80128D34 == (u32)-1) ? 0 : D_main_bss_80128D34;
            D_main_bss_80128E98.dpTime[i] = t;
            for (j = 0; j < D_main_bss_80128E98.count; j++) {
                if (D_main_bss_80128E98.state[j] == 4) {
                    D_main_bss_80128E98.state[i] = 3;
                    D_main_bss_80128E98.age[i] = 0;
                    goto end;
                }
            }
            for (j = 0; j < D_main_bss_80128E98.count; j++) {
                if (D_main_bss_80128E98.state[j] == 5) {
                    if (D_main_bss_80128E98.shownRetraces < D_main_bss_80128E98.minRetraces - 1) {
                        D_main_bss_80128E98.state[i] = 3;
                        D_main_bss_80128E98.age[i] = 0;
                        goto end;
                    }
                    break;
                }
            }
            osViSwapBuffer((void *)D_main_bss_80128E98.fb[i]);
            D_main_bss_80128E98.state[i] = 4;
            break;
        }
    }
end:
    osSendMesg(&D_main_bss_80128D10, NULL, 0);
}

inline void waitOnVideoQueue(void) {
    D_main_80037808 = 1;
    osRecvMesg(&D_main_bss_80128CF0, NULL, 1);
    D_main_80037808 = 0;
    osYieldThread();
}

void bufferArbiterMarkSlotReady(void) {
    s32 i;

    for (i = 0; i < D_main_bss_80128E98.count; i++) {
        if (D_main_bss_80128E98.state[i] == 1) {
            D_main_bss_80128E98.state[i] = 2;
            return;
        }
    }
}

s32 bufferArbiterAllocSlot(u8 mode) {
    s32 i;
    u8 first = 1;
    s32 ret;

    while (1) {
        for (i = 0; i < D_main_bss_80128E98.count; i++) {
            if (D_main_bss_80128E98.state[i] == 0) {
                D_main_bss_80128E98.state[i] = 1;
                D_main_bss_80128E98.frameId[i] = D_main_bss_8011A870.frameCounter;
                clearFrameReadyFlag();
                ret = D_main_bss_80128E98.fb[i];
                goto out;
            }
        }
        if (mode == 1) {
            ret = 0;
            goto out;
        }
        switch (mode) {
            case 0:
                waitOnVideoQueue();
                break;
            case 2:
                if (!first) {
                    D_main_80037808 = 0;
                    osYieldThread();
                }
                D_main_80037808 = 1;
                osRecvMesg(&D_main_bss_80128CF0, NULL, 1);
                break;
        }
        first = 0;
    }
out:
    return ret;
}

s32 acquireFreeBufferSlot(void) {
    s32 i;

    while (1) {
        for (i = 0; i < D_main_bss_80128E98.count; i++) {
            if (D_main_bss_80128E98.state[i] == 0) {
                return D_main_bss_80128E98.fb[i];
            }
        }
        waitOnVideoQueue();
    }
}

/* needed to match: the data_ptr store must come first so cse derives &gspTask as (&data_ptr - 0x30). */
void postSwapRdpReset(void) {
    volatile u8 *flag = &D_main_bss_8011A8C8.rdpResetPending;
    s32 slot;
    u8 *msg;

    if (*flag != 0) {
        slot = bufferArbiterAllocSlot(1);
        if (slot != 0) {
            *flag = 0;
            emitCombinerStateAndPatch(slot, D_main_bss_80128D2C ^ 1);
            computeFrameDeltaTime();
            osWritebackDCacheAll();
            gspTask.t.data_ptr = D_main_bss_8011A4C0 - 1;
            gspTask.t.data_size = 0;
            gspTask.t.ucode_boot = (u64 *)rspbootTextStart;
            gspTask.t.ucode_boot_size = rspbootTextEnd - rspbootTextStart;
            gspTask.t.ucode = (u64 *)D_main_800377C0;
            gspTask.t.ucode_data = (u64 *)D_main_800377C4;
            osDpSetStatus(0x1C0);
            msg = &D_main_80128CE0;
            D_main_bss_8011A870.sched.sched.gfxSent = 1;
            D_main_bss_8011A870.sched.sched.dpNotify = 1;
            *msg = 1;
            D_main_bss_80128CE4 = &gspTask;
            osSendMesg(&D_main_8011A420, (OSMesg)msg, 0);
        }
    }
}

void setPostSwapPendingFlags(void) {
    D_main_bss_8011A8C8.rdpResetPending = 1;
    D_main_bss_8011A8C8.ackPending = 1;
}

void waitForPostSwapAck(void) {
    if (D_main_bss_8011A8C8.ackPending != 0) {
        if (D_main_bss_8011A8C8.rdpResetPending != 0) {
            do {
                waitOnVideoQueue();
            } while (*(volatile u8 *)&D_main_bss_8011A8C8.rdpResetPending != 0);
        }
        D_main_bss_8011A8C8.ackPending = 0;
    }
}

void clearPostSwapPendingFlags(void) {
    D_main_bss_8011A8C8.rdpResetPending = 0;
    D_main_bss_8011A8C8.ackPending = 0;
}

void setGfxTaskYieldParams(s32 arg0, s32 arg1) {
    D_main_800377C0 = arg0;
    D_main_800377C4 = arg1;
}

void dpInterruptHandlerThread(void) {
    osCreateMesgQueue(&D_main_bss_8011A408, &D_main_bss_8011A830, 1);
    osSetEventMesg(OS_EVENT_DP, &D_main_bss_8011A408, NULL);
    osCreateMesgQueue(&D_main_8011A7E8, &D_main_bss_8011DC64, 1);
    while (1) {
        osRecvMesg(&D_main_bss_8011A408, NULL, 1);
        D_main_bss_80128D34 = (u32)osGetTime() - D_main_bss_80128D30;
        D_main_bss_80128EDC = getTimeSinceLastFrame();
        if (D_main_bss_8011A870.sched.sched.dpNotify != 0) {
            osSendMesg(&D_main_8011A7E8, NULL, 0);
        }
        D_main_bss_8011A870.sched.sched.dpDone = 0;
    }
}


INCLUDE_ASM("asm/nonmatchings/main/video_scheduler", fake_func_8001C3FC);

/* Garbage word in the rodata alignment padding after the last literal. */
__asm__(".section .rodata\n.word 0x22257322\n.section .text\n");
