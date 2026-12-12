// Objective script for level 2, The Search for the Nonnah (LEVEL_NONNAH): row 2 of the per-level table in
// objective_tracking.c. One of three sites (booleans 1-3, picked by randMod(3) + 1) holds the Nonnah; the handlers
// play per-site chatter and the Camera_04-06 "inbound fighters" cuts, and lv2_checkComplexObjectives runs the
// failure lines, the per-site Camera_01-03 cuts (gLv2Site*CameraCutDone) and the success check.
#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_2.h"

u8  gLv2NonnahAttackBooleans[] = {0x6E, 0x6F, 0x70};
s32 gLv2Site1CameraCutDone = 0;
s32 gLv2Site2CameraCutDone = 0;
s32 gLv2Site3CameraCutDone = 0;

s32 lv2_initializeObjectTracking(void) {
    gLv2Site1CameraCutDone = 0;
    gLv2Site2CameraCutDone = 0;
    gLv2Site3CameraCutDone = 0;
    setHomingCueTurnRate(7.5f);
    setObjectiveBoolean(0x20, 1U);
    addBooleanCountHandleWrapper(lv2_playTiesIncomingVoice, 0, 0, 0x3D, 1);
    addBooleanCountHandleWrapper(lv2_playProtectCrewVoiceSite1, 4, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_playProtectCrewVoiceSite2, 5, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_playProtectCrewVoiceSite3, 6, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_playTakeOutTanksVoice1, 0x40, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_playTakeOutTanksVoice2, 0x41, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_playTakeOutTanksVoice3, 0x42, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_playKeepSearchingVoiceSite1, 1, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_playKeepSearchingVoiceSite2, 2, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_playKeepSearchingVoiceSite3, 3, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_announceNonnahUnderAttack1, 0x3D, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_announceNonnahUnderAttack2, 0x3E, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_announceNonnahUnderAttack3, 0x3F, 1, 0, 0);
    addBooleanCountHandleWrapper(lv2_queueInboundFightersCamera04, 0, 0, 0xB, 4);
    addBooleanCountHandleWrapper(lv2_queueInboundFightersCamera05, 0, 0, 0xC, 4);
    addBooleanCountHandleWrapper(lv2_queueInboundFightersCamera06, 0, 0, 0xD, 4);
    setObjectiveHiddenFlag(1, 3);
    return 0;
}

// This is here to force a specific string ordering, if matching isn't a concern
// replace the variable reference with raw copies of this string
const u8 string0_lv_2[] = {
    "MUSICRNG_LevelSettings"
};

