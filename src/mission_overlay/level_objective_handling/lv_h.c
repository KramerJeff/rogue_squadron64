// Objective script for level 0x11, The Death Star Trench Run (LEVEL_TRENCH_RUN).
// lvh_initializeObjectTracking registers the dialogue handlers (the Falcon arrival cutscene among them);
// lvh_checkComplexObjectives fails the mission when getScaledPlayerCraftSpeed() drops below -0.3 (voice: "you've
// switched off your targeting computer") and wins on boolean 0xA.
// Entry points are the four lvh_* functions in the per-level table.

#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_h.h"

s32 lvh_initializeObjectTracking(void) {
    setHomingShotMaxSpeed(7.5f);
    addBooleanCountHandleWrapper(lvh_playFalconArrivalCutscene, 7, 1, 0, 0);
    addBooleanCountHandleWrapper(lvh_playDeathStarApproachDialogue, 0xF, 1, 0, 0);
    addBooleanCountHandleWrapper(lvh_playWingmanHitDialogue, 0x10, 1, 0, 0);
    addBooleanCountHandleWrapper(lvh_playMoreFightersDialogue, 0x11, 1, 0, 0);
    addBooleanCountHandleWrapper(lvh_playRogueNineLostLine, 0x15, 1, 0, 0);
    addBooleanCountHandleWrapper(lvh_playStabilizerHitDialogue, 0x16, 1, 0, 0);
    addBooleanCountHandleWrapper(lvh_playIncomingTiesDialogue, 0x17, 1, 0, 0);
    addBooleanCountHandleWrapper(lvh_playFireTorpedoesLine, 0x18, 1, 0, 0);
    return 0;
}

void lvh_playFalconArrivalCutscene(void) {
    startCutsceneCamera("Cam_01");
    playObjectiveVoiceLine2(0x8DU, 0.0f);
    playObjectiveVoiceLine2(0x13DU, 0.5f);
    playObjectiveVoiceLine2(1U, 0.0f);
    playObjectiveVoiceLine2(2U, 0.0f);
    playObjectiveVoiceLine2(3U, 0.0f);
    playObjectiveVoiceLine2(0x13FU, 0.0f);
    playStageMusicForNamedDatItem("MUSICRNG_LevelSettings", 1);
}

void lvh_playDeathStarApproachDialogue(void) {
    playObjectiveVoiceLine2(0x2B4U, 0.0f);
    playObjectiveVoiceLine2(0x142U, 0.0f);
    playObjectiveVoiceLine2(0x1E6U, 0.0f);
    playObjectiveVoiceLine2(0x11AU, 0.5f);
}

void lvh_playWingmanHitDialogue(void) {
    playObjectiveVoiceLine2(0x93U, 0.0f);
    playObjectiveVoiceLine2(0x96U, 3.5f);
}

void lvh_playMoreFightersDialogue(void) {
    playObjectiveVoiceLine2(0x1EBU, 0.0f);
    playObjectiveVoiceLine2(0x1ACU, 2.5f);
}

void lvh_playIncomingTiesDialogue(void) {
    playObjectiveVoiceLine2(0x246U, 0.0f);
    playObjectiveVoiceLine2(0x11AU, 0.5f);
}

void lvh_playRogueNineLostLine(void) {
    playObjectiveVoiceLine2(0x22EU, 8.0f);
}

void lvh_playStabilizerHitDialogue(void) {
    playObjectiveVoiceLine2(0x1F7U, 0.0f);
    playObjectiveVoiceLine2(0x1F3U, 0.0f);
}

void lvh_playFireTorpedoesLine(void) {
    playObjectiveVoiceLine2(0x219U, 8.0f);
}

s32 lvh_handlePlayerRespawn(void) {
    return 0;
}

s32 lvh_calculateFriendliesSaved(void) {
    setFriendliesSaved(-(getObjectiveCount(0x80) + getObjectiveCount(0x80)));
    return 0;
}

s32 lvh_checkComplexObjectives(f32 dt UNUSED) {
    if (((f64) getScaledPlayerCraftSpeed() < -0.3) && (getObjectiveBoolean(0x64) == 0)) {
        setObjectiveBoolean(0x64, 1U);
        increaseObjectiveCount(0x65, 1);
        requestMissionFailed();
        playObjectiveVoiceLine2(0x2B8U, 0.0f);
        playObjectiveVoiceLine2(0x1F0U, 0.0f);
        return 0;
    }
    if (getObjectiveBoolean(0xA) == 1) {
        requestMissionComplete();
    }
    return 0;
}
