#include "common.h"

#include "main/97D20.h"
#include "main/84830.h"

extern s16 D_main_bss_80152A10;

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

inline void bindMacroIdsToSoundGroup(u16 *arg0, u8 *arg1) {
    u8 *chunk;

    while (*arg0 != 0xFFFF) {
        chunk = findSndChunkById(arg1 + *(s32 *)(arg1 + 4), *arg0);
        if (chunk != NULL) {
            factor5SecondSortedTableInsertValue(*arg0, (s32)(chunk + 8));
        }
        arg0++;
    }
}

inline void registerSndMacroTable(u16 *arg0, u8 *arg1) {
    u8 *chunk;

    while (*arg0 != 0xFFFF) {
        chunk = findSndChunkById(arg1 + *(s32 *)(arg1 + 8), *arg0);
        if (chunk != NULL) {
            factor5SortedTableInsertValue(*arg0, (s32)(chunk + 8));
        }
        arg0++;
    }
}

inline void registerSndCurveTable(u16 *arg0, u8 *arg1) {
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

inline void registerSndSampleTable(u16 *arg0, u8 *arg1, u8 *arg2) {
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

inline void applySndMidiSetupRecords(struct UnkSndMidiSetupTable *arg0) {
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

inline void releaseSndMidiSetupRecords(struct UnkSndMidiSetupRecord *arg0) {
    s32 i;

    for (i = 0; i < arg0->count; i++) {
        factor5SortedTableRemoveVoiceRecord(arg0[i].id);
    }
}

/* a one-member struct: indexing a plain pointer array strength-reduces differently */
extern struct SndGroupSlot { u8 *data; } D_main_bss_801529D0[];
s32 factor5BucketedTableInsertEntry(u16, s32);

static inline void insertSndBucketedEntries(u16 *ids, u8 *base) {
    u8 *chunk;

    while (*ids != 0xFFFF) {
        chunk = findSndChunkById(base + *(s32 *)base, *ids);
        if (chunk != NULL) {
            factor5BucketedTableInsertEntry(*ids, (s32)(chunk + 8));
        }
        ids++;
    }
}

s32 parseSndFiles(u8 *arg0, u16 id, u8 *arg2, u8 *arg3, u8 *base) {
    u8 *p;

    if (gMusyXActiveFlag != 0) {
        p = arg0;
        while (*(s32 *)p != -1) {
            if (*(u16 *)(p + 4) == id) {
                D_main_bss_801529D0[D_main_bss_80152A10].data = p;
                insertSndBucketedEntries((u16 *)(*(s32 *)(p + 8) + (s32)p + 8), base);
                registerSndSampleTable((u16 *)(*(s32 *)(p + 0xC) + (s32)p + 8), arg2, arg3);
                bindMacroIdsToSoundGroup((u16 *)(*(s32 *)(p + 0x10) + (s32)p + 8), base);
                registerSndMacroTable((u16 *)(*(s32 *)(p + 0x14) + (s32)p + 8), base);
                registerSndCurveTable((u16 *)(*(s32 *)(p + 0x18) + (s32)p + 8), base);
                if (*(u16 *)(p + 6) == 1) {
                    applySndMidiSetupRecords((struct UnkSndMidiSetupTable *)(*(s32 *)(p + 0x1C) + (s32)p + 8));
                }
                D_main_bss_80152A10++;
                return 1;
            }
            p += *(s32 *)p;
        }
    }
    return 0;
}

s32 factor5BucketedTableRemoveEntry(u16);
s32 factor5SortedTableRemoveWidePair(u16);
s32 factor5SecondSortedTableRemoveValue(u16);
s32 factor5SortedTableRemoveValue(u16);
s32 factor5SortedTableRemoveTaggedValue(u16);

static inline void removeSndBucketedEntries(u16 *ids) {
    while (*ids != 0xFFFF) {
        factor5BucketedTableRemoveEntry(*ids);
        ids++;
    }
}

static inline void removeSndSampleEntries(u16 *ids) {
    while (*ids != 0xFFFF) {
        factor5SortedTableRemoveWidePair(*ids);
        ids++;
    }
}

static inline void removeSndMacroIdBindings(u16 *ids) {
    while (*ids != 0xFFFF) {
        factor5SecondSortedTableRemoveValue(*ids);
        ids++;
    }
}

static inline void removeSndMacroEntries(u16 *ids) {
    while (*ids != 0xFFFF) {
        factor5SortedTableRemoveValue(*ids);
        ids++;
    }
}

static inline void removeSndCurveEntries(u16 *ids) {
    while (*ids != 0xFFFF) {
        factor5SortedTableRemoveTaggedValue(*ids);
        ids++;
    }
}

s32 unloadLastSndFileGroup(void) {
    u8 *e;
    s16 n;
    s32 offset;

    if (gMusyXActiveFlag != 0 && D_main_bss_80152A10 != 0) {
        n = D_main_bss_80152A10 - 1;
        e = D_main_bss_801529D0[n].data;
        offset = *(s32 *)(e + 8);
        D_main_bss_80152A10 = n;
        removeSndBucketedEntries((u16 *)(offset + (s32)e + 8));
        removeSndSampleEntries((u16 *)(*(s32 *)(e + 0xC) + (s32)e + 8));
        removeSndMacroIdBindings((u16 *)(*(s32 *)(e + 0x10) + (s32)e + 8));
        removeSndMacroEntries((u16 *)(*(s32 *)(e + 0x14) + (s32)e + 8));
        removeSndCurveEntries((u16 *)(*(s32 *)(e + 0x18) + (s32)e + 8));
        if (*(u16 *)(e + 6) == 1) {
            releaseSndMidiSetupRecords((struct UnkSndMidiSetupRecord *)(*(s32 *)(e + 0x1C) + (s32)e + 8));
        }
        return 1;
    }
    return 0;
}

s32 returnZeroAudioStub(void) {
    return 0;
}

struct SNG_file_header;
struct SongStartOpts;
s32 startSongSequence(u8 *, u8 *, u8 *, struct SNG_file_header *, struct SongStartOpts *);
void factor5MutexAcquire(void);
void factor5MutexRelease(void);

inline s32 playSongByIdLockCtl(u16 id, u16 songId, struct SNG_file_header *file, struct SongStartOpts *opts, u8 noLock) {
    s32 i;
    u8 *e;
    u8 *chan;
    u8 *tbl0;
    u8 *tbl1;
    u32 wanted;
    s32 ret;

    if (gMusyXActiveFlag != 0) {
        for (i = 0; i < D_main_bss_80152A10; i++) {
            wanted = id; /* matching: this local makes the andi of id get hoisted out of the loop */
            e = D_main_bss_801529D0[i].data;
            if (*(u16 *)(e + 4) == wanted) {
                if (*(u16 *)(e + 6) != 0) {
                    return -1;
                }
                chan = e + (*(s32 *)(e + 0x24) + 8);
                tbl0 = e + (*(s32 *)(e + 0x1C) + 8);
                tbl1 = e + (*(s32 *)(e + 0x20) + 8);
                while (*(u16 *)chan != 0xFFFF) {
                    if (*(u16 *)chan == songId) {
                        if (noLock) {
                            ret = startSongSequence(tbl0, tbl1, chan, file, opts);
                        } else {
                            factor5MutexAcquire();
                            ret = startSongSequence(tbl0, tbl1, chan, file, opts);
                            factor5MutexRelease();
                        }
                        return ret;
                    }
                    chan += 0x84;
                }
                return -1;
            }
        }
    }
    return -1;
}

s32 playSongById(u16 id, u16 songId, struct SNG_file_header *file, struct SongStartOpts *opts) {
    return playSongByIdLockCtl(id, songId, file, opts, 0);
}

INCLUDE_ASM("asm/nonmatchings/main/97D20", fake_func_80097D58);
