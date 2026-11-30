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

## Depth pass

Compiler unchanged (gcc 2.8.1 -O2). Final: OBJECT MATCH, 16 functions in C.

### File-level changes
- `struct HmtTex_7CEA0`: the two padding blocks are now `f32 unk0C[3]` / `f32 unk24[3]` (same layout;
  spawnNamedTexturedEmitterNpc still matches).
- `struct NpcCtx19_7CEA0` (local `getNpcContextByIndex` return type) gained `void *unk0C` at 0xC.
- Forward declarations of `npcVortexUpdate` / `npcShieldGeneratorUpdate` are now full prototypes
  `s32 f(struct VortexSelf_7CEA0 *, u16, void *)` (a u16 parameter conflicts with a K&R `()` declaration);
  `npcSpawnInitMarkActive` forward declaration is `void` to agree with its definition.
- New local types for the NPC handlers: `Vortex{Node,MeshDef,Mesh,State,Self,Event,Kill,FieldCtx}_7CEA0`,
  `ShieldState_7CEA0`, `ShieldDamageMsg_7CEA0`, `VacuumSeg_7CEA0`, `VacuumCtx_7CEA0`, local prototypes for their
  callees (dealDamageToNpc declared returning s32: its result is tested), `extern u16 D_main_bss_80139560[]`
  (gActiveSlots, indexed [14] and [6]).

### npcVortexUpdate (394) - MATCHED
NPC message handler (1 init, 2 free, 3 update, 4 draw, 5 kill, 9 event), every case `break`, one `return 1` at the
end plus the self-destroy `return 1` in case 3. Scheduling fixes: `s->unk99 = 0` after the unk44 product, unk52
stored right after unk9C, event stores in the order unk18, unk00, unk02, and `if ((node.next = **head) != NULL)`.

### npcShieldGeneratorUpdate (475) - new draft, score 13
- Destruction test is `switch (s->unk7C) { case 0: break; case 1: ... return 1; }` (target beqz + bne).
- Cases 1, 2, the explosion and the destroyObjectOwnedNpcSlot path `return 1` (target puts `li v0,1` in the jump
  delay slot); separate pointers for getNpcContextField8 in case 1 (q) and case 3 (p) fix a case-1 s0/s1 swap.
- Debris rand terms in the 738F0/0CFB20 shape: `t = ...; do { a = fabsf(t) + 12.0f; t = ...; b = ...; t = ...;
  do { c = fabsf(t) + 0.2f; spawnDebris1Npc(...); i++; } while (0); } while (0);` puts the pre-abs temps in $f0, and
  `i++` inside the inner block (for header without increment) gives i=s0, pos=s3, vel=s1 like the target.
- Left: gcc's reorg forward-fills the first rand() delay slot with `addiu s0,s0,1` (seen in cc1's .s with --keep;
  -fno-schedule-insns changes nothing). The target leaves that slot a nop. One nop short, so later branches and
  the jump table in .rodata are off by 4. Tried while/for/do forms and five i++ positions. Permuter 900 s from
  base 160: nothing.
- Likely fix, not applied: reorg's forward scan stops at an asm insn, so the newly allowed `fabsfAsm` helper
  (volatile `abs.s`) in place of `fabsf` would keep `i++` out of that slot. My attempt to add it was refused by
  this session's permission classifier, so it is untested.

### spawnWorldDevastatorVacuumDebris (493 in queue, 451 compiled) - new draft, score 137
Complete: timer at +0x2B8, `"vacu"` + `(s16)rand() % 7 + '0'` (3 and 6 map to 0), four 0x24-byte segments at
+0x228, two BurstTemplate_7CEA0 bursts with `(u32)` float conversions (unk74 converts tmpl.unk40 read back),
attachChildNpcByIndex twice per burst. Left: sched1 sinks the second rand() chain (andi..abs) below the template
constant loads in both bursts, where the target keeps it right after the call; this also swaps 64.0/42.67 between
f22/f20 and reorders literals. Tried: `t` temp (144), splitting `*0.3f` (same), handler store moved last (158),
do-while(0) around the template stores (139-157). The same fabsfAsm helper may pin the chain (volatile asm)
and is the next thing to try.

