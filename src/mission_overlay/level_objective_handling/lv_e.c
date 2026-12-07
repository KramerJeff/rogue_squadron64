// Objective script for level 0x0E, Moff Seerdon's Revenge on Thyferra (LEVEL_THYFERRA).
// lve_checkComplexObjectives does all the work: fail on civilian (count 0x1F) or bacta container (count 0x1E)
// losses, derived objective booleans, and a queue of one-shot voice lines gated by gLvEDialogueBusy and
// objective timer 7, ending with Moff Seerdon's arrival and his lines as his health drops.
// Locals named booleanNN hold getObjectiveBoolean(0xNN). Entry points: the four lve_* table functions.

#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_e.h"

s32 gLvEDialogueBusy;
s32 gLvEIntroLinePlayed;
s32 gLvEClusterSeekerLinePlayed;
s32 gLvEBactaLoss2LinePlayed;
s32 gLvEBactaLoss7LinePlayed;
s32 gLvEBactaLoss10LinePlayed;
s32 gLvECivilianLossLinePlayed;
s32 gLvESeerdonArrivalPlayed;
s32 gLvESeerdonTauntPlayed;
s32 gLvESeerdonHealthLine1Played;
s32 gLvESeerdonHealthLine2Played;
s32 gLvESeerdonHealthLine3Played;
s32 gLvESeerdonHealthLine4Played;
s32 gLvESeerdonHealthLine5Played;
s32 gLvEObjective3Completed;

s32 lve_initializeObjectTracking(void) {
    gLvEDialogueBusy = 0;
    gLvEIntroLinePlayed = 0;
    gLvEClusterSeekerLinePlayed = 0;
    gLvEBactaLoss2LinePlayed = 0;
    gLvEBactaLoss7LinePlayed = 0;
    gLvEBactaLoss10LinePlayed = 0;
    gLvECivilianLossLinePlayed = 0;
    gLvESeerdonArrivalPlayed = 0;
    gLvESeerdonTauntPlayed = 0;
    gLvESeerdonHealthLine1Played = 0;
    gLvESeerdonHealthLine2Played = 0;
    gLvESeerdonHealthLine3Played = 0;
    gLvESeerdonHealthLine4Played = 0;
    gLvESeerdonHealthLine5Played = 0;
    gLvEObjective3Completed = 0;
    setObjectiveBoolean(0x15, 1U);
    setObjectiveBoolean(0x16, 1U);
    setObjectiveBoolean(0x17, 1U);
    setObjectiveBoolean(0x18, 1U);
    setObjectiveBoolean(0x1C, 1U);
    setObjectiveBoolean(0x1D, 1U);
    setObjectiveBoolean(0x20, 1U);
    setObjectiveBoolean(0x21, 1U);
    setObjectiveBoolean(0x23, 1U);
    setObjectiveBoolean(0x24, 1U);
    setObjectiveBoolean(0x25, 1U);
    setObjectiveBoolean(0x28, 1U);
    setObjectiveBoolean(0x29, 1U);
    setObjectiveBoolean(0x2A, 1U);
    setObjectiveBoolean(0x2C, 1U);
    setObjectiveBoolean(0x2D, 1U);
    setObjectiveBoolean(0x2E, 1U);
    setObjectiveBoolean(0x2F, 1U);
    setObjectiveBoolean(0x30, 1U);
    setObjectiveBoolean(0x31, 1U);
    setObjectiveBoolean(0x32, 1U);
    setObjectiveBoolean(0x56, 1U);
    setObjectiveBoolean(0x57, 1U);
    setObjectiveBoolean(0x58, 1U);
    setObjectiveBoolean(0x59, 1U);
    setObjectiveBoolean(0x5A, 1U);
    setObjectiveBoolean(0x5B, 1U);
    setObjectiveBoolean(0x5C, 1U);
    setObjectiveBoolean(0x5D, 1U);
    setObjectiveTimer(7, 4.0f);
    setHomingCueTurnRate(7.5f);
    return 0;
}

