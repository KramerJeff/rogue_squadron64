#include "common.h"

#include "crafts.h"
#include "game_settings.h"
#include "hud.h"
#include "mission_state.h"
#include "secondary_weapons.h"

#include "main/1EE30.h"
#include "main/3F160.h"
#include "main/55AF0.h"
#include "main/6C310.h"
#include "main/84830.h"
#include "main/98960.h"
#include "mission_overlay/0B4EC0.h"
#include "mission_overlay/0FAE50.h"
#include "mission_overlay/0FCA20.h"

static struct hud_struct D_mission_overlay_8010CA30[2];

// Interim Data externs
extern char *D_mission_overlay_8010B424[];
extern u32 D_main_bss_80130B4C; /* gGameSettings.unlockAndSettingsFlags[0] */

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A90B0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A90C0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A90D0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A90DC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A90E8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A90F4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A9100);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A910C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A9118);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0FCA20", D_mission_overlay_800A9124);

/* All ten crosshair ui_elements of a hud_struct (0x028..0x207), viewed as one array. */
struct HudUiElementView {
    u8 unk00[0x28];
    struct ui_element elements[10];
};

u8 configurePlayerSecondaryWeaponHud(u8 arg0, u8 arg1, u8 arg2, u8 arg3) {
    u32 i;
    struct hud_struct *hud;

    hud = &D_mission_overlay_8010CA30[arg0];
    hud->secondaryWeapon = arg1;
    hud->secondaryWeaponCount = arg2;
    hud->secondaryWeaponReset = arg2;
    hud->secondaryWeaponIsAdvanced = arg3;
    hud->crosshairOnOff = (D_main_bss_80130B4C >> 7) & 1;
    hud->unknown006 = (D_mission_overlay_8010CA1C >> 0xA) & 1;

    for (i = 0; i < 10; i++) {
        hud->texture_ids[i] = loadAndRelocateAsset(D_mission_overlay_8010B424[i], 0, 0x2000);
    }

    hud->outerCrosshairRingElement.texture_count = 1;
    hud->outerCrosshairRingElement.unknown0A = 1;
    hud->outerCrosshairRingElement.flags = 3;
    hud->outerCrosshairRingElement.zero = 0.0f;
    hud->outerCrosshairRingElement.texture_id_pointer = &hud->texture_ids[0];

    hud->innerCrosshairRingElement = hud->outerCrosshairRingElement;
    hud->innerCrosshairRingElement.texture_id_pointer = &hud->texture_ids[1];

    hud->seekerCrosshairRing1Element = hud->outerCrosshairRingElement;
    hud->seekerCrosshairRing1Element.texture_id_pointer = &hud->texture_ids[8];
    hud->seekerCrosshairRing1Element.rgba.r = 0xFF;
    hud->seekerCrosshairRing1Element.rgba.g = 0xD2;
    hud->seekerCrosshairRing1Element.rgba.b = 0;

    hud->seekerCrosshairRing2Element = hud->seekerCrosshairRing1Element;
    hud->seekerCrosshairRing2Element.texture_id_pointer = &hud->texture_ids[9];

    hud->bombCrosshairRingElement.texture_count = 1;
    hud->bombCrosshairRingElement.unknown0A = 1;
    hud->bombCrosshairRingElement.flags = 3;
    hud->bombCrosshairRingElement.rgba.r = 0xFF;
    hud->bombCrosshairRingElement.rgba.g = 0xD2;
    hud->bombCrosshairRingElement.zero = 0.0f;
    hud->bombCrosshairRingElement.rgba.b = 0;
    hud->bombCrosshairRingElement.texture_id_pointer = &hud->texture_ids[2];

    /* elements[i + 3] is hud_elements[i]; indexing from 0x28 gives the target's address arithmetic. */
    for (i = 0; i < 5; i++) {
        ((struct HudUiElementView *)hud)->elements[i + 3].texture_count = 1;
        ((struct HudUiElementView *)hud)->elements[i + 3].unknown0A = 1;
        ((struct HudUiElementView *)hud)->elements[i + 3].zero = 0.0f;
        ((struct HudUiElementView *)hud)->elements[i + 3].flags = 3;
        ((struct HudUiElementView *)hud)->elements[i + 3].rgba.r = 0xFF;
        ((struct HudUiElementView *)hud)->elements[i + 3].rgba.g = 0;
        ((struct HudUiElementView *)hud)->elements[i + 3].rgba.b = 0;
        ((struct HudUiElementView *)hud)->elements[i + 3].rgba.a = 0xBE;
        ((struct HudUiElementView *)hud)->elements[i + 3].texture_id_pointer = &hud->texture_ids[i + 3];
    }

    switch (hud->secondaryWeapon) {
        case SECONDARY_WEAPON_SEEKER_MISSILES:
        case SECONDARY_WEAPON_SEEKER_TORPEDOS:
            hud->secondaryWeaponState = 0;
            hud->unk210 = 0;
            hud->unk211 = 0;
            break;
        case SECONDARY_WEAPON_ION_CANNON:
        case SECONDARY_WEAPON_MISSLES:
        case SECONDARY_WEAPON_BOMBS:
        case SECONDARY_WEAPON_PROTON_TORPEDOS:
            hud->secondaryWeaponState = 0;
            break;
    }

    if ((getPlayerVehicleId(0) == CRAFT_XWING) && !(isWeaponSlotReady(0))) {
        hud->alpha_scaling = 0.0f;
    } else {
        hud->alpha_scaling = 1.0f;
    }

    for (i = 0; i < 2; i++) {
        D_mission_overlay_8010CA30[i].unk274 = 0;
    }

    return hud->secondaryWeapon;
}