### spawnDatDrivenAudioVisualEmitters - improved, score 26 -> 15
- `pav = &av;` at the loop top, passed to spawnNpcOfType: loop.c then hoists sp+0x28 into s2 (26 -> 21).
- `rate = ...; do { av.unk34 = ...; } while (0);` keeps the rate store first and lets its lwc1 rise above the
  prologue (21 -> 15). `f32 rate[1]` and `volatile` did not.
- Left: target also hoists only `lui %hi(attachedAudioVisualEmitterNpcHandler)` into s3. A function-pointer local
  hoists the whole address; an inline spawn wrapper, a do-while around the spawn and a smaller loop do not hoist it.

### npcSpawnInitTimedEffect - unchanged, score 3
Target needs the ctx->unk34 load to die at the a2 argument with a separate long-lived copy made before the call;
cse always keeps the load canonical. Tried copy before the call, declaration swaps, loads moved before the
do-while (11), a second do-while after the call (3). Permuter 900 s, base 20: nothing.

### npcQuatOrientedMultiPhaseUpdate - unchanged, score 26
The &tmp address temp is local to each join block, so local-alloc gives it s0 before global alloc places p; the
target has it in s1. Tried p = q inside/after the slerp call (wrong semantics / 35), separate p per case (26 or
worse), long-lived `t = &tmp` (45), a `qp = q` pointer at top or per case, an inline rotate+copy helper (its
&tmp argument is substituted as a constant). Permuter 900 s: 530 -> 300 only via an uninitialised variable, not
usable.

### For the orchestrator
- fabsfAsm: worth trying in shield and vacuum (see above); I could not add it here.
- The rand-spread idiom is also open in 0CFB20 and 0E5080; the `t` + nested do-while shape fixed its registers here.

### fabsfAsm follow-up (orchestrator, 2026-11-28)
After the repo owner approved the `fabsfAsm` helper, it was applied in this file:
- **npcShieldGeneratorUpdate** MATCHES with `fabsfAsm` for its three fabsf calls (the do/while(0) shape from the
  depth pass kept as is). The volatile asm stops reorg from moving `i++` into the first rand() delay slot.
- **spawnWorldDevastatorVacuumDebris** draft now uses `fabsfAsm`: score 137 -> 107. Nothing differs before +0x2DC;
  the second burst still loads D_main_bss_80130C04/C08 and the handler address in a different order, and its 0.3f
  literal lands after the u32-to-f32 0x4F000000 in .rodata.

## Port from build-check

Compiler unchanged (gcc 2.8.1 -O2). Final: OBJECT MATCH, 18 functions in C.

- attachedAudioVisualEmitterNpcHandler (1188): MATCH. The only code change needed after translation was
  `(s16)((s16)rand() % 3)` (rand is declared u16 in this file). Their FABSF_VAL became `fabsfAsm`; no sqrt is used,
  so the volatile on the helpers caused no difference.
- Their `f32 sp[76]` scratch array was replaced by named locals (parentMat, invMat, rel, localMat, frameMat,
  worldMat) and a union `tmp` (random position / saved frame / dispatch message) at the same stack slots.
- Two message-pointer copies must stay (`spawn` in case 1, `hit` in case 5): using arg2 directly changes register
  allocation (score 47 / 2).
- The three joint updates in case 4 use two macros (AV_JOINT_HEAD_7CEA0 / AV_JOINT_TAIL_7CEA0). The spin-up block
  is written out in both state cases, as in their version.
- Local types added: AvFrame_7CEA0, AvObj_7CEA0, AvMsg_7CEA0, inline avRotateSaved, local prototypes. The forward
  declaration is now `s32 attachedAudioVisualEmitterNpcHandler(u8 *, u16, u8 *);`.