s32 lv2_checkComplexObjectives(f32 dt) {
    s32 bool01;
    s32 bool01c;
    s32 bool04;
    s32 bool02c;
    s32 bool05;
    s32 bool03c;
    s32 bool06;
    s32 bool1F;
    s32 bool20;
    s32 bool21;
    s32 bool02;
    s32 bool03;
    s32 bool63a;
    s32 bool01b;
    s32 bool63b;
    s32 bool02b;
    s32 bool63c;
    s32 bool03b;

    if ((getObjectiveBoolean(0x65) == 1) && (getObjectiveTimer(7) >= 6.0f)) {
        setObjectiveBoolean(0x65, 0U);
    }
    if (getObjectiveBoolean(0x65) == 0) {
        bool01 = getObjectiveBoolean(1);
        if ((bool01 == 1) && (getObjectiveBoolean(0x63) == 0) && (getObjectiveBoolean(7) == bool01) && (getObjectiveBoolean(0x64) == 0)) {
            setObjectiveBoolean(0x64, 1U);
            setObjectiveBoolean(0x65, 1U);
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x55U, 0.0f);
            return 0;
        }
        if (getObjectiveBoolean(0x64) == 1) {
            requestMissionFailed();
        }
        bool02 = getObjectiveBoolean(2);
        if ((bool02 != 1) || (getObjectiveBoolean(0x63) != 0) || (getObjectiveBoolean(8) != bool02) || (getObjectiveBoolean(0x64) != 0)) {
            if (getObjectiveBoolean(0x64) != 1) {
                bool03 = getObjectiveBoolean(3);
                if ((bool03 == 1) && (getObjectiveBoolean(0x63) == 0) && (getObjectiveBoolean(9) == bool03) && (getObjectiveBoolean(0x64) == 0)) {
                    setObjectiveBoolean(0x64, 1U);
                    setObjectiveBoolean(0x65, 1U);
                    setObjectiveTimer(7, 0.0f);
                    playObjectiveVoiceLine2(0x55U, 0.0f);
                    return 0;
                }
            } else {
                requestMissionFailed();
            }
            if (getObjectiveBoolean(0x64) == 1) {
                requestMissionFailed();
            }
            if ((getObjectiveCount(0x28) > 0) && (getObjectiveBoolean(0x6D) == 0)) {
                setObjectiveBoolean(0x6D, 1U);
                setObjectiveBoolean(0x65, 1U);
                setObjectiveTimer(7, 0.0f);
                playObjectiveVoiceLine2(0x56U, 0.0f);
                return 0;
            }
            if (getObjectiveBoolean(0x6D) == 1) {
                requestMissionFailed();
            }
        } else {
            setObjectiveBoolean(0x64, 1U);
            setObjectiveBoolean(0x65, 1U);
            setObjectiveTimer(7, 0.0f);
            playObjectiveVoiceLine2(0x55U, 0.0f);
            return 0;
        }
    }
    if ((getObjectiveBoolean(0x80) == 1) && (getObjectiveBoolean(0x7F) == 0)) {
        setObjectiveBoolean(0x7F, 1U);
        setObjectiveBoolean(randMod(3) + 1, 1U);
    }
    if ((getObjectiveBoolean(0x3B) == 0) && (getObjectiveTimer(1) >= 100.0f)) {
        if ((getObjectiveBoolean(1) == 1) && (getObjectiveBoolean(7) == 0)) {
            setObjectiveBoolean(0x15, 1U);
            setObjectiveBoolean(0x3B, 1U);
            setObjectiveHiddenFlag(0, 3);
        }
        if ((getObjectiveBoolean(2) == 1) && (getObjectiveBoolean(8) == 0)) {
            setObjectiveBoolean(0x16, 1U);
            setObjectiveBoolean(0x3B, 1U);
            setObjectiveHiddenFlag(0, 3);
        }
        if ((getObjectiveBoolean(3) == 1) && (getObjectiveBoolean(9) == 0)) {
            setObjectiveBoolean(0x17, 1U);
            setObjectiveBoolean(0x3B, 1U);
            setObjectiveHiddenFlag(0, 3);
        }
    }
    if ((getObjectiveBoolean(0x3C) == 0) && (getObjectiveTimer(2) >= 60.0f)) {
        if (getObjectiveBoolean(1) == 1) {
            setObjectiveBoolean(0xB, 1U);
            setObjectiveBoolean(0x3C, 1U);
        }
        if (getObjectiveBoolean(2) == 1) {
            setObjectiveBoolean(0xC, 1U);
            setObjectiveBoolean(0x3C, 1U);
        }
        if (getObjectiveBoolean(3) == 1) {
            setObjectiveBoolean(0xD, 1U);
            setObjectiveBoolean(0x3C, 1U);
        }
    }
    bool63a = getObjectiveBoolean(0x63);
    if (bool63a == 1) {
        bool01b = getObjectiveBoolean(1);
        if ((bool01b == bool63a) && (gLv2Site1CameraCutDone == 0)) {
            gLv2Site1CameraCutDone = bool01b;
            startCutsceneCamera("Camera_01");
            activateObjectiveCompleteFlag(2);
            setObjectiveBooleans(gLv2NonnahAttackBooleans, 0);
            playStageMusicForNamedDatItem((char *)string0_lv_2, 0);
        }
    }
    bool63b = getObjectiveBoolean(0x63);
    if (bool63b == 1) {
        bool02b = getObjectiveBoolean(2);
        if ((bool02b == bool63b) && (gLv2Site2CameraCutDone == 0)) {
            gLv2Site2CameraCutDone = bool02b;
            startCutsceneCamera("Camera_02");
            activateObjectiveCompleteFlag(2);
            setObjectiveBooleans(gLv2NonnahAttackBooleans, 0);
            playStageMusicForNamedDatItem((char *)string0_lv_2, 0);
        }
    }
    bool63c = getObjectiveBoolean(0x63);
    if (bool63c == 1) {
        bool03b = getObjectiveBoolean(3);
        if ((bool03b == bool63c) && (gLv2Site3CameraCutDone == 0)) {
            gLv2Site3CameraCutDone = bool03b;
            startCutsceneCamera("Camera_03");
            activateObjectiveCompleteFlag(2);
            setObjectiveBooleans(gLv2NonnahAttackBooleans, 0);
            playStageMusicForNamedDatItem((char *)string0_lv_2, 0);
        }
    }
    if (getObjectiveBoolean(0x1F) == 0) {
        bool01c = getObjectiveBoolean(1);
        if (bool01c == 1) {
            bool04 = getObjectiveBoolean(4);
            if ((bool04 == bool01c) && (getObjectiveBoolean(0x63) == bool04)) {
                setObjectiveTimer(1, 0.0f);
                setObjectiveTimer(2, 0.0f);
                setObjectiveBoolean(0x1F, 1U);
            }
        }
    }
    if ((getObjectiveBoolean(4) == 1) && (getObjectiveBoolean(0x66) == 0)) {
        setObjectiveBoolean(0x66, 1U);
        activateObjectiveCompleteFlag(1);
    }
    if (getObjectiveBoolean(0x1F) == 0) {
        bool02c = getObjectiveBoolean(2);
        if (bool02c == 1) {
            bool05 = getObjectiveBoolean(5);
            if ((bool05 == bool02c) && (getObjectiveBoolean(0x63) == bool05)) {
                setObjectiveTimer(1, 0.0f);
                setObjectiveTimer(2, 0.0f);
                setObjectiveBoolean(0x1F, 1U);
            }
        }
    }
    if ((getObjectiveBoolean(5) == 1) && (getObjectiveBoolean(0x66) == 0)) {
        setObjectiveBoolean(0x66, 1U);
        activateObjectiveCompleteFlag(1);
    }
    if (getObjectiveBoolean(0x1F) == 0) {
        bool03c = getObjectiveBoolean(3);
        if (bool03c == 1) {
            bool06 = getObjectiveBoolean(6);
            if ((bool06 == bool03c) && (getObjectiveBoolean(0x63) == bool06)) {
                setObjectiveTimer(1, 0.0f);
                setObjectiveTimer(2, 0.0f);
                setObjectiveBoolean(0x1F, 1U);
            }
        }
    }
    if ((getObjectiveBoolean(6) == 1) && (getObjectiveBoolean(0x66) == 0)) {
        setObjectiveBoolean(0x66, 1U);
        activateObjectiveCompleteFlag(1);
    }
    bool1F = getObjectiveBoolean(0x1F);
    if (bool1F == 1) {
        bool20 = getObjectiveBoolean(0x20);
        if (bool20 == bool1F) {
            bool21 = getObjectiveBoolean(0x21);
            if ((bool21 == bool20) && (getObjectiveBoolean(0x63) == bool21)) {
                requestMissionComplete();
            }
        }
    }
    return 0;
}

