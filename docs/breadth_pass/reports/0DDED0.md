# src/mission_overlay/0DDED0.c

Final: `check_func.py` prints OBJECT MATCH. 7 newly matched functions, 1 draft, 1 not attempted (1297 insns).

## Matched
- npcInitFullModel (147): needed a separate loop counter `j` for the init loop. If you reuse `i` (which also holds D_main_bss_80137CE4), a1 and v1 get swapped.
- npcTickEffectChannelC / D, playAttachmentMaterialFadeSound (81 each): same template as playAttachmentMaterialSoundVariantA in 0E0790.c. The key detail is that the `u8 hit` from tickProgressChannel is passed as arg 5 of triggerCueWithSlotEffect.
- npcTickEffectChannelE (106): the literal "a_b" comes from the compiler (it was in the function's own .s), and `D_mission_overlay_8010A9F4` is a separate extern (a single NpcCueDef).
- transformCraftDualAnchorsAndApplyMotion (96): a cut-down copy of transformCraftAnchorsAndApplySubFx in 0E0790.c (save the matrix struct, rotate, LOS check, switch(i), restore).
- func_mission_overlay_800DE4EC (200): the same node-transform body as composeInterpolatedNodeMatricesAlt in cinematic_overlay/1381D0.c (HmtNodeTransform flags 1/2/4/9/8), written twice: for unk3C/unk4C with composeRotationMatrixSlot1, and for unk44/unk54 with a bob offset and composeRotationMatrixSlot0.

## Draft
- tickEnemyCraftWithDestruction (583), score 65. It is the two-axis (yaw/pitch) sibling of the tickCraftSplineOrientation draft in 0E0790.c.
  - Constants: 57.29578 and 0.1 appear once each in rodata, even though they are used many times. They must be local variables set before the loop. SN gcc does not dedupe float literals within a function: npcInitFullModel's three `15.0f` give three rodata entries.
  - Stack: both branches start their scratch locals at sp+0xD8. Plain block-scoped locals do not share stack slots in gcc 2.8.1 (I tested this). I modelled the sharing with a union of two padded structs, which gives the exact layout and code shape.
  - Remaining differences:
    - loop.c hoists the 0.0f (f24) into the prologue, where the target does `mtc1 zero,fs2` inside each branch.
    - It also hoists the merged `sp+0x108` address (`u.a.refFlat` / `u.b.axis2` are the same address in the union).
  - Static inline helpers for the two branches do share the frame, but only once the first helper's frame is at least as big as the second's. I got there with padding (draft saved as work/0DDED0/inline_spare.c), but address hoisting then differs much more (score 186).
  - A local `zero` variable assigned in each branch stops the hoisting, but it then CSEs into the `.y = 0` stores (score 74).
- npcGroundTransportUpdate (1297, jump table): not attempted, over 600 instructions.

## Local types added (top of file)
NpcTmpl, NpcNodeXform (same as HmtNodeTransform), NpcActor (0x24 pos, 0x30 model, 0x34 tmpl, 0x38 obj, 0x3C/0x44 u8* model parts [2], 0x4C/0x54 node [2], 0x60 f32, 0x64/0x6C f32 angles [2], 0xCF u8 kind, 0xD1, 0xD2, 0xD4, 0xD8, 0xDC f32[2], 0xE4 f32[2]), NpcOwner, NpcCueDef {pos[3], val} (stride 0x10, D_mission_overlay_8010A9C4), NpcMat, NpcVec3, NpcBobDef (stride 0x50, D_mission_overlay_8010AA04: unk10 vec[2], unk28/30/38/40/48 f32[2]), NpcObjState (unk44 u16, unk46 u8), NpcObj (unk1A8).
Externs: D_mission_overlay_8010AA00 (f32, which is &D_8010A9F4.val), D_mission_overlay_8010A964 (vec3), D_mission_overlay_800A7E28 ("a", INCLUDE_RODATA kept because it is a separate symbol).

## Notes
- No header changes needed. mat34CrossRowsAndCopyPos's 3rd arg is an f32 passed in a2.
- Reusable trick: sharing of inline-function frames (assign_stack_temp) only happens when the earlier helper's freed slot is large enough for the later one (best fit, no growth).

## Legitimacy fixes

Declarations of the shared functions called here now agree with their definitions (owning header where it can be included, else one matching local prototype); pointer arguments that no longer convert implicitly have explicit casts. Object match.

Wrong or implicit shared declarations replaced by the owning header or a matching prototype (pointer arguments cast). Object match.
