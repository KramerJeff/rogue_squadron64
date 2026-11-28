#include "common.h"
#include "common_types.h"
#include "main/08120.h"

#include "mission_stats.h"

#include "main/bss_80130B10.h"
#include "main/84830.h"
#include "mission_overlay/0BF800.h"
#include "mission_overlay/0EDD50.h"
#include "mission_overlay/0FAE50.h"

// BSS stuff, for when its matchable
// f32 D_mission_overlay_8010C9EC;
// s32 D_mission_overlay_8010CA20;

#include "game_config.h"
#include "game_settings.h"
#include "levels.h"
#include "player.h"

struct D_main_bss_80138268_view {
    u16 unk0;
    u16 unk2;
    u8 pad4[0x70];
    void *unk74;
    u8 pad78[0x5D0 - 0x78];
};
struct CamListNode {
    struct CamListNode *next;
    void *prev;
};
struct D_main_bss_80138D18_view {
    u8 unk0;
    u8 pad1[3];
    u8 *unk4;
    struct CamListNode *unk8;
    s32 unkC;
    s32 unk10;
    s32 unk14;
    u8 pad18[0x64 - 0x18];
    s32 unk64;
    s32 unk68;
    s32 unk6C;
    s32 unk70;
    s32 unk74;
    void *unk78;
    u8 unk7C[0x9C - 0x7C];
    struct CamListNode unk9C;
    s32 unkA4;
    s32 unkA8;
    void *unkAC;
    s32 unkB0;
    u8 padB4[4];
    f32 unkB8[0x30 / 4];
    s32 unkE8;
    s32 unkEC;
    s32 unkF0;
    s32 unkF4;
    s32 unkF8;
    s32 unkFC;
    s32 unk100;
    s32 unk104;
    s32 unk108;
    u8 pad10C[0x144 - 0x10C];
};

extern u8 D_main_bss_80130B62;
extern u16 D_main_bss_80130BA2;
extern f32 D_main_bss_80130BA4;
extern s32 D_main_bss_80137CE4;
extern u8 D_main_bss_80137CF4;
extern u8 D_main_bss_80138838;
extern u8 D_main_bss_80138839;
extern u8 D_main_bss_80138890;
extern s32 D_main_bss_8013889C;
extern u8 D_main_bss_80138924;
extern u8 D_main_bss_80138925;
extern u8 D_main_bss_80138927;
extern s32 D_main_bss_80138D10;
extern u8 D_main_bss_8013800C[][0x2A0];
extern struct D_main_bss_80138268_view D_main_bss_80138268[];
extern struct D_main_bss_80138D18_view D_main_bss_80138D18[];
extern f32 D_mission_overlay_8010C9E4;
extern s32 D_mission_overlay_8010C9E8;
extern s32 gObjectiveCounts[0x80];
extern u8 gObjectiveBooleans[0x80];
extern f32 gObjectiveTimers[8];
void setRngSeed(u32);
void initNpcSlotList(void);
void allocNpcContextArrays(void);
void allocAllInitialNpcSlots(void);
void initNpcBookkeepingTables(void);
s32 setMissionLevelInitByte(s8);
void allocAnimationPhasePool(s32);
void resetTextureAnimSlots(void);
void loadSndFiles(void);
void reset_model_animations(void);
void resetObjectContextPool(void);
s32 initializeObjectiveHandles(void);
void allocAndInitParticlePool(void);
void clearTrackedNpcSlots(void);
s32 selectRenderPresetByIndex(u8);
s32 selectSecondaryPresetByIndex(u8);
void loadGameOrFrontTxtFile(u8 *);
void initVoiceSubtitleSystem(void);
void initPlayerMissionStateFromSettings(void);
void gatherActiveUnlockFlags(void);
void initPlayerStructs(void);
void initAllPlayersHudTracking(void);
void resetSceneNodeShakeStateArray(void);
void initPlayerVehicleStateTables(void);
void initTransformNodeFromVectors(void *, void *, void *);
void loadWeaponsHobObjects(void);
s32 getLevelExpansionMemoryBudget(void);
void loadLevelAssets(s32);
void spawnHudNpc(void);
u8 initSpeechSubsystem(u8, u8);
void initAudioListenerFromCamera(void);
void initializeObjectiveTracking(void);
void initWaterSprayEffectAndSfx(void);
void loadLevelTextureCache(s32);
void cutsceneActorNpcHandler(void);
void setSubtitleOverlayScreenPos(s16, s16);
void broadcastSceneShutdownAndCleanup(void);
void *getLevelDatItemByName(s32);
u16 spawnNpcOfType(void (*)(void), void *, u32, u8);
void choosePlayerCraftAssets(enum PlayerCraft *);

extern u8 D_8009EC44[]; // ignored symbol, used by the 800FA250 draft

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0FAE50", func_mission_overlay_800FA250);

