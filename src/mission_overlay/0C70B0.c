#include "common.h"

#include "PR/ultratypes.h"

#include "player.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "mission_overlay/0C70B0.h"

void *findNamedEntryInCurrentObject(char *arg0);
void findHudElementExtremes(void *, void *, s32);

struct HangarDisplayItem {
    char *name;
    u8 type;
};

struct HangarDisplayElement {
    u8 pad00[0x48];
};

struct HangarDisplayState {
    u8 pad00[0x18];
    struct HangarDisplayElement elements[6]; /* 0x18 */
    f32 timers[6];                           /* 0x1C8 */
    u8 count;                                /* 0x1E0 */
    u8 phase[6];                             /* 0x1E1 */
};

extern struct HangarDisplayItem *D_mission_overlay_8010A420[];
extern f32 D_mission_overlay_8010A204[][4];

void initHangarDisplayItemTimers(struct HangarDisplayState *state, u8 idx) {
    u8 i;
    void *entry;

    if (D_mission_overlay_8010A420[idx] != NULL) {
        state->count = 0;
        for (i = 0; D_mission_overlay_8010A420[idx][i].name != NULL; i++) {
            entry = findNamedEntryInCurrentObject(D_mission_overlay_8010A420[idx][i].name);
            if (entry != NULL) {
                findHudElementExtremes(&state->elements[state->count], entry, 1);
                state->timers[state->count] = D_mission_overlay_8010A204[D_mission_overlay_8010A420[idx][state->count].type][0];
                state->phase[state->count] = 0;
                state->count++;
            }
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A6880);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A688C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A6894);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A689C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68A4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68AC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68B4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68BC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68C4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68CC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68D4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68DC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68E4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68EC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68F4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A68FC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C70B0", D_mission_overlay_800A6904);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C70B0", tickHangarDisplayItemAnimations);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C70B0", hangarVehicleDisplayNpcHandler);

void applyNpcPositionDrift(struct inner_player_struct *player, f32 *dir, f32 scale) {
    f32 *npc = (f32 *)getNpcContextByIndex(gPlayers[player->unk0B8].inner.unk28A)->unk04;

    if (vec3Dot(dir, &player->unk010) > 0.0f) {
        npc[2] -= 0.005f;
    } else {
        npc[2] += 0.005f;
    }
    if ((dir[1] > 0.0f && player->unk020 > 0.0f) || (dir[1] < 0.0f && player->unk020 < 0.0f)) {
        npc[3] += 0.005f;
    } else {
        npc[3] -= 0.005f;
    }
}

extern f32 D_mission_overlay_8010A1F8;
extern f32 D_mission_overlay_8010A1FC;

void getConfigFloatPair(f32 *arg0, f32 *arg1) {
    *arg0 = D_mission_overlay_8010A1F8;
    *arg1 = D_mission_overlay_8010A1FC;
}

void accumulateVectorInObjectFrame(f32 *out, f32 *local, f32 *frame) {
    Vec3f side;

    vec3Cross(side, frame + 7, frame + 4);
    out[0] = out[0] + (side[0] * local[0] + frame[7] * local[1] + frame[4] * local[2]);
    out[1] = out[1] + (side[1] * local[0] + frame[8] * local[1] + frame[5] * local[2]);
    out[2] = out[2] + (side[2] * local[0] + frame[9] * local[1] + frame[6] * local[2]);
}

extern f32 D_mission_overlay_8010A200;

f32 getConfigFloatValue(void) {
    return D_mission_overlay_8010A200;
}

struct UnkMat4x3Copy {
    f32 m[4][3];
};

struct UnkCurrentObject {
    u8 pad00[0x28];
    struct UnkMat4x3Copy unk28;
};

extern struct UnkCurrentObject **D_mission_overlay_8010C090;
void *findModelChildNodeByName(void *, char *);

void *findNamedEntryInCurrentObject(char *arg0) {
    return findModelChildNodeByName(*D_mission_overlay_8010C090, arg0);
}

void copyCurrentObjectMatrix(struct UnkMat4x3Copy *arg0) {
    *arg0 = (*D_mission_overlay_8010C090)->unk28;
}

const u32 D_mission_overlay_800A695C = 0x8FC30014;
