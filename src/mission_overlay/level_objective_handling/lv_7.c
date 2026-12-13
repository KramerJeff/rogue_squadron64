// Level 7, Assault on Kile II (LEVEL_KILEII): objective script.
// lv7_checkComplexObjectives (every frame) plays the cam_1 / cam_2 / cam_1c, Camera_Shuttle_01 and Wedge_Cam_1
// camera shots as the three goals (bools 0x61-0x63) complete, and sets mission complete once all three are done.
// Entry points are the four slots of the level table in objective_tracking.c (lv7_*).
#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_7.h"

s32 gLv7Cam1Played;
s32 gLv7Cam1cPlayed;
s32 gLv7Cam2Played;
s32 gLv7ShuttleCamPlayed;
s32 gLv7WedgeCamPlayed;

s32 lv7_checkComplexObjectives(f32 dt UNUSED) {
    s32 done61;
    s32 done62;
    s32 done63;
    s32 wedgeA62;
    s32 wedgeA63;
    s32 wedgeB61;
    s32 wedgeB63;
    s32 wedgeC61;
    s32 wedgeC62;

    done61 = getObjectiveBoolean(0x61);
    if ((done61 == 1) && (getObjectiveBoolean(0x62) == 0) && (getObjectiveBoolean(0x63) == 0) && (gLv7Cam2Played == 0)) {
        gLv7Cam2Played = done61;
        startCutsceneCamera("cam_2");
        setObjectiveBoolean(0x3D, 1U);
        playObjectiveVoiceLine2(0x8AU, 0.5f);
        playObjectiveVoiceLine2(0x11AU, 0.5f);
    }
    if (getObjectiveBoolean(0x61) == 0) {
        done62 = getObjectiveBoolean(0x62);
        if ((done62 == 1) && (getObjectiveBoolean(0x63) == 0) && (gLv7Cam1Played == 0)) {
            gLv7Cam1Played = done62;
            startCutsceneCamera("cam_1");
            setObjectiveBoolean(0x40, 1U);
            playObjectiveVoiceLine2(0x2A6U, 0.5f);
            playObjectiveVoiceLine2(0x8BU, 3.0f);
        }
    }
    if ((getObjectiveBoolean(0x61) == 0) && (getObjectiveBoolean(0x62) == 0)) {
        done63 = getObjectiveBoolean(0x63);
        if ((done63 == 1) && (gLv7Cam1cPlayed == 0)) {
            gLv7Cam1cPlayed = done63;
            startCutsceneCamera("cam_1c");
            setObjectiveBoolean(0x43, 1U);
            playObjectiveVoiceLine2(0x2A6U, 0.5f);
            playObjectiveVoiceLine2(0x8AU, 3.0f);
        }
    }
    if ((getObjectiveCount(0x14) >= 0x15) && (getObjectiveBoolean(0x61) == 0)) {
        setObjectiveBoolean(0x61, 1U);
        increaseObjectiveCount(0x63, 1);
        activateObjectiveCompleteFlag(2);
        setObjectiveBoolean(0x78, 1U);
    }
    if ((getObjectiveCount(0x1E) >= 0xA) && (getObjectiveBoolean(0x62) == 0)) {
        setObjectiveBoolean(0x62, 1U);
        increaseObjectiveCount(0x63, 1);
        activateObjectiveCompleteFlag(1);
        setObjectiveBoolean(0x79, 1U);
    }
    if ((getObjectiveCount(0x28) >= 6) && (getObjectiveBoolean(0x63) == 0)) {
        setObjectiveBoolean(0x63, 1U);
        increaseObjectiveCount(0x63, 1);
        activateObjectiveCompleteFlag(3);
        setObjectiveBoolean(0x7A, 1U);
    }
    if ((getObjectiveCount(0x28) >= 6) && (getObjectiveCount(0x1E) >= 0xA) && (getObjectiveBoolean(0x6A) == 0) && (gLv7ShuttleCamPlayed == 0)) {
        gLv7ShuttleCamPlayed = 1;
        setObjectiveBoolean(0x29, 1U);
        startCutsceneCamera("Camera_Shuttle_01");
        triggerSoundCueByType(3);
    }
    if (getObjectiveCount(0x14) == 0x13) {
        wedgeA62 = getObjectiveBoolean(0x62);
        if (wedgeA62 == 1) {
            wedgeA63 = getObjectiveBoolean(0x63);
            if ((wedgeA63 == wedgeA62) && (gLv7WedgeCamPlayed == 0)) {
                gLv7WedgeCamPlayed = wedgeA63;
                setObjectiveBoolean(0x32, 1U);
                startCutsceneCamera("Wedge_Cam_1");
                playObjectiveVoiceLine2(0x23DU, 0.0f);
                playObjectiveVoiceLine2(0x155U, 0.5f);
                playObjectiveVoiceLine2(0x89U, 0.0f);
                playObjectiveVoiceLine2(0x103U, 0.0f);
                playObjectiveVoiceLine2(0x156U, 0.5f);
                playObjectiveVoiceLine2(0x149U, 0.5f);
            }
        }
    }
    wedgeB61 = getObjectiveBoolean(0x61);
    if ((wedgeB61 == 1) && (getObjectiveCount(0x1E) == 8)) {
        wedgeB63 = getObjectiveBoolean(0x63);
        if ((wedgeB63 == wedgeB61) && (gLv7WedgeCamPlayed == 0)) {
            gLv7WedgeCamPlayed = wedgeB63;
            setObjectiveBoolean(0x32, 1U);
            startCutsceneCamera("Wedge_Cam_1");
            playObjectiveVoiceLine2(0x23DU, 0.0f);
            playObjectiveVoiceLine2(0x155U, 0.5f);
            playObjectiveVoiceLine2(0x89U, 0.0f);
            playObjectiveVoiceLine2(0x103U, 0.0f);
            playObjectiveVoiceLine2(0x156U, 0.5f);
            playObjectiveVoiceLine2(0x149U, 0.5f);
        }
    }
    wedgeC61 = getObjectiveBoolean(0x61);
    if (wedgeC61 == 1) {
        wedgeC62 = getObjectiveBoolean(0x62);
        if ((wedgeC62 == wedgeC61) && (getObjectiveCount(0x28) == 4) && (gLv7WedgeCamPlayed == 0)) {
            gLv7WedgeCamPlayed = wedgeC62;
            setObjectiveBoolean(0x32, 1U);
            startCutsceneCamera("Wedge_Cam_1");
            playObjectiveVoiceLine2(0x23DU, 0.0f);
            playObjectiveVoiceLine2(0x155U, 0.5f);
            playObjectiveVoiceLine2(0x89U, 0.0f);
            playObjectiveVoiceLine2(0x103U, 0.0f);
            playObjectiveVoiceLine2(0x156U, 0.5f);
            playObjectiveVoiceLine2(0x149U, 0.5f);
        }
    }
    if (getObjectiveCount(0x63) >= 3) {
        requestMissionComplete();
    }
    return 0;
}

s32 lv7_initializeObjectTracking(void) {
    gLv7Cam1Played = 0;
    gLv7Cam1cPlayed = 0;
    gLv7Cam2Played = 0;
    gLv7ShuttleCamPlayed = 0;
    gLv7WedgeCamPlayed = 0;
    setHomingShotMaxSpeed(7.5f);
    return 0;
}

s32 lv7_handlePlayerRespawn(void) {
    return 0;
}

s32 lv7_calculateFriendliesSaved(void) {
    setFriendliesSaved(-(getObjectiveCount(0x80) + getObjectiveCount(0x80)));
    return 0;
}
