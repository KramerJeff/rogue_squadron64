#include "common.h"
#include "PR/os.h"

#include "main/9BB60.h"

INCLUDE_ASM("asm/nonmatchings/main/9BB60", findVoiceSlotByAge);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", allocAndConfigureNewVoice);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", stopVoiceSlotSynced);

struct UnkSpeechVoiceSlot {
    u8 unk0;
    u8 pad01[0x1B];
    s32 unk1C;
    u8 pad20[4];
    s32 unk24;
    u8 pad28[0x1200];
};

extern struct UnkSpeechVoiceSlot D_main_bss_80154620[];
extern u8 speechFileLoaded;
void stopVoiceSlotSynced(s32);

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

INCLUDE_ASM("asm/nonmatchings/main/9BB60", shutdownMusyXVoices);

struct UnkSpeechVoiceStream {
    u8 data[0x1228];
};

extern struct UnkSpeechVoiceStream D_main_80153420[];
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

INCLUDE_ASM("asm/nonmatchings/main/9BB60", initMusyXVoiceSlot);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", serviceStreamingVoice);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", consumeVoiceSamples);

void advanceVoiceStateToPlaying(u8 *arg0) {
    if (arg0[0x11DD] == 2) {
        arg0[0x11DD] = 3;
    }
}

INCLUDE_ASM("asm/nonmatchings/main/9BB60", stopVoice);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", fake_func_8009C2C8);
