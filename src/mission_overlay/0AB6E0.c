#include "common.h"
#include "PR/ultratypes.h"
#include "main/3F160.h"
#include "main/6C310.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AB6E0", playerSnowSpeederInit);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AB6E0", composeEffectObjectTransformMatrix);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AB6E0", tickEffectObjectMotionAndOrientation);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0AB6E0", D_mission_overlay_800A536C);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AB6E0", tickCinematicEffectObject);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AB6E0", playerSnowSpeederUpdate);

struct UnkVehicleSlotState {
    u8 pad00[0x2C];
    u8 unk2C;
    u8 unk2D;
    u8 pad2E[0xC2];
    u16 unkF0;
};

struct UnkVehicleSlotEvent {
    u8 pad00[0x18];
    u8 unk18;
    u8 pad19[7];
};

extern struct UnkVehicleSlotState *D_mission_overlay_8010B6D0;

void triggerPlayerVehicleSpecialSlotEffect(void) {
    struct UnkVehicleSlotEvent event;
    struct UnkVehicleSlotState *state;

    if (getPlayerVehicleId(0) == 4) {
        state = D_mission_overlay_8010B6D0;
        if (state->unk2C != 0 && state->unk2D != 0) {
            event.unk18 = 0xD;
            slotDispatcherIter(state->unkF0, 9, (UNIDENTIFIED_TYPE *)&event);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AB6E0", fake_func_800AD378);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0AB6E0", D_mission_overlay_800A53D4);
