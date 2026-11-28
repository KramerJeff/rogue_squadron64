#include "common.h"

#include "main/84830.h"
#include "main/94F50.h"

// Interim BSS externs

extern struct D_main_bss_801511C0_type D_main_bss_801511C0[0x100];
extern u32 D_main_bss_801499F0;
extern u32 D_main_bss_801499FC;
extern struct D_main_bss_80149A00_type  D_main_bss_80149A00[8];
extern struct D_main_bss_80149A00_type *D_main_bss_801529C0;
extern struct D_main_bss_801511C0_type *D_main_bss_801529C4;

struct SongSlotU8View {
    u8 v;
    u8 pad[0xEF7];
};
struct SongSlotU32View {
    u32 v;
    u8 pad[0xEF4];
};
struct SongSlotArrView {
    u8 v[0x40];
    u8 pad[0xEB8];
};
extern struct SongSlotU8View D_main_bss_8014A8C1[];
extern struct SongSlotU8View D_main_bss_8014A8C4[];
extern struct SongSlotU8View D_main_bss_8014A8E0[];
extern struct SongSlotU8View D_main_bss_8014A8EE[];
extern struct SongSlotU32View D_main_bss_8014A8F0[];
extern struct SongSlotArrView D_main_bss_80149F28[];

static inline s32 findSongSlotByHandleAlt(u32 handle) {
    u32 i;

    for (i = 0; i < 8; i++) {
        if (D_main_bss_8014A8C1[i].v == 0 && D_main_bss_80149A00[i].unk000 == (handle & 0x7FFFFFFF)) {
            return i | (handle & 0x80000000);
        }
    }
    return -1;
}

extern struct SongSlotU8View D_main_bss_8014A8C0[];
s32 stopVoicesByHandle(s32 arg0);

static inline void releaseSongEvents(struct D_main_bss_80149A00_type *song) {
    struct D_main_bss_801511C0_type *ev;

    ev = song->unkE78[0];
    if (ev != NULL) {
        while (ev->unk00 != NULL) {
            ev = ev->unk00;
        }
        if (D_main_bss_801529C4 != NULL) {
            ev->unk00 = D_main_bss_801529C4;
            D_main_bss_801529C4->unk04 = ev;
        }
        D_main_bss_801529C4 = song->unkE78[0];
        song->unkE78[0] = NULL;
    }
    ev = song->unkE78[1];
    if (ev != NULL) {
        while (ev->unk00 != NULL) {
            ev = ev->unk00;
        }
        if (D_main_bss_801529C4 != NULL) {
            ev->unk00 = D_main_bss_801529C4;
            D_main_bss_801529C4->unk04 = ev;
        }
        D_main_bss_801529C4 = song->unkE78[1];
        song->unkE78[1] = NULL;
    }
}

INCLUDE_ASM("asm/nonmatchings/main/94F50", startSongSequence);

INCLUDE_ASM("asm/nonmatchings/main/94F50", stepActiveSongTracks);

s32 tickScheduledSongEvents(void) {
    s32 temp_v0_3;
    struct D_main_bss_801511C0_type *temp_s1;
    struct D_main_bss_801511C0_type *temp_v0;
    struct D_main_bss_801511C0_type *var_s0;

    var_s0 = D_main_bss_801529C0->unkE78[0];
    if (var_s0 == NULL) return 0;
    temp_v0 = var_s0;
    do {
        D_main_bss_801499FC += 1;
        temp_s1 = temp_v0->unk00;
        if ((temp_v0->unk14 + D_main_bss_801529C0->unk110[4]) >= temp_v0->unk0C) {
            flagVoiceChainForStop(temp_v0->unk08);
            if (temp_v0->unk00 != NULL) {
                temp_v0->unk00->unk04 = temp_v0->unk04;
            }
            if (temp_v0->unk04 != NULL) {
                temp_v0->unk04->unk00 = temp_v0->unk00;
            } else {
                D_main_bss_801529C0->unkE78[0] = temp_v0->unk00;
            }
            temp_v0->unk00 = D_main_bss_801529C0->unkE78[1];
            if (temp_v0->unk00 != NULL) {
                D_main_bss_801529C0->unkE78[1]->unk04 = temp_v0;
            }
            temp_v0->unk04 = NULL;
            D_main_bss_801529C0->unkE78[1] = temp_v0;
        } else {
            temp_v0_3 = temp_v0->unk10 + D_main_bss_801529C0->unk110[2];
            temp_v0->unk10 = temp_v0_3 & 0xFFFF;
            temp_v0->unk14 += (temp_v0_3 >> 0x10) + D_main_bss_801529C0->unk110[3];
        }
        temp_v0 = temp_s1;
    } while (temp_v0 != NULL);
    return 1;
}

