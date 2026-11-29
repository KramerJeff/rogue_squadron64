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

## Second pass

Matched `integrateFalconFlightPhysics` (54), `bindFalconSubmodelMaterials` (151). `playerFalconInit` (140) is a draft at score 32.

- `integrateFalconFlightPhysics`: `d = arg1 - arg0` computed once (reused by `fabsfAsm(d)` and the `d > 180` test); the two step values are a nested ternary inside `arg0 += arg2 * (...)`; the 0.35 early exit is `else { arg0 = arg1; }` followed by one `return arg0;` (the target's `bc1fl mov.s` joins the shared return). Uses the approved `fabsfAsm`. The two garbage rodata padding words are a `const u32 rodata_pad_0BAFF0[2]` at the end of the file.
- `bindFalconSubmodelMaterials`: the two material-chain loops are one `static inline foldMaterialChain(p, mat, m)` called twice (`clearVec4QuadStruct(m)`, then for each list node up to the sentinel `object + 0xC`: copy `m` to a stack `FalconMat` struct and `mat3x4Multiply(node->mtx, tmp, m)`). Written inline in the function the s3/s4 registers came out swapped. Local `FalconState` (the 0xC4-byte state block malloc'd by `playerFalconUpdate`) and `FalconMat`/`FalconVec` wrappers (struct copy of 0x30 bytes / 3 floats) are defined at the top of the file. The vec3 copy is a struct copy of `somevector0`; the zero branch needs a `f32 zero` local to get `mtc1` + `swc1`.
- `playerFalconInit`: draft under `INCLUDE_ASM`. All 140 instructions match in kind; the remaining differences are float register numbering and rodata order. The target loads 1.0f (`state->one`), 20.0f, 5.0f and 0.5f next to their stores (reusing `$f8`) while hoisting every other constant above the stores. Moving the source statements for these four only changes which stores are scheduled early; one ordering (the four moved to just before `blaster_to_fire = 0`) gives a matching rodata but score 53. Not permuted.
- Header notes: `playerFalconInit`/`bindFalconSubmodelMaterials` are not in `0BAFF0.h`; local `lookupHmtMaterialByName(void *, char *, s32 *)` is declared locally (three other files declare it three different ways; a header in `main/56F50.h` would be right). `clearVec4QuadStruct`/`mat3x4Multiply` are declared locally although `main/1D000.h`/`main/192E0.h` have them (not included to avoid touching other includes).
