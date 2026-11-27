#include "common.h"

#include "main/97D20.h"

extern u16 D_main_bss_80152A10;

void resetSongSubsystemCounter(void) {
    D_main_bss_80152A10 = 0;
}

INCLUDE_ASM("asm/nonmatchings/main/97D20", bindMacroIdsToSoundGroup);

INCLUDE_ASM("asm/nonmatchings/main/97D20", registerSndMacroTable);

INCLUDE_ASM("asm/nonmatchings/main/97D20", registerSndCurveTable);

INCLUDE_ASM("asm/nonmatchings/main/97D20", registerSndSampleTable);

struct UnkSndMidiSetupEntry {
    u16 unk0;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u8 unk6;
    u8 unk7;
    u8 unk8;
    u8 pad9[3];
};

struct UnkSndMidiSetupTable {
    u16 count;
    u8 pad2[2];
    struct UnkSndMidiSetupEntry entries[1];
};

void factor5SortedTableInsertVoiceRecord(u16, u16, u8, u8, u8, u8, u8);

void applySndMidiSetupRecords(struct UnkSndMidiSetupTable *arg0) {
    s32 i;

    for (i = 0; i < arg0->count; i++) {
        factor5SortedTableInsertVoiceRecord(arg0->entries[i].unk0, arg0->entries[i].unk2, arg0->entries[i].unk7,
                                            arg0->entries[i].unk6, arg0->entries[i].unk5, arg0->entries[i].unk4,
                                            arg0->entries[i].unk8);
    }
}

struct UnkSndMidiSetupRecord {
    u16 count;
    u8 pad2[2];
    u16 id;
    u8 pad6[6];
};

void factor5SortedTableRemoveVoiceRecord(u16);

void releaseSndMidiSetupRecords(struct UnkSndMidiSetupRecord *arg0) {
    s32 i;

    for (i = 0; i < arg0->count; i++) {
        factor5SortedTableRemoveVoiceRecord(arg0[i].id);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/97D20", parseSndFiles);

INCLUDE_ASM("asm/nonmatchings/main/97D20", unloadLastSndFileGroup);

INCLUDE_ASM("asm/nonmatchings/main/97D20", returnZeroAudioStub);

INCLUDE_ASM("asm/nonmatchings/main/97D20", playSongByIdLockCtl);

INCLUDE_ASM("asm/nonmatchings/main/97D20", playSongById);

INCLUDE_ASM("asm/nonmatchings/main/97D20", fake_func_80097D58);