void lv2_playTiesIncomingVoice(void) {
    playObjectiveVoiceLine2(0xA4U, 0.0f);
}

void lv2_playProtectCrewVoiceSite1(void) {
    playObjectiveVoiceLine2(0x139U, 0.0f);
}

void lv2_playProtectCrewVoiceSite2(void) {
    playObjectiveVoiceLine2(0x139U, 0.0f);
}

void lv2_playProtectCrewVoiceSite3(void) {
    playObjectiveVoiceLine2(0x139U, 0.0f);
}

void lv2_playTakeOutTanksVoice1(void) {
    playObjectiveVoiceLine2(0x1F5U, 0.0f);
}

void lv2_playTakeOutTanksVoice2(void) {
    playObjectiveVoiceLine2(0x1F5U, 0.0f);
}

void lv2_playTakeOutTanksVoice3(void) {
    playObjectiveVoiceLine2(0x1F5U, 0.0f);
}

void lv2_playKeepSearchingVoiceSite1(void) {
    playObjectiveVoiceLine2(0x138U, 0.0f);
    playObjectiveVoiceLine2(0x1EFU, 0.0f);
    playObjectiveVoiceLine2(0x10DU, 1.0f);
}

void lv2_playKeepSearchingVoiceSite2(void) {
    playObjectiveVoiceLine2(0x138U, 0.0f);
    playObjectiveVoiceLine2(0x1EFU, 0.0f);
    playObjectiveVoiceLine2(0x10DU, 1.0f);
}

