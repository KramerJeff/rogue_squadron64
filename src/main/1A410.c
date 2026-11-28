#include "common.h"

#include "main/bss_801128E0.h"
#include "main/1A410.h"

// Interim Data externs
// These may not be placed correctly in this file, they may belong in 08510.c instead
extern volatile s8 D_main_80037808;
extern u8 D_main_bss_8011A8C8;
extern u8 D_main_bss_8011A8C9;
extern s32 D_main_800377C0;
extern s32 D_main_800377C4;

extern u8 D_main_bss_80128EAA[];
extern u8 D_main_bss_80128EAD;
extern u8 D_main_bss_80128EAE;
extern u8 D_main_bss_80128EAF;
extern s16 D_main_bss_80128EA4[];
extern u32 D_main_bss_80128E98[];
extern u32 D_main_bss_80128EC0[];
extern u32 D_main_bss_80128ECC[];
extern u32 D_main_bss_8011A890;
extern OSMesgQueue D_main_bss_8011A408;
extern OSMesg D_main_bss_8011A830;
extern OSMesgQueue D_main_8011A7E8;
extern OSMesg D_main_bss_8011DC64;
extern u8 D_main_bss_8011A89B;
extern u8 D_main_bss_8011A89D;
extern u8 D_main_bss_8011A89E;
extern u32 D_main_bss_80128D30;
extern u64 *D_main_bss_8011A4C0;
extern u8 D_main_80128CE0;
/* The arbiter variables 0x80128E98..0x80128ED8 are one struct in the original, which splat split into
   per-address symbols.  A field access through a struct-typed alias goes through memory_address (a
   separate address pseudo, as the original's arb.field did), and addressing fields as constant offsets
   from one symbol lets cse derive them from one register the way the target does. */
extern struct { u8 v; } D_EAD_s __asm__("D_main_bss_80128EAD");
extern struct { u8 eae; u8 eaf; } D_EAE_s __asm__("D_main_bss_80128EAE");
#define ARB_COUNT (D_EAD_s.v)
#define ARB_STATE(i) (((u8 *)&D_EAD_s)[(i) - 3])
#define ARB_EA4(i) (((s16 *)((u8 *)&D_EAD_s - 9))[i])
#define ARB_ECC(i) (((u32 *)((u8 *)&D_EAD_s + 0x1F))[i])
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
void computeFrameDeltaTime(void);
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
extern struct { u16 v[3]; } D_EA4_s __asm__("D_main_bss_80128EA4");
extern struct { u32 v; } D_ECC_s __asm__("D_main_bss_80128ECC");
extern volatile u8 D_D2C_vi __asm__("D_main_bss_80128D2C");

INCLUDE_ASM("asm/nonmatchings/main/1A410", viRetraceHandlerThread);

