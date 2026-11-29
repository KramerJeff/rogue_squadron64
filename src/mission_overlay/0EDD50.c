#include "common.h"

#include "mission_overlay/0EDD50.h"

/* 0x24-byte song/cue descriptor (8010C0E0, 8010C140, 8010C170, 8010C1A0, 8010C200, 8010C400) */
struct SongDesc {
    s32 unk0;
    u16 unk4;
    u16 unk6;
    u8 unk8;
    u8 pad9;
    u16 unkA;
    u8 unkC;
    u8 unkD;
    u8 unkE;
    u8 unkF;
    s16 unk10;
    s16 unk12;
    u8 pad14[0x10];
};

/* 8010C270: 8 active song slots */
struct SongSlot {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    u8 unkC;
    u8 padD[3];
};

extern struct SongDesc D_mission_overlay_8010C0E0;
extern struct SongSlot D_mission_overlay_8010C270[8];
extern struct SongDesc D_mission_overlay_8010C170;
extern struct SongDesc D_mission_overlay_8010C400;
extern struct SongDesc D_mission_overlay_8010C1A0;
extern s32 D_mission_overlay_8010C140;
void tickActiveSongSlots(void);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", claimSongSlotForCurrentHandle);

#if 0
// NON_MATCHING: score 31 - regalloc: target keeps arg0 in a0 because the loop-1 slot load is a global pseudo (a shared s32 v across both loops reproduces loop 1 exactly, score 17, but then loop 2 shares the reg and tails cross-jump)
void claimSongSlotForCurrentHandle(s32 arg0) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (((D_mission_overlay_8010C0E0.unk4 << 16) | D_mission_overlay_8010C0E0.unk6) == D_mission_overlay_8010C270[i].unk0) {
            D_mission_overlay_8010C270[i].unk4 = D_mission_overlay_8010C0E0.unk0;
            D_mission_overlay_8010C270[i].unkC = arg0;
            D_mission_overlay_8010C270[i].unk8 = 0;
            return;
        }
    }
    for (i = 0; i < 8; i++) {
        if (D_mission_overlay_8010C270[i].unk0 == -1) {
            D_mission_overlay_8010C270[i].unk0 = (D_mission_overlay_8010C0E0.unk4 << 16) | D_mission_overlay_8010C0E0.unk6;
            D_mission_overlay_8010C270[i].unk4 = D_mission_overlay_8010C0E0.unk0;
            D_mission_overlay_8010C270[i].unkC = arg0;
            D_mission_overlay_8010C270[i].unk8 = 0;
            return;
        }
    }
}
#endif

/* tickActiveSongSlots: 0x28-byte argument block for playSongIfMusyXActive */
struct SongPlayArgs {
    s32 unk0;
    u16 unk4;
    u16 pad6;
    s32 unk8;
    u16 unkC;
    u16 padE;
    s32 unk10;
    u16 unk14;
    u16 unk16;
    u8 unk18;
    u8 pad19[0xD];
    u8 unk26;
    u8 pad27;
};

/* view of SongDesc with unkA signed (read with lh) */
struct SongDescS {
    s32 unk0;
    u16 unk4;
    u16 unk6;
    u8 unk8;
    u8 pad9;
    s16 unkA;
    u8 unkC;
    u8 unkD;
    u8 unkE;
    u8 unkF;
    s16 unk10;
    s16 unk12;
    u8 pad14[0x10];
};

#define gSongReq (*(struct SongDesc *)&D_mission_overlay_8010C140)
#define gSongReqS (*(struct SongDescS *)&D_mission_overlay_8010C140)
#define gActiveSongSlotCount (*(s8 *)&D_mission_overlay_8010C2F0)

extern u8 D_mission_overlay_8010C14C;
extern u8 D_mission_overlay_8010C14D;
extern u8 D_mission_overlay_8010C260;
extern u8 D_mission_overlay_8010C261;
extern u8 D_mission_overlay_8010C263;
extern u8 D_mission_overlay_8010C2F0;
u8 isSongHandleActive(u32);
void tickSongSequenceLocked(s32);
void queueAudioVoiceCmd(u8, u16, s32, u8);
void quiesceSongSlotCmdLocked(s32);
void setSongParamPairCmdLocked(s32, s32, s32);
void playSongIfMusyXActive(void *, void *);
s32 findAudioChannelById(s32);
s32 playSongById(s32, s32, s32, s32);
void playSimpleAudioCmd(u8, u16, u8);

static inline struct SongSlot *findSongSlot(struct SongDesc *d) {
    s32 i;
    struct SongSlot *s;
    s32 key;

    i = 0;
    s = D_mission_overlay_8010C270;
    key = (d->unk4 << 16) | d->unk6;

    for (; i < 8; i++, s++) {
        if (s->unk0 == key) {
            return s;
        }
    }
    return NULL;
}

static inline void freeSongSlot(struct SongSlot *s) {
    s->unk0 = -1;
    s->unk4 = 0;
    s->unk8 = 0;
    gActiveSongSlotCount--;
}

/* needed to match: the copy q keeps cse from folding this NULL test into the caller's earlier one */
static inline void freeSongSlotIfAny(struct SongSlot *p) {
    struct SongSlot *q = p;

    if (q != NULL) {
        q->unk0 = -1;
        q->unk4 = 0;
        q->unk8 = 0;
        gActiveSongSlotCount--;
    }
}

static inline void evictOldestSongSlotIfFull(void) {
    s32 best;
    s32 i;
    u32 max;

    if (gActiveSongSlotCount == 8) {
        best = 0;
        i = 0;
        max = 0;
        for (; i < 8; i++) {
            if (max < D_mission_overlay_8010C270[i].unk8) {
                max = D_mission_overlay_8010C270[i].unk8;
                best = i;
            }
        }
        tickSongSequenceLocked(D_mission_overlay_8010C270[best].unk4);
        D_mission_overlay_8010C270[best].unk0 = -1;
    }
}

