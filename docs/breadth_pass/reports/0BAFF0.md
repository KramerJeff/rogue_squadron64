# mission_overlay/0BAFF0

## Port from build-check

Matched `triggerFalconEngineEffect` (92), `spawnFalconEngineParticles` (138), `playerFalconUpdate` (266).

- Aliased array types replaced by local view structs over `D_main_bss_80137DBC[][0x2A0]` (`FalconEngPlayer`, `FalconSpawnPlayer`, `FalconUpdPlayer`, `FalconUpdCam`).
- `playerFalconUpdate` uses `struct D_80130BB8_type`, `D_main_bss_80139560[1]`/`[14]`, and the header prototype of `refreshPlayerSecondaryWeaponHud` (their extra `& 0xFF` is not needed).
- It needs a second local copy of `arg2` (`spawnArgs`) for the `playerFalconInit` argument; without it the frame shrinks (seen on the identical T16 handler).
- `triggerFalconEngineEffect` needs the cue-name table address in its own local before adding the index.
- Pad input uses `D_main_bss_80130B88[].button`; key masks use `union ControllerSettings` (`fire_blasters`, `(u8)fire_secondary`, `fire_mode`).
- Not tried: the tier B and C functions. The `integrateFalconFlightPhysics` draft is unchanged.

## Legitimacy fixes

Declarations of the shared functions called here now agree with their definitions (owning header where it can be included, else one matching local prototype); pointer arguments that no longer convert implicitly have explicit casts. Object match.
