#include "common.h"

#include "level_objectives.h"
#include "mission_state.h"
#include "mission_stats.h"

#include "main/random_numbers.h"
#include "main/craft_npc_spawning.h"
#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/scripted_actor_effects.h"
#include "mission_overlay/level_objective_handling/all_levels.h"
#include "main/speech_playback.h"
#include "main/npc_slots.h"
#include "main/dat_file_loading.h"
#include "main/dat_npc_setup.h"
#include "mission_overlay/npc_actor_helpers.h"

struct D_8010A450_type D_mission_overlay_8010A450[0x15] = {
    {lv0_initializeObjectTracking,
    lv0_80101954,
    lv0_calculateFriendliesSaved,
    lv0_checkComplexObjectives,},

    {lv1_initializeObjectTracking,
    lv1_80101BE4,
    lv1_calculateFriendliesSaved,
    lv1_checkComplexObjectives,},

    {lv2_initializeObjectTracking,
    lv2_80102A64,
    lv2_calculateFriendliesSaved,
    lv2_checkComplexObjectives,},

    {lv3_initializeObjectTracking,
    lv3_80103528,
    lv3_calculateFriendliesSaved,
    lv3_checkComplexObjectives,},

    {lv4_initializeObjectTracking,
    lv4_80103CBC,
    lv4_calculateFriendliesSaved,
    lv4_checkComplexObjectives,},

    {lv5_initializeObjectTracking,
    lv5_80104110,
    lv5_calculateFriendliesSaved,
    lv5_checkComplexObjectives,},

    {lv6_initializeObjectTracking,
    lv6_8010443C,
    lv6_calculateFriendliesSaved,
    lv6_checkComplexObjectives,},

    {lv7_initializeObjectTracking,
    lv7_80104A58,
    lv7_calculateFriendliesSaved,
    lv7_checkComplexObjectives,},

    {lv8_initializeObjectTracking,
    lv8_80104E64,
    lv8_calculateFriendliesSaved,
    lv8_checkComplexObjectives,},

    {lv9_initializeObjectTracking,
    lv9_80105B00,
    lv9_calculateFriendliesSaved,
    lv9_checkComplexObjectives,},

    {lva_initializeObjectTracking,
    lva_80106100,
    lva_calculateFriendliesSaved,
    lva_checkComplexObjectives,},

    {lvb_initializeObjectTracking,
    lvb_80106B98,
    lvb_calculateFriendliesSaved,
    lvb_checkComplexObjectives,},

    {lvc_initializeObjectTracking,
    lvc_801071E8,
    lvc_calculateFriendliesSaved,
    lvc_checkComplexObjectives,},

    {lvd_initializeObjectTracking,
    lvd_80107290,
    lvd_calculateFriendliesSaved,
    lvd_checkComplexObjectives,},

    {lve_initializeObjectTracking,
    lve_80107E58,
    lve_calculateFriendliesSaved,
    lve_checkComplexObjectives,},

    {lvf_initializeObjectTracking,
    lvf_80108494,
    lvf_calculateFriendliesSaved,
    lvf_checkComplexObjectives,},

    {lvg_initializeObjectTracking,
    lvg_80108B7C,
    lvg_calculateFriendliesSaved,
    lvg_checkComplexObjectives,},

    {lvh_initializeObjectTracking,
    lvh_80108E68,
    lvh_calculateFriendliesSaved,
    lvh_checkComplexObjectives,},

    {lvi_initializeObjectTracking,
    lvi_801091F8,
    lvi_calculateFriendliesSaved,
    lvi_checkComplexObjectives,},

    {lvj_initializeObjectTracking,
    lvj_80109628,
    lvj_calculateFriendliesSaved,
    lvj_checkComplexObjectives,},

    {lvk_initializeObjectTracking,
    lvk_801095CC,
    lvk_calculateFriendliesSaved,
    lvk_checkComplexObjectives,},
};

void initializeObjectiveTracking(void) {
    D_mission_overlay_8010A450[gCurrentLevel].initializeObjectiveTracking();
}

void func_mission_overlay_800C72E8(void) {
    D_mission_overlay_8010A450[gCurrentLevel].unk4();
}

