// Level 8, Rescue on Kessel (LEVEL_KESSEL_RESCUE): objective script.
// lv8_checkComplexObjectives (every frame) reacts to the player reaching train_1_engine / imp_trans2, mission
// failure and count 5 reaching 7 (mission complete), and lv8_updateCargoMusic swaps the MUSICRNG track near train_4_cargo.
// Entry points are the four slots of the level table in objective_tracking.c (lv8_*).
#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_8.h"

s32 gLv8TrainEngineReached;
s32 gLv8ImpTrans2Reached;
s32 gLv8FailureTriggered;
s32 gLv8VictoryTriggered;
s32 gLv8CargoMusicActive;
s32 gLv8CargoMusicEnabled;
f32 gLv8CargoMusicHoldTimer;

const u8 lv_8_musicrng_levelsettings[] = {
    "MUSICRNG_LevelSettings"
};

const u8 lv_8_train_1_engine[] = {
    "train_1_engine"
};

const u8 lv_8_imp_trans2[] = {
    "imp_trans2"
};

const u8 lv_8_camera1[] = {
    "camera1"
};

s32 lv8_checkComplexObjectives(f32 dt) {
    s32 bool5;
    s32 count3;

    if ((calculateDatItemDistanceToPlayer((char *)lv_8_train_1_engine) <= 15.0f) && (gLv8TrainEngineReached == 0)) {
        gLv8TrainEngineReached = 1;
        setObjectiveBoolean(8, 1U);
        setObjectiveHiddenFlag(0, 1);
        playObjectiveVoiceLine2(0x15AU, 0.0f);
        playObjectiveVoiceLine2(0x266U, 2.0f);
        gLv8CargoMusicEnabled = 1;
    }
    if ((calculateDatItemDistanceToPlayer((char *)lv_8_imp_trans2) <= 10.0f) && (gLv8ImpTrans2Reached == 0)) {
        gLv8ImpTrans2Reached = 1;
        setObjectiveBoolean(6, 1U);
        playObjectiveVoiceLine2(0x158U, 0.0f);
        playObjectiveVoiceLine2(0x265U, 2.0f);
        playObjectiveVoiceLine2(0xE2U, 0.0f);
    }
    bool5 = getObjectiveBoolean(5);
    if ((bool5 == 1) && (gLv8FailureTriggered == 0)) {
        gLv8FailureTriggered = bool5;
        requestMissionFailed();
        startCutsceneCamera((char *)lv_8_camera1);
        playObjectiveVoiceLine2(0x267U, 0.0f);
        rampNamedDatItemPathSpeed((u8 *)lv_8_train_1_engine, 0.05f, 0, 5.0f);
        triggerSoundCueByType(6);
    }
    count3 = getObjectiveCount(3);
    if ((count3 == 1) && (gLv8FailureTriggered == 0)) {
        gLv8FailureTriggered = count3;
        requestMissionFailed();
        playObjectiveVoiceLine2(0x15FU, 0.0f);
        playObjectiveVoiceLine2(0xFDU, 2.0f);
    }
    if ((getObjectiveCount(5) == 7) && (gLv8VictoryTriggered == 0)) {
        gLv8VictoryTriggered = 1;
        requestMissionComplete();
        activateObjectiveCompleteFlag(1);
        activateObjectiveCompleteFlag(2);
        rampNamedDatItemPathSpeed((u8 *)lv_8_train_1_engine, 0.025f, 0, 5.0f);
        playObjectiveVoiceLine2(0x11EU, 1.0f);
        playObjectiveVoiceLine2(0x277U, 0.0f);
    }
    lv8_updateCargoMusic(dt);
    return 0;
}

void lv8_updateCargoMusic(f32 dt) {
    f32 unusedFloat;

    if (gLv8CargoMusicEnabled != 0) {
        if (calculateDatItemDistanceToPlayer("train_4_cargo") < 17.0f) {
            if (gLv8CargoMusicActive == 0) {
                gLv8CargoMusicActive = 1;
                playStageMusicForNamedDatItem((char *)lv_8_musicrng_levelsettings, 1);
            }
            gLv8CargoMusicHoldTimer = 5.0f;
            return;
        }
        if (gLv8CargoMusicActive != 0) {
            gLv8CargoMusicHoldTimer -= dt;
            if (gLv8CargoMusicHoldTimer <= 0.0f) {
                gLv8CargoMusicActive = 0;
                playStageMusicForNamedDatItem((char *)lv_8_musicrng_levelsettings, 0);
            }
        }
    }
}

s32 lv8_initializeObjectTracking(void) {
    gLv8TrainEngineReached = 0;
    gLv8ImpTrans2Reached = 0;
    gLv8FailureTriggered = 0;
    gLv8VictoryTriggered = 0;
    gLv8CargoMusicActive = 0;
    gLv8CargoMusicEnabled = 0;
    gLv8CargoMusicHoldTimer = 0;
    addBooleanCountHandleWrapper(lv8_playLockSFoilsVoice, 0xA, 1, 0, 0);
    addBooleanCountHandleWrapper(lv8_playWatchForFightersVoice, 0xC, 1, 0, 0);
    addBooleanCountHandleWrapper(lv8_playTrainWillEscapeVoice, 0xE, 1, 0, 0);
    addBooleanCountHandleWrapper(lv8_speedUpTrainEngine, 0, 0, 5, 2);
    setObjectiveHiddenFlag(1, 1);
    lv8_resetCargoMusicState();
    return 0;
}

s32 lv8_handlePlayerRespawn(void) {
    gLv8CargoMusicHoldTimer = 0;
    gLv8CargoMusicActive = 0;
    switchStageMusicForDatItem((u8 *)lv_8_musicrng_levelsettings, 0);
    return 0;
}

s32 lv8_calculateFriendliesSaved(void) {
    setFriendliesSaved(6 - getObjectiveCount(6));
    return 0;
}

void lv8_playLockSFoilsVoice(void) {
    playObjectiveVoiceLine1(0x107U);
}

void lv8_playWatchForFightersVoice(void) {
    playObjectiveVoiceLine1(0xCCU);
}

void lv8_playTrainWillEscapeVoice(void) {
    playObjectiveVoiceLine1(0xE4U);
}

void lv8_speedUpTrainEngine(void) {
    playObjectiveVoiceLine2(0x26CU, 0.0f);
    playObjectiveVoiceLine2(0x15CU, 0.0f);
    rampNamedDatItemPathSpeed((u8 *)lv_8_train_1_engine, 0.5f, 0, 5.0f);
}

void lv8_resetCargoMusicState(void) {
    gLv8CargoMusicActive = 0;
    gLv8CargoMusicEnabled = 0;
}

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
const f32 rodata_pad_lv_8 = 9512.0f;
