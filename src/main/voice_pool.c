#include "common.h"
#include "PR/os.h"

#include "main/voice_pool.h"
#include "main/display_list_builder.h"

/*
 * The per-voice control block at offset 0x1200 of the voice stream (see struct UnkSpeechVoiceStream). unk0 is the
 * slot state (0 free, 1 starting, 2 playing, 3 stopping). serviceVoicePoolFrame runs from the SI callback and
 * changes it while game-thread code polls it (findFreeSpeechVoiceSlot waits for it to clear), so it is volatile.
 */
struct UnkSpeechVoiceSlot {
    volatile u8 unk0;
    u8 pad01[0x17];
    u8 unk18;
    u8 pad19[3];
    s32 unk1C;
    u8 pad20[4];
    s32 unk24;
    u8 pad28[0x1200];
};

extern struct UnkSpeechVoiceSlot D_main_bss_80154620[];
extern u8 speechFileLoaded;
extern s32 D_main_bss_80154648;

struct UnkSpeechVoiceSlotView {
    s32 v;
    u8 pad[0x1224];
};
struct UnkSpeechVoiceSlotByteView {
    u8 v;
    u8 pad[0x1227];
};
extern struct UnkSpeechVoiceSlotView D_main_bss_80154644[];
/* +0x1218 of the stream: the stop countdown that serviceVoicePoolFrame (SI callback) decrements; shared, so volatile */
extern volatile struct UnkSpeechVoiceSlotByteView D_main_bss_80154638[];

s32 findVoiceSlotByAge(u32 arg0) {
    u32 i;

    for (;;) {
        for (i = 0; i < 1; i++) {
            if (D_main_bss_80154620[i].unk0 != 0) {
                if (i != arg0) {
                    if (D_main_bss_80154620[i].unk24 == D_main_bss_80154648) {
                        break;
                    }
                }
            }
        }
        if (i == 1) {
            break;
        }
        D_main_bss_80154648++;
        if (D_main_bss_80154648 == -1) {
            D_main_bss_80154648 = 0;
        }
    }
    D_main_bss_80154620[arg0].unk24 = D_main_bss_80154648;
    D_main_bss_80154648++;
    if (D_main_bss_80154648 == -1) {
        D_main_bss_80154648 = 0;
    }
    return D_main_bss_80154620[arg0].unk24;
}

/*
 * One speech voice stream (D_main_80153420, one entry). The first 0x11E0 bytes are the decoder state
 * (struct UnkVoiceStreamFields / UnkVoiceStreamSvc below). The fields from 0x1200 on are the same bytes as the
 * slot table above: splat named them separately (D_main_bss_80154620 = +0x1200, D_main_bss_80154621.. =
 * +0x1201.., D_main_bss_801545C0 = +0x11A0), and the code uses whichever name the target's relocations use.
 */
struct UnkSpeechVoiceStream {
    u8 pad0000[0x11DD];
    u8 unk11DD;
    u8 pad11DE[2];
    OSMesgQueue unk11E0;
    OSMesg unk11F8[2];
    volatile u8 unk1200; /* slot state, polled by serviceVoicePoolFrame from the SI callback: really shared */
    u8 unk1201;
    u8 unk1202;
    u8 unk1203;
    u8 unk1204;
    u8 pad1205[3];
    u32 unk1208;
    s32 unk120C;
    void *unk1210;
    s32 unk1214;
    u8 unk1218;
    u8 unk1219;
    u8 pad121A[0xE];
};

extern struct UnkSpeechVoiceStream D_main_80153420[];
extern void *speechSampleOffsets;
extern s32 numSpeechSamples;
extern void *speechFile;
struct UnkVoiceStreamFields;
extern void *D_main_bss_80154674;
extern OSMesgQueue D_main_bss_80154650;

static inline void lockSpeechQueue(void) {
    osRecvMesg(&D_main_bss_80154650, NULL, 1);
}

static inline void unlockSpeechQueue(void) {
    osSendMesg(&D_main_bss_80154650, NULL, 0);
}


