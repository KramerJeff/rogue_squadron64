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

`D_main_bss_80137DBC` is gone from the C: every use is now `gPlayers[i].inner` with the real `struct inner_player_struct` (the local views of it are deleted), and the store that indexed before the array is `gPlayers[i].unk002`. The only differences left are relocation names (same address).

`reloc_addrs.txt` lines needed (check_func shows a name-only DIFF until they are added):

```
rom:0xBB628 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4
rom:0xBB644 reloc:MIPS_LO16 symbol:gPlayers addend:+0x4
rom:0xBC21C reloc:MIPS_HI16 symbol:gPlayers addend:+0x4
rom:0xBC238 reloc:MIPS_LO16 symbol:gPlayers addend:+0x4
rom:0xBC4E8 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4
rom:0xBC4EC reloc:MIPS_LO16 symbol:gPlayers addend:+0x4
rom:0xBC64C reloc:MIPS_HI16 symbol:gPlayers addend:+0x4
rom:0xBC650 reloc:MIPS_LO16 symbol:gPlayers addend:+0x4
rom:0xBC6B8 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4
rom:0xBC6BC reloc:MIPS_LO16 symbol:gPlayers addend:+0x4
rom:0xBC740 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4
rom:0xBC744 reloc:MIPS_LO16 symbol:gPlayers addend:+0x4
rom:0xBC788 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4
rom:0xBC78C reloc:MIPS_LO16 symbol:gPlayers addend:+0x4
```
