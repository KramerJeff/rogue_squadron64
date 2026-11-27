#include "common.h"
#include "PR/ultratypes.h"
#include "main/6C310.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", plotRadarBlipColumn);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", plotRadarBlipRow);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", initializeRadar);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", updateCraftSelectAnimState);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", placeRadarDots);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", findClosestRadarContactAndSetSweep);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", renderRadarSweep);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", renderRadarMinimap);

extern u8 D_mission_overlay_80109FE4[];
extern u16 D_mission_overlay_8010BFF0[];

u16 lookupCraftValueByLevelKey(s32 arg0) {
    s32 i = 0;

    while (D_mission_overlay_80109FE4[i] != 0xFF) {
        if (D_mission_overlay_80109FE4[i] == arg0) {
            break;
        }
        i += 2;
    }
    if (D_mission_overlay_80109FE4[i] != 0xFF) {
        return D_mission_overlay_8010BFF0[i >> 1];
    }
    return 0;
}

extern s16 D_mission_overlay_8010C080;

void resetCraftSelectionCounter(void) {
    D_mission_overlay_8010C080 = 0;
}

struct UnkRegisteredObject {
    u8 pad00[0x2C];
    u8 *unk2C;
};

extern struct UnkRegisteredObject *D_mission_overlay_8010C000[];
void *getLevelDatItemByName(char *);

void registerObjectAndResolveDatItem(struct UnkRegisteredObject *arg0) {
    void *item;

    if (D_mission_overlay_8010C080 < 32) {
        D_mission_overlay_8010C000[D_mission_overlay_8010C080++] = arg0;
        if (arg0->unk2C != 0) {
            if (*(arg0->unk2C + (u32)arg0) == '-') {
                arg0->unk2C = 0;
            } else {
                item = getLevelDatItemByName((char *)(arg0->unk2C + (u32)arg0));
                if (item != NULL) {
                    arg0->unk2C = item;
                } else {
                    arg0->unk2C = 0;
                }
            }
        }
    }
}

struct UnkRadar {
    u8 pad000[0x800];
    u8 unk800[0x24];
    u8 unk824[0x34];
    u16 unk858;
    u8 pad85A[2];
    s16 unk85C;
    s16 unk85E;
    u8 pad860[0x558];
    s16 unkDB8;
    u8 padDBA[0xE];
    s16 unkDC8;
    u8 padDCA[2];
    f32 unkDCC;
};

extern struct UnkRadar *gRadar;
void plotRadarBlipColumn(struct UnkRadar *, s32);
s32 findMatchingTextureRecursive(u16, void *, void *, s32);

void getAvailableShipsForLevel(void) {
    struct UnkRadar *radar = gRadar;
    f32 *rec = getCraftRecordByIdx(0);
    s32 i;

    radar->unk85C = rec[0] * 0.5f;
    radar->unk85E = rec[2] * 0.5f;
    for (i = -16; i < 16; i++) {
        plotRadarBlipColumn(radar, radar->unk85C + i);
    }
    radar->unkDB8 = 0;
    findMatchingTextureRecursive(radar->unk858, radar->unk800, radar->unk824, 0);
    radar->unkDC8 = -1;
    radar->unkDCC = 0.0f;
}

void accumulateClampedFloatField(struct UnkRadar *arg0, f32 arg1) {
    if (arg0->unkDCC < 1.0f) {
        arg0->unkDCC += arg1;
    }
}


struct UnkDisplayItemState {
    u8 pad000[0xDD0];
    u8 unkDD0;
};

u8 getDisplayItemStateByte(struct UnkDisplayItemState *arg0) {
    return arg0->unkDD0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", fake_func_800C64A4);

const u32 D_mission_overlay_800A6874[] = { 0x93C30004, 0x3C01801D, 0x00220821 };
