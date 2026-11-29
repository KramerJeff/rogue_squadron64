#include "common.h"

#include "secondary_weapons.h"
#include "crafts.h"
#include "levels.h"
#include "game_settings.h"
#include "mission_state.h"
#include "medals.h"
#include "save.h"
#include "mission_stats.h"

#include "main/03290.h"
#include "main/08120.h"
#include "main/6E500.h"
#include "main/07800.h"
#include "main/bss_80130BD0.h"
#include "main/82E70.h"
#include "main/7A8E0.h"
#include "main/64EA0.h"
#include "main/1D000.h"
#include "main/08510.h"
#include "main/04080.h"
#include "main/033C0.h"
#include "main/562A0.h"

/*BSS definitions, for when BSS mathcing is possible
u8 D_main_bss_8013A5B0;
*/


// Interim BSS externs
extern u8 D_main_bss_8013A5B0;

/* gSaveDataBody+0xAC is a word; include/save.h declares unkAC as u8. */
struct SaveCheatHashView {
    u8 pad[0xAC];
    u32 cheatHash;
};

/*
 * Matching artifacts: the next declarations name fields of gGameSettings, gMissionState and gSaveDataBody
 * by the separate symbols the target relocates against.
 */
extern u8 D_main_bss_80130B47[]; /* gGameSettings.name */

extern u32 D_main_bss_80130B4C; /* gGameSettings.unlockAndSettingsFlags[0] */
extern u32 D_main_bss_80130B18; /* gMissionState.activeUnlockFlags */
extern struct account_data D_main_bss_8013A5D4[]; /* gSaveDataBody.accounts */
extern u8 D_main_bss_8013A669;                     /* gSaveDataBody.unkA3[6] */
extern char gUnlockString[];
int sprintf(char *, const char *, ...);
struct account_data *loadAccountDataIntoStruct(u8);
void triggerSaveMessage(void);

s32 saveLoadDispatcher(s32, s32, s32, void *, void *, s32);

s32 D_main_800A0A60 = -1;

/* Camera setup block passed to setupCameraMatrices while idling. */
struct IdleCameraArgs {
    u8 unk00[0x10];
    s32 width;
    s32 height;
    s32 centerX;
    s32 centerY;
    f32 fov;
    f32 nearPlane;
    f32 farPlane;
    Mat4x3 matrix;
}; // size 0x5C

void setFrameLevelStateBytes(s32, s32, s32);
void setupCameraMatrices(struct IdleCameraArgs *);
u8 initSaveData(void *, s32 (*)(s32));
void rs_free(void *);
void resetGameSettingsAndMissionStats(void);
void resetSettingsClearSaveAndReload(void);
s32 loadSaveDataIfNotLoaded(void);

extern u8 D_main_bss_8013A5B1;
extern u8 D_main_bss_80130B38;
extern u8 D_main_bss_80130B39;
extern u8 D_main_bss_80130B3A;
extern u8 D_main_bss_80130B56;
extern u8 D_main_bss_80130B6C;
extern u8 D_main_bss_80130BA0;
extern s32 D_main_bss_80137CFC;