#if 0
// NON_MATCHING: score 2 - .text identical; target loads ignored symbol D_8009EC44 as raw lui 0x800A/addiu -0x13BC (no reloc), C needs extern u8 D_8009EC44[] which is not linked
void func_mission_overlay_800FA250(void) {
    u8 unused[0x50];
    enum PlayerCraft crafts[2];
    s32 i;

    if (gGameSettings.unlockAndSettingsFlags[1] & 0x60) {
        setRngSeed(1);
    }
    initNpcSlotList();
    allocNpcContextArrays();
    allocAllInitialNpcSlots();
    initNpcBookkeepingTables();
    setMissionLevelInitByte(1);
    allocAnimationPhasePool(0x10);
    resetTextureAnimSlots();
    loadSndFiles();
    reset_model_animations();
    resetObjectContextPool();
    initializeObjectiveHandles();
    allocAndInitParticlePool();
    clearTrackedNpcSlots();
    selectRenderPresetByIndex(1);
    if ((s16)gBootConfig.unk10.unk6 > 0x10) {
        selectRenderPresetByIndex(0);
        selectSecondaryPresetByIndex(0);
    }
    loadGameOrFrontTxtFile("game_TXT");
    initVoiceSubtitleSystem();
    setSubtitleOverlayScreenPos(gGameSettings.vehicleId == 4 ? 0 : 0x24, -10);
    D_mission_overlay_8010CA20 = 0;
    D_mission_overlay_8010CA1C = 0;
    D_mission_overlay_8010C9E0 = 0;
    D_mission_overlay_8010C9E8 = 0;
    D_main_bss_80137CE4 = gGameSettings.unk02;
    gCurrentLevel = gGameSettings.currentLevel;
    initPlayerMissionStateFromSettings();
    gatherActiveUnlockFlags();
    if (gCurrentLevel == 10) {
        D_mission_overlay_8010CA1C |= 0x200;
    }
    if (gCurrentLevel == 20) {
        D_mission_overlay_8010CA1C |= 0x800;
    }
    if (gGameSettings.unlockAndSettingsFlags[0] & 8) {
        D_mission_overlay_8010CA1C &= ~0x80;
    } else {
        D_mission_overlay_8010CA1C |= 0x80;
    }
    D_main_bss_80137CF4 = 0;
    D_main_bss_80138890 = 0;
    D_main_bss_80138925 = 0;
    D_main_bss_80138838 = 0;
    D_main_bss_80138839 = 0;
    D_main_bss_80138927 = 0;
    D_main_bss_80138924 = 0;
    D_main_bss_80138D10 = 0;
    D_main_bss_8013889C = 0;
    rs_memset((u8 *)gObjectiveCounts, 0, 0x200);
    rs_memset(gObjectiveBooleans, 0, 0x80);
    initPlayerStructs();
    initAllPlayersHudTracking();
    for (i = 0; i < 1; i++) {
        D_mission_overlay_8010BFA8[i] |= D_mission_overlay_8010BE18[i].asStruct.pause;
        D_mission_overlay_8010BFA8[i] |= D_mission_overlay_8010BE18[i].asStruct.drop_camera;
        D_mission_overlay_8010BFA8[i] |= D_mission_overlay_8010BE18[i].asStruct.switch_view;
        D_mission_overlay_8010BFA8[i] |= D_mission_overlay_8010BE18[i].asStruct.fire_mode;
        if (gGameSettings.vehicleId != 1) {
            D_mission_overlay_8010BFA8[i] |= D_mission_overlay_8010BE18[i].asStruct.special;
        }
    }
    resetSceneNodeShakeStateArray();
    initPlayerVehicleStateTables();
    for (i = 0; i < 1; i++) {
        struct D_main_bss_80138D18_view *c = &D_main_bss_80138D18[i];
        if (c->unk0 != 0) {
            D_main_bss_80138268[i].unk0 &= ~1;
            D_main_bss_80138268[i].unk74 = D_main_bss_8013800C[i];
            initTransformNodeFromVectors(&D_main_bss_80138268[i], D_8009EC44, D_8009EC44);
            D_main_bss_80138268[i].unk2 = 2;
        }
    }
    loadWeaponsHobObjects();
    loadLevelAssets(getLevelExpansionMemoryBudget());
    D_main_bss_80130BA2 = spawnNpcOfType(cutsceneActorNpcHandler, NULL, 4, 100);
    for (i = 0; i < 1; i++) {
        crafts[i] = gGameSettings.vehicleId;
    }
    choosePlayerCraftAssets(crafts);
    spawnHudNpc();
    initSpeechSubsystem(0, D_main_bss_80130B62);
    initAudioListenerFromCamera();
    initLevelMusicBank();
    preloadSceneSongsWrapper();
    playSimpleAudioCmd(0x7A, 1000, 0xFE);
    D_main_bss_80130BA4 = 0.0f;
    D_mission_overlay_8010C9E4 = 0.0f;
    for (i = 0; i < 8; i++) {
        gObjectiveTimers[i] = 0.0f;
    }
    missionStats.completion_time = 0;
    missionStats.shots_fired = 0;
    missionStats.shots_landed = 0;
    missionStats.enemies_destroyed = 0;
    missionStats.friendlies_saved = 0;
    missionStats.bonus_collected = 0;
    broadcastSceneShutdownAndCleanup();
    getLevelDatItemByName((s32) "player_StartPosition");
    initializeObjectiveTracking();
    initWaterSprayEffectAndSfx();
    if (gCurrentLevel != 10) {
        loadLevelTextureCache(0x1000);
    }
}
#endif

