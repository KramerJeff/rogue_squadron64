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

struct SongBank {
    u8 *tbl;      /* 0x00 */
    u8 map[0x80]; /* 0x04 */
}; // size 0x84, two of them at song+0x4

struct SongFaderPair {
    u8 ch;
    u8 val;
};

struct SongStartOpts {
    u32 flags;                    /* 0x00 */
    s32 unk04;                    /* 0x04 */
    s32 unk08;                    /* 0x08 */
    u16 unk0C;                    /* 0x0C */
    u16 unk0E;                    /* 0x0E */
    u8 unk10;                     /* 0x10 */
    u8 unk11;                     /* 0x11 */
    u8 unk12;                     /* 0x12 */
    u8 pad13;                     /* 0x13 */
    struct SongFaderPair *unk14;  /* 0x14 */
    u8 unk18;                     /* 0x18 */
    u8 pad19[3];                  /* 0x19 */
    u8 *unk1C;                    /* 0x1C */
};

extern u8 D_main_bss_80141AD8[];
void resetChannelStateRecord(u8, u8);
void setChannelNoteCell(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
void setTrackVoiceTickBudget(u32 arg0, u8 arg1);

static inline void initSongBank(u8 *map, u8 *ent) {
    u8 i;
    u8 p;

    for (i = 0; i < 0x80; i++) {
        map[i] = 0xFF;
    }
    i = 0;
    while ((p = ent[5]) != 0xFF) {
        map[p] = i;
        ent += 8;
        i++;
    }
}

static inline void songProgramChangeS(struct D_main_bss_80149A00_type *song, u8 ch, u8 prog) {
    if (ch != 9) {
        u8 *ent;

        prog = ((struct SongBank *) song->unk004)[0].map[prog];
        if (prog != 0xFF) {
            ((u32 *) &song->unkE78[2])[ch] =
                (ent = (u8 *) ((prog * 8) + (u32) ((struct SongBank *) song->unk004)[0].tbl),
                 (*(u16 *) ent << 16) | (ent[2] << 8) | ent[3]);
        }
    } else {
        u8 *ent;

        prog = ((struct SongBank *) song->unk004)[1].map[prog];
        if (prog != 0xFF) {
            ent = (u8 *) ((prog * 8) + (u32) ((struct SongBank *) song->unk004)[1].tbl);
            ((u32 *) &song->unkE78[2])[ch] = (*(u16 *) ent << 16) | (ent[2] << 8) | ent[3];
        }
    }
}

static inline u32 assignNewSongHandle(u32 slot) {
    u32 handle;
    u32 j;

    do {
        handle = D_main_bss_801499F0;
        D_main_bss_801499F0 = (handle + 1) & 0x7FFFFFFF;
        for (j = 0; j < 8; j++) {
            if (D_main_bss_8014A8C1[j].v == 0 && D_main_bss_80149A00[j].unk000 == handle) {
                handle = -1;
                break;
            }
        }
    } while (handle == -1);
    D_main_bss_80149A00[slot].unk000 = handle;
    return handle;
}

INCLUDE_ASM("asm/nonmatchings/main/94F50", startSongSequence);

#if 0
// NON_MATCHING: score 24 - only the new-handle loop differs: target copies slot (s5->a1) before the loop and the loaded counter (v0->a0) before the increment, which look like inline-param copies; everything above matches
s32 startSongSequence(u8 *tbl0, u8 *tbl1, u8 *chan, struct SNG_file_header *file, struct SongStartOpts *opts) {
    struct D_main_bss_80149A00_type *song;
    u32 slot;
    s32 i;
    s32 k;
    u32 *trk;
    u32 handle;
    u32 j;
    u32 tempo;
    struct SNG_unk0C_type *ev0;
    u8 *tbl;
    u8 *map;

    for (slot = 0; slot < 8; slot++) {
        if (D_main_bss_8014A8C1[slot].v != 0) {
            break;
        }
    }
    if (slot == 8) {
        goto fail;
    }
    song = &D_main_bss_80149A00[slot];
    ((struct SongBank *) song->unk004)[0].tbl = tbl0;
    *(u8 *) &song->unkEF0[1] = 0;
    ((struct SongBank *) song->unk004)[1].tbl = tbl1;
    song->SNG_file = file;
    initSongBank(((struct SongBank *) song->unk004)[0].map, ((struct SongBank *) song->unk004)[0].tbl);
    initSongBank(((struct SongBank *) song->unk004)[1].map, ((struct SongBank *) song->unk004)[1].tbl);
    song->unkEC4 = slot + 0x17;
    for (i = 0; i < 0x40; i++) {
        song->unk528[i] = song->unkEC4;
    }
    if (opts == NULL) {
        song->unk110[0] = -1;
        song->unk110[1] = -1;
        song->unkEC2 = 0x100;
    } else {
        if (opts->flags & 1) {
            song->unk110[0] = opts->unk04;
            song->unk110[1] = opts->unk08;
        } else {
            song->unk110[0] = -1;
            song->unk110[1] = -1;
        }
        if (opts->flags & 2) {
            song->unkEC2 = opts->unk0C;
        } else {
            song->unkEC2 = 0x100;
        }
        if (opts->flags & 8) {
            for (i = 0; i < opts->unk12; i++) {
                song->unk528[opts->unk14[i].ch] = opts->unk14[i].val;
                setAudioFaderState(opts->unk14[i].val, 0);
            }
        }
        if (opts->flags & 4) {
            dispatchAudioCommand(opts->unk10, opts->unk0E, song->unkEC4, 0, 0);
            for (i = 0; i < opts->unk18; i++) {
                dispatchAudioCommand(opts->unk10, opts->unk0E, opts->unk1C[i], 0, 0);
            }
        }
    }
    song->unk110[5] = tempo = file->unk10;
    setTrackVoiceTickBudget(tempo, slot);
    ev0 = (struct SNG_unk0C_type *) ((u32) file->unk0C + (u32) file);
    song->unkE70 = 0;
    song->unkE74 = 0;
    song->unkEC5 = 0;
    song->unkE68 = ev0;
    song->unkE6C = ev0;
    trk = (u32 *) ((u32) file->unk00 + (u32) file);
    for (i = 0; i < 0x40; i++) {
        D_main_bss_80141AD8[i] = 0x7F;
        song->unk128[i].unk08 = 0;
        song->unk128[i].unk0C = 0;
        song->unk568[i].unk08 = NULL;
        song->unk568[i].unk0C = NULL;
        song->unk568[i].unk10 = NULL;
        if (trk[i] != 0) {
            struct SNG_unk00_type *t = (struct SNG_unk00_type *) (trk[i] + (u32) file);

            song->unk128[i].unk00 = t;
            song->unk128[i].unk04 = t;
        } else {
            song->unk128[i].unk00 = NULL;
            song->unk128[i].unk04 = NULL;
        }
    }
    song->unkE78[0] = NULL;
    song->unkE78[1] = NULL;
    for (i = 0; i < 0x10; i++) {
        resetChannelStateRecord(i, slot);
    }
    handle = -1;
    for (i = 0xF; i >= 0; i--) {
        ((u32 *) &song->unkE78[2])[i] = handle;
    }
    tbl = ((struct SongBank *) song->unk004)[0].tbl;
    map = ((struct SongBank *) song->unk004)[0].map;
    for (k = 0; k < 2; k++) {
        for (i = 0; i < 0x80; i++) {
            u8 idx;
            u8 *ent;

            idx = map[i];
            if (idx != 0xFF) {
                ent = (u8 *) ((idx * 8) + (u32) tbl);
                if (ent[4] != 0xFF) {
                    ((u32 *) &song->unkE78[2])[ent[4]] = (*(u16 *) ent << 16) | (ent[2] << 8) | ent[3];
                }
            }
        }
        tbl = ((struct SongBank *) song->unk004)[1].tbl;
        map = ((struct SongBank *) song->unk004)[1].map;
    }
    if (chan != NULL) {
        for (i = 0; i < 0x10; i++) {
            songProgramChangeS(song, i, chan[i * 8 + 4]);
            setChannelNoteCell(7, i, slot, chan[i * 8 + 5]);
            setChannelNoteCell(10, i, slot, chan[i * 8 + 6]);
            setChannelNoteCell(0x5B, i, slot, chan[i * 8 + 7]);
            setChannelNoteCell(0x5D, i, slot, chan[i * 8 + 8]);
        }
    }
    song->unkEC6 = 0;
    if (opts == NULL || !(opts->flags & 0x10)) {
        song->unkEC0 = 1;
    }
    handle = assignNewSongHandle(slot);
    song->unkEC1 = 0;
    return handle;
fail:
    return -1;
}
#endif

s32 dispatchSequencerNoteEvent(s32, u8, u8, u8, s32, s32, s32, s32, s32, s32);
struct SongCmd;
void processSongByHandle(struct SongCmd *, s32 *, s32);
void setChannelNoteCell(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
extern s32 D_main_bss_801499F4;
extern u8 D_main_bss_801499F8;
extern u8 D_main_bss_801529CB;

struct SongTimePair {
    u32 frac;
    u32 time;
};

static inline struct D_main_bss_801511C0_type *allocSongEvent(void) {
    struct D_main_bss_801511C0_type *ev;

    ev = D_main_bss_801529C4;
    if (ev != NULL) {
        D_main_bss_801529C4 = ev->unk00;
        if (D_main_bss_801529C4 != NULL) {
            D_main_bss_801529C4->unk04 = NULL;
        }
        ev->unk04 = NULL;
        ev->unk00 = D_main_bss_801529C0->unkE78[0];
        if (ev->unk00 != NULL) {
            D_main_bss_801529C0->unkE78[0]->unk04 = ev;
        }
        D_main_bss_801529C0->unkE78[0] = ev;
    }
    return ev;
}

static inline void songProgramChange(u8 ch, u8 prog) {
    if (ch != 9) {
        u8 idx;
        u8 *ent;

        idx = ((struct SongBank *) D_main_bss_801529C0->unk004)[0].map[prog];
        if (idx != 0xFF) {
            ((u32 *) &D_main_bss_801529C0->unkE78[2])[ch] =
                (ent = (u8 *) ((idx * 8) + (u32) ((struct SongBank *) D_main_bss_801529C0->unk004)[0].tbl),
                 (*(u16 *) ent << 16) | (ent[2] << 8) | ent[3]);
        }
    } else {
        u8 idx;
        u8 *ent;

        idx = ((struct SongBank *) D_main_bss_801529C0->unk004)[1].map[prog];
        if (idx != 0xFF) {
            ent = (u8 *) ((idx * 8) + (u32) ((struct SongBank *) D_main_bss_801529C0->unk004)[1].tbl);
            ((u32 *) &D_main_bss_801529C0->unkE78[2])[ch] = (*(u16 *) ent << 16) | (ent[2] << 8) | ent[3];
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/main/94F50", stepActiveSongTracks);

#if 0
// NON_MATCHING: score 7 - target copies a & 0x7F (a0) to v1 for the inline prog param (ch!=9 arm uses the copy, ch==9 the original); the prog-reusing songProgramChangeS that gives this copy in startSongSequence does not keep it here (see report)
s32 stepActiveSongTracks(void) {
    s32 i;
    s32 active;
    struct D_main_bss_80149A00_type *song;
    struct SNG_unk04_unkC_type *ev;
    s32 a;
    s32 b;
    u8 ch;
    s32 chan;
    s32 voice;
    struct D_main_bss_801511C0_type *node;

    active = 0;
    for (i = 0; i < 0x40; i++) {
        if (D_main_bss_801529C0->unk568[i].unk08 != NULL) {
            D_main_bss_801499F4++;
            active = 1;
            while (D_main_bss_801529C0->unk568[i].unk08 != NULL) {
                song = D_main_bss_801529C0;
                ev = song->unk568[i].unk08;
                if ((u32) (song->unk568[i].unk04 + song->unk110[4]) < ev->unk0) {
                    break;
                }
                a = ev->unk6;
                b = ev->unk7;
                ch = song->unk568[i].unk20;
                if ((a == 0xFF) & (b == 0xFF)) {
                    song->unk568[i].unk08 = NULL;
                    continue;
                }
                if ((((u32) a >> 7) & 1) & (b == 0)) {
                    songProgramChange(ch, ev->unk6 & 0x7F);
                } else if ((((u32) a >> 7) & 1) & (b == 1)) {
                    setChannelNoteCell(0x82, ch, D_main_bss_801529CB, a & 0x7F);
                } else if ((a & 0x80) && (b & 0x80)) {
                    if ((b & 0x7F) == 0x68) {
                        if (*(u8 *) &song->unkEF0[1] != 0) {
                        processSongByHandle((struct SongCmd *) song->unkEC8, (s32 *) song->unkEF0[0], 1);
                        *(u8 *) &D_main_bss_801529C0->unkEF0[1] = 0;
                        }
                    } else {
                        setChannelNoteCell(b & 0x7F, ch, D_main_bss_801529CB, a & 0x7F);
                    }
                } else {
                    chan = D_main_bss_801529C0->unk568[i].unk23;
                    if (D_main_bss_801529C0->unk110[chan / 32] & (1 << (chan & 0x1F))) {
                        voice = ((u32 *) &D_main_bss_801529C0->unkE78[2])[ch];
                        if (voice != -1) {
                            a += (s8) D_main_bss_801529C0->unk568[i].unk22;
                            a = (a < 0x80) ? ((a < 0) ? 0 : a) : 0x7F;
                            b += (s8) D_main_bss_801529C0->unk568[i].unk21;
                            b = (b < 0x80) ? ((b < 0) ? 0 : b) : 0x7F;
                            node = allocSongEvent();
                            if (node != NULL) {
                                voice = dispatchSequencerNoteEvent(voice, a, b, 0x40, ch, D_main_bss_801529CB, 0, chan,
                                                                   D_main_bss_801529C0->unk528[chan],
                                                                   D_main_bss_801499F8 ? -1 : 0);
                                if (voice != -1) {
                                    node->unk08 = voice;
                                    node->unk0C = D_main_bss_801529C0->unk568[i].unk08->unk0 + D_main_bss_801529C0->unk568[i].unk08->unk4;
                                    *(struct SongTimePair *) &node->unk10 = *(struct SongTimePair *) &D_main_bss_801529C0->unk568[i].unk00;
                                } else {
                                    if (node->unk00 != NULL) {
                                        node->unk00->unk04 = node->unk04;
                                    }
                                    if (node->unk04 != NULL) {
                                        node->unk04->unk00 = node->unk00;
                                    } else {
                                        D_main_bss_801529C0->unkE78[0] = node->unk00;
                                    }
                                    node->unk00 = D_main_bss_801529C4;
                                    if (D_main_bss_801529C4 != NULL) {
                                        D_main_bss_801529C4->unk04 = node;
                                    }
                                    node->unk04 = NULL;
                                    D_main_bss_801529C4 = node;
                                }
                            }
                        }
                    }
                }
                D_main_bss_801529C0->unk568[i].unk08++;
            }
        }
    }
    return active;
}
#endif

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
                } else {
                    if (b0 & 0x80) {
                        time = b1 | ((b0 & 0x7F) << 8);
                        len = 2;
                    } else {
                        time = b0 & 0xFF;
                        len = 1;
                    }
                    end = time + D_main_bss_801529C0->unk568[i].unk18;
                    if ((u32) (D_main_bss_801529C0->unk568[i].unk04 + D_main_bss_801529C0->unk110[4]) >= end) {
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
                    } else {
                        done = 1;
                    }
                }
            } while (!done);
        }
    }
}

