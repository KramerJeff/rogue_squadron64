#include "common.h"
#include "PR/ultratypes.h"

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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", getAvailableShipsForLevel);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", accumulateClampedFloatField);

struct UnkDisplayItemState {
    u8 pad000[0xDD0];
    u8 unkDD0;
};

u8 getDisplayItemStateByte(struct UnkDisplayItemState *arg0) {
    return arg0->unkDD0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", fake_func_800C64A4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C4DB0", D_mission_overlay_800A6870);