void runIdleFramesAndLoadSaveData(void) {
    struct IdleCameraArgs camera;
    void *asset;
    u32 i;

    rs_memset((u8 *)&camera, 0, sizeof(camera));
    camera.width = 0x140;
    camera.height = 0xE0;
    camera.centerX = 0xA0;
    camera.centerY = 0x70;
    camera.fov = 45.0f;
    camera.nearPlane = 0.5f;
    camera.farPlane = 10.0f;
    clearVec4QuadStruct(camera.matrix);
    setFrameLevelStateBytes(0, 0, 0);
    i = 0;
    do {
        i++;
        pollControllerInputs();
        waitForPrevFrameDone();
        frameStartReset();
        setupCameraMatrices(&camera);
        drawFrameProfilerBars();
        submitGfxFrame();
    } while (i < 0x20);
    rs_memset((u8 *)&gSaveDataBody, 0, 0xB0);
    resetGameSettingsAndMissionStats();
    D_main_bss_80137CFC = findManifestEntryByName("data");
    D_main_bss_8013A5B0 = 0;
    D_main_bss_8013A5B1 = 0;
    asset = load_asset("gamesave");
    if (!initSaveData(asset, classifySaveStateFromInput)) {
        D_main_bss_80130B6C = 1;
    }
    rs_free(asset);
    /* The goto into the first branch reproduces the target's block layout. */
    if (D_main_bss_8013A5B0 == 1) {
    reset:
        resetSettingsClearSaveAndReload();
        D_main_bss_8013A5B0 = 0;
    } else if (!(u8)loadSaveDataIfNotLoaded() || (u8)isSaveStateNotPending()) {
        goto reset;
    }
    i = 0;
    freeManifestSegmentAssets(D_main_bss_80137CFC);
    D_main_bss_80130B3A = 0;
    D_main_bss_80130B39 = 0;
    D_main_bss_80130BA0 = 0;
    D_main_bss_80130B38 = 0;
    gMissionState.unk20 = 1;
    gMissionState.unk21 = 0;
    do {
        i++;
        pollControllerInputs();
        waitForPrevFrameDone();
        frameStartReset();
        setupCameraMatrices(&camera);
        drawFrameProfilerBars();
        submitGfxFrame();
    } while (i < 8);
    D_main_bss_80130B56 = !(u8)isControllerStickReady(0);
    applyAccountUnlocksToSettings();
}

void applySaveSlotToMissionState(u8 arg0) {
    u8 medals[0x14];
    u8 i;
    u32 j;
    struct account_data *acct;
    struct MissionState *ms;

    for (i = 0; i < 1; i++) {
        gMissionState.numLives[i] = 3;
    }
    acct = &D_main_bss_8013A5D4[arg0];
    j = 0;
    ms = &gMissionState;
    for (; j < 1; j++) {
        (&ms->playerRank)[j] = acct->unk04;
        rs_strcpy(D_main_bss_80130B47 + j * 4, (u8 *)acct);
        ((struct GameSettings *)(D_main_bss_80130B47 - 7))->unlockAndSettingsFlags[j] =
            (((struct GameSettings *)(D_main_bss_80130B47 - 7))->unlockAndSettingsFlags[j] & 0xFF8001FF) |
            (acct->unk0C & 0x7FFE00);
    }
    gMissionState.maxUnlockedLevel = acct->unk05;
    gGameSettings.currentLevel = acct->unk05;
    gMissionState.accountNumber = acct->accountNumber;
    gGameSettings.unk04 = arg0;
    parseAccountDataBytes(acct, medals);
    zmemcpy(gMissionState.medalPerLevel, medals, 0x13);
    gMissionState.unk21 = 1;
    if (gGameSettings.cheatCodeFlags[0] & 0x1000000) {
        gGameSettings.unlockAndSettingsFlags[0] |= 0x1FE00;
    }
    if (gSaveDataBody.unk51 != arg0) {
        gSaveDataBody.unk51 = arg0;
        persistSaveDataBody();
    }
}

void loadDefaultHighScores(void) {
    s8 var_a3;

    for (var_a3 = 0; var_a3 < 10; var_a3++) {
        gSaveDataBody.highscores[var_a3].name[0] = defaultHighscoreNames[var_a3][0];
        gSaveDataBody.highscores[var_a3].name[1] = defaultHighscoreNames[var_a3][1];
        gSaveDataBody.highscores[var_a3].name[2] = defaultHighscoreNames[var_a3][2];
        gSaveDataBody.highscores[var_a3].medals.as_short = 9 - var_a3;
        gSaveDataBody.highscores[var_a3].current_level = 9 - var_a3;
    }
}

// The placement of this array is EXTERMELY precise
// The short story is that, seemingly, the pointers of this array end up in the .text
// section of the output, even though small .data has (ostensibly) disabled via -G0
char *defaultHighscoreNames[0xA] = { "FLO", "HOL", "TOM", "JUE", "THG", "SIR", "MAR", "BST", "RFH", "CHR" };