void calculateFriendliesSaved(void) {
    D_mission_overlay_8010A450[gCurrentLevel].calculateFriendliesSaved();
}

void checkComplexObjectives(f32 dt) {
    // dt is still in $f12 at the indirect call; levels 8, b, c, f and g read it.
    D_mission_overlay_8010A450[gCurrentLevel].checkComplexObjectives(dt);
}

struct DatItemDamage {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    s16 unk6;
    s32 unk8;
};

struct DatItemHealthQuery {
    u16 unk0;
    s16 unk2;
    s32 unk4;
};

extern s32 D_main_bss_80137CE4;

s32 dealDamagetoDatItem(u8 *name, s32 damage) {
    u8 *item;
    u8 *rec;
    s32 idx;
    s32 result;
    struct DatItemDamage dmg;
    struct DatItemHealthQuery query;
    struct D_80130BB8_type *npc;

    result = 0;
    item = getLevelDatItemByName((char *)name);
    if (item != NULL) {
        if (*(u16 *)(item + 6) != 0xFFFF) {
            dmg.unk0 = 0xFFFF;
            dmg.unk2 = 0xFFFF;
            dmg.unk4 = 7;
            if (damage <= 0xFFFF) {
                dmg.unk6 = damage;
            } else {
                dmg.unk6 = -1;
            }
            dmg.unk8 = 0;
            slotDispatcherIter(*(u16 *)(item + 6), 5, (UNIDENTIFIED_TYPE *)&dmg);
            npc = getNpcContextByIndex(*(u16 *)(item + 6));
            if (npc->unk10 != 0) {
                result = getNpcCurrentHealth((struct UnkNpcHealth *)getNpcContextByIndex(*(u16 *)(item + 6))->unk10);
            } else {
                query.unk0 = 0xFFFF;
                query.unk2 = -1;
                slotDispatcherIter(npc->unk16, 11, (UNIDENTIFIED_TYPE *)&query);
                if (query.unk2 != -1) {
                    result = query.unk4;
                } else {
                    result = *(s32 *)(item + 0x6C + D_main_bss_80137CE4 * 4);
                }
            }
        } else {
            // no-op branch, identical arms (jump2 merges them): keeps rec a separate copy
            // of item (a3 in the target) and idx/result as separate pseudos
            if (damage > 0) {
                idx = D_main_bss_80137CE4;
                rec = item;
            } else {
                idx = D_main_bss_80137CE4;
                rec = item;
            }
            *(s32 *)(rec + 0x6C + idx * 4) -= damage;
            result = *(s32 *)(rec + 0x6C + idx * 4);
            if (*(u16 *)rec == 0x14) {
                datItemSetObjectiveBooleanCount(*(s32 *)(rec + 0x78), *(s32 *)(rec + 0x7C), *(s32 *)(rec + 0x70), *(s32 *)(rec + 0x74), *(s32 *)(rec + 0x80), *(s32 *)(rec + 0x84));
            }
        }
    }
    return result;
}

enum Level getCurrentLevel(void) {
    return gCurrentLevel;
}

extern s32 D_main_bss_80137CE4;

s32 getSceneStatePtr(void) {
    return D_main_bss_80137CE4;
}

enum PlayerCraft getLocalPlayerVehicleId(void) {
    return getPlayerVehicleId(0);
}

u32 setObjectiveBoolean(s32 booleanIndex, u8 booleanValue) {
    u32 blah;

    if (booleanIndex != 0) {
        blah = gObjectiveBooleans[booleanIndex - 1];
        gObjectiveBooleans[booleanIndex - 1] = booleanValue;
        return blah;
    } else {
        return 1;
    }
}

void setObjectiveBooleans(u8 *arg0, s8 arg1) {
    u8 *var_a0;
    u8 var_v0;

    while (*arg0 != 0) {
        gObjectiveBooleans[*arg0++ - 1] = arg1;
    }
}

s32 getObjectiveBoolean(s32 booleanIndex) {
    if (booleanIndex != 0) {
        return gObjectiveBooleans[booleanIndex - 1];
    } else {
        return 1U;
    }
}

