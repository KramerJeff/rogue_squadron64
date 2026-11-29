# src/mission_overlay/0AEFF0.c report

Final state: `20 matched in C, 9 still asm, 0 not matching` / `OBJECT MATCH` (default gcc 2.8.1 -O2, no override).

## Matched this pass (9)
playSpeechClipOncePerLevel (59), playCutsceneObjectImpactSound (61), findNearestSceneObjectToPoint (86),
initPlayerCraftTrailBuffers (117), spawnNpcDestructionDebris (142), initPlayerCraftMovementMode (148),
playRandomCutsceneVoiceLine (230), tryPlaySpatialSoundWithGates (271, jump table now emitted from C),
computeOrientedTransformFromQuat (239).

## Drafts (#if 0, under the INCLUDE_ASM)
- integrateCraftVelocityAndCollide, score 1. **Really a match at ROM level.** The only diff is one instruction:
  the target `.s` has `lw $v0, 0xB50($v0)` as a literal after `lui %hi(D_main_bss_80130B50)` (spimdisasm did not pair
  the %lo because the lui is in a bc1fl delay slot), while C emits a `%lo` reloc. The final bytes are identical. To fix:
  edit that line in `asm/nonmatchings/mission_overlay/0AEFF0/integrateCraftVelocityAndCollide.s` to
  `%lo(D_main_bss_80130B50)($v0)`, or let check_func accept the difference, then enable the draft.
- loadPlayerStartPosition, score 3. Target loads `item->margin` (0x8C) twice; C CSEs the second load into mov.s.
  Reading the second one through `((f32 *)&item->rangeMin)[2]` got it from 23 down to 3.
- computeCraftSelectTurnFromInput, score 4. Scheduling only: target leaves `abs.s` before the `dist > 0` branch, C
  puts it in the bc1f delay slot.
- updateSplineCraftTransform, score 10. Target stores unk014 and then reloads it for the `> 0.5f` clamp (bc1tl);
  C keeps the value in a register. Routing the store through a pointer temp does force the reload, but then the
  store goes through the pointer register.
- spawnSceneDebrisAndEffectCluster, score 39. **When enabling, delete the `INCLUDE_RODATA(..., D_mission_overlay_800A55C0)`
  line right above it**: the local `u8 color[4] = {0x9C,0x52,0x10,0xFF}` initializer becomes that data. Remaining diffs:
  the loop `i++` is hoisted into the first rand() delay slot, the fabsf temps get different FPRs, and the
  currentHealth=0 store is scheduled differently.
- tickCinematicObjectStateMachine, score 172. Logic is complete; it uses a static inline copy of
  playSpeechClipOncePerLevel. The target crossjumps duplicated inlined tails (case 0 into case 1, case 5 into case 2)
  and so has 2 fewer 5.0f literals in .rodata; my C does not merge them. The hp/shield FPRs are also swapped.
  A macro or statement-expression version was worse (190).

## Not attempted
tickCutsceneObject (810 insns) and updatePlayerCraftPhysics (1733): both are over the 600-instruction limit.

## Helpers / locals added in the file
- Structs: UnkPlayerFlags184 (gPlayers viewed as u16 flags at 0x184), SceneObjectEntry/SceneObjectList
  (D_main_bss_801375D8 as a pointer to {count, items}), RumbleTrailEntry (12-byte D_8010BBD0 entries), UnkVec3f,
  UnkPlayerMtx (D_main_bss_8013800C, stride 0x2A0), LevelStartItem, UnkPlayerVec2A0 (D_main_bss_8013803C),
  UnkSceneSlot144/UnkSceneSlotTarget (D_main_bss_80138D18), UnkSlot3E0 (D_main_bss_80138A28),
  UnkSpatialSoundArg, UnkSlotEvent.
- Macros for inner_player_struct fields that the header only has as u32 arrays: INNER_VEL (0x198),
  INNER_FLAGS180 (u16 at 0x180), INNER_TIMER184 (f32 at 0x184), INNER_F18C (f32 at 0x18C).
- Static inline helpers that the original clearly inlined: scheduleSceneFormatMessageTimedInline (inlined
  with constant args in 5 functions), destroySceneNpcsAndUnlinkInline, updateCraftScaledMatrix (shared tail of
  computeOriented/updateSpline), playSpeechClipOncePerLevelInline.
- Added `#include "hmp.h"` and `#include "main/1D000.h"`, plus local prototypes. The local
  tickCinematicObjectStateMachine prototype returns s32.