void highScoreBubbleSort(u8 arg0) {
    u8 medalCounts[3];
    struct EliteRogueData temp_account_data;
    s32 var_a2;
    s32 var_s1;
    s32 var_s3;
    s32 medals;

    gGameSettings.unk24 = 0;
    medalCounts[2] = 0;
    medalCounts[1] = 0;
    medalCounts[0] = 0;
    for (var_s3 = 0; var_s3 < NUM_LEVELS; var_s3++) {
        if (gMissionState.medalPerLevel[var_s3] == MEDAL_NONE) continue;
        medalCounts[gMissionState.medalPerLevel[var_s3] - 1]++;
    }
    medals = (medalCounts[0] | (medalCounts[1] << 5) | (medalCounts[2] << 10));

    var_a2 = -1;
    for (var_s3 = 0; var_s3 < 10; var_s3++) {
        if (gSaveDataBody.highscores[var_s3].accountNumber == gMissionState.accountNumber) {
            var_a2 = var_s3;
            break;
        }
    }

    if (var_a2 != -1) {
        setAccountHighscore(var_a2, medalCounts[0] | (medalCounts[1] << 5) | (medalCounts[2] << 10), arg0);
    } else {
        for (var_s3 = 0; var_s3 < 10; var_s3++) {
            if (medals < getAccountHighscore(var_s3)) continue;
            for (var_s1 = 8; var_s1 >= var_s3; var_s1--) {
                gSaveDataBody.highscores[var_s1 + 1] = gSaveDataBody.highscores[var_s1];
            }
            setAccountHighscore(var_s3, medalCounts[0] | (medalCounts[1] << 5) | (medalCounts[2] << 10), arg0);
            break;
        }
    }

    for (var_s3 = 0; var_s3 < 10; var_s3++) {
        for (var_s1 = var_s3 + 1; var_s1 < 10; var_s1++) {
            if (getAccountHighscore(var_s3) < getAccountHighscore(var_s1)) {
                temp_account_data = gSaveDataBody.highscores[var_s3];
                gSaveDataBody.highscores[var_s3] = gSaveDataBody.highscores[var_s1];
                gSaveDataBody.highscores[var_s1] = temp_account_data;
            }
        }
    }

    gGameSettings.unk24 = 0;
    for (var_s3 = 0; var_s3 < 10; var_s3++) {
        if (gSaveDataBody.highscores[var_s3].accountNumber == gMissionState.accountNumber) {
            gGameSettings.unk24 = var_s3 + 1;
            break;
        }
    }
}

void applyAccountUnlocksToSettings(void) {
    u32 i; /* u32 counter truncated with (u8) at each use: matching artifact */

    gGameSettings.unlockAndSettingsFlags[1] = gSaveDataBody.unk00;
    for (i = 0; (u8)i < 1; i++) {
        gGameSettings.unlockAndSettingsFlags[(u8)i] = (gGameSettings.unlockAndSettingsFlags[(u8)i] & ~0x8B) | (gSaveDataBody.unk04 & 0x8B);
    }
    gGameSettings.cheatCodeFlags[0] = 0;
    gGameSettings.cheatCodeFlags[1] = 0;
    gGameSettings.musicVolume = gSaveDataBody.musicVolume;
    gGameSettings.soundFxVolume = gSaveDataBody.soundFxVolume;
    gGameSettings.speechVolume = gSaveDataBody.speechVolume;
    gGameSettings.controllerSetting = gSaveDataBody.controllerSetting;
    gGameSettings.languageSelect = gSaveDataBody.unkA3[5];
    i = 0;
    do {
        u8 idx = i;

        if ((gSaveDataBody.cheatCodeFlags[idx >> 5] & (1 << (i & 0x1F))) && isCheatCodeIndexAllowed(idx)) {
            gGameSettings.cheatCodeFlags[idx >> 5] = gGameSettings.cheatCodeFlags[idx >> 5] | (1 << (i & 0x1F));
        }
        i++;
    } while ((u8)i < 0x1D);
    if (gGameSettings.unk23 == 0) {
        gGameSettings.unlockAndSettingsFlags[1] &= ~1;
        if (D_main_bss_8013A669 == 1) {
            serializeSettingsToSaveAndPersist();
        }
    } else {
        if (D_main_bss_8013A669 == 0) {
            gGameSettings.unlockAndSettingsFlags[1] |= 1;
            serializeSettingsToSaveAndPersist();
        }
    }
}