void stepSongModulationLanes(void) {
    s32 i;
    u8 done;
    u8 *p;
    u8 *q;
    s32 b0;
    s32 b1;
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
                } else {
                    if (b0 & 0x80) {
                        delta = b1 | ((b0 & 0x7F) << 8);
                        len = 2;
                    } else {
                        delta = b0 & 0xFF;
                        len = 1;
                    }
                    end = D_main_bss_801529C0->unk568[i].unk1C + (s16) delta; // delta doubles as the time delta here (needed to match)
                    if ((u32) (D_main_bss_801529C0->unk568[i].unk04 + D_main_bss_801529C0->unk110[4]) >= end) {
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
                    } else {
                        done = 1;
                    }
                }
            } while (!done);
        }
    }
}

void updateSongTempoTickRate(u32 arg0);

s32 advanceSongRegion(void) {
    u32 *tbl;
    s32 i;
    u8 first;
    s32 active;
    struct D_main_bss_80149A00_type *song;
    struct SNG_unk00_type *ev;
    struct SNG_file_header *hdr;
    u32 trk;
    u16 track;
    u8 ch;

    first = 1;
    active = 0;
    for (i = 0; i < 0x40; i++) {
        song = D_main_bss_801529C0;
        if (song->unk128[i].unk04 != NULL) {
            active = 1;
            while ((u32) (song->unk128[i].unk0C + song->unk110[4]) >= song->unk128[i].unk04->unk0) {
                ev = song->unk128[i].unk04;
                track = ev->unk8;
                switch (track) {
                case 0xFFFF:
                    song->unk128[i].unk04 = NULL;
                    goto next;
                case 0xFFFE:
                    if (song->unkEC5 != 0) {
                        song->unk128[i].unk04 = NULL;
                        goto next;
                    }
                    // trk doubles as a scratch variable here and below (needed to match)
                    song->unk128[i].unk04 = song->unk128[i].unk00 + (trk = *(u16 *) &ev->unkA);
                    song->unk128[i].unk0C = song->SNG_file->unk14;
                    song->unk128[i].unk08 = 0;
                    if (first) {
                        first = 0;
                        updateSongTempoTickRate(song->SNG_file->unk14);
                        D_main_bss_801529C0->unkEC6++;
                    }
                    break;
                default:
                    hdr = song->SNG_file;
                    // the tbl temporary is needed to match (register choice of track)
                    tbl = (u32 *) ((u8 *) hdr->unk04 + (u32) hdr);
                    trk = tbl[track] + (u32) hdr;
                    song->unk568[i].unk04 = 0;
                    song->unk568[i].unk00 = 0;
                    song->unk568[i].unk08 = (struct SNG_unk04_unkC_type *) (trk + 0xC);
                    if (((struct SNG_unk04_type *) trk)->unk4 != NULL) {
                        song->unk568[i].unk0C = (u8 *) ((struct SNG_unk04_type *) trk)->unk4 + (u32) song->SNG_file;
                    } else {
                        song->unk568[i].unk0C = NULL;
                    }
                    D_main_bss_801529C0->unk568[i].unk18 = 0;
                    D_main_bss_801529C0->unk568[i].unk14 = 0x2000;
                    if (((struct SNG_unk04_type *) trk)->unk8 != NULL) {
                        D_main_bss_801529C0->unk568[i].unk10 = (u8 *) ((struct SNG_unk04_type *) trk)->unk8 + (u32) D_main_bss_801529C0->SNG_file;
                    } else {
                        D_main_bss_801529C0->unk568[i].unk10 = NULL;
                    }
                    D_main_bss_801529C0->unk568[i].unk1C = 0;
                    D_main_bss_801529C0->unk568[i].unk16 = 0;
                    D_main_bss_801529C0->unk568[i].unk20 = (D_main_bss_801529C0->SNG_file->unk08 + (u32) D_main_bss_801529C0->SNG_file)[i];
                    D_main_bss_801529C0->unk568[i].unk21 = ev->unkB;
                    D_main_bss_801529C0->unk568[i].unk22 = ev->unkA;
                    D_main_bss_801529C0->unk568[i].unk23 = i;
                    if (ev->unk4 != 0xFF) {
                        ch = D_main_bss_801529C0->unk568[i].unk20;
                        if (ch != 9) {
                            u8 idx;
                            u8 *ent;

                            idx = ((struct SongBank *) D_main_bss_801529C0->unk004)[0].map[ev->unk4];
                            if (idx != 0xFF) {
                                // ent is assigned inside the store so that the store address is computed first (needed to match)
                                ((u32 *) &D_main_bss_801529C0->unkE78[2])[ch] =
                                    (ent = (u8 *) ((idx * 8) + (u32) ((struct SongBank *) D_main_bss_801529C0->unk004)[0].tbl),
                                     (*(u16 *) ent << 16) | (ent[2] << 8) | ent[3]);
                            }
                        } else {
                            u8 idx;
                            u8 *ent;

                            idx = ((struct SongBank *) D_main_bss_801529C0->unk004)[1].map[ev->unk4];
                            if (idx != 0xFF) {
                                ent = (u8 *) ((idx * 8) + (u32) ((struct SongBank *) D_main_bss_801529C0->unk004)[1].tbl);
                                ((u32 *) &D_main_bss_801529C0->unkE78[2])[ch] = (*(u16 *) ent << 16) | (ent[2] << 8) | ent[3];
                            }
                        }
                    }
                    if (ev->unk5 != 0xFF) {
                        setChannelNoteCell(7, D_main_bss_801529C0->unk568[i].unk20, D_main_bss_801529CB, ev->unk5);
                    }
                    D_main_bss_801529C0->unk128[i].unk04++;
                    break;
                }
                song = D_main_bss_801529C0;
            }
            trk = D_main_bss_801529C0->unk128[i].unk08 + D_main_bss_801529C0->unk110[2];
            D_main_bss_801529C0->unk128[i].unk08 = trk & 0xFFFF;
            trk >>= 16;
            D_main_bss_801529C0->unk128[i].unk0C += trk + D_main_bss_801529C0->unk110[3];
        }
    next:;
    }
    return active;
}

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
    u32 t;

    t = ((u32) (D_main_bss_801529C0->unk110[5] * 0x600) / 240) * ((D_main_bss_80142038 << 0x10) / D_main_bss_801440C0);
    rate = t * D_main_bss_801529C0->unkEC2;
    t = rate >> 8; // reusing t is needed to match (keeps rate in v0)
    D_main_bss_801529C0->unk110[2] = (u16) t;
    D_main_bss_801529C0->unk110[3] = rate >> 24;
    D_main_bss_801529C0->unk110[4] = D_main_bss_801529C0->unk110[3] >> 1;
}