s32 allocAndConfigureNewVoice(u32 sample, u32 rate, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u8 arg6) {
    s32 i;
    struct UnkSpeechVoiceStream *v;

    if (speechFileLoaded && sample < (u32)numSpeechSamples) {
        for (i = 0; i < 1; i++) {
            if (D_main_bss_80154620[i].unk0 == 0) {
                break;
            }
        }
        if (i != 1) {
            v = &D_main_80153420[i];
            osCreateMesgQueue(&v->unk11E0, v->unk11F8, 2);
            if (rate == 0) {
                rate = 0x3E80;
                if (!*(u8 *)&((u32 *)speechSampleOffsets)[sample]) {
                    rate = 0x1F40;
                }
            }
            v->unk1204 = arg2;
            v->unk1201 = arg3;
            v->unk1202 = arg4;
            v->unk1203 = arg5;
            v->unk1219 = arg6;
            v->unk1208 = rate;
            v->unk1210 = D_main_bss_80154674;
            v->unk1214 = ((rate * 8 / 30 + 0x9F) / 160) * 160;
            lockSpeechQueue();
            initMusyXVoiceSlot((struct UnkVoiceStreamFields *)v,
                               (((u32 *)speechSampleOffsets)[sample] & 0xFFFFFF) + (u32)speechFile,
                               (s32)v->unk1210, v->unk1214, (s32)dmaVoiceSampleAndSignal);
            v->unk120C = -1;
            v->unk1200 = 1;
            unlockSpeechQueue();
            return findVoiceSlotByAge(i);
        }
    }
    return -1;
}

extern OSMesgQueue D_main_bss_80154650;
extern OSMesg D_main_bss_80154668[];
extern void *D_main_bss_80154674;
extern u8 speechSampleOffsetsLoaded;
struct UnkVoiceStreamFields;
s32 streamSampleCountToByteSize(s32);
void *rs_malloc(u32, u16);
void rs_free(void *);

static inline u8 getSpeechSlotState(s32 slot) {
    return D_main_bss_80154620[slot].unk0;
}

void stopVoiceSlotSynced(s32 slot) {
    switch (getSpeechSlotState(slot)) {
        case 1:
            D_main_bss_80154620[slot].unk0 = 0;
            break;
        case 2:
            lockSpeechQueue();
            stopVoice((u8 *)&D_main_80153420[slot]);
            D_main_bss_80154620[slot].unk0 = 3;
            D_main_bss_80154638[slot].v = 4;
            unlockSpeechQueue();
            break;
    }
}


static inline s32 findSpeechVoiceSlotByHandle(s32 handle) {
    u32 i;

    for (i = 0; i < 1; i++) {
        if (D_main_bss_80154620[i].unk0 != 0 && D_main_bss_80154620[i].unk24 == handle) {
            return i;
        }
    }
    return -1;
}

s32 stopVoiceByHandle(s32 arg0) {
    s32 slot;

    if (arg0 == -1 || !speechFileLoaded) {
        return 0;
    }
    slot = findSpeechVoiceSlotByHandle(arg0);
    if (slot == -1) {
        return 0;
    }
    stopVoiceSlotSynced(slot);
    return 1;
}

static inline s32 findSpeechVoiceSlotByHandleView(s32 handle) {
    u32 i;

    for (i = 0; i < 1; i++) {
        if (D_main_bss_80154620[i].unk0 != 0 && D_main_bss_80154644[i].v == handle) {
            return i;
        }
    }
    return -1;
}

u8 isVoiceHandleActive(s32 handle) {
    if (speechFileLoaded) {
        /* TODO(revisit): compound branch with identical arms; needed to match: both arms make the same call, which
           moves handle out of a0 (the inner test is always true here) */
        if (speechFileLoaded) {
            handle = findSpeechVoiceSlotByHandleView(handle);
        } else {
            handle = findSpeechVoiceSlotByHandleView(handle);
        }
        if (handle != -1) {
            return D_main_bss_80154620[handle].unk0 != 0;
        }
    }
    return 0;
}