## Header notes
- include/dat.h `struct D_main_bss_801375D8_type` does not match how this file uses D_main_bss_801375D8: here it is a
  pointer to {u32 count; entry **items}. I declared it locally.
- inner_player_struct offsets 0x180..0x1BC are typed u32 unk178[] in player.h, but they hold u16 flags at 0x180 and
  floats at 0x184, 0x18C and 0x198..0x1A0.

## Tricks that worked
- Getting a constant float (0.0125f) into a GPR as lui/ori: write two literal calls inside an inline helper
  (`if (x) f(m, A, A, A); else f(m, B, B, B);`). A float variable or a ternary always went through an FPR. The same
  inline also fixed the `move a2,zero` for a 0.0f argument elsewhere in the function.
- In a search loop, `i = 0xE; break;` after the hit stops strength reduction, so the address is recomputed with sll
  every iteration as in the target (playSpeechClipOncePerLevel).
- Reading the same field through a different pointer expression (`((f32 *)&s->a)[2]`) defeats CSE and brings back a
  load the target repeats.
- `u16 f2 = flags; global |= x; flags = (f2 & m) | y;` gives the target's interleaved load/store order.

## Depth pass

Assigned: loadPlayerStartPosition, computeCraftSelectTurnFromInput, updateSplineCraftTransform,
spawnSceneDebrisAndEffectCluster, tickCinematicObjectStateMachine. File ends at `OBJECT MATCH`.

### Matched
- **loadPlayerStartPosition** (230). The first `item->margin` read is `*(volatile f32 *)&item->margin`, the second
  a plain `item->margin` into the `margin` local. A volatile load is never recorded by CSE, so the second load
  survives, and the scheduler still hoists both loads above the stores. (Reading the second through
  `((f32 *)&item->rangeMin)[2]`, or the first through that cast, changed nothing: CSE does not look at MEM_IN_STRUCT.)
- **updateSplineCraftTransform** (359). The ternary `unk014 += arg1 * (unk014 < 0 ? 0.5f : 0.25f)` is really
  `if (unk014 < 0) unk014 += arg1 * 0.5f; else unk014 += arg1 * 0.25f;`. The store then sits in each arm, CSE is
  flushed at the join label, and the clamp reloads unk014. jump2 crossjumps the two identical
  `mul.s/add.s/swc1` tails back into one, which is why the target looks like a ternary. A volatile read does NOT
  work here: CSE forwards the stored value into a following volatile load of the same address.

### Still drafts
- **tickCinematicObjectStateMachine**, score 172 -> 2. Two source changes made jump2 crossjump the duplicated
  inlined tails exactly as in the target (text and .rodata sizes now right):
  - case 0/8 ends `goto clear;` and case 1 ends `clear: D_mission_overlay_801096B8 = 0; return 0;`;
  - cases 2 and 5 do `if (inline(...)) goto end;` with `end: return 0;` after the `playRandomCutsceneVoiceLine`
    call. A bare `goto` (no `v0 = 0` insn before the jump) is what lets case 2's tail match case 5's.
  - `newHp = hp - (shielded ? 0.0f : arg1)` as a second variable fixed the hp FPR swap.
  Left: the incoming `mtc1 a1,$f6` is scheduled after `move s1,a0` instead of before `addiu sp`. Tried
  declaration order, statement order, an if/else for the ternary (worse, 35); one 900 s permuter run found nothing
  better than base.
- **computeCraftSelectTurnFromInput**, score 4, unchanged in C. See the fabsf finding below: with an asm abs.s it
  matches. Plain-C tries: splitting the fabsf into its own statement (11), `0.0f < dist`, do-while(0) around the
  tilt (15), manual `if (t < 0) t = -t` (13), static inline wrappers (4, 31). One 900 s permuter run: nothing
  better than base.
- **spawnSceneDebrisAndEffectCluster**, score 39 -> 36 (INCLUDE_RODATA D_800A55C0 must still be deleted when
  enabling). Writing the health store as `*(f32 *)((u8 *)arg0 + 0xC0) = 0.0f` (a non-struct MEM, so it now
  conflicts with the D_main_bss_80130B50 load in the inline and stays above it) fixed that diff. Everything left
  is fabsf scheduling: loop `i++` going into the rand() delay slot and abs.s sinking below the next literal
  load. Loop shape (do-while, i++ moved), args inlined into the call, split statements: no change.