void tickActiveSongSlots(void) {
    struct SongPlayArgs args;
    s32 i;
    struct SongSlot *s;
    u8 flags;

    for (i = 0; i < 8; i++) {
        if (D_mission_overlay_8010C270[i].unk0 != -1) {
            D_mission_overlay_8010C270[i].unk8++;
        }
    }
    if (D_mission_overlay_8010C263 == 0) {
        if (gSongReqS.unkA == 0) {
            D_mission_overlay_8010C0E0 = gSongReq;
            D_mission_overlay_8010C0E0.unk0 = -1;
            return;
        }
        s = findSongSlot(&gSongReq);
        if (s != NULL && isSongHandleActive(s->unk4)) {
            quiesceSongSlotCmdLocked(s->unk4);
            queueAudioVoiceCmd(gSongReq.unk8, gSongReq.unk12, s->unk4, 0);
            freeSongSlot(s);
        } else {
            freeSongSlotIfAny(s);
            evictOldestSongSlotIfFull();
            D_mission_overlay_8010C140 = playSongById(gSongReq.unk4, gSongReq.unk6, findAudioChannelById(gSongReq.unk6), 0);
            playSimpleAudioCmd(gSongReq.unk8, 0, 0xFD);
        }
        D_mission_overlay_8010C0E0 = gSongReq;
        D_mission_overlay_8010C263 = 1;
        return;
    }
    if (gSongReqS.unkA == 0) {
        D_mission_overlay_8010C260 = 1;
        D_mission_overlay_8010C261 = 1;
        D_mission_overlay_8010C140 = -1;
        queueAudioVoiceCmd(0, gSongReq.unk10, D_mission_overlay_8010C0E0.unk0, 1);
        return;
    }
    if (isSongHandleActive(D_mission_overlay_8010C0E0.unk0)) {
        if (gSongReq.unkC == 0) {
            if (gSongReq.unkD != 0) {
                flags = 0x40;
            } else {
                flags = 1;
            }
        } else {
            flags = 0;
        }
        if (gSongReq.unkF == 1) {
            flags |= 4;
        }
        s = findSongSlot(&gSongReq);
        if (gSongReq.unkE == 1) {
            if (s == NULL) {
                args.unk10 = findAudioChannelById(gSongReq.unk6);
                args.unk14 = gSongReq.unk4;
                args.unk16 = gSongReq.unk6;
                evictOldestSongSlotIfFull();
            } else if (isSongHandleActive(s->unk4)) {
                args.unk8 = s->unk4;
                flags |= 2;
                if (s->unkC == 1) {
                    setSongParamPairCmdLocked(s->unk4, -1, -1);
                }
                gSongReq.unk0 = s->unk4;
                freeSongSlot(s);
            } else {
                freeSongSlot(s);
                args.unk10 = findAudioChannelById(gSongReq.unk6);
                args.unk14 = gSongReq.unk4;
                args.unk16 = gSongReq.unk6;
                evictOldestSongSlotIfFull();
            }
        } else {
            if (s != NULL) {
                tickSongSequenceLocked(s->unk4);
                freeSongSlot(s);
            }
            args.unk10 = findAudioChannelById(gSongReq.unk6);
            args.unk14 = gSongReq.unk4;
            args.unk16 = gSongReq.unk6;
            evictOldestSongSlotIfFull();
        }
        if (D_mission_overlay_8010C14C == 0) {
            evictOldestSongSlotIfFull();
            claimSongSlotForCurrentHandle(D_mission_overlay_8010C14D);
        }
        D_mission_overlay_8010C260 = 1;
        args.unk26 = flags;
        D_mission_overlay_8010C261 = 0;
        args.unk0 = D_mission_overlay_8010C0E0.unk0;
        args.unk4 = gSongReq.unk10;
        args.unkC = gSongReq.unk12;
        args.unk18 = gSongReq.unk8;
        playSongIfMusyXActive(&args, &gSongReq);
        return;
    }
    s = findSongSlot(&gSongReq);
    if (gSongReq.unkE == 1) {
        if (s == NULL) {
            evictOldestSongSlotIfFull();
        } else if (isSongHandleActive(s->unk4)) {
            if (s->unkC == 1) {
                setSongParamPairCmdLocked(s->unk4, -1, -1);
            }
            quiesceSongSlotCmdLocked(s->unk4);
            queueAudioVoiceCmd(gSongReq.unk8, gSongReq.unk12, s->unk4, 0);
            gSongReq.unk0 = s->unk4;
            freeSongSlot(s);
            goto copy;
        } else {
            freeSongSlot(s);
            evictOldestSongSlotIfFull();
        }
    } else {
        if (s != NULL) {
            if (isSongHandleActive(s->unk4)) {
                tickSongSequenceLocked(s->unk4);
            }
            freeSongSlot(s);
        }
        evictOldestSongSlotIfFull();
    }
    D_mission_overlay_8010C140 = playSongById(gSongReq.unk4, gSongReq.unk6, findAudioChannelById(gSongReq.unk6), 0);
    playSimpleAudioCmd(gSongReq.unk8, 0, 0xFD);
copy:
    D_mission_overlay_8010C0E0 = gSongReq;
    D_mission_overlay_8010C260 = 0;
    D_mission_overlay_8010C261 = 0;
}

extern s32 gObjectiveCounts[0x80];
extern u8 gObjectiveBooleans[0x80];
extern u8 D_mission_overlay_8010C2F1;
extern u8 D_mission_overlay_8010C2F5;
extern u8 D_mission_overlay_8010C2F6;
extern u8 D_mission_overlay_8010C2F7;
extern s32 D_mission_overlay_8010C2F8;

u8 shouldSwitchToPendingSong(void) {
    s32 n;

    if (D_mission_overlay_8010C2F1 == 1) {
        if (D_mission_overlay_8010C2F5 != 0) {
            if (gObjectiveBooleans[D_mission_overlay_8010C2F5 - 1] != D_mission_overlay_8010C2F6) {
                return 0;
            }
        } else if (D_mission_overlay_8010C2F7 == 0) {
            goto ret0;
        }
        if (D_mission_overlay_8010C2F7 != 0) {
            n = D_mission_overlay_8010C2F8;
            if (n < 0) {
                if (gObjectiveCounts[D_mission_overlay_8010C2F7 - 1] >= -n) {
                    return 0;
                }
            } else {
                if (gObjectiveCounts[D_mission_overlay_8010C2F7 - 1] < n) {
                    return 0;
                }
            }
        }
        return 1;
    }
ret0:
    return 0;
}

struct UnkSongTableEntry {
    u16 unk0;
    u16 unk2;
    u8 unk4;
    u8 unk5;
};

extern u16 D_mission_overlay_8010C252;
extern u16 D_mission_overlay_8010C452;
extern u8 D_mission_overlay_8010C2F2;
extern u8 D_mission_overlay_8010C2F3;
extern struct UnkSongTableEntry D_mission_overlay_8010B1C0[];

u8 selectAndStageNextSong(void) {
    s32 v;
    s32 r;

    r = shouldSwitchToPendingSong();
    if (r == 1) {
        v = D_mission_overlay_8010C252;
        D_mission_overlay_8010C2F2 = r;
        D_mission_overlay_8010C2F3 = r;
        if (v < 2) {
            v = D_mission_overlay_8010C452;
        }
        if (v == r) {
            D_mission_overlay_8010C170 = D_mission_overlay_8010C0E0;
            return 1;
        }
        D_mission_overlay_8010C170.unkA = v;
        D_mission_overlay_8010C170.unk4 = D_mission_overlay_8010B1C0[v - 2].unk0;
        D_mission_overlay_8010C170.unk6 = D_mission_overlay_8010B1C0[v - 2].unk2;
        D_mission_overlay_8010C170.unk8 = D_mission_overlay_8010B1C0[v - 2].unk4;
        D_mission_overlay_8010C170.unkE = 0;
        D_mission_overlay_8010C170.unkC = 0;
        D_mission_overlay_8010C170.unkD = 0;
        D_mission_overlay_8010C170.unkF = 0;
        return 1;
    }
    return 0;
}

