// Objective script for level 5, The Jade Moon (LEVEL_JADEMOON): row 5 of the per-level table in
// objective_tracking.c. The handlers play the base shield and commando chatter and the shield-down sequence;
// lv5_checkComplexObjectives fails the mission when count 2 (commando losses) reaches 4 and succeeds when
// count 4 reaches 9.
#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_5.h"

s32 gLv5MissionFailed;
s32 gLv5MissionComplete;

s32 lv5_initializeObjectTracking(void) {
    gLv5MissionFailed = 0;
    gLv5MissionComplete = 0;
    addBooleanCountHandleWrapper(lv5_startShieldDownSequence, 0x23, 1, 0, 0);
    addBooleanCountHandleWrapper(lv5_playCoverCallVoice1, 0, 0, 2, 1);
    addBooleanCountHandleWrapper(lv5_playCoverCallVoice2, 0, 0, 2, 2);
    addBooleanCountHandleWrapper(lv5_playNotGonnaWorkVoice, 0, 0, 2, 3);
    addBooleanCountHandleWrapper(lv5_playGoodShootingVoice, 0x20, 1, 0, 0);
    addBooleanCountHandleWrapper(lv5_playShieldGeneratorVoice, 4, 1, 0, 0);
    addBooleanCountHandleWrapper(lv5_playKasanTrapDialogue, 2, 1, 0, 0);
    addBooleanCountHandleWrapper(lv5_playBaseShieldVoice, 0x28, 1, 0, 0);
    addBooleanCountHandleWrapper(lv5_playShieldUpgradeVoice, 0x1F, 1, 0, 0);
    addBooleanCountHandleWrapper(lv5_playStayLowVoice, 0x33, 1, 0, 0);
    return 0;
}

void lv5_startShieldDownSequence(void) {
    setObjectiveBoolean(0x32, 1U);
    activateObjectiveCompleteFlag(2);
    startCutsceneCamera("Camera1");
    playObjectiveVoiceLine2(0xEU, 1.5f);
    playObjectiveVoiceLine2(0xFU, 1.0f);
    playObjectiveVoiceLine2(0x147U, 0.0f);
    playObjectiveVoiceLine2(0x23EU, 0.0f);
    playObjectiveVoiceLine2(0x148U, 0.0f);
    playObjectiveVoiceLine2(0xDCU, 0.0f);
    playObjectiveVoiceLine2(0x149U, 1.0f);
    playObjectiveVoiceLine2(0x2A3U, 8.0f);
    setObjectiveBoolean(0x6E, 1U);
    triggerSoundCueByType(0);
    playStageMusicForNamedDatItem("MUSICRNG_LevelDefaults", 0);
    exchangeTurretFireEnabled(0, 0);
    addTimerHandleWrapper(lv5_setLevelStateByte0, 10.0f);
}

void lv5_playCoverCallVoice1(void) {
    playObjectiveVoiceLine1(0xBU);
}

void lv5_playCoverCallVoice2(void) {
    playObjectiveVoiceLine2(0xBU, 1.0f);
}

void lv5_playNotGonnaWorkVoice(void) {
    playObjectiveVoiceLine2(0x15DU, 1.0f);
}

void lv5_playGoodShootingVoice(void) {
    playObjectiveVoiceLine2(0xAFU, 1.0f);
}

void lv5_playShieldGeneratorVoice(void) {
    if ((getObjectiveBoolean(0x28) == 1) && (getObjectiveBoolean(0x23) == 0)) {
        playObjectiveVoiceLine2(0xDBU, 0.0f);
        playObjectiveVoiceLine2(0x23BU, 0.0f);
        playObjectiveVoiceLine2(0x146U, 0.0f);
    }
}

void lv5_playKasanTrapDialogue(void) {
    playObjectiveVoiceLine2(0x239U, 0.0f);
    playObjectiveVoiceLine2(0x144U, 1.0f);
    playObjectiveVoiceLine2(0x23AU, 0.0f);
    playObjectiveVoiceLine2(0x145U, 0.0f);
}

void lv5_playBaseShieldVoice(void) {
    if (getObjectiveBoolean(0x23) == 0) {
        playObjectiveVoiceLine2(0xDU, 1.0f);
    }
}

void lv5_playShieldUpgradeVoice(void) {
    playObjectiveVoiceLine2(0x163U, 1.0f);
}

void lv5_playStayLowVoice(void) {
    playObjectiveVoiceLine2(0x2A4U, 1.0f);
}

void lv5_setLevelStateByte0(void) {
    exchangeTurretFireEnabled(0, 1);
}

s32 lv5_handlePlayerRespawn(void) {
    return 0;
}

s32 lv5_calculateFriendliesSaved(void) {
    setFriendliesSaved(7 - (getObjectiveCount(0x28) + getObjectiveCount(2)));
    return 0;
}

s32 lv5_checkComplexObjectives(f32 dt UNUSED) {
    if ((getObjectiveCount(2) >= 4) && (gLv5MissionFailed == 0)) {
        gLv5MissionFailed = 1;
        requestMissionFailed();
        playObjectiveVoiceLine2(0x11U, 1.0f);
        playObjectiveVoiceLine2(0xDDU, 1.0f);
        playObjectiveVoiceLine2(0x14BU, 0.5f);
    }
    if ((getObjectiveCount(4) >= 9) && (gLv5MissionComplete == 0)) {
        gLv5MissionComplete = 1;
        requestMissionComplete();
        activateObjectiveCompleteFlag(1);
        activateObjectiveCompleteFlag(3);
    }
    return 0;
}

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_lv_5[] = {
    0x00000000,
    0x8FC20024,
};

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_5", fake_func_80104208);