extern struct UnkSpeechVoiceSlotByteView D_main_bss_80154621[];
extern struct UnkSpeechVoiceSlotByteView D_main_bss_80154622[];
extern struct UnkSpeechVoiceSlotByteView D_main_bss_80154623[];
extern struct UnkSpeechVoiceSlotView D_main_bss_8015462C[];
void setVoiceVolumePanLocked(s32, u8, u8, u8, u8);

s32 setVoiceMixByKey(s32 key, u8 vol, u8 pan, u8 arg3, u8 arg4) {
    s32 slot;
    s32 voice;

    if (speechFileLoaded) {
        slot = findSpeechVoiceSlotByHandleView(key);
        if (slot != -1) {
            lockSpeechQueue();
            voice = D_main_bss_8015462C[slot].v;
            if (voice != -1) {
                setVoiceVolumePanLocked(voice, vol, pan, arg3, arg4);
            }
            D_main_bss_80154622[slot].v = pan;
            D_main_bss_80154623[slot].v = arg3;
            D_main_bss_80154621[slot].v = vol;
            unlockSpeechQueue();
            return 1;
        }
    }
    return 0;
}

struct UnkSpeechVoiceSlotU32View {
    u32 v;
    u8 pad[0x1224];
};
struct UnkSpeechVoiceSlotF32View {
    f32 v;
    u8 pad[0x1224];
};
extern struct UnkSpeechVoiceSlotU32View D_main_bss_80154628[];
extern struct UnkSpeechVoiceSlotU32View D_main_bss_8015463C[];
extern struct UnkSpeechVoiceSlotF32View D_main_bss_80154640[];

struct UnkSpeechVoiceSlotU16View {
    u16 v;
    u8 pad[0x1226];
};
extern struct UnkSpeechVoiceSlotU16View D_main_bss_801545C0[];
extern struct UnkSpeechVoiceSlotByteView D_main_bss_80154624[];
extern struct UnkSpeechVoiceSlotView D_main_bss_80154630[];
extern struct UnkSpeechVoiceSlotView D_main_bss_80154634[];
extern struct UnkSpeechVoiceSlotByteView D_main_bss_80154639[];
extern u32 D_main_bss_8015466C;
extern u32 D_main_bss_80154678;
extern u32 D_main_bss_80154680;
void stopStreamedVoice(s32);
s32 startStreamedSampleVoice(u8, s32, s32, u32, u8, u8, u8, u8, s32 (*)(s32, s32, s32, s32, s32), s32);

void serviceVoicePoolFrame(void) {
    s32 i;
    struct UnkSpeechVoiceStream *v;
    OSTime now;
    f32 progress;

    if (!speechFileLoaded) {
        return;
    }
    lockSpeechQueue();
    D_main_bss_8015466C = osGetTime();
    for (i = 0; i < 1; i++) {
        if (D_main_bss_80154620[i].unk0 == 0) {
            continue;
        }
        v = &D_main_80153420[i];
        serviceStreamingVoice((u8 *)v);
        switch (D_main_bss_80154620[i].unk0) {
            case 1:
                if (D_main_80153420[i].unk11DD == 2) {
                    progress = ((f32)D_main_bss_801545C0[i].v * 160.0f) / (f32)D_main_80153420[i].unk1208;
                    D_main_bss_8015463C[i].v = 0;
                    D_main_bss_80154620[i].unk0 = 2;
                    D_main_bss_80154640[i].v = progress;
                    advanceVoiceStateToPlaying((u8 *)v);
                    v->unk120C = startStreamedSampleVoice(D_main_bss_80154624[i].v, D_main_bss_80154630[i].v,
                                                          D_main_bss_80154634[i].v, D_main_80153420[i].unk1208,
                                                          D_main_bss_80154621[i].v, D_main_bss_80154622[i].v,
                                                          D_main_bss_80154623[i].v, D_main_bss_80154639[i].v,
                                                          accumulateVoiceSampleOffset, i);
                    if (v->unk120C == -1) {
                        stopVoice((u8 *)v);
                        D_main_bss_80154620[i].unk0 = 0;
                    }
                }
                break;
            case 2:
                if (D_main_80153420[i].unk11DD == 4) {
                    D_main_bss_80154620[i].unk0 = 3;
                    D_main_80153420[i].unk1218 = 4;
                }
                break;
            case 3:
                if (D_main_80153420[i].unk1218 == 0) {
                    D_main_bss_80154620[i].unk0 = 0;
                } else {
                    if (D_main_80153420[i].unk1218 == 2) {
                        stopStreamedVoice(D_main_80153420[i].unk120C);
                        D_main_80153420[i].unk120C = -1;
                    }
                    v->unk1218 = D_main_80153420[i].unk1218 - 1;
                }
                break;
        }
    }
    now = osGetTime();
    D_main_bss_80154680 = now;
    D_main_bss_80154678 = now - D_main_bss_8015466C;
    unlockSpeechQueue();
}