void serializeSettingsToSaveAndPersist(void) {
    u8 buf[0x10];
    u32 i;

    gSaveDataBody.cheatCodeFlags[0] = 0;
    gSaveDataBody.cheatCodeFlags[1] = 0;
    gSaveDataBody.unk00 = gGameSettings.unlockAndSettingsFlags[1];
    gSaveDataBody.unk04 = gGameSettings.unlockAndSettingsFlags[0] & 0x8B;
    gSaveDataBody.musicVolume = gGameSettings.musicVolume;
    gSaveDataBody.soundFxVolume = gGameSettings.soundFxVolume;
    gSaveDataBody.speechVolume = gGameSettings.speechVolume;
    gSaveDataBody.controllerSetting = gGameSettings.controllerSetting;
    gSaveDataBody.unkA3[5] = gGameSettings.languageSelect;
    i = 0;
    do {
        u8 idx = i;

        if ((gGameSettings.cheatCodeFlags[idx >> 5] & (1 << (i & 0x1F))) && isCheatCodeIndexAllowed(idx)) {
            gSaveDataBody.cheatCodeFlags[idx >> 5] |= 1 << (i & 0x1F);
        }
        i++;
    } while ((u8)i < 0x1D);
    gSaveDataBody.unkA2 = 0x3A;
    gSaveDataBody.unkA3[6] = gGameSettings.unk23;
    ((struct SaveCheatHashView *)&gSaveDataBody)->cheatHash = gGameSettings.nabooStarfighterCheatHash;
    if (D_main_800A0A60 == -1) {
        if (!(u8)saveLoadDispatcher(1, 0, 0, buf, &gSaveDataBody, 0xB0)) {
            gGameSettings.unk2C = 1;
        }
        if (!(u8)saveLoadDispatcher(1, 0, 1, buf, &gSaveDataBody, 0xB0)) {
            gGameSettings.unk2C = 1;
        }
    } else {
        triggerSaveMessage();
    }
}

void setUnlockBitAndPersist(u8 idx) {
    u8 *byte;
    u8 buf[0x10];
    struct D_8013A5C0_type *save = &gSaveDataBody;

    byte = &save->unkA3[idx >> 3];
    if (!((*byte >> (idx & 7)) & 1)) {
        save->unkA3[idx >> 3] |= 1 << (idx & 7);
        if (D_main_800A0A60 != -1) {
            unregisterServiceWorker(D_main_800A0A60);
        }
        D_main_800A0A60 = -1;
        save->unkA2 = 0x3A;
        save->unkA3[6] = gGameSettings.unk23;
        *(u32 *)&save->unkAC = gGameSettings.nabooStarfighterCheatHash;
        if (!(u8)saveLoadDispatcher(1, 0, 0, buf, save, 0xB0)) {
            gGameSettings.unk2C = 1;
        }
        if (!(u8)saveLoadDispatcher(1, 0, 1, buf, save, 0xB0)) {
            gGameSettings.unk2C = 1;
        }
    }
}

void applyMusicOrSfxVolume(u8, u16, u8, u8);
void setSpeechVolume(u8);
void setMusyXVoiceTickGate(u8);

void applyVolumeSettingsToMixer(void) {
    struct GameSettings *gs = &gGameSettings;
    u8 music;
    u8 sfx;
    u8 speech;

    music = gs->musicVolume;
    sfx = gs->soundFxVolume;
    speech = gs->speechVolume;
    gs->unlockAndSettingsFlags[1] &= ~2;
    gs->unlockAndSettingsFlags[1] &= ~4;
    gs->unlockAndSettingsFlags[1] &= ~8;
    if (music == 0) {
        gs->unlockAndSettingsFlags[1] |= 2;
    }
    if (sfx == 0) {
        gs->unlockAndSettingsFlags[1] |= 4;
    }
    if (speech == 0) {
        gs->unlockAndSettingsFlags[1] |= 8;
    }
    applyMusicOrSfxVolume(music, 0, 1, 0);
    applyMusicOrSfxVolume(sfx, 0, 0, 1);
    setSpeechVolume(speech);
    setMusyXVoiceTickGate(((u8 *)gs)[0x13] & 0x80);
}

u32 getUsableRdramSize(void);

