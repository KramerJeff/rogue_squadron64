#include "common.h"
#include "common_variables.h"

#include "cheat_codes.h"
#include "crafts.h"
#include "levels.h"
#include "secondary_weapons.h"
#include "medals.h"
#include "game_settings.h"
#include "mission_state.h"

#include "main/bss_80136FD0.h"

#include "main/08510.h"
#include "main/1D000.h"
#include "menu_overlay/110410.h"
#include "menu_overlay/115E00.h"
#define menuOverlayInit menuOverlayInit_hdr // header declares the last param as u8; the original takes it unnarrowed
#include "menu_overlay/12CA40.h"
#undef menuOverlayInit
#include "game_config.h"
#include "mission_stats.h"
#include "main/033C0.h"
#include "main/04030.h"
#include "main/04080.h"
#include "main/192E0.h"
#include "main/3EB20.h"
#include "main/562A0.h"
#include "main/66FB0.h"
#include "main/7A8E0.h"
#include "main/84830.h"
#include "menu_overlay/1197D0.h"

// Interim externs (symbols without a declaring header)
extern Mat4x3 D_menu_overlay_800CD438;
extern f32 D_menu_overlay_800CD40C[];
extern u8 dLevelByDemoId[];
extern u16 D_menu_overlay_800CFF50;
extern u8 D_menu_overlay_800CFF60[];
extern u8 D_main_bss_80130B3A;
extern s32 D_main_bss_80137CFC;
int sprintf(char *, const char *, ...);
s32 runResultsTextScreenLoop(u8, char *);
void setupCameraMatrices(void *);
void runVideoFrameTick(struct game_config_0x10 *, struct game_config_0x2C *, struct game_config_0x1C *);
void registerSaveService(u8);
void stopSaveServiceWorker(void);
void menuControllerInput(s32, u8);
void runModelViewerLoop(s32, u8);
void runMenuRandomBackdropScreen(s32, void *, u8, u8);
void runMenuShipSelectScreen(s32);
void runMenuModelViewerScreen(s32);
void menuSubtype02Handler(s32);

struct BootConfigView {
    u8  pad00[0x18];
    u8  u18;
    u8  pad19[0x7];
    u16 u20;
    u8  pad22[0x2];
    u16 u24;
};

struct BootConfigBytes {
    u8  pad00[0x22];
    u8  u22;
};

struct MenuModeEntry {
    u16 u0;
    u16 u2;
    u16 u4;
    u16 u6;
    u8  u8;
    u8  u9;
    u8  uA;
    u8  padB;
    u16 uC;
    u16 uE;
    u16 u10;
    u16 u12;
    u16 u14;
    u16 u16;
    u8  u18;
    u8  pad19;
};

extern struct MenuModeEntry D_menu_overlay_800CD2B0[];


INCLUDE_ASM("asm/nonmatchings/menu_overlay/12CA40", menuOverlayInit);