struct UnkSoundDescriptorEntry {
    s32 unk0;
    u16 unk4;
    u16 unk6;
    u16 unk8;
    u8 unkA;
    u8 padB[0x11];
};

extern struct UnkSoundDescriptorEntry D_mission_overlay_8010C320[];
extern struct SongDesc D_mission_overlay_8010C1D0;
extern s32 D_mission_overlay_8010C110;
extern u8 D_mission_overlay_8010C269;
extern u8 D_mission_overlay_8010C262;
void tickSongSequenceLocked(s32);

void stopSongAndRebuildActiveCueList(s32 arg0) {
    s32 i;
    struct SongSlot *found;
    struct UnkSoundDescriptorEntry *e;

    found = findSongSlot(&D_mission_overlay_8010C1A0);
    if (found != NULL) {
        tickSongSequenceLocked(found->unk4);
        found->unk0 = -1;
    }
    for (i = 0; i < 8; i++) {
        e = &D_mission_overlay_8010C320[i];
        if ((e->unk4 = D_mission_overlay_8010C1A0.unk4) != 0) {
            if ((e->unk6 = D_mission_overlay_8010C1A0.unk6) != 0) {
                e->unk4 = D_mission_overlay_8010C1D0.unk4;
                e->unk6 = D_mission_overlay_8010C1D0.unk6;
                e->unk0 = -1;
            }
        }
    }
    D_mission_overlay_8010C269 = 0;
    *(struct SongDesc *)&D_mission_overlay_8010C110 = D_mission_overlay_8010C1D0;
    D_mission_overlay_8010C400 = D_mission_overlay_8010C1D0;
    D_mission_overlay_8010C1A0 = D_mission_overlay_8010C1D0;
    D_mission_overlay_8010C262 = arg0;
}

struct UnkMusicBankState;
extern struct UnkMusicBankState D_mission_overlay_8010C230;
struct MusicBankFull {
    f32 unk0;
    f32 unk4;
    u8 pad8[0x10];
    s32 unk18;
    s32 unk1C;
    u16 unk20;
    u16 unk22;
    u16 unk24;
    u8 unk26;
    u8 unk27;
    u8 unk28;
    u8 unk29;
    u8 unk2A;
    u8 unk2B;
    s32 unk2C;
};

#define gMusicBank (*(struct MusicBankFull *)&D_mission_overlay_8010C230)


#define gCueDesc (*(struct SongDesc *)&D_mission_overlay_8010C110)

extern s32 D_mission_overlay_8010C110;
extern struct SongDesc D_mission_overlay_8010C200;
extern u8 D_mission_overlay_8010C268;
extern u8 D_mission_overlay_8010C264;
extern u8 D_mission_overlay_8010C265;
extern u8 D_mission_overlay_8010C266;
extern u8 D_mission_overlay_8010C267;
extern u8 D_mission_overlay_8010C269;
extern u8 D_mission_overlay_8010C2FC;
extern u8 D_mission_overlay_8010C2FD;
extern u8 D_mission_overlay_8010C2F4;
extern f32 D_mission_overlay_8010C300;
extern f32 D_mission_overlay_8010C304;
extern s32 D_mission_overlay_8010C308;
extern s32 D_mission_overlay_8010C30C;
extern u16 D_mission_overlay_8010C250;
extern s32 D_mission_overlay_8010C114;
extern s32 D_mission_overlay_8010C1A4;
u16 rand(void);

void processPendingSoundCueRequest(void) {
    struct SongDesc tmp;
    f32 f;
    s32 n;
    s32 v;

    if (D_mission_overlay_8010C268 == 1) {
        if (D_mission_overlay_8010C264 == 0 && D_mission_overlay_8010C265 == 0) {
            gCueDesc = D_mission_overlay_8010C200;
            D_mission_overlay_8010C265 = 1;
            D_mission_overlay_8010C264 = 0;
            D_mission_overlay_8010C266 = 0;
            D_mission_overlay_8010C2FD = 0;
            D_mission_overlay_8010C2FC = 0;
        }
        D_mission_overlay_8010C268 = 0;
    } else if (D_mission_overlay_8010C264 == 0 && D_mission_overlay_8010C265 == 0) {
        if (D_mission_overlay_8010C267 == 1) {
            if (gMusicBank.unk28 == 0) {
                if (D_mission_overlay_8010C2F2 == 1) {
                    f = gMusicBank.unk4;
                    if (0.0f < f) {
                        D_mission_overlay_8010C2FC = 1;
                        D_mission_overlay_8010C2FD = 0;
                        D_mission_overlay_8010C304 = f;
                        D_mission_overlay_8010C300 = 0.0f;
                        gMusicBank.unk4 = 0.0f;
                        D_mission_overlay_8010C267 = 0;
                        D_mission_overlay_8010C2F3 = 0;
                        D_mission_overlay_8010C2F2 = 0;
                        goto clrF1;
                    }
                }
                D_mission_overlay_8010C2F3 = 0;
                D_mission_overlay_8010C2F2 = 0;
                D_mission_overlay_8010C267 = 0;
                if (D_mission_overlay_8010C2FC == 0 && D_mission_overlay_8010C2FD == 0) {
                    gCueDesc = D_mission_overlay_8010C170;
                }
            clrF1:
                D_mission_overlay_8010C2F1 = 0;
            } else {
                D_mission_overlay_8010C2F3 = 0;
                D_mission_overlay_8010C2F2 = 0;
                D_mission_overlay_8010C2F1 = 1;
                D_mission_overlay_8010C2F5 = gMusicBank.unk29;
                D_mission_overlay_8010C2F6 = gMusicBank.unk2A;
                D_mission_overlay_8010C2F7 = gMusicBank.unk2B;
                D_mission_overlay_8010C2F8 = gMusicBank.unk2C;
                if (gMusicBank.unk27 == 1) {
                    D_mission_overlay_8010C2FD = 0;
                    D_mission_overlay_8010C2FC = 0;
                }
                if (selectAndStageNextSong() == 0) {
                    if (D_mission_overlay_8010C2FC == 0 && D_mission_overlay_8010C2FD == 0) {
                    D_mission_overlay_8010C267 = 0;
                    f = gMusicBank.unk0;
                    if (f != 0.0f) {
                        D_mission_overlay_8010C304 = f;
                        D_mission_overlay_8010C2FC = 1;
                    } else {
                        n = gMusicBank.unk18;
                        if (n != 1) {
                            D_mission_overlay_8010C2FD = 1;
                            D_mission_overlay_8010C30C = -1;
                            D_mission_overlay_8010C308 = n;
                            if (n == 0) {
                                D_mission_overlay_8010C308 = (s16)rand() % gMusicBank.unk1C + 1;
                            }
                        }
                    }
                    gCueDesc = D_mission_overlay_8010C170;
                    } else {
                        gCueDesc = D_mission_overlay_8010C0E0;
                    }
                } else {
                    D_mission_overlay_8010C267 = 0;
                    gCueDesc = D_mission_overlay_8010C170;
                }
            }
        } else if (D_mission_overlay_8010C266 != 0) {
            D_mission_overlay_8010C266 = 0;
            if (D_mission_overlay_8010C2F2 == 0) {
                gCueDesc = D_mission_overlay_8010C400;
            } else {
                gCueDesc = D_mission_overlay_8010C170;
            }
            gCueDesc.unkA = 1;
            gCueDesc.unkF = 0;
            gCueDesc.unk10 = 100;
            gCueDesc.unk12 = 100;
            gCueDesc.unkC = 1;
            gCueDesc.unkD = 0;
            gCueDesc.unkE = 1;
        } else {
            if (D_mission_overlay_8010C2F4 == 1) {
                if (D_mission_overlay_8010C2F2 == 0) {
                    gCueDesc = D_mission_overlay_8010C400;
                    f = gMusicBank.unk0;
                    if (f != 0.0f) {
                        D_mission_overlay_8010C304 = f;
                        D_mission_overlay_8010C2FC = 1;
                    } else {
                        n = gMusicBank.unk18;
                        if (n != 1) {
                            D_mission_overlay_8010C2FD = 1;
                            D_mission_overlay_8010C30C = -1;
                            D_mission_overlay_8010C308 = n;
                            if (n == 0) {
                                D_mission_overlay_8010C308 = (s16)rand() % gMusicBank.unk1C + 1;
                            }
                        }
                    }
                } else {
                    selectAndStageNextSong();
                    gCueDesc = D_mission_overlay_8010C170;
                }
            } else if (D_mission_overlay_8010C30C != -1) {
                v = D_mission_overlay_8010C250;
                D_mission_overlay_8010C30C = -1;
                if (v >= 2) {
                    tmp = D_mission_overlay_8010C0E0;
                    tmp.unkA = v;
                    tmp.unk4 = D_mission_overlay_8010B1C0[v - 2].unk0;
                    tmp.unk6 = D_mission_overlay_8010B1C0[v - 2].unk2;
                    tmp.unk8 = D_mission_overlay_8010B1C0[v - 2].unk4;
                    tmp.unkC = 1;
                    tmp.unkD = 0;
                    tmp.unkE = 1;
                    tmp.unkF = 0;
                    tmp.unk10 = 0;
                    tmp.unk12 = 0;
                    gCueDesc = tmp;
                }
            } else {
                gCueDesc = D_mission_overlay_8010C400;
            }
            D_mission_overlay_8010C2F4 = 0;
        }
    }
tail:
    if (D_mission_overlay_8010C269 == 1 && D_mission_overlay_8010C114 == D_mission_overlay_8010C1A4) {
        stopSongAndRebuildActiveCueList(0);
    }
}