struct TimeSnapshot {
    u8 pad0[0x1C];
    f32 frameStep;
    f32 elapsed;
    u8 pad24[4];
};
struct CamDispatchArgs {
    void *ptrs[6];
    f32 frame[12];
    void *meshPair;
};
struct MissionTickEntry {
    u8 id;
    s32 (*fn)(u8, f32);
};

extern s32 D_main_bss_80130B50;
extern u8 D_main_bss_80136E18[3];
extern s32 D_main_bss_80138260;
extern u16 D_main_bss_80139560[];
extern struct MissionTickEntry D_mission_overlay_8010B350[];
void bufferArbiterProducerScanWait(void);
void checkComplexObjectives(f32);
void checkObjectiveHandles(f32);
void clearSceneNodeMotionFields(void);
s32 clearStructPair2C30(void *);
s32 drawFrameProfilerBars(void);
void extractOrthonormalFrameFromStruct(void *, void *);
f32 floatModulo(f32, f32);
s32 frameStartReset(void);
void linkHudNodeAndComputeScreenPos(void *);
void loadGridCellTilesByDistance(f32);
s32 pollControllerInputs(void);
void refreshAllSceneNodeInverseTransforms(f32);
void refreshEffectObjectCamerasAndState(void);
void setActiveRenderListPtr(void *);
void setFrameLevelStateBytes(u8, u8, u8);
void setRenderStateFlagByteOne(u8);
void setVec3At0x24(void *, f32, f32, f32);
void setupCameraMatrices(void *);
s32 submitGfxFrame(void);
void tickSpeechSubsystem(f32);
void tickTextureAnimSlots(f32);
void tickVoiceSubtitleDisplay(f32);
void tickWrappingTimerAccumulatorList(f32);
s32 timeSnapshotFiller(struct TimeSnapshot *);
void updateAudioListenerVelocity(f32);
void updateGridLayerScroll(f32);
void updateMultiNodeAudioListeners(void);
s32 waitForPrevFrameDone(void);
f32 getDemoRecordedTimestep(f32);
void tickPlayerHudIndicators(f32);
void func_mission_overlay_800BF408(s32);
void startLevelBackgroundMusic(f32);
typedef void (*DtFunc)(f32);
void func_mission_overlay_800FBBA0(void);
void func_mission_overlay_800FBBA8(f32);
void func_mission_overlay_800FBC4C(f32);
void requestSpeechResponseMode2(void);
void requestSpeechResponseMode1(void);
void flashMissionAlertObjectsAndPrint(void);

