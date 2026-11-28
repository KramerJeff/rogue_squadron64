# src/main/7CEA0.c report

Compiler: Makefile default (gcc 2.8.1 SN, -O2). No overrides needed. Final: OBJECT MATCH.

## Matched (14 functions in C now, 12 new)
initNpcTexturedEffectFromTemplate (160, jump table emitted by compiler OK), npcTexturedEffectUpdate (115),
npcTexturedEffectUpdateVariant (115), npcTexturedEffectUpdateConditional (79), npcTexturedEffectUpdateConditionalAlt (79),
aimOrientNpcTowardTarget (272), spawnNamedTexturedEmitterNpc (241), emitPresetSparkBurst (128),
updateWalkerLegStrideAndDust (128), npcWalkerUpdate (134), submitOrientedEffectMesh (110),
twoPointPositionedNpcHandler (202).

## Drafts (#if 0 // NON_MATCHING)
- npcSpawnInitTimedEffect score 3: only the copy direction of ctx->unk34 differs (target `lw a2; move s1,a2`,
  mine `lw s1; move a2,s1`). Needed a `do { ... } while (0)` around the whole body to get the float-constant
  order/scheduling right (loop opt hoists the 1.0/0.0174 constants). Index-first `(D_main_bss_80137CE4 + (f32 *)data)[N]`.
- npcTexturedEffectUpdateWithSlotChain score 1: first early `return` gets `move v0,s3` (cse of done=0) where target has
  `move v0,zero`. Everything else matches. Tried goto/nesting/moving done=0.
- spawnDatDrivenAudioVisualEmitters score 26: loop optimizer in target hoists `&av` (sp+0x28) and the
  `%hi(attachedAudioVisualEmitterNpcHandler)` into s2/s3 (frame 0xE8); mine doesn't hoist (frame 0xE0). Tag dispatch
  is an if-chain (not switch). Tried for/do-while/pointer var.
- npcQuatOrientedMultiPhaseUpdate score 26: both jump tables come out right (needs explicit `case 0:`); remaining is
  regalloc: quat ptr p and &tmp swap s0/s1; target reuses s0 for &unk80 then q.

## Not attempted
npcVortexUpdate (415), spawnWorldDevastatorVacuumDebris (493), npcShieldGeneratorUpdate (501) - out of time;
npcWordDevastatorUpdate (1129), attachedAudioVisualEmitterNpcHandler (1218) - over 600.

## File-level changes
- `struct D_main_800A0D9C_type` rewritten with named members (Vec3f unk0C, Vec3f unk18, f32 unk24..unk38) instead of
  `f32 block_o_floats[12]` (same data). Needed: `D[idx].unk18` gives `%lo(D+0x18)` folded addressing that the
  array-of-floats form does not.
- `Vec3s_7CEA0` (struct {f32 x,y,z}) typedef at top for 12-byte struct copies.
- Local structs per function (`*_7CEA0` suffix) and local prototypes; `setNpcHealth` local prototype changed to
  `s32 setNpcHealth(struct UnkSpawnNpcObject *, u8 *, void *)` (returns value, third arg is the template pointer).
- `extern char D_main_8003D69C[]` ("a_b") used from C; its INCLUDE_RODATA stays (still referenced by asm/draft
  npcTexturedEffectUpdateWithSlotChain).

## Reusable tricks found
- Two identical calls passing the same float constant in a GPR arg (play3DSoundEvent 25.0f twice): CSE keeps the
  constant in a callee-saved FPR and emits mfc1. Wrapping the call in a `static inline` helper restores `lui a3`
  per call (npcWalkerUpdate).
- `do { } while (0)` around a statement range moves float-constant loads (loop invariant hoisting) and changes
  scheduling/rodata order (npcSpawnInitTimedEffect).
- `x = vec3Dot(..)/ (vec3Length(..) * vec3Length(..))` as a single expression gave the target's delay-slot/reg
  pattern where split statements did not (aimOrientNpcTowardTarget).
- Store order `a = b = c = 0` assigns rightmost first; use it to match store order.
- Constant float literal order in .rodata follows final instruction order: when it is off, the fix is scheduling
  (statement order / temporaries), e.g. assigning a template field through a temp after a call.
- Sparse switch with <5 cases compiles to compare tree; target with a table needs an explicit empty `case 0:`.