f32 getVoicePlaybackProgressByKey(s32 key, f32 *out) {
    f32 progress;

    if (key != -1 && speechFileLoaded) {
        key = findSpeechVoiceSlotByHandleView(key);
        if (key != -1) {
            lockSpeechQueue();
            if (D_main_bss_80154620[key].unk0 == 2) {
                progress = (f32)D_main_bss_8015463C[key].v / (f32)D_main_bss_80154628[key].v;
            } else {
                progress = 0.0f;
            }
            *out = D_main_bss_80154640[key].v;
            unlockSpeechQueue();
            return progress;
        }
    }
    return 0.0f;
}

struct D_80111100_type;
u8 setupAssetDma(OSId, struct D_80111100_type *, void *, u32, u32, void *);
u8 *getAssetRamAddress(s32);

s32 loadSpeechFile(s32 file, OSId id) {
    s32 *header;

    if (speechFileLoaded) {
        if (speechSampleOffsets != NULL && speechSampleOffsetsLoaded) {
            rs_free(speechSampleOffsets);
        }
        if ((file & 0xF0000000) != 0x80000000) {
            speechFile = getAssetRamAddress(file);
            header = rs_malloc(4, 8);
            if (header != NULL) {
                setupAssetDma(id, NULL, (void *)file, 0, 4, header);
                numSpeechSamples = *header;
                rs_free(header);
                speechSampleOffsets = rs_malloc(numSpeechSamples * 4, 0);
                if (speechSampleOffsets != NULL) {
                    setupAssetDma(id, NULL, (void *)file, 4, numSpeechSamples * 4, speechSampleOffsets);
                    speechSampleOffsetsLoaded = 1;
                    goto ok;
                }
            }
        } else {
            speechFile = (void *)file;
            speechSampleOffsets = (void *)(file + 4);
            numSpeechSamples = *(s32 *)file;
            speechSampleOffsetsLoaded = 0;
            goto ok;
        }
    }
    return 0;
ok:
    return 1;
}

static inline void createSpeechQueue(void) {
    osCreateMesgQueue(&D_main_bss_80154650, D_main_bss_80154668, 1);
}

void initMusyXVoiceTable(void) {
    s32 i;

    speechSampleOffsets = NULL;
    for (i = 0; i < 1; i++) {
        initMusyXVoiceSlot((struct UnkVoiceStreamFields *)&D_main_80153420[i], 0, 0, 0, 0);
        D_main_bss_80154620[i].unk0 = 0;
    }
    createSpeechQueue();
    unlockSpeechQueue();
    D_main_bss_80154674 = rs_malloc(streamSampleCountToByteSize(0x10E0), 0);
    registerSiCallback(serviceVoicePoolFrame);
    speechFileLoaded = 1;
    D_main_bss_80154648 = 0;
}

void findFreeSpeechVoiceSlot(void) {
    s32 i;

    do {
        for (i = 0; i < 1; i++) {
            if (D_main_bss_80154620[i].unk0 != 0) {
                break;
            }
        }
    } while (i != 1);
}

