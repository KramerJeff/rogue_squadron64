#include "common.h"

#include "main/97D20.h"

extern u16 D_main_bss_80152A10;

void resetSongSubsystemCounter(void) {
    D_main_bss_80152A10 = 0;
}


s32 factor5SortedTableInsertValue(u16, s32);
s32 factor5SortedTableInsertTaggedValue(u16, s32, u16);
s32 factor5SecondSortedTableInsertValue(u16, s32);
s32 factor5SortedTableInsertWidePair(u16, s32, s32);
u8 *relocateSndPointer(u8 *);

static inline u8 *findSndChunkById(u8 *p, u16 id) {
    while (*(s32 *)p != -1) {
        if (*(u16 *)(p + 4) == id) {
            return p;
        }
        p += *(s32 *)p;
    }
    return NULL;
}

void bindMacroIdsToSoundGroup(u16 *arg0, u8 *arg1) {
    u8 *chunk;

    while (*arg0 != 0xFFFF) {
        chunk = findSndChunkById(arg1 + *(s32 *)(arg1 + 4), *arg0);
        if (chunk != NULL) {
            factor5SecondSortedTableInsertValue(*arg0, (s32)(chunk + 8));
        }
        arg0++;
    }
}

void registerSndMacroTable(u16 *arg0, u8 *arg1) {
    u8 *chunk;

    while (*arg0 != 0xFFFF) {
        chunk = findSndChunkById(arg1 + *(s32 *)(arg1 + 8), *arg0);
        if (chunk != NULL) {
            factor5SortedTableInsertValue(*arg0, (s32)(chunk + 8));
        }
        arg0++;
    }
}

void registerSndCurveTable(u16 *arg0, u8 *arg1) {
    u8 *chunk;

    while (*arg0 != 0xFFFF) {
        chunk = findSndChunkById(arg1 + *(s32 *)(arg1 + 0xC), *arg0);
        if (chunk != NULL) {
            factor5SortedTableInsertTaggedValue(*arg0, (s32)(chunk + 0xC), *(u16 *)(chunk + 0xA));
        }
        arg0++;
    }
}

static inline u8 *findSndSampleById(u8 *table, u16 id, s32 *out, u8 *base) {
    while (*(u16 *)table != 0xFFFF) {
        if (*(u16 *)table == id) {
            *out = (s32)(base + *(s32 *)(table + 4));
            return table + 8;
        }
        table += 0x18;
    }
    return NULL;
}

void registerSndSampleTable(u16 *arg0, u8 *arg1, u8 *arg2) {
    u8 *entry;
    s32 addr;

    arg1 = relocateSndPointer(arg1);
    while (*arg0 != 0xFFFF) {
        entry = findSndSampleById(arg2, *arg0, &addr, arg1);
        if (entry != NULL) {
            factor5SortedTableInsertWidePair(*arg0, (s32)entry, addr);
        }
        arg0++;
    }
}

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

s32 returnZeroAudioStub(void) {
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/main/97D20", playSongByIdLockCtl);

INCLUDE_ASM("asm/nonmatchings/main/97D20", playSongById);

INCLUDE_ASM("asm/nonmatchings/main/97D20", fake_func_80097D58);
