#include "common.h"
#include "main/98960.h"
#include "common_types.h"

#include "PR/os.h"
#include "compiler/gcc/string.h"

#include "cheat_codes.h"
#include "dat.h"
#include "game_settings.h"
#include "levels.h"

#include "main/bss_80136FD0.h"
#include "main/bss_80139020.h"
#include "main/02420.h"
#include "main/08120.h"
#include "main/08510.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/1A410.h"
#include "main/64EA0.h"
#include "game_config.h"
// spawnCutsceneDebrisField sees these two returning a full int: its target masks the index at every use and not
// after the call. The definitions in main/3F160.c return u16, so the header declarations are renamed here and
// redeclared below. destroyAllNpcsInSlotChain compiles the same with either.
#define findActiveNpcInSlotChain findActiveNpcInSlotChain_hdr
#define revalidateNpcSlotIterator revalidateNpcSlotIterator_hdr
#include "main/3F160.h"
#undef findActiveNpcInSlotChain
#undef revalidateNpcSlotIterator
s32 findActiveNpcInSlotChain(u16, struct findActiveNpcInSlotChain_arg1 *);
s32 revalidateNpcSlotIterator(struct findActiveNpcInSlotChain_arg1 *);
#include "main/40F10.h"
#include "main/42AF0.h"
#include "main/48A50.h"
#include "main/66FB0.h"
#include "main/79E80.h"
#include "cinematic_overlay/1381D0.h"
#include "textures.h"
#include "main/04030.h"
#include "main/56F50.h"
#include "main/700B0.h"
#include "main/6C310.h"
#include "main/84830.h"
#include "main/67690.h"
#include "main/55250.h"
#include "main/66660.h"
#include "main/033C0.h"
#include "main/3EB20.h"
#include "main/463D0.h"
#include "main/47220.h"
#include "main/56630.h"
struct account_data;
#include "main/6E500.h"
#include "common_variables.h"
#include "main/7A8E0.h"
#include "main/61290.h"
#include "main/bss_80130B10.h"
#include "main/5D220.h"
#include "main/738F0.h"
#include "main/94F50.h"
#include "main/97D20.h"

struct cutsceneIdMapEntry {
    u16 unk0;
    u16 unk2;
};

/* Data Variable, uncomment when Data matching is possible
char *cutsceneTypeStrings[] = {
    "intro",
    "extro",
    "special"
};
struct cutsceneIdMapEntry gCutsceneIdMappingTable[] = {...};
UNIDENTIFIED_TYPE *D_cinematic_overlay_800B0934 = NULL;
*/

// Interim `extern` definitions for Data variable. Remove these when Data is matchable
extern char *cutsceneTypeStrings[];
extern struct cutsceneIdMapEntry gCutsceneIdMappingTable[];
extern UNIDENTIFIED_TYPE *D_cinematic_overlay_800B0934;

/* BSS Variables, uncomment when BSS matching is possible

struct D_cinematic_overlay_800B0D00_type D_cinematic_overlay_800B0D00[0x40];
UNIDENTIFIED_TYPE *D_cinematic_overlay_800B1900;
struct cuts_file_constant *D_cinematic_overlay_800B1904;
Vec3f *D_cinematic_overlay_800B1A08;
*/

// Interim `extern` definitions for BSS variables. Remove these when BSS matching is possible.
extern u8  D_cinematic_overlay_800B0B1E;
extern u16 D_cinematic_overlay_800B0B20;
extern struct D_cinematic_overlay_800B0D00_type  D_cinematic_overlay_800B0D00[0x40];
extern struct D_cinematic_overlay_800B1900_type *gCutsceneEntries;
extern struct cuts_file_constant *gCurrentCutsceneFile;
extern Vec3f *D_cinematic_overlay_800B1A08;
extern s32 D_cinematic_overlay_800B1A10[];
extern s32 D_cinematic_overlay_800B1A20[];

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", D_cinematic_overlay_800A5130);

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", strCutsceneTypeSpecial);

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", strCutsceneTypeExtro);

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", strCutsceneTypeIntro);

struct CutsceneSceneNode;
struct CinematicListNode;
struct CinematicRenderCtx;
struct CinematicViewport;
struct CinematicViewSetup;
struct CinematicVec3;

// The cutscene's per-frame context on cinematicLoopBody's stack: the scene list head first, then the
// view setup, render context and dispatch state the callees read through their own views of it.
struct CinematicLoopCtx {
    struct CutsceneSceneNode *head; /* 0x00 */
    u8 pad04[0x5C];
}; // size = 0x60

extern s32 D_main_bss_80137CE4;
extern u8 D_main_bss_80130B38;
extern u8 D_main_bss_80130BA0;
extern s32 D_main_bss_80130B50;
extern u8 D_cinematic_overlay_800B09B0;
extern s32 D_cinematic_overlay_800B09C0[4];
extern struct some_ui_list_root *D_cinematic_overlay_800B0AFC;
extern u8 D_cinematic_overlay_800B0B14;
extern u8 D_cinematic_overlay_800B0B1C;
extern u8 D_cinematic_overlay_800B0B1D;
extern u8 D_cinematic_overlay_800B0B1F;
extern u16 D_cinematic_overlay_800B0B22;
extern u16 D_cinematic_overlay_800B0B24;
extern s32 D_cinematic_overlay_800B0B28;
extern f32 D_cinematic_overlay_800B0B2C;
extern f32 D_cinematic_overlay_800B1938[4][3];

void initSceneForMission(struct CinematicViewSetup *arg0, u8 arg1, u8 arg2);
struct CinematicVec3 *cutscenePopulateSlotsFromLevelLists(u8 *arg0, struct cuts_file_constant *arg1, u8 arg2, Mat4x3 arg3, f32 arg4);
void emit3DSoundsForActiveNpcs(struct cuts_file_constant *arg0, Mat4x3 arg1);
s32 cinematicStageAdvancer(void *arg0, void *arg1, f32 arg2);
void cinematicInitializer(struct some_ui_list_root *arg0, struct CinematicViewport *arg1, f32 arg2);
u8 spawnCutsceneEffectsAndCues(struct cuts_file_constant *arg0, u32 frame, u8 arg2, f32 t, u8 arg4);
void initCinematicDispatchSlots(s32 *arg0, Mat4x3 arg1);
void cutsceneDispatchSlotsByFlag(struct CutsceneSceneNode **arg0, struct cuts_file_constant *arg1, f32 arg2, f32 arg3);
void npcIncomingMissileUpdate(struct CutsceneSceneNode **head, f32 dt);
void updatePositionalAudioSource(struct cuts_file_constant *arg0, Mat4x3 arg1, f32 dt);
void slotEffectHandlerDispatch(struct CinematicRenderCtx *arg0, u8 arg1);

void cinematicLoopBody(u16 level, u8 type, u8 controller) {
    struct CinematicLoopCtx ctx;
    f32 dtArg;
    u8 savedFlag;
    u8 savedMusic;
    u8 savedSfx;
    u8 savedSpeech;
    s8 cue;
    s32 k;
    u8 skip;
    u8 pressed;
    u8 done;
    u32 cutType;
    s32 unlockBit;
    u8 b38;
    f32 dt;
    f32 t;
    f32 speed;
    f32 r;
    s32 extroBit;
    struct CinematicVec3 *slots;

    if (!shouldShowCutsceneForLevelStage(level, type)) {
        return;
    }
    savedFlag = gGameSettings.unlockAndSettingsFlags[1] & 1;
    savedMusic = gGameSettings.musicVolume;
    savedSfx = gGameSettings.soundFxVolume;
    savedSpeech = gGameSettings.speechVolume;
    if (type == 2 || (gGameSettings.unlockAndSettingsFlags[1] & 0x20)) {
        gGameSettings.musicVolume = 0x7F;
        gGameSettings.soundFxVolume = 0x7F;
        gGameSettings.speechVolume = 0x7F;
        if (gGameSettings.unk23 != 0) {
            gGameSettings.unlockAndSettingsFlags[1] |= 1;
        }
        applyVolumeSettingsToMixer();
    }
    gGameSettings.currentLevel = gCurrentLevel = level;
    D_main_bss_80137CE4 = 0;
    D_cinematic_overlay_800B0B22 = 0;
    D_cinematic_overlay_800B0B2C = 0.0f;
    D_cinematic_overlay_800B0B1F = 0;
    D_main_bss_8013889C = 0;
    D_cinematic_overlay_800B09B0 = 3;
    D_main_bss_80130B39 = 1;
    D_main_bss_80130BA0 = type == 1;
    b38 = 0;
    if (type == 2) {
        b38 = level == 3;
    }
    D_main_bss_80130B38 = b38;
    D_cinematic_overlay_800B0B1C = 0;
    D_cinematic_overlay_800B0B24 = 0;
    D_cinematic_overlay_800B0B14 = 0;
    D_cinematic_overlay_800B0B1D = 0;
    D_main_bss_80130BA4 = 0.0f;
    initSceneForMission((struct CinematicViewSetup *)&ctx, level, type);
    setupCutsceneLevel(level, type);
    maybeLoadYwingCutscene(level, type);
    gCurrentCutsceneFile = load_cutscene(level, type);
    resetCutsceneActionSlots();
    cue = 0;
    initCutsceneSlotTable();
    speed = 1.0f;
    t = 0.0f;
    D_cinematic_overlay_800B0B28 = 0;
    for (; cue < 6; cue++) {
        if (gCurrentCutsceneFile->unk1318[cue].unk00[0] != 0) {
            break;
        }
    }
    ctx.head = NULL;
    for (k = 3; k >= 0; k--) {
        D_cinematic_overlay_800B09C0[k] = 0;
    }
    cutType = type;
    slots = cutscenePopulateSlotsFromLevelLists((u8 *)&ctx, gCurrentCutsceneFile, cue, D_cinematic_overlay_800B1938, 0.0f);
    D_cinematic_overlay_800B1A08 = (Vec3f *)slots;
    emit3DSoundsForActiveNpcs(gCurrentCutsceneFile, D_cinematic_overlay_800B1938);
    for (;;) {
        dt = cinematicComputeDt();
        pollControllerInputs();
        setNewAndPreviousButtonsPressed();
        D_cinematic_overlay_800B0B2C += dt;
        D_main_bss_80130BA4 += dt;
        if ((u8)cinematicStageAdvancer(D_cinematic_overlay_800B0AFC, &ctx, dt)) {
            break;
        }
        r = cinematicInterpRatio();
        if (r != 1.0f) {
            applySpeechVolumeScalar(r);
        }
        t += dt * speed / gCurrentCutsceneFile->unk0050;
        t = (t < 0.99995f) ? t : 0.99995f;
        D_cinematic_overlay_800B0B28 = t * gCurrentCutsceneFile->unk0054 * gCurrentCutsceneFile->unk0050;
        if (cutType != 2) {
            if (gGameSettings.unlockAndSettingsFlags[1] & 0x20) {
                skip = 1;
            } else if (cutType == 0) {
                unlockBit = level + 6;
                skip = isUnlockBitSet(unlockBit);
            } else {
                do {
                    extroBit = level + 0x16;
                    skip = isUnlockBitSet(extroBit);
                } while (0);
            }
        } else {
            skip = 0;
            if (level == 0x13 && D_cinematic_overlay_800B0B28 >= 0x5F) {
                unlockBit = 0;
                skip = isUnlockBitSet(unlockBit);
            }
        }
        if (D_main_bss_80130B38 != 0) {
            switch (D_cinematic_overlay_800B0B1E) {
                case 0:
                    if (D_cinematic_overlay_800B0B28 >= 0x222) {
                        D_cinematic_overlay_800B0B1C = 1;
                    }
                    break;
                case 1:
                    if (D_cinematic_overlay_800B0B28 >= 0x222) {
                        D_cinematic_overlay_800B0B1C = 1;
                    }
                    break;
                case 2:
                    if (D_cinematic_overlay_800B0B28 >= 0x47F) {
                        D_cinematic_overlay_800B0B1C = 1;
                    }
                    break;
            }
        }
        if (gGameSettings.unlockAndSettingsFlags[1] & 0x400) {
            skip = 1;
        }
        if (gGameSettings.unlockAndSettingsFlags[1] & 0x20) {
            skip = 1;
        }
        pressed = 0;
        if (skip) {
            pressed = (getControllerNewButtonsPressed(controller) & 0x9000) != 0;
        }
        skip = pressed;
        if ((gGameSettings.unlockAndSettingsFlags[1] & 0x420) && skip) {
            gGameSettings.unlockAndSettingsFlags[1] |= 0x800;
        }
        done = 0;
        if (skip || D_cinematic_overlay_800B0B1C) {
            done = 1;
        }
        skip = done;
        if ((D_cinematic_overlay_800B0B28 >= gCurrentCutsceneFile->unk0044 - 10 || skip) && !(u8)isCinematicActive()) {
            // needed to match: the fade time as a ternary in the argument list (a fadeTime local set by an if
            // leaves %hi(D_800B0AFC) in v0 and swaps the t0/t1 reloads; this way it is reloaded in t1 as in the target)
            cinematicInitializer(D_cinematic_overlay_800B0AFC, (struct CinematicViewport *)&ctx,
                                 D_main_bss_80130B38 != 0 ? 6.0f : 16.0f);
            playSimpleAudioCmd(0, D_main_bss_80130B38 ? 0x546 : 0x12C, 0xFD);
            playSimpleAudioCmd(0, 0x12C, 0xFE);
        }
        waitForPrevFrameDone();
        cue = spawnCutsceneEffectsAndCues(gCurrentCutsceneFile, D_cinematic_overlay_800B0B28, cue, t, 0);
        slots = cutscenePopulateSlotsFromLevelLists((u8 *)&ctx, gCurrentCutsceneFile, cue, D_cinematic_overlay_800B1938, t);
        D_cinematic_overlay_800B1A08 = (Vec3f *)slots;
        initCinematicDispatchSlots((s32 *)&ctx, D_cinematic_overlay_800B1938);
        cutsceneDispatchSlotsByFlag(&ctx.head, gCurrentCutsceneFile, t, dt);
        tickCutsceneActionSlots(t);
        npcIncomingMissileUpdate(&ctx.head, dt);
        tickCutsceneNpcSlots(gCurrentCutsceneFile, dt);
        dtArg = dt;
        slotDispatcherIter(D_main_bss_80139560[6], 3, &dtArg);
        slotDispatcherIter(D_main_bss_80139560[8], 3, &dtArg);
        slotDispatcherIter(D_main_bss_80139560[10], 3, &dtArg);
        slotDispatcherIter(D_main_bss_80139560[3], 3, &dtArg);
        slotDispatcherIter(D_main_bss_80139560[4], 3, &dtArg);
        slotDispatcherIter(D_main_bss_80139560[7], 3, &dtArg);
        slotDispatcherIter(D_main_bss_80139560[27], 3, &dtArg);
        updateGridLayerScroll(dt);
        tickWrappingTimerAccumulatorList(dt);
        loadGridCellTilesByDistance(dt);
        if (cutType == 2) {
            if (level != 3) {
                if (level == 0x13) {
                    speed = computeCutsceneScreenScale(D_cinematic_overlay_800B0B28);
                }
            } else {
                tickCutsceneCameraFromTimeline(D_cinematic_overlay_800B0B28, dt);
            }
        }
        updateActiveGridCellState(*D_cinematic_overlay_800B1A08);
        cinematicSlotBatchDispatch((struct CinematicListNode **)&ctx, level);
        tickSpeechSubsystem(dt);
        tickVoiceSubtitleDisplay(dt);
        updatePositionalAudioSource(gCurrentCutsceneFile, D_cinematic_overlay_800B1938, dt);
        frameStartReset();
        slotEffectHandlerDispatch((struct CinematicRenderCtx *)&ctx, level);
        drawFrameProfilerBars();
        submitGfxFrame();
    }
    bufferArbiterProducerScanWait();
    cinematicDeactivator(D_cinematic_overlay_800B0AFC, &ctx);
    waitForAnyAudioSlot();
    noopHandler_800AEB30(gCurrentCutsceneFile);
    cinematicShutdownAudioAndAssets();
    freeCutsceneResources();
    if (type == 2 || (D_main_bss_80130B50 & 0x20)) {
        gGameSettings.musicVolume = savedMusic;
        gGameSettings.soundFxVolume = savedSfx;
        gGameSettings.speechVolume = savedSpeech;
        applyVolumeSettingsToMixer();
        gGameSettings.unlockAndSettingsFlags[1] &= ~1;
        if (savedFlag) {
            gGameSettings.unlockAndSettingsFlags[1] |= 1;
        }
    }
    D_main_bss_80130B39 = 0;
    D_main_bss_80130BA0 = 0;
    D_main_bss_80130B38 = 0;
    if (type == 2 && level == 0x13) {
        setUnlockBitAndPersist(0);
    }
    if (!(D_main_bss_80130B50 & 0x20) && type != 2) {
        if (type == 0) {
            unlockBit = level + 6;
        } else {
            unlockBit = level + 0x16;
        }
        setUnlockBitAndPersist(unlockBit);
    }
    clearDeferredClearRequest();
}

#if 0
// Due to string re-use in the rodata section, this can't be fully matched until a couple other functions
// are matched too
// As written though, the .text section matches 100%
struct cuts_file_constant *load_cutscene(u8 level_id, u8 cutscene_type) {
    char sp10[0x20];
    u32 var_s1;
    u32 var_s4;
    struct cuts_file_constant *temp_v0;

    sprintf(sp10, "cuts/id%d_%s", level_id, cutsceneTypeStrings[cutscene_type]);
    temp_v0 = load_asset_with_malloc_flags(sp10, 0x10U);
    processCutsceneActions(temp_v0, gGameSettings.vehicleId);
    D_cinematic_overlay_800B0B20 = 0;
    if (level_id == LEVEL_LOGO) {
        if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_KOELSCH) {
            // These memcpy's get compiled out entirely, the loop inside them
            // gets unrolled too. I was not expecting that.
            memcpy(temp_v0->unk13D8[0x20].unk00, "pl_crafts/vwing", 0x10);
            memcpy(temp_v0->unk13D8[0x23].unk00, "pl_crafts/vwing", 0x10);
        }
    }
    D_cinematic_overlay_800B1900 = rs_malloc(temp_v0->unk13D8_active_count * sizeof(struct D_cinematic_overlay_800B1900_type), 0x10U);
    rs_memset(D_cinematic_overlay_800B1900, 0U, temp_v0->unk13D8_active_count * sizeof(struct D_cinematic_overlay_800B1900_type));
    for (var_s4 = 0; var_s4 < temp_v0->unk13D8_active_count; var_s4++) {
        D_cinematic_overlay_800B1900[var_s4].unk000 = 0;
        D_cinematic_overlay_800B1900[var_s4].unk068 = 5.0f;
        D_cinematic_overlay_800B1900[var_s4].unk0B8 = 0xFFFF;
        clearVec4QuadStruct(D_cinematic_overlay_800B1900[var_s4].unk088);
        var_s1 = strlen(temp_v0->unk13D8[var_s4].unk00) - 1;
        D_cinematic_overlay_800B1900[var_s4].unk001 = var_s1;
        if (rs_strcmp(temp_v0->unk13D8[var_s4].unk00, "pl_crafts/t16") == 0) continue;
        if (!((temp_v0->unk13D8[var_s4].unk00[var_s1] - '0') < 0xAU)) continue;

        while (((temp_v0->unk13D8[var_s4].unk00[var_s1] - '0') < 0xAU) || (temp_v0->unk13D8[var_s4].unk00[var_s1] == '_')) {
            var_s1--;
        }
        D_cinematic_overlay_800B1900[var_s4].unk001 = var_s1;
    }
    cuts_0058_bubble_sort(temp_v0);
    spawnCutsceneObjectsFromList(temp_v0, level_id, 0U);
    initWaterSprayEffectAndSfx();
    spawnCutsceneObjectsFromList(temp_v0, level_id, 1U);
    if (level_id != LEVEL_TALORAAN) {
        loadLevelTextureCache(0x5DC0);
    }
    initCutsceneAudioChannels(temp_v0);
    for (var_s4 = 0; var_s4 < 4; var_s4++) {
        D_cinematic_overlay_800B1A10[var_s4] = -1;
        D_cinematic_overlay_800B1A20[var_s4] = -1;
    }
    return temp_v0;
}
#else
INCLUDE_ASM("asm/nonmatchings/cinematic_overlay/1381D0", load_cutscene);

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", strCinPlCraftsVwing);

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", D_cinematic_overlay_800A518C);

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", D_cinematic_overlay_800A519C);
#endif

struct CinematicTrackKey {
    f32 v[3];
}; // size = 0xC

extern u16 D_cinematic_overlay_800B0B22;

// Linear sample of a key track at time t (keys sorted by v[2]); writes the value and returns the key index.
// The inline is needed: &vals[i] must be computed before the key search, as the call argument.
static inline u16 sampleTrackKey(struct CinematicTrackKey *keys, f32 t, f32 *out) {
    u16 k = 0;

    while (keys[k].v[2] <= t) {
        k++;
    }
    if (k != 0) {
        k--;
    }
    *out = (t - keys[k].v[2]) * keys[k].v[1] + keys[k].v[0];
    return k;
}