void resetGameSettingsAndMissionStats(void) {
    u8 i;

    rs_memset((u8 *)&gGameSettings, 0, 0x30);
    rs_memset((u8 *)&gMissionState, 0, 0x28);
    rs_memset((u8 *)&missionStats, 0, 0x10);
    gGameSettings.unlockAndSettingsFlags[1] = 0x10;
    gGameSettings.unk2C = 0;
    for (i = 0; i < 1; i++) {
        gGameSettings.unlockAndSettingsFlags[i] = 0x19B;
    }
    gGameSettings.unk23 = getUsableRdramSize() > 0x400000;
    gGameSettings.unlockAndSettingsFlags[1] &= ~1;
    if (gGameSettings.unk23) {
        gGameSettings.unlockAndSettingsFlags[1] |= 1;
    }
    gGameSettings.musicVolume   = 0x7F;
    gGameSettings.soundFxVolume = 0x7F;
    gGameSettings.speechVolume  = 0x7F;
    GAME_SETTING_UNSET(1, GAME_SETTINGS_MONO_STEREO);
    GAME_SETTING_UNSET(1, GAME_SETTINGS_MUTE_SFX);
    GAME_SETTING_UNSET(1, GAME_SETTINGS_MUTE_SPEECH);
    GAME_SETTING_SET(1, GAME_SETTINGS_DISABLE_SUBTITLES);
}

char *generateUnlockString(u8 arg0) {
    s32 flags;
    s32 isBonus;
    char *head;

    isBonus = 0;
    flags = D_main_bss_80130B4C & 0x7FFE00;
    flags &= ~D_main_bss_80130B18;
    if (arg0 == 4 || arg0 == 9) {
        isBonus = 1;
    }
    head = getGameOrFrontText(isBonus == 1 ? 0xD3 : 0xD2);
    if (flags & 0x200) {
        sprintf(gUnlockString, "%s %s%s", head, getGameOrFrontText(0x4B), getGameOrFrontText(0x4D));
    }
    if (flags & 0x400) {
        sprintf(gUnlockString, "%s %s%s", head, getGameOrFrontText(0x4B), getGameOrFrontText(0x50));
    }
    if (flags & 0x800) {
        sprintf(gUnlockString, "%s %s", head, getGameOrFrontText(0x51));
    }
    if (flags & 0x1000) {
        sprintf(gUnlockString, "%s %s%s", head, getGameOrFrontText(0x4B), getGameOrFrontText(0x53));
    }
    if (flags & 0x2000) {
        sprintf(gUnlockString, "%s %s", head, getGameOrFrontText(0x55));
    }
    if (flags & 0x4000) {
        sprintf(gUnlockString, "%s %s", head, getGameOrFrontText(0x56));
    }
    if (flags & 0x8000) {
        sprintf(gUnlockString, "%s %s%s", head, getGameOrFrontText(0x4B), getGameOrFrontText(0x52));
    }
    if (flags & 0x10000) {
        sprintf(gUnlockString, "%s %s%s", head, getGameOrFrontText(0x4B), getGameOrFrontText(0x4C));
    }
    if (flags == 0) {
        return NULL;
    }
    return gUnlockString;
}

s32 getActiveAccountsBitmask(void) {
    return gSaveDataBody.unk50;
}

s32 getAccountUnk51(void) {
    return gSaveDataBody.unk51;
}

void createAccountProfile(u8 *name, s32 id) {
    u32 i;
    struct MissionState *ms;

    initializeNumLives();
    i = 0;
    ms = &gMissionState;
    for (; i < 1; i++) {
        (&ms->playerRank)[i] = 0;
        rs_strcpy(D_main_bss_80130B47 + i * 4, name);
        ((struct GameSettings *)(D_main_bss_80130B47 - 7))->unlockAndSettingsFlags[i] &= 0xFF8001FF;
    }
    gMissionState.maxUnlockedLevel = 0;
    rs_memset(gMissionState.medalPerLevel, 0, 0x13);
    gGameSettings.currentLevel = 0;
    gGameSettings.unk04 = id;
    gMissionState.unk21 = 1;
    if (gGameSettings.cheatCodeFlags[0] & 0x1000000) {
        gGameSettings.unlockAndSettingsFlags[0] |= 0x1FE00;
    }
    gMissionState.accountNumber = findUnusedAccountId();
    loadAccountDataIntoStruct(id);
}