void shutdownMusyXVoices(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 1; i++) {
        stopVoiceSlotSynced(i);
    }
    do {
        for (j = 0; j < 1; j++) {
            if (D_main_bss_80154620[j].unk0 != 0) {
                break;
            }
        }
    } while (j != 1);
    speechFileLoaded = 0;
    findAndZeroTableSlotMatching(serviceVoicePoolFrame);
    if (speechSampleOffsets != NULL && speechSampleOffsetsLoaded) {
        rs_free(speechSampleOffsets);
    }
    rs_free(D_main_bss_80154674);
}


s32 accumulateVoiceSampleOffset(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    s32 total;
    struct UnkSpeechVoiceStream *stream;

    if (speechFileLoaded) {
        stream = &D_main_80153420[arg4];
        total = arg1 + arg3;
        consumeVoiceSamples(stream, total);
        D_main_bss_80154620[arg4].unk1C += total;
    }
    return 0;
}

void synchronousDmaTransfer(u8 *, u8 *, s32);

void dmaVoiceSampleAndSignal(u8 *arg0, u8 *arg1, s32 arg2, OSMesgQueue *arg3) {
    synchronousDmaTransfer(arg0, arg1, arg2);
    osSendMesg(arg3, NULL, 1);
}

struct UnkVoiceStreamFields {
    u8 pad0000[0x166];
    u16 unk166;
    u8 pad0168[0x28];
    s32 unk190;
    s32 unk194;
    s32 unk198;
    s32 unk19C;
    u8 pad01A0[0x1000];
    u16 unk11A0;
    u16 unk11A2;
    s32 unk11A4;
    s32 unk11A8;
    OSMesgQueue unk11AC;
    OSMesg unk11C4[1];
    s32 unk11C8;
    s32 unk11CC;
    s32 unk11D0;
    s32 unk11D4;
    s32 unk11D8;
    u8 unk11DC;
    u8 unk11DD;
    u8 unk11DE;
};

void initMusyXVoiceSlot(struct UnkVoiceStreamFields *v, s32 arg1, s32 arg2, s32 arg3, s32 arg4) {
    bzero(v, 0x190);
    v->unk190 = arg4;
    v->unk166 = 0x28;
    v->unk194 = arg1;
    v->unk198 = arg2;
    v->unk19C = arg3;
    v->unk11A8 = 0;
    osCreateMesgQueue(&v->unk11AC, v->unk11C4, 1);
    if (arg1 == 0 || arg4 == 0) {
        v->unk11DD = 0;
    } else {
        v->unk11DD = 1;
    }
    v->unk11DC = 0;
    v->unk11A2 = 0;
    v->unk11A4 = 0;
    v->unk11A0 = 0;
    v->unk11C8 = 0;
    v->unk11D0 = 0;
    v->unk11CC = 0;
    v->unk11D8 = 0;
    v->unk11D4 = 0;
    v->unk11DE = 2;
}

struct UnkVoiceStreamSvc {
    u8 pad0000[0x190];
    void (*unk190)(u8 *, u8 *, s32, OSMesgQueue *);
    u8 *unk194;
    u8 *unk198;
    u32 unk19C;
    u8 unk1A0[0x1000];
    u16 unk11A0;
    u16 unk11A2;
    u32 unk11A4;
    u32 unk11A8;
    OSMesgQueue unk11AC;
    OSMesg unk11C4[1];
    u32 unk11C8;
    u32 unk11CC;
    u32 unk11D0;
    u32 unk11D4;
    u32 unk11D8;
    u8 unk11DC;
    u8 unk11DD;
    u8 unk11DE;
};

void decodeAndFillVoiceBlock(struct UnkVoiceStreamSvc *, u8 *);

