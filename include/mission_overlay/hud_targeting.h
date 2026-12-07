#ifndef MISSION_HUD_TARGETING_H
#define MISSION_HUD_TARGETING_H

#include "PR/ultratypes.h"
#include "common_types.h"

u8   configurePlayerSecondaryWeaponHud(u8, u8, u8, u8);
void resetHudInstancesAndUnbindNpcs(void);
void teardownHudInstancesAndUnbindNpcs(void);
u8   refreshPlayerSecondaryWeaponHud(u8);
void resetTargetingHudStates(void);
void resetSecondaryWeaponCount(void);
u8   isBombSightActive(void);
u8   getHudSecondaryWeaponCount(void);

struct MeshInstance;
/* Ticks HUD instance idx: trigger, charge and seeker lock-on; returns 1 when the weapon fires and writes the
   locked target to *outTarget. The caller then spawns the shot with fireSecondaryWeapon. */
u8   updateSecondaryWeaponFireState(u8 idx, f32 dt, f32 *aim, struct MeshInstance *model, u8 fire,
                                       u16 *outTarget, u16 key);
/* Fires weapon `weapon` from HUD instance idx for NPC owner at target. */
void fireSecondaryWeapon(u8 idx, u16 owner, f32 *aim, struct MeshInstance *model, s32 weapon,
                                     s32 side, u16 target);
struct HudCam;
/* Draws player idx's HUD frame (crosshair, rings, vehicle slots) for camera *cam aiming at aim. */
void updatePlayerHudFrame(u8 idx, struct HudCam **cam, f32 *aim);

#endif