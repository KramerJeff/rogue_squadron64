// MusyX sound-group stack (the group part of MusyX s_data.c). sndPushGroup finds a group in proj_SND and
// registers its macros, samples, curves, keymaps and layers (pool_SND / sdir_SND / samp_SND) and, for an SFX
// group (type 1), its FX table; sndPopGroup removes the top group again. seqPlaySong / sndSeqPlay find a song
// group on the stack and its MIDI setup, then start the song with seqStartPlay (song_sequencer.c).
// Entry points: dataInitStack, sndPushGroup, sndPopGroup, sndSeqPlay, seqPlaySong.
#include "common.h"

#include "main/snd_file_parsing.h"
#include "main/musyx_synth.h"

/* a one-member struct: indexing a plain pointer array strength-reduces differently */
struct SndGroupSlot { u8 *data; };

struct SndGroupSlot gSndGroupStack[16];
s16 gSndGroupStackDepth;

void dataInitStack(void) {
    gSndGroupStackDepth = 0;
}


u8 *hwTransAddr(u8 *);

// Walks a pool_SND section (size-prefixed chunks, -1 ends it) for the chunk with this id (MusyX GetPoolAddr).
static inline u8 *findPoolChunkById(u8 *chunk, u16 id) {
    while (*(s32 *)chunk != -1) {
        if (*(u16 *)(chunk + 4) == id) {
            return chunk;
        }
        chunk += *(s32 *)chunk;
    }
    return NULL;
}

inline void InsertCurves(u16 *ref, u8 *pool) {
    u8 *chunk;

    while (*ref != 0xFFFF) {
        chunk = findPoolChunkById(pool + *(s32 *)(pool + 4), *ref);
        if (chunk != NULL) {
            dataInsertCurve(*ref, (s32)(chunk + 8));
        }
        ref++;
    }
}

inline void InsertKeymaps(u16 *ref, u8 *pool) {
    u8 *chunk;

    while (*ref != 0xFFFF) {
        chunk = findPoolChunkById(pool + *(s32 *)(pool + 8), *ref);
        if (chunk != NULL) {
            dataInsertKeymap(*ref, (s32)(chunk + 8));
        }
        ref++;
    }
}

inline void InsertLayers(u16 *ref, u8 *pool) {
    u8 *chunk;

    while (*ref != 0xFFFF) {
        chunk = findPoolChunkById(pool + *(s32 *)(pool + 0xC), *ref);
        if (chunk != NULL) {
            dataInsertLayer(*ref, (s32)(chunk + 0xC), *(u16 *)(chunk + 0xA));
        }
        ref++;
    }
}

// Walks sdir_SND (0x18-byte entries, id 0xFFFF ends it); *sampleAddr gets the entry's sample offset added to samples.
static inline u8 *findSdirEntryById(u8 *sdir, u16 id, s32 *sampleAddr, u8 *samples) {
    while (*(u16 *)sdir != 0xFFFF) {
        if (*(u16 *)sdir == id) {
            *sampleAddr = (s32)(samples + *(s32 *)(sdir + 4));
            return sdir + 8;
        }
        sdir += 0x18;
    }
    return NULL;
}

inline void InsertSamples(u16 *ref, u8 *samples, u8 *sdir) {
    u8 *entry;
    s32 addr;

    samples = hwTransAddr(samples);
    while (*ref != 0xFFFF) {
        entry = findSdirEntryById(sdir, *ref, &addr, samples);
        if (entry != NULL) {
            dataInsertSDir(*ref, (s32)entry, addr);
        }
        ref++;
    }
}

// MusyX FX_TAB, padded to 0xC bytes.
struct SndFxTabEntry {
    u16 id;
    u16 macro;
    u8 maxVoices;
    u8 priority;
    u8 volume;
    u8 panning;
    u8 key;
    u8 pad9[3];
};

// MusyX FX_DATA: the FX table of an SFX group.
struct SndFxData {
    u16 count;
    u8 pad2[2];
    struct SndFxTabEntry entries[1];
};


inline void InsertFXTab(struct SndFxData *fxData) {
    s32 i;

    for (i = 0; i < fxData->count; i++) {
        dataInsertFX(fxData->entries[i].id, fxData->entries[i].macro, fxData->entries[i].panning,
                                            fxData->entries[i].volume, fxData->entries[i].priority, fxData->entries[i].maxVoices,
                                            fxData->entries[i].key);
    }
}

// The same FX table seen as 0xC-byte records: record i's id is entries[i].id.
struct SndFxRemoveView {
    u16 count;
    u8 pad2[2];
    u16 id;
    u8 pad6[6];
};


inline void RemoveFXTab(struct SndFxRemoveView *fxData) {
    s32 i;

    for (i = 0; i < fxData->count; i++) {
        dataRemoveFX(fxData[i].id);
    }
}

static inline void InsertMacros(u16 *ref, u8 *pool) {
    u8 *chunk;

    while (*ref != 0xFFFF) {
        chunk = findPoolChunkById(pool + *(s32 *)pool, *ref);
        if (chunk != NULL) {
            dataInsertMacro(*ref, (s32)(chunk + 8));
        }
        ref++;
    }
}