void func_mission_overlay_800FA6A4(void) {
    struct TimeSnapshot snap;
    struct CamDispatchArgs args;
    f32 dtArg;
    f32 dt;
    f32 rem;
    struct MissionTickEntry *e;
    struct CamListNode *node;
    s32 j;
    f32 zero;
    struct D_main_bss_80138D18_view *cam;
    s32 i;

    D_mission_overlay_8010C9E8 = 3;
    if (gGameSettings.unlockAndSettingsFlags[1] & 0x20) {
        func_mission_overlay_800BF408(gGameSettings.demoId);
    }
    if (!(D_mission_overlay_8010CA1C & 0x40)) {
        zero = 0.0f;
        do {
        timeSnapshotFiller(&snap);
        dt = snap.elapsed;
        rem = floatModulo(dt, snap.frameStep);
        if (rem > zero) {
            if (rem / snap.frameStep < 0.5f) {
                dt -= rem;
            } else {
                dt = dt + snap.frameStep - rem;
            }
        }
        if (dt <= zero) {
            dt = 1.0f / 30.0f;
        }
        if (dt > 0.1f) {
            dt = 0.1f;
        }
        if (D_main_bss_80130B50 & 0x20) {
            dt = getDemoRecordedTimestep(dt);
        }
        dtArg = dt;
        pollControllerInputs();
        tickPlayerHudIndicators(dt);
        for (j = 0; D_mission_overlay_8010B350[j].id != 0xFF; j++) {
            if ((D_mission_overlay_8010C9E0 & (1 << D_mission_overlay_8010B350[j].id)) && D_mission_overlay_8010B350[j].fn(D_mission_overlay_8010B350[j].id, dt) != 0) {
                D_mission_overlay_8010C9E0 &= ~(1 << D_mission_overlay_8010B350[j].id);
            }
        }
        switch (D_mission_overlay_8010CA20) {
            case 5:
                ((DtFunc)func_mission_overlay_800FBBA0)(dt);
                break;
            case 6:
                func_mission_overlay_800FBBA8(dt);
                break;
            case 1:
                func_mission_overlay_800FBC4C(dt);
                break;
            case 4:
                ((DtFunc)requestSpeechResponseMode2)(dt);
                break;
            case 3:
                ((DtFunc)requestSpeechResponseMode1)(dt);
                break;
            case 0:
                ((DtFunc)flashMissionAlertObjectsAndPrint)(dt);
                break;
        }
        if (!(D_mission_overlay_8010CA1C & 1)) {
            D_main_bss_80130BA4 += dt;
            D_mission_overlay_8010C9E4 += dt;
            for (i = 0; i < 8; i++) {
                gObjectiveTimers[i] += dt;
            }
            if (D_mission_overlay_8010CA20 == 0) {
                checkComplexObjectives(dt);
            }
            slotDispatcherIter(D_main_bss_80139560[3], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[4], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[1], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[10], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[5], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[0], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[6], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[8], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[7], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[9], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[31], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[27], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[28], 3, &dtArg);
            slotDispatcherIter(D_main_bss_80139560[30], 3, &dtArg);
            updateGridLayerScroll(dt);
            checkObjectiveHandles(dt);
        } else {
            updateGridLayerScroll(0.0f);
        }
        tickSpeechSubsystem(dt);
        tickVoiceSubtitleDisplay(dt);
        slotDispatcherIter(D_main_bss_80139560[11], 3, &dtArg);
        updateMultiNodeAudioListeners();
        refreshAllSceneNodeInverseTransforms(dt);
        updateAudioListenerVelocity(dt);
        startLevelBackgroundMusic(dt);
        lookupActivePlayerCraftGridCell();
        D_main_bss_80138D10++;
        waitForPrevFrameDone();
        frameStartReset();
        clearSceneNodeMotionFields();
        for (i = 0; i < 1; i++) {
            cam = &D_main_bss_80138D18[i];
            if (cam->unk0 != 0) {
                args.ptrs[0] = &cam->unk8;
                args.ptrs[1] = &cam->unk64;
                args.ptrs[2] = &cam->unk68;
                args.ptrs[3] = &cam->unk6C;
                args.ptrs[4] = &cam->unk70;
                args.ptrs[5] = &cam->unk74;
                cam->unk74 = 0;
                cam->unk78 = cam->unk7C;
                extractOrthonormalFrameFromStruct(args.frame, cam->unk4 + 0x28);
                cam->unkA8 = 0;
                cam->unkA4 = 0;
                cam->unk9C.prev = NULL;
                cam->unk9C.next = NULL;
                cam->unkB0 = 0;
                cam->unkAC = &cam->unkE8;
                setVec3At0x24(cam->unkB8, args.frame[0], args.frame[1], args.frame[2]);
                cam->unkF0 = 0;
                cam->unkEC = 0;
                cam->unkE8 = 0;
                cam->unkF4 = 0x49000000;
                cam->unkF8 = 0;
                cam->unk100 = 0;
                cam->unkFC = 0;
                cam->unk108 = 0;
                clearStructPair2C30(&cam->unkE8);
                args.meshPair = &cam->unkE8;
                slotDispatcherIter(D_main_bss_80139560[3], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[4], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[1], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[5], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[0], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[6], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[8], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[7], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[9], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[10], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[26], 4, &args);
                slotDispatcherIter(D_main_bss_80139560[11], 4, &args);
                if (D_main_bss_80138260 == 1 && D_main_bss_80130BA2 != 0xFFFF) {
                    slotDispatcherIter(D_main_bss_80130BA2, 4, &args);
                }
                linkHudNodeAndComputeScreenPos(&cam->unk8);
                node = cam->unk8;
                cam->unk9C.next = node;
                if (node != NULL) {
                    node->prev = &cam->unk9C;
                }
                cam->unk9C.prev = NULL;
                cam->unk8 = &cam->unk9C;
            }
        }
        if (!(D_mission_overlay_8010CA1C & 1)) {
            tickWrappingTimerAccumulatorList(dt);
            tickTextureAnimSlots(dt);
        }
        loadGridCellTilesByDistance(dt);
        if (D_mission_overlay_8010C9E8 > 0) {
            setFrameLevelStateBytes(0, 0, 0);
            for (i = 0; i < 1; i++) {
                cam = &D_main_bss_80138D18[i];
                if (cam->unk0 != 0) {
                    cam->unk64 = 0;
                    cam->unk68 = 0;
                    cam->unk6C = 0;
                    cam->unk70 = 0;
                    cam->unk74 = 0;
                    cam->unk78 = cam->unk7C;
                    setActiveRenderListPtr(NULL);
                    setRenderStateFlagByteOne(1);
                    cam->unk8 = NULL;
                    cam->unk14 = 0;
                    cam->unk10 = 0;
                    setupCameraMatrices(&cam->unk8);
                }
            }
            D_mission_overlay_8010C9E8--;
        } else {
            setFrameLevelStateBytes(D_main_bss_80136E18[0], D_main_bss_80136E18[1], D_main_bss_80136E18[2]);
            refreshEffectObjectCamerasAndState();
        }
        D_main_bss_8013889C++;
        drawFrameProfilerBars();
        submitGfxFrame();
        } while (!(D_mission_overlay_8010CA1C & 0x40));
    }
    bufferArbiterProducerScanWait();
}

