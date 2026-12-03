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

INCLUDE_ASM("asm/nonmatchings/main/3EBA0", mainGameLoop);

#if 0
// NON_MATCHING: score 2 - code identical, only the relocation of the hoisted medals address differs: ours is gMissionState+0xC, the target .s names it D_main_bss_80130B1C (needs a reloc_addrs override at rom 0x3EEFC/0x3EF00, see report)
void mainGameLoop(s32 *arg0) {
    u8 i;
    u8 prevMaxLevel;
    u32 lvl;
    s32 mode;
    u32 flags;
    struct game_config_0x10 *boot;
    struct GameSettings *gs;
    struct MissionState *ms;
    s32 m20;
    s32 m800;

    D_main_bss_80138920 = *arg0;
    setProfilerBarGate(0);
    bindControllerStatusBuffer(1, D_main_bss_80130B88);
    initAllPlayerSlots();
    setRngSeed(1);
    loadOverlay(1);
    runIdleFramesAndLoadSaveData();
    D_main_bss_8013805C = D_main_bss_80137D00 = gGameSettings.unlockAndSettingsFlags[1] % 2;
    for (;;) {
        ms = &gMissionState;
        gs = &gGameSettings;
        boot = &gBootConfig.unk10;
        m20 = ~0x20;
        gs->unlockAndSettingsFlags[1] &= m20;
        gs->unlockAndSettingsFlags[1] &= ~0x200;
        gs->unlockAndSettingsFlags[1] &= ~0x400;
        gs->cheatCodeFlags[0] &= m20;
        loadOverlay(1);
        if (ms->unk20 != 0) {
            menuOverlayInit(gs, 9, 0);
            if ((u8)isViModeTypePal() != 0 && (u8)isUnlockBitSet(5) == 0) {
                loadOverlay(1);
                menuOverlayInit(gs, 2, 0xB);
                setUnlockBitAndPersist(5);
            }
        }
        if (ms->unk21 == 0 && ms->unk4 != 5 && ms->unk4 != 3) {
            loadOverlay(2);
            cinematicLoopBody(0x13, 2, 0);
        }
    menuLoop:
        lvl = (ms->unk22 != 0) * 4;
        loadOverlay(1);
        mode = 1;
        if (ms->unk21 != mode) {
            mode = 2;
        }
        menuOverlayInit(gs, mode, lvl);
        flags = gs->unlockAndSettingsFlags[1];
        D_main_bss_8013805C = D_main_bss_80137D00 = flags & 1;
        if (flags & 0x400) {
            gs->unlockAndSettingsFlags[1] = flags & ~0x800;
            loadOverlay(2);
            for (i = 0; i < 0x10; i++) {
                gs->vehicleId = dDefaultCraftForLevel[i];
                cinematicLoopBody(i, 0, 0);
                if (gs->unlockAndSettingsFlags[1] & 0x800) {
                    break;
                }
                gs->vehicleId = dDefaultCraftForLevel[i];
                cinematicLoopBody(i, 1, 0);
                if (gs->unlockAndSettingsFlags[1] & 0x800) {
                    break;
                }
            }
            gGameSettings.currentLevel = 0;
            ms->unk21 = 0;
            gs->unlockAndSettingsFlags[1] &= ~0x800;
            gs->unlockAndSettingsFlags[1] &= ~0x400;
            goto menuLoop;
        }
        goto checkCheat;
    case0Continue:
        loadOverlay(1);
        menuOverlayInit(&gGameSettings, 3, 2);
        continue;
    idleCycle:
        m800 = ~0x800;
        gs->unlockAndSettingsFlags[1] = flags & m800 & m20;
        ms->unk21 = 0;
        cycleIdleDemoId();
        goto menuLoop;
    checkCheat:
        if (gs->cheatCodeFlags[0] & 0x2000000) {
            gs->cheatCodeFlags[0] &= ~0x2000000;
            loadOverlay(0);
            gs->vehicleId = 0;
            gGameSettings.currentLevel = 0x14;
            gs->unk02 = 0;
            {
                s32 one = 1;
                gMissionState.numLives[0] = one;
            }
            applyLevelScreenAndCameraSettings();
            runVideoFrameTick(boot, (void *)((u8 *)boot + 0x1C), (void *)((u8 *)boot + 0xC));
            D_main_bss_80137CFC = findManifestEntryByName("data");
            func_mission_overlay_800FA250();
            func_mission_overlay_800FA6A4();
            endMissionCleanup();
            freeManifestSegmentAssets(D_main_bss_80137CFC);
            ms->unk21 = 0;
            gGameSettings.currentLevel = 0;
            goto menuLoop;
        }
        D_main_bss_80137CE0 = 1;
        for (;;) {
            if (!(gs->unlockAndSettingsFlags[1] & 0x100)) {
                loadOverlay(2);
                cinematicLoopBody(gGameSettings.currentLevel, 0, 0);
                flags = gs->unlockAndSettingsFlags[1];
                if ((flags & 0x820) == 0x820) {
                    goto idleCycle;
                }
            }
            loadOverlay(0);
            func_mission_overlay_800BF358();
            applyLevelScreenAndCameraSettings();
            runVideoFrameTick(boot, (void *)((u8 *)boot + 0x1C), (void *)((u8 *)boot + 0xC));
            D_main_bss_80137CFC = findManifestEntryByName("data");
            func_mission_overlay_800FA250();
            func_mission_overlay_800FA6A4();
            endMissionCleanup();
            freeManifestSegmentAssets(D_main_bss_80137CFC);
            if (ms->unk4 != 4 && ms->unk4 != 5 && ms->unk4 != 1) {
                syncMissionUnlockBitsToSettings();
            }
            switch (ms->unk4) {
            case 1:
                loadOverlay(2);
                cinematicLoopBody(gGameSettings.currentLevel, 1, 0);
                prevMaxLevel = ms->maxUnlockedLevel;
                initializeNumLives();
                {
                    s32 n = gGameSettings.currentLevel + 1;
                    s32 lv = ms->maxUnlockedLevel;
                    if (lv < n) {
                        lv = n;
                    }
                    ms->maxUnlockedLevel = lv;
                }
                loadOverlay(1);
                menuOverlayInit(gs, 3, 0);
                if (gGameSettings.currentLevel < 0x10) {
                    if ((gGameSettings.currentLevel == 0xF && prevMaxLevel < 0x10) || ms->anyExtraLevelsUnlocked != 0) {
                        loadOverlay(2);
                        {
                            // Integer address arithmetic, needed to match: medals = gMissionState.medalPerLevel.
                            // Two consecutive sets keep loop.c from folding the address into a0 (it does
                            // that to a single-set, single-use pseudo), so it is hoisted after the jump table.
                            u8 *medals = (u8 *)&gMissionState;
                            medals += 0xC;
                            dispatchCinematicFromMainLoop(medals, 0);
                        }
                        loadOverlay(1);
                        menuOverlayInit(&gGameSettings, 8, 0);
                        ms->unk22 = 1;
                        ms->unk21 = 0;
                        ms->unk4 = 3;
                    } else {
                        gGameSettings.currentLevel = gGameSettings.currentLevel + 1;
                    }
                }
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
                ms->unk21 = 0;
                ms->unk4 = 3;
                loadOverlay(1);
                menuOverlayInit(&gGameSettings, 3, 3);
                ms->unk22 = 1;
                goto nextOuter;
            case 4:
            case 5:
                func_mission_overlay_800BF3A4();
                ms->unk21 = 0;
                cycleIdleDemoId();
                goto nextOuter;
            }
        }
    nextOuter:;
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/3EBA0", fake_func_8003E55C);