void updateSongTempoTickRate(u32 arg0) {
    D_main_bss_801529C0->unkE6C = D_main_bss_801529C0->unkE68;
    D_main_bss_801529C0->unkE74 = arg0;
    D_main_bss_801529C0->unkE70 = 0;
    applySongTempoEvents();
    computeSongTickRate();
}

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
            dispatchAudioCommand(arg0, arg1, D_main_bss_8014A8C4[arg2].v, arg3, handle);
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

struct SongCmd {
    s32 handle;   /* 0x00 */
    u16 unk04;    /* 0x04 */
    u16 pad06;    /* 0x06 */
    s32 handle2;  /* 0x08 */
    u16 unk0C;    /* 0x0C */
    u16 pad0E;    /* 0x0E */
    s32 unk10;    /* 0x10 */
    u16 unk14;    /* 0x14 */
    u16 unk16;    /* 0x16 */
    u8 unk18;     /* 0x18 */
    u8 pad19[3];  /* 0x19 */
    s32 unk1C;    /* 0x1C */
    s32 unk20;    /* 0x20 */
    u16 unk24;    /* 0x24 */
    u8 flags;     /* 0x26 */
    u8 pad27;     /* 0x27 */
}; // size 0x28, also kept at song+0xEC8

struct SongCmdView {
    struct SongCmd v;
    u8 pad[0xEF8 - 0x28];
};
extern struct SongCmdView D_main_bss_8014A8C8[];
extern struct SongSlotU8View D_main_bss_8014A8F4[];
s32 playSongById(u16, u16, s32, struct SongStartOpts *);
s32 playSongByIdLockCtl(u16, u16, s32, struct SongStartOpts *, s32);
void quiesceSongSlotCmd(s32);
void setSongParamPairCmd(s32, s32, s32);
void applySongU16ParamCmd(s32, u16);