#include "player.h"

extern s32 D_main_bss_80130B4C;
extern u8 D_main_bss_80137CF4;
extern u8 D_main_bss_80138838;
extern char D_main_bss_80138840[];
extern u8 D_main_bss_80138925;
int sprintf(char *, const char *, ...);

void flashMissionAlertObjectsAndPrint(void) {
    s32 i;

    for (i = 0; i < 1; i++) {
        if (gPlayers[i].unk000 != 0 &&
            (D_main_bss_80130B88[i].button & D_mission_overlay_8010BE18[i].asStruct.pause) &&
            D_main_bss_80137CF4 == 0 && D_main_bss_80138838 == 0) {
            D_mission_overlay_8010C9E0 |= 0x10;
            D_main_bss_80138925 = 1;
            gPlayers[i].inner.unk294 = 0;
            gPlayers[i].inner.unk298 = 0x1D;
            D_mission_overlay_8010BFA8[i] |= D_mission_overlay_8010BE18[i].asStruct.fire_blasters;
        }
    }
    if (D_main_bss_80130B4C & 0x04000000) {
        sprintf(D_main_bss_80138840, "\nX %.3f Y %.3f Z %.3f\n", gPlayers[0].inner.unk250[9],
                gPlayers[0].inner.unk250[10], gPlayers[0].inner.unk250[11]);
    }
}

#include "game_settings.h"
#include "levels.h"
#include "mission_state.h"

extern u8 D_mission_overlay_8010C9F1;
extern u8 D_main_bss_80139C8F;
extern u8 D_main_bss_80130B14;
extern u8 D_mission_overlay_8010CA18;
s32 countDisplayListChunks(void);
void serviceRumblePakMotors(void);
s32 clearControllerPakPresence(u8);
void beginSpeechTimingWindow(void);
void endSpeechTimingWindow(void);
void resetSecondaryWeaponCount(void);
void stageSoundCueRequestByIdAndParam(s32, s32, s32, s32);

s32 beginMissionEndTransition(void) {
    s32 i;

    if (countDisplayListChunks() < 15000) {
        return 0;
    }
    if (D_mission_overlay_8010CA20 != 0) {
        return 1;
    }
    D_mission_overlay_8010CA20 = 5;
    D_main_bss_80137CF4 = 1;
    D_main_bss_80138925 = 1;
    D_mission_overlay_8010CA1C |= 1;
    D_mission_overlay_8010C9F1 = ((D_mission_overlay_8010CA1C >> 8) ^ 1) & 1;
    D_mission_overlay_8010CA1C |= 0x100;
    serviceRumblePakMotors();
    setAudioFaderRampLocked(0x32, 500, 0xFD);
    setAudioFaderRampLocked(0, 500, 0xFE);
    beginSpeechTimingWindow();
    D_main_bss_80139C8F = 0;
    for (i = 0; i < 1; i++) {
        if (gPlayers[i].unk000 != 0 &&
            (D_main_bss_80130B88[i].button & D_mission_overlay_8010BE18[i].asStruct.pause) &&
            D_main_bss_80137CF4 == 0 && D_main_bss_80138838 == 0) {
            gPlayers[i].inner.unk294 = 0;
            gPlayers[i].inner.unk298 = 0x1D;
            D_mission_overlay_8010BFA8[i] |= D_mission_overlay_8010BE18[i].asStruct.fire_blasters;
        }
    }
    return 1;
}

s32 endMissionEndTransition(void) {
    s32 i;

    if (D_mission_overlay_8010CA20 == 5) {
        D_mission_overlay_8010CA20 = 0;
        D_mission_overlay_8010CA1C &= ~1;
        if (D_mission_overlay_8010C9F1) {
            D_mission_overlay_8010CA1C &= ~0x100;
        }
        D_main_bss_80137CF4 = 0;
        D_main_bss_80138925 = 0;
        setAudioFaderRampLocked(0x7F, 500, 0xFD);
        setAudioFaderRampLocked(0x7F, 500, 0xFE);
        endSpeechTimingWindow();
        for (i = 0; i < 1; i++) {
            if (gPlayers[i].unk000 != 0 && D_main_bss_80137CF4 == 0 && D_main_bss_80138838 == 0) {
                D_mission_overlay_8010BFA8[i] &= ~D_mission_overlay_8010BE18[i].asStruct.fire_blasters;
            }
            clearControllerPakPresence(i);
        }
    }
    return 1;
}