void setChannelNoteCell(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
extern u8 D_main_bss_801529CB;

INCLUDE_ASM("asm/nonmatchings/main/94F50", stepSongPitchBendLanes);

#if 0
// NON_MATCHING: score 12 - the two done=1 exits are not merged into one block before the loop test (goto version merges but swaps s1/s2)
void stepSongPitchBendLanes(void) {
    s32 i;
    u8 done;
    u8 *p;
    u8 *q;
    s32 b0;
    s32 b1;
    u32 time;
    u32 end;
    s32 len;
    s32 delta;

    for (i = 0; i < 0x40; i++) {
        if (D_main_bss_801529C0->unk568[i].unk0C != NULL) {
            done = 0;
            do {
                p = D_main_bss_801529C0->unk568[i].unk0C;
                b0 = p[0];
                b1 = p[1];
                if ((b0 == 0x80) & (b1 == 0)) {
                    D_main_bss_801529C0->unk568[i].unk0C = NULL;
                    done = 1;
                    continue;
                }
                if (b0 & 0x80) {
                    time = b1 | ((b0 & 0x7F) << 8);
                    len = 2;
                } else {
                    time = b0 & 0xFF;
                    len = 1;
                }
                end = time + D_main_bss_801529C0->unk568[i].unk18;
                if ((u32) (D_main_bss_801529C0->unk568[i].unk04 + D_main_bss_801529C0->unk110[4]) < end) {
                    done = 1;
                    continue;
                }
                D_main_bss_801529C0->unk568[i].unk0C = (u8 *) D_main_bss_801529C0->unk568[i].unk0C + len;
                D_main_bss_801529C0->unk568[i].unk18 = end;
                q = D_main_bss_801529C0->unk568[i].unk0C;
                b0 = q[0];
                b1 = q[1];
                if (b0 & 0x80) {
                    delta = ((s32) ((b1 | ((b0 & 0x7F) << 8)) << 17)) >> 17;
                    D_main_bss_801529C0->unk568[i].unk0C = q + 2;
                } else {
                    delta = ((s32) (b0 << 25)) >> 25;
                    D_main_bss_801529C0->unk568[i].unk0C = q + 1;
                }
                D_main_bss_801529C0->unk568[i].unk14 += delta;
                setChannelNoteCell(0x80, D_main_bss_801529C0->unk568[i].unk20, D_main_bss_801529CB, (D_main_bss_801529C0->unk568[i].unk14 >> 7) & 0xFF);
                setChannelNoteCell(0x81, D_main_bss_801529C0->unk568[i].unk20, D_main_bss_801529CB, ((u8 *) &D_main_bss_801529C0->unk568[i].unk14)[1] & 0x7F);
            } while (!done);
        }
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/94F50", stepSongModulationLanes);

#if 0
// NON_MATCHING: score 26 - same done=1 block-merge issue as stepSongPitchBendLanes, plus a3/t0 regalloc of time/len
void stepSongModulationLanes(void) {
    s32 i;
    u8 done;
    u8 *p;
    u8 *q;
    s32 b0;
    s32 b1;
    s16 time;
    u32 end;
    s32 len;
    s32 delta;

    for (i = 0; i < 0x40; i++) {
        if (D_main_bss_801529C0->unk568[i].unk10 != NULL) {
            done = 0;
            do {
                p = D_main_bss_801529C0->unk568[i].unk10;
                b0 = p[0];
                b1 = p[1];
                if ((b0 == 0x80) & (b1 == 0)) {
                    D_main_bss_801529C0->unk568[i].unk10 = NULL;
                    done = 1;
                    continue;
                }
                if (b0 & 0x80) {
                    time = (b1 | ((b0 & 0x7F) << 8));
                    len = 2;
                } else {
                    time = b0 & 0xFF;
                    len = 1;
                }
                end = time + D_main_bss_801529C0->unk568[i].unk1C;
                if ((u32) (D_main_bss_801529C0->unk568[i].unk04 + D_main_bss_801529C0->unk110[4]) < end) {
                    done = 1;
                    continue;
                }
                D_main_bss_801529C0->unk568[i].unk10 = (u8 *) D_main_bss_801529C0->unk568[i].unk10 + len;
                D_main_bss_801529C0->unk568[i].unk1C = end;
                q = D_main_bss_801529C0->unk568[i].unk10;
                b0 = q[0];
                b1 = q[1];
                if (b0 & 0x80) {
                    delta = ((s32) ((b1 | ((b0 & 0x7F) << 8)) << 17)) >> 17;
                    D_main_bss_801529C0->unk568[i].unk10 = q + 2;
                } else {
                    delta = ((s32) (b0 << 24)) >> 24;
                    D_main_bss_801529C0->unk568[i].unk10 = q + 1;
                }
                D_main_bss_801529C0->unk568[i].unk16 += delta;
                setChannelNoteCell(0x01, D_main_bss_801529C0->unk568[i].unk20, D_main_bss_801529CB, (D_main_bss_801529C0->unk568[i].unk16 >> 7) & 0xFF);
                setChannelNoteCell(0x21, D_main_bss_801529C0->unk568[i].unk20, D_main_bss_801529CB, ((u8 *) &D_main_bss_801529C0->unk568[i].unk16)[1] & 0x7F);
            } while (!done);
        }
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/94F50", advanceSongRegion);

void setTrackVoiceTickBudget(u32 arg0, u8 arg1);
extern s32 D_main_bss_80142038;
extern s32 D_main_bss_801440C0;

static inline void applySongTempoEvents(void) {
    struct SNG_unk0C_type *ev;
    u32 tempo;

    while (D_main_bss_801529C0->unkE6C->unk0 != -1U) {
        ev = D_main_bss_801529C0->unkE6C;
        if ((u32) (D_main_bss_801529C0->unkE74 + D_main_bss_801529C0->unk110[4]) < ev->unk0) {
            break;
        }
        tempo = ev->unk4;
        D_main_bss_801529C0->unk110[5] = tempo;
        setTrackVoiceTickBudget(tempo, D_main_bss_801529CB);
        D_main_bss_801529C0->unkE6C++;
    }
}

static inline void computeSongTickRate(void) {
    u32 rate;

    rate = ((u32) (D_main_bss_801529C0->unk110[5] * 0x600) / 240) * ((D_main_bss_80142038 << 0x10) / D_main_bss_801440C0) * D_main_bss_801529C0->unkEC2;
    D_main_bss_801529C0->unk110[2] = (u16) (rate >> 8);
    D_main_bss_801529C0->unk110[3] = rate >> 24;
    D_main_bss_801529C0->unk110[4] = D_main_bss_801529C0->unk110[3] >> 1;
}

INCLUDE_ASM("asm/nonmatchings/main/94F50", updateSongTempoTickRate);

#if 0
// NON_MATCHING: score 10 - tail regalloc: v0/v1 swapped from the final mult on (same in tickAllActiveSongs, shared inline computeSongTickRate)
void updateSongTempoTickRate(u32 arg0) {
    D_main_bss_801529C0->unkE6C = D_main_bss_801529C0->unkE68;
    D_main_bss_801529C0->unkE74 = arg0;
    D_main_bss_801529C0->unkE70 = 0;
    applySongTempoEvents();
    computeSongTickRate();
}
#endif

static inline s32 findSongSlotByHandle(u32 handle) {
    u32 i;

    for (i = 0; i < 8; i++) {
        if (D_main_bss_80149A00[i].unkEC1 == 0 && D_main_bss_80149A00[i].unk000 == (handle & 0x7FFFFFFF)) {
            return i | (handle & 0x80000000);
        }
    }
    return -1;
}

u16 getSongParamByHandle(u32 arg0) {
    s32 slot;

    if (gMusyXActiveFlag != 0) {
        slot = findSongSlotByHandle(arg0);
        if (slot != -1) {
            if (slot >= 0) {
                return D_main_bss_80149A00[slot].unkEC6;
            }
        }
    }
    return 0;
}

s32 isSongHandleActive(u32 arg0) {
    if (gMusyXActiveFlag != 0) {
        return findSongSlotByHandle(arg0) != -1;
    }
    return 0;
}

void stopSongByHandle(s32 arg0) {
    struct D_main_bss_80149A00_type *song;
    struct D_main_bss_801511C0_type *ev;

    arg0 = findSongSlotByHandleAlt(arg0);
    if (arg0 != -1) {
        if (arg0 >= 0) {
            if (D_main_bss_8014A8C0[arg0].v != 0 && D_main_bss_8014A8C1[arg0].v == 0) {
                song = &D_main_bss_80149A00[arg0];
                D_main_bss_8014A8C0[arg0].v = 0;
                for (ev = song->unkE78[0]; ev != NULL; ev = ev->unk00) {
                    stopVoicesByHandle(ev->unk08);
                }
                for (ev = song->unkE78[1]; ev != NULL; ev = ev->unk00) {
                    stopVoicesByHandle(ev->unk08);
                }
                releaseSongEvents(&D_main_bss_80149A00[arg0]);
            }
        } else {
            arg0 &= 0x7FFFFFFF;
            if (D_main_bss_8014A8C0[arg0].v != 0 && D_main_bss_8014A8C1[arg0].v == 0) {
                D_main_bss_8014A8EE[arg0].v |= 8;
            }
        }
    }
}

void factor5MutexAcquire(void);
void factor5MutexRelease(void);
void stopSongByHandle(s32);
void quiesceSongSlotCmd(s32);

void stopSongByHandleLocked(s32 arg0) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        stopSongByHandle(arg0);
        factor5MutexRelease();
    }
}

void tickSongSequence(s32 arg0) {
    struct D_main_bss_80149A00_type *song;
    struct D_main_bss_801511C0_type *ev;

    arg0 = findSongSlotByHandleAlt(arg0);
    if (arg0 != -1) {
        if (arg0 >= 0) {
            if (D_main_bss_8014A8C0[arg0].v != 0 && D_main_bss_8014A8C1[arg0].v == 0) {
                song = &D_main_bss_80149A00[arg0];
                D_main_bss_8014A8C0[arg0].v = 0;
                for (ev = song->unkE78[0]; ev != NULL; ev = ev->unk00) {
                    stopVoicesByHandle(ev->unk08);
                }
                for (ev = song->unkE78[1]; ev != NULL; ev = ev->unk00) {
                    stopVoicesByHandle(ev->unk08);
                }
                releaseSongEvents(&D_main_bss_80149A00[arg0]);
            }
            D_main_bss_8014A8C1[arg0].v = 1;
        } else {
            arg0 &= 0x7FFFFFFF;
            if (D_main_bss_8014A8C0[arg0].v != 0 && D_main_bss_8014A8C1[arg0].v == 0) {
                D_main_bss_8014A8F0[arg0].v = 0;
            }
        }
    }
}

void tickSongSequenceLocked(s32 arg0) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        tickSongSequence(arg0);
        factor5MutexRelease();
    }
}

void tickActiveSongs(void) {
    u32 var_s0;

    for (var_s0 = 0; var_s0 < 8; var_s0++) {
        tickSongSequence(D_main_bss_80149A00[var_s0].unk000);
    }
}

s32 setSongPauseStateByHandle(u32 arg0, u8 arg1) {
    s32 slot;

    if (gMusyXActiveFlag != 0) {
        slot = findSongSlotByHandle(arg0);
        if (slot != -1) {
            if (slot >= 0) {
                D_main_bss_80149A00[slot].unkEC5 = arg1 == 0;
                return 1;
            }
        }
    }
    return 0;
}

void applySongU16ParamCmd(s32 arg0, u16 arg1) {
    arg0 = findSongSlotByHandle(arg0);

    if (arg0 != -1) {
        if (arg0 >= 0) {
            D_main_bss_80149A00[arg0].unkEC2 = arg1;
        } else {
            arg0 &= 0x7FFFFFFF;
            D_main_bss_80149A00[arg0].unkEEC = arg1;
            D_main_bss_80149A00[arg0].unkEEE |= 0x20;
        }
    }
}

void applySongU16ParamCmdLocked(s32 arg0, u16 arg1) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        applySongU16ParamCmd(arg0, arg1);
        factor5MutexRelease();
    }
}