void cinematicSlotUpdate(struct CinematicTrackKey *keys, f32 *out, f32 t, f32 dur, u8 smooth) {
    u16 i;
    s32 frame;
    f32 d;
    u16 idx[4];
    f32 vals[4];
    f32 pw[4];
    f32 w[4];
    f32 times[4];

    frame = t * (gCurrentCutsceneFile->unk0044 / dur);
    times[0] = (frame - 1) / (gCurrentCutsceneFile->unk0044 / dur);
    times[1] = frame / (gCurrentCutsceneFile->unk0044 / dur);
    times[2] = (frame + 1) / (gCurrentCutsceneFile->unk0044 / dur);
    times[3] = (frame + 2) / (gCurrentCutsceneFile->unk0044 / dur);
    if (times[0] < 0.0f || times[2] > 1.0f || times[3] > 1.0f || (D_cinematic_overlay_800B0B22 != 0 && !smooth)) {
        sampleTrackKey(keys, t, out);
        return;
    }
    for (i = 0; i < 4; i++) {
        idx[i] = sampleTrackKey(keys, times[i], &vals[i]);
    }
    d = times[2] - times[1];
    if (d < 0.00005f) {
        d = 0.00005f;
    }
    pw[1] = (t - times[1]) / d;
    pw[2] = pw[1] * pw[1];
    pw[3] = pw[2] * pw[1];
    w[0] = pw[3] * -0.5f + pw[2] + pw[1] * -0.5f;
    w[1] = pw[3] * 1.5f + pw[2] * -2.5f + 1.0f;
    w[2] = pw[3] * -1.5f + 2.0f * pw[2] + pw[1] * 0.5f;
    w[3] = pw[3] * 0.5f + pw[2] * -0.5f;
    *out = w[0] * vals[0] + w[1] * vals[1] + w[2] * vals[2] + w[3] * vals[3];
}

struct UnkCinematicFade;

extern u16 D_cinematic_overlay_800B090C[];
extern struct UnkCinematicFade *D_cinematic_overlay_800B0B04;
extern struct UnkCinematicFade *D_cinematic_overlay_800B0B08;
extern struct UnkCinematicFade *D_cinematic_overlay_800B0B0C;
extern struct UnkCinematicFade *D_cinematic_overlay_800B0B10;
extern struct some_ui_list_root *D_cinematic_overlay_800B0B00;
extern u8 D_main_bss_80130B38;
extern u8 D_main_bss_80130B62;
extern u16 D_main_bss_80130BA2;
extern f32 D_main_bss_80136FAC;
extern f32 D_main_bss_80136FBC;
extern u8 D_main_bss_80136E18[3];
void loadWeaponsHobObjects(void);
struct UnkCinematicFade *loadBackdropAsset(char *, s32, s32, u8);
void *getCinematicStateSubObject(struct UnkCinematicFade *arg0);
void buildCutsceneGradientBuffers(void);

void setupCutsceneLevel(u32 arg0, u8 arg1) {
    initNpcBookkeepingTables();
    D_main_bss_80136FBC = 0.9f;
    D_main_bss_80136FAC = 5.0f;
    setMissionLevelInitByte(1);
    loadLevelAssets(D_cinematic_overlay_800B090C[arg0]);
    setGridLayerScrollBounds(16.0f, 24.0f);
    setGridLayerScrollX(1.4117647f);
    D_main_bss_80130BA2 = spawnNpcOfType(cutsceneActorNpcHandler, NULL, 4, 100);
    switch (arg0) {
        case 2:
            D_main_bss_80136FBC = 0.3f;
            break;
        case 3:
            if (D_main_bss_80130B38 != 0) {
                D_main_bss_80136E18[0] = 0;
                D_main_bss_80136E18[1] = 0;
                D_main_bss_80136E18[2] = 0;
                D_cinematic_overlay_800B0B10 = loadBackdropAsset("big_cor", 0x40, 0x20, 0);
                insertLookupEntry(D_cinematic_overlay_800B0B00, getCinematicStateSubObject(D_cinematic_overlay_800B0B10), 0x14);
                buildCutsceneGradientBuffers();
            }
            break;
        case 6:
            load_hmt_and_hob("imp_stuff/atst", NULL, 1, 0);
            load_hmt_and_hob("imp_stuff/atat", NULL, 1, 0);
            break;
        case 15:
            load_hmt_and_hob("imp_stuff/wrld_dvfx", NULL, 0, 0);
            break;
        case 19:
            setGridLayerScrollX(1.0f);
            D_main_bss_80136E18[0] = 0xFF;
            D_main_bss_80136E18[1] = 0xFF;
            D_main_bss_80136E18[2] = 0xFF;
            D_cinematic_overlay_800B0B04 = loadBackdropAsset("nin", 0x40, 0x40, 0);
            D_cinematic_overlay_800B0B08 = loadBackdropAsset("f5", 0x40, 0x20, 0);
            D_cinematic_overlay_800B0B0C = loadBackdropAsset("factor", 0x80, 0x20, 1);
            insertLookupEntry(D_cinematic_overlay_800B0B00, getCinematicStateSubObject(D_cinematic_overlay_800B0B04), 0x14);
            insertLookupEntry(D_cinematic_overlay_800B0B00, getCinematicStateSubObject(D_cinematic_overlay_800B0B08), 0x16);
            insertLookupEntry(D_cinematic_overlay_800B0B00, getCinematicStateSubObject(D_cinematic_overlay_800B0B0C), 0x14);
            D_main_bss_80136FBC = 0.975f;
            D_main_bss_80136FAC = 5.0f;
            break;
    }
    loadWeaponsHobObjects();
    allocAnimationPhasePool(0x10);
    clearTrackedNpcSlots();
    allocAndInitParticlePool();
    initSpeechSubsystem(0, D_main_bss_80130B62);
}

struct CinematicListNode {
    struct CinematicListNode *next; /* 0x00 */
    struct CinematicListNode *prev; /* 0x04 */
    s32 unk08;                      /* 0x08 */
    s32 unk0C;                      /* 0x0C */
    struct meshdef1 *unk10;         /* 0x10 */
    s32 unk14;                      /* 0x14 */
    s32 unk18;                      /* 0x18 */
    Mat4x3 unk1C;                   /* 0x1C */
};

struct CinematicDispatchLink {
    s32 unk00;
    void *unk04;
};

struct CinematicDispatchCtx {
    void *unk00;                        /* 0x00 */
    s32 *unk04[4];                      /* 0x04 */
    struct CinematicDispatchLink *unk14; /* 0x14 */
    Mat4x3 unk18;                       /* 0x18 */
    struct meshdef1 *unk48;             /* 0x48 */
};

extern s32 D_cinematic_overlay_800B09C0[4];
extern struct CinematicDispatchLink D_cinematic_overlay_800B09D0;
extern u8 D_cinematic_overlay_800B09E0[];
extern struct CinematicDispatchCtx D_cinematic_overlay_800B0A00;
extern struct meshdef1 D_cinematic_overlay_800B0A50;
extern struct CinematicListNode D_cinematic_overlay_800B0AB0;
extern u16 D_main_bss_80130BA2;

void initCinematicDispatchSlots(s32 *arg0, Mat4x3 arg1) {
    u8 i;

    *arg0 = 0;
    for (i = 0; i < 4; i++) {
        D_cinematic_overlay_800B09C0[i] = 0;
    }
    D_cinematic_overlay_800B0A00.unk00 = arg0;
    D_cinematic_overlay_800B0A00.unk04[0] = &D_cinematic_overlay_800B09C0[0];
    D_cinematic_overlay_800B0A00.unk04[1] = &D_cinematic_overlay_800B09C0[1];
    D_cinematic_overlay_800B0A00.unk04[2] = &D_cinematic_overlay_800B09C0[2];
    D_cinematic_overlay_800B0A00.unk04[3] = &D_cinematic_overlay_800B09C0[3];
    D_cinematic_overlay_800B0A00.unk14 = &D_cinematic_overlay_800B09D0;
    D_cinematic_overlay_800B0A00.unk48 = &D_cinematic_overlay_800B0A50;
    D_cinematic_overlay_800B09D0.unk00 = 0;
    D_cinematic_overlay_800B09D0.unk04 = D_cinematic_overlay_800B09E0;
    extractOrthonormalFrameFromStruct(D_cinematic_overlay_800B0A00.unk18, arg1);
    D_cinematic_overlay_800B0AB0.unk0C = 0;
    D_cinematic_overlay_800B0AB0.unk08 = 0;
    D_cinematic_overlay_800B0AB0.prev = NULL;
    D_cinematic_overlay_800B0AB0.next = NULL;
    D_cinematic_overlay_800B0AB0.unk14 = 0;
    D_cinematic_overlay_800B0AB0.unk10 = &D_cinematic_overlay_800B0A50;
    setVec3At0x24(D_cinematic_overlay_800B0AB0.unk1C, D_cinematic_overlay_800B0A00.unk18[0][0],
                  D_cinematic_overlay_800B0A00.unk18[0][1], D_cinematic_overlay_800B0A00.unk18[0][2]);
    D_cinematic_overlay_800B0A50.unk08 = 0;
    D_cinematic_overlay_800B0A50.prev_meshdef1_pointer = NULL;
    D_cinematic_overlay_800B0A50.next_meshdef1_pointer = NULL;
    D_cinematic_overlay_800B0A50.unk0C = 0x49000000;
    D_cinematic_overlay_800B0A50.unk10 = 0;
    D_cinematic_overlay_800B0A50.vertex_counts[1] = 0;
    D_cinematic_overlay_800B0A50.vertex_counts[0] = 0;
    D_cinematic_overlay_800B0A50.facegroup_pointer = NULL;
    clearStructPair2C30(&D_cinematic_overlay_800B0A50);
}

void cinematicSlotBatchDispatch(struct CinematicListNode **arg0, u8 arg1) {
    struct CinematicListNode *node;
    struct CinematicListNode *head;

    slotDispatcherIter(D_main_bss_80139560[3], 4, (UNIDENTIFIED_TYPE *)&D_cinematic_overlay_800B0A00);
    slotDispatcherIter(D_main_bss_80139560[4], 4, (UNIDENTIFIED_TYPE *)&D_cinematic_overlay_800B0A00);
    slotDispatcherIter(D_main_bss_80139560[6], 4, (UNIDENTIFIED_TYPE *)&D_cinematic_overlay_800B0A00);
    slotDispatcherIter(D_main_bss_80139560[8], 4, (UNIDENTIFIED_TYPE *)&D_cinematic_overlay_800B0A00);
    slotDispatcherIter(D_main_bss_80139560[10], 4, (UNIDENTIFIED_TYPE *)&D_cinematic_overlay_800B0A00);
    slotDispatcherIter(D_main_bss_80139560[7], 4, (UNIDENTIFIED_TYPE *)&D_cinematic_overlay_800B0A00);
    slotDispatcherIter(D_main_bss_80130BA2, 4, (UNIDENTIFIED_TYPE *)&D_cinematic_overlay_800B0A00);
    // Probably a list-insert macro in the original: the do/while (0) wrapper is needed to match.
    do {
        node = &D_cinematic_overlay_800B0AB0;
        head = *arg0;
        node->next = head;
        if (head != NULL) {
            head->prev = node;
        }
        node->prev = NULL;
        *arg0 = node;
    } while (0);
}

struct YwingMesh {
    u8 pad00[0xC];
    void *unk0C; /* 0x0C */
    void *unk10; /* 0x10 */
};

struct CinematicRenderCtx {
    void *unk00; /* 0x00 */
    void *unk04; /* 0x04 */
    void *unk08; /* 0x08 */
    void *unk0C; /* 0x0C */
    u8 pad10[0x14];
    f32 unk24;   /* 0x24 */
    f32 unk28;   /* 0x28 */
};

extern u8 D_cinematic_overlay_800B09B0;
extern struct some_ui_list_root *D_cinematic_overlay_800B0AFC;
extern struct some_ui_list_root *D_cinematic_overlay_800B0B00;
extern u8 D_cinematic_overlay_800B0B14;
extern u8 D_cinematic_overlay_800B0B1D;
extern u8 *D_cinematic_overlay_800B0B18;
extern u8 D_main_bss_80136E18[3];
void linkHudNodeAndComputeScreenPos(struct CinematicRenderCtx *);
void setupCameraMatrices(struct CinematicRenderCtx *);

void slotEffectHandlerDispatch(struct CinematicRenderCtx *arg0, u8 arg1) {
    void **p;
    void *saved;
    f32 saved24;
    f32 saved28;

    if (D_cinematic_overlay_800B09B0 != 0) {
        setFrameLevelStateBytes(0, 0, 0);
        setActiveRenderListPtr(NULL);
        setRenderStateFlagByteOne(1);
        arg0->unk00 = NULL;
        arg0->unk08 = NULL;
        arg0->unk0C = NULL;
        linkHudNodeAndComputeScreenPos(arg0);
        setupCameraMatrices(arg0);
        D_cinematic_overlay_800B09B0--;
        return;
    }
    if (arg1 == 0x13) {
        setRenderStateFlagByteOne(1);
    } else if (arg1 == 0xA) {
        setRenderStateFlagByteOne(0);
    } else if (D_cinematic_overlay_800B09D0.unk00 == 0) {
        setRenderStateFlagByteOne(0);
    } else {
        setActiveRenderListPtr(&D_cinematic_overlay_800B09D0);
        setRenderStateFlagByteOne(1);
    }
    saved = arg0->unk00;
    arg0->unk00 = (void *)D_cinematic_overlay_800B09C0[0];
    arg0->unk08 = NULL;
    arg0->unk0C = rebuildActiveDisplayObjectList(D_cinematic_overlay_800B0B00);
    setFrameLevelStateBytes(D_main_bss_80136E18[0], D_main_bss_80136E18[1], D_main_bss_80136E18[2]);
    setupCameraMatrices(arg0);
    initRenderStateArrays();
    setRenderStateFlagByteOne(0);
    arg0->unk0C = NULL;
    p = (void **)D_cinematic_overlay_800B09C0[1];
    arg0->unk00 = p;
    if (D_cinematic_overlay_800B0B1D != 0) {
        arg0->unk00 = *p;
    }
    setupCameraMatrices(arg0);
    initRenderStateArrays();
    arg0->unk00 = saved;
    arg0->unk08 = rebuildActiveDisplayObjectList(D_cinematic_overlay_800B0AFC);
    linkHudNodeAndComputeScreenPos(arg0);
    setupCameraMatrices(arg0);
    if (D_cinematic_overlay_800B0B18 != NULL && D_cinematic_overlay_800B0B14 != 0) {
        initRenderStateArrays();
        setupCameraMatrices(arg0);
        saved24 = arg0->unk24;
        saved28 = arg0->unk28;
        arg0->unk24 = 0.1171875f;
        arg0->unk28 = 27.34375f;
        setRenderStateFlagByteOne(1);
        setRenderStateFlagByteThree(0);
        setRenderStateFlagByteTwo(1);
        setActiveRenderListPtr(NULL);
        arg0->unk00 = NULL;
        // Probably macros in the original: both do/while (0) wrappers are needed to match.
        do {
            ((struct YwingMesh *)D_cinematic_overlay_800B0B18)->unk0C = NULL;
            ((struct YwingMesh *)D_cinematic_overlay_800B0B18)->unk10 = NULL;
        } while (0);
        arg0->unk00 = &((struct YwingMesh *)D_cinematic_overlay_800B0B18)->unk0C;
        do {
            setupCameraMatrices(arg0);
            setRenderStateFlagByteThree(1);
            setRenderStateFlagByteOne(0);
        } while (0);
        arg0->unk24 = saved24;
        arg0->unk28 = saved28;
    }
}

struct CinematicVec3 {
    f32 x;
    f32 y;
    f32 z;
};

struct cuts_file_tracks {
    u8 pad0000[0x1318];
    u32 unk1318[6][8];                    /* 0x1318 */
    u8 pad13D8[0x25AC - 0x13D8];
    struct CinematicTrackKey unk25AC[1]; /* 0x25AC */
};

struct CinematicListener {
    u8 pad00[0x10];
    struct CinematicVec3 pos; /* 0x10 */
};

extern struct CinematicVec3 D_cinematic_overlay_800B0940;
extern u16 D_cinematic_overlay_800B09B4;
extern u16 D_cinematic_overlay_800B09B6;
extern struct CinematicListener D_cinematic_overlay_800B1910;
extern void *D_main_bss_80138D1C;
void cinematicSlotUpdate(struct CinematicTrackKey *, f32 *, f32, f32, u8);
void buildBobbingObjectMatrix(Vec3f, Vec4f);

struct CinematicVec3 *cutscenePopulateSlotsFromLevelLists(u8 *arg0, struct cuts_file_constant *arg1, u8 arg2, Mat4x3 arg3, f32 arg4) {
    Vec3f axis;
    Vec4f quat;
    f32 angle;
    f32 ratio;
    struct cuts_file_tracks *file = (struct cuts_file_tracks *)arg1;

    cinematicSlotUpdate(&file->unk25AC[file->unk1318[arg2][7]], (f32 *)(arg0 + 0x20), arg4, 8.0f, 1);
    cinematicSlotUpdate(&file->unk25AC[file->unk1318[arg2][0]], &D_cinematic_overlay_800B0940.x, arg4, 8.0f, 0);
    cinematicSlotUpdate(&file->unk25AC[file->unk1318[arg2][1]], &D_cinematic_overlay_800B0940.y, arg4, 8.0f, 0);
    cinematicSlotUpdate(&file->unk25AC[file->unk1318[arg2][2]], &D_cinematic_overlay_800B0940.z, arg4, 8.0f, 0);
    cinematicSlotUpdate(&file->unk25AC[file->unk1318[arg2][6]], &angle, arg4, 2.5f, 1);
    cinematicSlotUpdate(&file->unk25AC[file->unk1318[arg2][3]], &axis[0], arg4, 2.5f, 1);
    cinematicSlotUpdate(&file->unk25AC[file->unk1318[arg2][4]], &axis[1], arg4, 2.5f, 1);
    cinematicSlotUpdate(&file->unk25AC[file->unk1318[arg2][5]], &axis[2], arg4, 2.5f, 1);
    ratio = (f32)D_cinematic_overlay_800B09B4 / (f32)D_cinematic_overlay_800B09B6;
    D_cinematic_overlay_800B0940.x *= 0.25f;
    D_cinematic_overlay_800B0940.y *= 0.25f;
    D_cinematic_overlay_800B0940.z *= 0.25f;
    initVec4TripletFromArgs(arg3, ratio, ratio, 1.0f);
    quatFromAxisAngleSafe(quat, axis, angle);
    composeQuatToMat3x4(arg3, quat);
    addVec3At0x24(arg3, D_cinematic_overlay_800B0940.x, D_cinematic_overlay_800B0940.y, D_cinematic_overlay_800B0940.z);
    D_main_bss_80138D1C = &D_cinematic_overlay_800B1910;
    D_cinematic_overlay_800B1910.pos = D_cinematic_overlay_800B0940;
    mat3x3InverseInto((f32 (*)[3])(arg0 + 0x2C), arg3);
    buildBobbingObjectMatrix((f32 *)&D_cinematic_overlay_800B0940, quat);
    return &D_cinematic_overlay_800B0940;
}

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", D_cinematic_overlay_800A52B4);

struct CutsceneAssetPath {
    char path[0x20]; /* 0x00 */
    char name[0x10]; /* 0x20 */
    u8 unk30[0xC];   /* 0x30 */
    char anim[0x18]; /* 0x3C */
    f32 scale;       /* 0x54 */
    u32 flags;       /* 0x58 */
}; // size = 0x5C

extern struct CinematicVec3 D_cinematic_overlay_800B0950;
extern f32 D_cinematic_overlay_800B0B30;
extern struct CutsceneAssetPath gCutsceneAssetPaths[];
extern u8 D_cinematic_overlay_800A52B4[];

#define SLOT_TRACK(e, k) (&((struct cuts_file_tracks *)arg0)->unk25AC[(e)->unk20[k]])
#define SLOT_RAW(e, k) (*(f32 *)&(e)->unk20[k])

struct CinematicVec3 *cinematicSlotDispatcher(struct cuts_file_constant *arg0, u8 arg1, Mat4x3 arg2, f32 arg3) {
    Vec3f axis;
    Vec3f off;
    Vec4f quat;
    f32 scale;
    f32 angle;
    f32 t;
    struct cuts_13D8_type *e;