s32 requestMissionTransitionMode(s32 arg0) {
    struct MissionState *ms;

    if (D_mission_overlay_8010CA20 != 0) {
        return 0;
    }
    if (arg0 == 3) {
        D_mission_overlay_8010CA20 = 3;
    } else if (arg0 == 2) {
        D_mission_overlay_8010CA20 = 4;
    } else {
        if (gGameSettings.unlockAndSettingsFlags[1] & 0x20) {
            D_mission_overlay_8010C9E0 |= 1;
            D_main_bss_80130B14 = 4;
            return 1;
        }
        resetSecondaryWeaponCount();
        if (gCurrentLevel == 16) {
            D_mission_overlay_8010C9E0 |= 4;
            return 1;
        }
        if (gGameSettings.cheatCodeFlags[0] & 0x400000) {
            gMissionState.numLives[D_mission_overlay_8010CA18]++;
        }
        ms = &gMissionState;
        if (--((s8 *)ms->numLives)[D_mission_overlay_8010CA18] == 0) {
            ms->unk4 = 3;
            D_mission_overlay_8010C9E0 |= 1;
        } else {
            stageSoundCueRequestByIdAndParam(0x1D, 0x37, 0, 1);
            D_mission_overlay_8010CA20 = 1;
        }
    }
    D_mission_overlay_8010C9F0 = 0;
    D_mission_overlay_8010C9EC = 0.0f;
    return 1;
}

struct Vec3Copy {
    f32 v[3];
};
struct D_main_bss_80138D20_view {
    u8 pad0[0x14];
    s32 unk14;
    u8 pad18[0x8];
    f32 unk20;
};

extern s32 D_main_8009EBC0;
extern s32 D_main_8009EC10;
extern struct Vec3Copy D_main_bss_801375F8;
extern struct D_main_bss_80138D20_view D_main_bss_80138D20;
extern s32 D_mission_overlay_8010BFDC;
extern s32 D_mission_overlay_8010C9E8;
extern u32 D_main_bss_80137F3C;
extern struct inner_player_struct D_main_bss_80137DBC;
extern u8 D_main_bss_80130B41;
void *getLevelDatItemByName(s32);
void lookupActivePlayerCraftGridCell(void);
void initEffectObjectFromLevelData(s32, s32);
void deactivateEffectObject(s32);
void setGridLayerScrollX(f32);
u16 getBootConfigField12(void);
u16 getBootConfigField14(void);
s32 setScreenColorOverlay(s32, s32, s32, s32, u16, u8, u8, u8);
s32 disableScreenColorOverlay(void);
void setSubtitleOverlayScreenPos(s16, s16);
void buildGridCellAdjacencyTable(void);
void releaseFlaggedMeshInstanceMeshes(void *);
void despawnCraftAnimationSlotNpcs(u8);
void resetTransientPlayerStateFlags(void);
void loadPlayerStartPosition(struct inner_player_struct *, f32 *);

s32 setupMissionTransitionScreenOverlay(void) {
    struct D_main_bss_80138D20_view *view;
    s32 half;
    s32 h;

    if (D_mission_overlay_8010CA20 != 7 && D_mission_overlay_8010CA20 != 0) {
        return 0;
    }
    if (D_main_8009EC10 != D_main_8009EBC0) {
        D_main_bss_801375F8 = *(struct Vec3Copy *)((u8 *)getLevelDatItemByName(D_main_8009EC10) + 0x10);
        D_mission_overlay_8010CA1C |= 8;
        lookupActivePlayerCraftGridCell();
    }
    initEffectObjectFromLevelData(0, D_main_8009EC10);
    view = &D_main_bss_80138D20;
    setGridLayerScrollX(1.3176471f);
    view->unk20 = 49.330357f;
    view->unk14 = (getBootConfigField14() * 170) / 224;
    half = (getBootConfigField14() - view->unk14) / 2;
    h = getBootConfigField12();
    setScreenColorOverlay(0, 0, (u16)half, h, getBootConfigField14() - (half + 1), 0, 0, 0);
    setSubtitleOverlayScreenPos(0, -4);
    D_mission_overlay_8010BFDC = 0;
    D_mission_overlay_8010CA20 = 7;
    D_mission_overlay_8010C9F0 = 0;
    D_mission_overlay_8010C9EC = 0.0f;
    D_mission_overlay_8010CA1C |= 0x104;
    D_mission_overlay_8010C9E8 = 3;
    buildGridCellAdjacencyTable();
    releaseFlaggedMeshInstanceMeshes(0);
    despawnCraftAnimationSlotNpcs(0);
    return 1;
}

