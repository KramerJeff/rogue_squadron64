#include "common.h"

#include "mission_overlay/0EDD50.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", claimSongSlotForCurrentHandle);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", tickActiveSongSlots);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", shouldSwitchToPendingSong);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", selectAndStageNextSong);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", stopSongAndRebuildActiveCueList);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", processPendingSoundCueRequest);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", tickSongFadeTimer);

struct UnkSoundDescriptorEntry {
    s32 unk0;
    u16 unk4;
    u16 unk6;
    u16 unk8;
    u8 unkA;
    u8 padB[0x11];
};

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
extern struct UnkActiveSoundDescriptor D_mission_overlay_8010C170;
extern struct UnkActiveSoundDescriptor D_mission_overlay_8010C400;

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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", preloadSceneReferencedSongs);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", stageSongFromRequestDescriptor);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", resetMusicSubsystemState);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", initLevelMusicBank);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", stopAllMusicWithFade);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", startLevelBackgroundMusic);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", tickObjectSoundCueState);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", triggerStageMusicForNamedDatItem);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", triggerStageAmbientForNamedDatItem);

extern u8 D_mission_overlay_8010C260;
extern s32 D_mission_overlay_8010C140;
extern s32 D_mission_overlay_8010C0E0;
void tickSongSequenceLocked(s32);
void freeAudioCacheEntry(s32);

s32 stopMusicAndResetAudio(void) {
    if (D_mission_overlay_8010C260 != 0) {
        tickSongSequenceLocked(D_mission_overlay_8010C140);
    }
    tickSongSequenceLocked(D_mission_overlay_8010C0E0);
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

extern struct UnkStagedSong D_mission_overlay_8010C1A0;
extern u8 D_mission_overlay_8010C424;
void tickActiveSongSlots(void);

s32 commitStagedSongAndPlay(void) {
    if (D_mission_overlay_8010C424 == 0) {
        return 0;
    }
    *(struct UnkStagedSong *)&D_mission_overlay_8010C140 = D_mission_overlay_8010C1A0;
    *(struct UnkStagedSong *)&D_mission_overlay_8010C400 = D_mission_overlay_8010C1A0;
    tickActiveSongSlots();
    D_mission_overlay_8010C1A0.unk00 = D_mission_overlay_8010C0E0;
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

extern struct UnkSoundCueRequest D_mission_overlay_8010C200;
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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", initSoundCueRequest);

extern u8 D_mission_overlay_8010C0E8;

u8 getSoundCueSubsystemFlag(void) {
    return D_mission_overlay_8010C0E8;
}

void func_mission_overlay_800EFD64(void) {
}

void func_mission_overlay_800EFD6C(void) {
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EDD50", fake_func_800EFD74);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EDD50", D_mission_overlay_800A8960);
