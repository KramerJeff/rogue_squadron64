// Objective script for level 0x12, Battle of Hoth (LEVEL_HOTH).
// lvi_initializeObjectTracking registers the AT-AT and Rogue Ten cutscenes and dialogue; lvi_checkComplexObjectives
// fails when reb_generator is nearly destroyed or on boolean 7, and wins when count 4 reaches 8.
// Entry points are the four lvi_* functions in the per-level table.

#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_i.h"

s32 gLvIMusicTrack;
s32 gLvIMissionFailed;
s32 gLvIRogueTenCallDone;
s32 gLvIMissionWon;

s32 lvi_checkComplexObjectives(f32 dt UNUSED) {
    s32 boolean7;

    if ((getDatItemHealth("reb_generator") < 0x41) && (gLvIMissionFailed == 0)) {
        requestMissionFailed();
        gLvIMissionFailed = 1;
        startCutsceneCamera("camera_fail");
        playObjectiveVoiceLine2(0x11U, 0.0f);
        playObjectiveVoiceLine2(6U, 0.0f);
        addTimerHandleWrapper(lvi_finishOffGenerator, 5.0f);
    }
    boolean7 = getObjectiveBoolean(7);
    if ((boolean7 == 1) && (gLvIMissionFailed == 0)) {
        requestMissionFailed();
        gLvIMissionFailed = boolean7;
        startCutsceneCamera("camera_fail");
        playObjectiveVoiceLine2(0x11U, 0.0f);
        playObjectiveVoiceLine2(6U, 0.0f);
        addTimerHandleWrapper(lvi_destroyGenerator, 5.0f);
    }
    if ((getObjectiveCount(4) == 8) && (gLvIMissionWon == 0)) {
        requestMissionComplete();
        startCutsceneCamera("camera_win_cut_1");
        playObjectiveVoiceLine2(0x2BEU, 0.0f);
        playObjectiveVoiceLine2(0x2BFU, 1.0f);
        activateObjectiveCompleteFlag(3);
        triggerSoundCueByType(7);
        gLvIMissionWon = 1;
    }
    return 0;
}

void lvi_finishOffGenerator(void) {
    dealDamagetoDatItem("reb_generator", 0x42U);
}

void lvi_destroyGenerator(void) {
    dealDamagetoDatItem("reb_generator", 0x321U);
}

s32 lvi_initializeObjectTracking(void) {
    gLvIMissionFailed = 0;
    gLvIRogueTenCallDone = 0;
    gLvIMissionWon = 0;
    gLvIMusicTrack = 0;
    addBooleanCountHandleWrapper(lvi_scheduleAtAtCutscene, 0, 0, 2, 3);
    addBooleanCountHandleWrapper(lvi_playGoodShootingDialogue, 0, 0, 3, 4);
    addBooleanCountHandleWrapper(lvi_scheduleRogueTenDownCutscene, 0, 0, 3, 6);
    addBooleanCountHandleWrapper(lvi_playRogueTenNeedsHelpLine, 6, 1, 0, 0);
    addBooleanCountHandleWrapper(lvi_playDontGetCockyDialogue, 0, 0, 4, 4);
    playObjectiveVoiceLine2(0x2BCU, 0.0f);
    return 0;
}

s32 lvi_handlePlayerRespawn(void) {
    return 0;
}

s32 lvi_calculateFriendliesSaved(void) {
    return 0;
}

void lvi_scheduleAtAtCutscene(void) {
    addTimerHandleWrapper(lvi_playAtAtCutscene, 3.0f);
}

void lvi_playAtAtCutscene(void) {
    startCutsceneCamera("Camera_on_ATAT");
    playObjectiveVoiceLine2(0x126U, 1.5f);
    playObjectiveVoiceLine2(0x127U, 0.0f);
    playObjectiveVoiceLine2(0x137U, 2.0f);
    activateObjectiveCompleteFlag(2);
    initAnchoredActorTowardNamedDatItem("wingman_speeder1", "wingman_to_big_battle");
    initAnchoredActorTowardNamedDatItem("wingman_speeder2", "wingman_to_big_battle");
    gLvIRogueTenCallDone = 1;
    setObjectiveBoolean(0x78, 1U);
    gLvIMusicTrack = 2;
    playStageMusicForNamedDatItem("MUSICRNG_LevelSettings", 2);
    triggerSoundCueByType(4);
}

void lvi_scheduleRogueTenDownCutscene(void) {
    addTimerHandleWrapper(lvi_playRogueTenDownCutscene, 5.0f);
    gLvIMusicTrack = 1;
    playStageMusicForNamedDatItem("MUSICRNG_LevelSettings", 1);
}

const char lv_i_camera_on_rogue[24] = {
    "Camera_on_Rogue\0\x8c\xc6\0 \x8c\xe7\0$"
};

void lvi_playRogueTenDownCutscene(void) {
    startCutsceneCamera(lv_i_camera_on_rogue);
    playObjectiveVoiceLine2(0x2BDU, 1.0f);
    playObjectiveVoiceLine2(0x11AU, 0.0f);
    playObjectiveVoiceLine2(0x11BU, 0.0f);
    activateObjectiveCompleteFlag(1);
    triggerSoundCueByType(3);
}

void lvi_playGoodShootingDialogue(void) {
    playObjectiveVoiceLine2(0x21CU, 0.5f);
    playObjectiveVoiceLine2(0x13EU, 0.0f);
}

void lvi_playDontGetCockyDialogue(void) {
    playObjectiveVoiceLine2(0x230U, 0.5f);
    playObjectiveVoiceLine2(0x13AU, 0.0f);
}

void lvi_playRogueTenNeedsHelpLine(void) {
    if ((gLvIRogueTenCallDone == 0) && (getObjectiveCount(3) == 6)) {
        gLvIRogueTenCallDone = 1;
        playObjectiveVoiceLine2(0x226U, 0.0f);
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_i", fake_func_80109428);
