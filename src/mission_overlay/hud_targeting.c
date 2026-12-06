#include "common.h"

#include "crafts.h"
#include "game_settings.h"
#include "hud.h"
#include "mission_state.h"
#include "player.h"
#include "secondary_weapons.h"

#include "main/bss_80139020.h"
#include "main/math_vec_trig.h"
#include "main/texture_loader.h"
#include "main/npc_slots.h"
#include "main/asset_subchunk_loading.h"
#include "main/mesh_objects.h"
#include "main/matrix_frame_math.h"
#include "main/npc_cues_emitters.h"
#include "main/object_collision.h"
#include "main/craft_npc_spawning.h"
#include "main/musyx_synth.h"
#include "main/streamed_voices_3d_audio.h"
#include "mission_overlay/player_xwing.h"
#include "mission_overlay/mission_flow.h"
#include "mission_overlay/hud_targeting.h"

static struct hud_struct D_mission_overlay_8010CA30[2];

// Interim Data externs
extern char *D_mission_overlay_8010B424[];
extern u32 D_main_bss_80130B4C; /* gGameSettings.unlockAndSettingsFlags[0] */

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A90B0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A90C0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A90D0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A90DC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A90E8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A90F4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A9100);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A910C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A9118);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_targeting", D_mission_overlay_800A9124);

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

struct HudVec3 {
    f32 v[3];
};

/*
 * Full view of a hud_struct with the field types the targeting code uses. hud.h has 0x008 as a u16, 0x020 as a
 * u32, 0x208 as two u32 words, 0x218 as a u32 and 0x21C as a Vec3f array; the code stores bytes at 0x008, floats
 * at 0x020/0x20C/0x214/0x218 (0x214 is a u32 there too), a u16 at 0x208 and copies 0x21C as a 12-byte struct.
 */
struct HudInstance {
    /* 0x000 */ u8 secondaryWeapon;
    /* 0x001 */ u8 secondaryWeaponState;
    /* 0x002 */ u8 secondaryWeaponCount;
    /* 0x003 */ u8 secondaryWeaponReset;
    /* 0x004 */ u8 secondaryWeaponIsAdvanced;
    /* 0x005 */ u8 crosshairOnOff;
    /* 0x006 */ u8 fireOnRelease;
    /* 0x007 */ u8 released;
    /* 0x008 */ u8 fade;
    /* 0x009 */ u8 unk009;
    /* 0x00A */ u16 texture_ids[10];
    /* 0x020 */ f32 timer;
    /* 0x024 */ f32 alpha_scaling;
    /* 0x028 */ struct ui_element elements[10];
    /* 0x208 */ u16 target;
    /* 0x20A */ u16 unk20A;
    /* 0x20C */ f32 lockTimer;
    /* 0x210 */ u8 locked;
    /* 0x211 */ u8 unk211;
    /* 0x212 */ u16 lockSlot;
    /* 0x214 */ f32 switchTimer;
    /* 0x218 */ f32 chargeTime;
    /* 0x21C */ struct HudVec3 targetPos;
    /* 0x228 */ u8 hasImpact;
    /* 0x229 */ u8 unk229[3];
    /* 0x22C */ f32 holdTime;
    /* 0x230 */ struct factor5_list_node node;
    /* 0x270 */ u32 unk270;
    /* 0x274 */ u8 audioActive;
}; // size 0x278

struct UnkMusyxGatedObject;
s32 mostlyMusyxFlagGatedHelper(struct UnkMusyxGatedObject *);

extern u16 D_mission_overlay_8010B4B4[];

u16 findNearestTargetableNpcInRange(f32 *pos, u16 current, struct HudVec3 *out, struct HudInstance *hud, u8 *outGroup,
                                    f32 dt) {
    struct HudVec3 d;
    struct HudVec3 p;
    struct HudVec3 curPos;
    struct HudVec3 bestPos;
    struct findActiveNpcInSlotChain_arg1 iter;
    u8 bestGroup;
    u16 best;
    u8 found;
    s32 k;
    u16 n;
    u8 curGroup;
    f32 len;
    f32 bestDist;
    struct D_80130BB8_type *ctx;

    best = 0xFFFF;
    found = 0;
    k = 0;
    if (D_mission_overlay_8010B4B4[0] != 0xFFFF) {
        do {
            for (n = findActiveNpcInSlotChain(D_main_bss_80139560[D_mission_overlay_8010B4B4[k]], &iter); n != 0xFFFF;
                 n = revalidateNpcSlotIterator(&iter)) {
                ctx = getNpcContextByIndex(n);
                if (ctx->unk14 & 0x100) {
                    continue;
                }
                if (ctx->unk0C != 0) {
                    transformMeshPartIntoWorld((struct D_main_bss_801394E8_type *)ctx->unk0C, p.v);
                } else {
                    p = *(struct HudVec3 *)ctx->unk08;
                }
                d.v[0] = p.v[0] - pos[0];
                d.v[1] = p.v[1] - pos[1];
                d.v[2] = p.v[2] - pos[2];
                len = vec3Length(d.v);
                if (0.0f < len && len < 20.0f) {
                    d.v[0] /= len;
                    d.v[1] /= len;
                    d.v[2] /= len;
                    if (vec3Dot(d.v, pos + 3) > 0.985f) {
                        if (n == current) {
                            found = 1;
                            curPos = p;
                            curGroup = k;
                        }
                        if (best == 0xFFFF || !(bestDist < len)) {
                            best = n;
                            bestDist = len;
                            bestPos = p;
                            bestGroup = k;
                        }
                    }
                }
            }
            k++;
        } while (D_mission_overlay_8010B4B4[k] != 0xFFFF);
    }
    if (found && best != current) {
        hud->switchTimer += dt;
        if (hud->switchTimer < 2.0f) {
            *out = curPos;
            *outGroup = curGroup;
            return current;
        }
    }
    hud->switchTimer = 0.0f;
    if (best != 0xFFFF) {
        *out = bestPos;
        *outGroup = bestGroup;
    }
    return best;
}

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

    lookupHmtTextureByName(model, "a", 0, base.pos.v, rot, 0);
    pos = base.pos;
    dir.v[0] = mtx[3] * 4.0f + mtx[9];
    dir.v[1] = mtx[4] * 4.0f + mtx[10] + 2.0f;
    t = 0.0f;
    dir.v[2] = mtx[5] * 4.0f + mtx[11];
    do {
        next.v[0] = pos.v[0] + dir.v[0] * 0.1f;
        next.v[1] = pos.v[1] + dir.v[1] * 0.1f;
        next.v[2] = pos.v[2] + dir.v[2] * 0.1f;
        dir.v[1] += 1.2f;
        delta.v[0] = next.v[0] - pos.v[0];
        delta.v[1] = next.v[1] - pos.v[1];
        delta.v[2] = next.v[2] - pos.v[2];
        if (!sampleTerrainAtNpcPosition(pos.v, delta.v, D_main_bss_80138058, &hit)) {
            t += 0.1f;
            pos = next;
        } else {
            *out = hit.pos;
            return 1;
        }
    } while (t < 5.0f);
    return 0;
}

