// Objective script for slot 0x13 (LEVEL_LOGO, the LucasArts logo scene): every handler is empty.
// Entry points are the four lvj_* functions in the per-level table.

#include "common.h"

#include "mission_overlay/objective_tracking.h"
#include "mission_overlay/dat_item_helpers.h"
#include "mission_overlay/level_objective_handling/lv_j.h"

s32 lvj_initializeObjectTracking(void) {
    return 0;
}

s32 lvj_handlePlayerRespawn(void) {
    return 0;
}

s32 lvj_calculateFriendliesSaved(void) {
    return 0;
}

s32 lvj_checkComplexObjectives(f32 dt UNUSED) {
    return 0;
}
