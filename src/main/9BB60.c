#include "common.h"
#include "PR/os.h"

#include "main/9BB60.h"

struct UnkSpeechVoiceSlot {
    u8 unk0;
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
void stopVoiceSlotSynced(s32);
extern s32 D_main_bss_80154648;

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

INCLUDE_ASM("asm/nonmatchings/main/9BB60", allocAndConfigureNewVoice);


struct UnkSpeechVoiceStream {
    u8 data[0x1228];
};

extern struct UnkSpeechVoiceStream D_main_80153420[];
extern OSMesgQueue D_main_bss_80154650;
extern OSMesg D_main_bss_80154668[];
extern void *D_main_bss_80154674;
extern void *speechSampleOffsets;
extern u8 speechSampleOffsetsLoaded;
void stopVoice(u8 *);
void serviceVoicePoolFrame(void);
s32 registerSiCallback(void (*)(void));
void findAndZeroTableSlotMatching(void (*)(void));
struct UnkVoiceStreamFields;
void initMusyXVoiceSlot(struct UnkVoiceStreamFields *, s32, s32, s32, s32);
s32 streamSampleCountToByteSize(s32);
void *rs_malloc(u32, u16);
void rs_free(void *);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", stopVoiceSlotSynced);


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

INCLUDE_ASM("asm/nonmatchings/main/9BB60", isVoiceHandleActive);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", setVoiceMixByKey);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", serviceVoicePoolFrame);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", getVoicePlaybackProgressByKey);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", loadSpeechFile);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", initMusyXVoiceTable);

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

u32 consumeVoiceSamples(struct UnkSpeechVoiceStream *, u32);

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

INCLUDE_ASM("asm/nonmatchings/main/9BB60", serviceStreamingVoice);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", consumeVoiceSamples);

void advanceVoiceStateToPlaying(u8 *arg0) {
    if (arg0[0x11DD] == 2) {
        arg0[0x11DD] = 3;
    }
}

void stopVoice(u8 *arg0) {
    arg0[0x11DD] = 4;
}

INCLUDE_ASM("asm/nonmatchings/main/9BB60", fake_func_8009C2C8);