#if 0
// NON_MATCHING: score 65 - instruction-for-instruction the same shape except register numbering in the D_menu_overlay_800CD2B0 entry block (base t0/idx v0 in target, a0/v1 here); also needs reloc_addrs lines for the 15 literal -0xB0($s1) stores to D_menu_overlay_800CFF50 (see report)
void menuOverlayInit(struct GameSettings *arg0, u8 arg1, s32 arg2) {
    struct MenuModeEntry *t;
    u32 flags;
    u32 idx;
    u32 x;

    D_menu_overlay_800CFF50 = arg1;
    D_main_bss_80130B3A = 1;
    zmemcpy(D_menu_overlay_800CFF60, (u8 *)&gBootConfig, 0x50);
    initNewAndPreviousButtonsPressed();
    do {
        tickMusyXIfActive();
        while (!anyAudioSlotActive()) {
        }
        t = D_menu_overlay_800CD2B0;
        t += D_menu_overlay_800CFF50;
        gBootConfig.unk10.unk2 = t->u0;
        gBootConfig.unk10.unk4 = t->u2;
        gBootConfig.unk10.unk6 = 0x10;
        gBootConfig.unk2C.unk14 = t->u4;
        gBootConfig.unk2C.unk16 = t->u6;
        gBootConfig.unk2C.unk0C = t->u10 << 10;
        gBootConfig.unk2C.unk04 = t->u12 << 10;
        x = t->u14;
        gBootConfig.unk2C.unk08 = x << 10;
        gBootConfig.unk2C.unk18 = t->u16;
        gBootConfig.unk1C.unk04 = t->u8;
        gBootConfig.unk1C.unk05 = t->u9;
        ((struct BootConfigBytes *)&gBootConfig)->u22 = t->uA;
        gBootConfig.unk1C.unk00 = t->uC;
        ((struct BootConfigView *)&gBootConfig)->u18 = t->u18;
        gBootConfig.unk2C.unk10 = 0x400;
        gBootConfig.unk2C.unk12 = 0x200;
        ((struct BootConfigView *)&gBootConfig)->u24 = t->uE;
        if (arg0->unk23 == 1) {
            gBootConfig.unk2C.unk08 = x << 11;
        }
        runVideoFrameTick(&gBootConfig.unk10, &gBootConfig.unk2C, &gBootConfig.unk1C);
        clearSceneBssRegion(1);
        D_main_bss_80137CFC = findManifestEntryByName("data");
        loadSndFiles();
        loadGameOrFrontTxtFile("front_TXT");
        registerSaveService(6);
        initTextTextureTarget();
        switch (D_menu_overlay_800CFF50) {
        case 0:
            if (!(u8)runHangarMenuFromOverlay(arg0, 0, arg0->currentLevel)) {
                D_menu_overlay_800CFF50 = 1;
                break;
            }
        crawl:
            if ((u8)getLevelIntroCrawlId(arg0->currentLevel) != 0xFF) {
                D_menu_overlay_800CFF50 = 6;
            } else {
                D_menu_overlay_800CFF50 = 11;
            }
            break;
        case 1:
            if (!(u8)drawRadarIcon(arg0, 0)) {
                D_menu_overlay_800CFF50 = 2;
            } else if (arg0->currentLevel == 0x10) {
                gGameSettings.vehicleId = 7;
                goto crawl;
            } else {
                D_menu_overlay_800CFF50 = 0;
            }
            break;
        case 4:
            arg0->unk02 = runResultsTextScreenLoop(3, "CHOOSE DIFFICULTY:");
            D_menu_overlay_800CFF50 = 5;
            break;
        case 5:
            arg0->controllerSetting = runResultsTextScreenLoop(4, "CHOOSE CONTROLLER STYLE:");
            D_menu_overlay_800CFF50 = 0;
            break;
        case 2:
            menuControllerInput(0, arg2);
            gGameSettings.unk24 = 0;
            if (arg2 == 11) {
                D_menu_overlay_800CFF50 = 12;
            } else {
                flags = gGameSettings.unlockAndSettingsFlags[1];
                if (flags & 0x20) {
                    gGameSettings.currentLevel = dLevelByDemoId[gGameSettings.demoId];
                    gGameSettings.vehicleId = dDefaultCraftForLevel[gGameSettings.currentLevel];
                    gGameSettings.unk02 = 0;
                    gMissionState.unk20 = 0;
                    D_menu_overlay_800CFF50 = 12;
                } else if (flags & 0x200) {
                    gGameSettings.unlockAndSettingsFlags[1] = flags & ~0x200;
                    gMissionState.unk20 = 0;
                    D_menu_overlay_800CFF50 = 10;
                } else if (gGameSettings.cheatCodeFlags[0] & 0x200000) {
                    gMissionState.unk20 = 0;
                    D_menu_overlay_800CFF50 = 8;
                } else if (gGameSettings.cheatCodeFlags[0] & 0x2000000) {
                    gMissionState.unk20 = 0;
                    D_menu_overlay_800CFF50 = 12;
                } else {
                    gMissionState.unk20 = 0;
                    gMissionState.unk22 = 0;
                    gMissionState.unk23 = 0;
                    D_menu_overlay_800CFF50 = 1;
                }
            }
            arg2 = 0;
            break;
        case 6:
            runModelViewerLoop(0, getLevelIntroCrawlId(arg0->currentLevel));
        set11:
            D_menu_overlay_800CFF50 = 11;
            break;
        case 3:
            runMenuRandomBackdropScreen(0, &missionStats, arg0->currentLevel, arg2);
            D_menu_overlay_800CFF50 = 12;
            break;
        case 8:
            runMenuShipSelectScreen(0);
            D_menu_overlay_800CFF50 = 12;
            if (gGameSettings.cheatCodeFlags[0] & 0x200000) {
                gGameSettings.cheatCodeFlags[0] &= ~0x200000;
                D_menu_overlay_800CFF50 = 2;
            }
            break;
        case 9:
            runMenuModelViewerScreen(0);
            D_menu_overlay_800CFF50 = 12;
            break;
        case 7:
            arg0->pad2D[0] = runResultsTextScreenLoop(5, "CHOOSE CUTSCENE TYPE:");
            D_menu_overlay_800CFF50 = 11;
            break;
        case 10:
            menuSubtype02Handler(0);
            D_menu_overlay_800CFF50 = 2;
            gGameSettings.cheatCodeFlags[0] &= ~0x20;
            if (gGameSettings.unlockAndSettingsFlags[1] & 0x400) {
                D_menu_overlay_800CFF50 = 12;
            }
            break;
        }
        bufferArbiterProducerScanWait();
        waitForAnyAudioSlot();
        freeTxtFile();
        freeManifestSegmentAssets(D_main_bss_80137CFC);
        stopSaveServiceWorker();
        clearDeferredClearRequest();
    } while ((u32)(D_menu_overlay_800CFF50 - 11) >= 2);
    arg0->secondaryWeapon = getSecondaryWeaponForLevelAndCraft(arg0->currentLevel, arg0->vehicleId, 0);
    zmemcpy((u8 *)&gBootConfig, D_menu_overlay_800CFF60, 0x50);
    D_main_bss_80130B3A = 0;
}
#endif