void lv2_playKeepSearchingVoiceSite3(void) {
    playObjectiveVoiceLine2(0x138U, 0.0f);
    playObjectiveVoiceLine2(0x1EFU, 0.0f);
    playObjectiveVoiceLine2(0x10DU, 1.0f);
}

void lv2_announceNonnahUnderAttack1(void) {
    playObjectiveVoiceLine2(0x53U, 3.0f);
    playObjectiveVoiceLine2(0x25U, 0.5f);
    setObjectiveBoolean(0x6E, 1U);
}

void lv2_announceNonnahUnderAttack2(void) {
    playObjectiveVoiceLine2(0x53U, 0.0f);
    playObjectiveVoiceLine2(0x25U, 0.0f);
    setObjectiveBoolean(0x6F, 1U);
}

void lv2_announceNonnahUnderAttack3(void) {
    playObjectiveVoiceLine2(0x53U, 0.0f);
    playObjectiveVoiceLine2(0x25U, 0.0f);
    setObjectiveBoolean(0x70, 1U);
}

void lv2_queueInboundFightersCamera04(void) {
    addTimerHandleWrapper(lv2_showInboundFightersCamera04, 1.5f);
}

void lv2_showInboundFightersCamera04(void) {
    playObjectiveVoiceLine2(0x11DU, 0.0f);
    playObjectiveVoiceLine2(0x1E3U, 0.5f);
    startCutsceneCamera("Camera_04");
    triggerSoundCueByType(3);
}

void lv2_queueInboundFightersCamera05(void) {
    addTimerHandleWrapper(lv2_showInboundFightersCamera05, 1.5f);
}

void lv2_showInboundFightersCamera05(void) {
    playObjectiveVoiceLine2(0x11DU, 0.0f);
    playObjectiveVoiceLine2(0x1E3U, 0.5f);
    startCutsceneCamera("Camera_05");
    triggerSoundCueByType(3);
}

void lv2_queueInboundFightersCamera06(void) {
    addTimerHandleWrapper(lv2_showInboundFightersCamera06, 1.5f);
}

// There's a bunch of padding junk in the ROM after this string,
// but we can't just dump it in the function like normal because the compiler will
// append another `\0` to the end. But this string is already aligned to the 16 byte
// boundary, so that extra `\0` pushes it over limit and now there needs to be another
// 15 bytes of padding that shoves everything out of place
// So instead we have to pull some shenanigans to make things play nice
// If matching isn't a concern, see the comment in `lv2_showInboundFightersCamera06`
const u8 padded_string_lv_2[12] = {
    "Camera_06\x00\x00\x24"
};

void lv2_showInboundFightersCamera06(void) {
    playObjectiveVoiceLine2(0x11DU, 0.0f);
    playObjectiveVoiceLine2(0x1E3U, 0.5f);
    startCutsceneCamera((char *)padded_string_lv_2);
    // If matching isn't a concern, use this instead of the call above
    // startCutsceneCamera("Camera_06");
    triggerSoundCueByType(3);
}

s32 lv2_handlePlayerRespawn(void) {
    return 0;
}

s32 lv2_calculateFriendliesSaved(void) {
    setFriendliesSaved(1 - getObjectiveCount(0x28));
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/level_objective_handling/lv_2", fake_func_80102A98);
