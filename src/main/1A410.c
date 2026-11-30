#include "common.h"

#include "main/bss_801128E0.h"
#include "main/1A410.h"
#include "main/08510.h"

// Interim Data externs
// These may not be placed correctly in this file, they may belong in 08510.c instead
extern volatile s8 D_main_80037808;
extern s32 D_main_800377C0;
extern s32 D_main_800377C4;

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
extern FbArbiter D_main_bss_80128E98;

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
extern SpSchedFlags D_main_bss_8011A89B;

/* Post-swap flags, 0x8011A8C8, set together by setPostSwapPendingFlags.  The VI thread clears
   rdpResetPending, so the two functions that wait on it read it with a volatile access; the plain
   set/clear stores show the field itself is not volatile. */
typedef struct {
    /* 0x0 */ u8 rdpResetPending; /* postSwapRdpReset still has to send the gfx task */
    /* 0x1 */ u8 ackPending;      /* waitForPostSwapAck still has to wait for it */
} PostSwapFlags;
extern PostSwapFlags D_main_bss_8011A8C8;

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
extern ViModeCopy D_main_bss_80128C90;

extern u32 D_main_bss_8011A890;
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
extern u8 findModelAnimKeyframeByPhase[];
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
        cb = D_main_bss_8011A8A4;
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
    D_main_bss_8011A89B.audioActive = 0;
    D_main_bss_80128D34 = -1;
    while (1) {
        osRecvMesg(&D_main_8011A420, (OSMesg *)&msg, 1);
        switch (msg->type) {
            case 1:
                if (D_main_bss_8011A89B.rspBusy == 0 && D_main_bss_8011A89B.audioActive == 0) {
                    D_main_bss_80128D44 = 1;
                    D_main_bss_80128D38 = msg->task;
                    D_main_bss_8011A89B.rspBusy = 1;
                    D_main_bss_80128C78 = getTimeLow32();
                    osSpTaskLoad(D_main_bss_80128D38);
                    osSpTaskStartGo(D_main_bss_80128D38);
                    D_main_bss_80128D30 = osGetTime();
                } else {
                    D_main_bss_80128D3C = msg->task;
                }
                break;
            case 2:
                if (D_main_bss_8011A89B.audioActive == 0) {
                    D_main_bss_8011A89B.audioActive = 1;
                    if (D_main_bss_8011A89B.rspBusy != 0) {
                        osSpTaskYield();
                        D_main_bss_80128D40 = msg->task;
                    } else {
                        D_main_bss_8011A89B.yieldState = 2;
                        D_main_bss_8011A89B.rspBusy = 1;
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
                        D_main_bss_8011A89B.yieldState = 0;
                    } else {
                        D_main_bss_8011A89B.yieldState = 1;
                    }
                    break;
                }
                if (D_main_bss_8011A89B.yieldState == 1) {
                    D_main_bss_8011A89B.audioActive = 0;
                    osSendMesg(&D_main_bss_8011A800, NULL, 1);
                    osSpTaskLoad(D_main_bss_80128D38);
                    osSpTaskStartGo(D_main_bss_80128D38);
                    D_main_bss_8011A89B.yieldState = 0;
                    break;
                }
                if (D_main_bss_8011A89B.yieldState == 0) {
                    if (D_main_bss_80128D44 != 0) {
                        D_main_bss_80128EE0 = getTimeLow32() - D_main_bss_80128C78;
                        D_main_bss_80128D44 = 0;
                        osSendMesg(&D_main_bss_8011A818, NULL, 0);
                    }
                    if (D_main_bss_8011A89B.audioActive != 0) {
                        D_main_bss_8011A89B.audioActive = 0;
                        osSendMesg(&D_main_bss_8011A800, NULL, 0);
                    }
                } else {
                    D_main_bss_8011A89B.audioActive = 0;
                    osSendMesg(&D_main_bss_8011A800, NULL, 0);
                    D_main_bss_8011A89B.yieldState = 0;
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
                    D_main_bss_8011A89B.rspBusy = 0;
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

INCLUDE_ASM("asm/nonmatchings/main/1A410", initVideoSubsystem);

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
                D_main_bss_80128E98.frameId[i] = D_main_bss_8011A890;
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
            gspTask.t.ucode_boot_size = findModelAnimKeyframeByPhase - rspbootTextStart;
            gspTask.t.ucode = (u64 *)D_main_800377C0;
            gspTask.t.ucode_data = (u64 *)D_main_800377C4;
            osDpSetStatus(0x1C0);
            msg = &D_main_80128CE0;
            D_main_bss_8011A89B.gfxSent = 1;
            D_main_bss_8011A89B.dpNotify = 1;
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
        if (D_main_bss_8011A89B.dpNotify != 0) {
            osSendMesg(&D_main_8011A7E8, NULL, 0);
        }
        D_main_bss_8011A89B.dpDone = 0;
    }
}

INCLUDE_RODATA("asm/nonmatchings/main/1A410", D_main_80000808);

INCLUDE_ASM("asm/nonmatchings/main/1A410", fake_func_8001C3FC);
