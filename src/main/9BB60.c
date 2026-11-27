#include "common.h"

#include "main/9BB60.h"

INCLUDE_ASM("asm/nonmatchings/main/9BB60", findVoiceSlotByAge);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", allocAndConfigureNewVoice);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", stopVoiceSlotSynced);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", stopVoiceByHandle);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", isVoiceHandleActive);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", setVoiceMixByKey);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", serviceVoicePoolFrame);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", getVoicePlaybackProgressByKey);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", loadSpeechFile);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", initMusyXVoiceTable);

struct UnkSpeechVoiceSlot {
    u8 unk0;
    u8 pad1[0x1227];
};

extern struct UnkSpeechVoiceSlot D_main_bss_80154620[];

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

INCLUDE_ASM("asm/nonmatchings/main/9BB60", accumulateVoiceSampleOffset);

INCLUDE_ASM("asm/nonmatchings/main/9BB60", dmaVoiceSampleAndSignal);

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
