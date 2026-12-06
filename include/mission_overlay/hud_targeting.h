#ifndef MISSION_HUD_TARGETING_H
#define MISSION_HUD_TARGETING_H

#include "PR/ultratypes.h"
#include "common_types.h"

u8   configurePlayerSecondaryWeaponHud(u8, u8, u8, u8);
void resetHudInstancesAndUnbindNpcs(void);
void teardownHudInstancesAndUnbindNpcs(void);
u8   refreshPlayerSecondaryWeaponHud(u8);
void resetTransientPlayerStateFlags(void);
void resetSecondaryWeaponCount(void);
u8   isHudSecondaryWeaponActive(void);
u8   getHudSecondaryWeponCount(void);

struct D_main_bss_801394E8_type;
/* Ticks HUD instance idx: aim, lock-on and spawning; writes the locked target to *outTarget. */
u8   tickHudInstanceTargetingAndSpawns(u8 idx, f32 dt, f32 *aim, struct D_main_bss_801394E8_type *model, u8 fire,
                                       u16 *outTarget, u16 key);
/* Fires weapon `weapon` from HUD instance idx for NPC owner at target. */
void dispatchHudInstanceWeaponEffect(u8 idx, u16 owner, f32 *aim, struct D_main_bss_801394E8_type *model, s32 weapon,
                                     s32 side, u16 target);
struct HudCam;
/* Draws player idx's HUD frame (crosshair, rings, vehicle slots) for camera *cam aiming at aim. */
void updatePlayerHudFrame(u8 idx, struct HudCam **cam, f32 *aim);

#endif