    e = &arg0->unk13D8[arg1];
    if (((u8 *)e)[0x1F] & 0x40) {
        cinematicSlotUpdate(SLOT_TRACK(e, 0), &D_cinematic_overlay_800B0950.x, arg3, 6.0f, 0);
        cinematicSlotUpdate(SLOT_TRACK(e, 1), &D_cinematic_overlay_800B0950.y, arg3, 6.0f, 0);
        cinematicSlotUpdate(SLOT_TRACK(e, 2), &D_cinematic_overlay_800B0950.z, arg3, 6.0f, 0);
        cinematicSlotUpdate(SLOT_TRACK(e, 3), &scale, arg3, 6.0f, 0);
        cinematicSlotUpdate(SLOT_TRACK(e, 8), &off[0], arg3, 3.5f, 0);
        cinematicSlotUpdate(SLOT_TRACK(e, 9), &off[1], arg3, 3.5f, 0);
        cinematicSlotUpdate(SLOT_TRACK(e, 10), &off[2], arg3, 3.5f, 0);
        cinematicSlotUpdate(SLOT_TRACK(e, 4), &axis[0], arg3, 3.5f, 1);
        cinematicSlotUpdate(SLOT_TRACK(e, 5), &axis[1], arg3, 3.5f, 1);
        cinematicSlotUpdate(SLOT_TRACK(e, 6), &axis[2], arg3, 3.5f, 1);
        cinematicSlotUpdate(SLOT_TRACK(e, 7), &angle, arg3, 3.5f, 1);
    } else {
        D_cinematic_overlay_800B0950.x = SLOT_RAW(e, 0);
        D_cinematic_overlay_800B0950.y = SLOT_RAW(e, 1);
        D_cinematic_overlay_800B0950.z = SLOT_RAW(e, 2);
        scale = SLOT_RAW(e, 3);
        off[0] = SLOT_RAW(e, 8);
        off[1] = SLOT_RAW(e, 9);
        off[2] = SLOT_RAW(e, 10);
        axis[0] = SLOT_RAW(e, 4);
        axis[1] = SLOT_RAW(e, 5);
        axis[2] = SLOT_RAW(e, 6);
        angle = SLOT_RAW(e, 7);
    }
    D_cinematic_overlay_800B0950.x *= 0.25f;
    D_cinematic_overlay_800B0950.y *= 0.25f;
    D_cinematic_overlay_800B0950.z *= 0.25f;
    off[0] *= 0.25f;
    off[1] *= 0.25f;
    off[2] *= 0.25f;
    if (((u8 *)e)[0x1F] & 0x80) {
        if (!(u8)bytesDiffer((u8 *)e->unk00, D_cinematic_overlay_800A52B4, 2)) {
            scale = gCutsceneAssetPaths[gCutsceneEntries[arg1].unk002].scale;
        } else {
            t = gCutsceneAssetPaths[gCutsceneEntries[arg1].unk002].scale;
            scale *= 0.22222222f;
            if (t != 0.0f) {
                scale *= t;
            }
        }
    } else {
        scale = 1.0f;
    }
    gCutsceneEntries[arg1].unk064 = scale;
    setVec3At0x24(arg2, -off[0], -off[1], -off[2]);
    switch (gCutsceneEntries[arg1].unk002) {
        case 0x1A:
            composeRotationMatrixSlot1(arg2, 180.0f);
            break;
        case 0x1B:
            composeRotationMatrixSlot1(arg2, 180.0f);
            break;
    }
    quatFromAxisAngleSafe(quat, axis, angle);
    composeQuatToMat3x4(arg2, quat);
    applyScaleToMat3x4(arg2, scale, scale, scale);
    if (gCutsceneEntries[arg1].unk002 == 0x1B) {
        applyScaleToMat3x4(arg2, D_cinematic_overlay_800B0B30, D_cinematic_overlay_800B0B30, D_cinematic_overlay_800B0B30);
    }
    addVec3At0x24(arg2, off[0] + D_cinematic_overlay_800B0950.x, off[1] + D_cinematic_overlay_800B0950.y,
                  off[2] + D_cinematic_overlay_800B0950.z);
    return &D_cinematic_overlay_800B0950;
}

struct CutsceneSlotOffset {
    u16 unk00;   /* 0x00 */
    u16 npcType; /* 0x02 */
    f32 unk04;   /* 0x04 */
    f32 unk08;   /* 0x08 */
    f32 x;       /* 0x0C */
    f32 z;       /* 0x10 */
}; // size = 0x14

struct CutsceneMeshLeaf {
    u8 pad00[0xC];
    u32 flags; /* 0x0C */
};

struct CutsceneMeshMid {
    u8 pad00[0x10];
    struct CutsceneMeshLeaf *leaf; /* 0x10 */
};

struct CutsceneMeshTop {
    u8 pad00[0x10];
    struct CutsceneMeshMid *mid; /* 0x10 */
};

struct CutsceneMeshInst {
    struct CutsceneMeshTop *top; /* 0x00 */
    u8 pad04[0x60];
    u32 unk64; /* 0x64 */
};

struct CutsceneHobView {
    u8 pad00[0x4];
    void *unk04; /* 0x04 */
    u8 pad08[0x10];
    s32 unk18;   /* 0x18 */
};

struct CutsceneCraftCtx {
    u8 pad00[0x10];
    f32 unk10; /* 0x10 */
    f32 unk14; /* 0x14 */
};

extern struct CutsceneSlotOffset D_800B04AC[];
extern void *D_cinematic_overlay_800B0B40[32];
extern s32 D_main_bss_80130B58;
extern u32 strCinPlCraftsVwing[];
extern s32 D_main_bss_80130B50;
u8 *walkMeshdef0List(char *);
void *allocAndSetupModelInstance(void *);
s32 flattenAnimTreeAndAllocateSlot(s32, void *);
s32 markModelAnimChannelEntryActive(s32, s32);
void setModelAnimSlotCycleDuration(s32, f32);
void releaseSceneObjectMeshTree(void *);
void spawnNamedTexturedEmitterNpc(void *, void *);
void model_animation_offset_convert(void *);

#define ENTRY_U32(i, off) (*(u32 *)((u8 *)&gCutsceneEntries[i] + (off)))

static inline s32 bytesDifferInline(u8 *arg0, u8 *arg1, u32 arg2) {
    u16 var_a3;

    for (var_a3 = 0; var_a3 < arg2; ++var_a3) {
        if (arg0[var_a3] != arg1[var_a3]) return 1;
    }
    return 0;
}

void spawnCutsceneObjectsFromList(struct cuts_file_constant *arg0, u8 levelId, u8 pass) {
    char name[0x40];
    char lower[0x40];
    char loaded[60][0x20];
    s16 i;
    s16 j;
    s16 k;
    u8 assetIdx;
    u8 found;
    u8 n;
    u8 nLoaded;
    char *path;
    struct CutsceneCraftCtx *ctx;
    struct CutsceneMeshInst *inst;

    nLoaded = 0;
    for (i = 0; i < 32; i++) {
        D_cinematic_overlay_800B0B40[i] = NULL;
    }
    for (i = 0; i < arg0->unk13D8_active_count; i++) {
        if (!((u8)arg0->unk13D8[i].flags & 0x80)) {
            continue;
        }
        rs_strcpy((u8 *)name, (u8 *)arg0->unk13D8[i].unk00);
        name[gCutsceneEntries[i].unk001 + 1] = 0;
        for (j = strlen(name) - 1; j >= 0; j--) {
            if (name[j] == '/') {
                j++;
                break;
            }
        }
        if (j < 0) {
            j = 0;
        }
        if (!(u8)bytesDifferInline((u8 *)&name[j], D_cinematic_overlay_800A52B4, 2)) {
            j += 2;
        }
        rs_strcpy((u8 *)lower, (u8 *)name);
        for (k = j; k < strlen(&lower[j]); k += 2) {
            if (lower[k] >= 'A' && lower[k] <= 'Z') {
                lower[k] |= 0x20;
            }
        }
        for (assetIdx = 0; rs_strcmp((u8 *)gCutsceneAssetPaths[assetIdx].name, (u8 *)"***") != 0; assetIdx++) {
            if (rs_strcmp((u8 *)&lower[j], (u8 *)gCutsceneAssetPaths[assetIdx].name) == 0) {
                break;
            }
        }
        if ((u8)bytesDifferInline((u8 *)name, D_cinematic_overlay_800A52B4, 2)) {
            found = 0;
            path = strlen(gCutsceneAssetPaths[assetIdx].path) != 0 ? gCutsceneAssetPaths[assetIdx].path : name;
            if (levelId == 0x13 && (D_main_bss_80130B58 & 2) && rs_strcmp((u8 *)path, (u8 *)strCinPlCraftsVwing) == 0) {
                path = "pl_crafts/rmobil";
            }
            for (n = 0; n < nLoaded; n++) {
                if (rs_strcmp((u8 *)loaded[n], (u8 *)path) == 0) {
                    found = 1;
                    break;
                }
            }
            if (!found && !pass) {
                load_hmt_and_hob(path, NULL, (gCutsceneAssetPaths[assetIdx].flags >> 6) & 1,
                                 ((gCutsceneAssetPaths[assetIdx].flags & 0x20) != 0) << 16);
                rs_strcpy((u8 *)loaded[nLoaded], (u8 *)path);
                nLoaded++;
            }
        }
        if (!pass) {
            continue;
        }
        gCutsceneEntries[i].unk002 = assetIdx;
        gCutsceneEntries[i].unk003 = gCutsceneAssetPaths[assetIdx].flags;
        if (gCutsceneEntries[i].unk003 & 0x10) {
            inst = instantiateNamedMeshInstance(&lower[j]);
            gCutsceneEntries[i].unk054 = inst;
            gCutsceneEntries[i].unk050 = inst;
            inst->top->mid->leaf->flags &= ~8;
            ((struct CutsceneMeshInst *)gCutsceneEntries[i].unk054)->unk64 &= ~8;
        } else {
            gCutsceneEntries[i].unk050 = walkMeshdef0List(&lower[j]);
            gCutsceneEntries[i].unk054 = NULL;
            if (gCutsceneEntries[i].unk003 & 0x20) {
                if (!(gCutsceneEntries[i].unk003 & 0x40)) {
                    applyFlagsToMeshTreeOrList(gCutsceneEntries[i].unk050, NULL, 0x10000, 0);
                }
            }
            dispatchDatSubtypeByRandomIndex(&gCutsceneEntries[i].unk0BC[0x48], gCutsceneEntries[i].unk050);
        }
        ((struct CutsceneHobView *)gCutsceneEntries[i].unk050)->unk04 = gCutsceneAssetPaths[assetIdx].unk30;
        gCutsceneEntries[i].unk060 = NULL;
        if (gCutsceneEntries[i].unk003 & 1) {
            gCutsceneEntries[i].unk060 = allocAndSetupModelInstance(gCutsceneEntries[i].unk050);
        }
        if (gCutsceneEntries[i].unk003 & 4) {
            ctx = allocateAndInitCraftNpcContext(D_800B04AC[assetIdx].unk04, D_800B04AC[assetIdx].unk08,
                                                 D_800B04AC[assetIdx].npcType);
            gCutsceneEntries[i].unk06C = ctx;
            ctx->unk14 = 7.0f;
            ((struct CutsceneCraftCtx *)gCutsceneEntries[i].unk06C)->unk10 = 0.2f;
        }
        ENTRY_U32(i, 0x58) = 0xFFFF;
        if (gCutsceneAssetPaths[assetIdx].anim[0] != 0) {
            if (D_cinematic_overlay_800B0B40[assetIdx] == NULL) {
                D_cinematic_overlay_800B0B40[assetIdx] = load_asset_with_malloc_flags(gCutsceneAssetPaths[assetIdx].anim, 0x10);
                model_animation_offset_convert(D_cinematic_overlay_800B0B40[assetIdx]);
            }
            ENTRY_U32(i, 0x58) = flattenAnimTreeAndAllocateSlot(((struct CutsceneHobView *)gCutsceneEntries[i].unk050)->unk18,
                                                                D_cinematic_overlay_800B0B40[assetIdx]);
            gCutsceneEntries[i].unk05C = markModelAnimChannelEntryActive(ENTRY_U32(i, 0x58), 0);
            setModelAnimSlotCycleDuration(ENTRY_U32(i, 0x58), 1.0f);
        }
        if ((gCutsceneEntries[i].unk003 & 8) && !(D_main_bss_80130B50 & 1)) {
            applyFlagsToMeshTreeOrList(gCutsceneEntries[i].unk050, NULL, 0x20000000, 0);
            releaseSceneObjectMeshTree(gCutsceneEntries[i].unk050);
        }
        if (gCutsceneEntries[i].unk002 == 0xE) {
            spawnNamedTexturedEmitterNpc(NULL, gCutsceneEntries[i].unk050);
        }
    }
}

struct CutsceneSceneNode {
    struct CutsceneSceneNode *next;   /* 0x00 */
    struct CutsceneSceneNode *prev;   /* 0x04 */
    struct CutsceneSceneNode *parent; /* 0x08 */
    struct CutsceneSceneNode *child;  /* 0x0C */
};

extern void *D_cinematic_overlay_800B09C4;
void seekAllModelAnimChannelsInSlotToTime(u32, f32);
void parseModelAnimType2Entry(u32);
void updateAnimatedTextureStreaming(void *, void *, f32);

#define ENTRY_NODE(i) ((struct CutsceneSceneNode *)&gCutsceneEntries[i].unk004)
#define HOB_NODE(i) ((struct CutsceneSceneNode *)((u8 *)gCutsceneEntries[i].unk050 + 0xC))
#define ENTRY_FLAGS(f, i) (((u8 *)&(f)->unk13D8[i])[0x1F])

#define LIST_PUSH(head, n)                                \
    do {                                                  \
        if (((n)->next = *(head)) != NULL) {              \
            (n)->next->prev = (n);                        \
        }                                                 \
        (n)->prev = NULL;                                 \
        *(head) = (n);                                    \
    } while (0)

static inline void cutsceneNodeAddChild(struct CutsceneSceneNode *n, struct CutsceneSceneNode *par) {
    struct CutsceneSceneNode *p;

    n->parent = par;
    p = par->child;
    if (p == NULL) {
        par->child = n;
        n->prev = NULL;
        n->next = NULL;
    } else {
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = n;
        n->prev = p;
    }
}

static inline void cutsceneNodeUnlink(struct CutsceneSceneNode **head, struct CutsceneSceneNode *n) {
    struct CutsceneSceneNode *p;

    p = *head;
    if (p == n) {
        *head = n->next;
        return;
    }
    for (; p != NULL; p = p->next) {
        if (p == n) {
            if (p->prev != NULL) {
                p->prev->next = p->next;
            }
            if (p->next != NULL) {
                p->next->prev = p->prev;
            }
            return;
        }
    }
    if (n->parent->child == n) {
        n->parent->child = n->next;
        return;
    }
    for (p = n->parent->child; p != NULL; p = p->next) {
        if (p == n) {
            if (p->prev != NULL) {
                p->prev->next = p->next;
            }
            if (p->next != NULL) {
                p->next->prev = p->prev;
            }
            return;
        }
    }
}

struct CutsceneSlotDefView {
    char name[28];
    u32 pad1C : 24;
    u32 isHob : 1;
    u32 bit6 : 1;
    u32 parent : 6;
    u32 unk20[11];
}; // size = 0x4C

void cutsceneDispatchSlotsByFlag(struct CutsceneSceneNode **arg0, struct cuts_file_constant *arg1, f32 arg2, f32 arg3) {
    Mat4x3 frame;
    u8 *dat;
    f32 dist;
    f32 scale;
    struct CutsceneSceneNode *node;
    u8 *hob;
    u32 bits;
    u32 i;

    for (i = 0; i < arg1->unk13D8_active_count; i++) {
        bits = ENTRY_FLAGS(arg1, i) & 0x80;
        if (bits == 0x80) {
            cinematicSlotDispatcher(arg1, i, (f32 (*)[3])((u8 *)gCutsceneEntries[i].unk050 + 0x28), arg2);
        } else {
            cinematicSlotDispatcher(arg1, i, gCutsceneEntries[i].unk020, arg2);
        }
    }
    initCutsceneScene(arg1);
    for (i = 0; i < arg1->unk13D8_active_count; i++) {
        if ((hob = gCutsceneEntries[i].unk050) != NULL) {
            ((struct CutsceneSceneNode *)(hob + 0xC))->prev = NULL;
            ((struct CutsceneSceneNode *)(hob + 0xC))->next = NULL;
            ((struct CutsceneSceneNode *)(hob + 0xC))->parent = NULL;
        } else {
            gCutsceneEntries[i].unk010 = 0;
            gCutsceneEntries[i].unk008 = 0;
            gCutsceneEntries[i].unk004 = 0;
            gCutsceneEntries[i].unk00C = 0;
        }
    }
    for (i = 0; i < arg1->unk13D8_active_count; i++) {
        if (ENTRY_FLAGS(arg1, i) & 0x80) {
            if ((ENTRY_FLAGS(arg1, i) & 0x3F) == 0x3F) {
                LIST_PUSH(arg0, HOB_NODE(i));
            } else {
                node = HOB_NODE(i);
                cutsceneNodeAddChild(node, ENTRY_NODE(ENTRY_FLAGS(arg1, i) & 0x3F));
            }
            if (gCutsceneEntries[i].unk000 == 0 && (gCutsceneEntries[i].unk003 & 4)) {
                extractOrthonormalFrameFromStruct(frame, gCutsceneEntries[i].unk088);
                frame[0][0] += D_800B04AC[gCutsceneEntries[i].unk002].x;
                frame[0][2] += D_800B04AC[gCutsceneEntries[i].unk002].z;
                advanceNpcOnCurvedPath(&D_cinematic_overlay_800B09C4, arg0, frame, gCutsceneEntries[i].unk06C);
            }
        } else {
            if ((ENTRY_FLAGS(arg1, i) & 0x3F) == 0x3F) {
                LIST_PUSH(arg0, ENTRY_NODE(i));
            } else {
                cutsceneNodeAddChild(ENTRY_NODE(i), ENTRY_NODE(ENTRY_FLAGS(arg1, i) & 0x3F));
            }
        }
    }
    for (i = 0; i < arg1->unk13D8_active_count; i++) {
        if (!(ENTRY_FLAGS(arg1, i) & 0x80)) {
            continue;
        }
        scale = (*(f32 **)gCutsceneEntries[i].unk050)[0x11] * gCutsceneEntries[i].unk064;
        if (!transformVec3ToNpcLocalWithScale(arg0, (u8 *)arg0 + 0x2C, gCutsceneEntries[i].unk070, scale,
                                              &dist) ||
            gCutsceneEntries[i].unk000 != 0) {
            cutsceneNodeUnlink(arg0, HOB_NODE(i));
        } else {
            if (ENTRY_U32(i, 0x58) != 0xFFFF) {
                seekAllModelAnimChannelsInSlotToTime(ENTRY_U32(i, 0x58), floatModulo(arg2 * gCutsceneEntries[i].unk068, 1.0f));
                parseModelAnimType2Entry(ENTRY_U32(i, 0x58));
            }
            if (gCutsceneEntries[i].unk003 & 1) {
                updateAnimatedTextureStreaming(gCutsceneEntries[i].unk060, D_cinematic_overlay_800B1A08, 6.0f);
            }
            if (gCutsceneEntries[i].unk054 == NULL && *(dat = &gCutsceneEntries[i].unk0BC[0x48]) != 0xFF) {
                walkDatTreeAndScaleLeafByFloat(dat, gCutsceneEntries[i].unk050, arg3);
                walkDatTreeAndVisitChildren(&gCutsceneEntries[i].unk0BC[0x48], gCutsceneEntries[i].unk050,
                                            &D_cinematic_overlay_800B0A00);
            }
        }
    }
}

// The default "up" vector and particle colour every effect spawn starts from (the colour is shared by
// spawnCutsceneEffectsAndCues, spawnCutsceneDebrisField and npcIncomingMissileUpdate).
static const struct CinematicVec3 D_cinematic_overlay_800A52F0 = { 0.0f, 1.0f, 0.0f };
static const struct rgba D_cinematic_overlay_800A52FC = { 0xFF, 0xFF, 0xFF, 0x80 };
extern u16 D_cinematic_overlay_800AF6E8[];
extern u16 D_cinematic_overlay_800AF6BE;
extern s32 D_cinematic_overlay_800AF6BC;
extern u8 D_cinematic_overlay_800B1A30;

struct KeywordHolder;
s32 matchKeywordWithPriority(struct KeywordHolder **arg0, u8 *arg1, s32 arg2);
void spawnByteAnimDebrisDefault(f32 *);
void spawnCutsceneDebrisField(struct cuts_0058_type *);
void spawnNpcBurstAlongSegment(u8, u8, f32 *, f32 *);
void scheduleCutsceneActionSlot(u16 arg0, f32 arg1, f32 arg2, f32 arg3);
void despawnCutsceneNpcSlot(u8);

#define CUE_ENTRY(e) (&gCutsceneEntries[(e)->unk08])