u8 tickHudInstanceTargetingAndSpawns(u8 idx, f32 dt, f32 *aim, struct D_main_bss_801394E8_type *model, u8 fire,
                                     u16 *outTarget, u16 key) {
    struct HudInstance *h;
    struct HudVec3 found;
    u8 group;
    u8 ret;
    u8 dis;
    u16 n;
    struct D_80130BB8_type *ctx;
    u8 cnt;
    f32 x;

    ret = 0;
    h = (struct HudInstance *)&D_mission_overlay_8010CA30[idx];
    h->crosshairOnOff = (D_main_bss_80130B4C >> 7) & 1;
    if (getPlayerVehicleId(0) == CRAFT_XWING && !isWeaponSlotReady(0)) {
        dis = 1;
        if (0.0f < h->alpha_scaling) {
            x = h->alpha_scaling - dt * 4.0f;
            h->alpha_scaling = x;
            if (x < 0.0f) {
                h->alpha_scaling = 0.0f;
            }
        }
    } else {
        if (h->alpha_scaling < 1.0f) {
            x = h->alpha_scaling + dt * 4.0f;
            h->alpha_scaling = x;
            if (1.0f < x) {
                h->alpha_scaling = 1.0f;
            }
        }
        dis = 0;
    }
    switch (h->secondaryWeapon) {
    case SECONDARY_WEAPON_SEEKER_MISSILES:
    case SECONDARY_WEAPON_SEEKER_TORPEDOS:
        switch (h->secondaryWeaponState) {
        case 0:
            if (fire) {
                if (h->secondaryWeaponCount != 0 && !dis) {
                    h->secondaryWeaponState = 1;
                    h->fade = 0;
                    h->released = 0;
                    h->chargeTime = 0.0f;
                    h->timer = 0.5f;
                } else {
                    bsearchFactor5TableByU16Key(0x67, 0x5A, 0x40);
                    h->secondaryWeaponState = 4;
                }
            }
            break;
        case 1:
            if (!dis) {
                h->chargeTime = h->chargeTime + dt;
                h->timer = h->timer - dt;
                if (0.0f < h->timer) {
                    h->fade = 190 - (u32)(h->timer * 190.0f * 2.0f);
                    if (h->fireOnRelease == 0) {
                        if (!fire) {
                            h->released = 1;
                            break;
                        }
                        if (h->released == 0) {
                            break;
                        }
                        if (h->chargeTime < 0.42f) {
                            h->released = 0;
                            ret = 1;
                            h->unk211 = 1;
                        } else {
                            h->released = 0;
                        }
                    } else {
                        if (fire) {
                            break;
                        }
                        h->released = 1;
                    }
                } else {
                    h->fade = 190;
                    h->secondaryWeaponState = 2;
                    h->target = 0xFFFF;
                    h->locked = 0;
                    h->lockSlot = 0xFFFF;
                    break;
                }
            }
            h->timer = 0.5f - h->timer;
            h->secondaryWeaponState = 3;
            break;
        case 2:
            if (dis) {
                if (h->locked) {
                    destroyNpcSlotChain(h->lockSlot);
                }
                h->target = 0xFFFF;
                h->locked = 0;
                h->timer = 0.5f;
                h->secondaryWeaponState = 3;
                break;
            }
            n = findNearestTargetableNpcInRange(aim, h->target, &found, h, &group, dt);
            if (h->locked == 0) {
                if (n != 0xFFFF && n == h->target) {
                    h->lockTimer = h->lockTimer - dt;
                    if (h->lockTimer < 0.0f) {
                        h->locked = 1;
                        h->targetPos = found;
                        h->lockTimer = 2.5f;
                        h->lockSlot = findFreeNpcSlotByKey(key, h->target);
                        if (group >= 4) {
                            bsearchFactor5TableByU16Key(0x69, 0x6E, 0xFF);
                        } else {
                            bsearchFactor5TableByU16Key(0x68, 0x6E, 0xFF);
                        }
                    }
                } else {
                    h->target = n;
                    h->lockTimer = 0.8f;
                }
            } else if (n != h->target) {
                h->lockTimer = h->lockTimer - dt;
                if (0.0f <= h->lockTimer) {
                    if (getNextSlotNpcTypeId(h->lockSlot) != 0xFFFF) {
                        ctx = getNpcContextByIndex(h->target);
                        if (ctx) {
                            if (ctx->unk0C != 0) {
                                transformMeshPartIntoWorld((struct D_main_bss_801394E8_type *)ctx->unk0C,
                                                           h->targetPos.v);
                            } else {
                                h->targetPos = *(struct HudVec3 *)ctx->unk08;
                            }
                        }
                    } else {
                    shortDrop:
                        h->lockTimer = 0.8f;
                        goto drop;
                    }
                } else {
                drop:
                    h->locked = 0;
                    h->target = 0xFFFF;
                    destroyNpcSlotChain(h->lockSlot);
                }
            } else {
                h->targetPos = found;
                h->lockTimer = 2.5f;
                if (getNextSlotNpcTypeId(h->lockSlot) == 0xFFFF) {
                    goto shortDrop;
                }
            }
            if (h->fireOnRelease == 0) {
                if (!fire) {
                    h->released = 1;
                    break;
                }
                if (h->released == 0) {
                    break;
                }
                h->released = 0;
            } else if (fire) {
                break;
            }
            if (h->locked) {
                *outTarget = h->target;
                destroyNpcSlotChain(h->lockSlot);
                ret = 1;
            }
            h->target = 0xFFFF;
            h->locked = 0;
            h->timer = 0.5f;
            h->secondaryWeaponState = 3;
            break;
        case 3:
            h->timer = h->timer - dt;
            if (0.0f < h->timer) {
                h->fade = (u32)(h->timer * 190.0f * 2.0f);
                if (dis) {
                    break;
                }
                if (h->fireOnRelease == 0) {
                    if (!fire) {
                        h->released = 1;
                        break;
                    }
                    if (h->released == 0) {
                        break;
                    }
                    h->released = 0;
                } else if (!fire) {
                    break;
                }
                if (h->secondaryWeaponCount == 0) {
                    break;
                }
                h->timer = 0.5f;
                h->secondaryWeaponState = 1;
            } else {
                h->fade = 0;
                h->secondaryWeaponState = 0;
            }
            break;
        case 4:
            if (!fire) {
                h->secondaryWeaponState = 0;
            }
            break;
        }
        break;
    case SECONDARY_WEAPON_BOMBS:
        switch (h->secondaryWeaponState) {
        case 0:
            if (fire) {
                if (h->secondaryWeaponCount != 0 && !dis) {
                    if (0.0f < aim[7]) {
                        h->secondaryWeaponState = 1;
                        h->fade = 0;
                        h->released = 0;
                        h->timer = 0.5f;
                    }
                } else {
                    bsearchFactor5TableByU16Key(0x67, 0x5A, 0x40);
                    h->secondaryWeaponState = 4;
                }
            }
            break;
        case 1:
            if (!dis) {
                h->timer = h->timer - dt;
                if (0.0f < h->timer) {
                    h->fade = 200 - (u32)(h->timer * 200.0f * 2.0f);
                } else {
                    h->fade = 200;
                    h->secondaryWeaponState = 2;
                }
                h->hasImpact = projectForwardTerrainImpactPoint(&h->targetPos, aim, model);
                if (h->fireOnRelease == 0) {
                    if (!fire) {
                        h->released = 1;
                    } else if (h->released != 0) {
                        h->released = 0;
                        ret = 1;
                        goto bombArmedTail;
                    }
                } else if (!fire) {
                    ret = 1;
                    goto bombArmedTail;
                }
                if (!(aim[7] <= 0.0f)) {
                    break;
                }
            }
        bombArmedTail:
            h->timer = 0.5f - h->timer;
            h->secondaryWeaponState = 3;
            break;
        case 2:
            h->hasImpact = projectForwardTerrainImpactPoint(&h->targetPos, aim, model);
            if (!dis) {
                if (h->fireOnRelease != 0) {
                    if (!fire) {
                        ret = 1;
                        goto bombReadyTail;
                    }
                } else if (!fire) {
                    h->released = 1;
                } else if (h->released != 0) {
                    h->released = 0;
                    ret = 1;
                    goto bombReadyTail;
                }
                if (!(aim[7] <= 0.0f)) {
                    break;
                }
            }
        bombReadyTail:
            h->timer = 0.5f;
            h->secondaryWeaponState = 3;
            break;
        case 3:
            h->timer = h->timer - dt;
            if (0.0f < h->timer) {
                h->fade = (u32)(h->timer * 200.0f * 2.0f);
            } else {
                h->fade = 0;
                if (fire) {
                    h->secondaryWeaponState = 4;
                } else {
                    h->secondaryWeaponState = 0;
                }
            }
            h->hasImpact = projectForwardTerrainImpactPoint(&h->targetPos, aim, model);
            if (dis) {
                break;
            }
            if (h->secondaryWeaponCount == 0) {
                break;
            }
            if (!(0.0f < aim[7])) {
                break;
            }
            if (h->fireOnRelease == 0) {
                if (!fire) {
                    h->released = 1;
                    break;
                }
                if (h->released == 0) {
                    break;
                }
                h->released = 0;
            } else if (!fire) {
                break;
            }
            h->timer = 0.5f;
            h->secondaryWeaponState = 1;
            break;
        case 4:
            if (!fire) {
                h->secondaryWeaponState = 0;
            }
            break;
        }
        break;
    case SECONDARY_WEAPON_MISSLES:
    case SECONDARY_WEAPON_PROTON_TORPEDOS:
    case SECONDARY_WEAPON_CLUSTER_MISSILES:
    case SECONDARY_WEAPON_SEEKER_CLUSTER_MISSILES:
        switch (h->secondaryWeaponState) {
        case 0:
            if (fire) {
                if (h->secondaryWeaponCount != 0 && !dis) {
                    ret = 1;
                } else {
                    bsearchFactor5TableByU16Key(0x67, 0x5A, 0x40);
                }
                h->secondaryWeaponState = 1;
            }
            break;
        case 1:
            if (!fire) {
                h->secondaryWeaponState = 0;
            }
            break;
        }
        break;
    case SECONDARY_WEAPON_ION_CANNON:
        switch (h->secondaryWeaponState) {
        case 0:
            if (fire) {
                if (h->secondaryWeaponCount != 0 && !dis) {
                    h->secondaryWeaponState = 1;
                    h->holdTime = 0.0f;
                    play3DSoundEvent((struct Unk3DAudioNode *)&h->node, (struct Unk3DVecCopy *)aim,
                                     (struct Unk3DVecCopy *)(aim + 9), 18.0f, 0.2f, 7, 0x3A, 0x64, 0x3C);
                    safeLookup3DSoundEntry(mostlyMusyxFlagGatedHelper((struct UnkMusyxGatedObject *)&h->node), 0);
                    h->audioActive = 1;
                } else {
                    bsearchFactor5TableByU16Key(0x67, 0x5A, 0x40);
                    h->secondaryWeaponState = 2;
                }
            }
            break;
        case 1:
            h->holdTime = h->holdTime + dt;
            dt = h->holdTime / 3.0f + 0.1f;
            if (1.0f < dt) {
                dt = 1.0f;
            }
            if (!fire || dis) {
                factor5RemoveListNode(&h->node);
                h->audioActive = 0;
                if (dis) {
                    h->secondaryWeaponState = 2;
                } else {
                    h->secondaryWeaponState = 0;
                    if (0.0f < h->holdTime) {
                        ret = 1;
                    }
                }
            } else {
                updateActive3DAudioSource((struct Unk3DAudioSource *)&h->node, (struct Unk3DVec *)aim,
                                          (struct Unk3DVec *)(aim + 9), 0x64);
                safeLookup3DSoundEntry(mostlyMusyxFlagGatedHelper((struct UnkMusyxGatedObject *)&h->node),
                                       (u32)(dt * 16383.0f));
            }
            break;
        case 2:
            if (!fire) {
                h->secondaryWeaponState = 0;
            }
            break;
        }
        break;
    }
    cnt = h->secondaryWeaponCount;
    if (cnt != 0xFF && ret && cnt != 0) {
        h->secondaryWeaponCount = cnt - 1;
    }
    return ret;
}