extern u8 D_mission_overlay_8010C2FC;
extern u8 D_mission_overlay_8010C2FD;
extern f32 D_mission_overlay_8010C300;
extern f32 D_mission_overlay_8010C304;
extern s32 D_mission_overlay_8010C308;
extern s32 D_mission_overlay_8010C30C;
extern u8 D_mission_overlay_8010C264;
extern u8 D_mission_overlay_8010C266;
extern u8 D_mission_overlay_8010C260;
extern u32 D_mission_overlay_8010C9E0;
extern s32 D_mission_overlay_8010C0E4;
extern s32 D_mission_overlay_8010C1A4;
extern u8 D_mission_overlay_8010C2F4;
u16 getSongParamByHandle(u32);
u8 isSongHandleActive(u32);

void tickSongFadeTimer(f32 dt) {
    u8 r;
    struct SongDesc *p;
    s32 cur;

    if (D_mission_overlay_8010C2FC == 1) {
        D_mission_overlay_8010C300 += dt;
        if (D_mission_overlay_8010C304 <= D_mission_overlay_8010C300) {
            D_mission_overlay_8010C262 = 1;
            D_mission_overlay_8010C2FC = 0;
            D_mission_overlay_8010C2F2 = 0;
        }
    } else if (D_mission_overlay_8010C2FD == 1) {
        if (D_mission_overlay_8010C30C == -1) {
            D_mission_overlay_8010C30C = getSongParamByHandle(D_mission_overlay_8010C0E0.unk0);
            D_mission_overlay_8010C308 += D_mission_overlay_8010C30C;
        }
        if (getSongParamByHandle(D_mission_overlay_8010C0E0.unk0) >= D_mission_overlay_8010C308) {
            D_mission_overlay_8010C262 = 1;
            D_mission_overlay_8010C2FD = 0;
            D_mission_overlay_8010C2F2 = 0;
        }
    }
    if (D_mission_overlay_8010C264 != 0) {
        if (!isSongHandleActive(D_mission_overlay_8010C0E0.unk0)) {
            D_mission_overlay_8010C264 = 0;
            D_mission_overlay_8010C262 = D_mission_overlay_8010C266 = 1;
            D_mission_overlay_8010C9E0 |= 0x100;
        }
    }
    if (D_mission_overlay_8010C2F1 == 1) {
        D_mission_overlay_8010C2F3 = D_mission_overlay_8010C2F2;
        r = shouldSwitchToPendingSong();
        D_mission_overlay_8010C2F2 = r;
        if (r != D_mission_overlay_8010C2F3) {
            D_mission_overlay_8010C2F4 = 1;
            D_mission_overlay_8010C2F3 = r;
            D_mission_overlay_8010C262 = 1;
        }
    }
    if (D_mission_overlay_8010C262 == 1) {
        processPendingSoundCueRequest();
        if (D_mission_overlay_8010C260 == 0) {
            D_mission_overlay_8010C262 = 0;
            cur = D_mission_overlay_8010C0E4;
            p = (struct SongDesc *)&D_mission_overlay_8010C110;
            if (cur != *(s32 *)&p->unk4) {
                *(struct SongDesc *)&D_mission_overlay_8010C140 = *p;
                tickActiveSongSlots();
            }
        }
    } else if (D_mission_overlay_8010C269 == 1) {
        if (D_mission_overlay_8010C0E4 == D_mission_overlay_8010C1A4) {
            stopSongAndRebuildActiveCueList(1);
        }
    }
}

struct UnkActiveSoundDescriptor {
    s32 unk0;
    u16 unk4;
    u16 unk6;
    u8 unk8;
    u8 pad9;
    u16 unkA;
};

extern u8 D_mission_overlay_8010C310;
extern struct UnkSoundDescriptorEntry D_mission_overlay_8010C320[];