u8 spawnCutsceneEffectsAndCues(struct cuts_file_constant *file, u32 time, u8 cue, f32 t, u8 silent) {
    struct CinematicVec3 up;
    struct rgba col;
    Vec3f rot;
    Vec3f dir;
    struct cuts_0058_type *e;
    f32 f;
    f32 a;
    f32 b;
    u32 i;
    s32 k;
    s32 h;
    s32 r;
    u16 id;
    u16 mapped;
    u8 ret;

    up = D_cinematic_overlay_800A52F0;
    col = D_cinematic_overlay_800A52FC;
    ret = cue;
    while (D_cinematic_overlay_800B0B20 < 200) {
        if (time < file->unk0058[D_cinematic_overlay_800B0B20].unk04) {
            break;
        }
        e = &file->unk0058[D_cinematic_overlay_800B0B20];
        switch (e->sub_type) {
            case 0:
                if (silent == 0) {
                    playSpeechClip(e->unk08, e->unk0C ? (u8)e->unk0C : 0x7F, 0.0f, 3);
                }
                break;
            case 4:
                ret = (u8)e->unk08;
                D_cinematic_overlay_800B09B0 = 3;
                break;
            case 3:
                if (silent == 0) {
                    e->unk14 &= 3;
                    D_cinematic_overlay_800B1A20[e->unk14] =
                        bsearchFactor5TableByU16Key(D_cinematic_overlay_800AF6E8[e->unk08], e->unk0C ? (u8)e->unk0C : 0x7F,
                                                    e->unk10 ? (u8)e->unk10 : 0x40);
                }
                break;
            case 5:
                if (e->unk0C != 0) {
                    f = (f32)e->unk0C / 500.0f;
                } else {
                    f = 1.0f;
                }
                switch (e->unk10) {
                    case 0:
                        spawnNpcType0xAFromTemplate((s32)CUE_ENTRY(e)->unk070, f);
                        spawnByteAnimDebrisDefault(CUE_ENTRY(e)->unk070);
                        break;
                    case 1:
                        spawnRandomParticleWithParent((s32)CUE_ENTRY(e)->unk070, 0xFFFF, f, 0);
                        break;
                    case 2:
                        spawnOrientedNpc(0, (struct UnkVec3 *)CUE_ENTRY(e)->unk070, (struct UnkVec3 *)&up, (s32)&col,
                                         0.5f, f, 1.5f, 0.7f);
                        f *= 0.9f;
                        spawnOrientedNpc(0, (struct UnkVec3 *)CUE_ENTRY(e)->unk070, (struct UnkVec3 *)&up, (s32)&col,
                                         0.5f, f, 1.5f, 1.4f);
                        f *= 0.9f;
                        spawnOrientedNpc(0, (struct UnkVec3 *)CUE_ENTRY(e)->unk070, (struct UnkVec3 *)&up, (s32)&col,
                                         0.5f, f, 1.5f, 2.1f);
                        break;
                    case 3:
                        for (i = 0, k = 0; i < 8; i++) {
                            composeRandomRotationMatrix(rot, dir, 1.0f, 15, 75, k);
                            k += 45;
                            scaleVec3ByRandomRange(dir, 0.3f, 0.8f);
                            // needed to match: (s16) rand(), as the other callers in this file (rand is u16 in
                            // main/04030.h); the u16 form makes the loop one insn shorter and loop.c then hoists 75
                            a = ((f32)((s16)rand() & 0x7F) - 64.0f) / 12.8f + 14.0f;
                            b = ((f32)((s16)rand() & 0x7F) - 64.0f) * 0.00390625f + 0.7f;
                            spawnDebris1Npc((s32)CUE_ENTRY(e)->unk070, (s32)dir, a, b, 0.8f);
                        }
                        break;
                    case 4:
                        spawnWaterSprayDebrisAndBurst(CUE_ENTRY(e)->unk070, f / 10.0f, f, f / 10.0f, f, 1.0f);
                        break;
                }
                break;
            case 7:
                CUE_ENTRY(e)->unk000 = 1;
                if (e->unk08 < file->unk13D8_active_count) {
                    despawnCutsceneNpcSlot((u8)e->unk08);
                }
                break;
            case 6:
                CUE_ENTRY(e)->unk000 = 0;
                break;
            case 1:
                e->unk10 &= 3;
                h = D_cinematic_overlay_800B1A10[e->unk10];
                if (h == -1) {
                    id = gCutsceneIdMappingTable[e->unk08].unk0;
                    mapped = lookupCutsceneIdMapping(id);
                    r = playSongById(mapped, id, (struct SNG_file_header *)findAudioChannelById(id), NULL);
                    if (r != h) {
                        D_cinematic_overlay_800B1A10[e->unk10] = r;
                        queueAudioVoiceCmd(e->unk0C ? (u8)e->unk0C : 0x7F, D_cinematic_overlay_800AF6BE,
                                           D_cinematic_overlay_800B1A10[e->unk10], 0);
                        D_cinematic_overlay_800B1A30 = e->unk0C ? (u8)e->unk0C : 0x7F;
                    }
                }
                break;
            case 2:
                e->unk08 &= 3;
                {
                    s32 v = D_cinematic_overlay_800B1A10[e->unk08];

                    if (v != -1) {
                        queueAudioVoiceCmd(0, D_cinematic_overlay_800AF6BE, v, 1);
                        D_cinematic_overlay_800B1A10[e->unk08] = -1;
                    }
                }
                break;
            case 8:
                if (e->unk0C < 15) {
                    char *keywords[4] = { "a", "b", "a_b", "c_d" };
                    Vec3f scale = { 1.0f, 1.0f, 1.0f };
                    Mat4x3 m;

                    if (CUE_ENTRY(e)->unk050 != NULL) {
                        if (e->unk10 != 0) {
                            f = (f32)e->unk10 / 10.0f;
                        } else {
                            f = 2.5f;
                        }
                        if (e->unk0C == 13) {
                            extractOrthonormalFrameFromStruct(m, CUE_ENTRY(e)->unk088);
                            m[3][0] = 0.0f;
                            m[3][1] = 0.0f;
                            m[3][2] = 0.0f;
                            m[0][0] += m[3][0];
                            m[0][1] += 0.1f;
                            m[0][2] += m[3][2];
                            dispatchCueByCategory(e->unk0C, 0xFFFF, m[0], scale, 1, f, 1.0f);
                        } else {
                            if (gCurrentLevel == 0x13) {
                                scale[0] += scale[0];
                                scale[1] += scale[1];
                                scale[2] += scale[2];
                            }
                            for (i = 0; i < 8; i++) {
                                // the caller masks the result to a byte (andi 0xFF): the original saw a u8 return type
                                if ((u8)matchKeywordWithPriority((struct KeywordHolder **)CUE_ENTRY(e)->unk050,
                                                                 (u8 *)keywords[i >> 1], i & 1) != 0) {
                                    if (lookupHmtTextureByName(CUE_ENTRY(e)->unk050, (u8 *)keywords[i >> 1], i & 1,
                                                               m[0], NULL, 0) != 0) {
                                        m[3][0] = 0.0f;
                                        m[3][1] = 0.0f;
                                        m[3][2] = 0.0f;
                                        if (CUE_ENTRY(e)->unk002 == 11) {
                                            m[1][1] = 0.5f;
                                            normalize_vector(m[1]);
                                        }
                                        dispatchCueByCategory(e->unk0C, 0xFFFF, m[0], scale, 1, f, 1.0f);
                                    }
                                }
                            }
                        }
                        if (e->unk14 != 0) {
                            bsearchFactor5TableByU16Key((u16)e->unk14, 0x7F, 0x40);
                        }
                    }
                }
                break;
            case 9:
                D_cinematic_overlay_800AF6BC = e->unk08;
                break;
            case 10:
                D_cinematic_overlay_800B0B1C = 1;
                break;
            case 11:
                if (e->unk10 != 0) {
                    scheduleCutsceneActionSlot((u16)e->unk08, (f32)e->unk0C, t,
                                               (f32)(time + e->unk10) / (file->unk0054 * file->unk0050));
                }
                break;
            case 12:
                {
                    s32 v = D_cinematic_overlay_800B1A20[e->unk08];

                    if (v != -1) {
                        stopVoiceByHandleLocked(v);
                        D_cinematic_overlay_800B1A20[e->unk08] = -1;
                    }
                }
                break;
            case 13:
                CUE_ENTRY(e)->unk068 = (f32)e->unk0C / 10.0f;
                break;
            case 14:
                playSimpleAudioCmd((u8)e->unk08, (u16)e->unk0C, 0xFD);
                break;
            case 15:
                spawnCutsceneDebrisField(e);
                break;
            case 16:
                spawnNpcBurstAlongSegment((u8)e->unk08, (u8)e->unk0C, NULL, NULL);
                break;
            case 17:
                setGridLayerScrollBounds((f32)e->unk08, (f32)e->unk0C);
                break;
            case 19:
                D_cinematic_overlay_800B0B22 = (u16)e->unk08;
                break;
            case 20:
                destroyAllNpcsInSlotChain(3);
                break;
            case 21:
                D_cinematic_overlay_800B0B24 = (u16)e->unk08;
                break;
            case 22:
                D_cinematic_overlay_800B0B14 = e->unk08 != 0;
                break;
        }
        if (++D_cinematic_overlay_800B0B20 == file->unk0058_active_count) {
            break;
        }
    }
    return ret;
}

struct cuts_0058_flags {
    u32 sub_type; /* 0x00 */
    u32 unk04;    /* 0x04 */
    union {
        u32 w;
        struct {
            u16 hi;
            u16 lo;
        } h;
    } unk08;      /* 0x08 */
    u32 unk0C;    /* 0x0C */
    u32 unk10;    /* 0x10 */
    u32 unk14;    /* 0x14 */
}; // size = 0x18

struct cuts_file_flags {
    u8 pad0000[0x4E];
    u16 unk0058_active_count;            /* 0x4E */
    u8 pad0050[0x8];
    struct cuts_0058_flags unk0058[200]; /* 0x58 */
};

extern s32 D_cinematic_overlay_800B1EA0[];
extern s32 D_cinematic_overlay_800B1EE0;
extern s32 D_cinematic_overlay_800B1EE4;
extern OSId D_main_bss_80138920;

void initCutsceneAudioChannels(struct cuts_file_constant *arg0) {
    struct cuts_0058_flags *e;
    u32 id;
    u32 r;
    u16 m;
    u16 k;
    u16 ret;
    u16 key;
    u32 i;
    u32 j;

    D_cinematic_overlay_800B1EE4 = 0;
    D_cinematic_overlay_800B1EE0 = 0;
    for (i = 0; i < ((struct cuts_file_flags *)arg0)->unk0058_active_count; i++) {
        if (((struct cuts_file_flags *)arg0)->unk0058[i].sub_type == 1) {
            ((struct cuts_file_flags *)arg0)->unk0058[i].unk08.w = ((struct cuts_file_flags *)arg0)->unk0058[i].unk08.h.lo;
        }
    }
    for (i = 0; i < ((struct cuts_file_flags *)arg0)->unk0058_active_count; i++) {
        e = &((struct cuts_file_flags *)arg0)->unk0058[i];
        if (e->sub_type != 1) {
            continue;
        }
        if (!(e->unk08.w & 0x10000)) {
            id = gCutsceneIdMappingTable[e->unk08.w & 0xFFFF].unk0;
            r = 0xFFFF;
            for (m = 0; m < 0x5E; m++) {
                if (gCutsceneIdMappingTable[m].unk0 == id) {
                    r = gCutsceneIdMappingTable[m].unk2;
                    break;
                }
            }
            id = (u16)r;
            parseLoadedSndSection(id);
            D_cinematic_overlay_800B1EE0++;
            for (j = i + 1; j < ((struct cuts_file_flags *)arg0)->unk0058_active_count; j++) {
                if (((struct cuts_file_flags *)arg0)->unk0058[j].sub_type == 1) {
                    ret = 0xFFFF;
                    key = gCutsceneIdMappingTable[((struct cuts_file_flags *)arg0)->unk0058[j].unk08.h.lo].unk0;
                    for (k = 0; k < 0x5E; k++) {
                        if (gCutsceneIdMappingTable[k].unk0 == key) {
                            ret = gCutsceneIdMappingTable[k].unk2;
                            break;
                        }
                    }
                    // Permuter: reusing r for the comparison result fixes the a0/a1 choice in the first lookup.
                    r = ret == id;
                    if (r) {
                        ((struct cuts_file_flags *)arg0)->unk0058[j].unk08.w |= 0x10000;
                    }
                }
            }
        }
        if (!(e->unk08.w & 0x20000)) {
            id = gCutsceneIdMappingTable[e->unk08.w & 0xFFFF].unk0;
            loadSongAssetByName(D_main_bss_80138920, id);
            D_cinematic_overlay_800B1EA0[D_cinematic_overlay_800B1EE4++] = id;
            for (j = i + 1; j < ((struct cuts_file_flags *)arg0)->unk0058_active_count; j++) {
                if (((struct cuts_file_flags *)arg0)->unk0058[j].sub_type == 1) {
                    if ((((struct cuts_file_flags *)arg0)->unk0058[j].unk08.w & 0xFFFF) == e->unk08.h.lo) {
                        ((struct cuts_file_flags *)arg0)->unk0058[j].unk08.w |= 0x20000;
                    }
                }
            }
        }
    }
    playSimpleAudioCmd(0x7B, 0xFA, 0xFE);
    playSimpleAudioCmd(0x7F, 0xFA, 0xFD);
    for (i = 0; i < ((struct cuts_file_flags *)arg0)->unk0058_active_count; i++) {
        if (((struct cuts_file_flags *)arg0)->unk0058[i].sub_type == 1) {
            ((struct cuts_file_flags *)arg0)->unk0058[i].unk08.w = ((struct cuts_file_flags *)arg0)->unk0058[i].unk08.h.lo;
        }
    }
}

typedef struct {
    Mat4x3 m;
} Mat4x3Box;

struct CutsceneHobNode {
    u8 pad00[0x8];
    struct CutsceneHobNode *next; /* 0x08 */
    u8 pad0C[0x10];
    Mat4x3 mtx;                   /* 0x1C */
};

void initCutsceneScene(struct cuts_file_constant *arg0) {
    f32 (*chain[8])[3];
    Mat4x3Box tmp;
    struct CutsceneHobNode *node;
    s16 n;
    s16 k;
    s16 i;
    f32 (**p)[3];

    for (i = 0; i < arg0->unk13D8_active_count; i++) {
        if (!((u8)arg0->unk13D8[i].flags & 0x80)) {
            gCutsceneEntries[i].unk070[0] = 0.0f;
            gCutsceneEntries[i].unk070[1] = 0.0f;
            gCutsceneEntries[i].unk070[2] = 0.0f;
            clearVec4QuadStruct(gCutsceneEntries[i].unk088);
        } else {
            node = (struct CutsceneHobNode *)((u8 *)gCutsceneEntries[i].unk050 + 0xC);
            n = 0;
            chain[0] = node->mtx;
            p = chain;
            while (node->next != NULL) {
                node = node->next;
                n++;
                /* integer arithmetic through p keeps loop.c from hoisting &chain[0] */
                *(f32 (**)[3])((s32)p + (n << 2)) = node->mtx;
            }
            clearVec4QuadStruct(gCutsceneEntries[i].unk088);
            for (k = n; k >= 0; k--) {
                tmp = *(Mat4x3Box *)gCutsceneEntries[i].unk088;
                mat3x4Multiply(tmp.m, chain[k], gCutsceneEntries[i].unk088);
            }
            gCutsceneEntries[i].unk070[0] = gCutsceneEntries[i].unk088[3][0];
            gCutsceneEntries[i].unk070[1] = gCutsceneEntries[i].unk088[3][1];
            gCutsceneEntries[i].unk070[2] = gCutsceneEntries[i].unk088[3][2];
        }
    }
}

struct CinematicViewSetup {
    s32 unk00; /* 0x00 */
    s32 unk04; /* 0x04 */
    s32 unk08; /* 0x08 */
    s32 unk0C; /* 0x0C */
    s32 unk10; /* 0x10 */
    s32 unk14; /* 0x14 */
    s32 unk18; /* 0x18 */
    s32 unk1C; /* 0x1C */
    f32 unk20; /* 0x20 */
    f32 unk24; /* 0x24 */
    f32 unk28; /* 0x28 */
};

struct CinematicVideoMode {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 unk6;
};

extern u8 D_cinematic_overlay_800B0960[];
extern s32 D_main_bss_80137CFC;
extern u16 D_cinematic_overlay_800B09B2;
extern u16 D_cinematic_overlay_800B09B4;
extern u16 D_cinematic_overlay_800B09B6;
extern u16 D_cinematic_overlay_800B09B8;
extern struct CinematicVideoMode D_800B072C[][20];
void runVideoFrameTick(struct game_config_0x10 *, struct game_config_0x2C *, struct game_config_0x1C *);
s32 findManifestEntryByName(char *);
void clearSceneBssRegion(u8);
void allocAllInitialNpcSlots(void);
void loadGameOrFrontTxtFile(u8 *);
void initVoiceSubtitleSystem(void);
void setSubtitleOverlayScreenPos(s16, s16);

void initSceneForMission(struct CinematicViewSetup *arg0, u8 arg1, u8 arg2) {
    struct CinematicVideoMode *mode;
    u32 h8;
    u32 h4;
    u8 *table;

    zmemcpy(D_cinematic_overlay_800B0960, (u8 *)&gBootConfig, 0x50);
    D_cinematic_overlay_800B09B2 = 0x280;
    D_cinematic_overlay_800B09B4 = 0xAA;
    D_cinematic_overlay_800B09B8 = 0x23;
    if (arg1 == 0x13) {
        D_cinematic_overlay_800B09B4 = 0xE0;
        D_cinematic_overlay_800B09B8 = 8;
    }
    if (gGameSettings.unlockAndSettingsFlags[1] & 1) {
        D_cinematic_overlay_800B09B4 = 0x154;
        D_cinematic_overlay_800B09B8 *= 2;
    }
    gBootConfig.unk10.unk6 = 0x10;
    gBootConfig.unk1C.unk04 = 0x10;
    gBootConfig.unk1C.unk05 = 0xE;
    gBootConfig.unk1C.unk06 = 7;
    gBootConfig.unk1C.unk00 = 0x5622;
    gBootConfig.unk10.unk2 = 0x280;
    gBootConfig.unk10.unk8 = 2;
    h8 = D_cinematic_overlay_800B09B8;
    h4 = D_cinematic_overlay_800B09B4;
    gBootConfig.unk2C.unk14 = h8;
    gBootConfig.unk2C.unk16 = h8;
    gBootConfig.unk10.unk4 = h4;
    table = (u8 *)D_800B072C;
    D_cinematic_overlay_800B09B6 = h4 + h8 * 2;
    // needed to match: table base in its own variable, offset summed as arg1 * 8 + arg2 * 160
    mode = (struct CinematicVideoMode *)(table + (arg1 * 8 + arg2 * 160));
    gBootConfig.unk2C.unk18 = (D_cinematic_overlay_800B09B6 > 240) << 6;
    gBootConfig.unk2C.unk08 = mode->unk6 << 10;
    gBootConfig.unk2C.unk0C = mode->unk2 << 10;
    gBootConfig.unk2C.unk04 = mode->unk4 << 10;
    gBootConfig.unk2C.unk12 = mode->unk0;
    if (gGameSettings.unk23 != 0) {
        gBootConfig.unk2C.unk08 += 0x20000;
        gBootConfig.unk2C.unk0C += 0x80000;
        do {
            gBootConfig.unk2C.unk12 = 0x800;
            gBootConfig.unk2C.unk10 = 0x800;
            gBootConfig.unk2C.unk04 += 0x20000;
            gBootConfig.unk1C.unk0C |= 0x40000;
        } while (0);
    }
    runVideoFrameTick(&gBootConfig.unk10, &gBootConfig.unk2C, &gBootConfig.unk1C);
    D_main_bss_80137CFC = findManifestEntryByName("data");
    clearSceneBssRegion(2);
    initNpcSlotList();
    allocNpcContextArrays();
    allocAllInitialNpcSlots();
    loadSndFiles();
    loadGameOrFrontTxtFile("game_TXT");
    initVoiceSubtitleSystem();
    setSubtitleOverlayScreenPos(0, -4);
    arg0->unk04 = 0;
    arg0->unk08 = 0;
    arg0->unk0C = 0;
    arg0->unk10 = D_cinematic_overlay_800B09B2;
    arg0->unk14 = D_cinematic_overlay_800B09B4;
    arg0->unk18 = D_cinematic_overlay_800B09B2 >> 1;
    arg0->unk1C = D_cinematic_overlay_800B09B4 >> 1;
    arg0->unk20 = 65.0f;
    arg0->unk24 = 0.1171875f;
    arg0->unk28 = 93.75f;
    selectRenderPresetByIndex(1);
    D_cinematic_overlay_800B0AFC = allocateSlotTable(4);
    D_cinematic_overlay_800B0B00 = allocateSlotTable(4);
}

extern struct CinematicVec3 D_cinematic_overlay_800B1A40;
extern u8 D_cinematic_overlay_800B1A50[];

