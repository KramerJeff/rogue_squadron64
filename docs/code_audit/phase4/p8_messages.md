# P8: NPC message payloads, sender against receiver (2026-12-06)

Item P8 of the second code audit: every NPC message (`slotDispatcherIter` sends, `spawnNpcOfType` spawn messages and
direct `update_func` calls) checked sender against receiver, one kind at a time, with a contract per kind. The status
of each item is in [`../ISSUES.md`](../ISSUES.md) (Confirmed items in section 4, open ones in section 5, settled
contracts in section 8). Read-only audits at branch `claude/code-audit-2`; instruction addresses are from
`build/tyler.elf` (byte-identical to the ROM); line numbers are from the day and may have moved.

Item IDs: **P8-D1-n** (dispatch kinds 1-8), **P8-D2-n** (kinds 9 and above), **P8-S1-n**, **P8-S2-n**, **P8-S3-n**
(spawn messages, parts 1 to 3). Search for the ID; each is defined in its part's Findings table.

| Part | Scope | Items |
|---|---|---|
| [Dispatch, kinds 1-6 and 8](#dispatch-kinds-1-6-and-8) | every `slotDispatcherIter` call with those kinds, plus forwarders | P8-D1-1 to P8-D1-4 |
| [Dispatch, kinds 9 and above](#dispatch-kinds-9-and-above) | every send with a constant kind above 8 | P8-D2-1 to P8-D2-5 |
| [Spawn messages, part 1](#spawn-messages-part-1-dat_npc_setup-and-other-main-files) | `dat_npc_setup.c` and other `main` files | P8-S1-n |
| [Spawn messages, part 2](#spawn-messages-part-2-explosion-cue-effect-and-debris-files) | `explosion_effects.c`, `npc_cues_emitters.c`, `textured_effect_npcs.c`, `debris_npcs.c`, `random_effect_npcs.c`, `npc_spawn_groups.c` | P8-S2-n |
| [Spawn messages, part 3](#spawn-messages-part-3-mission_overlay) | `src/mission_overlay/` | P8-S3-n |

P8-D2-3 and P8-D2-5 were followed up in [`section5.md`](section5.md#p10-stale-npc-slot-ids-with-p8-d2-3-and-p8-d2-5-s5slots).

## Dispatch, kinds 1-6 and 8

Scope: every `slotDispatcherIter` (0x8003E8DC) call with kind 1, 2, 3, 4, 5, 6 or 8, plus forwarding calls.
The ELF has 144 `jal slotDispatcherIter`. Every one loads a constant into a1, and every one is in a C function
(no INCLUDE_ASM function calls it). The only other direct `update_func` call is kind 2 in destroyNpcSlotByIndex.
Kind 7 (P1) and the known section 4 and section 8 items are not repeated here.

Walk model (src/main/npc_slots.c:140-174): the walk follows next_idx from the given slot and stops when a
handler returns 0. An NPC's own slot (`ctx->unk16`, from allocateNpcSlot or findFreeNpcSlotByKey) is a standalone
head with prev/next = 0xFFFF. Handlers join category lists through `popNpcSlotFromTail(gNpcCategoryHeads[k], self)`.
So a send to an own slot (or to a private head such as `s->targetChain` or `s->slot`) reaches exactly one handler.
A send to a category head reaches every handler registered in that category.

Category heads used below: [3]=80139566, [4]=80139568, [10], [11]=80139576, [14]=8013957C (collision list, also
searched by hit queries and by cutscene name lookup), [26]=80139594, [27]=80139596, [28]=80139598, [30]=8013959C,
[31]=8013959E.

---

### Kind 1: init

**Contract.** The sender passes a spawn-time pointer: a template, DAT item or parameter block, typed by the
handler. Sends always go to the fresh own slot right after allocation, from spawnNpcOfType (npc_slots.c:838),
spawnNpcOfTypeInline/VariantA/B/C (617-720), spawnChildNpcWithTransform (461-600), the dispatchCueByCategory
spawns (npc_cues_emitters.c:1058-1087), and setupNpcUpdateFunctions/spawnDatStructureNpcByType
(dat_npc_setup.c:449-583). One sender, one receiver, so the type contract is per spawn site.

| Sender | Arg |
|---|---|
| spawnNpcOfType and its inline variants | caller's template pointer (DAT item, cue record, transform block) |
| spawnChildNpcWithTransform | child template plus transform |
| setupNpcUpdateFunctions | DAT item for the mapped handler |
| datItemActorNpcHandler, created by the DAT setup | DatSpawnItem* (reads x/y/z at 0x10-0x18) |
| craftMountedAnimationNpcHandler | CmSrc* (reads 0x10-0x18, 0x9C-0xA8 and the ref table) |

Receivers are not cross-checked beyond the spot checks above. Each init case reads only its own spawn-time type.
The known kind 1 problems (spawnInheritedNpcVariantA/B/C) are already in section 4. No new finding.

### Kind 2: destroy

**Contract.** Arg is NULL. The only sender is `update_func(ctx, 2, NULL)` in destroyNpcSlotByIndex
(npc_slots.c:318), a direct call on one slot. Kind 2 is never broadcast through slotDispatcherIter.

| Sender | Arg |
|---|---|
| destroyNpcSlotByIndex (npc_slots.c:318) | NULL |

| Receiver (sample) | Reads arg? |
|---|---|
| datItemActorNpcHandler case 2 | no |
| craftMountedAnimationNpcHandler case 2 | no |
| randomBurstNpcHandlerVariant case 2 (npc_spawn_groups.c) | no; calls computeNpcGroupCentroidAndCull(s,10000,v,NULL,NULL) |
| every other case-2 handler in hbodies.txt | no |

No handler dereferences arg on kind 2. No finding.

### Kind 3: per-frame tick

**Contract.** Arg is a pointer to one f32, the frame dt, which is a local in the sender. Receivers read 4 bytes
at +0 and nothing else.

| Sender | Target | Arg |
|---|---|---|
| func_mission_overlay_800FA6A4 (mission_flow.c 246-428) | lists 3,4,1,10,5,0,6,8,7,9,31,27,28,30,11 | &dt (f32 local) |
| cinematicLoopBody (cutscene_player.c 320-330) | lists 6,8,10,3,4,7,27 | &dt (f32 local) |
| setupNpcUpdateFunctions / spawnDatStructureNpcByType (dat_npc_setup.c) | own slot after spawn | &dt = 1/30 |
| spawnDatDrivenAudioVisualEmitters, spawnNamedTexturedEmitterNpc (textured_effect_npcs.c ~540-730) | own slot | &rate (f32) |
| spawnInherited* (npc_slots.c) | own slot | f32 local |

| Receiver (sample) | Read |
|---|---|
| datItemActorNpcHandler | f32 at +0 |
| craftMountedAnimationNpcHandler | f32 at +0 (`arg2->dt`) |
| spawnChildNpcWithTransform case 3 | none (registers in [31]) |
| all case-3 handlers in hbodies.txt | f32 at +0 or none |

No finding.

### Kind 4: render / camera pass

**Contract.** Broadcasts pass a 0x4C camera block {void *ptrs[6] @0x00; f32 frame[12] @0x18; void *meshPair
@0x48} (CamDispatchArgs in mission_flow.c; CinematicDispatchCtx `D_cinematic_overlay_800B0A00` has the same
layout). Two forwarders pass the block on (cutsceneActorNpcHandler → `s->unk104`) or build their own 0x10 block
for one private handler (computeNpcGroupCentroidAndCull).

| Sender | Target | Arg |
|---|---|---|
| func_mission_overlay_800FA6A4 | lists 3,4,1,5,0,6,8,7,9,10,26,11 and D_main_bss_80130BA2 | CamDispatchArgs (0x4C, all fields set) |
| cinematicSlotBatchDispatch (cutscene_player.c 596-642) | 3,4,6,8,10,7 and 80130BA2 | &D_cinematic_overlay_800B0A00 |
| cutsceneActorNpcHandler | `s->unk104` (cinematicSplineWalker) | forwards its own arg unchanged |
| randomBurstNpcHandlerVariant (npc_spawn_groups.c 113-246) | forwards a2 | unchanged |
| computeNpcGroupCentroidAndCull (npc_spawn_groups.c 520-526) | H(part,0x24) particle handler | st[4] = {ctx, part, dt (f32), arg4} |

| Receiver | Read |
|---|---|
| broadcast receivers (render handlers) | camera block fields within 0x4C |
| twoPointPositionedNpcHandler (textured_effect_npcs.c 1289), the only C handler stored at template +0x60 | st[0]->unk04[0..2], st[1]->unk04, st[2] (f32 dt), *st[3] |

Note: the kind-2 path of randomBurstNpcHandlerVariant calls computeNpcGroupCentroidAndCull with arg4 = NULL, so
st[3] would be NULL. With dt = 10000 the group is culled before the kind 4 send, so the path is not reached in
practice (Possible, P8-D1-3).

### Kind 5: hit / damage

**Contract.** The arg is a 12-byte message: {u16 src/projectile slot @0, u16 owner @2, u16 damage kind @4,
u16 amount @6, SegmentSphereHit *hit @8}. `hit` is NULL for kind 0, 7 and 9 sends.
SegmentSphereHit (include/main/object_collision.h) is 0x28 bytes: pos @0x00, delta @0x0C, t @0x18,
distance @0x1C, unk20 @0x20, ObjNamedNode *part @0x24. ObjNamedNode has name[8] at +0.
Every hit path in findSegmentObjectSphereHit sets all of these fields, and the function accepts out == NULL.
One exception: broadcastSceneEventWithPayload sends an f32 to handleHUD's own slot, and handleHUD case 5 reads
that f32.

| Sender | Target | Arg |
|---|---|---|
| audioCueDispatcherNpcHandler (npc_cues_emitters.c ~502) | `found` own slot | 12-byte msg, hit = &hit (see P8-D1-2) |
| sprayEffectEmitterNpcHandler (npc_cues_emitters.c 890) | `found` own slot | same |
| collectNearbyNpcsForEffect (664) | targets | kind 9, hit NULL |
| guidedEffectNpcHandler (guided_effect_npcs.c 611) | target | GuidedHitMsg, hit = GuidedHit (0x28) |
| npcWalkerUpdate (textured_effect_npcs.c 1162) | unk1B6[i] attached emitters | {FFFF,FFFF,7,FFFF,0} |
| executeActorType1Effect (scripted_actor_effects.c ~924) | target | 12-byte msg |
| executeActorType4Effect (2449) | target | kind 0, hit NULL |
| stepObjectOrientationTowardTarget (object_orientation_steering.c 330-350) | owner | ProbeDamageMsg |
| npcProbeDriod case 6 reply (npc_probe_droid.c 510-558) | *(u16*)arg | {FFFF,FFFF,7,50,0} |
| dealDamagetoDatItem (objective_tracking.c 157-190) | item+6 | kind 7, hit NULL |
| cutscene debris (cutscene_player.c 2108-2280) | "b_fac_hi", "b_pwrtran_hi", "b_20sb_hi" on [14] | CutsceneDebrisMsg 0x38; fake hit part = char* (NULL for b_fac_hi); unk0C never set, never read |
| broadcastSceneEventWithPayload (hud_and_pause_menu.c 1723) | handleHUD own slot | &f32 |

| Receiver | Reads |
|---|---|
| Shield, AtSt, Phased, GroundTroop, Turret, TrainCar, Shuttle, VortexKill, ShieldDamage, RadarDish, NpcHit, AtPt | msg +0..+0x0B; hit fields only after a NULL check |
| AtAt | hit->part->name (hit +0x24), NULL-guarded |
| npcWordDevastator (textured_effect_npcs.c 1676) | hit->part (+0x24) → partHealth index |
| func_main_80077AF0 (explosion_effects.c 2333-2681) | hit->part name[0..2]=="cb_"; idx = name[7]-'1' into coilHealth |
| debris (DebrisHitMsg) | proj->power at +0x20 |
| tryPlaySpatialSoundWithGates (player_craft_physics.c 1976) | type +4, strength +6, src +8 (NULL-guarded) |
| extrapolateNpcPositionForCurrentMode (explosion_effects.c 1557) | msg +4 and +8 |
| handleHUD case 5 | f32 at +0 |

Finding P8-D1-2 below. Senders whose src field comes from script data (the shuttle and tie case-6 events) make
the receiver destroy that slot. Whether that is safe depends on the data (unresolved).

### Kind 6: ownership query / reply request

**Contract.** The arg points to a u16 source slot at +0. If the receiver is a probe droid, it also writes a u8
"replied" flag at +2. Receivers reply with kind 5 to the slot at +0. Only stepObjectOrientationTowardTarget
supplies the flag byte (ProbeOwnerMsg {u16 owner; u8 flag}, object_orientation_steering.c:49) and reads it back.

| Sender | Target | Arg |
|---|---|---|
| stepObjectOrientationTowardTarget (object_orientation_steering.c 330-350) | hit NPC | ProbeOwnerMsg (u16 + u8 flag) |
| spawnNpcAnchoredEffectSlot (scripted_actor_effects.c 2797-2820) | idx (NPC found on [14]) | `u16 ev6` only (2 bytes) |
| probe droid falling object, shuttle, wingman (x2), tie variant | NPC hit on [14] | u16 |

| Receiver | Reads / writes |
|---|---|
| npcTieVariantUpdate case 6 (wingman.c 1761) | u16 at +0 |
| npcWingmanUpdate case 6 (946) | u16 at +0 |
| npcDebrisFieldUpdate (354) | u16 at +0 |
| npcShuttleUpdate (813) | u16 at +0 |
| npcProbeDriod case 6 (npc_probe_droid.c 510-558) | reads u16 at +0; replies kind 5; **writes u8 at +2** |

Finding P8-D1-1 below.

### Kind 8: DAT spawn parameters

**Contract.** The arg is DatSpawnParams {char *name @0; DatSpawnItem *item @4; void *pos @8; void *target @0xC;
s32 *f30 @0x10; s32 *spawned @0x14} (npc_dat_item_actor.c:53). It is sent once to the fresh own slot from
spawnDatStructureNpcByType (dat_npc_setup.c), followed by kind 3. The only builder is datItemActorNpcHandler,
which sets all six fields before the call (lines 117-138). The `target` value may be NULL (getLevelDatItemByName
result). spawnNpcWithSubtype (npc_slots.c:808) also sends kind 8 with its caller's block.

| Sender | Arg |
|---|---|
| spawnDatStructureNpcByType ← datItemActorNpcHandler | DatSpawnParams, all fields set |
| spawnNpcWithSubtype (npc_slots.c 808) | caller's subtype block |

| Receiver | Reads |
|---|---|
| Tie, Shuttle, DebrisField, AtSt, GroundTroop kind-8 cases | the six fields; createAndInitObject (object_context_pool.c 240) copies the values at 0x10/0x14 |

No finding.

---

### Findings

| ID | Status | Kind | Sender | Receiver | Offset/width | Problem | Reach | Evidence |
|---|---|---|---|---|---|---|---|---|
| P8-D1-1 | Confirmed | 6 | spawnNpcAnchoredEffectSlot (scripted_actor_effects.c ~2800) | npcProbeDriod case 6 (npc_probe_droid.c `m6[2] = 1;`) | +2, u8 write | The sender's object is a 2-byte `u16 ev6`. Whenever the probe replies, it stores a byte at +2, past the end of the object. In the binary this lands in frame padding at sp+0x2A, so there is no visible effect; in C it is an out-of-object write. The same write happens for the other u16-only senders (falling object, shuttle, wingman x2, tie variant). | Reached when the NPC found on [14] is a probe droid (probes register in [14] via b+0x1C). Data-dependent: needs a probe to collide with or anchor such an object. The steering sender is fine (it supplies the flag). | Sender: `lhu v0,408(s2)` 0x800F9DD8, `addiu a2,sp,40` 0x800F9DDC, `jal slotDispatcherIter` 0x800F9DE0, `sh v0,40(sp)` (delay slot) 0x800F9DE4; nothing else is stored at sp+0x2A. Receiver: reply `jal` 0x800CB8C0, then `sb v0,2(s3)` in the delay slot of `j` at 0x800CB8D0 (s3 = arg). |
| P8-D1-2 | Confirmed | 5 | findNpcInScaledBoxRegion (+ExcludingPair) and the inline copies in audioCueDispatcherNpcHandler / sprayEffectEmitterNpcHandler (npc_cues_emitters.c 264, 1144, 1173) | every kind-5 hit reader: pos users, AtAt part name, func_main_80077AF0 coil index, npcWordDevastator partHealth | hit +0x00..+0x27 | The search passes the caller's `&hit` to findSegmentObjectSphereHit for every candidate. A later, worse candidate still overwrites `*out`, even though `found`/best is not updated. The kind-5 message then sends `found` a hit that may describe another NPC's part. Pg reads `name[7]-'1'` as a coilHealth index with no range check, so a foreign part name can index out of bounds. The audioCue dist phase test also uses the overwritten hit. The original game does the same. | Any frame where two or more [14] NPCs intersect the segment and a later one is farther. Likely in normal play. | 0x8005EA2C `jal findSegmentObjectSphereHit` with `move a3,s5` (out = the caller's hit) in the delay slot at 0x8005EA30; the best compare `lwc1 $f0,24(s5)` at 0x8005EA3C reads the already-overwritten out. |
| P8-D1-3 | Possible | 4 | computeNpcGroupCentroidAndCull (npc_spawn_groups.c 520-526) via randomBurstNpcHandlerVariant case 2 | twoPointPositionedNpcHandler (`*st[3]`) | st +0x0C, pointer deref | The kind-2 caller passes arg4 = NULL, so a kind 4 send would hand the particle handler a NULL that it dereferences. | Probably unreachable: dt = 10000 culls the group before the send. | Source only. Not verified in the binary because the path is dead. |
| P8-D1-4 | Possible | 5 | cutscene debris (cutscene_player.c 2108-2280) | b_* receivers on [14] | msg +0x0C (s32) | CutsceneDebrisMsg.unk0C is never written. No receiver of these names reads it, so it is harmless. The fake hit's part is a `char*` (NULL for b_fac_hi), which matches the receivers' char* view. | Cutscenes with those objects | Source only |

### Unresolved

- **Template-data particle handlers at d+0x60** (kind 4 st[4] receiver). Only twoPointPositionedNpcHandler is
  stored from C (textured_effect_npcs.c:1451). Other templates may install other handlers from data tables that
  were not walked, and their st[] reads are unchecked.
- **Cutscene names to handler.** It is not confirmed which [14] handlers own "b_fac_hi", "b_pwrtran_hi" and
  "b_20sb_hi" (b_pwrtran_hi is likely func_main_80077AF0). Doing so needs the level data that binds names to
  handlers. If a Pg coil receiver got a fake hit whose part name is not "cb_N", the coil index check would decide
  safety; with part = char* the name is read through one fewer indirection.
- **Probe collision reach (P8-D1-1).** Whether any shipped level puts a probe droid where a u16-only kind-6 sender
  finds it on [14] needs level layouts and runtime testing.
- **Script-supplied src slots in kind 5.** The shuttle and tie case-6 events take their src slot from script
  data. If a script names a stale or non-NPC slot, the receiver destroys it. This needs a check of the script data.
- **Kind 1 per-spawn types.** Only spot-checked. A full check of each init case against its spawn site was not
  done; the known section 4 items cover the confirmed problems.

## Dispatch, kinds 9 and above

Scope: every `slotDispatcherIter` call whose message kind is a constant above 8.

### How a send reaches handlers

- `slotDispatcherIter(slot, msg, arg)` walks `gNpcSlotList` from `slot` along `next_idx` and calls each entry's
  `unk00->update_func(ctx, msg, arg)`. It stops early when a handler returns 0. Every handler in scope returns 1, so
  a walk only stops at the end of the chain.
- An NPC's own slot (`ctx->unk16`, from `allocateNpcSlot`) is a chain of one. Nothing links after it: every
  `popNpcSlotFromTail(X, ...)` in `src/` uses a category anchor (`gNpcCategoryHeads[k]`, `8013957C`,
  `80139580`, ...) or a private anchor from `allocateNpcSlot` / `findFreeNpcSlotByKey`. So a send to an id that
  came from `spawnNpcOfType` reaches exactly that NPC. Only sends to an anchor reach several NPCs.
- Receivers were found by listing every handler passed to `spawnNpcOfType` / `spawnNpcWithSubtype`, the
  `setupNpcUpdateFunctions` table, `playerCraftUpdateFunctions` (data), the `tmpl.unk60` handler pointer
  (`twoPointPositionedNpcHandler`) and `spawnChildNpcWithTransform`. That is 65 handlers. Then I read each one's
  top-level message switch. No handler compares the message with `if` for a kind of 9 or above. Every `default:`
  arm (`craftMountedAnimationNpcHandler`, `datItemActorNpcHandler`, `npcPowerUpUpdate`, `spawnChildNpcWithTransform`)
  returns without reading `arg`.
- Sender counts (multi-line calls included): 9 ×23, 0xA ×23, 0xB ×4, 0xC ×4, 0xE ×4, 0xF ×1, 0x1000 ×7.
  **No send uses kind 0x24.** The "0x24 ×1" in the brief is `slotDispatcherIter(H(part, 0x24), 4, st)`
  (`npc_spawn_groups.c:526`). That send is kind 4: 0x24 is part of the slot expression.

---

### Kind 9: "set / event" message

**Contract.** The message is a struct of 0x1C bytes or more, with a u8 sub-kind at **0x18**. Words 0x00-0x17 carry
data that depends on the sub-kind. Senders write only the fields their sub-kind uses. Each receiver switches on
byte 0x18 and reads only that sub-kind's fields. Two receivers, the turret and the destruction debris, also fall
through into another case (findings D2-1 and D2-2).

#### Sub-kind contracts (what senders write and receivers read)

| Sub | Meaning | Senders write | Receivers read |
|---|---|---|---|
| 0 | wings / shape | 0x00 s32, 0x04-0x14 f32 (script cmd 0x1A) | shuttle: s32@0==1, f32@4, f32@8; TIE variant: s32@0==0, f32@4,8,0xC,0x10,0x14; wingman: s32@0==2, f32@4 |
| 1 | `setType1ActorParams` | 0x00 f32, 0x04 s32, 0x08/0x09/0x0A u8 (cmd 0x22) | f32@0, s32@4, u8@8,9,0xA (AT-PT/ST, debris field, ground transport/troop, shuttle, tank droid, train car, water craft, wingman, WD, phased) |
| 2 | animation rate | 0x00 f32 | AT-PT, AT-ST, debris field: f32@0 |
| 3 | state change | nothing | AT-PT, AT-ST: nothing |
| 4 | wingman byte | 0x00 s32, 0x04 f32 (cmd 0x20) | wingman: byte@3 (the low byte of the s32) |
| 5 | `updateType1AnimRamp` | 0x04 f32, 0x08 s32 0, 0x0C f32, 0x10 u8 | train car, water craft, phased: f32@4, f32@8 (s32 0 read as 0.0f, same bits), f32@0xC, u8@0x10. The train car forwards the same buffer to its cars |
| 6 | forward as damage | 0x00 u16, 0x02 u16 (0xFFFF, 0xFFFF) | shuttle, TIE variant: u16@0, u16@2, re-sent to self as message 5 |
| 7 | actor type 4 by name | 0x00 `char *` (global `D_mission_overlay_8010C480`) | shuttle, TIE variant: `char *`@0 |
| 8 | detail level | 0x00 s32 | every craft handler: s32@0 (debris reads the low half, `lhu 2`) |
| 9 | stomped | nothing | ground troop: nothing |
| 10 | train car falls | nothing | train car: nothing |
| 11 | player-craft event | nothing | wingman: nothing |
| 12, 13 | tow cable attach / release | nothing | AT-AT: nothing |
| 14 (0xE) | tow cable done | 0x00 u16 slot, 0x04 s32 | AT-AT: u16@0, s32@4 (stored, sent back later); snow speeder: s32@4 |
| 15 (0xF) | part destroyed | 0x00 u16 sender, 0x02 s16 kind 0/1/2 | WD: u16@0, s16@2 |
| 16 (0x10) | vortex off | nothing | vortex: nothing |

#### Senders

| Site | Target (reach) | Sub | Payload (type, bytes written) |
|---|---|---|---|
| textured_effect_npcs.c:1654 | `ctx->vortex[i]` (one vortex NPC) | 0x10 | `WdEvent_7CEA0` (0x1C): 0x00, 0x02, 0x18 |
| textured_effect_npcs.c:1879 | `ctx->vortex[idx]` | 0x10 | same |
| textured_effect_npcs.c:2318 | `obj->link` (WD) | 0xF | `AvMsg_7CEA0`: 0x00 id, 0x02 = 0, 0x18 |
| textured_effect_npcs.c:2552 | `s->unk70` (WD) | 0xF | `VortexEvent`: 0x00, 0x02 = 1, 0x18 |
| textured_effect_npcs.c:2666 | `s->unk4C` (WD) | 0xF | 0x00, 0x02 = 2, 0x18 |
| dat_item_helpers.c:66 `spawnEffectOnNamedDatItem` | `item->unk6` (any dat-item NPC; level code passes train-engine names only) | 5 | `UnkSpawnEffectEvent` (0x20): 0x04 f32, 0x08 s32 0, 0x0C f32, 0x10 u8, 0x18. 0x00-0x03 are unset |
| dat_item_helpers.c:198 `despawnEffectOnNamedDatItem` | `item->unk6` | 8 | `UnkDespawnEvent` (0x20): 0x00 s32, 0x18; 0x04-0x17 unset. **No callers** in src/ or data |
| npc_at_at.c:580 | each NPC on the troop list `D_main_bss_80139582` (troops only) | 9 | `UnkSlotEvent9`: 0x18 only |
| npc_at_at.c:1105 | `ctx->unkE8` (the speeder slot from an earlier sub 14) | 0xE | `AtAtSetMsg`: 0x00 u16, 0x04 s32, 0x18 |
| npc_train_car.c:1263 | `ctx->unkCA[i]` (its cars) | 10 | `CraftSetMsg`: 0x18 only |
| npc_train_car.c:1734 | `ctx->unkCA[k]` | 5 | forwards the received buffer |
| player_craft_physics.c:2064 | anchor `D_main_bss_8013957E` (= `80139560[15]`; only wingmen join it, `npc_wingman.c:831`) | 11 | 0x18 only |
| player_snow_speeder.c:489, 506 / :727 | `st->unkF0` = `findNearestNpcWithinRange` over `D_main_bss_80139580` (AT-ATs only) | 0xC, 0xD | `EffectSlotEvent`: 0x18 only |
| player_snow_speeder.c:544 | same | 0xE | 0x00 u16 = own slot, 0x04 s32, 0x18 |
| scripted_actor_effects.c:556 | `arg0->unk198` (the actor's NPC) | 0 | `UnkEffectEvent`: 0x00-0x17 all, 0x18 |
| scripted_actor_effects.c:587 | same | 4 | 0x00 s32, 0x04 f32, 0x18 |
| scripted_actor_effects.c:613 | same | 1 | 0x00 f32, 0x04 s32, 0x08-0x0A u8, 0x18; 0x0B unset |
| scripted_actor_effects.c:785 | same | 3 | 0x18 only |
| scripted_actor_effects.c:799 | same | 2 | 0x00 f32, 0x18 |
| scripted_actor_effects.c:964 | same | 7 | global `D_mission_overlay_8010C480`: 0x00 ptr, 0x18 (set by cmd 0x4E) |
| scripted_actor_effects.c:2438 | same | 6 | 0x00 = 0x02 = 0xFFFF, 0x18 |

The scripted senders run from `executeActorType1Effect` / `executeActorType4Effect`, reached through
`dispatchEffectByActorType`. That function is called only by the WD, AT-AT/PT/ST, debris field, ground
transport/troop, phased destruction, shuttle, tank droid, train car, water craft and wingman/TIE handlers. **The
turret never calls it.**

#### Receivers (case 9)

AT-AT, AT-PT, AT-ST, debris field, ground transport, ground troop, shuttle, tank droid, TIE variant, train car,
turret, vortex, water craft, wingman, World Devastator (`npcWordDevastatorUpdate`), snow speeder (both switches),
phased destruction, destruction debris (`updateDestructionDebrisNpc`). The offsets read are in the sub-kind table.
All end in `break`/`return` except:
- **`npcTurretUpdate`**: case 9 falls into case 7 (`dispatchSlotAction5IfActive(self, arg2)`). See D2-1.
- **`updateDestructionDebrisNpc`**: case 9 falls into case 11, which writes into `arg`. See D2-2.

Cross-check result: for every sender/receiver pair that can actually meet, each receiver reads only bytes its
sub-kind's senders write. The exceptions are the two fall-throughs.

---

### Kind 10 (0xA): "set parameter" for projectile / cue NPCs

**Contract.** The message is a struct of 0x20 bytes: s16 parameter id at 0x00, then fields that depend on the
handler. The layout differs per receiver:
- `audioCueDispatcherNpcHandler` (`CueSetMsg`): id 0 = target u16@2, turnRate f32@0x0C, angle f32@0x10 (only for
  cue kinds 1/4/5); id 1 = value f32@0x18; id 2 = value f32@0x18 and flag u8@0x1C.
- `guidedEffectNpcHandler` (`GuidedSetMsg`): id 0 = target u16@2, steerPeriod f32@4, lifetime f32@8,
  maxSpeed f32@0x0C, turnRate f32@0x10, avoidTerrain u8@0x14. Guided type 0xE reads nothing beyond the id
  (0x800603AC-0x800603C4). Ids 1, 3, 4 read value f32@0x18; id 5 reads nothing.
- `sprayEffectEmitterNpcHandler` (`SprayParamMsg`): ids 1 and 6 read value f32@0x18.

Each sender targets the handler that `dispatchCueByCategory` just spawned. Categories 10, 11, 13 and 14 spawn the
guided handler, 8 and 9 the spray emitter, everything else the audio cue. So the senders know the layout.
`triggerCueWithSlotEffect` always sends id 2 (value@0x18, flag@0x1C). Guided and spray ignore id 2.

| Site | Category → handler | Id | Fields written |
|---|---|---|---|
| guided_effect_npcs.c:350 | 0xA → guided | 0 | `TrailCueCmd`: target@2, s32 0@4 (read as f32 0.0), 15/10/7.5 at 8/0xC/0x10, flag 1@0x14 |
| guided_effect_npcs.c:353 | same | 5 | id only |
| textured_effect_npcs.c:365 / :368 | 0xB → guided | 0, then 4 | `SlotChainEvent`: 0x00-0x14; then value@0x18 |
| hud_targeting.c:1148 | 0xA / 0xD → guided | 0 | `HudCueArgs`: all fields 0x00-0x14 |
| hud_targeting.c:1193 | 0xE → guided type 0xE | 0 | id only (receiver reads only the id) |
| npc_actor_helpers.c:1644 | any | 2 | `UnkCueMsg`: id, value@0x18, flag@0x1C |
| npc_shuttle.c:337 | 0xB → guided | 0 | `ShuttleSlotEvent`: 0x00-0x14 |
| npc_train_car.c:377 | 0xB → guided | 0 | `AttachCueEvent`: 0x00-0x14 |
| npc_turret.c:285, 288, 379, 382 | 0xB → guided | 0 | `ImpactSlotArgs`: 0x00-0x14 (avoidTerrain 2 is clamped to 1) |
| npc_wingman.c:150 | 0xA → guided | 0 | `WsMsg`: 0x00-0x14 |
| npc_wingman.c:1229, 1248, 1250 | 4 → audio cue (kind 4) | 0 | `WsMsg`: id, target@2, fC@0x0C, f10@0x10 (w4, f8, b14 unset; not read) |
| npc_wingman.c:1362 | 9 → spray | 6 | `TieSlotMsg`: id, value@0x18 |
| player_t16.c:196, 322 | 0 → audio cue | 1 | id, value@0x18 |
| npc_at_at.c:200 | 5 → audio cue | 0 | target@2, turnRate@0x0C, angle@0x10 |
| npc_at_pt.c:225 | 4 → audio cue | 0 | same |
| npc_tank_droid.c:75 | 2 → audio cue | 2 | value@0x18, flag@0x1C |

Cross-check result: no mismatch. Unset bytes in some senders (wingman, cluster missiles) are never read for that
handler and id.

---

### Kind 11 (0xB): "what type are you" query

**Contract.** The message is `{u16 unk0; s16 type; [s32 health]}`. The sender sets `type = -1` (and `unk0 = 0xFFFF`)
and reads `type` back. Receivers write **u16 type at +2**: audio cue 0x1000/0x1001, guided 0x1002-0x1004,
spray 0x1005, wingman 0x27, turret = its dat type (0xD for dat type 13). Only
**`updateDestructionDebrisNpc` also writes s32 health at +4** (0x8006D894 `sh v0,2(s0)`, 0x8006D8B8
`sw v1,4(s0)`).

| Sender | Target (reach) | Object | Read back |
|---|---|---|---|
| npc_cues_emitters.c:377 | `s->owner` (the actor that fired the cue) | `CueTypeQuery`, **4 bytes** at sp+0x80 of `audioCueDispatcherNpcHandler` (0x8005CBF4) | type == 0xD |
| object_orientation_steering.c:89 | each NPC on list `80139560[14]` (table `D_mission_overlay_8010B4EC` = {0xE, end}) | `ProbeQueryMsg`, **4 bytes** | type < 0x1000 |
| dat_item_helpers.c:158 `getDatItemHealth` | `item->unk6`, only when `ctx->unk10 == NULL` | `UnkHealthQuery`, 8 bytes at sp+0x10 | type (`lh 18(sp)` 0x800C7BC8); if != -1, **health `lw 20(sp)` 0x800C7BD8** |
| objective_tracking.c:186 | `npc->unk16`, only when `npc->unk10 == 0` | `DatItemHealthQuery`, 8 bytes | type; if != -1, health at +4 |

Receivers: `audioCueDispatcherNpcHandler`, `guidedEffectNpcHandler`, `sprayEffectEmitterNpcHandler`,
`npcTurretUpdate`, `npcWingmanUpdate` (all write +2 only) and `updateDestructionDebrisNpc` (writes +2 and +4).
See D2-3 and D2-4.

---

### Kind 12 (0xC): reset / respawn, no payload

**Contract.** `arg` is NULL at all 4 sites: debris_npcs.c:1532 (`sendSlotActionTwelve`), hud_and_pause_menu.c:1719
(HUD slot), mission_flow.c:872 (player slot), npc_mounted_animation.c:346 (anchor `8013959C`, mounted-animation NPCs).
No receiver reads `arg`: `craftMountedAnimationNpcHandler` (falls into case 2, which is empty), `handleHUD`,
`multiEventTemplateNpcHandler`, the nine `player*Update` and `playerAtStUpdate`.
`playerSnowSpeederUpdate` handles 12 the same way. No finding.

### Kind 14 (0xE): draw a heavy-mech sub-effect

**Contract.** `arg` is the sender's own message-4 draw argument: a pointer whose first word is the render context,
whose first word is a list head. Or `arg` is NULL, which only refreshes the transform. Senders:
explosion_effects.c:2555, textured_effect_npcs.c:1846 and npc_at_st.c:1684 (each inside its own case 4, passing
`arg2`), and heavy_mech_effects.c:137 (self, NULL). Every target id comes from `spawnHeavyMechSubEffect`.
The only receiver, `heavyMechSubEffectNpcHandler`, NULL-checks `arg` (`beqz s5` at 0x80079914) before
`lw 0(s5)` at 0x80079954. No finding.

### Kind 15 (0xF): heavy-mech part landed

**Contract.** `HmMsg {u16 id; u16 pad; f32 pos[3]}` (0x10 bytes; pad unset and never read). The receiver may write
`id = 0xFFFF` to stop the effect. Sender: heavy_mech_effects.c:172, to the parent through a private link anchor.
Receivers: `func_main_80077AF0` (`PgDebrisMsg`: u16@0, pos@4; writes @0), `npcWordDevastatorUpdate`
(`WdPartDoneMsg`: u16@0, pos@4; does not write) and `playerAtStUpdate` (writes u16@0). No finding.

### Kind 0x1000: two unrelated contracts

**(a) "Give me your state".** `arg` is a `void **` initialised to NULL. `randomBurstNpcHandlerVariant` stores its
0x164-byte state there (`beql a1,0x1000` + `sw s1,0(s0)` at 0x80040458/0x8004045C). The senders
`assignTargetInl`/`assignNpcTargetAndPosition`, `attachChildNpcByIndex`, `setNpcForwardVectorByIndex` and
`resolveNpcContextByIndex` (npc_spawn_groups.c:667, 799, 816, 842, 853) then write the state's fields directly:
+0x4..0xF, +0x134..0x13F (three pointers), +0x140, +0x144..0x14F, +0x15C. All of these are inside the 0x164 block.
Every caller passes an id returned by `spawnRandomBurstNpcVariantWrapper` / `spawnNpcOfType(randomBurst...)` or the
next slot after its link anchor (`tickCutsceneNpcSlots`).

**(b) "Trail update".** `arg` is a `DebrisMsg` (0x20): pos f32@0..8, radius@0xC, u16 flags@0x10, frames ptr@0x14,
u8@0x18/0x19, rate@0x1C. `byteAnimatedDebrisNpcHandler` NULL-checks `arg` (0x8004C790), reads flags (`lhu 16(s2)`
0x8004C798), and reads pos/radius if flags&1 and frames/rate if flags&2. Senders: guided_effect_npcs.c:644 and
npc_cues_emitters.c:549. They write 0x00-0x0C and flags = 1 to `s->trail` (a `byteAnimatedDebrisNpcHandler` slot).
The handler's own case-1 self-call passes the spawn template with flags |= 3.

No handler handles both meanings. Each sender targets the right type at creation (see D2-5 for stale ids).

---

### Findings

| ID | Status | Kind | Sender | Receiver | Offset/width | Problem | Reach | Evidence |
|---|---|---|---|---|---|---|---|---|
| P8-D2-1 | **Confirmed** (code path); reach **Possible** | 9 | any message 9 to a turret | `npcTurretUpdate` → `dispatchSlotAction5IfActive` | reads s32@4; if == 1, a pointer@8, then `*(u16*)ptr`, and u16@2 as a slot id | Case 9 has no `break` and falls into case 7 for every sub-kind, also after the sub-8 body. The sub-kind-9 payload is read as a message-7 `{.., u16 target@2, s32 flag@4, u16 *amount@8}`. With flag == 1 it dereferences bytes 8-11 and sends message 5 (damage) to the slot in bytes 2-3. No message-9 sender fills 4/8/2 that way: sub 1 has s32@4 = count threshold and bytes 8-0xB = {u8,u8,u8,**unset**}; subs 2, 3 and 6 leave @4 unset; sub 8 (`despawnEffectOnNamedDatItem`) leaves 0x04-0x17 unset. **This contradicts ISSUES.md §8 (was P1)**, which says `dispatchSlotAction5IfActive` is reached only from case 7 handlers. | No current sender reaches a turret with message 9: `despawnEffectOnNamedDatItem` has no callers; `spawnEffectOnNamedDatItem` is called only with train-engine names (lv_8.c:56/71/145, lv_c.c:160); the scripted senders need `dispatchEffectByActorType`, which the turret never calls; the anchor sends (lists 15, 17, `80139580`) hold no turrets. It is reachable through a stale or reused slot id, or through new level data naming a turret | 0x800CA038 `lbu v1,24(s0)`; 0x800CA040 `bne` → 0x800CA124; 0x800CA128 `jal dispatchSlotAction5IfActive` (a1 = s0 = msg). In the callee: 0x800EFD8C `lw v1,4(a0)`, 0x800EFD9C `lw v1,8(a0)`, 0x800EFDB0 `lhu v0,0(v1)`, 0x800EFDC0 `lhu a0,2(a0)`, 0x800EFDC4 `jal slotDispatcherIter` (kind 5) |
| P8-D2-2 | **Confirmed** (code path); effect **Possible** | 9 | any message 9 to a dat type-20 NPC | `updateDestructionDebrisNpc` | writes u16@2 = 0x14, s32@4 = health | Case 9 has no `break` and falls into case 11 for every sub-kind, which overwrites bytes 2-7 of the sender's message-9 buffer. Every message-9 object is at least 0x19 bytes, so nothing outside the object is written. It changes fields: sub-5 `unk04` (f32), sub-0/1/4 words @4; on the global `D_mission_overlay_8010C480` it would overwrite bytes 2-3 of the stored `char *` (re-set by cmd 0x4E before each send). It matters only if a sender reuses the buffer or the walk continues to another NPC. | Type-20 NPCs get message 9 only from `spawnEffectOnNamedDatItem` (train-engine names) and are on none of the anchor lists used by kind-9 senders. Not reached in current code or level calls | 0x8006D76C `lbu v1,24(s0)`; 0x8006D774 `bne` and 0x8006D794 `blez` → 0x8006D890; the end of the sub-8 body at 0x8006D88C runs on into 0x8006D890 `li v0,20`, 0x8006D894 `sh v0,2(s0)`, 0x8006D8B8 `sw v1,4(s0)` |
| P8-D2-3 | Possible | 11 | npc_cues_emitters.c:377 (`CueTypeQuery`, 4 bytes at sp+0x80); object_orientation_steering.c:89 (`ProbeQueryMsg`, 4 bytes) | `updateDestructionDebrisNpc` | s32 write @+4 | The debris receiver writes 8 bytes, but these two senders pass 4-byte objects, so the reply overwrites the next stack word (sp+0x84 in `audioCueDispatcherNpcHandler`). | Not reached normally: the cue owner is the firing actor (debris fires no cues), and debris never joins list 14. It needs a stale or reused `s->owner` id | 0x8005CBF4/0x8005CBF8 (`sh` to 128/130(sp)); 0x8006D8B8 `sw v1,4(s0)` |
| P8-D2-4 | Possible | 11 | `getDatItemHealth` (dat_item_helpers.c:158), objective_tracking.c:186 | `npcTurretUpdate`, `npcWingmanUpdate` | read s32@4 | When `type != -1` the sender takes the health from +4, which only the debris receiver writes. A turret or wingman reply sets the type but leaves +4 unset, so the sender returns an uninitialised stack word as the health. | Both senders query only NPCs whose `unk10` (pooled object) is NULL. Turret and wingman get it from `createAndInitObject`, which fails only if the object pool is empty | 0x800C7BC8 `lh v1,18(sp)`, 0x800C7BD8 `lw v0,20(sp)` |
| P8-D2-5 | Possible | 0x1000 | (a) npc_spawn_groups.c ×5 (`void **`, 4 bytes); (b) guided_effect_npcs.c:644, npc_cues_emitters.c:549 (`DebrisMsg`, 0x20) | `randomBurstNpcHandlerVariant` / `byteAnimatedDebrisNpcHandler` | (a) payload into the debris handler: `lhu` @0x10, then @0..0x1C, beyond the 4-byte object; (b) payload into the burst handler: pointer stored @0 | One kind carries two incompatible payloads. A crossed delivery makes the debris handler read 0x10+ past a 4-byte local (and use those bytes as pos/frames). The other way overwrites the trail template's x with a pointer (harmless). | Only with a stale id. `s->trail` is not revalidated, and the trail can be evicted by `spawnNpcOfType` when the context pool is empty | 0x8004C798 `lhu v0,16(s2)`; 0x8004045C `sw s1,0(s0)` |

### Checked, not a problem

- Kind 9: every sub-kind pairing in the table above matches (offsets and widths). The s32 0 read as f32 0.0 (sub 5
  `unk08`, kind-10 `TrailCueCmd.zero`) has the same bits.
- Kind 9 sub 14 round trip: speeder → AT-AT (u16 slot@0, s32@4) → AT-AT stores them → sends 0xE back with s32@4 →
  speeder reads @4 only.
- Kind 10 `hud_targeting.c:1193` sets only the id. Its target is guided type 0xE, which reads only the id
  (0x800603AC-0x800603C4).
- Kind 10 wingman 1229/1248/1250 leave w4, f8 and b14 unset. The audio cue reads only @2, @0xC and @0x10.
- Kinds 12, 0xE and 0xF: see their sections.

### Unresolved

- **Stale slot ids (affects D2-1, D2-3, D2-5).** `destroyNpcSlotByIndex` / `unregisterAndFreeNpcSlot` put slots back
  on the free list without clearing `gNpcSlotList[i].unk00`, and `slotDispatcherIter` checks only `unk00 != NULL`.
  So a send to a freed id calls the old context's `update_func`. That context may be idle with `unk04 = NULL`, or
  reused by a different handler. Ids held across frames without a check include `s->trail`, `s->owner`,
  `ctx->unkE8`, `obj->link`, `ctx->vortex[]`, `ctx->fx[]` and `pl->unkAC`. Whether each owner clears its copy on every
  path where the target can die or be evicted was not traced. This is general slot-lifecycle work rather than
  payload work.
- **D2-1 reach through level data.** A turret is reached if a level script calls `spawnEffectOnNamedDatItem` with a
  turret's name, or if a future change calls `despawnEffectOnNamedDatItem`. The level-objective code in
  `src/mission_overlay/level_objective_handling/` was grepped for the C callers only. Dat-file data was not checked.
- **D2-4** depends on whether `allocObjectPoolNode` can fail for a turret or wingman during a level. Pool sizing was
  not checked.

## Spawn messages, part 1: dat_npc_setup and other main files

Files covered: `src/main/dat_npc_setup.c` (26 calls), `src/cinematic_overlay/cutscene_player.c` (1),
`src/main/craft_npc_spawning.c` (2), `src/main/terrain_grid_raster.c` (1), `src/main/npc_slots.c` (0 outside the
excluded `spawnInheritedNpcVariantA/B/C`; line 838 is the definition), `src/main/heavy_mech_effects.c` (1),
`src/main/guided_effect_npcs.c` (1). 32 call sites, 31 distinct handler/arg pairs.

### Method

- Stack and template senders: read every write to the object before the call, including helpers
  (`spawnNpcWithRandomRotation`, `buildRandomCameraFacingOrientation`) and the upstream callers that build the
  template (`spawnHeavyMechSubEffect` has 6 callers, `spawnSplineWalkerCraft` 13, `spawnStubMarkerNpc` 1).
- `dat_npc_setup.c` sends a pointer into the loaded level DAT file, not a stack object. Every byte of it is file
  data; the only runtime writes are by `loadDatFile` (`header.unk06`, `unk34` = 0xFFFF and `unk54` = 0x80000000,
  **only for named items**; `meshName` converted only when `!(flags & 2)`). So the question there is (b): does a
  handler read past the record. I extracted all 24 DAT files from the ROM (scratch copies and
  scripts, not kept) and took, per subtype, the minimum name offset, which is where the fixed fields end and the
  name string starts. Each handler's message-1 reads, including its `createAndInitObject` init callback (which
  reads the record through `ctx->tmpl`), were compared against that size.
- Which records reach each handler: type 0 items not flagged 4, type 7 items not flagged 4 (only subtype 0x19,
  flags 3), and type 6 items flagged 0x80 (only subtype 0x10, flags 0x87). All NPC subtypes that reach a handler
  that calls `setNpcHealth` (reads `+0x54`) are named, so `unk54` is always initialised. Unnamed subtypes 0 and
  0x52 go only to `parseDatItemSubtypes1To5`, which reads `0x10`-`0x30` and `0x5C` (all non-zero and converted).
- Every path name offset (`+0x8C`, `+0x94` for 0x27, `+0x90` for 0x46) in every DAT resolves to a string, and every
  non-`-`/`+` name resolves to a DAT item (type 3, 6 or 7), so the `getLevelDatItemByName` results used without a
  NULL check (`npcGroundTroopUpdate` reads `item->kind`) are never NULL with the shipped data.
- `gMissionDifficulty` (difficulty index used as `[d + k]`) is `gGameSettings.unk02`. Its only non-zero writer
  is menu state 4 ("CHOOSE DIFFICULTY:", `menu_init_and_unlocks.c:159`); no code sets
  `D_menu_overlay_800CFF50` to 4 (callers of `menuOverlayInit` pass 1, 2, 3, 8, 9; the loop writes 0, 1, 2, 5,
  6, 8, 10, 11, 12). It is also zeroed at boot and set to 0 at `:176`, `:277`, `main_game_loop.c:120` and by
  `cutscene_player.c:192`. So d = 0 in retail, and all record sizes below are checked at d = 0.

### Findings

| ID | Status | Sender (file) | Handler | Offset / width read | What the sender does there | Reach | Evidence |
|---|---|---|---|---|---|---|---|
| P8-S1-1 | Possible (unreachable in retail) | `setupNpcUpdateFunctions` (`dat_npc_setup.c`) | `npcTurretUpdate` init callback `initNpcActorFromSpawnMessage`; `npcDebrisFieldUpdate` callback `npcInitChildLinkedToParent`; `npcGroundTroopUpdate` callback `applyCraftAnimDetailParamsB` | (b) Per-difficulty f32/s32 read at `base + 4*d`: turret `+0xBC+4d` (record ends at 0xC0 for subtypes 0x0D, 0x28, 0x41); debris field `+0xC8+4d` (0x21 ends at 0xCC); stormtrooper 0x3B `+0xB8+4d` (ends at 0xBC). At d >= 1 each reads the first bytes of the item name string as a float or count. (Shuttle 0x24/0x2C `attachDist` at `+0xE0+4d`, record end 0xE4, is the same pattern in a later message; not address-checked.) More generally these `[d + k]` windows overlap the next field inside the record for any d > 0 (turret turn rate `+0x9C+4d` reads 2000.0 from `+0xA0` at d = 1). | Record is file data; it simply ends there. | d is always 0 (see Method), so not reached. Same in the original. | `lwc1 $f0,188(vX)` at `0x800C7EE4`, `0x800C7F30`, `0x800C7F7C`, `0x800C7FC4` (turret, one per kind case); `lw v0,200(v0)` at `0x800D4F50`, `0x800D4F74`, `0x800D4F90` (debris); `lwc1 $f0,184(v0)` at `0x800E89B8` (troop). |
| P8-S1-2 | Possible (asset data) | `spawnSplineWalkerCraft` (`craft_npc_spawning.c`), called from `npcAtAtHandleDestruction` (`mission_overlay/npc_at_at.c:653`, `:655`, `:680`) | `splineWalkerCraftNpcHandler` -> `advanceNpcOnCurvedPath(NULL, NULL, args->unk0, ctx)` | The template is fully set, but `unk0` is a forwarded pointer that message 1 reads as a `BankingBasis` (`pos`, `fwd`, `up`, 0x00-0x23). The AT-AT passes `&tex`, a stack `UnkHmtTex30` filled only by `computeAttachPointTransform`, which writes nothing when the attach-point name is not found in the mesh. | Sender writes all of 0x00-0x0D; the pointee is set only if the lookup succeeds. | Every AT-AT death. Safe if `atat` has the two attach points (same names `spawnInheritedNpcVariantC` relies on, which section 4 already lists as "asset data not checked"). The other 10 callers pass an NPC frame (`Mat4x3` rows pos/fwd/up at 0) or `&player->posX`, all set. | Path reads `lwc1 28(s2)`, `20(s2)`, `32(s2)`, `16(s2)`, `12(s2)`, `0(s2)`, `24(s2)` at `0x8006BEF8`-`0x8006BF38`; the handler passes `lw a2,0(s2)` at `0x8006C44C`. |

No Confirmed finding of kind (a), (b), (c) in these files. One (c)-type mismatch exists but changes nothing:
`spawnSplineWalkerCraft` / `spawnStubMarkerNpc` store `s16` at `+0xC` / `+0x10` and the handlers read `u16`
(`lhu a2,12(s2)` at `0x8006C400`); the value is only used as `type & 0xF`, and every caller passes 12 (`0xC`) or a
small constant.

Guarded reads (kind d), judged safe:
- `applyCraftAnimDetailParamsB` (`npc_ground_troops.c`) reads `+0xAC`..`+0xB8` (past the 0xA8-byte records of
  rebel pilots 0x3C and civilians 0x3D) only under `lh v0,96(s0); bnez` at `0x800E899C`, i.e. `ctx->anim == 0`,
  which message 1 sets only for type 0x3B (record 0xBC bytes). Safe.
- All `case 1: case 8:` handlers branch on `self->unk14 & 0x20` (the parent-struct form of message 8).
  `setupNpcUpdateFunctions` passes flags 1, 2 or 4, or `((3 - detail) << 6 | 1) & 0xFFC1` for 0x14, so bit 0x20 is
  always clear and message 1 always takes the DAT-record path. Safe.
- `craftMountedAnimationNpcHandler` (type 6 subtype 0x10) reads `u16` at `src + refOff + 0xA6` only when
  `hasRef` (`+0xA4`) is set; in all 50 records `hasRef` is 0 or 1, `refOff` is 8, and with `hasRef = 1` the name
  starts at 0xB0, so the read (`+0xAE`) is inside the record. Safe.

### Checked, no problem

Record size = minimum name offset over all DATs (end of fixed fields). "Max read" is the highest byte message 1 and
its init callback read at d = 0.

| Sender | Handler | Object | Why it is fine |
|---|---|---|---|
| `setupNpcUpdateFunctions` case 20 | `updateDestructionDebrisNpc` | DAT 0x14, 0xA8 | Reads 0x10-0x30, 0x5C, 0x6C, 0x88-0xA7 (`variant`, `scaleOverride`, `unkA4` via `attachDebrisModelVariant`); `DebrisParams` is exactly 0xA8. |
| idem 12/18/19/41/67 | `npcTieVariantUpdate` (+ `npcRadarDishInit`) | DAT 0x0C/0x12/0x13/0x29/0x43, >= 0xE4 | Max read 0xDF (`+0xDC` in callback); `+0x8C` path name always valid. |
| idem 13/30/40/65/66 | `npcTurretUpdate` (+ `initNpcActorFromSpawnMessage`) | DAT 0x0D/0x1E/0x28/0x41/0x42, >= 0xC0 | Max read 0xBF at d = 0 (see P8-S1-1 for d > 0). |
| idem 14 | `npcProbeDriod` (+ `initNpcActorVariant`) | DAT 0x0E, 0xD0 | Max read 0xC7; path target is a type 7 sphere, reads its `+0x10`, `+0x1C` (record 0x28). |
| idem 15 | `npcAtAtUpdate` (+ `initActorFromSpawnTemplate`) | DAT 0x0F, >= 0xE8 | Max read 0xDB (`unkD8`). |
| idem 31 | `npcAtStUpdate` (+ `npcInitFromTemplate`) | DAT 0x1F, 0xE0 | Max read 0xD7. |
| idem 71 | `npcAtPtUpdate` (+ `initObjectAnimAndDetail`) | DAT 0x47, 0xDC | Max read 0xD7 (`unkB4[8]`). |
| idem 33 | `npcDebrisFieldUpdate` (+ `npcInitChildLinkedToParent`) | DAT 0x21, 0xCC | Max read 0xCB at d = 0; `meshName` converted (flags 0). |
| idem 36/44/72/77 | `npcShuttleUpdate` (+ `npcInitWithMotionParams`) | DAT 0x24/0x2C/0x4D (0xE4), 0x48 (0x104) | Max 0xDF for kinds 0/1, 0xFF for 0x48; raptor (kind 3) has no callback case. The type switch has no default but only these four subtypes are sent. |
| idem 37 | `npcTankDroidUpdate` (+ `npcInitSimpleModel`) | DAT 0x25, 0xD8 | Max read 0xD3. |
| idem 59/60/61/80 | `npcGroundTroopUpdate` (+ `applyCraftAnimDetailParamsB`) | DAT 0x3B (0xBC), 0x3C/0x3D (0xA8); 0x50 absent from all DATs | Unguarded max 0xA7; 0xAC-0xBB guarded (see above). |
| idem 39 | `npcWingmanUpdate` (+ `npcWingmanResetState`, `func_mission_overlay_800D7974`) | DAT 0x27, 0xE4 | Max read 0xDF; `+0x8F` (u8) and `+0x8C` (u32) are the same field, values 0-7. |
| idem 42 | `npcRadarDishUpdate` (+ `npcInitMinimalNoAnim`) | DAT 0x2A, 0xA8 | Max read 0xA7. |
| idem 43/45/46 | `npcGroundTransportUpdate` (+ `npcInitFullModel`) | DAT 0x2B/0x2D/0x2E, 0xE0 | Max read 0xDB. |
| idem 16 | `craftMountedAnimationNpcHandler` | DAT type 6 0x10, 0xAC/0xB0 | Reads pos, `+0xA4`, `+0xA8`, guarded `+0xAE`. |
| idem 25 | `datItemActorNpcHandler` | DAT type 7 0x19, 0x84 | Message 1 reads only `+0x10`-`+0x18`; later fields stop at `+0x83`. |
| idem 47/48/49/52/53 | `npcTrainCarUpdate` (+ `applyCraftAnimAndDetailParams`) | DAT 0x2F (0x140), 0x30 (0x124), 0x31 (0xD4), 0x34 (0xE0), 0x35 (0xD0) | Gun kinds 0/1 read to 0x117; kinds 2-4 read to 0xAB. |
| idem 50 | `npcShieldUpdate` | DAT 0x32, 0x84 | Reads pos and `+0x28`. |
| idem 51/54/68/75/79 | `func_mission_overlay_800E4070` | DAT 0x33/0x36/0x44/0x4B (0x74), 0x4F (0x8C) | Reads to 0x73 (`+0x70`); `meshName` non-zero and converted (flags 0). |
| idem 62, 64 | `npcWaterCraftUpdate` (+ `resetCraftInstanceMotionState`) | DAT 0x3E/0x40, 0xE0 | Max read 0xDB. |
| idem 55 | `npcWordDevastatorUpdate` (+ `npcSpawnInitTimedEffect`, `spawnDatDrivenAudioVisualEmitters`) | DAT 0x37, 0xF8 | Max read 0xF7 (`+0xF4` name offset); names resolve. |
| idem 70 | `tickCraftWithPhasedDestruction` (+ `initNpcHealthAndDetailFromChild`) | DAT 0x46, 0xB4 | Max read 0xB3 (`fB0`). |
| idem 74 | `func_main_80077AF0` (+ `initSpawnedNpcHealthAndDetail`) | DAT 0x4A, 0x98 | Max read 0x97. |
| idem 76 | `npcPowerUpUpdate` | DAT 0x4C, 0x90 | Max read 0x77. |
| idem 81/82/default | `parseDatItemSubtypes1To5` | DAT 0x00 (0x6C, unnamed), 0x52 (0x78, unnamed); in cinematic mode most subtypes rewritten to 0 | Reads 0x10-0x33 and `meshName` 0x5C; non-zero for 0/0x52, filled by `getAssetNameForNpcType` for rewritten items (raw `+0x5C` is 0 for every `flags & 2` subtype). |
| `setupCutsceneLevel` (`cutscene_player.c:520`) | `cutsceneActorNpcHandler` | NULL | Message 1 never reads `argp`. |
| `cutsceneActorNpcHandler` (`terrain_grid_raster.c:1124`) | `cinematicSplineWalkerNpcHandler` | NULL | Message 1 never reads `arg2` (first use is message 4). |
| `spawnSplineWalkerCraft` (`craft_npc_spawning.c:560`) | `splineWalkerCraftNpcHandler` | stack `{ptr, f32, f32, s16}`, 0x10 | Writes 0x00-0x0D; reads `+0x0` ptr, `+0x4`, `+0x8` f32, `+0xC` u16. Pointee: see P8-S1-2. |
| `spawnStubMarkerNpc` (`craft_npc_spawning.c:581`) | `stubNpcHandler` | stack `{f32 x4, s16}`, 0x18 | Writes 0x00-0x11; reads 0x0, 0x4, 0x8, 0xC, 0x10 (u16). Its own `params.v[9..11]` are unset but `advanceNpcOnCurvedPath` reads only `v[0..8]`. |
| `spawnHeavyMechSubEffect` (`heavy_mech_effects.c:351`) | `heavyMechSubEffectNpcHandler` | caller template, 0x30 | Handler reads `+0x0` u16, `+0x4` s32, `+0x8`-`+0x2F` f32 (`0x80079300`-`0x80079484`). `spawnHeavyMechSubEffect` writes 0x0/0x4; all 6 callers fill 0x08-0x2F, 5 through `spawnNpcWithRandomRotation` (writes `arg0[2..11]`) and `npc_at_st.c:1627` field by field plus `buildRandomCameraFacingOrientation` (arg5 = 1, arg3 = 5 branch writes `unk08[0..2]`). Only `pad02` is unset; never read. |
| `guided_effect_npcs.c:513` (homing projectile spawn) | `byteAnimatedDebrisNpcHandler` | stack `GuidedTrailTmpl`, 0x20 | Writes 0x00-0x10, 0x14, 0x18, 0x19, 0x1C; message 1 recurses into 0x1000, which reads flags `+0x10` (0x103 after the handler ORs in 3), pos, radius, `frames`, `frameStart`, `frameEnd`, `rate`. Pads 0x12, 0x1A never read. The handler writes `flags` back into the sender's stack copy; the sender resets it to 1 before reusing the struct. |

### Not resolved

None. Every handler is a direct symbol.

### Other observations (not message fields)

- Handlers that `rs_malloc` a fresh context in message 1 (`npcDebrisFieldUpdate`, `npcWaterCraftUpdate`) or reuse
  the slot context then read fields that only the `createAndInitObject` callback sets (`ctx->unkC9`, `unk50`,
  `unk54` in the debris field; `unkA0` in the water craft; `unk58` in ground troops; `unkD8` in the ground
  transport). The callback is skipped only if `allocObjectPoolNode` returns NULL (heap exhaustion), in which case
  these reads see uninitialised heap; several handlers would already dereference the NULL object. Same in the
  original.
- The scratch copies of the DAT files and the size scripts were not kept. Extracting the DAT files from the ROM
  (`docs/dat_files/`) and taking the minimum name offset per subtype gives the per-subtype record sizes again.

## Spawn messages, part 2: explosion, cue, effect and debris files

Scope: every `spawnNpcOfType` call in `src/main/explosion_effects.c` (12), `npc_cues_emitters.c` (11),
`textured_effect_npcs.c` (9), `debris_npcs.c` (7), `random_effect_npcs.c` (5), `npc_spawn_groups.c` (3): 47 sites.
`spawnRandomBurstNpcVariantWrapper` (npc_spawn_groups.c:782) passes its argument through, so its 9 senders inside
these files were audited as well (and the 8 outside them were skimmed, see the last section).
U1 and U2 (ISSUES.md section 8) are not repeated.

Background fact used below: `computeAttachPointTransform` (mesh_objects.c:926) writes **9 floats (0x24 bytes)**
(`transformVec3ByMat34` + two `rotateVec3ByMat3x3`), and nothing when the name is not found. Several senders pass a
0x30-byte frame buffer to it and then send all 0x30 bytes.

### Findings

| ID | Status | Sender (file) | Handler | Offset / width read | What the sender does there | Reach | Evidence |
|---|---|---|---|---|---|---|---|
| P8-S2-1 | Confirmed (c), no effect found | `spawnDatDrivenAudioVisualEmitters` (textured_effect_npcs.c:602) | `npcShieldGeneratorUpdate` msg 1 passes the message `sh` on as `createAndInitObject(..., npcSpawnInitMarkActive, sp)`; `createAndInitObject` treats it as `UnkObjectSpawnData` | `sh+0x14` and `sh+0x10`, s32, stored as `obj->unk19C` / `obj->unk1A0`, which are `s32 *` counters (`(*unk19C)--`, `(*unk1A0)++` in `initActorRenderDescriptorIfUninit`) | Those bytes are `sh.unk00[0x10..0x17]` = floats `out[4]`, `out[5]` (the "shld" attach point's second vector) written by `computeAttachPointTransform`. Float bits become "pointers". Non-NULL spawn also sets `obj->unk1A7 = 1` | Every shield generator spawned by a dat emitter. Not dereferenced: a scan of the whole ELF for `lw ...,412(`/`416(` finds only `initActorRenderDescriptorIfUninit` reading object +0x19C/+0x1A0 (0x800f1f50, 0x800f1f68, 0x800f1f80), and it is only ever called with each NPC's own `ctx->obj`, never the shield generator's `s->unk34`. Same in the original | `createAndInitObject` 0x800ec5f8 `lw v0,20(s3)`, 0x800ec600 `lw v0,16(s3)`; sender passes `s1`=msg as 5th arg at 0x800814b4 |
| P8-S2-2 | Confirmed (a), copied then overwritten: safe | four senders, see rows a-d | | | Row 3 (frame +0x24..0x2F) is never written, because `computeAttachPointTransform` fills only 0x24 bytes | Normal path for all four | see rows |
| P8-S2-2a | Confirmed, safe | `spawnDatDrivenAudioVisualEmitters` (textured_effect_npcs.c:568-588) | `attachedAudioVisualEmitterNpcHandler` msg 1 | copies spawn+0x04..+0x33 (0x30) into `obj` pos/fwd/up/vel; spawn+0x28..0x33 (`av.unk04[0x24..0x2F]`) unset | lookup writes av+0x04..0x27 only | `obj->vel` is zeroed right after the copy | copy loop 0x800801a8-0x800801cc; zero stores 0x800801dc-0x800801e4 |
| P8-S2-2b | Confirmed, safe | `spawnDatDrivenAudioVisualEmitters` (:602) | `npcShieldGeneratorUpdate` msg 1 | copies sh+0x00..0x2F into `s->tex`; sh+0x24..0x2F unset | lookup "shld" writes sh+0..0x23 | `s->tex.unk24` zeroed after the copy | copy 0x800813dc-0x800813f8 loop; zero 0x80081410-0x80081418 |
| P8-S2-2c | Confirmed, safe | `spawnNamedTexturedEmitterNpc` (:702, :706) | `npcVortexUpdate` msg 1 | copies v+0x00..0x2F into `s->tex`; v+0x24..0x2F unset | lookup "0N" writes v+0..0x23 | `s->tex.unk24` zeroed after the copy | copy 0x80081b68 loop; zero 0x80081b9c-0x80081ba4 |
| P8-S2-2d | Confirmed, safe | `spawnNamedTexturedEmitterNpc` (:726), `h.tex = v.tex` | `heavyAttachedAudioEmitterNpcHandler` msg 1 (still `INCLUDE_ASM`) | copies h+0x00..0x2F into `d->frame` (d+0x08..0x37); row 3 = d+0x2C..0x37 gets the unset h+0x24..0x2F | never set (copied from unset `v.tex.unk24`) | Msg 1 does not read row 3 (only rows 0-2 go through `transformVec3ByMat34`). The sender sends message 3 immediately after the spawn (line 728), whose `*(HaV3 *)d->frame[3] = ctx[3]` overwrites it before anything else runs. `npc->unk08 = d->frame` exposes the row in between, but nothing runs in between | copy loop 0x8007bc94-0x8007bcb8; msg 3 store 0x8007bec4-0x8007becc |
| P8-S2-3 | Confirmed (d), guarded: safe | every sender of `randomBurstNpcHandlerVariant`: `spawnRandomBurstNpc` (npc_spawn_groups.c:701) and the 9 wrapper senders in scope | `randomBurstNpcHandlerVariant` msg 1 `zmemcpy(s, arg, 0x80)`, then `spawnNpcFormationWithRandomOrientation` reads the copy (msg 4) | +0x60 (s32, child handler), +0x6E (u16, frame count); +0x76 and +0x7E are copied but never read | No sender here sets +0x60 except `tmpl.unk60 = twoPointPositionedNpcHandler` (textured:1451). +0x6E is set only by `spawnDirectionalDebrisBurst` (0x1400) and `spawnDestructionDebris` (0x1E00 / 0). `initNpcContextFromTransform` and `initCtxInl` set neither. `spawnRandomBurstNpc` stores no +0x60/+0x6E/+0x76/+0x7E (stores 0x800419a0-0x80041a84) | +0x60 is read only when `h7C & 0x40`; the only sender with 0x40 (0x41 at textured:1450) sets +0x60. +0x6E is read only when `b6C >= 2` and `h7C & 0x30`; the senders with 0x10 (0x1B, 0x19) set +0x6E, and `spawnDestructionDebris` clears 0x10 when it zeroes +0x6E | memcpy 0x80040480/0x80040484; guard `andi 0x40` 0x80040ee4, read `lw a0,96(s3)` 0x80040f18; guards `lbu 108` 0x80040f70-74 and `andi 0x30` 0x80040f90, read `lhu 110(s3)` 0x80040f9c |
| P8-S2-4 | Confirmed (d), guarded: safe | `spawnNpcChildForActivePlayerCell` (debris_npcs.c:1520) | `multiEventTemplateNpcHandler` | Not a message byte: `data->offset` (heap, data+0x28) is copied from `*tmpl.unk10` only if `unk10 != NULL`, and this sender always passes NULL, so it stays as `rs_malloc` left it. msg 4 reads it | `tmpl.unk08` (copied to data+0xC) comes from `computeNamedAttachPointTransform(..., name, idx, &tmpl.unk08, ...)` | Read only when data+0xC < 0. With a non-NULL name, a successful lookup stores `count >= 0`; msg 4 calls it with name NULL, which does not write it. All 28 entries of the six non-empty `CraftAnimList` tables (`D_mission_overlay_801097BC`, `...986C`, `...98DC`, `...996C`, `...9A40`, `...9AAC`; two lists are empty) have non-NULL name pointers (dumped from the ELF), so the unset `offset` is never used. If a name were NULL, `computeNamedAttachPointTransform` would read the unset `tmpl.unk08` as a skip count and leave it unset: not reachable with the shipped tables | conditional copy 0x8007024c-0x8007026c; guard `lw v0,12(s1)` / `bltz` 0x80070550-0x80070554; read `addiu a1,s1,40` 0x800705f0 |
| P8-S2-5 | Confirmed (c), value unchanged | `spawnWaterSprayNpc`, `spawnWaterSprayDebrisAndBurst`, `spawnWaterSprayInline`, `spawnColoredWaterSprayInline` (explosion_effects.c) | `npcWaterSprayUpdate` | type read as u8 at +0x1F | written as s16/u16 at +0x1E with values 0..3 (big-endian low byte = value) | normal path | `lbu v0,31(s0)` 0x80072fe8 |
| P8-S2-5b | Confirmed (c), value unchanged | `dispatchCueByCategory` (npc_cues_emitters.c:1066/1069) | `sprayEffectEmitterNpcHandler` | kind read as u8 at +0x17 | `tmpl.type` is s32 at +0x14, values 8/9 | normal path | `lbu v0,23(s1)` 0x8005dd28 |
| P8-S2-6 | Possible | `spawnDatDrivenAudioVisualEmitters` ("shld", :601), `spawnNamedTexturedEmitterNpc` ("01".."04", :696) | `npcShieldGeneratorUpdate`, `npcVortexUpdate`, `heavyAttachedAudioEmitterNpcHandler` | the whole frame (+0x00..0x23) | `computeAttachPointTransform`'s return value is ignored; if the name is missing from the model's attach-point list, `sh.unk00` / `v.tex` stay unset (first iteration) or keep the previous vortex's frame, and are sent as the NPC's position and axes. P8-S2-1's "pointers" would then be unset stack words | Depends on HOB asset data, not checked. (The `av` loop in the same function cannot miss: its names come from the same list via `readFirstAttachPoint`.) | C: textured_effect_npcs.c:601, :696 |

Handlers that write into the sender's stack message (no reader afterwards, recorded for completeness):
`byteAnimatedDebrisNpcHandler` msg 1 does `arg->flags |= 3`; `npcDebris1Update` negates `arg->unk10`;
`audioCueDispatcherNpcHandler` does `t->type &= 0x1F` and, on Taloraan, `t->unk1A = 0`. None of the senders reads the
message again.

### Checked, no problem

Offsets are message offsets. "all set" means every byte the handler's message-1 path reads is written by the sender.

| Site | Sender | Handler | Message struct | Why it is fine |
|---|---|---|---|---|
| explosion_effects.c:768 | `spawnColoredWaterSprayInline` (from `explosionEffectNpcHandler` msg 3) | `npcWaterSprayUpdate` | `UnkWaterSprayTemplate3` (0x2C) | Type 3 reads +0x00 (-> `unk20`, 3 floats set), +0x04, +0x08 colour, +0x0C, +0x10, +0x18, +0x1C, +0x1F: all set. +0x14 unread |
| explosion_effects.c:906 | `triggerDistanceScaledExplosion` | `explosionEffectNpcHandler` | `UnkExplosionTemplate` | Reads pos, color0, color1, scale (+0..+0xC): all set (scale each iteration) |
| explosion_effects.c:932 | `spawnWaterSprayInline` (type 1, from `triggerObjectDestructionEffects`) | `npcWaterSprayUpdate` | `UnkWaterSprayTemplate2` | Type 1 reads +0x00, +0x04, +0x0C, +0x10, +0x1C, +0x1F: set. +0x08 (colour) is read only for type 3 |
| explosion_effects.c:1279 | `spawnScaledOrientedEffectTriple` | `byteAnimatedDebrisNpcHandler` (grid_cell_mesh.c) | `UnkDebrisTemplate` | flags 0x300 (+3): reads pos, radius, +0x14 frames, +0x18, +0x19, +0x1C: all set; +0x12 unread |
| explosion_effects.c:1708 | `npcPowerGeneratorHandleDestruction` | `explosionEffectNpcHandler` | `UnkExplosionTemplate` | `tpos[1]` set before the loop, `tpos[0]`/`[2]` and scale set in it before each spawn |
| explosion_effects.c:1978 | `spawnGatedDistanceEffectPair` | `npcWakeUpdate` | `UnkTrailTemplate` (0x30) | Reads +0x00 (0x30 frame), +0x04, +0x08, +0x0C, +0x10..+0x28, +0x2C: all 12 fields set on both colour branches |
| explosion_effects.c:2009 | `spawnGatedDistanceEffectPair` | `explosionEffectNpcHandler` | `UnkExplosionTemplate` | As :906 |
| explosion_effects.c:2035 | `spawnRandomParticleWithParent` | `randomParticleWithParentNpcHandler` | `UnkParentParticleTemplate` | Reads +0x00, +0x04 f32, +0x08 u16 (written s16, same bits): set |
| explosion_effects.c:2080 | `spawnEffectNpcWithRampedScaleInline` (both wrappers) | `heavyRandomBurstNpcHandler` | `UnkBurstTemplate` | Reads +0x00..+0x20 (9 words): all set; +0x24 unread |
| explosion_effects.c:2123 | `spawnWaterSprayNpc` | `npcWaterSprayUpdate` | `UnkWaterSprayTemplate` | Type 0 reads +0x00, +0x1C, +0x1F (from `unk1E = 0`): set; the pad bytes are type 1-3 fields |
| explosion_effects.c:2145 | `spawnWaterSprayDebrisAndBurst` | `npcWaterSprayUpdate` | `UnkWaterSprayTemplate2` | Type 2 reads +0x00, +0x04, +0x0C, +0x10, +0x18, +0x1C, +0x1F: set; +0x08 type 3 only |
| explosion_effects.c:2172 | `spawnSpeedGatedTrailEffect` | `npcWakeUpdate` | `UnkTrailTemplate` | All 12 fields set (+0x0C = 0) |
| npc_cues_emitters.c:392 | `audioCueDispatcherNpcHandler` msg 1 | `byteAnimatedDebrisNpcHandler` | `UnkByteDebrisTemplate` | flags 0x100 (+3): pos, radius, +0x14, +0x18, +0x19, +0x1C set |
| npc_cues_emitters.c:1058, :1063 | `dispatchCueByCategory` (types 11; 10/13/14) | `guidedEffectNpcHandler` (guided_effect_npcs.c) | `CueSpawnTmpl` = `GuidedSpawnTmpl` | Reads scale (+0..8), frame +0x0C, speed +0x10, type +0x14, owner +0x18, amount +0x1C: every switch arm sets amount and scale; the rest set before the switch. `D_main_8009ED00[10,11,13,14]` are non-NULL |
| npc_cues_emitters.c:1066, :1069 | `dispatchCueByCategory` (9, 8) | `sprayEffectEmitterNpcHandler` | `CueSpawnTmpl` read as `SprayInitMsg` | Reads +0x00, +0x0C (frame pos and +0x24 vel), +0x17 (see P8-S2-5b), +0x18, +0x1C: set |
| npc_cues_emitters.c:1072, :1076, :1079, :1087 | `dispatchCueByCategory` (12; 4/5; 1; default) | `audioCueDispatcherNpcHandler` | `CueSpawnTmpl` | Reads +0x14, +0x18, +0x0C (0x30 frame), +0x10, scale, +0x1C, +0x1A: all set on every path (case 12 goes to `common`) |
| npc_cues_emitters.c:1216 | `spawnByteAnimDebrisDefault` | `byteAnimatedDebrisNpcHandler` | `UnkByteDebrisTemplate` | flags 0x300: all read fields set |
| npc_cues_emitters.c:1231 | `spawnByteAnimDebrisWithParam` | `byteAnimatedDebrisNpcHandler` | `UnkByteDebrisTemplate` | As above |
| textured_effect_npcs.c:568-588 (5) | `spawnDatDrivenAudioVisualEmitters` | `attachedAudioVisualEmitterNpcHandler` | `AVEmitterSpawn_7CEA0` | Reads +0x00, +0x04..+0x33 (see P8-S2-2a), +0x34, +0x38, +0x3A (0..4): set |
| textured_effect_npcs.c:602 | `spawnDatDrivenAudioVisualEmitters` | `npcShieldGeneratorUpdate` (+ `createAndInitObject`, `npcSpawnInitMarkActive`) | `ShieldSpawn_7CEA0` (0x48) | +0x30 f32, +0x44 u16 set; `setNpcHealth` reads `sh+0x34` as `s32[gMissionDifficulty]`, the 0x10 bytes copied from `unkBC` (in range for an index of 0..3); see P8-S2-1, -2b |
| textured_effect_npcs.c:702, :706 | `spawnNamedTexturedEmitterNpc` | `npcVortexUpdate` | `VortexSpawn_7CEA0` | scale, parent, idx set; `src` is U2 (section 8); row 3 is P8-S2-2c. Its nested `spawnWaterSprayNpc` passes a fully set `spray[3]` |
| textured_effect_npcs.c:726 | `spawnNamedTexturedEmitterNpc` | `heavyAttachedAudioEmitterNpcHandler` (shield_ripple_npcs.c) | `HeavyEmitterSpawn_7CEA0` | scale (+0x30), ctx (+0x3C), name (+0x40) set; row 3 is P8-S2-2d |
| debris_npcs.c:1333 | `spawnDebris1Npc` | `npcDebris1Update` | `UnkDebris1Template` | Reads +0x00, +0x04 (pointers), +0x08, +0x0C, +0x10: set. Its nested `spawnDestructionDebris` passes `self->unk08` = state (non-NULL), so `initNpcContextFromTransform` takes the `tf` path |
| debris_npcs.c:1388 | `spawnOrientedEffectIfBudgetOk` | `orientedNpcHandler` | `UnkOrientedNpcTemplate` | +0x00 frame (pos, side, up, scale: all 0x30 set), +0x04 colour (NULL-checked), +0x08 flags, +0x0C..+0x14 set |
| debris_npcs.c:1420 | `spawnOrientedEffectIfBudgetOkAlt` | `orientedNpcHandler` | same | All set |
| debris_npcs.c:1452 | `spawnOrientedNpc` | `orientedNpcHandler` | same | All set; flags&0xFF is 0..3 at every caller, within the 4-entry `D_main_800A0A90` |
| debris_npcs.c:1466 | `gameStateByteGatedNpcHelper` | `orientedNpcHandler` | same | All 6 fields set; frame is the caller's |
| debris_npcs.c:1493 | `spawnMultiEventNpcWrapper` | `multiEventTemplateNpcHandler` | `UnkMultiEventTemplate` | U1, section 8. Its only caller (`guidedEffectNpcHandler`) passes a set `vec`, so `data->offset` is written |
| debris_npcs.c:1520 | `spawnNpcChildForActivePlayerCell` | `multiEventTemplateNpcHandler` | `UnkMultiEventTemplate` | +0x00, +0x02, +0x04, +0x08 (via the lookup), +0x0C, +0x10 (NULL), +0x14, +0x18, +0x19 set; see P8-S2-4 |
| random_effect_npcs.c:369 | `spawnRandomScaleEffectDefault` | `randomlyScaledEffectNpcHandler` | `UnkScaledEffectTemplate` | Reads +0x00, +0x08: set |
| random_effect_npcs.c:378 | `spawnNpcType0xAFromTemplate` | `randomlyScaledEffectNpcHandler` | same | Reads +0x00, +0x08: set |
| random_effect_npcs.c:399 | `spawnRandomScaleColoredEffectAltVariant` | `randomlyScaledColoredEffectNpcHandler` | `UnkColoredEffectTemplateF` | Reads +0x00, +0x04 (NULL), +0x08, +0x0C, +0x10: set |
| random_effect_npcs.c:419 | `spawnRandomScaleColoredEffectFromCaller` | `randomlyScaledColoredEffectNpcHandler` | `UnkColoredEffectTemplate` | All set |
| random_effect_npcs.c:437 | `spawnMinimalRandomNpc` | `minimalRandomNpcHandler` | `UnkMinimalRandomTemplate` | Reads +0x00, +0x04, +0x08 (colour, not NULL-checked; every caller passes a table): set |
| npc_spawn_groups.c:341 | `spawnNpcFormationWithRandomOrientation` (burst msg 4) | `*(npc_update *)(d+0x60)`: only ever `twoPointPositionedNpcHandler` (the one 0x40 sender) | `s32 sp50[4]` = {burst, particle, 0, 0} | Handler msg 1 reads burst +0x04..+0x0C, +0x70, +0x72 and particle +0x04..+0x0C, +0x1C: all set before the call (particle +0x1C at :334) |
| npc_spawn_groups.c:701 | `spawnRandomBurstNpc` | `randomBurstNpcHandlerVariant` | `NpcCtxInit` (0x80) | h7C = 3, b6C = 6: +0x60 / +0x6E not read (P8-S2-3); all other read fields set by `initCtxInl` and the sender |
| npc_spawn_groups.c:782 | `spawnRandomBurstNpcVariantWrapper`, senders in scope | `randomBurstNpcHandlerVariant` | 0x80 burst template | explosion_effects.c:496 (h7C 3, b6C 2), :550 (3, 1), :604 (0x1B, 0x14, +0x6E set), :681 (0xB, 1), :1785 (3, 1); debris_npcs.c:107 (`initNpcContextFromTransform` tf path; 0x19 with +0x6E, or 0x09); textured_effect_npcs.c:1090 (1, 1), :1452 (0x41, +0x60 set), :1493 (1, 1). Every other read field (+0x00..+0x5C, +0x64..+0x6D, +0x70..+0x7C) is set by each |

### Not resolved / out of scope

- Senders of `spawnRandomBurstNpcVariantWrapper` outside the six files (skimmed only): `cutscene_player.c:2882/2889/2891`,
  `npc_at_at.c:769`, `npc_train_car.c:1171-1181`, `npc_wingman.c:506/532/557`. None sets 0x40; the 0x10 cases set
  +0x6E; `m`/`arg0` passed to `initNpcContextFromTransform` are non-NULL there, so no finding, but they are not in
  the table above.
- P8-S2-6 depends on HOB attach-point data ("shld", "01".."04") that was not checked.
- `audioCueDispatcherNpcHandler` indexes `D_main_bss_801395E0[type]` whose entries 7, 8, 9 are NULL (no weapon
  name). Type 7 would reach it through `dispatchCueByCategory`'s default arm. That is a callers-of-`dispatchCueByCategory`
  question (not a message-field one) and was not traced.
- `slotDispatcherInner` (which gives non-1/4/5 cue NPCs their `self->unk04`) was not read.

## Spawn messages, part 3: mission_overlay

Scope: every `spawnNpcOfType` call in `src/mission_overlay/`, plus any direct `slotDispatcherIter(..., 1, ...)`.
Method: C read for sender and handler message-1 path, then checked against `build/tyler.elf` disassembly
(objdump by symbol). A disassembly sweep of `.mission_overlay` finds exactly **25** `jal spawnNpcOfType`
sites (18 in the nine player craft handlers, 4 in `choosePlayerCraftAssets`, 1 each in
`func_mission_overlay_800FA250` (the `initMission`-like function at mission_flow.c:126), `spawnHudNpc` and
`npcWingmanUpdate`). No mission_overlay code calls `slotDispatcherIter` with message 1: every C call site passes a constant
3, 4, 5, 6, 9, 10, 11, 12 or 14.

Background used below (src/main/npc_slots.c, `spawnNpcOfType` at 0x8003FFEC): the handler gets `arg`
unchanged in `a2` (0x80040114 `move a2,s4`). `self->unk04` is zeroed (0x800400B0), then `slotDispatcherInner`
gives it a pool block unless flag 4 is set: flag 1 = 0x80-byte block, flag 2 = 0x100-byte block, flag 4 = none
(the handler must `rs_malloc` its own).

### Findings

| ID | Status | Sender (file) | Handler | Offset/width read | What the sender does there | Reach | Evidence |
|---|---|---|---|---|---|---|---|
| P8-S3-1 | Possible | `npcWingmanUpdate` (npc_wingman.c:842-844) | `attached3DSoundEmitterNpcHandler` (attached_sound_emitter.c) | +2 u16 `descIdx`, used unchecked as an index into `D_mission_overlay_80109B00` (0x1B0 bytes = 18 entries of 0x18) | Sets it to `s0->type + 9`, where `type` is the u8 `rec[0x8F]` of the level .dat wingman record (low byte of the u32 at `rec+0x8C` that also selects the mesh name). Both message bytes are written, so this is not an unset read; it is an unbounded index. Types 0..8 give 9..17, in range; type >= 9 would read a descriptor past the table end (vol, f4, f8, b2, b3 at 800BF5AC..800BF5D0, and min/max/range/falloff in message 3). | Data-dependent. The code only names types 0..7 (name switch with default, ctx switch 0..7), so shipped data is very likely in range; level .dat records were not checked. Same in the original. | Sender: 0x800D972C `lbu v0,93(s0)`, 0x800D9734 `addiu v0,v0,9`, 0x800D973C `sh v0,42(sp)`. Handler: 0x800BF510 `lhu v0,2(a2)`, 0x800BF520..0x800BF534 index * 0x18 + 0x80109B00, no bound. |

No Confirmed findings. No read of an unset byte, no read past a sender's object, and no width disagreement
that changes a value was found at any of the 25 sites.

### Checked, no problem

| Sender | Handler | Arg object | Why fine |
|---|---|---|---|
| `playerXwingUpdate` msg 1 (player_xwing.c:458-460) | `attached3DSoundEmitterNpcHandler` | `u16 args[2]` at sp+16 (4 bytes) | Sender writes both halves (0x800B55FC `sh 16(sp)` = `self->unk16`, 0x800B560C `sh 18(sp)` = `p->unk0B4`); handler msg 1 reads only `lhu 0(a2)` (0x800BF504) and `lhu 2(a2)` (0x800BF510). `unk0B4` was stored as 0 by `playerXwingInit`, called before. Index 0 of the 18-entry table. |
| `playerYwingUpdate` (player_ywing.c:373-375) | same | `u16 args[2]` sp+16 | Same shape (0x800B8668 / 0x800B8678); `unk0B4` = 1 from `playerYwingInit`. |
| `playerAwingUpdate` (player_awing.c:552-554) | same | `u16 args[2]` sp+16 | Same shape (0x800B7330 / 0x800B7340); `unk0B4` = 2. |
| `playerVwingUpdate` (player_vwing.c:513-515) | same | `u16 args[2]` sp+16 | Same shape (0x800BA148 / 0x800BA158); `unk0B4` = 3. Handler's `descIdx == 3` vol override is intended for this craft. |
| `playerSnowSpeederUpdate` (player_snow_speeder.c:644-646) | same | `buf.args` (union with `f32 xf[12]`) at sp+24 | Same shape (0x800AD088 `sh 24(sp)`, 0x800AD098 `sh 26(sp)`); union only shares stack with message 3. `unk0B4` = 4. |
| `playerFalconUpdate` (player_falcon.c:461-463) | same | `u16 args[2]` sp+16 | Same shape (0x800BB9F8 / 0x800BBA08); `unk0B4` = 5. |
| `playerTieInterceptorUpdate` (player_tie_interceptor.c:321-323) | same | `u16 args[2]` sp+16 | Same shape (0x800BC9D8 / 0x800BC9E8); `unk0B4` = 6. |
| `playerT16Update` (player_t16.c:262-264) | same | `u16 args[2]` sp+16 | Same shape (0x800BD6F8 / 0x800BD708); `unk0B4` = 7. |
| `playerNabooStarfighterUpdate` (player_naboo_starfighter.c:329-331) | same | `u16 args[2]` sp+16 | Same shape (0x800BE99C / 0x800BE9AC); `unk0B4` = 8 (table index 8, in range). |
| All nine craft handlers, second spawn (e.g. player_xwing.c:461) | `attachedMeshOverlayNpcHandler` (src/main/resource_tracking.c:326) | `&self->unk16`, a u16 inside the live NPC struct | Handler msg 1 reads only `lhu 0(a2)` (0x800542D4), 2 bytes, matching the u16 field; it then works from its own copy. a1 = `addiu a1,s3,22` (e.g. 0x800B5618). |
| `npcWingmanUpdate` msg 1 (npc_wingman.c:842-844) | `attached3DSoundEmitterNpcHandler` | `WmSpawn {u16 slot; s16 kind}` at sp+40 | Both halves written (0x800D9728 `sh 40(sp)`, 0x800D973C `sh 42(sp)`). `kind` is s16 in the sender and u16 in the handler; the value is `u8 + 9`, always positive, so the bits agree. Index range: see P8-S3-1. |
| `choosePlayerCraftAssets` (mission_flow.c:792) | `playerCraftUpdateFunctions[vehicleId]` (table at 0x8010B3C4, 9 entries: X-wing, Y-wing, A-wing, V-wing, snowspeeder, Falcon, TIE interceptor, T-16, Naboo) | `f32 pos[8]` at sp+96; only `pos[0] = (f32)i` written (0x800FB910 `swc1 $f0,96(sp)`) | Every handler's msg 1 reads only the f32 at +0 (all nine disassemblies: `lwc1 0(s2)` three times and `lwc1 0(s5)` once, e.g. X-wing 0x800B54C8, 0x800B551C, 0x800B5558, 0x800B5578); `pos[1..7]` are never read. `vehicleId` comes from `crafts[]` = `gGameSettings.vehicleId`; bounding of that index is not a message issue. |
| `choosePlayerCraftAssets` (mission_flow.c:797) | `hangarVehicleDisplayNpcHandler` (hangar_display_npc.c:235) | same `pos`, `pos[0] = i` | Msg 1 reads only `lwc1 0(s0)` (0x800C6920); `s0` is reloaded with a constant at 0x800C6924, so no further arg read. |
| `choosePlayerCraftAssets` level 0x14 path (mission_flow.c:772) | `playerAtStUpdate` (npc_at_st.c:1480) | `pos`, `pos[0] = 0.0f` (0x800FB798 `sw zero,96(sp)`) | Msg 1 body (0x800D2294..0x800D25F4) never reads the saved arg register `s5`; first use is 0x800D2628, in another case. Flag 2 gives `self->unk04` a 0x100 pool block, which msg 1 uses as `pl`. |
| `choosePlayerCraftAssets` level 0x14 path (mission_flow.c:775) | `hangarVehicleDisplayNpcHandler` | `pos`, `pos[0] = 0.0f` | As above: reads only the f32 at +0, which is set. |
| `func_mission_overlay_800FA250` (mission_flow.c:209) | `cutsceneActorNpcHandler` (src/main/terrain_grid_raster.c:1074) | NULL | Msg 1 does not read the arg: `s1 = a2` at 0x80044774 is overwritten (0x8004478C) before any use in the msg-1 path; the arg is used only in message 4. |
| `spawnHudNpc` (hud_and_pause_menu.c:1715) | `handleHUD` (hud_and_pause_menu.c:442) | NULL | Msg 1 (0x800C00F8) overwrites `a0` (the copy of the arg made at 0x800C00D8) right away with the malloc size; the arg is used only in messages 3/5 and later. |

Side note (not an arg read, not counted): `attached3DSoundEmitterNpcHandler` loads `c->desc` (`lw s3,76(s1)`,
0x800BF4CC) before the switch, so on message 1 it reads a stale word from a recycled 0x80 pool block. The value is
overwritten at 0x800BF53C before any use, so it has no effect.

### Could not resolve

- **P8-S3-1 range**: whether any level .dat wingman record has `rec[0x8F] >= 9`. That needs the level data files,
  which were not parsed.
- Nothing else. Every handler at the 25 sites was resolved: the craft table entries were read from
  `asm/data/mission_overlay/mission_flow.data.s`, and the rest are direct symbols. The spawn wrappers that
  mission_overlay calls in main (`spawnOrientedNpc`, `spawnRandomBurstNpcVariantWrapper`,
  `spawnInheritedNpcVariantA/C`, `spawnNpcChildForActivePlayerCell` and others) build their messages in main and
  belong to parts 1 and 2. The nested NULL spawn of `cinematicSplineWalkerNpcHandler` inside
  `cutsceneActorNpcHandler` is also main code.