s32 drawRadarIcon(struct GameSettings *arg0, s32 arg1) {
    s32 temp_v0;
    u32 var_a2;
    u32 var_a3;

    var_a2 = gMissionState.maxUnlockedLevel;
    if (var_a2 >= 0x10U) {
        var_a2 = 0xF;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_GAMEFLO) {
        var_a2 = 0xF;
    }
    if (BEGGARS_CANYON_UNLOCKED || (gGameSettings.cheatCodeFlags[0] & 0x04000000)) {
        var_a2 = 0x10;
    }
    if (DEATH_STAR_UNLOCKED || (gGameSettings.cheatCodeFlags[0] & 0x08000000)) {
        var_a2 = 0x11;
    }
    if (HOTH_UNLOCKED || (gGameSettings.cheatCodeFlags[0] & 0x10000000)) {
        var_a2 = 0x12;
    }
    if (var_a2 >= arg0->currentLevel) {
        var_a3 = arg0->currentLevel;
    } else {
        var_a3 = var_a2;
    }
    initCraftSelectScreen(arg1, 1 << var_a3, (1 << (var_a2 + 1)) - 1);
    do {
        temp_v0 = tickCraftSelectScreen();
    } while (temp_v0 == 0xFFFFFF);
    drainAudioAndFinalizeSpeechBuffer();
    if (temp_v0 != 0xFFFFFE) {
        arg0->currentLevel = temp_v0;
        arg0->unk02 = 0;
        return 1;
    } else {
        return 0;
    }
}


s32 runResultsTextScreenLoop(u8 mode, char *title) {
    char *texts[0x20];
    char line[0x80];
    char *names[8] = { "ALPHA", "BETA", "GAMMA", "DELTA" };
    char *names2[3] = { "INTRO", "EXTRO", "SPECIAL" };
    char note[0x80];
    s32 sel;
    u32 last;
    u32 i;
    char *a;
    char *b;

    sel = last = 0;
    clearVec4QuadStruct(D_menu_overlay_800CD438);
    switch (mode) {
    case 1:
        last = 0x12;
        for (i = 0; i <= last; i++) {
            texts[i] = getGameOrFrontText(i);
        }
        break;
    case 2:
        last = 8;
        for (i = 0; i <= last; i++) {
            texts[i] = getGameOrFrontText(i + 0x18);
        }
        break;
    case 3:
        last = 3;
        for (i = 0; i <= last; i++) {
            texts[i] = getGameOrFrontText(i + 0x14);
        }
        sel = getLevelHardwiredDifficulty(gGameSettings.currentLevel);
        break;
    case 4:
        last = 3;
        for (i = 0; i <= last; i++) {
            texts[i] = names[i];
        }
        break;
    case 5:
        last = 2;
        for (i = 0; i <= last; i++) {
            texts[i] = names2[i];
        }
        break;
    }
    while (1) {
        rand();
        pollControllerInputs();
        setNewAndPreviousButtonsPressed();
        waitForPrevFrameDone();
        frameStartReset();
        for (i = 0; i <= last; i++) {
            sprintf(line, " %s", texts[i]);
            if (i == sel) {
                line[0] = 0x3E;
            }
        }
        if (mode == 3) {
            a = getGameOrFrontText(gGameSettings.currentLevel);
            b = getGameOrFrontText(getLevelHardwiredDifficulty(gGameSettings.currentLevel) + 0x14);
            sprintf(note, "\nNOTE: HARDWIRED DIFFICULTY FOR\n      %s\n      IS %s", a, b);
        }
        if (getControllerNewButtonsPressed(0) & 0x200800) {
            sel = (sel == 0) ? last : sel - 1;
        }
        if (getControllerNewButtonsPressed(0) & 0x100400) {
            sel = (sel == last) ? 0 : sel + 1;
        }
        if (getControllerNewButtonsPressed(0) & 0x5000) {
            break;
        }
        setupCameraMatrices(D_menu_overlay_800CD40C);
        drawFrameProfilerBars();
        submitGfxFrame();
    }
    bufferArbiterProducerScanWait();
    return sel;
}

