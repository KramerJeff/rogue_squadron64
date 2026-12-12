// Objective script for level 3, Defection at Corellia (LEVEL_CORELLIA): row 3 of the per-level table in
// objective_tracking.c. The handlers chain timers through the city attack, Crix Madine's call from the Tech
// Center, Han Solo's arrival and the scout walkers; lv3_checkComplexObjectives decides failure (gLv3MissionFailed)
// and success, and lv3_calculateFriendliesSaved counts gLv3FriendliesLost.
#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_3.h"

s32 gLv3MissionFailed;
s32 gLv3FriendliesLost;

s32 lv3_initializeObjectTracking(void) {
    gLv3MissionFailed = 0;
    gLv3FriendliesLost = 0;
    setHomingCueTurnRate(7.5f);
    addBooleanCountHandleWrapper(lv3_queueScoutWalkerAlert, 0, 0, 0x19, 2);
    addBooleanCountHandleWrapper(lv3_playTorpedoUpgradeVoice, 0x1A, 1, 0, 0);
    addBooleanCountHandleWrapper(lv3_playTowCableHintVoice, 0x1C, 1, 0, 0);
    addBooleanCountHandleWrapper(lv3_setBoolean11, 0, 0, 0x12, 2);
    addBooleanCountHandleWrapper(lv3_playBombersIncomingVoice, 0, 0, 5, 1);
    addBooleanCountHandleWrapper(lv3_queueCityUnderAttack, 0, 0, 0x1D, 6);
    addBooleanCountHandleWrapper(lv3_playFormUpVoice, 0, 0, 3, 1);
    addBooleanCountHandleWrapper(lv3_playProbeDroidsVoice, 0, 0, 4, 1);
    addBooleanCountHandleWrapper(lv3_playTechCenterVoice, 0, 0, 0xA, 1);
    addBooleanCountHandleWrapper(lv3_playMoreBombersVoice, 0, 0, 0xE, 4);
    addBooleanCountHandleWrapper(lv3_playEvacuateTowersVoice, 0x11, 1, 0, 0);
    addBooleanCountHandleWrapper(lv3_queueMadineCall, 0, 0, 0x13, 8);
    addBooleanCountHandleWrapper(lv3_announceMadineShuttle, 0, 0, 0x15, 2);
    addBooleanCountHandleWrapper(lv3_damageGovtBuilding1, 0x24, 1, 0, 0);
    addBooleanCountHandleWrapper(lv3_damageTechCenter, 0x25, 1, 0, 0);
    addBooleanCountHandleWrapper(lv3_damageGovtBuilding2, 0x26, 1, 0, 0);
    setObjectiveHiddenFlag(1, 1);
    setObjectiveHiddenFlag(1, 2);
    setObjectiveHiddenFlag(1, 3);
    setObjectiveHiddenFlag(1, 4);
    addBooleanCountHandleWrapper(lv3_clearBoolean6F, 0, 0, 0x6F, 3);
    return 0;
}

s32 lv3_checkComplexObjectives(f32 dt) {
    if ((getObjectiveBoolean(4) > 0) && (gLv3MissionFailed == 0)) {
        gLv3MissionFailed = 1;
        requestMissionFailed();
        dealDamagetoDatItem("Han_Solo_Stationary", 0x1869F);
        dealDamagetoDatItem("Rieekan_Shuttle_Stationary", 0x1869F);
        playObjectiveVoiceLine2(0x140U, 0.0f);
        playObjectiveVoiceLine2(0x14BU, 0.5f);
    }
    if ((getObjectiveBoolean(0x12) > 0) && (gLv3MissionFailed == 0)) {
        gLv3MissionFailed = 1;
        requestMissionFailed();
        playObjectiveVoiceLine2(0x237U, 0.0f);
        playObjectiveVoiceLine2(6U, 0.0f);
        playObjectiveVoiceLine2(0x5DU, 0.5f);
    }
    if (getObjectiveCount(0x16) > 0) {
        activateObjectiveCompleteFlag(2);
        activateObjectiveCompleteFlag(3);
        activateObjectiveCompleteFlag(4);
        requestMissionComplete();
        playObjectiveVoiceLine2(7U, 0.0f);
    }
    if ((getObjectiveBoolean(0x15) > 0) && (gLv3MissionFailed == 0)) {
        gLv3MissionFailed = 1;
        requestMissionFailed();
        playObjectiveVoiceLine2(0x56U, 0.0f);
        playObjectiveVoiceLine2(0x5DU, 0.5f);
    }
    return 0;
}