/* The per-player vehicle slots (stride 0x144, see initPlayerVehicleStateTables). */
struct HudVehicleSlotState {
    /* 0x00 */ u8 pad00[4];
    /* 0x04 */ u16 mode;
    /* 0x06 */ u8 pad06[0x22];
    /* 0x28 */ Mat4x3 mtx;
};

struct HudVehicleSlot {
    /* 0x000 */ u8 active;
    /* 0x001 */ u8 pad001[3];
    /* 0x004 */ struct HudVehicleSlotState *state;
    /* 0x008 */ u8 pad008[0x13C];
};

extern struct HudVehicleSlot D_main_bss_80138D18[];

/* The view a HUD frame is drawn into: screen size, field of view, view matrix and the ui_element draw list. */
struct HudCam {
    /* 0x00 */ u8 pad00[8];
    /* 0x08 */ struct ui_element *tail;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ s32 width;
    /* 0x14 */ s32 height;
    /* 0x18 */ u8 pad18[8];
    /* 0x20 */ f32 fov;
    /* 0x24 */ f32 nearZ;
    /* 0x28 */ f32 farZ;
    /* 0x2C */ Mat4x3 mtx;
};

struct HudByte2 {
    u8 x, y;
};

struct HudFloat2 {
    f32 x, y;
};