u32 setObjectiveCount(s32 countIndex, u32 countValue) {
    u32 blah;

    if (countIndex != 0) {
        blah = gObjectiveCounts[countIndex - 1];
        gObjectiveCounts[countIndex - 1] = countValue;
        return blah;
    } else {
        return 0;
    }
}

u32 increaseObjectiveCount(s32 arg0, s32 arg1) {
    if (arg0 != 0) {
        gObjectiveCounts[arg0 - 1] += arg1;
        return gObjectiveCounts[arg0 - 1];
    } else {
        return 0;
    }
}

s32 getObjectiveCount(s32 countIndex) {
    if (countIndex != 0) {
        return gObjectiveCounts[countIndex - 1];
    } else {
        return 0;
    }
}

extern u8 D_main_bss_801399F8[];

s32 getAndSetByteAtLevelStateTable(s32 arg0, s32 arg1) {
    s32 temp;

    temp = D_main_bss_801399F8[arg0];
    D_main_bss_801399F8[arg0] = arg1;
    return temp;
}

void setObjectiveHiddenFlag(s32 arg0, s32 arg1) {
    u32 temp_a1;
    struct MissionState *why;

    temp_a1 = arg1 - 1;
    if (temp_a1 >= 8) return;

    why = &gMissionState;
    if (arg0 != 0) {
        why->hiddenObjectiveFlags |= 1 << temp_a1;
    } else {
        why->hiddenObjectiveFlags &= ~(1 << temp_a1);
    }
}

void activateObjectiveCompleteFlag(s32 arg0) {
    u32 temp_a1;

    temp_a1 = arg0 - 1;
    if (temp_a1 < 8U) {
        gMissionState.completedObjectiveFlags |= 1 << temp_a1;
    }
}

f32 getObjectiveTimer(s32 timerIndex) {
    return gObjectiveTimers[timerIndex];
}

f32 setObjectiveTimer(s32 timerIndex, f32 timerValue) {
    f32 blah;
    blah = gObjectiveTimers[timerIndex];
    gObjectiveTimers[timerIndex] = timerValue;
    return blah;
}

extern f32 D_main_bss_80130BA4;

f32 getGlobalFloatGameState(void) {
    return D_main_bss_80130BA4;
}

extern f32 D_mission_overlay_8010C9E4;

f32 getObjectiveGlobalFloat(void) {
    return D_mission_overlay_8010C9E4;
}

extern u32 D_mission_overlay_8010C9E0;
extern u32 D_mission_overlay_8010CA20;

void setHudEnableBit4(void) {
    if (D_mission_overlay_8010CA20 == 0) {
        D_mission_overlay_8010C9E0 |= 4;
        initSpeechPlaybackState();
    }
}

void setHudEnableBit8(void) {
    if (D_mission_overlay_8010CA20 == 0) {
        D_mission_overlay_8010C9E0 |= 8;
        initSpeechPlaybackState();
    }
}

extern u8 D_main_bss_80137CE0;

s32 isLevelStateByteZero(void) {
    return D_main_bss_80137CE0 == 0;
}

void setFriendliesSaved(s32 arg0) {
    if (arg0 < 0) {
        arg0 = 0;
    }
    if (arg0 >= 0x100) {
        arg0 = 0xFF;
    }
    missionStats.friendlies_saved = arg0;
}

s16 randMod(s32 arg0) {
    s16 thing = rand();
    return (thing % arg0);
}

u8 addBooleanCountHandleWrapper(void (*handle)(), s32 booleanIndex, s32 booleanValue, s32 countIndex, s32 countValue) {
    return addBooleanCountHandle(handle, booleanIndex, booleanValue, countIndex, (u32) countValue, 0U);
}

u8 addTimerHandleWrapper(void (*handle)(), f32 timerValue) {
    return addTimerHandle(handle, timerValue);
}

extern u8 *D_main_8009EC10;
extern u32 D_mission_overlay_8010C9E0;

void setHudFlagBit40AndStoreArg(u8 *arg0) {
    D_main_8009EC10 = arg0;
    D_mission_overlay_8010C9E0 |= 0x40;
}
