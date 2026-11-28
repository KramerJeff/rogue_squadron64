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