void emit3DSoundsForActiveNpcs(struct cuts_file_constant *arg0, Mat4x3 arg1) {
    struct CinematicVec3 pos;
    Vec3f up;
    Vec3f fwd;
    u8 state[12];
    u32 i;

    rs_memset(state, 0, sizeof(state));
    for (i = 0; i < arg0->unk13D8_active_count; i++) {
        if (!(gCutsceneEntries[i].unk003 & 2)) {
            continue;
        }
        gCutsceneEntries[i].unk0BC[0x44] = 0;
        switch (gCutsceneEntries[i].unk002) {
            case 0:
                play3DSoundEvent((struct Unk3DAudioNode *)gCutsceneEntries[i].unk0BC, (struct Unk3DVecCopy *)gCutsceneEntries[i].unk070, (struct Unk3DVecCopy *)state, 10.0f, 0.3f, 15, 15, 120, 0);
                gCutsceneEntries[i].unk0BC[0x44] = 90;
                break;
            case 4:
                play3DSoundEvent((struct Unk3DAudioNode *)gCutsceneEntries[i].unk0BC, (struct Unk3DVecCopy *)gCutsceneEntries[i].unk070, (struct Unk3DVecCopy *)state, 10.0f, 0.0f, 15, 19, 120, 0);
                gCutsceneEntries[i].unk0BC[0x44] = 90;
                break;
            case 1:
                play3DSoundEvent((struct Unk3DAudioNode *)gCutsceneEntries[i].unk0BC, (struct Unk3DVecCopy *)gCutsceneEntries[i].unk070, (struct Unk3DVecCopy *)state, 10.0f, 0.3f, 15, 18, 120, 0);
                gCutsceneEntries[i].unk0BC[0x44] = 100;
                break;
            case 2:
                play3DSoundEvent((struct Unk3DAudioNode *)gCutsceneEntries[i].unk0BC, (struct Unk3DVecCopy *)gCutsceneEntries[i].unk070, (struct Unk3DVecCopy *)state, 10.0f, 0.5f, 15, 14, 120, 0);
                gCutsceneEntries[i].unk0BC[0x44] = 100;
                break;
            case 3:
                play3DSoundEvent((struct Unk3DAudioNode *)gCutsceneEntries[i].unk0BC, (struct Unk3DVecCopy *)gCutsceneEntries[i].unk070, (struct Unk3DVecCopy *)state, 10.0f, 0.3f, 15, 17, 120, 0);
                gCutsceneEntries[i].unk0BC[0x44] = 100;
                break;
            case 5:
                play3DSoundEvent((struct Unk3DAudioNode *)gCutsceneEntries[i].unk0BC, (struct Unk3DVecCopy *)gCutsceneEntries[i].unk070, (struct Unk3DVecCopy *)state, 12.0f, 0.6f, 15, 46, 120, 0);
                gCutsceneEntries[i].unk0BC[0x44] = 120;
                break;
            case 6:
                play3DSoundEvent((struct Unk3DAudioNode *)gCutsceneEntries[i].unk0BC, (struct Unk3DVecCopy *)gCutsceneEntries[i].unk070, (struct Unk3DVecCopy *)state, 10.0f, 0.7f, 15, 111, 90, 0);
                gCutsceneEntries[i].unk0BC[0x44] = 110;
                break;
            case 7:
            case 8:
            case 9:
            case 10:
                play3DSoundEventVariant(gCutsceneEntries[i].unk0BC, gCutsceneEntries[i].unk070, state, 21.0f, 0.6f, 15, 7, 1, 127, 40);
                gCutsceneEntries[i].unk0BC[0x44] = 127;
                break;
            case 15:
            case 16:
            case 17:
                play3DSoundEventVariant(gCutsceneEntries[i].unk0BC, gCutsceneEntries[i].unk070, state, 10.0f, 0.4f, 15, 57, 1, 90, 40);
                gCutsceneEntries[i].unk0BC[0x44] = 120;
                break;
            case 14:
                play3DSoundEventVariant(gCutsceneEntries[i].unk0BC, gCutsceneEntries[i].unk070, state, 34.0f, 0.8f, 15, 56, 1, 127, 80);
                gCutsceneEntries[i].unk0BC[0x44] = 127;
                break;
        }
    }
    pos.x = arg1[3][0];
    pos.y = arg1[3][1];
    pos.z = arg1[3][2];
    up[0] = arg1[0][2];
    up[1] = arg1[1][2];
    up[2] = arg1[2][2];
    fwd[0] = -arg1[0][1];
    fwd[1] = -arg1[1][1];
    fwd[2] = -arg1[2][1];
    register3DAudioListenerNode(D_cinematic_overlay_800B1A50, &pos.x, up, up, fwd, 2.0f, 2.0f, 50.0f, 1, 0x7F);
    D_cinematic_overlay_800B1A40 = pos;
}

extern struct CinematicVec3 D_cinematic_overlay_800B1A40;
extern u8 D_cinematic_overlay_800B1A50[];

void updatePositionalAudioSource(struct cuts_file_constant *arg0, Mat4x3 arg1, f32 dt) {
    struct CinematicVec3 pos;
    Vec3f up;
    Vec3f fwd;
    Vec3f vel;
    Vec3f rel;
    f32 len;
    f32 scale;
    f32 vol;
    u16 i;
    f32 *cur;
    f32 *prev;

    pos.x = arg1[3][0];
    pos.y = arg1[3][1];
    pos.z = arg1[3][2];
    if (dt > 0.0f) {
        vel[0] = (pos.x - D_cinematic_overlay_800B1A40.x) / dt;
        vel[1] = (pos.y - D_cinematic_overlay_800B1A40.y) / dt;
        vel[2] = (pos.z - D_cinematic_overlay_800B1A40.z) / dt;
    } else {
        vel[0] = 0.0f;
        vel[1] = 0.0f;
        vel[2] = 0.0f;
    }
    D_cinematic_overlay_800B1A40 = pos;
    len = vec3Length(vel);
    if (len > 50.0f) {
        scale = 50.0f / (len * 1.5f);
        vel[0] *= scale;
        vel[1] *= scale;
        vel[2] *= scale;
    }
    up[0] = arg1[0][2];
    up[1] = arg1[1][2];
    up[2] = arg1[2][2];
    fwd[0] = -arg1[0][1];
    fwd[1] = -arg1[1][1];
    fwd[2] = -arg1[2][1];
    setMusyX3DProperties(D_cinematic_overlay_800B1A50, &pos.x, vel, up, fwd, 0x7F);
    for (i = 0; i < arg0->unk13D8_active_count; i++) {
        if (gCutsceneEntries[i].unk003 & 2) {
            if (gCutsceneEntries[i].unk000 != 1) {
                vol = gCutsceneEntries[i].unk0BC[0x44];
            } else {
                vol = 0.0f;
            }
            rel[0] = gCutsceneEntries[i].unk070[0] - gCutsceneEntries[i].unk07C[0];
            cur = gCutsceneEntries[i].unk070;
            prev = gCutsceneEntries[i].unk07C;
            rel[1] = cur[1] - prev[1];
            rel[2] = cur[2] - prev[2];
            if (dt > 0.0f) {
                rel[0] *= 1.0f / dt;
                rel[1] *= 1.0f / dt;
                rel[2] *= 1.0f / dt;
            }
            updateActive3DAudioSource(gCutsceneEntries[i].unk0BC, cur, rel, vol);
            *(struct CinematicVec3 *)gCutsceneEntries[i].unk07C = *(struct CinematicVec3 *)gCutsceneEntries[i].unk070;
        }
    }
}

struct cuts_0058_alt {
    u32 sub_type; /* 0x00 */
    u32 unk04;    /* 0x04 */
    u16 unk08;    /* 0x08 */
    u16 unk0A;    /* 0x0A */
    u32 unk0C;    /* 0x0C */
    u32 unk10;    /* 0x10 */
    u32 unk14;    /* 0x14 */
}; // size = 0x18

struct cuts_file_alt {
    u8 pad0000[0x58];
    struct cuts_0058_alt unk0058[200];
};

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", D_cinematic_overlay_800A54A8);

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", D_cinematic_overlay_800A54B4);

extern char D_cinematic_overlay_800A54A8[];
extern char D_cinematic_overlay_800A54B4[];
u8 *lookupHmtMaterialByName(void *, char *, s32 *);
void composeInterpolatedNodeMatricesAlt(u8 *, u8 *, s32, s32, f32);

void applyCutsceneSlotMaterialOverrides(void) {
    s32 sp18;
    s32 sp1C;
    f32 t;
    u8 *matA;
    u16 i;
    u16 idx;

    for (i = 0; i < gCurrentCutsceneFile->unk0058_active_count; i++) {
#define ACT ((struct cuts_file_alt *)gCurrentCutsceneFile)->unk0058[i]
        if (ACT.sub_type == 0xB && ACT.unk04 == 0 && ACT.unk10 == 0) {
            idx = ACT.unk0A;
            switch (gCutsceneEntries[idx].unk002) {
                case 2:
                case 15:
                case 16:
                    t = ACT.unk0C;
                    matA = lookupHmtMaterialByName(gCutsceneEntries[idx].unk050, D_cinematic_overlay_800A54A8, &sp18);
                    composeInterpolatedNodeMatricesAlt(matA,
                        lookupHmtMaterialByName(gCutsceneEntries[idx].unk050, D_cinematic_overlay_800A54B4, &sp1C),
                        sp18, sp1C, t);
                    break;
            }
        }
    }
}

struct UnkCutsceneActionSlot {
    f32 unk00;
    f32 unk04;
    f32 unk08;
    f32 unk0C;
    u16 unk10;
    u8 unk12;
    u8 pad13;
};

extern struct UnkCutsceneActionSlot D_cinematic_overlay_800B0BC0[];

void tickCutsceneActionSlots(f32 arg0) {
    s32 sp18;
    s32 sp1C;
    f32 t;
    f32 value;
    u8 *matA;
    struct UnkCutsceneActionSlot *slot;
    u16 type;
    u16 i;

    for (i = 0; i < 16; i++) {
        if (D_cinematic_overlay_800B0BC0[i].unk12 == 0) {
            continue;
        }
        slot = &D_cinematic_overlay_800B0BC0[i];
        type = gCutsceneEntries[slot->unk10].unk002;
        t = (arg0 - slot->unk08) / (slot->unk0C - slot->unk08);
        if (t > 1.0f) {
            t = 1.0f;
            slot->unk12 = 0;
            slot->unk00 = slot->unk04;
        } else if (t < 0.0f) {
            t = 0.0f;
        }
        t = quadraticEaseInOut(t);
        switch (type) {
            case 2:
            case 15:
            case 16:
                value = (slot->unk04 - slot->unk00) * t + slot->unk00;
                matA = lookupHmtMaterialByName(gCutsceneEntries[slot->unk10].unk050, D_cinematic_overlay_800A54A8, &sp18);
                composeInterpolatedNodeMatricesAlt(matA,
                    lookupHmtMaterialByName(gCutsceneEntries[slot->unk10].unk050, D_cinematic_overlay_800A54B4, &sp1C),
                    sp18, sp1C, value);
                break;
            default:
                slot->unk12 = 0;
                break;
        }
    }
}

extern u16 D_cinematic_overlay_800B0B24;
extern u8 D_cinematic_overlay_800B0B1F;
void spawnNpcBurstAlongSegment(u8, u8, f32 *, f32 *);

s32 applyNamedEffectParameterDefault(char *name, char *out, s32 arg2, u8 arg3) {
    Vec3f vec;
    u8 found = 0;
    u8 special = 0;
    u8 spawn;

    if (D_cinematic_overlay_800B0B24 != 0) {
        if (rs_strcmp((u8 *)"i_gtu_hi", (u8 *)name) == 0) {
            if (out != NULL) {
                strcpy(out, "i_gtu_hi_dst");
            }
            found = 1;
        }
        if (rs_strcmp((u8 *)"i_mtu_hi", (u8 *)name) == 0) {
            if (out != NULL) {
                strcpy(out, "i_gtu_hi_dst");
            }
            found = 1;
        }
        if (rs_strcmp((u8 *)"megaturret", (u8 *)name) == 0) {
            if (out != NULL) {
                strcpy(out, "megaturdst");
            }
            found = 1;
        }
        if (rs_strcmp((u8 *)"r_tur_hi", (u8 *)name) == 0) {
            if (out != NULL) {
                strcpy(out, "r_tur_dst");
            }
            found = 1;
        }
        if (rs_strcmp((u8 *)"b_ttu_hi", (u8 *)name) == 0) {
            if (out != NULL) {
                strcpy(out, "b_ttu_dst");
            }
            found = 1;
        }
        if (gGameSettings.currentLevel == 7 && !found) {
            switch (arg3) {
                case 1:
                    if (out != NULL) {
                        strcpy(out, "bld_a_dst");
                    }
                    found = special = 1;
                    break;
                case 2:
                    if (out != NULL) {
                        strcpy(out, "bld_b_dst");
                    }
                    found = special = 1;
                    break;
                case 3:
                    if (out != NULL) {
                        strcpy(out, "bld_c_dst");
                    }
                    found = special = 1;
                    break;
                case 4:
                    if (out != NULL) {
                        strcpy(out, "fueltnk_dst");
                    }
                    found = special = 1;
                    break;
            }
        }
    }
    spawn = 1;
    if (special) {
        spawn = (++D_cinematic_overlay_800B0B1F & 1) ^ 1;
    }
    if (found) {
        if (arg2 != 0 && spawn) {
            vec[0] = 0.3f;
            vec[1] = 1.0f;
            vec[2] = 0.2f;
            scaleVec3ByRandomRange(vec, 0.8f, 1.5f);
            spawnNpcBurstAlongSegment(0, 5, (f32 *)arg2, vec);
        }
    }
    return found;
}

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", D_cinematic_overlay_800A5578);

INCLUDE_RODATA("asm/nonmatchings/cinematic_overlay/1381D0", D_cinematic_overlay_800A5594);

// Message sent through slotDispatcherIter(idx, 5, &msg) to the building NPC that is being blown up.
struct CutsceneDebrisMsg {
    u16 unk00;                   /* 0x00 */
    u16 unk02;                   /* 0x02 */
    u16 unk04;                   /* 0x04 */
    u16 unk06;                   /* 0x06 */
    struct CinematicVec3 *posp;  /* 0x08 */
    s32 unk0C;                   /* 0x0C */
    struct CinematicVec3 pos;    /* 0x10 */
    struct CinematicVec3 dir;    /* 0x1C */
    s32 unk28;                   /* 0x28 */
    f32 unk2C;                   /* 0x2C */
    f32 unk30;                   /* 0x30 */
    char *name;                  /* 0x34 */
}; // size 0x38

struct CutsceneDebrisRadius {
    u8 pad00[0x48];
    f32 unk48; /* 0x48 */
};

struct CutsceneDebrisScale {
    u8 pad00[0x28];
    f32 unk28; /* 0x28 */
};

// The object of an NPC context (ctx->unk04) for the building NPCs searched by name here.
struct CutsceneDebrisObj {
    f32 x;                               /* 0x00 */
    f32 y;                               /* 0x04 */
    f32 z;                               /* 0x08 */
    u8 pad0C[0x30 - 0x0C];
    struct CutsceneDebrisRadius **unk30; /* 0x30 */
    struct CutsceneDebrisScale *unk34;   /* 0x34 */
};

// ctx->unk0C: the NPC's model, whose first word is its name.
struct CutsceneDebrisModel {
    char *name; /* 0x00 */
};

// arg1 is passed unextended (li a1,0xFFFF): this caller saw a wider type than the s16 in main/738F0.c.
u16 spawnEffectNpcWithRampedScaleExt(s32 arg0, u16 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6,
                                     f32 arg7, f32 arg8, f32 arg9);
extern u16 D_main_bss_8013957C;

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }
static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

static inline struct D_80130BB8_type *findCutsceneNpcByName(char *name, struct findActiveNpcInSlotChain_arg1 *iter,
                                                            u16 *out) {
    s32 idx;
    struct D_80130BB8_type *ctx;

    for (idx = findActiveNpcInSlotChain(D_main_bss_8013957C, iter); (idx & 0xFFFF) != 0xFFFF;
         idx = revalidateNpcSlotIterator(iter)) {
        ctx = getNpcContextByIndex(idx);
        if (ctx != NULL && ctx->unk0C != 0 &&
            rs_strcmp((u8 *)name, (u8 *)((struct CutsceneDebrisModel *)ctx->unk0C)->name) == 0) {
            if (out != NULL) {
                *out = idx;
            }
            return ctx;
        }
    }
    return NULL;
}

#define DEBRIS_SPOS() (*(struct CinematicVec3 *)gCutsceneEntries[36].unk070)