void resetHudInstancesAndUnbindNpcs(void) {
    u8 var_s1;
    struct hud_struct *temp_s0;
    struct hud_struct *temp_v1;

    for (var_s1 = 0; var_s1 < 2; var_s1++) {
        temp_v1 = &D_mission_overlay_8010CA30[var_s1];
        if ((temp_v1->secondaryWeapon == SECONDARY_WEAPON_SEEKER_MISSILES) || (temp_v1->secondaryWeapon == SECONDARY_WEAPON_SEEKER_TORPEDOS)) {
            if (temp_v1->unk210 != 0) {
                destroyNpcSlotChain(temp_v1->unk212);
            }
        }
        temp_s0 = &D_mission_overlay_8010CA30[var_s1];
        if (temp_s0->unk274 != 0) {
            factor5RemoveListNode(&D_mission_overlay_8010CA30[var_s1].node);
            temp_s0->unk274 = 0;
        }
        switch (temp_s0->secondaryWeapon) {
            case SECONDARY_WEAPON_SEEKER_MISSILES:
            case SECONDARY_WEAPON_SEEKER_TORPEDOS:
                temp_s0->secondaryWeaponState = 0;
                temp_s0->unk210 = 0;
                temp_s0->unk211 = 0;
                break;
            case SECONDARY_WEAPON_ION_CANNON:
            case SECONDARY_WEAPON_MISSLES:
            case SECONDARY_WEAPON_BOMBS:
            case SECONDARY_WEAPON_PROTON_TORPEDOS:
                temp_s0->secondaryWeaponState = 0;
                break;
        }
        if ((getPlayerVehicleId(0) == CRAFT_XWING) && !(isWeaponSlotReady(0))) {
            temp_s0->alpha_scaling = 0.0f;
        } else {
            temp_s0->alpha_scaling = 1.0f;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0FCA20", findNearestTargetableNpcInRange);

struct HudVec3 {
    f32 x, y, z;
};

/* Sizes of the two result buffers are taken from the stack layout; only the first three words are used here. */
struct HudTerrainHit {
    struct HudVec3 pos;
    u8 unk0C[0x1C];
};

struct HudModelPoint {
    struct HudVec3 pos;
    u8 unk0C[0x24];
};

struct D_main_bss_801394E8_type;
extern u8 D_main_bss_80138058[];
s32 lookupHmtTextureByName(struct D_main_bss_801394E8_type *, char *, s32, f32 *, Mat4x3, s32);
s32 sampleTerrainAtNpcPosition(f32 *, f32 *, void *, void *);

s32 projectForwardTerrainImpactPoint(struct HudVec3 *out, f32 *mtx, struct D_main_bss_801394E8_type *model) {
    struct HudTerrainHit hit;
    struct HudVec3 pos;
    struct HudVec3 next;
    struct HudVec3 dir;
    struct HudVec3 delta;
    Mat4x3 rot;
    struct HudModelPoint base;
    f32 t;

    lookupHmtTextureByName(model, "a", 0, &base.pos.x, rot, 0);
    pos = base.pos;
    dir.x = mtx[3] * 4.0f + mtx[9];
    dir.y = mtx[4] * 4.0f + mtx[10] + 2.0f;
    t = 0.0f;
    dir.z = mtx[5] * 4.0f + mtx[11];
    do {
        next.x = pos.x + dir.x * 0.1f;
        next.y = pos.y + dir.y * 0.1f;
        next.z = pos.z + dir.z * 0.1f;
        dir.y += 1.2f;
        delta.x = next.x - pos.x;
        delta.y = next.y - pos.y;
        delta.z = next.z - pos.z;
        if (!sampleTerrainAtNpcPosition(&pos.x, &delta.x, D_main_bss_80138058, &hit)) {
            t += 0.1f;
            pos = next;
        } else {
            *out = hit.pos;
            return 1;
        }
    } while (t < 5.0f);
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0FCA20", tickHudInstanceTargetingAndSpawns);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0FCA20", updatePlayerHudFrame);

void teardownHudInstancesAndUnbindNpcs(void) {
    struct factor5_list_node *var_s1_2;
    struct hud_struct *var_s0;
    struct hud_struct *var_s0_2;
    u16 temp_a0;
    u32 var_s1;
    u8 temp_v0;

    for (var_s1 = 0; var_s1 < 10;  var_s1++) {
        releaseTextureLutEntry(D_mission_overlay_8010CA30[0].texture_ids[var_s1]);
    }
    for (var_s1 = 0; var_s1 < 2;  var_s1++) {
        if (((D_mission_overlay_8010CA30[var_s1].secondaryWeapon == SECONDARY_WEAPON_SEEKER_MISSILES)
            || (D_mission_overlay_8010CA30[var_s1].secondaryWeapon == SECONDARY_WEAPON_SEEKER_TORPEDOS))
            && (D_mission_overlay_8010CA30[var_s1].unk210 != 0)) {
            destroyNpcSlotChain(D_mission_overlay_8010CA30[var_s1].unk212);
        }
        if (D_mission_overlay_8010CA30[var_s1].unk274 != 0) {
            factor5RemoveListNode(&D_mission_overlay_8010CA30[var_s1].node);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0FCA20", dispatchHudInstanceWeaponEffect);

u8 refreshPlayerSecondaryWeaponHud(u8 arg0) {
    s32 isAdvanced;

    if (arg0 == SECONDARY_WEAPON_UNUSED) {
        switch (gMissionState.secondaryWeapon) {
            case SECONDARY_WEAPON_MISSLES:
            case SECONDARY_WEAPON_SEEKER_MISSILES:
                isAdvanced = (gGameSettings.unlockAndSettingsFlags[0] >> 0xA) & 1;
                break;
            case SECONDARY_WEAPON_PROTON_TORPEDOS:
            case SECONDARY_WEAPON_SEEKER_TORPEDOS:
                isAdvanced = (gGameSettings.unlockAndSettingsFlags[0] >> 0xC) & 1;
                break;
            case SECONDARY_WEAPON_BOMBS:
                isAdvanced = (gGameSettings.unlockAndSettingsFlags[0] >> 0xF) & 1;
                break;
            default:
                isAdvanced = 0;
                break;
        }
    } else {
        isAdvanced = 0;
    }
    return configurePlayerSecondaryWeaponHud(arg0, gMissionState.secondaryWeapon, gMissionState.secondaryWeaponMax, isAdvanced);
}

void resetTransientPlayerStateFlags(void) {
    u8 var_s1;
    struct hud_struct *temp_s0;

    for (var_s1 = 0; var_s1 < 2;  var_s1++) {
        temp_s0 = &D_mission_overlay_8010CA30[var_s1];
        switch (temp_s0->secondaryWeapon) {
        case SECONDARY_WEAPON_SEEKER_MISSILES:
        case SECONDARY_WEAPON_SEEKER_TORPEDOS:
            temp_s0->secondaryWeaponState = 0;
            temp_s0->unk210 = 0;
            temp_s0->unk211 = 0;
            break;
        case SECONDARY_WEAPON_ION_CANNON:
        case SECONDARY_WEAPON_MISSLES:
        case SECONDARY_WEAPON_BOMBS:
        case SECONDARY_WEAPON_PROTON_TORPEDOS:
            temp_s0->secondaryWeaponState = 0;
            break;
        }
        if (getPlayerVehicleId(0) != CRAFT_XWING) {
            temp_s0->alpha_scaling = 1.0f;
        } else if (!isWeaponSlotReady(0U)) {
            temp_s0->alpha_scaling = 0.0f;
        } else {
            temp_s0->alpha_scaling = 1.0f;
        }
    }
}

void resetSecondaryWeaponCount(void) {
    u8 var_a0;

    for (var_a0 = 0; var_a0 < 2; var_a0++) {
        D_mission_overlay_8010CA30[var_a0].secondaryWeaponCount = D_mission_overlay_8010CA30[var_a0].secondaryWeaponReset;
    }
}

struct UnkHudVec3Words {
    s32 v[3];
};

s32 getActiveHudInstanceTargetPosition(struct UnkHudVec3Words *arg0) {
    struct hud_struct *hud = D_mission_overlay_8010CA30;

    if (hud->secondaryWeapon == 4 && hud->secondaryWeaponState != 0 && hud->unk228 != 0) {
        *arg0 = *(struct UnkHudVec3Words *)hud->unk21C;
        return 1;
    }
    return 0;
}

s32 isHudSecondaryWeaponActive(void) {
    s32 var_a0;

    var_a0 = 0;
    if (D_mission_overlay_8010CA30[0].secondaryWeapon == SECONDARY_WEAPON_BOMBS) {
        var_a0 = D_mission_overlay_8010CA30[0].secondaryWeaponState > 0U;
    }
    return var_a0;
}

u8 getHudSecondaryWeponCount(void) {
    return D_mission_overlay_8010CA30[0].secondaryWeaponCount;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0FCA20", fake_func_800FEF04);

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_0FCA20[] = {
    0x00000000,
    0x8FC20024,
};