s32 tickMissionTransitionAndTeardown(void) {
    struct D_main_bss_80138D20_view *view;
    struct MissionState *ms;
    s32 mode;

    if (D_main_bss_80137F3C & 0x380000) {
        ms = &gMissionState;
        if (--((s8 *)ms->numLives)[D_mission_overlay_8010CA18] == 0) {
            ms->unk4 = 3;
            D_mission_overlay_8010C9E0 |= 1;
            return 1;
        }
    }
    if (D_mission_overlay_8010C9E0 & 0xC) {
        mode = 3;
        if (D_mission_overlay_8010C9E0 & 4) {
            mode = 4;
        }
        D_mission_overlay_8010CA20 = mode;
        D_mission_overlay_8010C9E0 &= ~4;
        D_mission_overlay_8010C9E0 &= ~8;
        D_mission_overlay_8010C9F0 = 0;
        D_mission_overlay_8010C9EC = 0.0f;
        return 1;
    }
    D_mission_overlay_8010CA1C &= ~8;
    resetTransientPlayerStateFlags();
    despawnCraftAnimationSlotNpcs(0);
    loadPlayerStartPosition(&D_main_bss_80137DBC, &D_main_bss_80137DBC.posX);
    deactivateEffectObject(0);
    view = &D_main_bss_80138D20;
    setGridLayerScrollX(1.0f);
    view->unk14 = getBootConfigField14();
    view->unk20 = 65.0f;
    disableScreenColorOverlay();
    setSubtitleOverlayScreenPos(D_main_bss_80130B41 == 4 ? 0 : 0x24, -10);
    D_mission_overlay_8010CA20 = 0;
    D_mission_overlay_8010C9F0 = 0;
    D_mission_overlay_8010C9EC = 0.0f;
    D_mission_overlay_8010C9E8 = 3;
    D_mission_overlay_8010CA1C &= ~4;
    D_mission_overlay_8010CA1C &= ~0x100;
    buildGridCellAdjacencyTable();
    releaseFlaggedMeshInstanceMeshes(0);
    if (D_main_bss_80137DBC.unk178[2] & 0x780000) {
        resetSecondaryWeaponCount();
        D_mission_overlay_8010CA20 = 1;
        D_mission_overlay_8010C9F0 = 1;
        D_mission_overlay_8010C9EC = 0.0f;
        D_mission_overlay_8010C9E0 &= ~2;
    }
    return 1;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FAE50", D_mission_overlay_800A8FE4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FAE50", D_mission_overlay_800A8FEC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FAE50", D_mission_overlay_800A8FF0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FAE50", D_mission_overlay_800A8FFC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FAE50", D_mission_overlay_800A9004);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FAE50", D_mission_overlay_800A9010);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FAE50", D_mission_overlay_800A9018);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FAE50", D_mission_overlay_800A9020);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FAE50", D_mission_overlay_800A9028);

struct D_main_bss_80136DC0_view {
    u8 pad0[0x20];
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
};
typedef void (*CraftNpcUpdate)(void);

extern struct D_main_bss_80136DC0_view D_main_bss_80136DC0;
extern f32 D_main_bss_80137CE8[3];
extern char *D_mission_overlay_8010A0FC[];
extern char *playerCraftHobObjectNames[];
extern CraftNpcUpdate playerCraftUpdateFunctions[];
void hangarVehicleDisplayNpcHandler(void);
void playerAtStUpdate(void);
u16 spawnNpcOfType(CraftNpcUpdate, void *, u32, u8);
void load_hmt_and_hob(char *, u32, u32, u32);
u8 isHobObjectLoaded(char *);
char *strcpy(char *, const char *);

void choosePlayerCraftAssets(enum PlayerCraft *crafts) {
    char path[80];
    f32 pos[8];
    s32 i;

    D_main_bss_80137CE8[1] = 0.0f;
    D_main_bss_80137CE8[0] = D_main_bss_80136DC0.unk20 + (D_main_bss_80136DC0.unk24 - D_main_bss_80136DC0.unk20) * 0.5f;
    D_main_bss_80137CE8[2] = D_main_bss_80136DC0.unk2C + (D_main_bss_80136DC0.unk30 - D_main_bss_80136DC0.unk2C) * 0.5f;
    if (gCurrentLevel == 0x14) {
        gPlayers[0].inner.vehicleId = CRAFT_XWING;
        sprintf(path, "imp_stuff/atst_hi");
        load_hmt_and_hob(path, 0, 0, 0);
        pos[0] = 0.0f;
        spawnNpcOfType(playerAtStUpdate, pos, 2, 100);
        sprintf(path, "pl_crafts/%s", D_mission_overlay_8010A0FC[0]);
        load_hmt_and_hob(path, 0, 0, 0);
        gPlayers[0].inner.unk28A = spawnNpcOfType(hangarVehicleDisplayNpcHandler, pos, 4, 100);
        return;
    }
    for (i = 0; i < 1; i++) {
        struct player_struct *p = &gPlayers[i];
        if (p->unk000 != 0) {
            p->inner.vehicleId = crafts[i];
            if (!isHobObjectLoaded(playerCraftHobObjectNames[p->inner.vehicleId])) {
                sprintf(path, "%s/%s", p->inner.vehicleId != CRAFT_TIEINTER ? "pl_crafts" : "imp_stuff",
                        playerCraftHobObjectNames[p->inner.vehicleId]);
                if (p->inner.vehicleId == CRAFT_VWING && (gGameSettings.cheatCodeFlags[0] & 2)) {
                    strcpy(path, "pl_crafts/rmobil");
                }
                load_hmt_and_hob(path, p->inner.vehicleId == CRAFT_KOELSCH ? gGameSettings.nabooStarfighterCheatHash : 0,
                                 p->inner.vehicleId == CRAFT_KOELSCH ? -0x7FFF : 1, 0x10000);
            }
            pos[0] = i;
            spawnNpcOfType(playerCraftUpdateFunctions[p->inner.vehicleId], pos, 4, 100);
            if (!isHobObjectLoaded(D_mission_overlay_8010A0FC[p->inner.vehicleId])) {
                sprintf(path, "pl_crafts/%s", D_mission_overlay_8010A0FC[p->inner.vehicleId]);
                load_hmt_and_hob(path, 0, 1, 0x10000);
            }
            p->inner.unk28A = spawnNpcOfType(hangarVehicleDisplayNpcHandler, pos, 4, 100);
        }
    }
}