void quiesceSongSlotCmd(s32 arg0) {
    arg0 = findSongSlotByHandle(arg0);

    if (arg0 != -1) {
        if (arg0 >= 0) {
            D_main_bss_80149A00[arg0].unkEC0 = 1;
        } else {
            D_main_bss_80149A00[arg0 & 0x7FFFFFFF].unkEEE &= ~8;
        }
    }
}

void quiesceSongSlotCmdLocked(s32 arg0) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        quiesceSongSlotCmd(arg0);
        factor5MutexRelease();
    }
}

void setSongParamPairCmd(s32 arg0, s32 arg1, s32 arg2) {
    arg0 = findSongSlotByHandle(arg0);

    if (arg0 != -1) {
        if (arg0 >= 0) {
            D_main_bss_80149A00[arg0].unk110[0] = arg1;
            D_main_bss_80149A00[arg0].unk110[1] = arg2;
        } else {
            arg0 &= 0x7FFFFFFF;
            D_main_bss_80149A00[arg0].unkEE4 = arg1;
            D_main_bss_80149A00[arg0].unkEE8 = arg2;
            D_main_bss_80149A00[arg0].unkEEE |= 0x10;
        }
    }
}

void setSongParamPairCmdLocked(s32 arg0, s32 arg1, s32 arg2) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        setSongParamPairCmd(arg0, arg1, arg2);
        factor5MutexRelease();
    }
}