void initPlayerMissionStateFromSettings(void) {
    u32 i;
    u8 *state;

    for (i = 0; i < 1; i++) {
        state = (u8 *)&gMissionState + i;
        state[2] = gGameSettings.secondaryWeapon;
        state[3] = getSecondaryWeaponCount(gGameSettings.vehicleId, gGameSettings.secondaryWeapon);
    }
    gMissionState.completedObjectiveFlags = 0;
    gMissionState.hiddenObjectiveFlags = 0;
    gMissionState.numMissionObjectives = 0;
    rs_memset((u8 *)&missionStats, 0, 0x10);
}

void initializeNumLives(void) {
    u8 var_v1;

    for (var_v1 = 0; var_v1 < 1; var_v1++) {
        gMissionState.numLives[var_v1] = 3;
    }
}

extern struct account_data D_main_bss_8013A550;

struct account_data *loadAccountDataIntoStruct(u8 arg0) {
    struct account_data *acc = &D_main_bss_8013A550;

    rs_strcpy((u8 *)acc->name, (u8 *)gGameSettings.name);
    acc->unk04 = gMissionState.playerRank;
    acc->unk05 = gMissionState.maxUnlockedLevel;
    acc->unk0C = gGameSettings.unlockAndSettingsFlags[0] & 0x7FFE00;
    acc->accountNumber = gMissionState.accountNumber;
    packAccountProgressBits(acc, gMissionState.medalPerLevel);
    copyAccountRecordAndMarkActive(acc, arg0);
    return acc;
}

void parseAccountDataBytes(struct account_data *arg0, u8 *arg1) {
    u8 i;

    for (i = 0; i < 0x13; i++) {
        arg1[i] = (((u8 *)arg0 + (i >> 2))[6] >> ((i & 3) * 2)) & 3;
    }
}

void packAccountProgressBits(struct account_data *arg0, u8 *arg1) {
    u8 i;

    for (i = 0; i < 5; i++) {
        ((u8 *)arg0 + i)[6] = 0;
    }
    for (i = 0; i < 0x13; i++) {
        ((u8 *)arg0 + (i >> 2))[6] |= (arg1[i] & 3) << ((i & 3) * 2);
    }
}

struct EliteRogueData *getSaveScratchBufferPtr(void) {
    return gSaveDataBody.highscores;
}

u8 findUnusedAccountId(void) {
    u8 var_a0;
    u8 found;
    u8 var_v1;

    for (var_a0 = 1; var_a0 < 0xFF; var_a0++) {
        found = 0;
        for (var_v1 = 0; var_v1 < 10; var_v1++) {
            if (gSaveDataBody.highscores[var_v1].accountNumber == var_a0) {
                found = 1;
                break;
            }
        }
        if (found == 0) break;
    }
    return var_a0;
}

void resetGameSettingsAndMissionStats(void);

void resetSettingsClearSaveAndReload(void) {
    resetGameSettingsAndMissionStats();
    rs_memset((u8 *)&gSaveDataBody, 0, 0xB0);
    loadDefaultHighScores();
    persistSaveDataBody();
    serializeSettingsToSaveAndPersist();
}

u32 getUsableRdramSize(void);

void initIdleDemoTimersAndSave(void) {
    u8 i;

    for (i = 0; i < 1; i++) {
        gGameSettings.unlockAndSettingsFlags[i] = 0x19B;
    }
    gGameSettings.unk23 = getUsableRdramSize() > 0x400000;
    gGameSettings.unlockAndSettingsFlags[1] &= ~1;
    if (gGameSettings.unk23) {
        gGameSettings.unlockAndSettingsFlags[1] |= 1;
    }
}

void resetMixerVolumesAndFlags(void) {
    gGameSettings.musicVolume   = 0x7F;
    gGameSettings.soundFxVolume = 0x7F;
    gGameSettings.speechVolume  = 0x7F;
    GAME_SETTING_UNSET(1, GAME_SETTINGS_MONO_STEREO);
    GAME_SETTING_UNSET(1, GAME_SETTINGS_MUTE_SFX);
    GAME_SETTING_UNSET(1, GAME_SETTINGS_MUTE_SPEECH);
    GAME_SETTING_SET(1, GAME_SETTINGS_DISABLE_SUBTITLES);
}