extern struct HudByte2 D_mission_overlay_8010B3F0[];
extern struct HudFloat2 D_mission_overlay_8010B3FC[];
u8 isCameraTransitionIdle(void);
void transformVec3ByMat34(Mat4x3, Vec3f, Vec3f);
f32 cosf(f32);
f32 sinf(f32);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

static inline void setCrosshairRingColor(struct rgba *c, u8 on, u8 bomb, u8 seeker, u8 fade, f32 alpha) {
    if (on) {
        if (bomb) {
            c->r = 0;
            c->g = 0xFF;
            c->b = 0;
            c->a = (1.0f - fade / 200.0f) * 100.0f;
        } else if (seeker) {
            c->r = 0;
            c->g = 0xFF;
            c->b = 0;
            c->a = (1.0f - fade / 190.0f) * 100.0f;
        } else {
            c->r = 0;
            c->g = 0xFF;
            c->b = 0;
            c->a = 100;
        }
    }
    c->a = c->a * alpha;
}

/* Positions the crosshair rings (and the seeker lock and bomb markers) of HUD instance idx in the view *cam. */
void updatePlayerHudFrame(u8 idx, struct HudCam **cam, f32 *aim) {
    f32 pts[3][3]; /* only two points are used; three set the frame layout (v at sp+0x38) */
    Vec3f v;
    struct HudInstance *h;
    f32 sx;
    f32 sy;
    f32 f;
    f32 s;
    f32 ys;
    f32 *m;
    u32 i;
    u8 seeker;
    u8 bomb;

    if (D_mission_overlay_8010CA1C & 0x100) {
        return;
    }
    h = (struct HudInstance *)&D_mission_overlay_8010CA30[idx];
    if (h->crosshairOnOff && getPlayerVehicleId(0) == CRAFT_SNOWSPEEDER && !isCameraTransitionIdle()) {
        return;
    }
    sx = (f32)(*cam)->width / 320.0f;
    sy = (f32)(*cam)->height / 240.0f;
    if (h->crosshairOnOff || ((h->secondaryWeapon == SECONDARY_WEAPON_SEEKER_MISSILES ||
                               h->secondaryWeapon == SECONDARY_WEAPON_SEEKER_TORPEDOS) &&
                              h->secondaryWeaponState != 0)) {
        if (getPlayerVehicleId(0) == CRAFT_SNOWSPEEDER) {
            v[0] = aim[6] * 0.35f;
            v[1] = aim[7] * 0.35f;
            v[2] = aim[8] * 0.35f;
        } else if (getPlayerVehicleId(0) == CRAFT_T16) {
            v[0] = aim[6] * 0.7f;
            v[1] = aim[7] * 0.7f;
            v[2] = aim[8] * 0.7f;
        } else {
            v[0] = v[1] = v[2] = 0.0f;
        }
        if (D_main_bss_80138D18[0].state->mode != 3) {
            pts[0][0] = aim[0] + v[0] * 0.3f + aim[3] * 2.0f;
            pts[0][1] = aim[1] + v[1] * 0.3f + aim[4] * 2.0f;
            pts[0][2] = aim[2] + v[2] * 0.3f + aim[5] * 2.0f;
            pts[1][0] = aim[0] + v[0] + aim[3] * 6.0f;
            pts[1][1] = aim[1] + v[1] + aim[4] * 6.0f;
            pts[1][2] = aim[2] + v[2] + aim[5] * 6.0f;
        } else {
            // original game bug, kept to match: if vehicle slot 0 is inactive, m is never set and m[9..11] is
            // read unset (the same in the other camera-mode-3 block of this function).
            for (i = 0; i < 1; i++) {
                if (D_main_bss_80138D18[i].active) {
                    m = D_main_bss_80138D18[i].state->mtx[0];
                    break;
                }
            }
            if (getPlayerVehicleId(0) != CRAFT_SNOWSPEEDER) {
                pts[0][0] = pts[1][0] = m[9] + aim[3] * 2.0f;
                pts[0][1] = pts[1][1] = m[10] + aim[4] * 2.0f;
                pts[0][2] = pts[1][2] = m[11] + aim[5] * 2.0f;
            } else {
                pts[0][0] = pts[1][0] = m[9] + aim[3] * 2.0f;
                pts[0][1] = pts[1][1] = m[10] + aim[4] * 2.0f + 0.2f;
                pts[0][2] = pts[1][2] = m[11] + aim[5] * 2.0f;
            }
        }
        f = (*cam)->fov * 0.008726646f;
        f = cosf(f) / sinf(f);
        for (i = 0; i < 2; i++) {
            transformVec3ByMat34((*cam)->mtx, pts[i], v);
            pts[i][0] = v[0] * f / v[2] * 0.75f;
            pts[i][1] = v[1] * f / v[2];
            pts[i][2] = v[2];
        }
        h->elements[0].xpos = (f32)((*cam)->width / 2) * pts[0][0] - sx * 16.0f;
        h->elements[0].ypos = (f32)((*cam)->height / 2) * pts[0][1] - sy * 16.0f;
        h->elements[0].width_scale = (f32)(*cam)->width * 0.003125f;
        h->elements[0].height_scale = (f32)(*cam)->height * 0.004166667f;
        seeker = h->secondaryWeaponState != 0;
        bomb = 0;
        if (h->secondaryWeapon == SECONDARY_WEAPON_BOMBS) {
            bomb = seeker;
        }
        setCrosshairRingColor(&h->elements[0].rgba, h->crosshairOnOff, bomb, seeker, h->fade, h->alpha_scaling);
        h->elements[0].prev = (*cam)->tail;
        if (h->elements[0].prev != NULL) {
            (*cam)->tail->next = &h->elements[0];
        }
        h->elements[0].next = NULL;
        (*cam)->tail = &h->elements[0];
        h->elements[1].xpos = (f32)((*cam)->width / 2) * pts[1][0] - sx * 8.0f;
        h->elements[1].ypos = (f32)((*cam)->height / 2) * pts[1][1] - sy * 8.0f;
        h->elements[1].width_scale = (f32)(*cam)->width * 0.003125f;
        h->elements[1].height_scale = (f32)(*cam)->height * 0.004166667f;
        seeker = h->secondaryWeaponState != 0;
        bomb = 0;
        if (h->secondaryWeapon == SECONDARY_WEAPON_BOMBS) {
            bomb = seeker;
        }
        setCrosshairRingColor(&h->elements[1].rgba, h->crosshairOnOff, bomb, seeker, h->fade, h->alpha_scaling);
        h->elements[1].prev = (*cam)->tail;
        if (h->elements[1].prev != NULL) {
            (*cam)->tail->next = &h->elements[1];
        }
        h->elements[1].next = NULL;
        (*cam)->tail = &h->elements[1];
    }
    switch (h->secondaryWeapon) {
    case SECONDARY_WEAPON_SEEKER_MISSILES:
    case SECONDARY_WEAPON_SEEKER_TORPEDOS:
        if (h->secondaryWeaponState == 0) {
            break;
        }
        if (D_main_bss_80138D18[0].state->mode != 3) {
            pts[0][0] = aim[0] + aim[3] * 2.0f;
            pts[0][1] = aim[1] + aim[4] * 2.0f;
            pts[0][2] = aim[2] + aim[5] * 2.0f;
            pts[1][0] = aim[0] + aim[3] * 6.0f;
            pts[1][1] = aim[1] + aim[4] * 6.0f;
            pts[1][2] = aim[2] + aim[5] * 6.0f;
        } else {
            // original game bug, kept to match: if vehicle slot 0 is inactive, m is never set and m[9..11] is
            // read unset (the same in the other camera-mode-3 block of this function).
            for (i = 0; i < 1; i++) {
                if (D_main_bss_80138D18[i].active) {
                    m = D_main_bss_80138D18[i].state->mtx[0];
                    break;
                }
            }
            if (getPlayerVehicleId(0) != CRAFT_SNOWSPEEDER) {
                pts[0][0] = pts[1][0] = m[9] + aim[3] * 2.0f;
                pts[0][1] = pts[1][1] = m[10] + aim[4] * 2.0f;
                pts[0][2] = pts[1][2] = m[11] + aim[5] * 2.0f;
            } else {
                pts[0][0] = pts[1][0] = m[9] + aim[3] * 2.0f;
                pts[0][1] = pts[1][1] = m[10] + aim[4] * 2.0f + 0.2f;
                pts[0][2] = pts[1][2] = m[11] + aim[5] * 2.0f;
            }
        }
        f = (*cam)->fov * 0.008726646f;
        f = cosf(f) / sinf(f);
        for (i = 0; i < 2; i++) {
            transformVec3ByMat34((*cam)->mtx, pts[i], v);
            pts[i][0] = v[0] * f / v[2] * 0.75f;
            pts[i][1] = v[1] * f / v[2];
            pts[i][2] = v[2];
        }
        h->elements[8].xpos = (f32)((*cam)->width / 2) * pts[0][0] - sx * 16.0f;
        h->elements[8].ypos = (f32)((*cam)->height / 2) * pts[0][1] - sy * 16.0f;
        h->elements[8].width_scale = (f32)(*cam)->width * 0.003125f;
        h->elements[8].height_scale = (f32)(*cam)->height * 0.004166667f;
        h->elements[8].rgba.a = h->fade * h->alpha_scaling;
        h->elements[8].prev = (*cam)->tail;
        if (h->elements[8].prev != NULL) {
            (*cam)->tail->next = &h->elements[8];
        }
        h->elements[8].next = NULL;
        (*cam)->tail = &h->elements[8];
        h->elements[9].xpos = (f32)((*cam)->width / 2) * pts[1][0] - sx * 8.0f;
        h->elements[9].ypos = (f32)((*cam)->height / 2) * pts[1][1] - sy * 8.0f;
        h->elements[9].width_scale = (f32)(*cam)->width * 0.003125f;
        h->elements[9].height_scale = (f32)(*cam)->height * 0.004166667f;
        h->elements[9].rgba.a = h->elements[8].rgba.a;
        h->elements[9].prev = (*cam)->tail;
        if (h->elements[9].prev != NULL) {
            (*cam)->tail->next = &h->elements[9];
        }
        h->elements[9].next = NULL;
        (*cam)->tail = &h->elements[9];
        if (!h->locked || getNextSlotNpcTypeId(h->lockSlot) == 0xFFFF) {
            break;
        }
        *(struct HudVec3 *)pts[0] = h->targetPos;
        f = (*cam)->fov * 0.008726646f;
        f = cosf(f) / sinf(f);
        transformVec3ByMat34((*cam)->mtx, pts[0], v);
        if (v[2] < 0.1f) {
            goto lost;
        }
        pts[0][0] = v[0] * f / v[2] * 0.75f;
        pts[0][1] = v[1] * f / v[2];
        pts[0][2] = v[2];
        if (fabsfAsm(pts[0][0]) > 1.1f || fabsfAsm(pts[0][1]) > 1.1f) {
        lost:
            destroyNpcSlotChain(h->lockSlot);
            h->locked = 0;
            h->target = 0xFFFF;
            break;
        }
        s = f * 3.0f / pts[0][2];
        s = (s < 1.0f) ? 1.0f : (s > 5.0f) ? 5.0f : s;
        ys = s * (f32)(*cam)->height / 240.0f;
        s = s * ((f32)(*cam)->width / 320.0f);
        for (i = 0; i < 5; i++) {
            h->elements[i + 3].xpos = (f32)((*cam)->width / 2) * pts[0][0] + D_mission_overlay_8010B3FC[i].x * s -
                                      D_mission_overlay_8010B3F0[i].x * sx;
            h->elements[i + 3].ypos = (f32)((*cam)->height / 2) * pts[0][1] + D_mission_overlay_8010B3FC[i].y * ys -
                                      D_mission_overlay_8010B3F0[i].y * sy;
            h->elements[i + 3].width_scale = (f32)(*cam)->width * 0.003125f;
            h->elements[i + 3].height_scale = (f32)(*cam)->height * 0.004166667f;
            h->elements[i + 3].prev = (*cam)->tail;
            if (h->elements[i + 3].prev != NULL) {
                (*cam)->tail->next = &h->elements[i + 3];
            }
            h->elements[i + 3].next = NULL;
            (*cam)->tail = &h->elements[i + 3];
        }
        break;
    case SECONDARY_WEAPON_BOMBS:
        if (h->secondaryWeaponState == 0 || !h->hasImpact) {
            break;
        }
        f = (*cam)->fov * 0.008726646f;
        f = cosf(f) / sinf(f);
        transformVec3ByMat34((*cam)->mtx, h->targetPos.v, pts[0]);
        if ((*cam)->nearZ < pts[0][2] && pts[0][2] < (*cam)->farZ) {
            pts[0][0] = pts[0][0] * f / pts[0][2] * 0.75f;
            pts[0][1] = pts[0][1] * f / pts[0][2];
            if (fabsfAsm(pts[0][0]) < 1.1f && fabsfAsm(pts[0][1]) < 1.1f) {
                h->elements[2].xpos = (f32)((*cam)->width / 2) * pts[0][0] - sx * 10.0f;
                h->elements[2].ypos = (f32)((*cam)->height / 2) * pts[0][1] - sy * 10.0f;
                h->elements[2].width_scale = (f32)(*cam)->width * 0.003125f;
                h->elements[2].height_scale = (f32)(*cam)->height * 0.004166667f;
                h->elements[2].rgba.a = h->fade;
                h->elements[2].prev = (*cam)->tail;
                if (h->elements[2].prev != NULL) {
                    (*cam)->tail->next = &h->elements[2];
                }
                h->elements[2].next = NULL;
                (*cam)->tail = &h->elements[2];
            }
        }
        break;
    }
}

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

