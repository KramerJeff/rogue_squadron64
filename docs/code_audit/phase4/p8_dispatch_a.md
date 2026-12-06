# P8 audit A: dispatched messages, kinds 1-6 and 8

Scope: every `slotDispatcherIter` (0x8003E8DC) call with kind 1, 2, 3, 4, 5, 6 or 8, plus forwarding calls.
The ELF has 144 `jal slotDispatcherIter`. Every one loads a constant into a1, and every one is in a C function
(no INCLUDE_ASM function calls it). The only other direct `update_func` call is kind 2 in destroyNpcSlotByIndex.
Kind 7 (P1) and the known section 4 and section 8 items are not repeated here.

Walk model (src/main/npc_slots.c:140-174): the walk follows next_idx from the given slot and stops when a
handler returns 0. An NPC's own slot (`ctx->unk16`, from allocateNpcSlot or findFreeNpcSlotByKey) is a standalone
head with prev/next = 0xFFFF. Handlers join category lists through `popNpcSlotFromTail(D_main_bss_80139560[k], self)`.
So a send to an own slot (or to a private head such as `s->targetChain` or `s->slot`) reaches exactly one handler.
A send to a category head reaches every handler registered in that category.

Category heads used below: [3]=80139566, [4]=80139568, [10], [11]=80139576, [14]=8013957C (collision list, also
searched by hit queries and by cutscene name lookup), [26]=80139594, [27]=80139596, [28]=80139598, [30]=8013959C,
[31]=8013959E.

---

## Kind 1: init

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

## Kind 2: destroy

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

## Kind 3: per-frame tick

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

## Kind 4: render / camera pass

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

## Kind 5: hit / damage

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

## Kind 6: ownership query / reply request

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

## Kind 8: DAT spawn parameters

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

## Findings

| ID | Status | Kind | Sender | Receiver | Offset/width | Problem | Reach | Evidence |
|---|---|---|---|---|---|---|---|---|
| P8-D1-1 | Confirmed | 6 | spawnNpcAnchoredEffectSlot (scripted_actor_effects.c ~2800) | npcProbeDriod case 6 (npc_probe_droid.c `m6[2] = 1;`) | +2, u8 write | The sender's object is a 2-byte `u16 ev6`. Whenever the probe replies, it stores a byte at +2, past the end of the object. In the binary this lands in frame padding at sp+0x2A, so there is no visible effect; in C it is an out-of-object write. The same write happens for the other u16-only senders (falling object, shuttle, wingman x2, tie variant). | Reached when the NPC found on [14] is a probe droid (probes register in [14] via b+0x1C). Data-dependent: needs a probe to collide with or anchor such an object. The steering sender is fine (it supplies the flag). | Sender: `lhu v0,408(s2)` 0x800F9DD8, `addiu a2,sp,40` 0x800F9DDC, `jal slotDispatcherIter` 0x800F9DE0, `sh v0,40(sp)` (delay slot) 0x800F9DE4; nothing else is stored at sp+0x2A. Receiver: reply `jal` 0x800CB8C0, then `sb v0,2(s3)` in the delay slot of `j` at 0x800CB8D0 (s3 = arg). |
| P8-D1-2 | Confirmed | 5 | findNpcInScaledBoxRegion (+ExcludingPair) and the inline copies in audioCueDispatcherNpcHandler / sprayEffectEmitterNpcHandler (npc_cues_emitters.c 264, 1144, 1173) | every kind-5 hit reader: pos users, AtAt part name, func_main_80077AF0 coil index, npcWordDevastator partHealth | hit +0x00..+0x27 | The search passes the caller's `&hit` to findSegmentObjectSphereHit for every candidate. A later, worse candidate still overwrites `*out`, even though `found`/best is not updated. The kind-5 message then sends `found` a hit that may describe another NPC's part. Pg reads `name[7]-'1'` as a coilHealth index with no range check, so a foreign part name can index out of bounds. The audioCue dist phase test also uses the overwritten hit. The original game does the same. | Any frame where two or more [14] NPCs intersect the segment and a later one is farther. Likely in normal play. | 0x8005EA2C `jal findSegmentObjectSphereHit` with `move a3,s5` (out = the caller's hit) in the delay slot at 0x8005EA30; the best compare `lwc1 $f0,24(s5)` at 0x8005EA3C reads the already-overwritten out. |
| P8-D1-3 | Possible | 4 | computeNpcGroupCentroidAndCull (npc_spawn_groups.c 520-526) via randomBurstNpcHandlerVariant case 2 | twoPointPositionedNpcHandler (`*st[3]`) | st +0x0C, pointer deref | The kind-2 caller passes arg4 = NULL, so a kind 4 send would hand the particle handler a NULL that it dereferences. | Probably unreachable: dt = 10000 culls the group before the send. | Source only. Not verified in the binary because the path is dead. |
| P8-D1-4 | Possible | 5 | cutscene debris (cutscene_player.c 2108-2280) | b_* receivers on [14] | msg +0x0C (s32) | CutsceneDebrisMsg.unk0C is never written. No receiver of these names reads it, so it is harmless. The fake hit's part is a `char*` (NULL for b_fac_hi), which matches the receivers' char* view. | Cutscenes with those objects | Source only |

## Unresolved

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
