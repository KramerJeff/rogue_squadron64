// Objective script for level 0x0C, Blockade on Chandrila (LEVEL_CHANDRILA): protect the hovertrain.
// lvc_initializeObjectTracking registers the boolean/count handlers (dialogue, the Moff Seerdon blockade
// cutscene, the AT-ST and bomber camera cuts); lvc_checkComplexObjectives checks fail/win each frame and runs
// lvc_updateTrainMusic, which switches the stage music near the train. Entry points are the four lvc_*
// functions in the per-level table (initialize, respawn, friendlies saved, complex objectives).

#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_c.h"

f32 gLvCTrainMusicHoldTimer;
s32 gLvCTrainMusicActive;
s32 gLvCTrainMusicEnabled;

s32 lvc_initializeObjectTracking(void) {
    gLvCTrainMusicHoldTimer = 0;
    gLvCTrainMusicActive = 0;
    gLvCTrainMusicEnabled = 1;
    setHomingCueTurnRate(7.5f);
    addBooleanCountHandleWrapper(lvc_playTrainUnderAttackDialogue, 0xB, 1, 0, 0);
    addBooleanCountHandleWrapper(lvc_playTrainDamagedDialogue, 0, 0, 0xA, 2);
    addBooleanCountHandleWrapper(lvc_scheduleSeerdonBlockadeCutscene, 0x3D, 1, 0, 0);
    addBooleanCountHandleWrapper(lvc_stopTrainAndCompleteObjective, 0x61, 1, 0, 0);
    addBooleanCountHandleWrapper(lvc_playInboundFightersDialogue, 0xC, 1, 0, 0);
    addBooleanCountHandleWrapper(lvc_scheduleBomberWarningCutscene, 0, 0, 0x20, 1);
    addBooleanCountHandleWrapper(lvc_scheduleAtStCameraCutscene, 0, 0, 0x28, 3);
    addBooleanCountHandleWrapper(lvc_playEnemyFightersDialogue, 0x4D, 1, 0, 0);
    addBooleanCountHandleWrapper(lvc_playAdvancedBombsFoundLine, 0x5C, 1, 0, 0);
    return 0;
}

s32 lvc_checkComplexObjectives(f32 dt) {
    if (getObjectiveBoolean(0x51) == 1) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x5DU, 0.0f);
        playObjectiveVoiceLine2(0x14BU, 0.0f);
    }
    if (getObjectiveCount(0x14) >= 7) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x5DU, 0.0f);
        playObjectiveVoiceLine2(0x14BU, 0.0f);
    }
    if (getObjectiveCount(0x1F) >= 3) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x5DU, 0.0f);
        playObjectiveVoiceLine2(0x14BU, 0.0f);
    }
    if (getObjectiveCount(0xA) >= 4) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x1D0U, 0.0f);
    }
    if ((getObjectiveCount(0x20) > 0) && (getObjectiveCount(0x1E) >= 3) && (getObjectiveBoolean(0x61) == 1)) {
        requestMissionComplete();
    }
    if (gLvCTrainMusicEnabled != 0) {
        lvc_updateTrainMusic(dt);
    }
    return 0;
}

const u8 lv_c_city_cam_01[] = {
    "City_Cam_01"
};

const u8 lv_c_musicrng_levelsettings[] = {
    "MUSICRNG_LevelSettings"
};

const u8 lv_c_camera_at_st[] = {
    "Camera_AT_ST"
};

const u8 lv_c_city_cam_02[] = {
    "City_Cam_02"
};

const u8 lv_c_train_engine[] = {
    "Train_Engine"
};

const u8 lv_c_train_cargo_02[] = {
    "Train_Cargo_02"
};

const u8 lv_c_train_cargo_01[] = {
    "Train_Cargo_01"
};

