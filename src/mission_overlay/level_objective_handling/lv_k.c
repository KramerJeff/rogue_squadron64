// Objective script for level 0x14 (LEVEL_ATST).
// lvk_checkComplexObjectives ends the mission once count 1 reaches 37: a win if count 2 is 15, a loss if
// boolean 4 is set, each through a delayed lvk_signalMission* timer handler.
// Entry points are the four lvk_* functions in the per-level table.

#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_k.h"

s32 gLvKMissionEnded;

const u8 lv_k_musicrng_levelsettings[32] = {
    "MUSICRNG_LevelSettings\x00\x00\x8F\xC2\x00\x24\x94\x43\x00\x00"
};

s32 lvk_checkComplexObjectives(f32 dt) {
    s32 boolean4;

    if (gLvKMissionEnded == 0) {
        if ((getObjectiveCount(1) == 0x25) && (getObjectiveCount(2) == 0xF)) {
            gLvKMissionEnded = 1;
            playStageMusicForNamedDatItem((char *)lv_k_musicrng_levelsettings, 0);
            triggerSoundCueByType(0);
            addTimerHandleWrapper(lvk_signalMissionWon, 5.5f);
        } else if (getObjectiveCount(1) == 0x25) {
            boolean4 = getObjectiveBoolean(4);
            if (boolean4 == 1) {
                gLvKMissionEnded = boolean4;
                playStageMusicForNamedDatItem((char *)lv_k_musicrng_levelsettings, 0);
                triggerSoundCueByType(1);
                addTimerHandleWrapper(lvk_signalMissionFailed, 4.5f);
            }
        }
        if ((getObjectiveBoolean(3) == 0) && (getObjectiveCount(3) > 0)) {
            if (getObjectiveCount(3) == (0xF - getObjectiveCount(2))) {
                setObjectiveBoolean(3, 1U);
            }
        }
    }
    return 0;
}

void lvk_signalMissionWon(void) {
    requestMissionComplete();
}

void lvk_signalMissionFailed(void) {
    requestMissionFailed();
}

s32 lvk_initializeObjectTracking(void) {
    addBooleanCountHandleWrapper(lvk_setBooleans10To24, 1, 1, 0, 0);
    gLvKMissionEnded = 0;
    return 0;
}

s32 lvk_handlePlayerRespawn(void) {
    return 0;
}

s32 lvk_calculateFriendliesSaved(void) {
    return 0;
}

void lvk_setBooleans10To24(void) {
    s32 i;

    for (i = 0xA; i < 0x19; i++) {
        setObjectiveBoolean(i, 1);
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_k", fake_func_80109618);