### Finding for the orchestrator: fabsf was probably an inline-asm abs.s
The remaining diffs in computeCraftSelectTurnFromInput and spawnSceneDebrisAndEffectCluster are all explained if
the original's fabsf was a volatile inline-asm `abs.s`, exactly like the sqrtfAsm case. A volatile asm is a
scheduling barrier and reorg's stop_search_p refuses to move across it. As an experiment only (reverted, not in
the file):
`static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }`
- computeCraftSelectTurnFromInput: MATCH (non-volatile asm: score 6).
- spawnSceneDebrisAndEffectCluster: 36 -> 17. Loop scheduling now right; what is left is FPR allocation around the
  asm (an extra $f26 save).
Several other drafts carry the same "abs.s scheduled late / i++ into rand delay slot" note: 0CFB20 (score 38),
0E5080 (45), 0E0790 (4), 0F09E0 (2), main/738F0 (5), menu_overlay/110410 (67). If the orchestrator approves a
second allowed helper (`fabsfAsm`, same shape as sqrtfAsm), those are worth retrying with it.

Approved by the repo owner on 2026-11-28. `fabsfAsm` is now defined in this file: computeCraftSelectTurnFromInput
MATCHES with it, and the spawnSceneDebrisAndEffectCluster draft uses it (score 17, confirmed with check_func.py).

## Port from build-check

Source: MikeSemicolonD/rogue_squadron64, branch build-check, commit b470215.

- spawnSceneDebrisAndEffectCluster (411): MATCH. It was our score 17 draft, not their body. The one change, suggested
  by their version: in the first debris loop, pass `fabsfAsm(...)` straight into spawnNpcType0xAFromTemplate instead
  of storing it in `a` first (that removed the extra $f26 save). Draft removed, and the INCLUDE_RODATA
  D_mission_overlay_800A55C0 line deleted (the `color[4]` initializer emits it).

## Legitimacy fixes

Declarations of the shared functions called here now agree with their definitions (owning header where it can be included, else one matching local prototype); pointer arguments that no longer convert implicitly have explicit casts. Object match.

`include/player.h` now types 0x178-0x1BF (`unk180` is a union of `u32 word` / `u16 flags`, plus `unk184`, `unk18C`, `unk198[3]`, `unk1BC`); the `INNER_*` cast macros and `u32 unk178[]` casts are gone. `applyNpcPositionDrift` is now defined with the 3 parameters this file passes (the third is unused), declared in `mission_overlay/0C70B0.h`. Object match.

Not changed (C before 9543262): in `tryPlaySpatialSoundWithGates`, `scale` is unset if `unk0B4 > 8`. All craft ids 0-8 are listed, so valid inputs do not reach it. The target's jump-table range check skips the assignment; adding `default:` to the first case scores 1.

## Audit fixes, 2026-11-29

- **B9** `computeCraftSelectTurnFromInput`: `pos = &arg0->posX; pos[2]` indexed past the `posX` field. The target
  keeps `arg0 + 4` in `$s2` and reads it at +0/+4/+8 (writing `arg0->posX/posY/posZ` directly reads `4/8/12($s1)`
  and loses the match, score 30), so the original declared the position as an array. Added a local view
  `struct PlayerPosView { struct object_entry *object; Vec3f pos; }` and take `pos` from it: still matches. The real
  fix is in the shared `include/player.h` (`f32 posX, posY, posZ` -> `Vec3f pos`; SN gcc 2.8.1 has no anonymous
  unions, so all ~128 `posX/Y/Z` uses in 10 files would change); not done here.
- **C5** `resetSpeechOncePerLevelFlag`: `D_mission_overlay_8010B780[var_v1] = var_v1 = 0;` was unsequenced. The
  target writes the element at the found index (`addu v0,v1,a1; sb zero,0(v0)`). Now
  `D_mission_overlay_8010B780[var_v1] = 0; var_v1 = 0xE; break;` (the same shape as `playSpeechClipOncePerLevel`),
  which matches. A plain `= 0; break;` or `return` lets gcc strength-reduce the loop (score 12).
- **U5** `tryPlaySpatialSoundWithGates`: not a bug. `unk0B4` is the craft id: every craft init writes a constant
  (`playerXwingInit` ... `playerNabooStarfighterInit`, `playerAtStInit` = 0), all in 0-8, and the switch covers
  0-8. The target has no default (an out-of-range id would use the stale `$f20`); adding `default:` moves the
  jump-table branch target (score 1). Left as is with a comment.
