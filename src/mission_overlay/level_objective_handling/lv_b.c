// Level 11, Escape from Fest (LEVEL_FEST): objective script.
// lvb_checkComplexObjectives runs the scripted speech and camera events (HeavyLifterShuttleCamera, FacilityCamera)
// one at a time behind a cooldown on objective timer 7, and wins once both bool 0x16 and bool 0x7C are reached;
// lvb_updateMusicTrack picks the MUSICRNG track. Entry points are the level table slots in objective_tracking.c.
#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_b.h"

s32 D_mission_overlay_8010D0F0;
s32 gLvBShuttleMusicState;
s32 gLvBBaseMusicTrack;
s32 gLvBMusicTrack;
f32 gLvBMusicHoldTimer;
s32 gLvBShuttleGoalFirst;
s32 gLvBGoal7CFirst;
s32 gLvBFirstGoalDone;
s32 gLvBFacilityCamPlayed;
s32 gLvBIntroSpeechPlayed;
s32 D_mission_overlay_8010D118;
s32 gLvBObjective3Completed;
s32 D_mission_overlay_8010D120;
s32 D_mission_overlay_8010D124;
s32 gLvBAtPtReached;
s32 D_mission_overlay_8010D12C;
s32 D_mission_overlay_8010D130;
s32 gLvBSpeechCooldownActive;

s32 lvb_initializeObjectTracking(void) {
    gLvBShuttleGoalFirst = 0;
    gLvBGoal7CFirst = 0;
    gLvBFirstGoalDone = 0;
    gLvBFacilityCamPlayed = 0;
    gLvBIntroSpeechPlayed = 0;
    D_mission_overlay_8010D118 = 0;
    gLvBObjective3Completed = 0;
    D_mission_overlay_8010D120 = 0;
    D_mission_overlay_8010D124 = 0;
    gLvBAtPtReached = 0;
    D_mission_overlay_8010D12C = 0;
    D_mission_overlay_8010D130 = 0;
    gLvBSpeechCooldownActive = 0;
    D_mission_overlay_8010D0F0 = 0;
    gLvBShuttleMusicState = 0;
    gLvBBaseMusicTrack = 3;
    gLvBMusicTrack = 3;
    gLvBMusicHoldTimer = 0;
    setObjectiveHiddenFlag(1, 2);
    exchangeTurretFireEnabled(0, 0U);
    exchangeTurretFireEnabled(1, 0U);
    setObjectiveBoolean(0xC, 1U);
    setHomingCueTurnRate(7.5f);
    addBooleanCountHandleWrapper(func_mission_overlay_80106B08, 0x37, 1, 0, 0);
    addBooleanCountHandleWrapper(func_mission_overlay_80106B40, 0, 0, 0xB, 4);
    addBooleanCountHandleWrapper(func_mission_overlay_80106B78, 0x5C, 1, 0, 0);
    return 0;
}