static inline void queueAudioVoiceCmdInl(u8 arg0, u16 arg1, s32 arg2, u8 arg3) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        queueAudioVoiceCmdLocked(arg0, arg1, arg2, arg3);
        factor5MutexRelease();
    }
}

static inline void quiesceSongSlotCmdInl(s32 arg0) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        quiesceSongSlotCmd(arg0);
        factor5MutexRelease();
    }
}

static inline void setSongParamPairCmdInl(s32 arg0, s32 arg1, s32 arg2) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        setSongParamPairCmd(arg0, arg1, arg2);
        factor5MutexRelease();
    }
}

static inline void applySongU16ParamCmdInl(s32 arg0, u16 arg1) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        applySongU16ParamCmd(arg0, arg1);
        factor5MutexRelease();
    }
}

void processSongByHandle(struct SongCmd *cmd, s32 *out, s32 arg2) {
    struct SongStartOpts opts;
    s32 slot;
    s32 found;
    s32 h;
    s32 h2;

    slot = findSongSlotByHandleAlt(cmd->handle);
    if (slot == -1) {
        return;
    }
    if (cmd->flags & 4) {
        D_main_bss_8014A8C8[slot].v = *cmd;
        D_main_bss_8014A8F4[slot].v = 1;
        D_main_bss_8014A8F0[slot].v = (u32) out;
        D_main_bss_8014A8EE[slot].v &= ~4;
        *out = cmd->handle | 0x80000000;
        return;
    }
    if ((u8) arg2) {
        if (cmd->flags & 1) {
            queueAudioVoiceCmdLocked(0, cmd->unk04, cmd->handle, 2);
        } else if (cmd->flags & 0x40) {
            queueAudioVoiceCmdLocked(0, cmd->unk04, cmd->handle, 3);
        } else {
            queueAudioVoiceCmdLocked(0, cmd->unk04, cmd->handle, 1);
        }
    } else if (cmd->flags & 1) {
        queueAudioVoiceCmdInl(0, cmd->unk04, cmd->handle, 2);
    } else if (cmd->flags & 0x40) {
        queueAudioVoiceCmdInl(0, cmd->unk04, cmd->handle, 3);
    } else {
        queueAudioVoiceCmdInl(0, cmd->unk04, cmd->handle, 1);
    }
    if (out == NULL) {
        return;
    }
    if (cmd->flags & 2) {
        found = findSongSlotByHandleAlt(cmd->handle2);
        if (found != -1) {
            if ((u8) arg2) {
                quiesceSongSlotCmd(cmd->handle2);
                queueAudioVoiceCmdLocked(cmd->unk18, cmd->unk0C, cmd->handle2, 0);
                if (cmd->flags & 0x10) {
                    setSongParamPairCmd(cmd->handle2, cmd->unk1C, cmd->unk20);
                }
                if (cmd->flags & 0x20) {
                    applySongU16ParamCmd(cmd->handle2, cmd->unk24);
                }
            } else {
                quiesceSongSlotCmdInl(cmd->handle2);
                queueAudioVoiceCmdInl(cmd->unk18, cmd->unk0C, cmd->handle2, 0);
                if (cmd->flags & 0x10) {
                    setSongParamPairCmdInl(cmd->handle2, cmd->unk1C, cmd->unk20);
                }
                if (cmd->flags & 0x20) {
                    applySongU16ParamCmdInl(cmd->handle2, cmd->unk24);
                }
            }
            *out = cmd->handle2;
        } else {
            *out = found;
        }
        return;
    }
    opts.flags = 4;
    if (cmd->flags & 8) {
        opts.flags = 0x14;
    }
    if (cmd->flags & 0x20) {
        opts.flags |= 2;
        opts.unk0C = cmd->unk24;
    }
    if (cmd->flags & 0x10) {
        opts.flags |= 1;
        opts.unk04 = cmd->unk1C;
        opts.unk08 = cmd->unk20;
    }
    opts.unk0E = cmd->unk0C;
    opts.unk10 = cmd->unk18;
    opts.unk18 = 0;
    if ((u8) arg2) {
        h = playSongByIdLockCtl(cmd->unk14, cmd->unk16, cmd->unk10, &opts, 1);
        *out = h;
        if (h != -1 && (cmd->flags & 0x80)) {
            setSongParamPairCmd(h, 0, 0);
        }
    } else {
        h2 = playSongById(cmd->unk14, cmd->unk16, cmd->unk10, &opts);
        *out = h2;
        if (h2 != -1 && (cmd->flags & 0x80)) {
            setSongParamPairCmdInl(h2, 0, 0);
        }
    }
}

void processSongByHandle(struct SongCmd *, s32 *, s32);

void playSongIfMusyXActive(s32 arg0, s32 arg1) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        processSongByHandle((struct SongCmd *) arg0, (s32 *) arg1, 0);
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
                u >>= 16; // shifting u in place is needed to match
                D_main_bss_801529C0->unkE74 += u + D_main_bss_801529C0->unk110[3];
                regionActive = advanceSongRegion();
                tracksActive = stepActiveSongTracks();
                stepSongPitchBendLanes();
                stepSongModulationLanes();
                for (j = 0; j < 0x40; j++) {
                    t = D_main_bss_801529C0->unk568[j].unk00 + D_main_bss_801529C0->unk110[2];
                    D_main_bss_801529C0->unk568[j].unk00 = t & 0xFFFF;
                    D_main_bss_801529C0->unk568[j].unk04 += (t >> 16) + D_main_bss_801529C0->unk110[3];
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
