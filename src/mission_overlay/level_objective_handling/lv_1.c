// Objective script for level 1, Rendezvous on Barkhesh (LEVEL_BARKHESH): row 1 of the per-level table in
// objective_tracking.c. The handlers play the convoy radio chatter; lv1_checkComplexObjectives fails the mission
// when count 0xD (convoy losses) reaches 5 and succeeds on boolean 6, latching gLv1MissionEnded.
#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_1.h"

s32 D_mission_overlay_8010B6B0 = 0;
// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
u32 data_pad_lv_1[] = {
    0xC46000E8,
    0xC4820004,
    0x46020002,
};

s32 gLv1MissionEnded;
s32 D_mission_overlay_8010D044;

s32 lv1_initializeObjectTracking(void) {
    gLv1MissionEnded = 0;
    D_mission_overlay_8010D044 = 0;
    D_mission_overlay_8010B6B0 = 1;
    playObjectiveVoiceLine2(0x2FU, 2.0f);
    playObjectiveVoiceLine2(0x100U, 0.0f);
    addBooleanCountHandleWrapper(lv1_playWheresOurCoverVoice, 0, 0, 0xD, 2);
    addBooleanCountHandleWrapper(lv1_playConvoyFailingVoice, 0, 0, 0xD, 3);
    addBooleanCountHandleWrapper(lv1_announceConvoyStart, 7, 1, 0, 0);
    addBooleanCountHandleWrapper(lv1_playGoodShootingVoice, 0, 0, 0xA, 1);
    addBooleanCountHandleWrapper(lv1_playStayWithConvoyVoice, 0, 0, 0x32, 1);
    addBooleanCountHandleWrapper(lv1_playWatchForFightersVoice, 5, 1, 0, 0);
    addBooleanCountHandleWrapper(lv1_playGoodShootingAndStayVoices, 0xE, 1, 0, 0);
    gLv1MissionEnded = 0;
    D_mission_overlay_8010D044 = 0;
    return 0;
}

void lv1_playWheresOurCoverVoice(void) {
    playObjectiveVoiceLine2(0xBU, 0.0f);
}

// There's a bunch of padding junk in the ROM after this string,
// but we can't just dump it in the function like normal because the compiler will
// append another `\0` to the end. But this string is already aligned to the 16 byte
// boundary, so that extra `\0` pushes it over limit and now there needs to be another
// 15 bytes of padding that shoves everything out of place
// So instead we have to pull some shenanigans to make things play nice
// If matching isn't a concern, see the comment in `lv1_announceConvoyStart`
const char padded_string_lv_1[32] = {
    "MUSICRNG_ConvoyStart\x00\x68\x00\x03\xA8\x48\x00\x00\xB8\x48\x00\x03"
};

void lv1_announceConvoyStart(void) {
    playObjectiveVoiceLine2(0x4CU, 0.0f);
    playObjectiveVoiceLine2(0x29CU, 3.0f);
    playStageMusicForNamedDatItem(padded_string_lv_1, 0);
    // If matching isn't a concern, use this instead of the call above
    //playStageMusicForNamedDatItem("MUSICRNG_ConvoyStart", 0);
}

void lv1_playGoodShootingVoice(void) {
    playObjectiveVoiceLine2(0x21CU, 1.0f);
}

void lv1_playStayWithConvoyVoice(void) {
    playObjectiveVoiceLine2(0x4DU, 0.5f);
}

void lv1_playWatchForFightersVoice(void) {
    playObjectiveVoiceLine2(0x1F8U, 0.3f);
}

void lv1_playConvoyFailingVoice(void) {
    playObjectiveVoiceLine2(0x22CU, 0.5f);
}

void lv1_playGoodShootingAndStayVoices(void) {
    playObjectiveVoiceLine2(0x21CU, 0.0f);
    playObjectiveVoiceLine2(0x4DU, 2.0f);
}

s32 lv1_handlePlayerRespawn(void) {
    return 0;
}

s32 lv1_calculateFriendliesSaved(void) {
    setFriendliesSaved(0x13 - (getObjectiveCount(0x28) + getObjectiveCount(0xD) + getObjectiveCount(0x29)));
    return 0;
}

s32 lv1_checkComplexObjectives(f32 dt UNUSED) {
    s32 bool06;

    if (gLv1MissionEnded == 0) {
        if (getObjectiveCount(0xD) >= 5) {
            requestMissionFailed();
            playObjectiveVoiceLine2(0x50U, 1.0f);
            gLv1MissionEnded = 1;
        }
        bool06 = getObjectiveBoolean(6);
        if (bool06 == 1) {
            gLv1MissionEnded = bool06;
            requestMissionComplete();
            activateObjectiveCompleteFlag(1);
        }
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_1", fake_func_80101CCC);