s32 sndPushGroup(u8 *prjData, u16 gid, u8 *samples, u8 *sdir, u8 *pool) {
    u8 *group;

    if (gMusyXActiveFlag != 0) {
        group = prjData;
        while (*(s32 *)group != -1) {
            if (*(u16 *)(group + 4) == gid) {
                gSndGroupStack[gSndGroupStackDepth].data = group;
                InsertMacros((u16 *)(*(s32 *)(group + 8) + (s32)group + 8), pool);
                InsertSamples((u16 *)(*(s32 *)(group + 0xC) + (s32)group + 8), samples, sdir);
                InsertCurves((u16 *)(*(s32 *)(group + 0x10) + (s32)group + 8), pool);
                InsertKeymaps((u16 *)(*(s32 *)(group + 0x14) + (s32)group + 8), pool);
                InsertLayers((u16 *)(*(s32 *)(group + 0x18) + (s32)group + 8), pool);
                if (*(u16 *)(group + 6) == 1) {
                    InsertFXTab((struct SndFxData *)(*(s32 *)(group + 0x1C) + (s32)group + 8));
                }
                gSndGroupStackDepth++;
                return 1;
            }
            group += *(s32 *)group;
        }
    }
    return 0;
}


static inline void RemoveMacros(u16 *ref) {
    while (*ref != 0xFFFF) {
        dataRemoveMacro(*ref);
        ref++;
    }
}

static inline void RemoveSamples(u16 *ref) {
    while (*ref != 0xFFFF) {
        dataRemoveSDir(*ref);
        ref++;
    }
}

static inline void RemoveCurves(u16 *ref) {
    while (*ref != 0xFFFF) {
        dataRemoveCurve(*ref);
        ref++;
    }
}

static inline void RemoveKeymaps(u16 *ref) {
    while (*ref != 0xFFFF) {
        dataRemoveKeymap(*ref);
        ref++;
    }
}

static inline void RemoveLayers(u16 *ref) {
    while (*ref != 0xFFFF) {
        dataRemoveLayer(*ref);
        ref++;
    }
}

s32 sndPopGroup(void) {
    u8 *group;
    s16 depth;
    s32 macroOff;

    if (gMusyXActiveFlag != 0 && gSndGroupStackDepth != 0) {
        depth = gSndGroupStackDepth - 1;
        group = gSndGroupStack[depth].data;
        macroOff = *(s32 *)(group + 8);
        gSndGroupStackDepth = depth;
        RemoveMacros((u16 *)(macroOff + (s32)group + 8));
        RemoveSamples((u16 *)(*(s32 *)(group + 0xC) + (s32)group + 8));
        RemoveCurves((u16 *)(*(s32 *)(group + 0x10) + (s32)group + 8));
        RemoveKeymaps((u16 *)(*(s32 *)(group + 0x14) + (s32)group + 8));
        RemoveLayers((u16 *)(*(s32 *)(group + 0x18) + (s32)group + 8));
        if (*(u16 *)(group + 6) == 1) {
            RemoveFXTab((struct SndFxRemoveView *)(*(s32 *)(group + 0x1C) + (s32)group + 8));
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
s32 seqStartPlay(u8 *, u8 *, u8 *, struct SNG_file_header *, struct SongStartOpts *);
void hwDisableIrq(void);
void hwEnableIrq(void);

inline s32 seqPlaySong(u16 gid, u16 sid, struct SNG_file_header *arrFile, struct SongStartOpts *para, u8 irqCall) {
    s32 i;
    u8 *group;
    u8 *midiSetup;
    u8 *normPage;
    u8 *drumPage;
    u32 wanted;
    s32 seqId;

    if (gMusyXActiveFlag != 0) {
        for (i = 0; i < gSndGroupStackDepth; i++) {
            wanted = gid; /* matching: this local makes the andi of gid get hoisted out of the loop */
            group = gSndGroupStack[i].data;
            if (*(u16 *)(group + 4) == wanted) {
                if (*(u16 *)(group + 6) != 0) {
                    return -1;
                }
                midiSetup = group + (*(s32 *)(group + 0x24) + 8);
                normPage = group + (*(s32 *)(group + 0x1C) + 8);
                drumPage = group + (*(s32 *)(group + 0x20) + 8);
                while (*(u16 *)midiSetup != 0xFFFF) {
                    if (*(u16 *)midiSetup == sid) {
                        if (irqCall) {
                            seqId = seqStartPlay(normPage, drumPage, midiSetup, arrFile, para);
                        } else {
                            hwDisableIrq();
                            seqId = seqStartPlay(normPage, drumPage, midiSetup, arrFile, para);
                            hwEnableIrq();
                        }
                        return seqId;
                    }
                    midiSetup += 0x84;
                }
                return -1;
            }
        }
    }
    return -1;
}

s32 sndSeqPlay(u16 gid, u16 sid, struct SNG_file_header *arrFile, struct SongStartOpts *para) {
    return seqPlaySong(gid, sid, arrFile, para, 0);
}

INCLUDE_ASM("asm/nonmatchings/main/snd_file_parsing", fake_func_80097D58);