s32 getAvailablePlayerCraftFlagsConsiderUnlocks(enum Level levelId) {
    s32 availableCraftFlags;

    availableCraftFlags = CRAFT_FLAG(dDefaultCraftForLevel[levelId]);
    if ((gMissionState.maxUnlockedLevel >= LEVEL_JADEMOON) && (levelId < gMissionState.maxUnlockedLevel) && (availableCraftFlags & 0xD)) {
        availableCraftFlags |= CRAFT_FLAG(CRAFT_AWING);
    }
    if ((gMissionState.maxUnlockedLevel >= LEVEL_TALORAAN) && (levelId < gMissionState.maxUnlockedLevel) && (availableCraftFlags & 0xD)) {
        availableCraftFlags |= CRAFT_FLAG(CRAFT_VWING);
    }
    if ((gMissionState.maxUnlockedLevel >= LEVEL_CALAMARI) && (levelId < gMissionState.maxUnlockedLevel) && (availableCraftFlags & 0xD)) {
        availableCraftFlags |= CRAFT_FLAG(CRAFT_XWING);
    }
    if (ALL_CRAFT_UNLOCKED) {
        availableCraftFlags |= 0x7F;
    }
    if ((gGameSettings.cheatCodeFlags[0] & 4) || MELLINIUM_FALCON_UNLOCKED) {
        availableCraftFlags |= CRAFT_FLAG(CRAFT_FALCON);
    }
    if ((gGameSettings.cheatCodeFlags[0] & 8) || TIE_INTERCEPTOR_UNLOCKED) {
        availableCraftFlags |= CRAFT_FLAG(CRAFT_TIEINTER);
    }
    if (levelId == LEVEL_TALORAAN) {
        availableCraftFlags &= ~CRAFT_FLAG(CRAFT_VWING);
        availableCraftFlags &= ~CRAFT_FLAG(CRAFT_SNOWSPEEDER);
    }
    if (levelId == LEVEL_TRENCH_RUN) {
        availableCraftFlags &= CRAFT_FLAG(CRAFT_XWING);
    }
    if (levelId == LEVEL_KESSEL_RESCUE) {
        availableCraftFlags &= CRAFT_FLAG(CRAFT_XWING) | CRAFT_FLAG(CRAFT_YWING);
    }
    if ((levelId == LEVEL_CORELLIA) || (levelId == LEVEL_CONST_YARD) || (levelId == LEVEL_FEST) || (levelId == LEVEL_HOTH)) {
        availableCraftFlags &= CRAFT_FLAG(CRAFT_SNOWSPEEDER);
    }
    if (levelId == LEVEL_BEGGARS_CANYON) {
        availableCraftFlags &= CRAFT_FLAG(CRAFT_T16);
    }
    return availableCraftFlags;
}