s32 lve_checkComplexObjectives(f32 dt) {
    f32 temp_fs0;
    f32 var_a1;
    s32 boolean1A;
    s32 boolean1;
    s32 boolean3;
    s32 clusterSeekersFound;
    s32 seerdonArrived;
    u32 var_a0;

    if (getObjectiveCount(0x1F) >= 5) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x17C, 0.3f);
        return 0;
    }
    if (getObjectiveCount(0x1E) >= 0xD) {
        requestMissionFailed();
        playObjectiveVoiceLine2(0x17D, 0.3f);
        return 0;
    }
    if (getObjectiveBoolean(0x66) == 1) {
        activateObjectiveCompleteFlag(4);
        requestMissionComplete();
        playObjectiveVoiceLine2(0x1E1, 0.3f);
        return 0;
    }
    if ((getObjectiveCount(0xA) >= 0x1A) && (getObjectiveCount(0x1D) >= 0xE) && (gLvEObjective3Completed == 0)) {
        gLvEObjective3Completed = 1;
        activateObjectiveCompleteFlag(3);
    }
    if ((getObjectiveCount(0xA) >= 0x1A) && (getObjectiveBoolean(0x1A) == 0)) {
        setObjectiveBoolean(0x1A, 1U);
    }
    boolean1A = getObjectiveBoolean(0x1A);
    if (boolean1A == 1) {
        if ((getObjectiveBoolean(0x6C) == boolean1A) && (getObjectiveBoolean(0x33) == 0)) {
            setObjectiveBoolean(0x33, 1U);
        }
        if ((getObjectiveBoolean(0xD) == 1) && (getObjectiveBoolean(0x34) == 0)) {
            setObjectiveBoolean(0x34, 1U);
        }
        if ((getObjectiveBoolean(0x10) == 1) && (getObjectiveBoolean(0x35) == 0)) {
            setObjectiveBoolean(0x35, 1U);
        }
        if ((getObjectiveBoolean(0x13) == 1) && (getObjectiveBoolean(0x36) == 0)) {
            setObjectiveBoolean(0x36, 1U);
        }
    }
    boolean1 = getObjectiveBoolean(1);
    if ((boolean1 == 1) && (getObjectiveBoolean(2) == boolean1) && (getObjectiveBoolean(0x43) == 0)) {
        setObjectiveBoolean(0x43, 1U);
    }
    boolean3 = getObjectiveBoolean(3);
    if ((boolean3 == 1) && (getObjectiveBoolean(0x55) == boolean3) && (getObjectiveBoolean(0x44) == 0)) {
        setObjectiveBoolean(0x44, 1U);
    }
    if ((getObjectiveBoolean(4) == 1) && (getObjectiveBoolean(0x45) == 0)) {
        setObjectiveBoolean(0x45, 1U);
    }
    if ((getObjectiveCount(4) == 2) && (getObjectiveBoolean(0x46) == 0)) {
        setObjectiveBoolean(0x46, 1U);
    }
    if ((getObjectiveCount(5) == 2) && (getObjectiveBoolean(0x47) == 0)) {
        setObjectiveBoolean(0x47, 1U);
    }
    if ((getObjectiveCount(6) == 1) && (getObjectiveBoolean(0x48) == 0)) {
        setObjectiveBoolean(0x48, 1U);
    }
    if ((getObjectiveCount(7) == 5) && (getObjectiveBoolean(0x49) == 0)) {
        setObjectiveBoolean(0x49, 1U);
    }
    if ((getObjectiveCount(8) == 1) && (getObjectiveBoolean(0x4A) == 0)) {
        setObjectiveBoolean(0x4A, 1U);
    }
    if ((getObjectiveCount(9) == 1) && (getObjectiveBoolean(0x4B) == 0)) {
        setObjectiveBoolean(0x4B, 1U);
    }
    if ((getObjectiveCount(0xB) == 6) && (getObjectiveBoolean(0x4C) == 0)) {
        setObjectiveBoolean(0x4C, 1U);
    }
    if ((getObjectiveCount(0xC) == 2) && (getObjectiveBoolean(0x4D) == 0)) {
        setObjectiveBoolean(0x4D, 1U);
    }
    if ((getObjectiveCount(0xD) == 1) && (getObjectiveBoolean(0x4E) == 0)) {
        setObjectiveBoolean(0x4E, 1U);
    }
    if ((getObjectiveCount(0xE) == 3) && (getObjectiveBoolean(0x4F) == 0)) {
        setObjectiveBoolean(0x4F, 1U);
    }
    if ((gLvEDialogueBusy == 1) && (getObjectiveTimer(7) >= 6.0f)) {
        gLvEDialogueBusy = 0;
    }
    if (gLvEDialogueBusy == 0) {
        if (gLvEIntroLinePlayed == 0) {
            gLvEIntroLinePlayed = 1;
            gLvEDialogueBusy = 1;
            setObjectiveTimer(7, 4.0f);
            playObjectiveVoiceLine2(0x100, 0.3f);
            return 0;
        }
        clusterSeekersFound = getObjectiveBoolean(0xF);
        if ((clusterSeekersFound == 1) && (gLvEClusterSeekerLinePlayed == 0)) {
            gLvEClusterSeekerLinePlayed = clusterSeekersFound;
            gLvEDialogueBusy = clusterSeekersFound;
            setObjectiveTimer(7, 3.0f);
            playObjectiveVoiceLine2(0x29B, 0.3f);
            return 0;
        }
        if ((getObjectiveCount(0x1E) == 2) && (gLvEBactaLoss2LinePlayed == 0)) {
            gLvEBactaLoss2LinePlayed = 1;
            gLvEDialogueBusy = 1;
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x2AA, 0.3f);
            return 0;
        }
        if ((getObjectiveCount(0x1E) == 7) && (gLvEBactaLoss7LinePlayed == 0)) {
            gLvEBactaLoss7LinePlayed = 1;
            gLvEDialogueBusy = 1;
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x2A9, 0.3f);
            return 0;
        }
        if ((getObjectiveCount(0x1E) == 0xA) && (gLvEBactaLoss10LinePlayed == 0)) {
            gLvEBactaLoss10LinePlayed = 1;
            gLvEDialogueBusy = 1;
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x2A8, 0.3f);
            return 0;
        }
        if ((getObjectiveCount(0x1F) >= 2) && (gLvECivilianLossLinePlayed == 0)) {
            gLvECivilianLossLinePlayed = 1;
            gLvEDialogueBusy = 1;
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x179, 0.3f);
            return 0;
        }
        if ((getObjectiveCount(0xA) >= 0x1A) && (getObjectiveCount(0x1D) >= 0xE) && (getObjectiveCount(0x14) >= 4) && (getObjectiveBoolean(0x65) == 0) && (gLvESeerdonArrivalPlayed == 0)) {
            gLvESeerdonArrivalPlayed = 1;
            gLvEDialogueBusy = 1;
            activateObjectiveCompleteFlag(1);
            activateObjectiveCompleteFlag(2);
            setObjectiveBoolean(0x65, 1U);
            startCutsceneCamera("MOFF_SEERDON_CAMERA");
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x1D7U, 0.3f);
            triggerSoundCueByType(4);
            playStageMusicForNamedDatItem("MUSICRNG_LevelSettings", 1);
            return 0;
        }
        seerdonArrived = getObjectiveBoolean(0x65);
        if ((seerdonArrived == 1) && (gLvESeerdonTauntPlayed == 0)) {
            gLvESeerdonTauntPlayed = seerdonArrived;
            gLvEDialogueBusy = seerdonArrived;
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x17AU, 0.3f);
            playObjectiveVoiceLine2(0x1D8, 0.3f);
        } else {
            if ((getDatItemHealth("MOFF_SEERDON") < 0x3EA) && (gLvESeerdonHealthLine1Played == 0)) {
                gLvESeerdonHealthLine1Played = 1;
                gLvEDialogueBusy = 1;
                setObjectiveTimer(7, 0.0f);
                playObjectiveVoiceLine2(0x1D9, 0.3f);
            }
            else if ((getDatItemHealth("MOFF_SEERDON") < 0x322) && (gLvESeerdonHealthLine2Played == 0)) {
                gLvESeerdonHealthLine2Played = 1;
                gLvEDialogueBusy = 1;
                setObjectiveTimer(7, 0.0f);
                playObjectiveVoiceLine2(0x1DA, 0.3f);
            }
            else if ((getDatItemHealth("MOFF_SEERDON") < 0x25A) && (gLvESeerdonHealthLine3Played == 0)) {
                gLvESeerdonHealthLine3Played = 1;
                gLvEDialogueBusy = 1;
                setObjectiveTimer(7, 0.0f);
                playObjectiveVoiceLine2(0x1DC, 0.3f);
            }
            else if ((getDatItemHealth("MOFF_SEERDON") < 0x192) && (gLvESeerdonHealthLine4Played == 0)) {
                gLvESeerdonHealthLine4Played = 1;
                gLvEDialogueBusy = 1;
                setObjectiveTimer(7, 0.0f);
                playObjectiveVoiceLine2(0x1DE, 0.3f);
            }
            else if ((getDatItemHealth("MOFF_SEERDON") < 0xCA) && (gLvESeerdonHealthLine5Played == 0)) {
                gLvESeerdonHealthLine5Played = 1;
                gLvEDialogueBusy = 1;
                setObjectiveTimer(7, 0.0f);
                playObjectiveVoiceLine2(0x1DD, 0.3f);
            }
        }
    }
    return 0;
}

s32 lve_handlePlayerRespawn(void) {
    return 0;
}

s32 lve_calculateFriendliesSaved(void) {
    setFriendliesSaved(0x3B - (getObjectiveCount(0x1E) + getObjectiveCount(0x1F)));
    return 0;
}

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_lv_e[] = {
    0x00000000,
    0x45010005,
};

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_e", fake_func_80107EA4);