s32 lvb_checkComplexObjectives(f32 dt) {
    s32 goal7CWasFirst;
    s32 shuttleBool;
    s32 goal7CBool;
    s32 bool7B;
    s32 bool7D;
    s32 shuttleBoolB;
    s32 goal7CBoolB;
    s32 facilityBool;
    s32 bool2;
    s32 bool1;

    if (getObjectiveCount(0x56) >= 3) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x16BU, 1.0f);
        return 0;
    }
    if (getObjectiveCount(0x57) == 1) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x5DU, 1.0f);
        playObjectiveVoiceLine2(0x55U, 0.3f);
        return 0;
    }
    shuttleBool = getObjectiveBoolean(0x16);
    if ((shuttleBool == 1) && (gLvBFirstGoalDone == shuttleBool)) {
        goal7CWasFirst = gLvBGoal7CFirst;
        if (goal7CWasFirst == gLvBFirstGoalDone) {
            requestMissionComplete();
            triggerSoundCueByType(0);
            gLvBShuttleMusicState = goal7CWasFirst;
            activateObjectiveCompleteFlag(1);
            activateObjectiveCompleteFlag(4);
            setObjectiveHiddenFlag(0, 2);
            startCutsceneCamera("HeavyLifterShuttleCamera");
            playObjectiveVoiceLine2(0x24AU, 1.0f);
            return 0;
        }
    }
    goal7CBool = getObjectiveBoolean(0x7C);
    if ((goal7CBool == 1) && (gLvBFirstGoalDone == goal7CBool) && (gLvBShuttleGoalFirst == gLvBFirstGoalDone)) {
        requestMissionComplete();
        setObjectiveHiddenFlag(0, 2);
        activateObjectiveCompleteFlag(2);
        playObjectiveVoiceLine2(0x21EU, 1.0f);
        return 0;
    }
    if ((getObjectiveBoolean(0x16) == 1) && (getObjectiveBoolean(0x46) == 0)) {
        setObjectiveBoolean(0x46, 1U);
        setObjectiveBoolean(0x57, 1U);
        setObjectiveBoolean(0x58, 1U);
        setObjectiveBoolean(0x59, 1U);
    }
    if (getObjectiveBoolean(0x3D) == 0) {
        setObjectiveBoolean(0x3E, 0U);
    }
    bool7B = getObjectiveBoolean(0x7B);
    if ((bool7B == 1) && (D_mission_overlay_8010D12C == 0)) {
        D_mission_overlay_8010D12C = bool7B;
        exchangeTurretFireEnabled(0, 1U);
    }
    bool7D = getObjectiveBoolean(0x7D);
    if (bool7D == 1) {
        if (D_mission_overlay_8010D130 == 0) {
            D_mission_overlay_8010D130 = bool7D;
            exchangeTurretFireEnabled(1, 1U);
        }
    }
    if ((calculateDatItemDistanceToPlayer("AT_PT_01") <= 16.0f) || (calculateDatItemDistanceToPlayer("AT_PT_02") <= 16.0f) || (calculateDatItemDistanceToPlayer("AT_PT_03") <= 16.0f)) {
        if (gLvBAtPtReached == 0) {
            gLvBAtPtReached = 1;
            activateObjectiveCompleteFlag(1);
        }
    }
    if (gLvBSpeechCooldownActive == 1) {
        if (getObjectiveTimer(7) >= 12.0f) {
            gLvBSpeechCooldownActive = 0;
        }
    }
    if (gLvBSpeechCooldownActive == 0) {
        shuttleBoolB = getObjectiveBoolean(0x16);
        if ((shuttleBoolB == 1) && (gLvBFirstGoalDone == 0)) {
            gLvBFirstGoalDone = shuttleBoolB;
            gLvBShuttleGoalFirst = shuttleBoolB;
            gLvBSpeechCooldownActive = shuttleBoolB;
            triggerSoundCueByType(0);
            gLvBShuttleMusicState = shuttleBoolB;
            activateObjectiveCompleteFlag(1);
            activateObjectiveCompleteFlag(4);
            setObjectiveHiddenFlag(0, 2);
            startCutsceneCamera("HeavyLifterShuttleCamera");
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x24AU, 1.0f);
            playObjectiveVoiceLine2(0x16CU, 0.3f);
            setObjectiveBoolean(0x74, 1U);
            return 0;
        }
        goal7CBoolB = getObjectiveBoolean(0x7C);
        if ((goal7CBoolB == 1) && (gLvBFirstGoalDone == 0)) {
            gLvBGoal7CFirst = goal7CBoolB;
            gLvBFirstGoalDone = goal7CBoolB;
            gLvBSpeechCooldownActive = goal7CBoolB;
            setObjectiveHiddenFlag(0, 2);
            activateObjectiveCompleteFlag(2);
            setObjectiveTimer(7, 9.0f);
            playObjectiveVoiceLine2(0x21EU, 1.0f);
            return 0;
        }
        facilityBool = getObjectiveBoolean(0x7D);
        if ((facilityBool == 1)  && (gLvBFacilityCamPlayed == 0)) {
            gLvBFacilityCamPlayed = facilityBool;
            gLvBSpeechCooldownActive = facilityBool;
            triggerSoundCueByType(3);
            setObjectiveTimer(7, 9.0f);
            startCutsceneCamera("FacilityCamera");
            fadeOutSpeechForDatItem();
            playObjectiveVoiceLine2(0x21DU, 1.0f);
            return 0;
        } else {
            if (gLvBIntroSpeechPlayed == 0) {
                gLvBIntroSpeechPlayed = 1;
                gLvBSpeechCooldownActive = 1;
                setObjectiveTimer(7, 6.0f);
                playObjectiveVoiceLine2(0x108U, 0.3f);
                playObjectiveVoiceLine2(0x42U, 0.3f);
                playObjectiveVoiceLine2(0x9BU, 0.3f);
                playObjectiveVoiceLine2(0x25DU, 0.3f);
                playObjectiveVoiceLine2(0x2DU, 0.3f);
                return 0;
            }
            if (getObjectiveBoolean(1) == 0) {
                bool2 = getObjectiveBoolean(2);
                if ((bool2 == 1) && (D_mission_overlay_8010D118 == 0)) {
                    D_mission_overlay_8010D118 = bool2;
                    gLvBSpeechCooldownActive = bool2;
                    activateObjectiveCompleteFlag(1);
                    setObjectiveTimer(7, 3.0f);
                    playObjectiveVoiceLine2(0x169U, 1.0f);
                    return 0;
                }
            }
            bool1 = getObjectiveBoolean(1);
            if ((bool1 == 1) && (gLvBObjective3Completed == 0)) {
                gLvBObjective3Completed = bool1;
                gLvBSpeechCooldownActive = bool1;
                activateObjectiveCompleteFlag(3);
                setObjectiveTimer(7, 8.0f);
                playObjectiveVoiceLine2(0x248U, 0.5f);
                increaseObjectiveCount(0x2C, 2);
                return 0;
            }
            if ((getObjectiveCount(0x2C) == 2) && (D_mission_overlay_8010D120 == 0)) {
                D_mission_overlay_8010D120 = 1;
                gLvBSpeechCooldownActive = 1;
                setObjectiveTimer(7, 7.0f);
                playObjectiveVoiceLine2(0x16AU, 0.0f);
                return 0;
            }
            if ((D_mission_overlay_8010D118 == 1) && (D_mission_overlay_8010D124 == 0)) {
                D_mission_overlay_8010D124 = D_mission_overlay_8010D118;
                gLvBSpeechCooldownActive = D_mission_overlay_8010D118;
                setObjectiveTimer(7, 0.0f);
                playObjectiveVoiceLine2(0x92U, 7.0f);
                playObjectiveVoiceLine2(0x247U, 1.0f);
                return 0;
            }
        }
    }
    lvb_updateMusicTrack(dt);
    return 0;
}

