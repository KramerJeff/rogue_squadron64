// Objective script for level 4, Liberation of Gerrard V (LEVEL_GERRARDV): row 4 of the per-level table in
// objective_tracking.c. The handlers play Gold Squadron (Y-wing) chatter and the 128th TIE Interceptor cutscene;
// lv4_checkComplexObjectives decides failure and success and drives the scripted Y_Wing_uno/dos/tres damage
// off count 0x1F (gLv4CoverCallArmed, gLv4YWing*Damage*).
#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_4.h"

s32 gLv4Objective3Done;
s32 gLv4KasanMoorWarningPlayed;
s32 gLv4ImClearVoicePlayed;
s32 gLv4CoverCallArmed;
s32 gLv4YWingUnoDamageArmed;
s32 gLv4ShuttleFailureTriggered;
s32 gLv4YWingDosDamageQueued;
s32 gLv4YWingTresDamageQueued;

s32 lv4_initializeObjectTracking(void) {
    gLv4Objective3Done = 0;
    gLv4KasanMoorWarningPlayed = 0;
    gLv4ImClearVoicePlayed = 0;
    gLv4CoverCallArmed = 0;
    gLv4YWingUnoDamageArmed = 0;
    gLv4ShuttleFailureTriggered = 0;
    gLv4YWingDosDamageQueued = 0;
    gLv4YWingTresDamageQueued = 0;
    addBooleanCountHandleWrapper(lv4_playOneDownVoice, 0xA, 1, 0, 0);
    addBooleanCountHandleWrapper(lv4_playNiceShotVoice, 0x1E, 1, 0, 0);
    addBooleanCountHandleWrapper(lv4_playAttackSpeedVoice, 2, 1, 0, 0);
    addBooleanCountHandleWrapper(lv4_startInterceptorCutscene, 0xC, 1, 0, 0);
    addBooleanCountHandleWrapper(lv4_playFirstYWingLostVoice, 0, 0, 0xF, 1);
    addBooleanCountHandleWrapper(lv4_playSecondYWingLostVoice, 0, 0, 0xF, 2);
    addBooleanCountHandleWrapper(lv4_playGoldSquadronLostVoice, 0, 0, 0xF, 3);
    addBooleanCountHandleWrapper(lv4_playGoodWorkVoice, 0, 0, 0x1D, 2);
    addBooleanCountHandleWrapper(lv4_completeObjective3, 3, 1, 0, 0);
    addBooleanCountHandleWrapper(lv4_playBombUpgradeVoice, 4, 1, 0, 0);
    addTimerHandleWrapper(lv4_armCoverCall, 7.0f);
    playObjectiveVoiceLine2(0x2A2U, 2.0f);
    return 0;
}

s32 lv4_checkComplexObjectives(f32 dt UNUSED) {
    s32 bool0C;
    s32 bool20;
    s32 bool1A;
    s32 count1F;

    if (getObjectiveCount(0x10) >= 3) {
        requestMissionFailed();
    }
    if (getObjectiveCount(0xF) >= 3) {
        requestMissionFailed();
    }
    if ((getObjectiveCount(0x1C) > 0) && (gLv4Objective3Done == 1)) {
        requestMissionComplete();
        activateObjectiveCompleteFlag(1);
        activateObjectiveCompleteFlag(2);
    }
    bool0C = getObjectiveBoolean(0xC);
    if (bool0C == 1) {
        bool20 = getObjectiveBoolean(0x20);
        if ((bool20 == bool0C) && (gLv4KasanMoorWarningPlayed == 0)) {
            gLv4KasanMoorWarningPlayed = bool20;
            playObjectiveVoiceLine2(0x31U, 2.0f);
            playObjectiveVoiceLine2(0x143U, 0.5f);
        }
    }
    if ((getObjectiveCount(0x1D) >= 3) && (getObjectiveCount(0x1E) >= 3) && (gLv4ImClearVoicePlayed == 0)) {
        gLv4ImClearVoicePlayed = 1;
        playObjectiveVoiceLine1(7U);
    }
    bool1A = getObjectiveBoolean(0x1A);
    if ((bool1A == 1) && (gLv4ShuttleFailureTriggered == 0)) {
        gLv4ShuttleFailureTriggered = bool1A;
        requestMissionFailed();
        playObjectiveVoiceLine1(0xCU);
    }
    if (getObjectiveBoolean(0xC) == 0) {
        count1F = getObjectiveCount(0x1F);
        if ((count1F == 1) && (gLv4CoverCallArmed == count1F)) {
            playObjectiveVoiceLine2(0xBU, 1.0f);
            addTimerHandleWrapper(lv4_armYWingUnoDamage, 5.0f);
            gLv4CoverCallArmed = 0;
        }
    }
    if ((getObjectiveBoolean(0xC) == 0) && (getObjectiveCount(0x1F) == 2) && (gLv4YWingUnoDamageArmed == 1)) {
        gLv4YWingUnoDamageArmed = 0;
        addTimerHandleWrapper(lv4_damageYWingUno, 2.0f);
    }
    if ((getObjectiveBoolean(0xC) == 0) && (getObjectiveCount(0x1F) == 3) && (gLv4YWingDosDamageQueued == 0)) {
        gLv4YWingDosDamageQueued = 1;
        addTimerHandleWrapper(lv4_damageYWingDos, 2.0f);
    }
    if ((getObjectiveBoolean(0xC) == 0) && (getObjectiveCount(0x1F) == 5) && (gLv4YWingTresDamageQueued == 0)) {
        gLv4YWingTresDamageQueued = 1;
        addTimerHandleWrapper(lv4_damageYWingTres, 2.0f);
    }
    return 0;
}

