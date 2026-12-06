#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_0.h"

s32 D_mission_overlay_8010B690 = 0;
s32 D_mission_overlay_8010B694 = 0;
s32 D_mission_overlay_8010B698 = 0;
s32 D_mission_overlay_8010B69C = 0;
s32 D_mission_overlay_8010B6A0 = 0;
s32 D_mission_overlay_8010B6A4 = 0;
s32 D_mission_overlay_8010B6A8 = 0;
// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
u32 data_pad_lv_0 = 0x8FC50050;

s32 lv0_initializeObjectTracking(void) {
    D_mission_overlay_8010B690 = 0;
    D_mission_overlay_8010B694 = 0;
    D_mission_overlay_8010B698 = 0;
    D_mission_overlay_8010B69C = 0;
    D_mission_overlay_8010B6A0 = 0;
    D_mission_overlay_8010B6A4 = 0;
    D_mission_overlay_8010B6A8 = 0;
    setObjectiveBoolean(0x61, 1U);
    setObjectiveBoolean(0x62, 1U);
    setObjectiveBoolean(5, 1U);
    addBooleanCountHandleWrapper(func_mission_overlay_80101934, 0, 0, 1, 0x15);
    addBooleanCountHandleWrapper(func_mission_overlay_801018EC, 0, 0, 0x14, 1);
    setLevelObjectTrackingScalar(7.5f);
    setObjectiveBoolean(0x3C, 1U);
    setObjectiveTimer(2, 0.0f);
    setObjectiveHiddenFlag(1, 1);
    setObjectiveHiddenFlag(1, 2);
    setObjectiveHiddenFlag(1, 3);
    setObjectiveHiddenFlag(1, 4);
    return 0;
}