s32 getAvailablePlayerCraftFlagsIgnoreUnlocks(enum Level levelId) {
    s32 availableCraftFlags;

    availableCraftFlags = CRAFT_FLAG(dDefaultCraftForLevel[levelId]);
    if (availableCraftFlags & 0xD) {
        availableCraftFlags |= CRAFT_FLAG(CRAFT_XWING) | CRAFT_FLAG(CRAFT_AWING) | CRAFT_FLAG(CRAFT_VWING);
    }
    if (ALL_CRAFT_UNLOCKED) {
        availableCraftFlags |= 0x7F;
    }
    if ((gGameSettings.cheatCodeFlags[0] & 4) || MELLINIUM_FALCON_UNLOCKED) {
        availableCraftFlags |= CRAFT_FLAG(CRAFT_FALCON);
    }
    if ((gGameSettings.cheatCodeFlags[0] & 8) || TIE_INTERCEPTOR_UNLOCKED) {
        availableCraftFlags |= CRAFT_FLAG(CRAFT_TIEINTER);
    }
    if (levelId == LEVEL_TALORAAN) {
        availableCraftFlags &= ~CRAFT_FLAG(CRAFT_VWING);
        availableCraftFlags &= ~CRAFT_FLAG(CRAFT_SNOWSPEEDER);
    }
    if (levelId == LEVEL_TRENCH_RUN) {
        availableCraftFlags &= CRAFT_FLAG(CRAFT_XWING);
    }
    if (levelId == LEVEL_KESSEL_RESCUE) {
        availableCraftFlags &= CRAFT_FLAG(CRAFT_XWING) | CRAFT_FLAG(CRAFT_YWING);
    }
    if ((levelId == LEVEL_CORELLIA) || (levelId == LEVEL_CONST_YARD) || (levelId == LEVEL_FEST) || (levelId == LEVEL_HOTH)) {
        availableCraftFlags &= CRAFT_FLAG(CRAFT_SNOWSPEEDER);
    }
    if (levelId == LEVEL_BEGGARS_CANYON) {
        availableCraftFlags &= CRAFT_FLAG(CRAFT_T16);
    }
    return availableCraftFlags;
}

void unlockLevelsAndCraftsBasedOnMedalsEarned(u8 *medalsPerLevel) {
    u8 var_a1;
    u8 normalAllBronze;
    u8 unlockableAllBronze;
    u8 normalAllSilver;
    u8 unlockableAllSilver;
    u8 normalAllGold;
    u8 unlockableAllGold;
    u8 anyLevelsUnlocked;
    u8 temp_v1;
    u8 temp_v1_2;

    anyLevelsUnlocked = 0;
    normalAllBronze = 1;
    normalAllSilver = 1;
    normalAllGold   = 1;
    // Check the medals for all "normal" levels
    for (var_a1 = 0; var_a1 < LEVEL_BEGGARS_CANYON; var_a1++) {
        temp_v1 = medalsPerLevel[var_a1];
        if (temp_v1 < MEDAL_GOLD) {
            normalAllGold = 0;
        }
        if (temp_v1 < MEDAL_SILVER) {
            normalAllSilver = 0;
        }
        if (temp_v1 < MEDAL_BRONZE) {
            normalAllBronze = 0;
        }
    }
    if (normalAllBronze == 1) {
        if (!BEGGARS_CANYON_UNLOCKED) {
            anyLevelsUnlocked = 1;
        }
        GAME_SETTING_SET(0, GAME_SETTINGS_BEGGARS_CANYON);
    }
    if (normalAllSilver == 1) {
        if (!DEATH_STAR_UNLOCKED) {
            anyLevelsUnlocked = 1;
        }
        GAME_SETTING_SET(0, GAME_SETTINGS_DEATH_STAR);
    }
    if (normalAllGold == 1) {
        if (!HOTH_UNLOCKED) {
            anyLevelsUnlocked = 1;
        }
        GAME_SETTING_SET(0, GAME_SETTINGS_HOTH);
    }
    gMissionState.anyExtraLevelsUnlocked = anyLevelsUnlocked;
    unlockableAllBronze = 1;
    unlockableAllSilver = 1;
    unlockableAllGold   = 1;
    // Check the medals for all unlockable levels
    for (var_a1 = LEVEL_BEGGARS_CANYON; var_a1 < NUM_LEVELS; var_a1++) {
        temp_v1 = medalsPerLevel[var_a1];
        if (temp_v1 < MEDAL_GOLD) {
            unlockableAllGold = 0;
        }
        if (temp_v1 < MEDAL_SILVER) {
            unlockableAllSilver = 0;
        }
        if (temp_v1 < MEDAL_BRONZE) {
            unlockableAllBronze = 0;
        }
    }
    if (unlockableAllBronze == 1) {
        GAME_SETTING_SET(0, GAME_SETTINGS_MELLINIUM_FALCON);
    }
    if (unlockableAllSilver == 1) {
        GAME_SETTING_SET(0, GAME_SETTINGS_TIE_INTERCEPTOR);
    }
    if (unlockableAllGold == 1) {
        GAME_SETTING_SET(0, GAME_SETTINGS_ALL_CRAFT);
    }
}

