// Objective script for level 0x10, Beggar's Canyon (LEVEL_BEGGARS_CANYON): the bonus race.
// lvg_checkComplexObjectives plays the intro, decides the race (Camera_Win / Camera_Lose, friendlies saved used
// as the result), fails on flying backwards twice, and runs lvg_updateRouteMusicAndEndCue.
// Locals named booleanN / booleanNrK hold getObjectiveBoolean(0xN) (rK = Kth read of the same boolean).
// Entry points are the four lvg_* functions in the per-level table.

#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_g.h"

s32 gLvGRouteMusicTrack;
s32 gLvGEndCuePlayed;
s32 gLvGIntroPlayed;
s32 gLvGRaceDecided;
s32 gLvGReverseWarned;
s32 D_mission_overlay_8010D1D4;
s32 D_mission_overlay_8010D1D8;
s32 D_mission_overlay_8010D1DC;

s32 lvg_checkComplexObjectives(f32 dt) {
    s32 boolean3r1;
    s32 boolean9r2;
    s32 boolean6;
    s32 boolean8r2;
    s32 boolean3r4;
    s32 boolean14;
    s32 boolean15;
    s32 boolean16;
    s32 boolean7r1;
    s32 boolean3r2;
    s32 boolean8r1;
    s32 boolean3r3;
    s32 boolean9r1;
    s32 boolean5;
    s32 boolean7r2;
    s32 boolean4;

    if ((isMissionRetry() == 0) && (gLvGIntroPlayed == 0)) {
        gLvGIntroPlayed = 1;
        playObjectiveVoiceLine2(0x17EU, 0.0f);
        playObjectiveVoiceLine2(0x17FU, 0.0f);
        playObjectiveVoiceLine2(0x26AU, 0.0f);
        playObjectiveVoiceLine2(0x39U, 0.0f);
        playObjectiveVoiceLine2(0x180U, 0.0f);
        playObjectiveVoiceLine2(0x252U, 0.0f);
    }
    boolean3r1 = getObjectiveBoolean(3);
    if (boolean3r1 == 1) {
        boolean7r1 = getObjectiveBoolean(7);
        if ((boolean7r1 == boolean3r1) && (gLvGRaceDecided == 0)) {
            requestMissionComplete();
            startCutsceneCamera("Camera_Win");
            playObjectiveVoiceLine2(0x182U, 0.0f);
            playObjectiveVoiceLine2(0x253U, 0.0f);
            playObjectiveVoiceLine2(0x148U, 0.0f);
            setObjectiveBoolean(0xB, 1U);
            setFriendliesSaved(3);
            gLvGRaceDecided = boolean7r1;
        }
    }
    boolean3r2 = getObjectiveBoolean(3);
    if (boolean3r2 == 1) {
        boolean8r1 = getObjectiveBoolean(8);
        if ((boolean8r1 == boolean3r2) && (gLvGRaceDecided == 0)) {
            requestMissionComplete();
            startCutsceneCamera("Camera_Win");
            playObjectiveVoiceLine2(0x181U, 0.0f);
            setObjectiveBoolean(0xB, 1U);
            setFriendliesSaved(2);
            gLvGRaceDecided = boolean8r1;
        }
    }
    boolean3r3 = getObjectiveBoolean(3);
    if (boolean3r3 == 1) {
        boolean9r1 = getObjectiveBoolean(9);
        if ((boolean9r1 == boolean3r3) && (gLvGRaceDecided == 0)) {
            requestMissionComplete();
            startCutsceneCamera("Camera_Win");
            playObjectiveVoiceLine2(0x181U, 0.0f);
            setObjectiveBoolean(0xB, 1U);
            setFriendliesSaved(1);
            gLvGRaceDecided = boolean9r1;
        }
    }
    boolean5 = getObjectiveBoolean(5);
    if (boolean5 == 1) {
        boolean7r2 = getObjectiveBoolean(7);
        if ((boolean7r2 == boolean5) && (gLvGRaceDecided == 0)) {
            requestMissionFailed();
            startCutsceneCamera("Camera_Lose");
            playObjectiveVoiceLine2(0x3AU, 0.0f);
            setObjectiveBoolean(0xA, 1U);
            setFriendliesSaved(0);
            gLvGRaceDecided = boolean7r2;
        }
    }
    boolean4 = getObjectiveBoolean(4);
    if (boolean4 == 1) {
        boolean9r2 = getObjectiveBoolean(9);
        if ((boolean9r2 == boolean4) && (gLvGRaceDecided == 0)) {
            requestMissionFailed();
            startCutsceneCamera("Camera_Lose");
            playObjectiveVoiceLine2(0x3AU, 0.0f);
            setObjectiveBoolean(0xA, 1U);
            setFriendliesSaved(0);
            gLvGRaceDecided = boolean9r2;
        }
    }
    boolean6 = getObjectiveBoolean(6);
    if (boolean6 == 1) {
        boolean8r2 = getObjectiveBoolean(8);
        if ((boolean8r2 == boolean6) && (gLvGRaceDecided == 0)) {
            requestMissionFailed();
            startCutsceneCamera("Camera_Lose");
            playObjectiveVoiceLine2(0x3AU, 0.0f);
            playObjectiveVoiceLine2(0x143U, 0.0f);
            setObjectiveBoolean(0xA, 1U);
            setFriendliesSaved(0);
            gLvGRaceDecided = boolean8r2;
        }
    }
    boolean3r4 = getObjectiveBoolean(3);
    if ((boolean3r4 == 1) && (getObjectiveBoolean(8) == 0) && (getObjectiveBoolean(9) == 0) && (getObjectiveBoolean(7) == 0) && (gLvGRaceDecided == 0)) {
        requestMissionFailed();
        startCutsceneCamera("Camera_Lose");
        playObjectiveVoiceLine2(0x26BU, 0.0f);
        playObjectiveVoiceLine2(0x3AU, 0.0f);
        gLvGRaceDecided = boolean3r4;
        setObjectiveBoolean(0xA, 1U);
        setFriendliesSaved(0);
    }
    if ((getScaledPlayerCraftSpeed() < -24.0f) && (gLvGReverseWarned == 0)) {
        gLvGReverseWarned = 1;
        playObjectiveVoiceLine1(0x26BU);
        increaseObjectiveCount(2, 1);
        addTimerHandleWrapper(lvg_clearReverseWarning, 1.5f);
    }
    if (getObjectiveCount(2) >= 2) {
        requestMissionFailed();
        startCutsceneCamera("Camera_Lose");
        playObjectiveVoiceLine2(0x26BU, 0.0f);
        playObjectiveVoiceLine2(0x3AU, 0.0f);
        gLvGRaceDecided = 1;
        setObjectiveBoolean(0xA, 1U);
        setFriendliesSaved(0);
    }
    boolean14 = getObjectiveBoolean(0x14);
    if ((boolean14 == 1) && (D_mission_overlay_8010D1D4 == 0)) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x1F0U, 0.0f);
        D_mission_overlay_8010D1D4 = boolean14;
    }
    boolean15 = getObjectiveBoolean(0x15);
    if ((boolean15 == 1) && (D_mission_overlay_8010D1D8 == 0)) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x1F0U, 0.0f);
        D_mission_overlay_8010D1D8 = boolean15;
    }
    boolean16 = getObjectiveBoolean(0x16);
    if ((boolean16 == 1) && (D_mission_overlay_8010D1DC == 0)) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x1F0U, 0.0f);
        D_mission_overlay_8010D1DC = boolean16;
    }
    lvg_updateRouteMusicAndEndCue(dt);
    return 0;
}