void lvc_updateTrainMusic(f32 dt) {
    f32 distance;

    if (getObjectiveCount(0x78) == 0) {
        distance = calculateDatItemDistanceToPlayer((char *)lv_c_train_cargo_02);
    } else if (getObjectiveCount(0x79) == 0) {
        distance = calculateDatItemDistanceToPlayer((char *)lv_c_train_cargo_01);
    } else {
        distance = calculateDatItemDistanceToPlayer((char *)lv_c_train_engine);
    }
    if (distance < 20.0f) {
        if (gLvCTrainMusicActive == 0) {
            gLvCTrainMusicActive = 1;
            playStageMusicForNamedDatItem((char *)lv_c_musicrng_levelsettings, 1);
        }
        gLvCTrainMusicHoldTimer = 10.0f;
    } else if (gLvCTrainMusicActive != 0) {
        gLvCTrainMusicHoldTimer -= dt;
        if (gLvCTrainMusicHoldTimer <= 0.0f) {
            gLvCTrainMusicActive = 0;
            playStageMusicForNamedDatItem((char *)lv_c_musicrng_levelsettings, 0);
        }
    }
}

void lvc_playTrainUnderAttackDialogue(void) {
    playObjectiveVoiceLine2(0x37U, 0.0f);
    playObjectiveVoiceLine2(0x11AU, 0.0f);
    playObjectiveVoiceLine2(0xBFU, 1.5f);
}

void lvc_playTrainDamagedDialogue(void) {
    playObjectiveVoiceLine2(0x38U, 0.0f);
    playObjectiveVoiceLine2(0x11AU, 0.2f);
}

void lvc_scheduleSeerdonBlockadeCutscene(void) {
    addTimerHandleWrapper(lvc_playSeerdonBlockadeCutscene, 1.5f);
}

void lvc_playSeerdonBlockadeCutscene(void) {
    startCutsceneCamera((char *)lv_c_city_cam_01);
    playObjectiveVoiceLine2(0x1D1U, 0.0f);
    triggerSoundCueByType(4);
    setObjectiveBoolean(0x78, 1U);
    gLvCTrainMusicEnabled = 0;
    playStageMusicForNamedDatItem((char *)lv_c_musicrng_levelsettings, 0);
}

void lvc_scheduleAtStCameraCutscene(void) {
    addTimerHandleWrapper(lvc_playAtStCameraCutscene, 1.5f);
}

void lvc_playAtStCameraCutscene(void) {
    startCutsceneCamera((char *)lv_c_camera_at_st);
    playObjectiveVoiceLine2(0x2CAU, 5.0f);
    triggerSoundCueByType(3);
}

void lvc_scheduleBomberWarningCutscene(void) {
    addTimerHandleWrapper(lvc_playBomberWarningCutscene, 0.2f);
}

void lvc_playBomberWarningCutscene(void) {
    startCutsceneCamera((char *)lv_c_city_cam_02);
    playObjectiveVoiceLine2(0x2A5U, 0.0f);
    triggerSoundCueByType(4);
}

void lvc_playInboundFightersDialogue(void) {
    playObjectiveVoiceLine2(0x1E6U, 0.0f);
    playObjectiveVoiceLine2(0x256U, 0.0f);
}

void lvc_stopTrainAndCompleteObjective(void) {
    rampNamedDatItemPathSpeed((u8 *)lv_c_train_engine, 0.0f, 0, 2.0f);
    activateObjectiveCompleteFlag(1);
}

void lvc_playEnemyFightersDialogue(void) {
    playObjectiveVoiceLine2(0xABU, 0.0f);
    playObjectiveVoiceLine2(0x11BU, 0.0f);
}

void lvc_playAdvancedBombsFoundLine(void) {
    playObjectiveVoiceLine2(0x296U, 0.0f);
}

s32 lvc_handlePlayerRespawn(void) {
    return 0;
}

s32 lvc_calculateFriendliesSaved(void) {
    setFriendliesSaved(4 - getObjectiveCount(0xA));
    return 0;
}

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_lv_c = 0x9064002F;

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_c", fake_func_8010721C);
