#include "common.h"
#include "common_variables.h"

#include "main/3EBA0.h"

#include "PR/ultratypes.h"
#include "game_config.h"
#include "game_settings.h"
#include "mission_state.h"

#include "cinematic_overlay/1381D0.h"
#include "main/01720.h"
#include "main/033C0.h"
#include "main/04030.h"
#include "main/04080.h"
#include "main/24570.h"
#include "main/61FC0.h"
#include "main/6B8B0.h"
#include "main/6E500.h"
#include "main/bss_80130B10.h"
#include "main/bss_80130BD0.h"
#include "main/bss_80136FD0.h"
#include "menu_overlay/12CA40.h"
#include "mission_overlay/0BF800.h"
#include "mission_overlay/0FAE50.h"

// Interim BSS externs
extern u8 D_main_bss_80137CE0;
extern u8 D_main_bss_80130B1C[];

INCLUDE_ASM("asm/nonmatchings/main/3EBA0", mainGameLoop);

#if 0
// NON_MATCHING: score 46 - control flow, hoisting and most register choices match; relocation difference: the 12 literal 0xB40($s5) / 0xB10($fp) accesses to gGameSettings / gMissionState need reloc_addrs lines (see report); also v0/a3 choice for the -0x801 mask and li 1 temporaries, lw/sb order in the cinematic-loop exit block
void mainGameLoop(s32 *arg0) {
    u8 lvl;
    u8 i;
    u8 prevMaxLevel;
    s32 mode;
    u32 flags;
    u8 *cine;

    D_main_bss_80138920 = *arg0;
    setProfilerBarGate(0);
    bindControllerStatusBuffer(1, D_main_bss_80130B88);
    initAllPlayerSlots();
    setRngSeed(1);
    loadOverlay(1);
    runIdleFramesAndLoadSaveData();
    D_main_bss_8013805C = D_main_bss_80137D00 = gGameSettings.unlockAndSettingsFlags[1] % 2;
    for (;;) {
        gGameSettings.unlockAndSettingsFlags[1] &= ~0x20;
        gGameSettings.unlockAndSettingsFlags[1] &= ~0x200;
        gGameSettings.unlockAndSettingsFlags[1] &= ~0x400;
        gGameSettings.cheatCodeFlags[0] &= ~0x20;
        loadOverlay(1);
        if (gMissionState.unk20 != 0) {
            menuOverlayInit(&gGameSettings, 9, 0);
            if ((u8)isViModeTypePal() != 0 && (u8)isUnlockBitSet(5) == 0) {
                loadOverlay(1);
                menuOverlayInit(&gGameSettings, 2, 0xB);
                setUnlockBitAndPersist(5);
            }
        }
        if (gMissionState.unk21 == 0 && gMissionState.unk4 != 5 && gMissionState.unk4 != 3) {
            loadOverlay(2);
            cinematicLoopBody(0x13, 2, 0);
        }
    menuLoop:
        lvl = (gMissionState.unk22 != 0) << 2;
        loadOverlay(1);
        mode = 1;
        if (gMissionState.unk21 != mode) {
            mode = 2;
        }
        menuOverlayInit(&gGameSettings, mode, lvl);
        flags = gGameSettings.unlockAndSettingsFlags[1];
        D_main_bss_8013805C = D_main_bss_80137D00 = flags & 1;
        if (flags & 0x400) {
            gGameSettings.unlockAndSettingsFlags[1] = flags & ~0x800;
            loadOverlay(2);
            for (i = 0; i < 0x10; i++) {
                gGameSettings.vehicleId = dDefaultCraftForLevel[i];
                cinematicLoopBody(i, 0, 0);
                if (gGameSettings.unlockAndSettingsFlags[1] & 0x800) {
                    break;
                }
                gGameSettings.vehicleId = dDefaultCraftForLevel[i];
                cinematicLoopBody(i, 1, 0);
                if (gGameSettings.unlockAndSettingsFlags[1] & 0x800) {
                    break;
                }
            }
            gGameSettings.currentLevel = 0;
            gMissionState.unk21 = 0;
            gGameSettings.unlockAndSettingsFlags[1] &= ~0x800;
            gGameSettings.unlockAndSettingsFlags[1] &= ~0x400;
            goto menuLoop;
        case0Continue:
            loadOverlay(1);
            menuOverlayInit(&gGameSettings, 3, 2);
            continue;
        idleCycle:
            flags &= ~0x800;
            flags &= ~0x20;
            gGameSettings.unlockAndSettingsFlags[1] = flags;
            gMissionState.unk21 = 0;
            cycleIdleDemoId();
            goto menuLoop;
        }
        if (gGameSettings.cheatCodeFlags[0] & 0x2000000) {
            gGameSettings.cheatCodeFlags[0] &= ~0x2000000;
            loadOverlay(0);
            gGameSettings.vehicleId = 0;
            gGameSettings.currentLevel = 0x14;
            gGameSettings.unk02 = 0;
            gMissionState.numLives[0] = 1;
            applyLevelScreenAndCameraSettings();
            runVideoFrameTick(&gBootConfig.unk10, &gBootConfig.unk2C, &gBootConfig.unk1C);
            D_main_bss_80137CFC = findManifestEntryByName("data");
            func_mission_overlay_800FA250();
            func_mission_overlay_800FA6A4();
            endMissionCleanup();
            freeManifestSegmentAssets(D_main_bss_80137CFC);
            gMissionState.unk21 = 0;
            gGameSettings.currentLevel = 0;
            goto menuLoop;
        }
        D_main_bss_80137CE0 = 1;
        cine = D_main_bss_80130B1C;
        for (;;) {
            if (!(gGameSettings.unlockAndSettingsFlags[1] & 0x100)) {
                loadOverlay(2);
                cinematicLoopBody(gGameSettings.currentLevel, 0, 0);
                flags = gGameSettings.unlockAndSettingsFlags[1];
                if ((flags & 0x820) == 0x820) {
                    goto idleCycle;
                }
            }
            loadOverlay(0);
            func_mission_overlay_800BF358();
            applyLevelScreenAndCameraSettings();
            runVideoFrameTick(&gBootConfig.unk10, &gBootConfig.unk2C, &gBootConfig.unk1C);
            D_main_bss_80137CFC = findManifestEntryByName("data");
            func_mission_overlay_800FA250();
            func_mission_overlay_800FA6A4();
            endMissionCleanup();
            freeManifestSegmentAssets(D_main_bss_80137CFC);
            if ((u8)(gMissionState.unk4 - 4) >= 2 && gMissionState.unk4 != 1) {
                syncMissionUnlockBitsToSettings();
            }
            switch (gMissionState.unk4) {
            case 1:
                loadOverlay(2);
                cinematicLoopBody(gGameSettings.currentLevel, 1, 0);
                prevMaxLevel = gMissionState.maxUnlockedLevel;
                initializeNumLives();
                if (gMissionState.maxUnlockedLevel < gGameSettings.currentLevel + 1) {
                    gMissionState.maxUnlockedLevel = gGameSettings.currentLevel + 1;
                }
                loadOverlay(1);
                menuOverlayInit(&gGameSettings, 3, 0);
                if (gGameSettings.currentLevel >= 0x10) {
                    goto nextOuter;
                }
                if ((gGameSettings.currentLevel == 0xF && prevMaxLevel < 0x10) || gMissionState.anyExtraLevelsUnlocked != 0) {
                    loadOverlay(2);
                    dispatchCinematicFromMainLoop(cine, 0);
                    loadOverlay(1);
                    menuOverlayInit(&gGameSettings, 8, 0);
                    gMissionState.unk22 = 1;
                    gMissionState.unk21 = 0;
                    gMissionState.unk4 = 3;
                    goto nextOuter;
                }
                gGameSettings.currentLevel = gGameSettings.currentLevel + 1;
                goto nextOuter;
            case 2:
                D_main_bss_80137CE0 = 0;
                if ((s8)--gMissionState.numLives[0] > 0) {
                    loadOverlay(1);
                    menuOverlayInit(&gGameSettings, 3, 1);
                    continue;
                }
                goto case3;
            case 0:
                if ((s8)--gMissionState.numLives[0] > 0) {
                    goto case0Continue;
                }
            case 3:
            case3:
                gMissionState.unk21 = 0;
                gMissionState.unk4 = 3;
                loadOverlay(1);
                menuOverlayInit(&gGameSettings, 3, 3);
                gMissionState.unk22 = 1;
                goto nextOuter;
            case 4:
            case 5:
                func_mission_overlay_800BF3A4();
                gMissionState.unk21 = 0;
                cycleIdleDemoId();
                goto nextOuter;
            }
        }
    nextOuter:;
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/3EBA0", fake_func_8003E55C);
