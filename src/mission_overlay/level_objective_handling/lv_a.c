// Level 10, Battle Above Taloraan (LEVEL_TALORAAN): objective script.
// lva_initializeObjectTracking registers simple-check callbacks that play voice lines and count completed goals in
// count 0x63; lva_checkComplexObjectives wins at six goals and fails when count 0x33 reaches ten.
// Entry points are the four slots of the level table in objective_tracking.c (lva_*).
#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_a.h"

s32 lva_initializeObjectTracking(void) {
    setHomingShotMaxSpeed(7.5f);
    addBooleanCountHandleWrapper(lva_completeGoalCount32, 0, 0, 0x32, 9);
    addBooleanCountHandleWrapper(lva_completeGoalCount31, 0, 0, 0x31, 7);
    addBooleanCountHandleWrapper(lva_completeGoalCount35, 0, 0, 0x35, 0xA);
    addBooleanCountHandleWrapper(lva_completeGoalCount36, 0, 0, 0x36, 0xC);
    addBooleanCountHandleWrapper(lva_completeGoalCount37, 0, 0, 0x37, 9);
    addBooleanCountHandleWrapper(lva_completeGoalCount38, 0, 0, 0x38, 6);
    addBooleanCountHandleWrapper(lva_playGoodShootingVoice, 0, 0, 0x32, 3);
    addBooleanCountHandleWrapper(lva_playGoodWorkVoice, 0, 0, 0x37, 0x18);
    addBooleanCountHandleWrapper(lva_playThoseAreCiviliansVoice, 0, 0, 0x33, 4);
    addBooleanCountHandleWrapper(lva_playCivilianWhatAreYouDoingVoice, 0, 0, 0x33, 7);
    addBooleanCountHandleWrapper(lva_playBlueOnesAreCivilianVoice, 0, 0, 0x33, 1);
    addBooleanCountHandleWrapper(lva_playScannerTroubleDialogue, 0, 0, 0x28, 1);
    addBooleanCountHandleWrapper(lva_playBespinReminderVoice, 0, 0, 0x29, 1);
    addBooleanCountHandleWrapper(lva_playIncomingTiesDialogue, 0, 0, 0x2D, 1);
    addBooleanCountHandleWrapper(lva_playImperialActivityVoice, 0, 0, 0x36, 0xC);
    addBooleanCountHandleWrapper(lva_playStickToObjectivesVoice, 0, 0, 0x64, 1);
    addBooleanCountHandleWrapper(lva_playCheckYourFireVoice1, 0, 0, 0x65, 1);
    addBooleanCountHandleWrapper(lva_playCheckYourFireVoice2, 0, 0, 0x66, 1);
    addBooleanCountHandleWrapper(lva_playGetBackToBaseVoice, 0, 0, 0x67, 1);
    addBooleanCountHandleWrapper(lva_playWhatAreYouDoingVoice, 0, 0, 0x68, 1);
    addBooleanCountHandleWrapper(lva_playCheckYourFireVoice3, 0, 0, 0x69, 1);
    addBooleanCountHandleWrapper(lva_playAdvancedLasersFoundLine, 0, 0, 0x74, 1);
    return 0;
}

void lva_playStickToObjectivesVoice(void) {
    playObjectiveVoiceLine1(0x11FU);
}

void lva_playCheckYourFireVoice1(void) {
    playObjectiveVoiceLine1(0x217U);
}

void lva_playCheckYourFireVoice2(void) {
    playObjectiveVoiceLine1(0xAAU);
}

void lva_playGetBackToBaseVoice(void) {
    playObjectiveVoiceLine1(0xB6U);
}

void lva_playWhatAreYouDoingVoice(void) {
    playObjectiveVoiceLine1(0xC4U);
}

void lva_playCheckYourFireVoice3(void) {
    playObjectiveVoiceLine1(0xAAU);
}

void lva_completeGoalCount32(void) {
    playObjectiveVoiceLine1(0x21EU);
    increaseObjectiveCount(0x63, 1);
}

void lva_completeGoalCount31(void) {
    playObjectiveVoiceLine1(0x21DU);
    increaseObjectiveCount(0x63, 1);
}

void lva_completeGoalCount35(void) {
    playObjectiveVoiceLine1(0xE5U);
    increaseObjectiveCount(0x63, 1);
}

void lva_completeGoalCount36(void) {
    playObjectiveVoiceLine1(0x21EU);
    increaseObjectiveCount(0x63, 1);
}

void lva_completeGoalCount37(void) {
    playObjectiveVoiceLine1(0xB1U);
    increaseObjectiveCount(0x63, 1);
}

void lva_completeGoalCount38(void) {
    playObjectiveVoiceLine1(0x21DU);
    increaseObjectiveCount(0x63, 1);
}

void lva_playGoodShootingVoice(void) {
    playObjectiveVoiceLine1(0x21CU);
}

void lva_playGoodWorkVoice(void) {
    playObjectiveVoiceLine1(0x259U);
}

void lva_playThoseAreCiviliansVoice(void) {
    playObjectiveVoiceLine1(0xECU);
}

void lva_playImperialActivityVoice(void) {
    playObjectiveVoiceLine2(0xEEU, 1.5f);
}

void lva_playBlueOnesAreCivilianVoice(void) {
    playObjectiveVoiceLine1(0x167U);
}

void lva_playCivilianWhatAreYouDoingVoice(void) {
    playObjectiveVoiceLine1(0xC4U);
}

void lva_playBespinReminderVoice(void) {
    playObjectiveVoiceLine1(0xEAU);
}

void lva_playScannerTroubleDialogue(void) {
    playObjectiveVoiceLine2(0x244U, 0.0f);
    playObjectiveVoiceLine2(0xEBU, 0.5f);
}

void lva_playIncomingTiesDialogue(void) {
    playObjectiveVoiceLine2(0x246U, 0.0f);
    playObjectiveVoiceLine2(0xEDU, 0.5f);
}

void lva_playAdvancedLasersFoundLine(void) {
    playObjectiveVoiceLine2(0x159U, 0.0f);
}

s32 lva_handlePlayerRespawn(void) {
    return 0;
}

s32 lva_calculateFriendliesSaved(void) {
    setFriendliesSaved(1 - getObjectiveCount(0x73));
    return 0;
}

s32 lva_checkComplexObjectives(f32 dt UNUSED) {
    if (getObjectiveCount(0x63) >= 6) {
        requestMissionComplete();
        playObjectiveVoiceLine2(0x21DU, 0.0f);
    }
    if (getObjectiveCount(0x33) >= 0xA) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x55U, 0.0f);
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_a", fake_func_8010619C);

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_lv_a[] = {
    0x00000000,
    0x45000009,
    0x00000000,
};