void lvb_updateMusicTrack(f32 dt) {
    f32 unusedFloat;
    s32 shuttleMusicState;
    s32 bool1;

    if (D_mission_overlay_8010D0F0 == 0) {
        bool1 = getObjectiveBoolean(1);
        if (bool1 == 1) {
            if ((getObjectiveBoolean(0x64) == 0) || (getObjectiveBoolean(0x7D) == bool1)) {
                gLvBBaseMusicTrack = 0;
                D_mission_overlay_8010D0F0 = bool1;
                if (gLvBMusicTrack != 2) {
                    gLvBMusicTrack = 0;
                    playStageMusicForNamedDatItem("MUSICRNG_LevelSettings", 0);
                }
            }
        }
    }
    shuttleMusicState = gLvBShuttleMusicState;
    if (shuttleMusicState == 1) {
        gLvBShuttleMusicState = 2;
        gLvBBaseMusicTrack = shuttleMusicState;
        if (gLvBMusicTrack != 2) {
            gLvBMusicTrack = shuttleMusicState;
            playStageMusicForNamedDatItem("MUSICRNG_LevelSettings", 1);
        }
    }
    if ((getObjectiveBoolean(0x7C) == 0) && (getObjectiveBoolean(0x7D) == 1)) {
        if (getObjectiveBoolean(0x6F) != 0) {
            if (gLvBMusicTrack != 2) {
                gLvBMusicTrack = 2;
                playStageMusicForNamedDatItem("MUSICRNG_LevelSettings", 2);
            }
            gLvBMusicHoldTimer = 6.0f;
            return;
        }
        if (gLvBMusicTrack == 2) {
            gLvBMusicHoldTimer -= dt;
            if (gLvBMusicHoldTimer <= 0.0f) {
                gLvBMusicTrack = gLvBBaseMusicTrack;
                playStageMusicForNamedDatItem("MUSICRNG_LevelSettings", gLvBBaseMusicTrack);
            }
        }
    } else if (gLvBMusicTrack == 2) {
        gLvBMusicTrack = gLvBBaseMusicTrack;
        playStageMusicForNamedDatItem("MUSICRNG_LevelSettings", gLvBBaseMusicTrack);
    }
}

void func_mission_overlay_80106B08(void) {
    playObjectiveVoiceLine2(0xADU, 0.0f);
    playObjectiveVoiceLine2(0x11AU, 0.0f);
}

void func_mission_overlay_80106B40(void) {
    playObjectiveVoiceLine2(0x1F8U, 0.0f);
    playObjectiveVoiceLine2(0x11BU, 0.0f);
}

void func_mission_overlay_80106B78(void) {
    playObjectiveVoiceLine2(0x2F2U, 2.0f);
}

s32 lvb_handlePlayerRespawn(void) {
    return 0;
}

s32 lvb_calculateFriendliesSaved(void) {
    setFriendliesSaved(7 - (getObjectiveCount(0x56) + getObjectiveCount(0x58)));
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_b", fake_func_80106BE4);