// All this futzing about with these strings is to tickle the compiler
// into putting them in the correct order. I can only speculate 2 reasons for this being necessary:
// 1) I'm using the wrong compiler and/or flags
// 2) The compiler orders string constants like this based on the name/hash of the function they belong too

const u8 camera_gvt_bldg[] = {
    "Camera_Gvt_Bldg"
};

const u8 camera_cm_1[] = {
    "Camera_CM_1"
};

const u8 camera_solo_new[] = {
    "Camera_Solo_New"
};

const u8 camera_hl_shuttle[] = {
    "Camera_HL_Shuttle"
};

const u8 gvt_bldg_main[] = {
    "GVT_BLDG_main"
};

const u8 tech_center_main[] = {
    "Tech_Center_Main"
};

void lv3_playHanSoloArrival(void) {
    setObjectiveBoolean(0xB, 1U);
    setObjectiveBoolean(0xC, 1U);
    startCutsceneCamera((char *)camera_solo_new);
    playObjectiveVoiceLine2(0x1E8U, 0.0f);
    playObjectiveVoiceLine2(0x1E6U, 0.0f);
    playObjectiveVoiceLine2(0x156U, 0.0f);
    playObjectiveVoiceLine2(0x8DU, 1.0f);
    playObjectiveVoiceLine2(1U, 0.0f);
    playObjectiveVoiceLine2(0x13DU, 0.0f);
    playObjectiveVoiceLine2(0x8EU, 0.0f);
    addTimerHandleWrapper(lv3_setBoolean10, 15.0f);
    addTimerHandleWrapper(lv3_setBoolean1F, 16.0f);
    addTimerHandleWrapper(lv3_playWalkerApproachVoice, 20.0f);
    setObjectiveBoolean(0x6F, 0U);
    addTimerHandleWrapper(lv3_triggerSoundCue5, 6.0f);
}

void lv3_queueCityUnderAttack(void) {
    addTimerHandleWrapper(lv3_startCityUnderAttack, 3.0f);
}

void lv3_startCityUnderAttack(void) {
    increaseObjectiveCount(1, 6);
    setObjectiveBoolean(6, 1U);
    setObjectiveBoolean(0x27, 1U);
    startCutsceneCamera((char *)camera_gvt_bldg);
    playObjectiveVoiceLine2(0x5AU, 0.5f);
    playObjectiveVoiceLine2(0x235U, 0.0f);
    increaseObjectiveCount(0xD, 1);
    addTimerHandleWrapper(lv3_clearBoolean6, 2.0f);
    activateObjectiveCompleteFlag(1);
    setObjectiveHiddenFlag(0, 2);
    setObjectiveBoolean(0x6E, 1U);
}

void lv3_clearBoolean6(void) {
    setObjectiveBoolean(6, 0U);
}

void lv3_playFormUpVoice(void) {
    playObjectiveVoiceLine2(0x101U, 0.0f);
    addTimerHandleWrapper(lv3_revealObjective1, 6.0f);
    setObjectiveBoolean(0x21, 1U);
}

void lv3_revealObjective1(void) {
    setObjectiveHiddenFlag(0, 1);
    playObjectiveVoiceLine2(0x28DU, 0.0f);
    playObjectiveVoiceLine2(0x11AU, 0.2f);
    playObjectiveVoiceLine2(0x103U, 0.0f);
    playObjectiveVoiceLine2(0x1EFU, 0.0f);
    increaseObjectiveCount(0xC, 1);
}

void lv3_playProbeDroidsVoice(void) {
    playObjectiveVoiceLine2(0x275U, 0.0f);
    playObjectiveVoiceLine2(0x234U, 0.0f);
}

void lv3_playTechCenterVoice(void) {
    playObjectiveVoiceLine2(0x233U, 0.0f);
}

void lv3_playBombersIncomingVoice(void) {
    playObjectiveVoiceLine2(0x13CU, 0.0f);
    playObjectiveVoiceLine2(0x5BU, 2.5f);
}

