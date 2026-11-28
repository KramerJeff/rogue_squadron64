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

INCLUDE_ASM("asm/nonmatchings/main/1A410", viRetraceHandlerThread);

void yieldCurrentThread(void) {
    osYieldThread();
}

s32 getInactiveBufferIndex(void) {
    return D_main_bss_80128D2C ^ 1;
}

INCLUDE_ASM("asm/nonmatchings/main/1A410", spTaskSchedulerThread);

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

INCLUDE_ASM("asm/nonmatchings/main/1A410", bufferArbiterProducerMark);

#if 0
// NON_MATCHING: score 51 - struct-in-disguise: pointer givs right, but -1 compare (xor/sltu/negu/and), inner-loop count pointers and outer loop condition differ
void bufferArbiterProducerMark(void) {
    u8 *cnt;
    u8 *e;
    u8 *st;
    s16 *ea4;
    u32 *ecc;
    s32 i;
    s32 j;
    u32 t;

    osRecvMesg(&D_main_bss_80128D10, NULL, 1);
    cnt = &D_main_bss_80128EAD;
    for (i = 0; i < *cnt; i++) {
        st = cnt - 3;
        ea4 = (s16 *)(cnt - 9);
        ecc = (u32 *)(cnt + 0x1F);
        if (st[i] == 2) {
            t = D_main_bss_80128D34;
            ecc[i] = t & -(t != (u32)-1);
            for (j = 0; j < ((u8 *)ecc)[-0x1F]; j++) {
                if (D_main_bss_80128EAA[j] == 4) {
                    st[i] = 3;
                    ea4[i] = 0;
                    goto end;
                }
            }
            e = &D_main_bss_80128EAE;
            for (j = 0; j < D_main_bss_80128EAD; j++) {
                if (D_main_bss_80128EAA[j] == 5) {
                    if (e[0] < e[1] - 1) {
                        st[i] = 3;
                        ea4[i] = 0;
                        goto end;
                    }
                    break;
                }
            }
            osViSwapBuffer((void *)D_main_bss_80128E98[i]);
            st[i] = 4;
            break;
        }
    }
end:
    osSendMesg(&D_main_bss_80128D10, NULL, 0);
}
#endif

inline void waitOnVideoQueue(void) {
    D_main_80037808 = 1;
    osRecvMesg(&D_main_bss_80128CF0, NULL, 1);
    D_main_80037808 = 0;
    osYieldThread();
}

INCLUDE_ASM("asm/nonmatchings/main/1A410", bufferArbiterMarkSlotReady);

#if 0
// NON_MATCHING: score 6 - missing 'move a1,v1' copy of the count pointer before the giv init (original was struct-based)
void bufferArbiterMarkSlotReady(void) {
    u8 *cnt = &D_main_bss_80128EAD;
    u8 *arr;
    s32 i;

    for (i = 0; i < *cnt; i++) {
        arr = cnt;
        arr -= 3;
        if (arr[i] == 1) {
            arr[i] = 2;
            return;
        }
    }
}
#endif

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

INCLUDE_ASM("asm/nonmatchings/main/1A410", acquireFreeBufferSlot);

#if 0
// NON_MATCHING: score 3 - target reloads D_main_bss_80128EAD into a0 after the loop guard; ours reuses v0 (move a0,v0)
s32 acquireFreeBufferSlot(void) {
    s32 i;

    while (1) {
        for (i = 0; i < D_main_bss_80128EAD; i++) {
            if (D_main_bss_80128EAA[i] == 0) {
                return D_main_bss_80128E98[i];
            }
        }
        waitOnVideoQueue();
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/1A410", postSwapRdpReset);

#if 0
// NON_MATCHING: score 37 - target keeps &gspTask.t.data_ptr in s0 and derives &gspTask as s0-0x30; ours folds to absolute addresses, store order differs
void postSwapRdpReset(void) {
    u8 *flag = &D_main_bss_8011A8C8;
    s32 slot;
    RsOSTask *task;
    u64 **dp;
    u8 *msg;

    if (*flag != 0) {
        slot = bufferArbiterAllocSlot(1);
        if (slot != 0) {
            *flag = 0;
            emitCombinerStateAndPatch(slot, D_main_bss_80128D2C ^ 1);
            computeFrameDeltaTime();
            osWritebackDCacheAll();
            task = &gspTask;
            task->t.ucode_boot = (u64 *)rspbootTextStart;
            task->t.ucode_boot_size = findModelAnimKeyframeByPhase - rspbootTextStart;
            dp = &task->t.data_ptr;
            *dp = D_main_bss_8011A4C0 - 1;
            task->t.data_size = 0;
            task->t.ucode = (u64 *)D_main_800377C0;
            task->t.ucode_data = (u64 *)D_main_800377C4;
            osDpSetStatus(0x1C0);
            msg = &D_main_80128CE0;
            D_main_bss_8011A89E = 1;
            D_main_bss_8011A89D = 1;
            *msg = 1;
            D_main_bss_80128CE4 = task;
            osSendMesg(&D_main_8011A420, (OSMesg)msg, 0);
        }
    }
}
#endif

void setPostSwapPendingFlags(void) {
    D_main_bss_8011A8C8 = 1;
    D_main_bss_8011A8C9 = 1;
}

INCLUDE_ASM("asm/nonmatchings/main/1A410", waitForPostSwapAck);

#if 0
// NON_MATCHING: score 4 - regalloc: s0/s1 swapped between the q pointer and the hoisted constant 1
void waitForPostSwapAck(void) {
    u8 *q;
    u8 *p = &D_main_bss_8011A8C9;

    if (*p != 0) {
        if (D_main_bss_8011A8C8 != 0) {
            q = p - 1;
            do {
                D_main_80037808 = 1;
                osRecvMesg(&D_main_bss_80128CF0, NULL, 1);
                D_main_80037808 = 0;
                osYieldThread();
            } while (*q != 0);
        }
        D_main_bss_8011A8C9 = 0;
    }
}
#endif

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