void pushActiveSoundDescriptor(void) {
    struct UnkSoundDescriptorEntry *base = D_mission_overlay_8010C320;
    struct UnkSoundDescriptorEntry *entry = &base[D_mission_overlay_8010C310];

    entry->unk0 = D_mission_overlay_8010C400.unk0;
    entry->unk4 = D_mission_overlay_8010C400.unk4;
    entry->unk6 = D_mission_overlay_8010C400.unk6;
    entry->unkA = D_mission_overlay_8010C400.unk8;
    base[D_mission_overlay_8010C310].unk8 = D_mission_overlay_8010C400.unkA;
    D_mission_overlay_8010C310++;
}


void popActiveSoundDescriptor(void) {
    struct UnkSoundDescriptorEntry *base = D_mission_overlay_8010C320;
    struct UnkSoundDescriptorEntry *entry;

    D_mission_overlay_8010C310--;
    entry = &base[D_mission_overlay_8010C310];

    D_mission_overlay_8010C170.unk0 = entry->unk0;
    D_mission_overlay_8010C170.unk4 = entry->unk4;
    D_mission_overlay_8010C170.unk6 = entry->unk6;
    D_mission_overlay_8010C170.unk8 = entry->unkA;
    D_mission_overlay_8010C170.unkA = entry->unk8;
}

struct SceneSongItem {
    u8 pad0[0x34];
    u32 flags;
    u8 pad38[4];
    u32 unk3C;
    u32 unk40;
    u32 unk44;
    u32 unk48;
};

struct SceneDat {
    u8 pad0[0x30];
    u32 count;
    struct SceneSongItem **items;
};

struct SongNode {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
};

extern struct SceneDat *D_main_bss_801375D8;
extern s32 D_main_bss_80138920;
extern s32 gCurrentLevel;
extern u8 D_mission_overlay_8010B2EC[];
void *rs_malloc(u32, u16);
void rs_free(void *);
void rs_memset(u8 *, u8, u32);
s32 parseLoadedSndSection(s16);
s32 loadSongAssetByName(s32, s32);

void preloadSceneReferencedSongs(void) {
    s32 n;
    u8 *used;
    s32 i;
    s32 j;
    s32 cnt;
    s32 total;
    s32 next;
    struct SongNode *list;
    struct SongNode *node;
    struct SongNode *p;
    struct SceneSongItem *item;
    s32 level;

    for (n = 0; D_mission_overlay_8010B1C0[n].unk0 != 0xFFFF; n++) {
    }
    used = rs_malloc(n, 0);
    rs_memset(used, 0, n);
    for (i = 0; i < D_main_bss_801375D8->count; i++) {
        item = D_main_bss_801375D8->items[i];
        if (item->flags & 0x80) {
            if (item->unk3C >= 2) {
                used[item->unk3C - 2] = 1;
            }
            if (item->unk40 >= 2) {
                used[item->unk40 - 2] = 1;
            }
            if (item->unk44 >= 2) {
                used[item->unk44 - 2] = 1;
            }
            if (item->unk48 >= 2) {
                used[item->unk48 - 2] = 1;
            }
        }
    }
    level = gCurrentLevel;
    for (j = 0; D_mission_overlay_8010B1C0[j].unk2 != D_mission_overlay_8010B2EC[level]; j++) {
    }
    used[j] = 1;
    cnt = 0;
    for (i = 0; i < n; i++) {
        if (used[i]) {
            cnt++;
        }
    }
    if (cnt > 0) {
        total = cnt + 1;
        list = rs_malloc(total * 8, 0);
        next = 1;
        list[0].unk2 = -1;
        list[0].unk6 = -1;
        for (i = 0; i < cnt + 1; i++) {
            list[i].unk0 = i;
        }
        for (i = 0; i < n; i++) {
            if (used[i]) {
                node = &list[next];
                node->unk2 = D_mission_overlay_8010B1C0[i].unk5;
                node->unk4 = D_mission_overlay_8010B1C0[i].unk0;
                next++;
                p = list;
                while (p->unk6 != -1) {
                    if (node->unk2 < list[p->unk6].unk2) {
                        break;
                    }
                    p = &list[p->unk6];
                }
                node->unk6 = p->unk6;
                p->unk6 = node->unk0;
            }
        }
        p = list;
        if (list[0].unk6 != -1) {
            do {
                p = &list[p->unk6];
                parseLoadedSndSection(p->unk4);
            } while (p->unk6 != -1);
        }
        for (i = 0; i < n; i++) {
            if (used[i]) {
                loadSongAssetByName(D_main_bss_80138920, D_mission_overlay_8010B1C0[i].unk2);
            }
        }
        rs_free(list);
    }
    rs_free(used);
}

struct SongRequest {
    f32 unk0;
    f32 unk4;
    s32 unk8;
    s32 unkC;
    u8 pad10[0x10];
    u16 unk20;
    u16 unk22;
    u16 unk24;
    u16 unk26;
    u16 unk28;
    u16 unk2A;
    u16 unk2C;
    u8 unk2E;
    u8 unk2F;
    u8 unk30;
    u8 unk31;
    u8 unk32;
    u8 unk33;
    u8 unk34;
    u8 unk35;
    u8 pad36[2];
    s32 unk38;
    u8 pad3C[4];
};

struct SongParams {
    f32 unk0;
    u8 pad4[0x14];
    s32 unk18;
    s32 unk1C;
    u16 unk20;
    u16 unk22;
    u16 unk24;
    u8 unk26;
    u8 unk27;
};

extern struct SongParams D_mission_overlay_8010C430;

void stageSongFromRequestDescriptor(struct SongRequest *req) {
    D_mission_overlay_8010C1A0.unk0 = -1;
    D_mission_overlay_8010C1A0.unkA = req->unk20;
    if (req->unk20 >= 2) {
        D_mission_overlay_8010C1A0.unk4 = D_mission_overlay_8010B1C0[req->unk20 - 2].unk0;
        D_mission_overlay_8010C1A0.unk6 = D_mission_overlay_8010B1C0[req->unk20 - 2].unk2;
        D_mission_overlay_8010C1A0.unk8 = D_mission_overlay_8010B1C0[req->unk20 - 2].unk4;
    } else {
        D_mission_overlay_8010C1A0.unk4 = 0xFFFF;
        D_mission_overlay_8010C1A0.unk6 = 0xFFFF;
        D_mission_overlay_8010C1A0.unk8 = 0;
    }
    D_mission_overlay_8010C1A0.unkC = 0;
    D_mission_overlay_8010C1A0.unkD = 0;
    D_mission_overlay_8010C1A0.unkE = 0;
    D_mission_overlay_8010C1A0.unkF = 0;
    D_mission_overlay_8010C1A0.unk10 = 0;
    D_mission_overlay_8010C1A0.unk12 = 0;
    D_mission_overlay_8010C430.unk0 = req->unk0;
    D_mission_overlay_8010C430.unk18 = req->unk8;
    D_mission_overlay_8010C430.unk1C = req->unkC;
    D_mission_overlay_8010C430.unk20 = req->unk22;
    D_mission_overlay_8010C430.unk22 = req->unk24;
    D_mission_overlay_8010C430.unk24 = req->unk26;
    D_mission_overlay_8010C430.unk26 = req->unk30;
    D_mission_overlay_8010C430.unk27 = req->unk31;
    *(struct SongDesc *)&D_mission_overlay_8010C140 = D_mission_overlay_8010C1A0;
    tickActiveSongSlots();
    D_mission_overlay_8010C1A0.unk0 = D_mission_overlay_8010C0E0.unk0;
    D_mission_overlay_8010C400 = D_mission_overlay_8010C1A0;
}