/* Argument block of the 0xA message sent to a spawned missile's slot chain (0x20 bytes on the stack). */
struct HudCueArgs {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ u16 target;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ f32 speed;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 pad15[0xB];
};

extern f32 D_mission_overlay_8010B44C[];
extern f32 D_mission_overlay_8010B454[];
extern f32 D_mission_overlay_8010B45C[];
extern f32 D_mission_overlay_8010B464[];
extern f32 D_mission_overlay_8010B46C[];
extern f32 D_mission_overlay_8010B474[];
extern f32 D_mission_overlay_8010B47C[];
extern f32 D_mission_overlay_8010B484[];
extern f32 D_mission_overlay_8010B48C[];
extern f32 D_mission_overlay_8010B494[];
extern f32 D_mission_overlay_8010B49C[];
extern f32 D_mission_overlay_8010B4A4[];
extern f32 D_mission_overlay_8010B4AC[];
extern f32 D_mission_overlay_8010B4C0[];
extern f32 D_mission_overlay_8010B4CC[];
void accumulateVectorInObjectFrame(f32 *out, f32 *local, f32 *frame);

void dispatchHudInstanceWeaponEffect(u8 idx, u16 owner, f32 *aim, struct D_main_bss_801394E8_type *model, s32 weapon,
                                     s32 side, u16 target) {
    Mat4x3 xf;
    Mat4x3 rot;
    Mat4x3 basis;
    struct HudCueArgs args;
    f32 scale[3];
    struct hud_struct *h;
    u16 cue;
    f32 one;
    f32 t;
    f32 u;

    switch (weapon) {
    case SECONDARY_WEAPON_SEEKER_MISSILES:
    case SECONDARY_WEAPON_SEEKER_TORPEDOS:
        {
            struct hud_struct *huds = D_mission_overlay_8010CA30;

            h = &huds[idx];
        }
        if (h->unk211 != 0) {
            h->unk211 = 0;
            goto unguided;
        }
        lookupHmtTextureByName(model, "scnd", side, xf[0], rot, 0);
        if (weapon == SECONDARY_WEAPON_SEEKER_MISSILES) {
            cue = dispatchCueByCategory(0xA, owner, xf[0], D_mission_overlay_8010B4C0, 1, 4.0f,
                                        D_mission_overlay_8010B47C[h->secondaryWeaponIsAdvanced]);
            args.unk0C = D_mission_overlay_8010B46C[h->secondaryWeaponIsAdvanced];
            args.unk10 = D_mission_overlay_8010B474[h->secondaryWeaponIsAdvanced];
        } else {
            cue = dispatchCueByCategory(0xD, owner, xf[0], D_mission_overlay_8010B4C0, 1, 4.0f,
                                        D_mission_overlay_8010B494[h->secondaryWeaponIsAdvanced]);
            args.unk0C = D_mission_overlay_8010B484[h->secondaryWeaponIsAdvanced];
            args.unk10 = D_mission_overlay_8010B48C[h->secondaryWeaponIsAdvanced];
        }
        args.unk00 = 0;
        args.target = target;
        args.unk04 = 0;
        args.unk14 = 0;
        args.speed = 10.0f;
        slotDispatcherIter(cue, 0xA, &args);
        if (weapon == SECONDARY_WEAPON_SEEKER_MISSILES) {
            play3DSoundEvent(NULL, (struct Unk3DVecCopy *)aim, (struct Unk3DVecCopy *)(aim + 9), 18.0f, 0.2f, 0, 0x46,
                             0x78, 0);
        } else {
            play3DSoundEvent(NULL, (struct Unk3DVecCopy *)aim, (struct Unk3DVecCopy *)(aim + 9), 18.0f, 0.2f, 0, 0x46,
                             0x78, 0);
        }
        break;
    case SECONDARY_WEAPON_BOMBS:
        lookupHmtTextureByName(model, "zb", 0, xf[0], rot, 0);
        xf[3][0] = aim[3] * 4.0f + aim[9];
        xf[3][1] = aim[4] * 4.0f + aim[10] + 2.0f;
        xf[3][2] = aim[5] * 4.0f + aim[11];
        dispatchCueByCategory(8, owner, xf[0], NULL, 0, 0.0f,
                              D_mission_overlay_8010B4AC[D_mission_overlay_8010CA30[idx].secondaryWeaponIsAdvanced]);
        play3DSoundEvent(NULL, (struct Unk3DVecCopy *)aim, (struct Unk3DVecCopy *)(aim + 9), 18.0f, 0.2f, 0, 0x47, 0x78,
                         0);
        break;
    case SECONDARY_WEAPON_MISSLES:
    case SECONDARY_WEAPON_PROTON_TORPEDOS:
    unguided:
        lookupHmtTextureByName(model, "scnd", side, xf[0], rot, 0);
        if (weapon == SECONDARY_WEAPON_MISSLES) {
            dispatchCueByCategory(0xA, owner, xf[0], D_mission_overlay_8010B4C0, 1,
                                  D_mission_overlay_8010B44C[D_mission_overlay_8010CA30[idx].secondaryWeaponIsAdvanced],
                                  D_mission_overlay_8010B454[D_mission_overlay_8010CA30[idx].secondaryWeaponIsAdvanced]);
            play3DSoundEvent(NULL, (struct Unk3DVecCopy *)aim, (struct Unk3DVecCopy *)(aim + 9), 18.0f, 0.2f, 0, 0x46,
                             0x78, 0);
        } else {
            dispatchCueByCategory(0xD, owner, xf[0], D_mission_overlay_8010B4C0, 1,
                                  D_mission_overlay_8010B45C[D_mission_overlay_8010CA30[idx].secondaryWeaponIsAdvanced],
                                  D_mission_overlay_8010B464[D_mission_overlay_8010CA30[idx].secondaryWeaponIsAdvanced]);
            play3DSoundEvent(NULL, (struct Unk3DVecCopy *)aim, (struct Unk3DVecCopy *)(aim + 9), 18.0f, 0.2f, 0, 0x46,
                             0x78, 0);
        }
        break;
    case SECONDARY_WEAPON_CLUSTER_MISSILES:
    case SECONDARY_WEAPON_SEEKER_CLUSTER_MISSILES:
        lookupHmtTextureByName(model, "scnd", side, xf[0], rot, 0);
        cue = dispatchCueByCategory(0xE, owner, xf[0], D_mission_overlay_8010B4C0, 1,
                                    D_mission_overlay_8010B49C[D_mission_overlay_8010CA30[idx].secondaryWeaponIsAdvanced],
                                    D_mission_overlay_8010B4A4[D_mission_overlay_8010CA30[idx].secondaryWeaponIsAdvanced]);
        if (weapon == SECONDARY_WEAPON_SEEKER_CLUSTER_MISSILES) {
            args.unk00 = 0;
            slotDispatcherIter(cue, 0xA, &args);
        }
        play3DSoundEvent(NULL, (struct Unk3DVecCopy *)aim, (struct Unk3DVecCopy *)(aim + 9), 18.0f, 0.2f, 0, 0x46, 0x78,
                         0);
        break;
    case SECONDARY_WEAPON_ION_CANNON:
        lookupHmtTextureByName(model, "scnd", side, xf[0], rot, 0);
        if (D_main_bss_80138D18[gPlayers[0].inner.unk0B8].state->mode == 3 && gPlayers[0].inner.unk0B4 == 1) {
            accumulateVectorInObjectFrame(xf[0], D_mission_overlay_8010B4CC, (f32 *)&gPlayers[0].inner);
        }
        one = 1.0f;
        mat34CrossRowsAndCopyPos(basis, xf, one);
        {
            struct HudInstance *huds = (struct HudInstance *)D_mission_overlay_8010CA30;

            t = huds[idx].holdTime / 3.0f;
        }
        if (one < t) {
            t = one;
        }
        u = t;
        if (t < 0.25f) {
            u = 0.25f;
        }
        scale[0] = u * 3.0f;
        scale[1] = u * 3.0f;
        scale[2] = u * 5.0f;
        t = t + 0.1f;
        if (one < t) {
            t = one;
        }
        dispatchCueByCategory(0xC, owner, xf[0], scale, 1, 10.0f, t * 4.0f);
        play3DSoundEvent(NULL, (struct Unk3DVecCopy *)aim, (struct Unk3DVecCopy *)(aim + 9), 20.0f, 0.2f, 0, 0x34, 0x78,
                         0x3C);
        break;
    }
}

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

u8 isHudSecondaryWeaponActive(void) {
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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/hud_targeting", fake_func_800FEF04);

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_0FCA20[] = {
    0x00000000,
    0x8FC20024,
};