s32 lv0_checkComplexObjectives(f32 dt) {
    if (getObjectiveCount(2) >= 3) {
        setHudEnableBit4();
        playObjectiveVoiceLine2(0x229, 0.3f);
        return 0;
    }
    if (getObjectiveCount(3) >= 9) {
        setHudEnableBit4();
        playObjectiveVoiceLine2(0x22A, 0.3f);
        return 0;
    }
    if (getObjectiveCount(0xA) >= 6) {
        activateObjectiveCompleteFlag(3);
        activateObjectiveCompleteFlag(4);
        setHudEnableBit8();
        return 0;
    }
    if (getObjectiveTimer(2) >= 29.0f && calculateDatItemDistanceToPlayer("ROGUE_10") >= 32.0f && getDatItemHealth("ROGUE_10") > 0) {
        dealDamagetoDatItem("ROGUE_10", 0x1E);
    }
    if (getObjectiveTimer(6) >= 6.0f) {
        if (getObjectiveBoolean(0x3C) == 1 && D_mission_overlay_8010B6A4 == 1) {
            setObjectiveBoolean(0x3C, 0);
            setObjectiveBoolean(0x3D, 1);
        }
    }
    if (getObjectiveBoolean(0x1F) == 1 && getObjectiveBoolean(0x18) == 1 && getObjectiveBoolean(0x19) == 1 && getObjectiveBoolean(0x33) == 0) {
        setObjectiveBoolean(0x33, 1);
    }
    if (getObjectiveBoolean(0x26) == 1 && getObjectiveBoolean(0x27) == 1 && getObjectiveBoolean(0x1B) == 1 && getObjectiveBoolean(0x1C) == 1 && getObjectiveBoolean(0x1D) == 1 && getObjectiveBoolean(0x34) == 0) {
        setObjectiveBoolean(0x34, 1);
    }
    if (getObjectiveBoolean(0x20) == 1 && getObjectiveBoolean(0x21) == 1 && getObjectiveBoolean(0x28) == 1 && getObjectiveBoolean(0x29) == 1 && getObjectiveBoolean(0x2A) == 1 && getObjectiveBoolean(0x2B) == 1 && getObjectiveBoolean(0x35) == 0) {
        setObjectiveBoolean(0x35, 1);
    }
    if (getObjectiveBoolean(0x22) == 1 && getObjectiveBoolean(0x23) == 1 && getObjectiveBoolean(0x2D) == 1 && getObjectiveBoolean(0x2E) == 1 && getObjectiveBoolean(0x2F) == 1 && getObjectiveBoolean(0x36) == 0) {
        setObjectiveBoolean(0x36, 1);
    }
    if (getObjectiveBoolean(0x24) == 1 && getObjectiveBoolean(0x25) == 1 && getObjectiveBoolean(0x37) == 0) {
        setObjectiveBoolean(0x37, 1);
    }
    if (getObjectiveBoolean(0x18) == 1 && getObjectiveBoolean(0x19) == 1 && getObjectiveBoolean(0x1A) == 0) {
        setObjectiveBoolean(0x1A, 1);
    }
    if (getObjectiveBoolean(0x1B) == 1 && getObjectiveBoolean(0x1C) == 1 && getObjectiveBoolean(0x1D) == 1 && getObjectiveBoolean(0x1E) == 0) {
        setObjectiveBoolean(0x1E, 1);
    }
    if (getObjectiveBoolean(0x28) == 1 && getObjectiveBoolean(0x29) == 1 && getObjectiveBoolean(0x2A) == 1 && getObjectiveBoolean(0x2B) == 1 && getObjectiveBoolean(0x2C) == 0) {
        setObjectiveBoolean(0x2C, 1);
    }
    if (getObjectiveBoolean(0x2D) == 1 && getObjectiveBoolean(0x2E) == 1 && getObjectiveBoolean(0x2F) == 1 && getObjectiveBoolean(0x30) == 0) {
        setObjectiveBoolean(0x30, 1);
    }
    if (D_mission_overlay_8010B6A8 == 1) {
        if (getObjectiveTimer(7) >= 6.0f) {
            D_mission_overlay_8010B6A8 = 0;
        }
    }
    if (D_mission_overlay_8010B6A8 == 0) {
        if (D_mission_overlay_8010B690 == 0) {
            D_mission_overlay_8010B690 = 1;
            D_mission_overlay_8010B6A8 = 1;
            setObjectiveTimer(7, 5.0f);
            return 0;
        }
        if (D_mission_overlay_8010B690 == 1 && D_mission_overlay_8010B694 == 0) {
            D_mission_overlay_8010B694 = 1;
            D_mission_overlay_8010B6A8 = 1;
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x224, 0.3f);
            return 0;
        }
        if (D_mission_overlay_8010B694 == 1 && D_mission_overlay_8010B698 == 0) {
            D_mission_overlay_8010B698 = 1;
            D_mission_overlay_8010B6A8 = 1;
            setObjectiveTimer(7, 5.0f);
            setObjectiveHiddenFlag(0, 1);
            setObjectiveHiddenFlag(0, 2);
            return 0;
        }
        if (getObjectiveBoolean(0x1F) == 0 && getObjectiveBoolean(5) == 0 && getObjectiveBoolean(0x1A) == 0 && D_mission_overlay_8010B69C == 0) {
            D_mission_overlay_8010B69C = 1;
            D_mission_overlay_8010B6A8 = 1;
            setObjectiveTimer(7, 1.0f);
            playObjectiveVoiceLine2(0x225, 0.3f);
            return 0;
        }
        if (getObjectiveBoolean(0x16) == 1 && D_mission_overlay_8010B6A0 == 0) {
            D_mission_overlay_8010B6A0 = 1;
            D_mission_overlay_8010B6A8 = 1;
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x1F0, 0.3f);
            return 0;
        }
        if (getObjectiveCount(1) >= 0x15 && D_mission_overlay_8010B6A4 == 0) {
            D_mission_overlay_8010B6A4 = 1;
            D_mission_overlay_8010B6A8 = 1;
            activateObjectiveCompleteFlag(1);
            activateObjectiveCompleteFlag(2);
            setHudFlagBit40AndStoreArg("CameraPosition_01");
            setObjectiveTimer(6, 0.0f);
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x228, 2.0f);
            setObjectiveHiddenFlag(0, 3);
            setObjectiveHiddenFlag(0, 4);
            triggerSoundCueByType(4);
        }
    }
    return 0;
}

void func_mission_overlay_801018EC(void) {
    playObjectiveVoiceLine2(0x26E, 0.3f);
    playObjectiveVoiceLine2(0x148, 0.3f);
    playObjectiveVoiceLine2(0x270, 0.3f);
}


void func_mission_overlay_80101934(void) {
    setObjectiveCount(0x73, 6U);
}

s32 lv0_80101954(void) {
    return 0;
}

s32 lv0_calculateFriendliesSaved(void) {
    setFriendliesSaved(0x33 - (getObjectiveCount(2) + getObjectiveCount(3)));
    return 0;
}

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_lv_0[] = {
    0xA8480000,
    0xB8480003,
};