extern u8 D_mission_overlay_8010C461;
extern u8 D_mission_overlay_8010C460;
extern u8 D_mission_overlay_8010C462;
extern f32 D_mission_overlay_80109FE0;
extern s32 D_mission_overlay_8010C110;
extern u8 D_mission_overlay_8010C260;
extern u8 D_mission_overlay_8010C264;
extern u8 D_mission_overlay_8010C263;
extern u8 D_mission_overlay_8010C262;
extern u8 D_mission_overlay_8010C266;
extern u8 D_mission_overlay_8010C265;
extern u8 D_mission_overlay_8010C268;
extern u8 D_mission_overlay_8010C267;
extern u8 D_mission_overlay_8010C269;
extern u8 D_mission_overlay_8010C2F0;
extern u8 D_mission_overlay_8010C2FD;
extern u8 D_mission_overlay_8010C2FC;
extern f32 D_mission_overlay_8010C300;
extern s32 D_mission_overlay_8010C308;
extern u8 D_mission_overlay_8010C2F4;
extern u8 D_mission_overlay_8010C2F3;
extern u8 D_mission_overlay_8010C2F2;
extern s32 D_mission_overlay_8010C30C;

void resetMusicSubsystemState(u8 arg0) {
    s32 i;

    D_mission_overlay_8010C461 = 0;
    D_mission_overlay_8010C460 = 0;
    D_mission_overlay_8010C462 = 0;
    D_mission_overlay_80109FE0 = 0.7225f;
    if (arg0) {
        D_mission_overlay_8010C110 = -1;
        D_mission_overlay_8010C0E0.unk0 = -1;
        D_mission_overlay_8010C260 = 0;
    }
    D_mission_overlay_8010C264 = 0;
    D_mission_overlay_8010C263 = 0;
    D_mission_overlay_8010C262 = 0;
    D_mission_overlay_8010C266 = 0;
    D_mission_overlay_8010C265 = 0;
    D_mission_overlay_8010C268 = 0;
    D_mission_overlay_8010C267 = 0;
    D_mission_overlay_8010C269 = 0;
    D_mission_overlay_8010C2F0 = 0;
    D_mission_overlay_8010C2FD = 0;
    D_mission_overlay_8010C2FC = 0;
    D_mission_overlay_8010C300 = 0;
    D_mission_overlay_8010C308 = 0;
    D_mission_overlay_8010C2F1 = 0;
    D_mission_overlay_8010C2F4 = 0;
    D_mission_overlay_8010C2F3 = 0;
    D_mission_overlay_8010C2F2 = 0;
    for (i = 0; i < 8; i++) {
        D_mission_overlay_8010C270[i].unk0 = -1;
        D_mission_overlay_8010C270[i].unk8 = 0;
    }
    D_mission_overlay_8010C310 = 0;
    D_mission_overlay_8010C30C = -1;
}

struct UnkMusicBankState {
    s32 unk0;
    s32 unk4;
    u8 pad8[0x10];
    s32 unk18;
    s32 unk1C;
    u8 pad20[6];
    u8 unk26;
    u8 unk27;
};

extern s32 D_main_bss_80139B4C;
extern s32 D_main_bss_80139B50;
extern s32 D_main_bss_80139B54;
extern void *D_main_8009FCD0;
extern s32 D_main_bss_80138920;
extern s32 gCurrentLevel;
extern u8 D_mission_overlay_8010C424;
extern struct UnkMusicBankState D_mission_overlay_8010C230;
void parseSndFiles(s32, u16, void *, s32, s32);
s32 loadSongAssetByName(s32, s32);

s32 initLevelMusicBank(void) {
    resetMusicSubsystemState(1);
    D_mission_overlay_8010C424 = 0;
    D_mission_overlay_8010C230.unk0 = 0;
    D_mission_overlay_8010C230.unk1C = 0;
    D_mission_overlay_8010C230.unk18 = 0;
    D_mission_overlay_8010C230.unk27 = 0;
    D_mission_overlay_8010C230.unk26 = 0;
    D_mission_overlay_8010C230.unk4 = 0;
    parseSndFiles(D_main_bss_80139B54, 0x1D, D_main_8009FCD0, D_main_bss_80139B4C, D_main_bss_80139B50);
    loadSongAssetByName(D_main_bss_80138920, 0x35);
    loadSongAssetByName(D_main_bss_80138920, 0x36);
    loadSongAssetByName(D_main_bss_80138920, 0x37);
    loadSongAssetByName(D_main_bss_80138920, 0x3C);
    switch (gCurrentLevel) {
        case 3:
            loadSongAssetByName(D_main_bss_80138920, 0x3A);
            break;
        case 8:
            loadSongAssetByName(D_main_bss_80138920, 0x39);
            break;
        case 9:
            loadSongAssetByName(D_main_bss_80138920, 0x3A);
            loadSongAssetByName(D_main_bss_80138920, 0x3B);
            break;
        case 0x12:
            loadSongAssetByName(D_main_bss_80138920, 0x3B);
            break;
    }
    parseSndFiles(D_main_bss_80139B54, 0x1E, D_main_8009FCD0, D_main_bss_80139B4C, D_main_bss_80139B50);
    loadSongAssetByName(D_main_bss_80138920, 0x59);
    return 1;
}

extern s32 D_mission_overlay_8010C140;
void tickSongSequenceLocked(s32);
void queueAudioVoiceCmd(u8, u16, s32, u8);

void stopAllMusicWithFade(f32 arg0) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (D_mission_overlay_8010C270[i].unk0 != -1) {
            D_mission_overlay_8010C270[i].unk0 = -1;
            tickSongSequenceLocked(D_mission_overlay_8010C270[i].unk4);
        }
    }
    if (D_mission_overlay_8010C260 != 0) {
        tickSongSequenceLocked(D_mission_overlay_8010C0E0.unk0);
        queueAudioVoiceCmd(0, (u32)(arg0 * 1000.0f), D_mission_overlay_8010C140, 1);
    } else {
        queueAudioVoiceCmd(0, (u32)(arg0 * 1000.0f), D_mission_overlay_8010C0E0.unk0, 1);
    }
    resetMusicSubsystemState(1);
}

extern u8 D_mission_overlay_8010B2EC[];
extern u8 D_mission_overlay_8010C261;
u8 isSongHandleActive(u32);
u8 isSongHandleFree(s32 *);
s32 setSongPauseStateByHandle(u32, u8);