void spawnCutsceneDebrisField(struct cuts_0058_type *e) {
    struct rgba col;
    Vec3f v30;
    Vec3f v40;
    struct CutsceneDebrisMsg p;
    struct CinematicVec3 pos;
    struct D_cinematic_overlay_800B0D00_type s;
    struct findActiveNpcInSlotChain_arg1 iter;
    struct D_cinematic_overlay_800B0D00_type s2;
    Vec3f v100;
    u16 idx;
    struct D_80130BB8_type *ctx;
    struct CutsceneDebrisObj *o;
    f32 r;
    f32 c;
    f32 a;
    f32 b;
    u16 i;

    col = D_cinematic_overlay_800A52FC;
    p.unk00 = 0xFFFF;
    p.unk02 = 0xFFFF;
    p.unk04 = 7;
    p.unk06 = 10000;
    p.posp = &p.pos;
    p.unk28 = 0;
    p.name = NULL;
    p.dir.x = 0.0f;
    p.dir.z = 0;
    p.unk2C = 2.0f;
    p.unk30 = 10.0f;
    p.dir.y = 1.0f;
    switch (e->unk08) {
        case 0:
            ctx = findCutsceneNpcByName("b_fac_hi", &iter, NULL);
            if (ctx != NULL) {
                o = (struct CutsceneDebrisObj *)ctx->unk04;
                s2.unk00 = 1;
                r = sqrtfAsm((*o->unk30)->unk48) * 0.25f;
                s2.unk20 = 6.0f;
                s2.unk1C = r;
                s2.unk04[0] = o->x;
                s2.unk04[1] = o->y - r * 0.5f * o->unk34->unk28;
                s2.unk04[2] = o->z;
                s2.unk24 = 6.0f;
                s2.unk02 = 3;
                s2.unk10[1] = 5.0f;
                s2.unk10[0] = 4.0f;
                s2.unk10[2] = 4.0f;
                insertCutsceneSlot(&s2);
            }
            break;
        case 1:
            ctx = findCutsceneNpcByName("b_fac_hi", &iter, &idx);
            if (ctx != NULL) {
                p.pos = *(struct CinematicVec3 *)ctx->unk08;
                p.pos.y -= 3.0f;
                spawnOrientedNpc(0, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 15.0f, 1.5f, 0.7f);
                spawnOrientedNpc(0, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 14.0f, 1.5f, 1.4f);
                spawnOrientedNpc(0, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 13.0f, 1.5f, 2.1f);
                spawnOrientedNpc(2, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 12.0f, 0.75f,
                                 0.25f);
                slotDispatcherIter(idx, 5, (UNIDENTIFIED_TYPE *)&p);
            }
        case 3:
            ctx = findCutsceneNpcByName("b_pwrtran_hi", &iter, &idx);
            if (ctx != NULL) {
                p.pos = *(struct CinematicVec3 *)ctx->unk08;
                p.name = "cb_trns8";
                p.pos.y -= 6.0f;
                spawnOrientedNpc(0, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 15.0f, 1.5f, 0.7f);
                spawnOrientedNpc(0, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 14.0f, 1.5f, 1.4f);
                spawnOrientedNpc(0, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 13.0f, 1.5f, 2.1f);
                for (i = 0; i < 12; i++) {
                    composeRandomRotationMatrix(v30, v40, 1.5f, 120, 0, 0);
                    v30[0] = p.pos.x + v30[0];
                    v30[1] = p.pos.y + v30[1];
                    v30[2] = p.pos.z + v30[2];
                    scaleVec3ByRandomRange(v40, 2.0f, 4.0f);
                    a = fabsfAsm(((rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f;
                    b = (fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.0078125f) + 1.0f) * 3.0f + 6.0f;
                    c = (fabsfAsm(((rand() & 0x7F) - 64.0f) / 320.0f) + 0.6f) * 1.5f;
                    spawnDebris1Npc((s32)v30, (s32)v40, a, b, c);
                }
                slotDispatcherIter(idx, 5, (UNIDENTIFIED_TYPE *)&p);
            }
        case 4:
            ctx = findCutsceneNpcByName("b_20sb_hi", &iter, &idx);
            if (ctx != NULL) {
                p.pos = *(struct CinematicVec3 *)ctx->unk08;
                p.pos.y -= 7.0f;
                spawnOrientedNpc(0, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 15.0f, 1.5f, 0.7f);
                spawnOrientedNpc(0, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 14.0f, 1.5f, 1.4f);
                spawnOrientedNpc(0, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 13.0f, 1.5f, 2.1f);
                spawnOrientedNpc(2, (struct UnkVec3 *)&p.pos, (struct UnkVec3 *)&p.dir, (s32)&col, 0.5f, 8.0f, 0.75f,
                                 0.35f);
                slotDispatcherIter(idx, 5, (UNIDENTIFIED_TYPE *)&p);
                v40[0] = 0.0f;
                v40[1] = 1.0f;
                v40[2] = 0.0f;
                v30[0] = -3.2f;
                v30[1] = 4.0f;
                v30[2] = -1.2f;
                v30[0] = p.pos.x + v30[0];
                v30[1] = p.pos.y + v30[1];
                v30[2] = p.pos.z + v30[2];
                spawnNpcBurstAlongSegment(0, 4, v30, v40);
                v30[0] = 2.5f;
                v30[1] = 4.0f;
                v30[2] = -0.8f;
                v30[0] = p.pos.x + v30[0];
                v30[1] = p.pos.y + v30[1];
                v30[2] = p.pos.z + v30[2];
                spawnNpcBurstAlongSegment(0, 4, v30, v40);
                v30[0] = -1.0f;
                v30[1] = 4.0f;
                v30[2] = 1.2f;
                v30[0] = p.pos.x + v30[0];
                v30[1] = p.pos.y + v30[1];
                v30[2] = p.pos.z + v30[2];
                spawnNpcBurstAlongSegment(0, 4, v30, v40);
                v30[0] = 2.8f;
                v30[1] = 4.0f;
                v30[2] = 1.7f;
                v30[0] = p.pos.x + v30[0];
                v30[1] = p.pos.y + v30[1];
                v30[2] = p.pos.z + v30[2];
                spawnNpcBurstAlongSegment(0, 4, v30, v40);
            }
            break;
        case 5:
            pos.x = 191.93f;
            pos.y = 4.04f;
            pos.z = 152.96f;
            pos.x = 47.9825f;
            pos.y = 1.01f;
            pos.z = 38.24f;
            for (i = 0; i < 12; i++) {
                composeRandomRotationMatrix(v100, v40, 2.0f, 25, 96, -2);
                scaleVec3ByRandomRange(v40, 2.0f, 8.0f);
                {
                    f32 a5;
                    f32 b5;

                    a5 = ((rand() & 0x7F) - 64.0f) * 0.125f + 11.0f;
                    b5 = ((rand() & 0x7F) - 64.0f) * 0.00390625f + 1.25f;
                    spawnDebris1Npc((s32)&pos, (s32)v40, a5, b5, ((rand() & 0x7F) - 64.0f) / 320.0f + 0.6f);
                }
            }
            spawnOrientedNpc(2, (struct UnkVec3 *)&pos, (struct UnkVec3 *)v40, (s32)&col, 0.7f, 0.7f * 1.2f, 1.0f, 0.55f);
            spawnOrientedNpc(2, (struct UnkVec3 *)&pos, (struct UnkVec3 *)v40, (s32)&col, 0.5f, 1.05f * 1.2f, 1.0f, 0.5f);
            spawnOrientedNpc(2, (struct UnkVec3 *)&pos, (struct UnkVec3 *)v40, (s32)&col, 0.3f, 1.4f * 1.2f, 1.0f, 0.45f);
            s.unk00 = 2;
            *(struct CinematicVec3 *)s.unk04 = pos;
            s.unk24 = 3.0f;
            insertCutsceneSlot(&s);
            s.unk00 = 1;
            s.unk02 = 1;
            s.unk1C = 1.7f;
            s.unk20 = 0.8f;
            s.unk10[0] = 0.4f;
            s.unk10[1] = 0.4f;
            s.unk10[2] = 0.4f;
            s.unk24 = 1.5f;
            insertCutsceneSlot(&s);
            break;
        case 6:
            pos.x = DEBRIS_SPOS().x - 1.25f;
            pos.y = DEBRIS_SPOS().y;
            pos.z = DEBRIS_SPOS().z + 0.5f;
            *(struct CinematicVec3 *)s.unk04 = pos;
            s.unk24 = 3.5f;
            s.unk10[0] = 0.0f;
            s.unk00 = 3;
            insertCutsceneSlot(&s);
            s.unk00 = 1;
            s.unk02 = 2;
            s.unk20 = 2.0f;
            s.unk1C = 5.0f;
            s.unk10[0] = 9.0f;
            s.unk10[1] = 0.01f;
            s.unk10[2] = 4.5f;
            s.unk24 = 2.5f;
            insertCutsceneSlot(&s);
            s.unk24 = 2.0f;
            s.unk02 = 1;
            s.unk10[0] *= 0.7077f;
            s.unk10[1] *= 0.7077f;
            s.unk10[2] *= 0.7077f;
            insertCutsceneSlot(&s);
            v40[0] = 1.0f;
            v40[1] = 0.1f;
            v40[2] = 0.1f;
            normalize_vector(v40);
            spawnOrientedNpc(0, (struct UnkVec3 *)&pos, (struct UnkVec3 *)v40, (s32)&col, 0.5f, 22.0f, 1.5f, 1.2f);
            spawnOrientedNpc(0, (struct UnkVec3 *)&pos, (struct UnkVec3 *)v40, (s32)&col, 0.5f, 21.0f, 1.5f, 2.4f);
            spawnOrientedNpc(0, (struct UnkVec3 *)&pos, (struct UnkVec3 *)v40, (s32)&col, 0.5f, 20.0f, 1.5f, 3.6f);
            spawnOrientedNpc(0, (struct UnkVec3 *)&pos, (struct UnkVec3 *)v40, (s32)&col, 0.5f, 19.0f, 1.5f, 4.8f);
            break;
        case 7:
            pos.x = DEBRIS_SPOS().x - 1.25f;
            pos.y = DEBRIS_SPOS().y;
            pos.z = DEBRIS_SPOS().z + 0.5f;
            pos.y += 2.9f;
            spawnEffectNpcWithRampedScaleExt((s32)&pos, 0xFFFF, 10.0f, 20.0f, 1.0f, 3.0f, 2.0f, 0.45f, 0.5f, 0.2f);
            pos.y -= 2.9f;
            col.r = 0x8C;
            col.g = 0x1E;
            col.b = 0x1E;
            col.a = 0x40;
            v40[0] = 1.0f;
            v40[1] = 0.1f;
            v40[2] = 0.1f;
            spawnOrientedNpc(1, (struct UnkVec3 *)&pos, (struct UnkVec3 *)v40, (s32)&col, 0.5f, 6.0f, 6.5f, 1.5f);
            spawnOrientedNpc(1, (struct UnkVec3 *)&pos, (struct UnkVec3 *)v40, (s32)&col, 0.5f, 5.0f, 5.0f, 1.0f);
            break;
        case 8:
            s.unk28 = 0;
            s.unk00 = 5;
            s.unk24 = 6.0f;
            s.unk04[0] = 82.5f;
            s.unk04[1] = -1.6f;
            s.unk04[2] = 77.5f;
            s.unk10[0] = 1.6f;
            s.unk10[1] = 0.3f;
            s.unk10[2] = 1.6f;
            insertCutsceneSlot(&s);
            break;
        case 9:
            s.unk28 = 0;
            s.unk00 = 5;
            s.unk24 = 20.0f;
            s.unk04[0] = 144.3f;
            s.unk04[1] = -12.5f;
            s.unk04[2] = 73.0f;
            s.unk10[0] = 1.6f;
            s.unk10[1] = 0.8f;
            s.unk10[2] = 1.6f;
            insertCutsceneSlot(&s);
            break;
    }
}

f32 sinf(f32);

#define MISSILE_HOB_NODE(s) ((struct CutsceneSceneNode *)((u8 *)(s)->unk2C + 0xC))
#define MISSILE_HOB_MTX(s) ((f32 (*)[3])((u8 *)(s)->unk2C + 0x28))
#define RAND_SPREAD() ((f32)(rand() & 0x7F) - 64.0f)

static inline void insertCutsceneSlotInline(struct D_cinematic_overlay_800B0D00_type *arg0) {
    u32 i;

    for (i = 0; i < 0x40; i++) {
        if (D_cinematic_overlay_800B0D00[i].unk00 == 0) {
            zmemcpy(&D_cinematic_overlay_800B0D00[i], arg0, sizeof(struct D_cinematic_overlay_800B0D00_type));
            break;
        }
    }
}

void npcIncomingMissileUpdate(struct CutsceneSceneNode **head, f32 dt) {
    Vec3f spawn;
    Vec3f pos;
    Vec3f dir;
    u8 snd[12];
    struct D_cinematic_overlay_800B0D00_type slot;
    struct rgba col;
    struct D_cinematic_overlay_800B0D00_type *s;
    u32 i;
    u32 j;
    f32 scale;
    f32 spread;
    f32 a;
    f32 b;

    rs_memset(snd, 0, sizeof(snd));
    for (i = 0; i < 0x40; i++) {
        s = &D_cinematic_overlay_800B0D00[i];
        if (s->unk00 != 0) {
            s->unk24 -= dt;
            if (s->unk24 < 0.0f) {
                s->unk24 = 0.0f;
                s->unk00 = 0;
            }
        }
        switch (s->unk00) {
            case 0:
                break;
            case 1:
                if (((s16)rand() % s->unk02) == 0) {
                    spawn[0] = s->unk04[0] + RAND_SPREAD() / (64.0f / s->unk10[0]);
                    spawn[1] = s->unk04[1] + RAND_SPREAD() / (64.0f / s->unk10[1]);
                    spawn[2] = s->unk04[2] + RAND_SPREAD() / (64.0f / s->unk10[2]);
                    spawnNpcType0xAFromTemplate((s32)spawn, s->unk1C + RAND_SPREAD() / (64.0f / s->unk20));
                }
                break;
            case 2:
                for (j = 0, spread = 2.0f; j < 3; j++) {
                    if (rand() & 1) {
                        scale = (s->unk24 > 1.0f) ? 1.0f : s->unk24;
                        composeRandomRotationMatrix(pos, dir, spread, 0x23, 0x60, -2);
                        scaleVec3ByRandomRange(dir, spread, 8.0f);
                        a = RAND_SPREAD() / 12.8f + 14.0f;
                        b = (RAND_SPREAD() * 0.00390625f + 1.25f) * scale;
                        spawnDebris1Npc((s32)s->unk04, (s32)dir, a, b, RAND_SPREAD() / 320.0f + 0.6f);
                    }
                }
                break;
            case 3:
                s->unk10[0] += dt;
                if (s->unk10[0] > 0.075f) {
                    col = D_cinematic_overlay_800A52FC;
                    pos[0] = s->unk04[0];
                    pos[1] = s->unk04[1];
                    pos[2] = s->unk04[2] + RAND_SPREAD() * 0.0078125f * 30.0f;
                    quadraticEaseInOut(s->unk24 / 3.5f);
                    dir[0] = 0.0f;
                    dir[1] = 1.0f;
                    dir[2] = 0.0f;
                    spawnOrientedNpc(2, (struct UnkVec3 *)pos, (struct UnkVec3 *)dir, (s32)&col, 0.5f, 3.0f, 1.0f, 0.35f);
                    for (j = 0; j < 8; j++) {
                        spawn[0] = pos[0] + RAND_SPREAD() / 42.666668f;
                        spawn[1] = pos[1];
                        spawn[2] = pos[2] + RAND_SPREAD() / 25.6f;
                        spawnNpcType0xAFromTemplate((s32)spawn, RAND_SPREAD() / 28.444445f + 4.0f);
                    }
                    s->unk10[0] = 0.0f;
                }
                break;
            case 4:
                switch (s->unk02) {
                    case 0:
                        s->unk2C = walkMeshdef0List("i_missile");
                        s->unk28 = 0.0f;
                        s->unk02 = 1;
                        pos[0] = s->unk04[0];
                        pos[1] = s->unk04[1] + 1.5f;
                        pos[2] = s->unk04[2];
                        if (!(rand() & 1)) {
                            play3DSoundEvent(NULL, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)snd, 24.0f, 0.2f, 0,
                                             !(rand() & 1) ? 0x35 : 0x30, 0x55, 0);
                        }
                        /* fallthrough */
                    case 1:
                        s->unk28 += dt * 1.1f;
                        pos[0] = s->unk04[0];
                        pos[1] = s->unk04[1] + sinf((1.0f - s->unk28) * 1.5707964f) * 1.5f;
                        pos[2] = s->unk04[2];
                        if (s->unk28 > 1.0f) {
                            struct CinematicVec3 down = { 0.0f, -1.0f, 0.0f };

                            spawnNpcBurstAlongSegment(0, 6, s->unk04, &down.x);
                            if (!(rand() & 1)) {
                                play3DSoundEvent(NULL, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)snd, 24.0f, 0.2f,
                                                 0, 0xC, 0x78, 0);
                            }
                            s->unk28 = 0.0f;
                            s->unk02 = 2;
                        } else {
                            initVec4TripletFromArgs(MISSILE_HOB_MTX(s), 0.1f, 0.1f, 0.1f);
                            composeRotationMatrixSlot0(MISSILE_HOB_MTX(s), 90.0f);
                            addVec3At0x24(MISSILE_HOB_MTX(s), pos[0], pos[1], pos[2]);
                            LIST_PUSH(head, MISSILE_HOB_NODE(s));
                        }
                        break;
                    case 2:
                        s->unk28 += 1.0f;
                        if (s->unk28 > 3.0f) {
                            releaseMeshAsset(s->unk2C);
                            s->unk24 = 0.0f;
                        }
                        break;
                }
                break;
            case 5:
                s->unk28 += dt;
                if (s->unk28 > 0.3f) {
                    slot.unk04[0] = s->unk04[0] + RAND_SPREAD() / (64.0f / s->unk10[0]);
                    slot.unk04[1] = s->unk04[1] + RAND_SPREAD() / (64.0f / s->unk10[1]);
                    slot.unk04[2] = s->unk04[2] + RAND_SPREAD() / (64.0f / s->unk10[2]);
                    slot.unk02 = 0;
                    slot.unk28 = 0.0f;
                    slot.unk00 = 4;
                    slot.unk24 = 99.0f;
                    insertCutsceneSlotInline(&slot);
                    s->unk28 = 0.0f;
                }
                break;
        }
    }
}

extern u8 *D_cinematic_overlay_800B1AE0[3];

void buildCutsceneGradientBuffers(void) {
    s8 i;
    s8 j;
    u8 r;
    u8 g;
    u8 b;
    u8 a;

    for (i = 0; i < 3; i++) {
        D_cinematic_overlay_800B1AE0[i] = rs_malloc(0x80, 0x10);
        for (j = 0; j < 0x20; j++) {
            b = 0;
            g = 0;
            r = 0;
            a = 0xFF;
            if (j & 1) {
                switch (i) {
                    case 0:
                        r = g = b = a = ~(j * 7);
                        break;
                    case 1:
                        g = ~(j * 7);
                        break;
                    case 2:
                        r = ~(j * 7);
                        g = r / 3;
                        break;
                }
            } else {
                switch (i) {
                    case 0:
                        r = g = b = a = 0;
                        break;
                    case 1:
                        r = g = b = a = 0;
                        break;
                    case 2:
                        b = a = 0xC8;
                        r = g = 0x50;
                        break;
                }
            }
            D_cinematic_overlay_800B1AE0[i][j * 4 + 0] = r;
            D_cinematic_overlay_800B1AE0[i][j * 4 + 1] = g;
            D_cinematic_overlay_800B1AE0[i][j * 4 + 2] = b;
            D_cinematic_overlay_800B1AE0[i][j * 4 + 3] = a;
        }
    }
}

struct CutsceneBurstTemplate {
    f32 unk00[4];
    f32 unk10;  /* 0x10 */
    f32 unk14;  /* 0x14 */
    f32 unk18;  /* 0x18 */
    f32 unk1C;  /* 0x1C */
    f32 unk20;  /* 0x20 */
    f32 unk24;  /* 0x24 */
    f32 unk28;  /* 0x28 */
    f32 unk2C;  /* 0x2C */
    f32 unk30;  /* 0x30 */
    f32 unk34;  /* 0x34 */
    f32 unk38;  /* 0x38 */
    s16 unk3C;  /* 0x3C */
    s16 unk3E;  /* 0x3E */
    f32 unk40;  /* 0x40 */
    f32 unk44;  /* 0x44 */
    f32 unk48;  /* 0x48 */
    f32 unk4C;  /* 0x4C */
    f32 unk50;  /* 0x50 */
    f32 unk54;  /* 0x54 */
    f32 unk58;  /* 0x58 */
    f32 unk5C;  /* 0x5C */
    s32 unk60;  /* 0x60 */
    void *unk64; /* 0x64 */
    s32 unk68;  /* 0x68 */
    u8 unk6C;   /* 0x6C */
    u8 unk6D;   /* 0x6D */
    s16 unk6E;  /* 0x6E */
    s16 unk70;  /* 0x70 */
    s16 unk72;  /* 0x72 */
    s16 unk74;  /* 0x74 */
    s32 unk78;  /* 0x78 */
    u16 unk7C;  /* 0x7C */
}; // size = 0x80

struct CutsceneBurstChild {
    u8 pad00[0xC];
    s32 unk0C; /* 0x0C */
    f32 unk10; /* 0x10 */
    s32 unk14; /* 0x14 */
    u8 pad18[0x8];
    u8 unk20;  /* 0x20 */
};

extern u8 *D_main_bss_80130C08;
extern s32 D_main_bss_80130C04;
extern u8 D_main_bss_80139870[];
extern struct CutsceneBurstChild D_cinematic_overlay_800B1AF0;
void despawnCutsceneNpcSlot(u8);

INCLUDE_ASM("asm/nonmatchings/cinematic_overlay/1381D0", spawnNpcBurstAlongSegment);