- Drafts in this file were not changed; tier B functions were not attempted.

## Legitimacy fixes

Declarations of the shared functions called here now agree with their definitions (owning header where it can be included, else one matching local prototype); pointer arguments that no longer convert implicitly have explicit casts. Object match.

`play3DSoundEvent` is declared as defined in `main/98960.c` (header, or a matching local prototype where `main/98960.h` clashes with this file's `factor5RemoveListNode`); arguments are cast. `zmemcpy` has a matching prototype. Object match.

## Audit fixes, 2026-11-29

U2 (`spawnNamedTexturedEmitterNpc` sets `v.src` only when `D_main_bss_80130B39 != 0`, `npcVortexUpdate` message 1
always copies it to `s->unk9C`): not a bug in effect. `unk9C` is read only in message 3, under the same
`D_main_bss_80130B39 != 0` test. That flag is the cinematic-mode flag: `cinematicLoopBody` sets it at 0x800A5EA0
and clears it at 0x800A6568 after `freeCutsceneResources`; `runIdleFramesAndLoadSaveData` also clears it. It does
not change while a vortex exists. No code change; a comment above the function records this. Object match.

## Depth pass 2 (2026-11-29)

Compiler unchanged (gcc 2.8.1 -O2). Final: OBJECT MATCH, 20 functions in C.

### spawnDatDrivenAudioVisualEmitters - MATCHED (score 15 -> 0)
Each tag branch has its own `slot = spawnNpcOfType(attachedAudioVisualEmitterNpcHandler, &av, 2, ...)` call (five
copies), followed by one shared `if (slot != 0xFFFF)` block. Cross-jumping merges the five calls afterwards (that is
why the "tpt" branch stores separately and jumps past the shared stores). The five copies of the handler address in
the loop are what make loop.c hoist its `%hi` into s3, and `&av` into s2, so the `pav` pointer trick is no longer
needed. Putting the `slot != 0xFFFF` test inside each branch too hoists `0xFFFF` as well (one register too many).
The `do { } while (0)` around the `av.unk34` store is still required (without it: score 6).

### npcQuatOrientedMultiPhaseUpdate - MATCHED (score 26 -> 0)
The same idea: every branch writes its quaternion rotate / struct copy tail out in full (`rotateVec3ByQuat(q, ...)`
in the slerp branch, `rotateVec3ByQuat(arg0->unk70, ...)` in the other branch and in case 1, and in case 3/4 the
final copy plus `orthonormalizeFrame(arg0)` inside both branches). Cross-jumping merges the tails later. With one
shared tail through a `p` pointer, p is a global pseudo and the join block's local `&tmp` takes s0 first, which was
the s0/s1 swap. Duplicated tails make both pointers block-local, so local-alloc gives the quat pointer s0 and `&tmp`
s1. Putting orthonormalizeFrame in both case-3/4 branches also fixed the `move a0,s2` / `sw t0,24(a0)` copy before
the call (reload_cse sees a0 = arg0). `p` is gone. Tried first, without effect: an inline rotate helper (with its own
tmp the frame grows by 16; with a `&tmp` argument the address becomes a constant), a `t = &tmp` pointer per case
(score 89), `p = arg0->unk80` reused for the quat-from-axis call (27).

### spawnWorldDevastatorVacuumDebris - improved, score 107 -> 4
Store-order fixes, all in the template block (between the volatile abs.s and the spawn call):
- `b = (fabsfAsm(...) + 0.5f) * 0.3f;` as one expression (107 -> ~83). With `b *= 0.3f`, b is one pseudo set
  twice, which put 64.0 and 0.5 in f24/f22 swapped and the 0.3 multiply late.
- Burst 1 stores `tmpl.unk60 = twoPointPositionedNpcHandler` last, after unk7C (-> 77). The target loads the handler
  address in the spawn call's delay slot.
- Burst 1: `tmpl.unk6C = 1;` before `tmpl.unk68 = D_main_bss_80130C04;` (-> 33 together with the next point).
- Burst 2: `tmpl.unk64 = ...` between unk58 and unk5C (this came from permuter run 2; the same move in burst 1 is
  worse) -> 4.
- Left (score 4, burst 2 only): the target loads the constant 1 for unk6C into v1 above the abs.s and stores it
  before the unk68 store. Mine loads it into v0 after the unk68 store. Sweeping burst 2's `tmpl.unk6C = 1` across
  every position from the rand to the call gives 4 at best (6 before unk10, 20 before unk68). A third 900 s permuter
  run from the score-4 version found nothing better than its base.
- Notes: rodata literal order follows final instruction order (SN emits li.s and the assembler builds the pool), so
  a literal mismatch is a symptom of scheduling. The volatile abs.s blocks memory ops but not register-only insns.
  Permuter candidates that reuse the C08/C04 value across the calls, or copy unk6C between the bursts, are not
  legitimate and were not used.

### npcSpawnInitTimedEffect - unchanged, score 3
Same a2/s1 copy-direction difference. Reasoning, from the cse/lreg dumps: the target needs a short-lived pseudo for
ctx->unk34 that dies at the a2 argument (local-alloc ties it to a2) plus a separate long-lived copy. Any copy written in
C goes into cse's equivalence class and is merged, because the whole function is one cse block. Tried as well: a
comma-expression copy inside the argument, and an artificial block split (`if (one)`) after the call. Neither changes
the register choice.

### For the orchestrator
- Reusable trick (both matches here): when the target has a cross-jumped tail, or a loop invariant hoisted only
  partly, write the shared code out in every branch. Cross-jumping merges it back, and the duplicates change
  loop.c's movable savings and which pseudos are block-local for local-alloc.

## Depth pass (2026-11-30)

Assigned: npcSpawnInitTimedEffect, spawnWorldDevastatorVacuumDebris. Neither matched; both drafts unchanged
(comments extended). File ends `OBJECT MATCH`. Nothing needed outside the file.

### npcSpawnInitTimedEffect - unchanged, score 3
Cause, from the cse/cse2/lreg dumps: the target needs the loaded ctx->unk34 pseudo (dies at the a2 argument,
so local-alloc ties it to a2) and a separate long-lived copy made before the call (`move s1,a2` in the jal delay
slot). cse's `make_regs_eqv` keeps the older register canonical unless the copy lives beyond the current cse
block. In cse1 a `do { } while (0)` end is a block boundary (`cse_end_of_basic_block` stops at
NOTE_INSN_LOOP_END before loop.c), so `do { obj = ...; p = ctx->unk34; ctx->unk1B2 = 0; data = p; } while (0);`
followed by the call and the uses of `data` keeps `data` canonical in cse1. cse2 (rerun after loop) ignores loop
notes, sees one block and merges the copy again. With `--cflags=-fno-rerun-cse-after-loop` the result is
`lw a2` + `move s2,a2` (close to the target: s1/s2 swapped and the copy before the arg setup), which confirms
the mechanism. An unused C label does not help (jump1 deletes it before cse). Not found: a legitimate source
form that gives cse2 a block boundary there without emitting code.

### spawnWorldDevastatorVacuumDebris - unchanged, score 4
The burst-2 constant 1 for unk6C is in v1 in the target and placed right after the rand() call; mine is a
birthing `li v0,1` sunk by sched1 to just above the sb, so local-alloc gives it v0. For v1 its live range must
overlap the C04 value (v0), i.e. in sched1 it must not be sunk: a pseudo set more than once. Tried: unk68 at
every position (4 at best), an empty `do { } while (0);` barrier before every statement of burst 2 (8 at best),
a `void *c04` local set in both bursts (non-birthing; moves the C04 load to the top: 54). A local for the
constant 1 cannot be shared with burst 1 (there the 1 is the seg-store constant in s0, and s0 is `slot` in
burst 2). No permuter run (three already, structure not changed).