void endMissionCleanup(void) {
    missionStats.completion_time = D_main_bss_80130BA4;
    stopAllMusicWithFade(0.8f);
    resetSpeechSubsystem();
    finalizeCurrentSpeechBuffer();
    freeSubtitleOverlay();
    freeEffectAssetBuffers();
    missionCleanupNoopHook();
    freeTxtFile();
    destroyNpcContextArrays();
    freeNpcBurstSpawnerTables();
    teardownAudioListenerNode();
    waitForAnyAudioSlot();
    freeAnimationPhasePool();
    freeAllHobFiles();
    freeNpcSlotArray();
    freeLevelDatBuffers();
    teardownAnimatedMapGridLayer();
    stopMusicAndResetAudio();
    reset_and_free_model_animations();
    calculateFriendliesSaved();
    freeAllObjectContextPoolNodes();
}

extern u8 D_main_bss_80130B14;
extern u8 D_mission_overlay_8010CA18;
s32 isSpeechBusyOrQueued(void);

void requestSpeechResponseMode2(void) {
    if (D_mission_overlay_8010C9F0 == 0 && isSpeechBusyOrQueued()) {
        D_main_bss_80130B14 = 2;
        D_mission_overlay_8010C9E0 |= 1;
        D_mission_overlay_8010C9F0 += 1;
    }
}

void requestSpeechResponseMode1(void) {
    if (D_mission_overlay_8010C9F0 == 0 && isSpeechBusyOrQueued()) {
        D_main_bss_80130B14 = 1;
        D_mission_overlay_8010C9E0 |= 1;
        D_mission_overlay_8010C9F0 += 1;
    }
}

void func_mission_overlay_800FBBA0(void) {
}

void broadcastSceneEventWithPayload(struct rgba *, f32);

void func_mission_overlay_800FBBA8(f32 arg0) {
    struct rgba color;

    rs_memset((u8 *)&color, 0, 4);
    color.a = 0xFF;
    if (D_mission_overlay_8010C9EC > 0.5f) {
        if (D_mission_overlay_8010C9EC - arg0 <= 0.5f) {
            broadcastSceneEventWithPayload(&color, 2.0f);
        }
    }
    D_mission_overlay_8010C9EC -= arg0;
    if (D_mission_overlay_8010C9EC < 0.0f) {
        D_mission_overlay_8010CA1C |= 0x40;
    }
}

u16 getPlayerField2(s32 arg0);
s32 slotDispatcherIter(u16, s32, void *);
void broadcastSceneShutdownAndCleanup(void);
void func_mission_overlay_800C72E8(void);
void dispatchSlotActionTwelveByGlobalId(void);
void clearSpeechActiveFlags(void);

void func_mission_overlay_800FBC4C(f32 arg0) {
    D_mission_overlay_8010C9EC += arg0;
    if (D_mission_overlay_8010C9F0 == 0 && D_mission_overlay_8010C9EC > 7.0f) {
        D_mission_overlay_8010C9F0 = 1;
    } else if (D_mission_overlay_8010C9F0 == 1) {
        slotDispatcherIter(getPlayerField2(D_mission_overlay_8010CA18), 0xC, 0);
        D_mission_overlay_8010C9EC = 0.0f;
        D_mission_overlay_8010C9F0 = 2;
    } else if (D_mission_overlay_8010C9F0 == 2) {
        if (D_mission_overlay_8010C9EC >= 1.0f) {
            broadcastSceneShutdownAndCleanup();
            func_mission_overlay_800C72E8();
            commitStagedSongAndPlay();
            dispatchSlotActionTwelveByGlobalId();
            resetSpeechSubsystem();
            clearSpeechActiveFlags();
            D_mission_overlay_8010CA20 = 0;
        }
    }
}

s32 clearMissionObjectiveFlagsAndEnterPhaseSix(void) {
    s32 var_a2;
    union ControllerSettings *var_a1;

    for (var_a2 = 0; var_a2 < 1; var_a2++) {
        D_mission_overlay_8010BFA8[var_a2] &= ~D_mission_overlay_8010BE18[var_a2].asStruct.fire_blasters;
    }
    if (D_mission_overlay_8010CA20 != 6) {
        D_mission_overlay_8010CA20 = 6;
        playSimpleAudioCmd(0U, 0x3E8U, 0xFFU);
        D_mission_overlay_8010C9EC = 1.1f;
    }
    return 1;
}

s32 advanceMissionObjectiveStageWhenModeOne(void) {
    if (D_mission_overlay_8010CA20 == 1) {
        stopAllMusicWithFade(0.75f);
        D_mission_overlay_8010C9F0 += 1;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0FAE50", fake_func_800FBE14);

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_0FAE50[] = {
    0x3C018005,
    0xC420FED0,
};