s32 isUnlockBitSet(u8 arg0) {
    u16 huh;
    huh = arg0;
    huh = gSaveDataBody.unkA3[arg0 / 8] >> (huh % 8);
    return huh & 1;
}

void gatherActiveUnlockFlags(void) {
    gMissionState.activeUnlockFlags = gGameSettings.unlockAndSettingsFlags[0] & ~0xFF8001FF;
}

void syncMissionUnlockBitsToSettings(void) {
    u32 bitmask = ~0xFF8001FF;
    gGameSettings.unlockAndSettingsFlags[0] = (gGameSettings.unlockAndSettingsFlags[0] & bitmask & gMissionState.activeUnlockFlags) | (gGameSettings.unlockAndSettingsFlags[0] & ~bitmask);
}

void unlockMissleUpgradeOnLevelCompletion(u8 levelId) {
    if (levelId == LEVEL_GERRARDV) {
        gGameSettings.unlockAndSettingsFlags[0] |= GAME_SETTING_MASK(GAME_SETTINGS_ADVANCED_TORPEDOS);
    }
    if (levelId == LEVEL_KESSEL_PRISON) {
        gGameSettings.unlockAndSettingsFlags[0] |= GAME_SETTING_MASK(GAME_SETTINGS_ADVANCED_MISSILES);
    }
}

struct account_data *getAccountDataPtr(u8 arg0) {
    struct account_data *temp_v1;

    temp_v1 = &gSaveDataBody.accounts[arg0];
    if (temp_v1->unk05 >= 0x11) {
        temp_v1->unk05 = 0x10;
    }
    return temp_v1;
}

void copyAccountRecordAndMarkActive(struct account_data *arg0, u8 arg1) {
    struct account_data *temp_a0;

    if (arg0->unk05 >= 0x11) {
        arg0->unk05 = 0x10;
    }
    temp_a0 = &gSaveDataBody.accounts[arg1];
    if (arg0 != temp_a0) {
        zmemcpy(temp_a0, arg0, sizeof(struct account_data));
    }
    gSaveDataBody.unk51 = arg1;
    gSaveDataBody.unk50 |= (1 << arg1);
    persistSaveDataBody();
}

void clearAccountRecordAndMarkInactive(u8 arg0) {
    rs_memset(&gSaveDataBody.accounts[arg0], 0, sizeof(struct account_data));
    gSaveDataBody.unk50 &= ~(1 << arg0);
    persistSaveDataBody();
}

void saveServiceWorker(OSId *);

void registerSaveService(u8 arg0) {
    D_main_800A0A60 = registerServiceWorker(4, 0x800, arg0, saveServiceWorker);
    startServiceWorker(D_main_800A0A60);
    D_main_bss_8013A5B1 = 0;
}

void stopSaveServiceWorker(void) {
    if (D_main_800A0A60 != -1) {
        unregisterServiceWorker(D_main_800A0A60);
    }
    D_main_800A0A60 = -1;
}

s32 isViModeTypePal(void) {
    return getViModeType() == 1;
}

void cycleIdleDemoId(void) {
    gGameSettings.demoId = (gGameSettings.demoId + 1) % 6;
    if (gGameSettings.demoId == 5) {
        if (gGameSettings.unk15 < 4) {
            gGameSettings.unk15 += 1;
            gGameSettings.demoId = 0;
        } else {
            gGameSettings.unk15 = 0;
        }
    }
}

s32 classifySaveStateFromInput(s32 arg0) {
    switch (arg0) {
        case 6:
            return 1;
        case 8:
            D_main_bss_8013A5B0 = 1;
            return 2;
        case 9:
            return 1;
        default:
            return 0;
    }
}

u8 loadOrSaveEepromRecord(u8, u8, u8, void *, s32);

