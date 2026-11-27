#include "common.h"

#include "main/97D20.h"

INCLUDE_ASM("asm/nonmatchings/main/97D20", resetSongSubsystemCounter);

INCLUDE_ASM("asm/nonmatchings/main/97D20", bindMacroIdsToSoundGroup);

INCLUDE_ASM("asm/nonmatchings/main/97D20", registerSndMacroTable);

INCLUDE_ASM("asm/nonmatchings/main/97D20", registerSndCurveTable);

INCLUDE_ASM("asm/nonmatchings/main/97D20", registerSndSampleTable);

INCLUDE_ASM("asm/nonmatchings/main/97D20", applySndMidiSetupRecords);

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
