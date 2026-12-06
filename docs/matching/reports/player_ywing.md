
## Port from build-check

Source: MikeSemicolonD/rogue_squadron64, branch build-check, b470215. Final state: `OBJECT MATCH`.

- `emitTexturedEffectCue` (75): matched. Kept `INCLUDE_RODATA` for D_800A5B9C ("a", also used by
  spawnTexturedExplosionBurst, still asm). The D_800A5C14 include is replaced by the 12.5f literal and a trailing
  `const u32 D_mission_overlay_800A5C18[] = {0, 0x27BDFFC8}`.
- Matching artifacts: the 0x2C-byte local with 0x20 bytes of unused pad (stack size), and the `name` temporary.
- Local types: EffectCueSrc (stride 0x2A0), EffectCueMeta (stride 0x144), EffectCueVec.

## Legitimacy fixes

`D_main_bss_80137DBC` is gone from the C: every use is now `gPlayers[i].inner` with the real `struct inner_player_struct` (the local views of it are deleted), and the store that indexed before the array is `gPlayers[i].unk002`. The only differences left are relocation names (same address).

`reloc_addrs.txt` lines needed (check_func shows a name-only DIFF until they are added):

```
rom:0xB9518 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4
rom:0xB951C reloc:MIPS_LO16 symbol:gPlayers addend:+0x4
```

## Depth pass

Final state: `OBJECT MATCH`, 5 of 6 functions in C (fake_func padding aside).

- `playerYwingInit` (148): matched. Same shape as playerVwingInit/playerNabooStarfighterInit. The 0.1125
  literal is 0x3DE66667, so it is written `0.1125000045f` (also in tickCraftAbilityCooldown). Register choice for
  the twice-used constants (2.0 -> $f10, 10 -> $f8, 0.25 -> $f12) came out right only when the two 0.25f stores
  are separate statements (`unk160[1]` right after `unk0CC[34]`, `unk170[1]` last); the chained
  `unk170[1] = unk160[1] = 0.25f` gives 0.25 the shortest live range and the wrong register. The same idea may
  fix playerVwingInit in player_vwing (score 12, `unk170[1] = unk160[1] = 0.2f`).
- `tickCraftAbilityCooldown` (165): matched. Same as resetEngineTrailQuads (A-wing) with the brakes test
  `brakes1 && !thrust`. The last call's `1.0f` argument has to go through a named local (`f32 one = 1.0f;`) so the
  literal load is scheduled before the playerIdx load (score 2 without it; a static inline wrapper made it worse).
- `orientEffectToVelocity` (242): matched first try. Args are (player inner, YwingState, dt). Local
  `poseYwingNode` inline is poseAwingNode with an extra composeRotationMatrixSlot1 call.
- `playerYwingUpdate` (287): matched (Naboo/V-wing template plus `configurePlayerSecondaryWeaponHud(1, 1, 0xFF, 0)`).
- `spawnTexturedExplosionBurst` (423): draft, score 1, instructions identical. It inlines emitTexturedEffectCue
  three times. Frame layout needed two tricks: the lookupHmtTextureByName scratch struct belongs to the caller
  (`emitTexturedEffectCueBody` static inline takes a pointer to it; an inline with its own local puts `out` before
  it or reuses its slot), and `out` is a `union { u32; u16[2]; }` so its slot is 4 bytes (a `u16[2]` is BLKmode and
  rounded to 8, which pushed the ctx spill from sp+0x6C to 0x70). The out-of-line emitTexturedEffectCue stays a
  separate copy at its original place (a non-static `inline` is deferred to the end of the file, after the
  fake_func padding and the rodata pad, which breaks function order and the 12.5f literal position).
  What still differs: the target's dead `lui v0,0x8014` at rom 0xB8B98 has no relocation in the split .s; ours is
  `%hi(D_main_bss_80138D18)`. Needs:
  ```
  rom:0xB8B98 reloc:MIPS_HI16 symbol:D_main_bss_80138D18
  ```
  then re-split, rebuild, snapshot, and switch the draft on (verified: with the draft enabled, that lui is the only
  difference and there are no rodata PROBLEM lines).

Local types: `YwingState` (0x18: playerIdx, lockTarget u16, targetAngle, angle, meshdef0 *node, u8 *obj),
`EffectCueScratch`, `YwingVec`. `gPlayers[i].inner.unk28A` is the u16 at inner+0x28E (the header's field name and
offset comment disagree; the offset is right).

## Drain pass 2 (2026-11-29)

`rom:0xB8B98 reloc:MIPS_HI16 symbol:D_main_bss_80138D18` added; `spawnTexturedExplosionBurst` switched on and
matches. File: 6 matched in C, 1 still asm, `OBJECT MATCH`.

## Vec3f cleanup, 2026-12-06

Replaced the `YwingVec` locals sp78/sp88/sp98 with `Vec3f`. OBJECT MATCH.