void startLevelBackgroundMusic(f32 arg0) {
    struct SongRequest req;
    s32 j;
    s32 level;

    if (D_mission_overlay_8010C424 == 0) {
        req.unk0 = 0.0f;
        req.unk8 = 0;
        req.unkC = 0;
        level = gCurrentLevel;
        for (j = 0; D_mission_overlay_8010B1C0[j].unk2 != D_mission_overlay_8010B2EC[level]; j++) {
        }
        req.unk20 = j + 2;
        req.unk22 = 1;
        req.unk24 = 1;
        req.unk26 = 1;
        req.unk28 = 0;
        req.unk2A = 0;
        req.unk2C = 0xFFFF;
        req.unk2E = 1;
        req.unk2F = 1;
        req.unk30 = 0;
        req.unk31 = 0;
        D_mission_overlay_8010C424 = 1;
        stageSongFromRequestDescriptor(&req);
    }
    if (D_mission_overlay_8010C260 == 1) {
        if (D_mission_overlay_8010C261 == 1) {
            if (!isSongHandleActive(D_mission_overlay_8010C0E0.unk0)) {
                D_mission_overlay_8010C261 = 0;
                D_mission_overlay_8010C260 = 0;
                D_mission_overlay_8010C0E0 = *(struct SongDesc *)&D_mission_overlay_8010C140;
                D_mission_overlay_8010C263 = 0;
                D_mission_overlay_8010C300 = 0;
            }
        } else if (isSongHandleFree(&D_mission_overlay_8010C140)) {
            D_mission_overlay_8010C261 = 0;
            D_mission_overlay_8010C260 = 0;
            D_mission_overlay_8010C0E0 = *(struct SongDesc *)&D_mission_overlay_8010C140;
            D_mission_overlay_8010C300 = 0;
            if (D_mission_overlay_8010C265 != 0) {
                D_mission_overlay_8010C265 = 0;
                D_mission_overlay_8010C264 = 1;
                setSongPauseStateByHandle(D_mission_overlay_8010C0E0.unk0, 0);
            }
        }
    } else {
        tickSongFadeTimer(arg0);
    }
}

extern s16 D_mission_overlay_8010C17A;
extern u32 D_mission_overlay_8010CA20;
extern u8 D_mission_overlay_8010C267;

s32 tickObjectSoundCueState(struct SongRequest *obj) {
    s32 n;

    if (D_mission_overlay_8010CA20 != 0) {
        return 0;
    }
    if (obj->unk2E == 1) {
        pushActiveSoundDescriptor();
        if (obj->unk20 == 0) {
            goto zero;
        }
        if (obj->unk20 != 1) {
            goto table;
        }
        D_mission_overlay_8010C170.unkA = 1;
        D_mission_overlay_8010C170.unk4 = D_mission_overlay_8010C400.unk4;
        D_mission_overlay_8010C170.unk6 = D_mission_overlay_8010C400.unk6;
        D_mission_overlay_8010C170.unk8 = D_mission_overlay_8010C400.unk8;
    } else {
        popActiveSoundDescriptor();
        n = obj->unk20;
        if (n == 0) {
        zero:
            D_mission_overlay_8010C170.unkA = 0;
            D_mission_overlay_8010C170.unk6 = 0xFFFF;
            D_mission_overlay_8010C170.unk4 = 0xFFFF;
        } else if (n == 1) {
            D_mission_overlay_8010C17A = n;
        } else {
        table:
            D_mission_overlay_8010C170.unk4 = D_mission_overlay_8010B1C0[obj->unk20 - 2].unk0;
            D_mission_overlay_8010C170.unk6 = D_mission_overlay_8010B1C0[obj->unk20 - 2].unk2;
            D_mission_overlay_8010C170.unk8 = D_mission_overlay_8010B1C0[obj->unk20 - 2].unk4;
            D_mission_overlay_8010C170.unkA = obj->unk20;
        }
    }
    D_mission_overlay_8010C170.unkC = obj->unk2F;
    D_mission_overlay_8010C170.unkD = 0;
    D_mission_overlay_8010C170.unkE = *(s16 *)&D_mission_overlay_8010C170.unkA == 1;
    D_mission_overlay_8010C170.unkF = obj->unk32;
    D_mission_overlay_8010C170.unk10 = obj->unk2A;
    D_mission_overlay_8010C170.unk12 = obj->unk28;
    D_mission_overlay_8010C267 = 1;
    D_mission_overlay_8010C400 = D_mission_overlay_8010C170;
    gMusicBank.unk28 = obj->unk2E;
    gMusicBank.unk0 = obj->unk0;
    gMusicBank.unk4 = obj->unk4;
    gMusicBank.unk18 = obj->unk8;
    gMusicBank.unk1C = obj->unkC;
    gMusicBank.unk20 = obj->unk22;
    gMusicBank.unk22 = obj->unk24;
    gMusicBank.unk24 = obj->unk26;
    gMusicBank.unk26 = obj->unk30;
    gMusicBank.unk29 = obj->unk33;
    gMusicBank.unk2A = obj->unk34;
    gMusicBank.unk2B = obj->unk35;
    gMusicBank.unk2C = obj->unk38;
    gMusicBank.unk27 = obj->unk31;
    D_mission_overlay_8010C262 = 1;
    return 0;
}

struct StageMusicDatItem {
    u8 pad0[0x3C];
    s32 unk3C[4];
    u8 pad4C[4];
    f32 unk50;
    f32 unk54;
};

extern u32 D_mission_overlay_8010CA20;
void *getLevelDatItemByName(char *);

void triggerStageMusicForNamedDatItem(char *name, s32 which) {
    struct StageMusicDatItem *item;
    s32 idx;
    s32 j;
    u16 u4;
    u16 u6;

    if (D_mission_overlay_8010CA20 != 0) {
        return;
    }
    item = getLevelDatItemByName(name);
    if (item == NULL) {
        return;
    }
    switch (which) {
        case 0:
            idx = item->unk3C[0];
            idx -= 2;
            break;
        case 1:
            idx = item->unk3C[1];
            idx -= 2;
            break;
        case 2:
            idx = item->unk3C[2];
            idx -= 2;
            break;
        case 3:
            idx = item->unk3C[3];
            idx -= 2;
            break;
        default:
            return;
    }
    if (idx < 0) {
        return;
    }
    D_mission_overlay_8010C1D0.unk0 = -1;
    D_mission_overlay_8010C1D0.unk4 = u4 = D_mission_overlay_8010B1C0[idx].unk0;
    D_mission_overlay_8010C269 = 1;
    D_mission_overlay_8010C1D0.unk6 = u6 = D_mission_overlay_8010B1C0[idx].unk2;
    D_mission_overlay_8010C1D0.unk8 = D_mission_overlay_8010B1C0[idx].unk4;
    j = 0;
    while (D_mission_overlay_8010B1C0[j].unk2 != u6) {
        if (D_mission_overlay_8010B1C0[j].unk0 == u4) {
            break;
        }
        j++;
    }
    D_mission_overlay_8010C1D0.unkA = j + 2;
    D_mission_overlay_8010C1D0.unkC = 0;
    D_mission_overlay_8010C1D0.unkD = 0;
    D_mission_overlay_8010C1D0.unkE = 0;
    D_mission_overlay_8010C1D0.unkF = 0;
    D_mission_overlay_8010C1D0.unk10 = (u32)(item->unk54 * 1000.0f);
    D_mission_overlay_8010C1D0.unk12 = (u32)(item->unk50 * 1000.0f);
}