#if 0
// NON_MATCHING: score 48 - 460 insns (was 459: t.unk10 = -m10 directly followed by t.unk10 *= k loses the neg store), float literals now in target .rodata order (the old draft had two pairs swapped, which the score did not show); case 0 and case 3 match; left: neg stores before the in-place mul in the 2/4/5 tail (target keeps neg and product in separate FPRs), m10/m12 load order in case 1, &t/a0 and two store placements in case 6
void spawnNpcBurstAlongSegment(u8 slot, u8 type, f32 *pos, f32 *dir) {
    Mat4x3 m;
    struct CutsceneBurstTemplate t;

    if (pos != NULL && dir != NULL) {
        m[0][0] = pos[0];
        m[0][1] = pos[1];
        m[0][2] = pos[2];
        m[1][0] = dir[0];
        m[1][1] = dir[1];
        m[1][2] = dir[2];
        m[2][0] = 0.0f;
        m[2][1] = 1.0f;
        m[2][2] = 0.0f;
        m[3][0] = 0.0f;
        m[3][1] = 0.0f;
        m[3][2] = 0.0f;
    } else {
        extractOrthonormalFrameFromStruct(m, gCutsceneEntries[slot].unk088);
    }
    initNpcContextFromTransform(&t, m, 0);
    switch (type) {
        case 0:
            t.unk64 = D_main_bss_80130C08 + 0x18;
            t.unk58 = 1.0f;
            t.unk68 = D_main_bss_80130C04;
            t.unk6C = 2;
            t.unk54 = 0.95f;
            t.unk6D = 0x10;
            t.unk40 = 20.0f;
            t.unk70 = 0xC;
            t.unk48 = 2.5f;
            t.unk7C |= 8;
            t.unk38 = 0.01f;
            t.unk10 = -m[1][0];
            t.unk72 = 0x55;
            t.unk3C = 0xF;
            t.unk3E = 0xF;
            t.unk14 = -m[1][1];
            t.unk18 = -m[1][2];
            t.unk14 -= 0.1f;
            break;
        case 1:
            t.unk6C = 2;
            t.unk6D = 0x10;
            t.unk64 = D_main_bss_80130C08 + 0x18;
            t.unk68 = D_main_bss_80130C04;
            t.unk7C |= 8;
            t.unk70 = 0xC;
            t.unk58 = 1.0f;
            t.unk72 = 0x55;
            t.unk38 = 0.01f;
            t.unk3C = 0xF;
            t.unk54 = 0.95f;
            t.unk40 = 20.0f;
            t.unk48 = 2.5f;
            t.unk18 = -m[1][2];
            t.unk14 = -m[1][1];
            t.unk3E = 0xF;
            t.unk10 = -m[1][0];
            t.unk14 -= 0.2;
            t.unk10 *= 3.5f;
            t.unk18 *= 3.5f;
            t.unk14 *= 3.5f;
            break;
        case 2:
            t.unk10 = 0.0f;
            t.unk14 = 0.0f;
            t.unk64 = D_main_bss_80139870;
            t.unk6C = 11;
            t.unk6E = 0x1E00;
            t.unk18 = 0.0f;
            t.unk6D = 0x10;
            t.unk70 = 0x40;
            t.unk68 = D_main_bss_80130C04 + 0x40;
            t.unk14 = -m[1][1];
            t.unk72 = 0x55;
            t.unk58 = 1.0f;
            t.unk54 = 0.8f;
            t.unk10 = -m[1][0];
            t.unk7C |= 0x18;
            t.unk10 *= 1.75f;
            t.unk3E = 0;
            t.unk78 |= 0x09000000;
            t.unk40 = 8.0f;
            t.unk18 = -m[1][2];
            t.unk3C = 0;
            t.unk38 = 0.0f;
            t.unk18 *= 1.75f;
            t.unk14 *= 1.75f;
            t.unk74 = 100;
            t.unk4C = 1.0f;
            break;
        case 4:
            t.unk10 = 0.0f;
            t.unk14 = 0.0f;
            t.unk64 = D_main_bss_80139870;
            t.unk6C = 11;
            t.unk6E = 0x1E00;
            t.unk18 = 0.0f;
            t.unk6D = 0x10;
            t.unk70 = 0x2C0;
            t.unk68 = D_main_bss_80130C04 + 0x40;
            t.unk14 = -m[1][1];
            t.unk72 = 0xB00;
            t.unk58 = 1.0f;
            t.unk54 = 0.8f;
            t.unk10 = -m[1][0];
            t.unk7C |= 0x18;
            t.unk10 *= 1.75f;
            t.unk3E = 0;
            t.unk78 |= 0x09000000;
            t.unk40 = 8.0f;
            t.unk18 = -m[1][2];
            t.unk3C = 0;
            t.unk38 = 0.0f;
            t.unk18 *= 1.75f;
            t.unk14 *= 1.75f;
            t.unk74 = 100;
            t.unk4C = 1.0f;
            break;
        case 5:
            t.unk10 = 0.0f;
            t.unk14 = 0.0f;
            t.unk64 = D_main_bss_80139870;
            t.unk6C = 11;
            t.unk6E = 0x1E00;
            t.unk18 = 0.0f;
            t.unk6D = 0x10;
            t.unk70 = 0x230;
            t.unk68 = D_main_bss_80130C04 + 0x40;
            t.unk14 = -m[1][1];
            t.unk72 = 0x8C0;
            t.unk58 = 1.0f;
            t.unk54 = 0.8f;
            t.unk10 = -m[1][0];
            t.unk7C |= 0x18;
            t.unk10 *= 2.25f;
            t.unk3E = 0;
            t.unk78 |= 0x09000000;
            t.unk40 = 5.0f;
            t.unk18 = -m[1][2];
            t.unk3C = 0;
            t.unk38 = 0.0f;
            t.unk18 *= 2.25f;
            t.unk14 *= 2.25f;
            t.unk74 = 150;
            t.unk4C = 1.0f;
            break;
        case 3:
            t.unk64 = D_main_bss_80139870;
            t.unk6C = 20;
            t.unk70 = 0x40;
            t.unk6E = 0;
            t.unk68 = 0;
            t.unk6D = 0;
            t.unk7C |= 8;
            t.unk10 = 0.0f;
            t.unk58 = 1.0f;
            t.unk14 = 0.0f;
            t.unk18 = 0.0f;
            t.unk54 = 0.8f;
            t.unk78 |= 0x09000000;
            t.unk40 = 8.0f;
            t.unk72 = 0x55;
            t.unk3C = 0;
            t.unk4C = 1.0f;
            t.unk10 = -m[1][0];
            t.unk14 = -m[1][1];
            t.unk10 *= 1.5f;
            t.unk14 -= 0.2;
            t.unk3E = 0;
            t.unk18 = -m[1][2];
            t.unk74 = 100;
            t.unk38 = 0.0f;
            t.unk18 *= 1.5f;
            t.unk14 *= 1.5f;
            break;
        case 6:
            t.unk64 = D_main_bss_80130C08 + 0x20;
            t.unk6C = 1;
            t.unk6E = 0;
            t.unk68 = (s32)D_cinematic_overlay_800B1AE0[(s16)((s16)rand() % 3)];
            D_cinematic_overlay_800B1AF0.unk14 = 0;
            t.unk58 = 1.0f;
            t.unk4C = 3.0f;
            t.unk6D = 0x20;
            t.unk7C |= 8;
            t.unk72 = 1;
            t.unk70 = 0x1E;
            t.unk54 = 0.0f;
            t.unk78 |= 0x09000000;
            t.unk40 = 80.0f;
            t.unk38 = 0.02f;
            t.unk74 = 0x1E;
            t.unk10 = 0.0f;
            t.unk14 = -0.25f;
            t.unk18 = 0.0f;
            t.unk20 = 1.2f;
            t.unk24 = 0.0f;
            t.unk28 = 0.0f;
            t.unk2C = 0.0f;
            t.unk30 = 0.0f;
            t.unk3C = 0x1C;
            t.unk34 = 1.2f;
            t.unk3E = 0x1C;
            D_cinematic_overlay_800B1AF0.unk0C = 0;
            D_cinematic_overlay_800B1AF0.unk20 = 0;
            D_cinematic_overlay_800B1AF0.unk10 = 0.25f;
            attachChildNpcByIndex(spawnRandomBurstNpcVariantWrapper(&t), &D_cinematic_overlay_800B1AF0);
            return;
    }
    if (pos == NULL) {
        if (gCutsceneEntries[slot].unk0B8 != 0xFFFF) {
            despawnCutsceneNpcSlot(slot);
        }
        gCutsceneEntries[slot].unk0B8 = findFreeNpcSlotByKey(0xFFFF, spawnRandomBurstNpcVariantWrapper(&t));
    } else {
        spawnRandomBurstNpcVariantWrapper(&t);
    }
}
#endif

extern u32 strCinPlCraftsVwing[];
extern u32 D_cinematic_overlay_800A518C[];
extern u16 D_cinematic_overlay_800B0B24;

void processCutsceneActions(struct cuts_file_constant *arg0, u8 arg1) {
    u32 slot;
    u32 i;

    for (i = 0; i < ((struct cuts_file_flags *)arg0)->unk0058_active_count; i++) {
        if (((struct cuts_file_flags *)arg0)->unk0058[i].sub_type == 0x15) {
            D_cinematic_overlay_800B0B24 = ((struct cuts_file_flags *)arg0)->unk0058[i].unk08.h.lo;
        }
        if (D_main_bss_80130B38 != 0 && D_cinematic_overlay_800B0B1E == 0) {
            if (((struct cuts_file_flags *)arg0)->unk0058[i].sub_type == 6 && ((struct cuts_file_flags *)arg0)->unk0058[i].unk08.w == 0x1B) {
                ((struct cuts_file_flags *)arg0)->unk0058[i].sub_type = 7;
            }
            if (((struct cuts_file_flags *)arg0)->unk0058[i].sub_type == 0) {
                ((struct cuts_file_flags *)arg0)->unk0058[i].sub_type = 7;
                ((struct cuts_file_flags *)arg0)->unk0058[i].unk08.w = 0x1B;
            }
        }
        if (((struct cuts_file_flags *)arg0)->unk0058[i].sub_type == 0x12) {
            slot = ((struct cuts_file_flags *)arg0)->unk0058[i].unk08.w;
            if (((struct cuts_file_flags *)arg0)->unk0058[i].unk0C != 0 && arg1 == 5) {
                slot = ((struct cuts_file_flags *)arg0)->unk0058[i].unk0C;
                if (slot == 99) {
                    return;
                }
            }
            switch (arg1) {
                case 0:
                    memcpy(arg0->unk13D8[slot].unk00, "pl_crafts/xwing", 16);
                    break;
                case 1:
                    memcpy(arg0->unk13D8[slot].unk00, "pl_crafts/ywing", 16);
                    break;
                case 2:
                    memcpy(arg0->unk13D8[slot].unk00, "pl_crafts/awing", 16);
                    break;
                case 3:
                    memcpy(arg0->unk13D8[slot].unk00, (char *)strCinPlCraftsVwing, 16);
                    break;
                case 4:
                    memcpy(arg0->unk13D8[slot].unk00, "pl_crafts/snowspeeder", 22);
                    break;
                case 5:
                    memcpy(arg0->unk13D8[slot].unk00, "pl_crafts/falcon", 17);
                    break;
                case 6:
                    memcpy(arg0->unk13D8[slot].unk00, "tie_inter", 10);
                    break;
                case 7:
                    memcpy(arg0->unk13D8[slot].unk00, (char *)D_cinematic_overlay_800A518C, 14);
                    break;
                case 8:
                    memcpy(arg0->unk13D8[slot].unk00, "pl_crafts/koelsch", 18);
                    break;
            }
        }
    }
}

extern s32 D_main_bss_80130B50;
extern s32 D_main_bss_80138898;
extern s32 D_main_bss_80138928;

f32 computeCutsceneScreenScale(u32 frame) {
    struct ui_element_mk2 *e;
    f32 w;
    f32 h;
    f32 v;
    f32 ret;
    void *sub;

    e = getCinematicStateSubObject(D_cinematic_overlay_800B0B0C);
    e->width_scale = D_cinematic_overlay_800B09B2 * 0.34f / 240.0f;
    e->height_scale = D_cinematic_overlay_800B09B6 * 0.48f / 240.0f;
    e->flags |= 0x02400001;
    e->xpos = e->width_scale * -256.0f;
    e->ypos = e->height_scale * -48.0f + 5.0f;
    setLookupEntryField5ByKey(D_cinematic_overlay_800B0B00, e, frame >= 996);
    // Permuter: going through a void * temporary here (and only here) fixes the register choice.
    sub = getCinematicStateSubObject(D_cinematic_overlay_800B0B08);
    e = sub;
    e->width_scale = D_cinematic_overlay_800B09B2 * 0.38f / 240.0f;
    e->height_scale = D_cinematic_overlay_800B09B6 * 0.47f / 240.0f;
    e->flags |= 0x02400001;
    e->xpos = e->width_scale * -96.0f;
    e->ypos = e->height_scale * -128.0f;
    setLookupEntryField5ByKey(D_cinematic_overlay_800B0B00, e, frame >= 996);
    e = getCinematicStateSubObject(D_cinematic_overlay_800B0B04);
    e->width_scale = D_cinematic_overlay_800B09B2 * 0.28f / 240.0f;
    e->height_scale = D_cinematic_overlay_800B09B6 * 0.37f / 240.0f;
    e->flags |= 0x02400000;
    e->xpos = e->width_scale * -128.0f;
    e->ypos = e->height_scale * -128.0f;
    setLookupEntryField5ByKey(D_cinematic_overlay_800B0B00, e, frame < 95);
    v = 0.0f;
    if (frame >= 745 && frame < 776) {
        v = ((f32)frame - 745.0f) / 30.0f;
        v = quadraticEaseInOut(1.0f - v) * 255.0f;
        D_main_bss_80136E18[0] = v;
        D_main_bss_80136E18[1] = v;
        D_main_bss_80136E18[2] = v;
    }
    if (frame >= 301 && frame < 320) {
        setGridLayerScrollBounds(19.75f, 19.75f);
    }
    D_cinematic_overlay_800B09B0 = 0;
    ret = 1.0f;
    if (frame < 80) {
        ret = 2.0f;
    }
    if (frame >= 110 && frame < 121) {
        ret = ((f32)frame - 110.0f) / 10.0f + 1.0f;
    }
    if (frame >= 121 && frame < 770) {
        ret = 2.0f;
    }
    if (!(D_main_bss_80130B50 & 1)) {
        if (frame >= 780 && frame < 996) {
            D_main_bss_80138898 |= 0x11;
            D_main_bss_80138928 &= ~0x11;
        } else {
            D_main_bss_80138898 &= ~0x11;
            D_main_bss_80138928 |= 0x11;
        }
    }
    return ret;
}

extern struct rgba D_cinematic_overlay_800B0B34;
extern f32 D_cinematic_overlay_800AF6C0[][3];
extern f32 D_cinematic_overlay_800B0B2C;
f32 sinf(f32);
f32 cosf(f32);
struct EnvMapMesh;
void transformAndNormalizeDirectionByMatrix(struct EnvMapMesh *, Mat4x3, Vec3f, f32);

void tickCutsceneCameraFromTimeline(u32 frame, f32 dt) {
    Vec3f eye;
    struct ui_element_mk2 *e;
    f32 v;

    e = getCinematicStateSubObject(D_cinematic_overlay_800B0B10);
    e->width_scale = D_cinematic_overlay_800B09B2 * 0.8f / 240.0f;
    e->height_scale = D_cinematic_overlay_800B09B6 / 240.0f;
    e->flags |= 0x02400003;
    e->xpos = e->width_scale * -64.0f + 4.0f;
    e->ypos = e->height_scale * -64.0f + 5.0f;
    setLookupEntryField5ByKey(D_cinematic_overlay_800B0B00, e, D_cinematic_overlay_800B0B1E ? frame < 200 : frame < 420);
    v = 1.0f;
    e->rgba.r = 0xFF;
    e->rgba.g = 0xFF;
    e->rgba.b = 0xFF;
    D_cinematic_overlay_800B0B34.r = 0xFF;
    D_cinematic_overlay_800B0B34.g = 0xFF;
    D_cinematic_overlay_800B0B34.b = 0xFF;
    D_cinematic_overlay_800B0B30 = 1.34f;
    if (frame >= 170 && frame <= 200) {
        v = 1.0 - ((f32)frame - 170.0) / 30.0;
    }
    if (frame >= 390 && frame <= 420) {
        v = ((f32)frame - 390.0) / 30.0;
    }
    D_cinematic_overlay_800B0B34.a = (1.0f - v) * 255.0f;
    e->rgba.a = D_cinematic_overlay_800B0B1E ? (u8)(v * 255.0f) : 0xFF;
    if (D_cinematic_overlay_800B0B1E) {
        if ((frame >= 170 && frame <= 200) || (frame >= 390 && frame <= 420)) {
            D_cinematic_overlay_800B0B34.r = D_cinematic_overlay_800AF6C0[D_cinematic_overlay_800B0B1E - 1][0] * 255.0f / 1.7f;
            D_cinematic_overlay_800B0B34.g = D_cinematic_overlay_800AF6C0[D_cinematic_overlay_800B0B1E - 1][1] * 255.0f / 1.7f;
            D_cinematic_overlay_800B0B34.b = D_cinematic_overlay_800AF6C0[D_cinematic_overlay_800B0B1E - 1][2] * 255.0f / 1.7f;
            applyRgbaTintToMeshVertices(gCutsceneEntries[27].unk054, &D_cinematic_overlay_800B0B34);
        }
        if (frame > 170 && frame < 420) {
            eye[0] = cosf(D_cinematic_overlay_800B0B2C * 30.0f * 1.1f * 3.1415927f / 180.0f) * 50.0f;
            eye[1] = sinf(D_cinematic_overlay_800B0B2C * 30.0f * 1.2f * 3.1415927f / 180.0f) * 50.0f;
            eye[2] = sinf(D_cinematic_overlay_800B0B2C * 30.0f * 1.3f * 3.1415927f / 180.0f) * 10.0f;
            transformAndNormalizeDirectionByMatrix((struct EnvMapMesh *)((u8 *)gCutsceneEntries[27].unk054 + 0x58),
                                                   gCutsceneEntries[27].unk088, eye, 0.9f);
        }
    }
    D_cinematic_overlay_800B0B1D = frame < 420;
}

struct EnvMapGroupList {
    u8 pad00[0x8];
    u8 *groups; /* 0x08 */
    s32 count;  /* 0x0C */
};

struct EnvMapMesh {
    u8 pad00[0x20];
    struct EnvMapGroupList *list; /* 0x20 */
    s16 *verts;                   /* 0x24 */
    s16 *normals;                 /* 0x28 */
};

extern u16 D_cinematic_overlay_800B1B20[64];
extern Vec3f D_cinematic_overlay_800B1BA0[64];

void transformAndNormalizeDirectionByMatrix(struct EnvMapMesh *arg0, Mat4x3 mtx, Vec3f eye, f32 scale) {
    s32 i;
    Vec3f tmp;
    Vec3f dir;
    s32 n;
    s32 k;
    u8 *grp;
    u16 *norms;
    u16 *verts;
    u16 *uvs;
    u32 info;
    u16 *cache;
    f32 *nrm;
    s16 *v;
    f32 d;

    for (i = 0; i < 64; i++) {
        D_cinematic_overlay_800B1B20[i] = 0xFFFF;
    }
    n = arg0->list->count;
    grp = arg0->list->groups;
    for (; n > 0; n--) {
        info = ((u32 *)grp)[1];
        norms = (u16 *)(grp + ((info & 0xFC0) >> 4));
        verts = (u16 *)(grp + ((info >> 16) & 0xFC));
        uvs = (u16 *)(grp + (info & 0x3F) * 4);
        if (((u32 *)grp)[0] & 4) {
            k = 2;
            if (((u32 *)grp)[0] & 8) {
                k = 3;
            }
            for (; k >= 0; k--) {
                i = *norms++;
                nrm = D_cinematic_overlay_800B1BA0[i & 0x3F];
                if (D_cinematic_overlay_800B1B20[i & 0x3F] != i) {
                    D_cinematic_overlay_800B1B20[i & 0x3F] = i;
                    v = &arg0->normals[i * 4];
                    tmp[0] = v[0];
                    tmp[1] = v[1];
                    tmp[2] = v[2];
                    rotateVec3ByMat3x3(mtx, tmp, nrm);
                    normalize_vector(nrm);
                }
                v = &arg0->verts[*verts * 4];
                tmp[0] = v[0] * 0.00390625f;
                tmp[1] = v[1] * 0.00390625f;
                tmp[2] = v[2] * 0.00390625f;
                transformVec3ByMat34(mtx, tmp, dir);
                dir[0] -= eye[0];
                dir[1] -= eye[1];
                dir[2] -= eye[2];
                normalize_vector(dir);
                d = 2.0f * (nrm[0] * dir[0] + nrm[1] * dir[1] + nrm[2] * dir[2]);
                dir[0] -= d * nrm[0];
                dir[1] -= d * nrm[1];
                dir[2] -= d * nrm[2];
                verts++;
                uvs[0] = scale * (1.0f - dir[0]) * 4096.0f;
                uvs[1] = scale * (1.0f - dir[2]) * 4096.0f;
                uvs += 2;
            }
        }
        grp += (((u32 *)grp)[1] >> 22) & 0xFC;
    }
}

struct BackdropAsset {
    u16 flags;  /* 0x00 */
    u16 pad02;  /* 0x02 */
    u16 width;  /* 0x04 */
    u16 height; /* 0x06 */
    u8 pad08[4];
    u8 data[1]; /* 0x0C */
};

struct CinematicBackdrop {
    u16 tileW;                     /* 0x00 */
    u16 tileH;                     /* 0x02 */
    u16 depth;                     /* 0x04 */
    u16 pad06;                     /* 0x06 */
    u32 count;                     /* 0x08 */
    struct ui_element_mk2 *elem;   /* 0x0C */
    struct BackdropAsset *asset;   /* 0x10 */
    u16 *ids;                      /* 0x14 */
    u8 slot;                       /* 0x18 */
    u8 pad19[3];
    s32 unk1C;                     /* 0x1C */
    u8 pad20[0x18];
}; // size 0x38

extern u8 D_cinematic_overlay_800AF6E4;
int sprintf(char *, const char *, ...);

struct UnkCinematicFade *loadBackdropAsset(char *name, s32 tileW, s32 tileH, u8 additive) {
    char matName[6];
    char texName[7];
    char path[64];
    struct texture_entry tex;
    struct material_entry mat;
    struct CinematicBackdrop *obj;
    struct ui_element_mk2 *elem;
    u8 *pixels;
    s32 palSize;
    u32 off;
    u32 i;
    u32 j;
    u32 cols;
    u16 flags;
    s32 fmt;
    u16 id;

    obj = rs_malloc(sizeof(struct CinematicBackdrop), 0x10);
    rs_memset(obj, 0, sizeof(struct CinematicBackdrop));
    sprintf(path, "backdrop/%s", name);
    obj->asset = load_asset(path);
    obj->unk1C = 0;
    obj->tileW = tileW;
    obj->tileH = tileH;
    obj->depth = 2;
    obj->slot = D_cinematic_overlay_800AF6E4++;
    palSize = 0x100;
    if ((obj->asset->flags & 0xF) == 0) {
        obj->depth = 1;
        palSize = 0x10;
    }
    if ((obj->asset->flags & 0xF) == 2) {
        obj->depth = 4;
    }
    if ((obj->asset->flags & 0xF) == 3) {
        obj->depth = 8;
    }
    obj->count = (obj->asset->width + obj->tileW - 1) / obj->tileW;
    obj->count *= (obj->asset->height + obj->tileH - 1) / obj->tileH;
    obj->ids = rs_malloc(obj->count * 2, 0x10);
    for (i = 0; i < obj->count; i++) {
        obj->ids[i] = 0xFFFF;
    }
    elem = rs_malloc(0x30, 0x10);
    obj->elem = elem;
    rs_memset(elem, 0, 0x30);
    obj->elem->texture_id_pointer = rs_malloc(obj->count * 2, 0x10);
    memcpy(matName, "P____", sizeof(matName));
    memcpy(texName, "Q_____", sizeof(texName));
    matName[1] = obj->slot + 'A';
    texName[1] = obj->slot + 'A';
    rs_memset((u8 *)&mat, 0, sizeof(mat));
    rs_memset((u8 *)&tex, 0, sizeof(tex));
    rs_strcpy((u8 *)mat.material_name, (u8 *)matName);
    tex.texture_name_offset = texName;
    tex.width = obj->tileW;
    tex.height = obj->tileH;
    tex.one = 1;
    flags = obj->asset->flags;
    if (additive) {
        flags |= 0x2000;
    }
    tex.flags_type = flags;
    tex.plte_offset = obj->asset->data;
    tex.pixel_offsets[0] = rs_malloc(obj->tileW * obj->tileH * obj->depth / 2, 0x10);
    pixels = obj->asset->data + ((obj->asset->flags & 0x8000) ? palSize * 4 : palSize * 3);
    fmt = obj->asset->flags & 0xF;
    if ((u32)(fmt - 4) < 2 || (u16)fmt == 2 || (u16)fmt == 3) {
        pixels = obj->asset->data;
    }
    for (i = 0; i < obj->count; i++) {
        sprintf(mat.material_name + 2, "%03ld", i);
        sprintf(tex.texture_name_offset + 2, "%03ld", i);
        cols = obj->asset->width / obj->tileW;
        off = (i % cols) * obj->tileW;
        off += (i / cols) * obj->tileH * obj->asset->width;
        off *= obj->depth;
        off >>= 1;
        for (j = 0; j < obj->tileH; j++) {
            zmemcpy((u8 *)tex.pixel_offsets[0] + ((j * obj->tileW * obj->depth) >> 1),
                    pixels + (off + ((j * obj->asset->width * obj->depth) >> 1)),
                    obj->tileW * obj->depth / 2);
        }
        id = registerHmtTextureInTable(&mat, &tex, 1);
        obj->ids[i] = elem->texture_id_pointer[i] = id;
    }
    rs_free(tex.pixel_offsets[0]);
    elem->texture_count = obj->asset->width / obj->tileW;
    elem->unknown0A = obj->asset->height / obj->tileH;
    elem->width_scale = 1.0f;
    elem->height_scale = 1.0f;
    elem->rgba.r = 0xFF;
    elem->rgba.g = 0xFF;
    elem->rgba.b = 0xFF;
    elem->rgba.a = 0xFF;
    rs_free(obj->asset);
    obj->asset = NULL;
    return (struct UnkCinematicFade *)obj;
}

