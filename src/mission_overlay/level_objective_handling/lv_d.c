// Objective script for level 0x0D, Raid on Sullust (LEVEL_SULLUST).
// Two dialogue handlers on counts 0x32 and 0x64; lvd_checkComplexObjectives drops the shield (Camera_01,
// objective 1) once count 0x32 reaches 12. Entry points are the four lvd_* functions in the per-level table.

#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_d.h"

s32 gLvDShieldDownTriggered;

const u8 lv_d_camera_01[] = {
    "Camera_01"
};

const u8 lv_d_musicrng_levelsettings[] = {
    "MUSICRNG_LevelSettings"
};

s32 lvd_initializeObjectTracking(void) {
    gLvDShieldDownTriggered = 0;
    setHomingCueTurnRate(7.5f);
    addBooleanCountHandleWrapper(lvd_playFirstTargetDownLine, 0, 0, 0x32, 1);
    addBooleanCountHandleWrapper(lvd_playSeekerTorpedoesFoundLine, 0, 0, 0x64, 1);
    return 0;
}

s32 lvd_handlePlayerRespawn(void) {
    return 0;
}

s32 lvd_calculateFriendliesSaved(void) {
    return 0;
}

s32 lvd_checkComplexObjectives(f32 dt) {
    if (getObjectiveCount(0x3C) > 0) {
        requestMissionComplete();
    }
    if ((getObjectiveCount(0x32) == 0xC) && (gLvDShieldDownTriggered == 0)) {
        gLvDShieldDownTriggered = 1;
        startCutsceneCamera((char *)lv_d_camera_01);
        activateObjectiveCompleteFlag(1);
        playObjectiveVoiceLine2(0xF5U, 0.0f);
        playObjectiveVoiceLine2(0x172U, 0.5f);
        playStageMusicForNamedDatItem((char *)lv_d_musicrng_levelsettings, 0);
        triggerSoundCueByType(3);
    }
    return 0;
}

void lvd_playFirstTargetDownLine(void) {
    playObjectiveVoiceLine1(0x171U);
}

void lvd_playSeekerTorpedoesFoundLine(void) {
    playObjectiveVoiceLine1(0x2F2U);
}

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_lv_d[] = {
    0x4600020D,
    0x44034000,
};