void triggerStageAmbientForNamedDatItem(u8 *name, s32 which) {
    struct StageMusicDatItem *item;
    s32 idx;
    s32 j;
    u16 u4;
    u16 u6;

    item = getLevelDatItemByName((char *)name);
    if (item == NULL) {
        return;
    }
    switch (which) {
        case 0:
            idx = item->unk3C[0];
            idx -= 2;
            break;
        case 1:
            idx = item->unk3C[1];
            idx -= 2;
            break;
        case 2:
            idx = item->unk3C[2];
            idx -= 2;
            break;
        case 3:
            idx = item->unk3C[3];
            idx -= 2;
            break;
        default:
            return;
    }
    if (idx < 0) {
        return;
    }
    D_mission_overlay_8010C1D0.unk0 = -1;
    D_mission_overlay_8010C1D0.unk4 = u4 = D_mission_overlay_8010B1C0[idx].unk0;
    D_mission_overlay_8010C269 = 1;
    D_mission_overlay_8010C1D0.unk6 = u6 = D_mission_overlay_8010B1C0[idx].unk2;
    D_mission_overlay_8010C1D0.unk8 = D_mission_overlay_8010B1C0[idx].unk4;
    j = 0;
    while (D_mission_overlay_8010B1C0[j].unk2 != u6) {
        if (D_mission_overlay_8010B1C0[j].unk0 == u4) {
            break;
        }
        j++;
    }
    D_mission_overlay_8010C1D0.unkA = j + 2;
    D_mission_overlay_8010C1D0.unkC = 0;
    D_mission_overlay_8010C1D0.unkD = 0;
    D_mission_overlay_8010C1D0.unkE = 0;
    D_mission_overlay_8010C1D0.unkF = 0;
    D_mission_overlay_8010C1D0.unk10 = (u32)(item->unk54 * 1000.0f);
    D_mission_overlay_8010C1D0.unk12 = (u32)(item->unk50 * 1000.0f);
    stopSongAndRebuildActiveCueList(1);
}

extern u8 D_mission_overlay_8010C260;
extern s32 D_mission_overlay_8010C140;

void tickSongSequenceLocked(s32);
void freeAudioCacheEntry(s32);

s32 stopMusicAndResetAudio(void) {
    if (D_mission_overlay_8010C260 != 0) {
        tickSongSequenceLocked(D_mission_overlay_8010C140);
    }
    tickSongSequenceLocked(D_mission_overlay_8010C0E0.unk0);
    freeAudioCacheEntry(-1);
    resetMusicSubsystemState(1);
    return 1;
}

s32 preloadSceneSongsWrapper(void) {
    preloadSceneReferencedSongs();
    return 1;
}

struct UnkStagedSong {
    s32 unk00;
    u8 pad04[0x20];
};

extern u8 D_mission_overlay_8010C424;
void tickActiveSongSlots(void);

s32 commitStagedSongAndPlay(void) {
    if (D_mission_overlay_8010C424 == 0) {
        return 0;
    }
    *(struct SongDesc *)&D_mission_overlay_8010C140 = D_mission_overlay_8010C1A0;
    D_mission_overlay_8010C400 = D_mission_overlay_8010C1A0;
    tickActiveSongSlots();
    D_mission_overlay_8010C1A0.unk0 = D_mission_overlay_8010C0E0.unk0;
    return 1;
}

struct UnkSoundCueRequest {
    u8 pad0[4];
    s16 unk4;
    s16 unk6;
    u8 unk8;
    u8 pad9;
    s16 unkA;
    u8 unkC;
    u8 unkD;
    u8 unkE;
    u8 unkF;
    s16 unk10;
    s16 unk12;
};

extern struct SongDesc D_mission_overlay_8010C200;
extern u8 D_mission_overlay_8010C268;
extern u8 D_mission_overlay_8010C262;

void stageSoundCueRequestByIdAndParam(s32 arg0, s32 arg1) {
    D_mission_overlay_8010C200.unkA = 1;
    D_mission_overlay_8010C200.unk8 = 0x7F;
    D_mission_overlay_8010C200.unk4 = arg0;
    D_mission_overlay_8010C200.unk6 = arg1;
    D_mission_overlay_8010C200.unkF = 0;
    D_mission_overlay_8010C200.unk10 = 100;
    D_mission_overlay_8010C200.unk12 = 100;
    D_mission_overlay_8010C200.unkC = 0;
    D_mission_overlay_8010C200.unkD = 0;
    D_mission_overlay_8010C200.unkE = 0;
    D_mission_overlay_8010C268 = 1;
    D_mission_overlay_8010C262 = 1;
}

extern u16 D_mission_overlay_8010B304[];

/* inlined copy of stageSoundCueRequestByIdAndParam (a non-static inline gets deferred and reorders .text) */
static inline void stageSoundCueRequestInline(s32 arg0, s32 arg1) {
    D_mission_overlay_8010C200.unkA = 1;
    D_mission_overlay_8010C200.unk8 = 0x7F;
    D_mission_overlay_8010C200.unk4 = arg0;
    D_mission_overlay_8010C200.unk6 = arg1;
    D_mission_overlay_8010C200.unkF = 0;
    D_mission_overlay_8010C200.unk10 = 100;
    D_mission_overlay_8010C200.unk12 = 100;
    D_mission_overlay_8010C200.unkC = 0;
    D_mission_overlay_8010C200.unkD = 0;
    D_mission_overlay_8010C200.unkE = 0;
    D_mission_overlay_8010C268 = 1;
    D_mission_overlay_8010C262 = 1;
}

void initSoundCueRequest(u32 arg0) {
    s32 id;

    if (arg0 < 8) {
        id = 0x1D;
        if (arg0 == 3) {
            id = 0x1E;
        }
        stageSoundCueRequestInline(id, D_mission_overlay_8010B304[arg0]);
    }
}

extern u8 D_mission_overlay_8010C0E8;

u8 getSoundCueSubsystemFlag(void) {
    return D_mission_overlay_8010C0E8;
}

void func_mission_overlay_800EFD64(void) {
}

void func_mission_overlay_800EFD6C(void) {
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", fake_func_800EFD74);


/* trailing .rodata words after D_mission_overlay_800A8960 (not referenced by code) */
const u32 D_mission_overlay_800A8964[] = { 0x10600003, 0x00000000, 0x0802A263 };