struct UnkCinematicFade *initCinematicSceneAssets(s16 arg0, s16 arg1) {
    struct material_entry mat = { 1, 0, 1.0f, 1.0f, 0, 0, { 0 }, "P____" };
    struct texture_entry tex = { { 0 }, NULL, "P____", 0, 0, 1, 0, 2, { 0 } };
    struct CinematicBackdrop *obj;
    struct ui_element_mk2 *elem;
    s32 size;
    u16 id;
    u32 i;

    obj = rs_malloc(sizeof(struct CinematicBackdrop), 0x10);
    rs_memset(obj, 0, sizeof(struct CinematicBackdrop));
    obj->tileW = 0x40;
    obj->tileH = 0x10;
    obj->depth = 4;
    obj->count = (arg0 + obj->tileW - 1) / obj->tileW;
    obj->count *= (arg1 + obj->tileH - 1) / obj->tileH;
    obj->ids = rs_malloc(obj->count * 2, 0x10);
    elem = rs_malloc(0x30, 0x10);
    obj->elem = elem;
    rs_memset(elem, 0, 0x30);
    elem->texture_id_pointer = rs_malloc(obj->count * 2, 0x10);
    size = obj->tileW * obj->tileH * obj->depth / 2;
    tex.width = obj->tileW;
    tex.height = obj->tileH;
    tex.pixel_offsets[0] = rs_malloc(size, 0x10);
    rs_memset(tex.pixel_offsets[0], 0xFF, size);
    tex.texture_name_offset[1] = D_cinematic_overlay_800AF6E4 + 'A';
    mat.material_name[1] = D_cinematic_overlay_800AF6E4 + 'A';
    id = registerHmtTextureInTable(&mat, &tex, 1);
    elem->texture_id_pointer[0] = obj->ids[0] = id;
    rs_free(tex.pixel_offsets[0]);
    elem->texture_count = arg0 / obj->tileW;
    elem->unknown0A = arg1 / obj->tileH;
    elem->height_scale = 1.0f;
    elem->width_scale = 1.0f;
    for (i = 1; i < obj->count; i++) {
        elem->texture_id_pointer[i] = elem->texture_id_pointer[0];
        obj->ids[i] = 0xFFFF;
    }
    obj->slot = D_cinematic_overlay_800AF6E4++;
    return (struct UnkCinematicFade *)obj;
}

void dispatchCinematicFromMainLoop(u8 *arg0, u8 arg1) {
    s32 var_a1;
    u8 allBronze;
    u8 allSilver;
    u8 allGold;
    u8 var_v0;
    u8 temp_v1;

    allBronze = 1;
    allSilver = 1;
    allGold = 1;
    for (var_v0 = 0; var_v0 < 0x10; var_v0++) {
        temp_v1 = arg0[var_v0];
        if (temp_v1 < 3) {
            allGold = 0;
        }
        if (temp_v1 < 2) {
            allSilver = 0;
        }
        if (temp_v1 < 1) {
            allBronze = 0;
        }
    }
    D_cinematic_overlay_800B0B1E = 0;
    if (allBronze) {
        D_cinematic_overlay_800B0B1E = 1;
    }
    if (allSilver) {
        D_cinematic_overlay_800B0B1E = 2;
    }
    if (allGold) {
        D_cinematic_overlay_800B0B1E = 3;
    }
    cinematicLoopBody(3, 2, arg1);
}

u8 shouldShowCutsceneForLevelStage(u8 levelId, u8 arg1) {
    u8 ret;

    ret = (arg1 == 0);
    if (arg1 == 1) {
        ret = 1;
    }
    if (levelId >= LEVEL_BEGGARS_CANYON) {
        ret = 0;
    }
    if (levelId == LEVEL_CORELLIA) {
        if (arg1 == 2) {
            ret = 1;
        }
    }
    if ((levelId == LEVEL_LOGO) && ((arg1 & 0xFF) == 2)) {
        ret = 1;
    }
    return ret;
}


char *getAssetNameForNpcType(u8 datSubType) {
    switch (datSubType) {
    case DAT_UNKNOWN_00:
    case DAT_TYPE_0_GENERIC_BUILDING:
    case DAT_TYPE_0_21:
    case DAT_TYPE_0_IMPERIAL_TRAIN_PILLAR:
    case DAT_TYPE_0_IMPERIAL_PLATFORM:
    case DAT_TYPE_0_POWER_GENERATOR:
    case DAT_TYPE_0_4B:
        return NULL;
    case DAT_TYPE_0_TALORAAN_TURRET:
        return "b_ttu_hi";
    case DAT_TYPE_0_RADAR_DISH:
        return "b_lrsp";
    case DAT_TYPE_0_REBEL_TRANSPORT:
        return "reb_transport";
    case DAT_TYPE_0_REBEL_COMBAT:
        return "r_combat";
    case DAT_TYPE_0_MEGA_TURRENT:
        return "megaturret";
    case DAT_TYPE_0_REBEL_TURRET:
        return "r_tur_hi";
    case DAT_TYPE_0_GUN_TURRET:
        return "i_gtu_hi";
    default:
        return NULL;
    }
}

Vec3f *getCutsceneRuntimeContext(void) {
    return D_cinematic_overlay_800B1A08;
}

void cuts_0058_bubble_sort(struct cuts_file_constant *cutscene) {
    struct cuts_0058_type temp;
    struct cuts_0058_type *temp_s0;
    struct cuts_0058_type *temp_s1;
    u16 var_s2;
    u16 var_s3;

    if (cutscene->unk0058_active_count >= 2U) {
        for (var_s3 = 0; var_s3 < cutscene->unk0058_active_count; var_s3++) {
            for (var_s2 = var_s3 + 1; var_s2 < cutscene->unk0058_active_count; var_s2++) {
                temp_s0 = &cutscene->unk0058[var_s3];
                temp_s1 = &cutscene->unk0058[var_s2];
                if (temp_s0->unk04 > temp_s1->unk04) {
                    zmemcpy(&temp,   temp_s0, sizeof(struct cuts_0058_type));
                    zmemcpy(temp_s0, temp_s1, sizeof(struct cuts_0058_type));
                    zmemcpy(temp_s1, &temp,   sizeof(struct cuts_0058_type));
                }
            }
        }
    }
}

void noopHandler_800AEB30(struct cuts_file_constant *arg0) {
}

extern u8 D_cinematic_overlay_800B0960[];
extern s32 D_main_bss_80137CFC;

void freeCutsceneResources(void) {
    freeTxtFile();
    freeManifestSegmentAssets(D_main_bss_80137CFC);
    zmemcpy((u8 *)&gBootConfig, D_cinematic_overlay_800B0960, 0x50);
}

void applyCutsceneSlotMaterialOverrides(void);

void resetCutsceneActionSlots(void) {
    u16 i;

    for (i = 0; i < 16; i++) {
        D_cinematic_overlay_800B0BC0[i].unk12 = 0;
        D_cinematic_overlay_800B0BC0[i].unk00 = 0;
    }
    applyCutsceneSlotMaterialOverrides();
}

void scheduleCutsceneActionSlot(u16 arg0, f32 arg1, f32 arg2, f32 arg3) {
    u16 i;

    for (i = 0; i < 16; i++) {
        if (D_cinematic_overlay_800B0BC0[i].unk12 == 0) {
            D_cinematic_overlay_800B0BC0[i].unk10 = arg0;
            D_cinematic_overlay_800B0BC0[i].unk12 = 1;
            D_cinematic_overlay_800B0BC0[i].unk08 = arg2;
            D_cinematic_overlay_800B0BC0[i].unk0C = arg3;
            D_cinematic_overlay_800B0BC0[i].unk04 = arg1 - 180.0f;
            return;
        }
    }
}

struct HmtNodeTransform {
    u8 pad00[0x4C];
    u32 flags;   /* 0x4C */
    Vec3f pivot; /* 0x50 */
    Vec3f scale; /* 0x5C */
    Vec4f rot;   /* 0x68 */
    Vec3f pos;   /* 0x78 */
};

void composeInterpolatedNodeMatricesAlt(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3, f32 angle) {
    f32 (*mtx)[3];
    struct HmtNodeTransform *node;
    u16 i;

    if (arg0 == NULL || arg1 == NULL) {
        return;
    }
    for (i = 0; i < 2; i++) {
        mtx = (i == 0) ? (f32 (*)[3])(arg0 + 0x1C) : (f32 (*)[3])(arg1 + 0x1C);
        node = (i != 0) ? (struct HmtNodeTransform *)arg3 : (struct HmtNodeTransform *)arg2;
        clearVec4QuadStruct(mtx);
        if (node->flags & 1) {
            addVec3At0x24(mtx, -node->pivot[0], -node->pivot[1], -node->pivot[2]);
        }
        if (node->flags & 2) {
            applyScaleToMat3x4(mtx, node->scale[0], node->scale[1], node->scale[2]);
        }
        if (node->flags & 4) {
            composeQuatToMat3x4(mtx, node->rot);
        }
        composeRotationMatrixSlot2(mtx, (i == 0) ? angle : -angle);
        if ((node->flags & 9) == 9) {
            addVec3At0x24(mtx, node->pos[0] + node->pivot[0], node->pos[1] + node->pivot[1], node->pos[2] + node->pivot[2]);
        } else if ((node->flags & 9) == 8) {
            addVec3At0x24(mtx, node->pos[0], node->pos[1], node->pos[2]);
        } else if (node->flags & 1) {
            addVec3At0x24(mtx, node->pivot[0], node->pivot[1], node->pivot[2]);
        }
    }
}

void tickCutsceneNpcSlots(struct cuts_file_constant *arg0, f32 dt) {
    Vec3f sp10;
    Vec3f sp20;
    u32 temp_s1;
    u16 temp_s0;
    u32 var_s3;

    for (var_s3 = 0; var_s3 < arg0->unk13D8_active_count; var_s3++) {
        temp_s0 = gCutsceneEntries[var_s3].unk0B8;
        if (temp_s0 == 0xFFFF) continue;
        temp_s1 = getNextSlotNpcTypeId(temp_s0);
        if (temp_s1 != 0xFFFF) {
            sp10[0] =  0.0f;
            sp10[1] = -0.1f;
            sp10[2] = -0.4f;
            transformVec3ByMat34(gCutsceneEntries[var_s3].unk088, sp10, sp20);
            setNpcForwardVectorByIndex(temp_s1, sp20);
        } else {
            destroyNpcSlotChain(temp_s0);
            gCutsceneEntries[var_s3].unk0B8 = temp_s1;
        }
    }
}
INCLUDE_ASM("asm/nonmatchings/cinematic_overlay/1381D0", despawnCutsceneNpcSlot);

#if 0
// NON_MATCHING: score 8 - regalloc: 0xFFFF constant and the slot id swap s0/s1 (global.c priority: id 4 refs/10 insns beats the constant 4/26); see report for what was tried
void despawnCutsceneNpcSlot(u8 arg0) {
    u16 temp_s1;
    u16 temp_a0;

    if (gCutsceneEntries[arg0].unk0B8 != 0xFFFF) {
        temp_s1 = gCutsceneEntries[arg0].unk0B8;
        temp_a0 = getNextSlotNpcTypeId(temp_s1);
        if (temp_a0 != 0xFFFF) {
            destroyNpcSlotByIndexU16(temp_a0);
        }
        destroyNpcSlotChain(temp_s1);
        gCutsceneEntries[arg0].unk0B8 = 0xFFFF;
    }
}
#endif

void initCutsceneSlotTable(void) {
    u32 var_a0;

    for (var_a0 = 0; var_a0 < 0x40; var_a0++) {
        D_cinematic_overlay_800B0D00[var_a0].unk00 = 0;
    }
}

void insertCutsceneSlot(struct D_cinematic_overlay_800B0D00_type *arg0) {
    u32 var_v1;

    for (var_v1 = 0; var_v1 < 0x40; var_v1++) {
        if (D_cinematic_overlay_800B0D00[var_v1].unk00 == 0) {
            zmemcpy(&D_cinematic_overlay_800B0D00[var_v1], arg0, sizeof(struct D_cinematic_overlay_800B0D00_type));
            break;
        }
    }
}

u16 lookupCutsceneIdMapping(s32 arg0) {
    u16 var_a1;
    u16 ret = 0xFFFF;

    for (var_a1 = 0; var_a1 < 0x5E; var_a1++) {
        if (gCutsceneIdMappingTable[var_a1].unk0 == arg0) {
            ret = gCutsceneIdMappingTable[var_a1].unk2;
            break;
        }
    }
    return ret;
}

void destroyAllNpcsInSlotChain(s32 arg0) {
    struct findActiveNpcInSlotChain_arg1 sp10;
    u16 temp_a0;

    while ((temp_a0 = findActiveNpcInSlotChain(D_main_bss_80139560[arg0], &sp10)) != 0xFFFF) {
        destroyNpcSlotByIndex(temp_a0);
    }
}

extern u8 *D_cinematic_overlay_800B0B18;
extern char D_cinematic_overlay_800A5578[];
extern char D_cinematic_overlay_800A5594[];
u8 *walkMeshdef0List(char *);

void maybeLoadYwingCutscene(u8 arg0, u8 arg1) {
    D_cinematic_overlay_800B0B18 = 0;
    if (((arg0 == 4) && (arg1 == 1)) || ((arg0 == 7) && (arg1 == 0))) {
        load_hmt_and_hob(D_cinematic_overlay_800A5578, NULL, 1, 0x10000);
        D_cinematic_overlay_800B0B18 = walkMeshdef0List(D_cinematic_overlay_800A5594);
    }
}

extern f32 D_cinematic_overlay_800B0B2C;
f32 sinf(f32);

void buildBobbingObjectMatrix(Vec3f arg0, Vec4f arg1) {
    f32 (*mtx)[3];

    if (D_cinematic_overlay_800B0B18 != NULL) {
        mtx = (f32 (*)[3])(D_cinematic_overlay_800B0B18 + 0x28);
        initVec4TripletFromArgs(mtx, 0.1f, 0.1f, 0.1f);
        composeRotationMatrixSlot2(mtx, sinf(D_cinematic_overlay_800B0B2C * 1.2f) * 4.0f);
        composeRotationMatrixSlot0(mtx, sinf(D_cinematic_overlay_800B0B2C * 2.0f) * 1.5f);
        addVec3At0x24(mtx, 0.0f, 0.089999996f, 0.49f);
        composeQuatToMat3x4(mtx, arg1);
        addVec3At0x24(mtx, arg0[0], arg0[1], arg0[2]);
    }
}

void cinematicShutdownAudioAndAssets(void) {
    finalizeCurrentSpeechBuffer();
    teardownAnimatedMapGridLayer(); 
}

s32 bytesDiffer(u8 *arg0, u8 *arg1, u32 arg2) {
    u16 var_a3;

    for (var_a3 = 0; var_a3 < arg2; ++var_a3) {
        if (arg0[var_a3] != arg1[var_a3]) return 1;
    }
    return 0;
}

struct KeywordHolder {
    u8 pad00[0x30];
    u8 *unk30;
};

s32 matchKeywordWithPriority(struct KeywordHolder **arg0, u8 *arg1, s32 arg2) {
    u8 *p;
    s32 i;

    p = (*arg0)->unk30;
    while (*p != 0) {
        for (i = 0; i < 6; i++) {
            if (p[i] != arg1[i] || p[i] == 0) {
                break;
            }
        }
        if (p[i] == arg1[i] && p[i] == 0) {
            return arg2 < p[7];
        }
        p = p + p[7] * 0x24 + 8;
    }
    return 0;
}

f32 cinematicComputeDt(void) {
    struct timeSnapshotFiller_arg0 sp10;
    f32 temp_fv0;
    f32 var_fs0;
    f32 var_fv0;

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
    return var_fs0;
}

struct UnkCinematicFadeInner {
    u8 pad00[0x2F];
    u8 unk2F;
};

struct UnkCinematicFade {
    u8 pad00[0xC];
    struct UnkCinematicFadeInner *unkC;
};

struct CinematicViewport {
    u8 pad00[0x10];
    s32 width;  /* 0x10 */
    s32 height; /* 0x14 */
};

extern u8 D_cinematic_overlay_800B0938;
extern f32 D_cinematic_overlay_800B1EE8;
struct UnkCinematicFade *initCinematicSceneAssets(s16, s16);

void cinematicInitializer(struct some_ui_list_root *arg0, struct CinematicViewport *arg1, f32 arg2) {
    struct UnkCinematicFade *fade;
    struct ui_element_mk2 *elem;

    if (D_cinematic_overlay_800B0934 == NULL) {
        D_cinematic_overlay_800B0938 = 0;
        D_cinematic_overlay_800B1EE8 = arg2 * 30.0f;
        fade = initCinematicSceneAssets(0x40, 0x10);
        elem = (struct ui_element_mk2 *)fade->unkC;
        elem->width_scale = arg1->width * 0.015625f;
        elem->height_scale = arg1->height * 0.0625f;
        D_cinematic_overlay_800B0934 = (UNIDENTIFIED_TYPE *)fade;
        elem->xpos = -(arg1->width * 0.5f);
        elem->ypos = -(arg1->height * 0.5f);
        elem->flags |= 0x02400003;
        elem->zero = -100.0f;
        insertLookupEntry(arg0, elem, 0);
        setLookupEntryField5ByKey(arg0, elem, 1);
    }
    if (!(gBootConfig.unk2C.unk18 & 0x80)) {
        beginSceneRenderFrame(8);
    }
}

s32 isCinematicActive(void) {
    return D_cinematic_overlay_800B0934 != 0;
}

s32 cinematicStageAdvancer(void *arg0, void *arg1, f32 arg2) {
    f32 value;

    if (D_cinematic_overlay_800B0934 != NULL) {
        value = (D_cinematic_overlay_800B1EE8 * arg2) + ((struct UnkCinematicFade *)D_cinematic_overlay_800B0934)->unkC->unk2F;
        if (value > 255.0f) {
            ((struct UnkCinematicFade *)D_cinematic_overlay_800B0934)->unkC->unk2F = 0xFF;
            if (++D_cinematic_overlay_800B0938 >= 7) {
                return 1;
            }
        } else {
            ((struct UnkCinematicFade *)D_cinematic_overlay_800B0934)->unkC->unk2F = value;
        }
    }
    return 0;
}

void cinematicDeactivator(struct some_ui_list_root *arg0, void *arg1) {
    if (D_cinematic_overlay_800B0934 != NULL) {
        removeLookupTableEntry(arg0, (struct ui_element_mk2 *)((struct UnkCinematicFade *)D_cinematic_overlay_800B0934)->unkC);
        D_cinematic_overlay_800B0934 = NULL;
        if (!(gBootConfig.unk2C.unk18 & 0x80)) {
            requestViFeatureChange(8);
        }
    }
}

void *getCinematicStateSubObject(struct UnkCinematicFade *arg0) {
    return arg0->unkC;
}

f32 cinematicInterpRatio(void) {
    f32 ratio = 1.0f;

    if (D_cinematic_overlay_800B0934 != NULL) {
        ratio -= ((struct UnkCinematicFade *)D_cinematic_overlay_800B0934)->unkC->unk2F / 255.0f;
    }
    return ratio;
}

INCLUDE_ASM("asm/nonmatchings/cinematic_overlay/1381D0", fake_func_800AF6A8);