void serviceStreamingVoice(u8 *arg0) {
    struct UnkVoiceStreamSvc *v = (struct UnkVoiceStreamSvc *)arg0;
    s32 budget = v->unk11DE;
    s32 size;
    u16 count;

    if (v->unk11DC != 0) {
        if (osRecvMesg(&v->unk11AC, NULL, OS_MESG_NOBLOCK) >= 0) {
            if (v->unk11D0 == 0) {
                v->unk11C8 = 0x60;
                v->unk11A0 = *(u16 *)&v->unk1A0[4];
                v->unk11A2 = *(u32 *)&v->unk1A0[4];
                v->unk11A4 = *(u32 *)&v->unk1A0[8] & 0xFFFFFF;
            }
            v->unk11D0 += 0x400;
            if (v->unk11A4 > 0x100) {
                v->unk11A4 -= 0x100;
            } else {
                v->unk11A4 = 0;
            }
            v->unk11DC = 0;
        }
        if (v->unk11DC != 0) {
            goto fill;
        }
    }
    if (v->unk11DD == 1 || v->unk11DD == 2 || v->unk11DD == 3) {
        if (v->unk11D0 - v->unk11CC <= 0xC00) {
            if (v->unk11D0 == 0) {
                size = 0x400;
            } else {
                size = 0x400;
                if (v->unk11A4 <= 0x100) {
                    size = v->unk11A4 * 4;
                }
            }
            if (size > 0) {
                v->unk11DC = 1;
                v->unk190(v->unk194 + v->unk11D0, &v->unk1A0[v->unk11D0 & 0xFF8], size, &v->unk11AC);
            }
        }
    }
fill:
    while (v->unk11D8 - v->unk11D4 < v->unk19C - 0xA0) {
        if (v->unk11DD != 1 && v->unk11A0 == 0) {
            break;
        }
        if (!(v->unk11D0 != 0 && v->unk11A4 == 0) && v->unk11D0 - v->unk11CC <= 0x24) {
            break;
        }
        if (budget <= 0) {
            break;
        }
        decodeAndFillVoiceBlock(v, v->unk198 + ((v->unk11D8 % v->unk19C) >> 2) * 8);
        count = v->unk11A0 - 1;
        v->unk11A0 = count;
        v->unk11CC = (v->unk11C8 >> 3) & ~3;
        v->unk11D8 += 0xA0;
        if (count == 0) {
            v->unk11A8 = v->unk19C;
        }
        budget--;
    }
    if ((v->unk11DD == 3 || v->unk11DD == 4) && v->unk11A0 == 0) {
        while (v->unk11D8 - v->unk11D4 < v->unk19C - 0xA0 && budget > 0) {
            bzero(v->unk198 + ((v->unk11D8 % v->unk19C) >> 2) * 8, 0x140);
            budget--;
            v->unk11D8 += 0xA0;
        }
    }
    if (v->unk11DD == 1 && v->unk11D8 - v->unk11D4 >= v->unk19C - 0x140) {
        v->unk11DD = 2;
    }
}

// The two copies through `queued` are needed for the match: they give the target's extra `move` instructions.
u32 consumeVoiceSamples(struct UnkSpeechVoiceStream *stream, u32 count) {
    struct UnkVoiceStreamFields *v = (struct UnkVoiceStreamFields *)stream;
    u32 avail;
    u32 queued;

    if (v->unk11DD != 3) {
        return 0;
    }
    if (v->unk11A8 > 0) {
        v->unk11A8 -= count;
        if (v->unk11A8 <= 0) {
            v->unk11DD = 4;
            v->unk11A8 = 0;
        }
    }
    avail = v->unk11D8 - v->unk11D4;
    queued = avail;
    if (count < queued) {
        avail = count;
    }
    v->unk11D4 += avail;
    queued = avail;
    return queued;
}

void advanceVoiceStateToPlaying(u8 *arg0) {
    if (arg0[0x11DD] == 2) {
        arg0[0x11DD] = 3;
    }
}

void stopVoice(u8 *arg0) {
    arg0[0x11DD] = 4;
}

INCLUDE_ASM("asm/nonmatchings/main/voice_pool", fake_func_8009C2C8);