#if 0
// NON_MATCHING: score 2 - sched only: target computes the E98 index (sll v0,a1,2) before the EAA[best]=4 store; do-while fences, volatile, index temps and two permuter runs did not fix it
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
        D_D2C_vi = osViGetCurrentField();
        now = osGetTime();
        applyPendingViChanges();
        osRecvMesg(&D_main_bss_80128D10, NULL, 1);
        D_main_bss_80128ED8 = now;
        D_EAE_s.eae++;
        i = 0;
        if (i < ((u8 *)&D_EAE_s)[-1]) {
            do {
                if (((u8 *)&D_ECC_s - 0x22)[i] == 4) {
                    for (j = 0; j < D_main_bss_80128EAD; j++) {
                        if (D_main_bss_80128EAA[j] == 5) {
                            D_main_bss_80128EAA[j] = 0;
                            *(u32 *)((u8 *)&D_EAE_s + 6) = (u32)osGetTime() - *(u32 *)((u8 *)&D_EAE_s + 2);
                            *(u32 *)((u8 *)&D_EAE_s + 0xE) = D_main_bss_80128EC0[i];
                            *(u32 *)((u8 *)&D_EAE_s + 0xA) = (&D_ECC_s)[i].v;
                            break;
                        }
                    }
                    ((u8 *)&D_ECC_s - 0x22)[i] = 5;
                    D_EAE_s.eae = 0;
                    *(u32 *)((u8 *)&D_EAE_s + 2) = osGetTime();
                }
                i++;
            } while (i < D_main_bss_80128EAD);
        }
        best = -1;
        i = 0;
        if (i < D_main_bss_80128EAD) {
            do {
                if (D_main_bss_80128EAA[i] == 3) {
                    age = ++D_EA4_s.v[i];
                    if (best == -1 || D_EA4_s.v[best] < age) {
                        best = i;
                    }
                }
                i++;
            } while (i < ((u8 *)&D_EA4_s)[9]);
        }
        if (best != -1) {
            for (j = 0; j < D_EAD_s.v; j++) {
                if (D_main_bss_80128EAA[j] == 5) {
                    if (D_EAE_s.eae < D_EAE_s.eaf - 1) {
                        goto skip;
                    }
                    break;
                }
            }
            do {
                D_main_bss_80128EAA[best] = 4;
            } while (0);
            osViSwapBuffer((void *)D_main_bss_80128E98[best]);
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
#endif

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
extern volatile struct {
    u8 busy;
    u8 dp;
    u8 b89E;
    u8 yield;
    u8 audio;
} D_89C_s __asm__("D_main_bss_8011A89C");
extern volatile u8 D_89C_v __asm__("D_main_bss_8011A89C");
extern volatile u8 D_89F_v __asm__("D_main_bss_8011A89F");
extern volatile u8 D_8A0_v __asm__("D_main_bss_8011A8A0");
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
    D_8A0_v = 0;
    D_main_bss_80128D34 = -1;
    while (1) {
        osRecvMesg(&D_main_8011A420, (OSMesg *)&msg, 1);
        switch (msg->type) {
            case 1:
                if (D_89C_s.busy == 0 && D_89C_s.audio == 0) {
                    D_main_bss_80128D44 = 1;
                    D_main_bss_80128D38 = msg->task;
                    D_89C_s.busy = 1;
                    D_main_bss_80128C78 = getTimeLow32();
                    osSpTaskLoad(D_main_bss_80128D38);
                    osSpTaskStartGo(D_main_bss_80128D38);
                    D_main_bss_80128D30 = osGetTime();
                } else {
                    D_main_bss_80128D3C = msg->task;
                }
                break;
            case 2:
                if (D_89C_s.audio == 0) {
                    D_89C_s.audio = 1;
                    if (D_89C_s.busy != 0) {
                        osSpTaskYield();
                        D_main_bss_80128D40 = msg->task;
                    } else {
                        D_89F_v = 2;
                        D_89C_s.busy = 1;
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
                        D_89F_v = 0;
                    } else {
                        D_89F_v = 1;
                    }
                    break;
                }
                if (D_89C_s.yield == 1) {
                    D_8A0_v = 0;
                    osSendMesg(&D_main_bss_8011A800, NULL, 1);
                    osSpTaskLoad(D_main_bss_80128D38);
                    osSpTaskStartGo(D_main_bss_80128D38);
                    D_89C_s.yield = 0;
                    break;
                }
                if (D_89C_s.yield == 0) {
                    if (D_main_bss_80128D44 != 0) {
                        D_main_bss_80128EE0 = getTimeLow32() - D_main_bss_80128C78;
                        D_main_bss_80128D44 = 0;
                        osSendMesg(&D_main_bss_8011A818, NULL, 0);
                    }
                    if (D_89C_s.audio != 0) {
                        D_89C_s.audio = 0;
                        osSendMesg(&D_main_bss_8011A800, NULL, 0);
                    }
                } else {
                    D_8A0_v = 0;
                    osSendMesg(&D_main_bss_8011A800, NULL, 0);
                    D_89C_s.yield = 0;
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
                    D_89C_v = 0;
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

extern u8 D_main_bss_8011A862;
extern u8 D_main_bss_8011A864;
extern u8 D_main_bss_8011A865;
extern u16 D_main_bss_80128CC0;
extern u16 D_main_bss_80128CC2;
extern u16 D_main_bss_80128CD4;
extern u16 D_main_bss_80128CD6;

void swapBufferWithViMode(void) {
    OSViMode *mode = D_main_bss_80128D50;
    u16 *vs;

    if ((D_main_bss_8011A865 == 0) || (D_main_bss_8011A864 != 0)) {
        if (D_main_bss_8011A862 == 0) {
            mode += 1;
        }
    } else if (D_main_bss_8011A862 != 0) {
        mode += 2;
    } else {
        mode += 3;
    }
    D_main_bss_80128C90 = *mode;
    vs = &D_main_bss_80128CC0;
    D_main_bss_80128CC2 = *vs;
    vs += 10;
    D_main_bss_80128CD6 = *vs;
    osViSetMode((OSViMode *)(vs - 0x22));
}

void selectAndApplyViMode(void) {
    OSViMode *mode = D_main_bss_80128D50;

    if ((D_main_bss_8011A865 == 0) || (D_main_bss_8011A864 != 0)) {
        if (D_main_bss_8011A862 == 0) {
            mode += 1;
        }
    } else if (D_main_bss_8011A862 != 0) {
        mode += 2;
    } else {
        mode += 3;
    }
    D_main_bss_80128C90 = *mode;
    D_main_bss_80128CC2 = D_main_bss_80128CC0;
    D_main_bss_80128CD6 = D_main_bss_80128CD4;
    osViSetMode(&D_main_bss_80128C90);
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
    if (D_main_bss_80128EB4 == -1) {
        *arg0 = 0;
        *arg1 = 0;
        *arg2 = 0;
    } else {
        *arg1 = D_main_bss_80128EB4;
        *arg2 = D_main_bss_80128EB8;
        *arg0 = D_main_bss_80128EBC;
    }
}

void bufferArbiterProducerMark(void) {
    s32 i;
    s32 j;
    u32 t;

    osRecvMesg(&D_main_bss_80128D10, NULL, 1);
    for (i = 0; i < ARB_COUNT; i++) {
        if (ARB_STATE(i) == 2) {
            /* needed to match: D34 read twice, so the store-flag form is made after cse */
            t = (D_main_bss_80128D34 == (u32)-1) ? 0 : D_main_bss_80128D34;
            ARB_ECC(i) = t;
            for (j = 0; j < ARB_COUNT; j++) {
                if (D_main_bss_80128EAA[j] == 4) {
                    ARB_STATE(i) = 3;
                    ARB_EA4(i) = 0;
                    goto end;
                }
            }
            /* needed to match: plain-symbol guard, loop test addressed off EAE (gives a1 = a0 - 1) */
            j = 0;
            if (j < D_main_bss_80128EAD) {
                do {
                    if (D_main_bss_80128EAA[j] == 5) {
                        if (D_EAE_s.eae < D_EAE_s.eaf - 1) {
                            ARB_STATE(i) = 3;
                            ARB_EA4(i) = 0;
                            goto end;
                        }
                        break;
                    }
                    j++;
                } while (j < ((u8 *)&D_EAE_s)[-1]);
            }
            osViSwapBuffer((void *)D_main_bss_80128E98[i]);
            ARB_STATE(i) = 4;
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
    u8 *cnt = &D_main_bss_80128EAD;
    u8 *arr;
    s32 i;

    i = 0;
    if (i < *cnt) {
        u8 *p = cnt;
        do {
            arr = p - 3;
            if (arr[i] == 1) {
                arr[i] = 2;
                return;
            }
            i++;
        } while (i < *p);
    }
}

s32 bufferArbiterAllocSlot(u8 mode) {
    s32 i;
    u8 first = 1;
    u32 *base = D_main_bss_80128EC0;
    u32 *fbs = base - 10;
    s32 ret;

    while (1) {
        for (i = 0; i < D_main_bss_80128EAD; i++) {
            if (D_main_bss_80128EAA[i] == 0) {
                D_main_bss_80128EAA[i] = 1;
                base[i] = D_main_bss_8011A890;
                clearFrameReadyFlag();
                ret = fbs[i];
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

/* needed to match: the struct-typed alias D_EAD_s keeps cse2 from reusing the loop guard's load of the count */
s32 acquireFreeBufferSlot(void) {
    s32 i;

    while (1) {
        for (i = 0; i < D_EAD_s.v; i++) {
            if (D_main_bss_80128EAA[i] == 0) {
                return D_main_bss_80128E98[i];
            }
        }
        waitOnVideoQueue();
    }
}

/* needed to match: the flag, the frame index and the 89D/89E flags are volatile in the original; the
   volatile references keep reorg from filling the beqz/jal delay slots and keep the flag store ahead of
   the frame index load.  The data_ptr store must come first so cse derives &gspTask as (&data_ptr - 0x30). */
extern volatile u8 D_89E_v __asm__("D_main_bss_8011A89E");
extern volatile u8 D_89D_v __asm__("D_main_bss_8011A89D");
extern volatile u8 D_D2C_v __asm__("D_main_bss_80128D2C");
void postSwapRdpReset(void) {
    volatile u8 *flag = &D_main_bss_8011A8C8;
    s32 slot;
    u8 *msg;

    if (*flag != 0) {
        slot = bufferArbiterAllocSlot(1);
        if (slot != 0) {
            *flag = 0;
            emitCombinerStateAndPatch(slot, D_D2C_v ^ 1);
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
            D_89E_v = 1;
            D_89D_v = 1;
            *msg = 1;
            D_main_bss_80128CE4 = &gspTask;
            osSendMesg(&D_main_8011A420, (OSMesg)msg, 0);
        }
    }
}

void setPostSwapPendingFlags(void) {
    D_main_bss_8011A8C8 = 1;
    D_main_bss_8011A8C9 = 1;
}

void waitForPostSwapAck(void) {
    u8 *q;
    s32 one; /* needed to match: one shared pseudo for the constant 1 */
    u8 *p = &D_main_bss_8011A8C9;

    if (*p != 0) {
        if (D_main_bss_8011A8C8 != 0) {
            one = 1;
            q = p - one;
            do {
                D_main_80037808 = one;
                osRecvMesg(&D_main_bss_80128CF0, NULL, 1);
                D_main_80037808 = 0;
                osYieldThread();
            } while (*q != 0);
        }
        D_main_bss_8011A8C9 = 0;
    }
}

void clearPostSwapPendingFlags(void) {
    D_main_bss_8011A8C8 = 0;
    D_main_bss_8011A8C9 = 0;
}

void setGfxTaskYieldParams(s32 arg0, s32 arg1) {
    D_main_800377C0 = arg0;
    D_main_800377C4 = arg1;
}

void dpInterruptHandlerThread(void) {
    u8 *p;

    osCreateMesgQueue(&D_main_bss_8011A408, &D_main_bss_8011A830, 1);
    osSetEventMesg(OS_EVENT_DP, &D_main_bss_8011A408, NULL);
    osCreateMesgQueue(&D_main_8011A7E8, &D_main_bss_8011DC64, 1);
    p = &D_main_bss_8011A89D;
    while (1) {
        osRecvMesg(&D_main_bss_8011A408, NULL, 1);
        D_main_bss_80128D34 = (u32)osGetTime() - D_main_bss_80128D30;
        D_main_bss_80128EDC = getTimeSinceLastFrame();
        if (*p != 0) {
            osSendMesg(&D_main_8011A7E8, NULL, 0);
        }
        ((volatile u8 *)p)[-2] = 0;
    }
}

INCLUDE_RODATA("asm/nonmatchings/main/1A410", D_main_80000808);

INCLUDE_ASM("asm/nonmatchings/main/1A410", fake_func_8001C3FC);