void lvg_clearReverseWarning(void) {
    gLvGReverseWarned = 0;
}

const u8 lv_g_musicrng_levelsettings[36] = {
    "MUSICRNG_LevelSettings\x00\x24\x94\x43\x00\x00\x00\x60\x20\x21\x0C\x01\x53\x78"
};

void lvg_updateRouteMusicAndEndCue(f32 dt) {
    s32 var_a0;
    s32 var_v0;

    if (gLvGRouteMusicTrack == 0) {
        if (getObjectiveBoolean(9) != 0) {
            gLvGRouteMusicTrack = 1;
        } else if (getObjectiveBoolean(8) != 0) {
            gLvGRouteMusicTrack = 2;
        } else if (getObjectiveBoolean(7) != 0) {
            gLvGRouteMusicTrack = 3;
        }
        playStageMusicForNamedDatItem(lv_g_musicrng_levelsettings, gLvGRouteMusicTrack);
    } else if (gLvGEndCuePlayed == 0) {
        if (getObjectiveBoolean(3) != 0) {
            gLvGEndCuePlayed = 1;
            triggerSoundCueByType(0);
        } else if (gLvGRaceDecided != 0) {
            gLvGEndCuePlayed = 1;
            triggerSoundCueByType(1);
        }
    }
}

s32 lvg_initializeObjectTracking(void) {
    gLvGIntroPlayed = 0;
    gLvGRaceDecided = 0;
    gLvGReverseWarned = 0;
    D_mission_overlay_8010D1D4 = 0;
    D_mission_overlay_8010D1D8 = 0;
    D_mission_overlay_8010D1DC = 0;
    gLvGRouteMusicTrack = 0;
    gLvGEndCuePlayed = 0;
    return 0;
}

s32 lvg_handlePlayerRespawn(void) {
    return 0;
}

s32 lvg_calculateFriendliesSaved(void) {
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_g", fake_func_80108B8C);
