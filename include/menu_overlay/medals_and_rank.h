#ifndef MENU_MEDALS_AND_RANK_H
#define MENU_MEDALS_AND_RANK_H

#include "PR/ultratypes.h"
#include "mission_stats.h"

extern char creditsString[];
extern char *gCreditsTextPtr;

void loadMedalInfo(void);
u8 getMissionMedal(u8 levelId, struct mission_stats *stats);
u8 calculatePlayerRank(u8*);
struct game_medal_info *getMedalInfo(u8, u8);
u8 compareStatstoMedalInfo(struct game_medal_info*, struct mission_stats*);
u8 calculateShotAccuracy(struct mission_stats*);

#endif