s32 loadSaveDataIfNotLoaded(void) {
    struct GameSettings *gs = &gGameSettings;
    u8 result;

    if (*(u8 *)&gs->unk2C != 0) {
        return 0;
    }
    result = loadOrSaveEepromRecord(1, 0, 0, &gSaveDataBody, 0xB0);
    if (result != 0) {
        result = loadOrSaveEepromRecord(1, 0, 1, &gSaveDataBody, 0xB0);
    }
    gs->nabooStarfighterCheatHash = *(u32 *)&gSaveDataBody.unkAC;
    return result == 0;
}

void persistSaveDataBody(void) {
    u8 buf[0x10];

    gSaveDataBody.unkA2 = 0x3A;
    gSaveDataBody.unkA3[6] = gGameSettings.unk23;
    ((struct SaveCheatHashView *)&gSaveDataBody)->cheatHash = gGameSettings.nabooStarfighterCheatHash;
    if (D_main_800A0A60 == -1) {
        if (!(u8)saveLoadDispatcher(1, 0, 0, buf, &gSaveDataBody, 0xB0)) {
            gGameSettings.unk2C = 1;
        }
        if (!(u8)saveLoadDispatcher(1, 0, 1, buf, &gSaveDataBody, 0xB0)) {
            gGameSettings.unk2C = 1;
        }
    } else {
        triggerSaveMessage();
    }
}

void triggerSaveMessage(void) {
    struct D_80111100_type *msg = rs_malloc(0x14, 0);

    rs_memset((u8 *)msg, 0, 0x14);
    sendServiceMessage(D_main_bss_80138920, D_main_800A0A60, msg, 0);
}

void *recvServiceMessage(s32);
void saveServiceWorker(OSId *arg0) {
    u8 buf[0x10];
    void *msg;

    rs_memset(buf, 0, 0x10);
    while (1) {
        msg = recvServiceMessage(*arg0);
        if (!(u8)saveLoadDispatcher(1, 0, 0, buf, &gSaveDataBody, 0xB0)) {
            gGameSettings.unk2C = 1;
        }
        if (!(u8)saveLoadDispatcher(1, 0, 1, buf, &gSaveDataBody, 0xB0)) {
            gGameSettings.unk2C = 1;
        }
        rs_free(msg);
    }
}

s32 isSaveStateNotPending(void) {
    return gSaveDataBody.unkA2 != 0x3A;
}

void setAccountHighscore(u8 arg0, u16 arg1, u8 levelId) {
    gSaveDataBody.highscores[arg0].name[0] = gGameSettings.name[0];
    gSaveDataBody.highscores[arg0].name[1] = gGameSettings.name[1];
    gSaveDataBody.highscores[arg0].name[2] = gGameSettings.name[2];
    gSaveDataBody.highscores[arg0].current_level = levelId;
    gSaveDataBody.highscores[arg0].medals.as_short = arg1;
    gSaveDataBody.highscores[arg0].accountNumber = gMissionState.accountNumber;
}

s32 getAccountHighscore(u8 arg0) {
    s32 medals;

    medals = gSaveDataBody.highscores[arg0].medals.as_short;
    medals = ((medals & 0x1F) + 2*((medals >> 5) & 0x1F) + 4*((medals >> 10) & 0x1F)) * 2;
    if (gSaveDataBody.highscores[arg0].accountNumber == gMissionState.accountNumber) {
        medals += 1;
    }
    return medals;
}

s32 getSecondaryWeaponCount(u8 craftId, u8 arg1) {
    s32 count;

    count = 0;
    switch (craftId) {
    case CRAFT_XWING:
        count = 6;
        if (arg1 == SECONDARY_WEAPON_ION_CANNON) {
            count = 0xFF;
        }
        break;
    case CRAFT_YWING:
        count = 0x14;
        break;
    case CRAFT_VWING:
    case CRAFT_SNOWSPEEDER:
        count = 6;
        break;
    case CRAFT_FALCON:
        count = 0xF;
        break;
    case CRAFT_AWING:
    case CRAFT_TIEINTER:
        count = 8;
        break;
    case CRAFT_T16:
        count = 0xFF;
        break;
    case CRAFT_KOELSCH:
        count = 0xA;
        break;
    }
    return count;
}

INCLUDE_ASM("asm/nonmatchings/main/6E500", fake_func_8006F4AC);

// DO NOT DELTE ME, I'M REQUIRED FOR MATCHING
u32 data_junk = 0x03A0F021;
