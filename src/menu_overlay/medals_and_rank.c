// Medals and pilot rank. loadMedalInfo loads the "medal_info" asset (time, kills, accuracy, friendlies, bonus
// thresholds per level and medal); getMissionMedal finds the best medal a mission_stats earns, getMedalInfo
// returns one level's thresholds (time scaled by 60) in gMedalRequirementScratch, compareStatstoMedalInfo returns
// a bit per met requirement, and calculatePlayerRank turns medalPerLevel into a rank (4 points per rank).
#include "common.h"
#include "levels.h"
#include "medals.h"
#include "ranks.h"
#include "main/lookup_tables_asset_load.h"
#include "menu_overlay/medals_and_rank.h"

struct game_medal_info   gMedalRequirementScratch;
struct asset_medal_info *medalInfo;

char *gCreditsTextPtr = creditsString;
u32 D_menu_overlay_800CD514[3] = { 0x0C01F603, 0x00000000, 0x8FC30024 };

void loadMedalInfo(void) {
    medalInfo = load_asset("medal_info");
}

u8 getMissionMedal(u8 levelId, struct mission_stats *stats) {
    u8 medalU8;
    s32 medal;
    struct asset_medal_info *info;

    if (levelId == LEVEL_BEGGARS_CANYON) return stats->friendlies_saved; 

    for (medal = MEDAL_GOLD; medal > MEDAL_NONE; medal--) {
        medalU8 = medal;
        info = &medalInfo[levelId*3 + medalU8 - 1];
        gMedalRequirementScratch.completion_time = info->completion_time * 60.0f;
        gMedalRequirementScratch.enemies_destroyed = info->enemies_destroyed;
        gMedalRequirementScratch.accuracy = info->accuracy;
        gMedalRequirementScratch.friendlies_saved = info->friendlies_saved;
        gMedalRequirementScratch.bonus_collected = info->bonus_collected;
        if (compareStatstoMedalInfo(&gMedalRequirementScratch, stats) == 0x1F) break;
    }
    return medal;
}

u8 calculatePlayerRank(u8 *medalsPerLevel) {
    u8 levelId;
    u8 points;

    /*
    Bronze medals are worth 1 point, Silvers 2 points, and Golds 4 points.
    And, obviously, no medal at all is worth 0 points.
    Rank is calculated by dividing points by 4, so each Gold medal guarantees a rank increase
    */
    points = 0;
    for (levelId = 0; levelId < NUM_LEVELS; levelId++) {
        if (medalsPerLevel[levelId] != MEDAL_NONE) {
            points += 1 << (medalsPerLevel[levelId] - 1);
        }
    }
    points /= 4;
    if (points > SUPREME_ALLIED_COMMANDER) {
        points = SUPREME_ALLIED_COMMANDER;
    }
    return points;
}

struct game_medal_info *getMedalInfo(u8 levelId, u8 medalType) {
    struct asset_medal_info *info;

    // I really, REALLY, do not like this array access
    info = &medalInfo[levelId*3 + medalType - 1];
    gMedalRequirementScratch.completion_time = info->completion_time * 60.0f;
    gMedalRequirementScratch.enemies_destroyed = info->enemies_destroyed;
    gMedalRequirementScratch.accuracy = info->accuracy;
    gMedalRequirementScratch.friendlies_saved = info->friendlies_saved;
    gMedalRequirementScratch.bonus_collected = info->bonus_collected;
    return &gMedalRequirementScratch;
}

u8 compareStatstoMedalInfo(struct game_medal_info *medal, struct mission_stats *stats) {
    u8 statFlags;
    u8 accuracy;
    s32 accuracyS32; //???

    if (stats->shots_fired != 0) {
        accuracy = (stats->shots_landed * 0x64) / stats->shots_fired;
        if (accuracy > 0x64) {
            accuracy = 0x64;
        }
        statFlags = 0x1F;
    } else {
        accuracy = 0;
        statFlags = 0x1F;
    }
    accuracyS32 = accuracy;
    if (stats->completion_time > medal->completion_time) {
        statFlags = 0x1E;
    }
    if (stats->enemies_destroyed < medal->enemies_destroyed) {
        statFlags &= ~0x2;
    }
    if ((u8)accuracyS32 < medal->accuracy) {
        statFlags &= ~0x4;
    }
    if (stats->friendlies_saved < medal->friendlies_saved) {
        statFlags &= ~0x8;
    }
    if (stats->bonus_collected < medal->bonus_collected) {
        statFlags &= ~0x10;
    }
    return statFlags;
}

u8 calculateShotAccuracy(struct mission_stats *stats) {
    u8 accuracy;

    if (stats->shots_fired != 0) {
        accuracy = (stats->shots_landed * 0x64) / stats->shots_fired;
        if (accuracy > 0x64) {
            accuracy = 0x64;
        }
    } else {
        accuracy = 0;
    }
    return accuracy;
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/medals_and_rank", fake_func_800CC3D4);

// DO NOT DELETE ME, I am necessary for matching
static const u32 datajunk UNUSED = 0x8FC200C0;