f32 advanceWrappingPhaseAccumulator(void) {
    struct timeSnapshotFiller_arg0 sp10;
    f32 temp_fv0;
    f32 var_fs0;

    timeSnapshotFiller(&sp10);
    var_fs0 = sp10.unk20;
    D_main_bss_8013889C += 1;
    temp_fv0 = floatModulo(var_fs0, sp10.unk1C);
    if (temp_fv0 > 0.0f) {
        if ((temp_fv0 / sp10.unk1C) < 0.5f) {
            var_fs0 -= temp_fv0;
        } else {
            var_fs0 = (var_fs0 + sp10.unk1C) - temp_fv0;
        }
    }
    if (var_fs0 <= 0.0f) {
        var_fs0 = 0.016666668f;
    }
    if (var_fs0 > 0.16666667f) {
        var_fs0 = 0.16666667f;
    }
    return var_fs0;
}

s32 getLevelHardwiredDifficulty(u8 levelId) {
    return 0;
}

u8 getSecondaryWeaponForLevelAndCraft(u8 levelId, u8 craftId, u8 arg2) {
    s32 secondaryWeaponType;

    secondaryWeaponType = SECONDARY_WEAPON_NONE;
    switch (craftId) {
    case CRAFT_XWING:
        secondaryWeaponType = SECONDARY_WEAPON_PROTON_TORPEDOS;
        break;
    case CRAFT_YWING:
        secondaryWeaponType = SECONDARY_WEAPON_BOMBS;
        break;
    case CRAFT_AWING:
        secondaryWeaponType = SECONDARY_WEAPON_MISSLES;
        break;
    case CRAFT_VWING:
        secondaryWeaponType = SECONDARY_WEAPON_CLUSTER_MISSILES;
        break;
    case CRAFT_SNOWSPEEDER:
        secondaryWeaponType = SECONDARY_WEAPON_TOW_CABLE;
        break;
    case CRAFT_TIEINTER:
    case CRAFT_T16:
        secondaryWeaponType = SECONDARY_WEAPON_NONE;
        break;
    case CRAFT_FALCON:
    case CRAFT_KOELSCH:
        secondaryWeaponType = SECONDARY_WEAPON_SEEKER_TORPEDOS;
        break;
    }
    if (levelId == LEVEL_KESSEL_RESCUE) {
        if (craftId == CRAFT_XWING) {
            secondaryWeaponType = SECONDARY_WEAPON_ION_CANNON;
        }
    }
    if ((secondaryWeaponType == SECONDARY_WEAPON_MISSLES) && GAME_SETTING_IS_SET(arg2, GAME_SETTINGS_SEEKER_MISSILES)) {
        secondaryWeaponType = SECONDARY_WEAPON_SEEKER_MISSILES;
    }
    if ((secondaryWeaponType == SECONDARY_WEAPON_PROTON_TORPEDOS) && GAME_SETTING_IS_SET(arg2, GAME_SETTINGS_SEEKER_TORPEDOS)) {
        secondaryWeaponType = SECONDARY_WEAPON_SEEKER_TORPEDOS;
    }
    if ((secondaryWeaponType == SECONDARY_WEAPON_CLUSTER_MISSILES) && GAME_SETTING_IS_SET(arg2, GAME_SETTINGS_SEEKER_CLUSTER_MISSILES)) {
        secondaryWeaponType = SECONDARY_WEAPON_SEEKER_CLUSTER_MISSILES;
    }
    return secondaryWeaponType;
}

s32 hasKasanMoorDefected(u8 levelId) {
    return levelId < LEVEL_JADEMOON ? 4 : 5;
}

u8 runHangarMenuFromOverlay(struct GameSettings *arg0, u8 arg1, s32 arg2) {
    u8 temp;
    s32 temp_v0;

    hangarInitialize(temp = arg1, dDefaultCraftForLevel[arg2], getAvailablePlayerCraftFlagsConsiderUnlocks(arg2), arg2);
    do {
        temp_v0 = runHangarSelectionFrame(arg2);
    } while (temp_v0 == 0xFFFFFF);
    gracefulMenuShutdown();
    if (temp_v0 != 0xFFFFFE) {
        temp = temp_v0;
        arg0->vehicleId = temp;
        return 1;
    }
    return 0;
}

u8 getLevelIntroCrawlId(u8 levelId) {
    switch (levelId) {
        case LEVEL_MOSEISLEY:
            return 0;
            break;
        case LEVEL_JADEMOON:
            return 1;
            break;
        case LEVEL_TALORAAN:
            return 2;
            break;
        case LEVEL_CALAMARI:
            return 3;
            break;
        default:
            return 0xFF;
            break;
    }
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/12CA40", fake_func_800C6968);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/12CA40", junk_800A76D4);