void queueAudioVoiceCmdLocked(u8 arg0, u16 arg1, s32 arg2, u8 arg3) {
    s32 handle = arg2;
    u32 i;

    arg2 = findSongSlotByHandleAlt(arg2);
    if (arg2 != -1) {
        if (arg2 >= 0) {
            ((void (*)(u8, u16, u8, u8, s32)) dispatchAudioCommand)(arg0, arg1, D_main_bss_8014A8C4[arg2].v, arg3, handle);
            for (i = 0; i < 0x40; i++) {
                if (D_main_bss_80149F28[arg2].v[i] != D_main_bss_8014A8C4[arg2].v) {
                    dispatchAudioCommand(arg0, arg1, D_main_bss_80149F28[arg2].v[i], 0, 0);
                }
            }
        } else {
            arg2 &= 0x7FFFFFFF;
            switch (arg3 & 0xF) {
                case 0:
                    D_main_bss_8014A8E0[arg2].v = arg0;
                    break;
                case 1:
                    D_main_bss_8014A8F0[arg2].v = 0;
                    break;
                case 2:
                    D_main_bss_8014A8E0[arg2].v = arg0;
                    D_main_bss_8014A8EE[arg2].v |= 8;
                    break;
                case 3:
                    D_main_bss_8014A8E0[arg2].v = arg0;
                    D_main_bss_8014A8EE[arg2].v |= 0x80;
                    break;
            }
        }
    }
}