void lv3_queueMadineCall(void) {
    addTimerHandleWrapper(lv3_playMadineCall, 3.0f);
}

void lv3_playMadineCall(void) {
    addTimerHandleWrapper(lv3_showMadineCamera, 5.0f);
    playObjectiveVoiceLine2(4U, 0.5f);
    playObjectiveVoiceLine2(0x236U, 0.5f);
    setObjectiveHiddenFlag(0, 3);
    setObjectiveBoolean(0x28, 1U);
}

void lv3_showMadineCamera(void) {
    startCutsceneCamera((char *)camera_cm_1);
    increaseObjectiveCount(0xF, 1);
    setObjectiveBoolean(8, 1U);
    addTimerHandleWrapper(lv3_setBoolean9ClearBoolean8, 8.0f);
    setObjectiveBoolean(0x6E, 0U);
    setObjectiveBoolean(0x6F, 1U);
    triggerSoundCueByType(3);
}

void lv3_triggerSoundCue5(void) {
    triggerSoundCueByType(5);
}

void lv3_setBoolean1F(void) {
    setObjectiveBoolean(0x1F, 1U);
}

void lv3_setBoolean10(void) {
    setObjectiveBoolean(0x10, 1U);
}

void lv3_setBoolean9ClearBoolean8(void) {
    setObjectiveBoolean(9, 1U);
    setObjectiveBoolean(8, 0U);
}

void lv3_playMoreBombersVoice(void) {
    playObjectiveVoiceLine2(0x5CU, 0.0f);
    increaseObjectiveCount(0x11, 1);
    addTimerHandleWrapper(lv3_playHanSoloArrival, 5.0f);
}

void lv3_playEvacuateTowersVoice(void) {
    playObjectiveVoiceLine2(3U, 0.0f);
    playObjectiveVoiceLine2(2U, 0.0f);
    playObjectiveVoiceLine2(0x8FU, 0.0f);
    increaseObjectiveCount(0x14, 1);
}

void lv3_setBoolean11(void) {
    setObjectiveBoolean(0x11, 1U);
}

void lv3_queueScoutWalkerAlert(void) {
    addTimerHandleWrapper(lv3_showScoutWalkerAlert, 3.0f);
}

void lv3_showScoutWalkerAlert(void) {
    setObjectiveBoolean(0x13, 1U);
    setObjectiveBoolean(0x14, 1U);
    increaseObjectiveCount(0x17, 1);
    startCutsceneCamera((char *)camera_hl_shuttle);
    playObjectiveVoiceLine2(5U, 0.0f);
    increaseObjectiveCount(6, 1);
    setObjectiveBoolean(0x6F, 1U);
}

void lv3_announceMadineShuttle(void) {
    increaseObjectiveCount(0x18, 1);
    playObjectiveVoiceLine2(0x29EU, 0.0f);
    setObjectiveHiddenFlag(0, 4);
}

void lv3_playTorpedoUpgradeVoice(void) {
    playObjectiveVoiceLine2(0x2F3U, 2.0f);
}

void lv3_playWalkerApproachVoice(void) {
    playObjectiveVoiceLine2(0x29FU, 0.0f);
}

void lv3_playTowCableHintVoice(void) {
    playObjectiveVoiceLine2(0x126U, 0.0f);
    playObjectiveVoiceLine2(0x127U, 0.0f);
}

void lv3_damageGovtBuilding1(void) {
    dealDamagetoDatItem((char *)gvt_bldg_main, 0x3A98);
}

void lv3_damageTechCenter(void) {
    dealDamagetoDatItem((char *)tech_center_main, 0x32C8);
}

void lv3_damageGovtBuilding2(void) {
    dealDamagetoDatItem((char *)gvt_bldg_main, 0x3A98);
}

void lv3_clearBoolean6F(void) {
    setObjectiveBoolean(0x6F, 0U);
}

s32 lv3_handlePlayerRespawn(void) {
    return 0;
}

s32 lv3_calculateFriendliesSaved(void) {
    gLv3FriendliesLost = getObjectiveCount(0x1B) + getObjectiveCount(0x1C);
    setFriendliesSaved(0x64 - gLv3FriendliesLost);
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_3", fake_func_8010357C);

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_lv_3 = 0xE4400018;