void lv4_playOneDownVoice(void) {
    playObjectiveVoiceLine1(0xAU);
}

void lv4_playFirstYWingLostVoice(void) {
    if (getObjectiveCount(0x1E) >= 3) {
        playObjectiveVoiceLine2(0xB, 1.0f);
    } else {
        playObjectiveVoiceLine2(0xBU, 1.0f);
        playObjectiveVoiceLine2(0x2A1, 0.0f);
    }
}

void lv4_playSecondYWingLostVoice(void) {
    if (getObjectiveCount(0x1E) >= 3) {
        playObjectiveVoiceLine2(0x33, 0.5f);
    } else {
        playObjectiveVoiceLine2(0x33U, 0.5f);
        playObjectiveVoiceLine2(0x2A1, 0.0f);
    }
}

void lv4_playGoldSquadronLostVoice(void) {
    playObjectiveVoiceLine2(0x34U, 1.0f);
}

void lv4_playGoodWorkVoice(void) {
    playObjectiveVoiceLine2(0x28U, 0.75f);
}

void lv4_playNiceShotVoice(void) {
    playObjectiveVoiceLine2(0x27U, 1.0f);
}

void lv4_startInterceptorCutscene(void) {
    startCutsceneCamera("Cut_Camera");
    playObjectiveVoiceLine2(0x238U, 0.0f);
    playObjectiveVoiceLine2(0x30U, 0.0f);
    playObjectiveVoiceLine2(0x142U, 0.0f);
    addTimerHandleWrapper(lv4_sendYWingsTowardIntercity, 2.0f);
    addTimerHandleWrapper(lv4_damageCutsceneTies, 7.0f);
    triggerSoundCueByType(3);
    setObjectiveBoolean(0x6F, 1U);
}

void lv4_sendYWingsTowardIntercity(void) {
    initAnchoredActorTowardNamedDatItem("Y_Wing_uno", "y_wing_intercity");
    initAnchoredActorTowardNamedDatItem("Y_Wing_dos", "y_wing_intercity");
    initAnchoredActorTowardNamedDatItem("Y_Wing_tres", "y_wing_intercity");
}

void lv4_damageCutsceneTies(void) {
    dealDamagetoDatItem("cut_tie_int1", 2U);
    dealDamagetoDatItem("cut_tie_int2", 2U);
}

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_lv_4[] = {
    0x8FC20024,
    0x24030080,
    0xA043000A,
};

void lv4_completeObjective3(void) {
    gLv4Objective3Done = 1;
    playObjectiveVoiceLine2(0x27U, 2.0f);
    activateObjectiveCompleteFlag(3);
}

void lv4_playBombUpgradeVoice(void) {
    playObjectiveVoiceLine2(0x32U, 2.0f);
}

void lv4_playAttackSpeedVoice(void) {
    playObjectiveVoiceLine2(0xFEU, 1.0f);
}

void lv4_armYWingUnoDamage(void) {
    gLv4YWingUnoDamageArmed = 1;
}

void lv4_armCoverCall(void) {
    gLv4CoverCallArmed = 1;
}

void lv4_damageYWingUno(void) {
    dealDamagetoDatItem("Y_Wing_uno", 0xD3U);
}

void lv4_damageYWingDos(void) {
    dealDamagetoDatItem("Y_Wing_dos", 0xD3U);
}

void lv4_damageYWingTres(void) {
    dealDamagetoDatItem("Y_Wing_tres", 0xD3U);
}

s32 lv4_handlePlayerRespawn(void) {
    return 0;
}

s32 lv4_calculateFriendliesSaved(void) {
    setFriendliesSaved(6 - (getObjectiveCount(0x28) + getObjectiveCount(0xF)));
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_4", fake_func_80103D08);