void queueAudioVoiceCmdLocked(u8, u16, s32, u8);

void queueAudioVoiceCmd(u8 arg0, u16 arg1, s32 arg2, u8 arg3) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        queueAudioVoiceCmdLocked(arg0, arg1, arg2, arg3);
        factor5MutexRelease();
    }
}

u8 getSongStateByteByHandle(u32 arg0) {
    s32 slot;

    if (gMusyXActiveFlag != 0) {
        slot = findSongSlotByHandle(arg0);
        if (slot != -1) {
            return D_main_bss_80149A00[slot].unkEC4;
        }
    }
    return 0;
}

void setSongChannelParamByHandle(u32 arg0, u8 arg1, u8 arg2) {
    s32 slot;

    if (gMusyXActiveFlag != 0) {
        slot = findSongSlotByHandle(arg0);
        if (slot != -1) {
            D_main_bss_80149A00[slot].unk528[arg1] = arg2;
            setAudioFaderState(arg2, 2);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/main/94F50", processSongByHandle);

void processSongByHandle(s32, s32, s32);

void playSongIfMusyXActive(s32 arg0, s32 arg1) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        processSongByHandle(arg0, arg1, 0);
        factor5MutexRelease();
    }
}

s32 isSongHandleFree(s32 *arg0) {
    s32 handle = *arg0;
    s32 result;

    if (handle == -1) {
        result = 1;
    } else {
        result = ((u32)handle >> 31) ^ 1;
    }
    return result;
}

s32 advanceSongRegion(void);
s32 stepActiveSongTracks(void);
void stepSongPitchBendLanes(void);
void stepSongModulationLanes(void);
s32 validateVoiceHandle(s32);
extern s32 D_main_bss_801499F4;
extern u8 D_main_bss_801499F8;
extern u32 D_main_bss_801529C8;
extern s32 D_main_bss_801529CC;

INCLUDE_ASM("asm/nonmatchings/main/94F50", tickAllActiveSongs);

#if 0
// NON_MATCHING: score 25 - computeSongTickRate v0/v1 swap plus lane-loop base/pointer regs (a1/a3) swapped
void tickAllActiveSongs(void) {
    u32 i;
    s32 j;
    u8 tracksActive;
    u8 regionActive;
    u8 eventsActive;
    s32 t;
    u32 u;
    struct D_main_bss_80149A00_type *song;
    struct D_main_80149A00_unk568_type *lane;
    struct D_main_bss_801511C0_type *ev;
    struct D_main_bss_801511C0_type *next;

    if (D_main_bss_80142038 != 0) {
        D_main_bss_801499F4 = 0;
        D_main_bss_801499FC = 0;
        D_main_bss_801529CC = 0;
        for (i = 0; i < 8; i++) {
            if (D_main_bss_8014A8C0[i].v != 0) {
                D_main_bss_801529C0 = &D_main_bss_80149A00[i];
                D_main_bss_801529C8 = i;
                D_main_bss_801499F8 = isAudioFaderRampActive(D_main_bss_8014A8C4[i].v);
                applySongTempoEvents();
                computeSongTickRate();
                u = D_main_bss_801529C0->unkE70 + D_main_bss_801529C0->unk110[2];
                D_main_bss_801529C0->unkE70 = u & 0xFFFF;
                D_main_bss_801529C0->unkE74 += (u >> 16) + D_main_bss_801529C0->unk110[3];
                regionActive = advanceSongRegion();
                tracksActive = stepActiveSongTracks();
                stepSongPitchBendLanes();
                stepSongModulationLanes();
                song = D_main_bss_801529C0;
                for (j = 0; j < 0x40; j++) {
                    t = song->unk568[j].unk00 + song->unk110[2];
                    song->unk568[j].unk00 = t & 0xFFFF;
                    song->unk568[j].unk04 += (t >> 16) + song->unk110[3];
                }
                eventsActive = tickScheduledSongEvents();
                ev = D_main_bss_801529C0->unkE78[1];
                while (ev != NULL) {
                    D_main_bss_801529CC++;
                    next = ev->unk00;
                    if (validateVoiceHandle(ev->unk08) == -1) {
                        if (ev->unk00 != NULL) {
                            ev->unk00->unk04 = ev->unk04;
                        }
                        if (ev->unk04 != NULL) {
                            ev->unk04->unk00 = ev->unk00;
                        } else {
                            D_main_bss_801529C0->unkE78[1] = ev->unk00;
                        }
                        ev->unk00 = D_main_bss_801529C4;
                        if (D_main_bss_801529C4 != NULL) {
                            D_main_bss_801529C4->unk04 = ev;
                        }
                        ev->unk04 = NULL;
                        D_main_bss_801529C4 = ev;
                    }
                    ev = next;
                }
                if ((!regionActive & !tracksActive) && !eventsActive) {
                    D_main_bss_8014A8C0[i].v = 0;
                    D_main_bss_8014A8C1[i].v = 1;
                }
            }
        }
    }
}
#endif

void initSongSequencerPools(void) {
    struct D_main_bss_801511C0_type *var_v1_2;
    u32 var_a0;
    s32 var_a1;

    for (var_a0 = 0; var_a0 < 8; var_a0++) {
        D_main_bss_80149A00[var_a0].unkEC0 = 0;
        D_main_bss_80149A00[var_a0].unkEC1 = 1; 
    }
    var_v1_2 = NULL;
    D_main_bss_801529C4 = &D_main_bss_801511C0;
    for (var_a1 = 0; var_a1 < 0x100; var_a1++) {
        D_main_bss_801511C0[var_a1].unk04 = var_v1_2;
        if (var_v1_2 != NULL) {
            var_v1_2->unk00 = &D_main_bss_801511C0[var_a1];
        }
        var_v1_2 = &D_main_bss_801511C0[var_a1];
    }
    var_v1_2->unk00 = NULL;
    D_main_bss_801499F0 = 0;
}

INCLUDE_ASM("asm/nonmatchings/main/94F50", fake_func_8009711C);
