# P8 audit, part B: `slotDispatcherIter` messages of kind 9 and above

Read-only audit at branch `claude/code-audit-2` (build byte-identical; addresses are from `build/tyler.elf`).
Scope: every `slotDispatcherIter` call whose message kind is a constant above 8.

## How a send reaches handlers

- `slotDispatcherIter(slot, msg, arg)` walks `gNpcSlotList` from `slot` along `next_idx` and calls each entry's
  `unk00->update_func(ctx, msg, arg)`. It stops early when a handler returns 0. Every handler in scope returns 1, so
  a walk only stops at the end of the chain.
- An NPC's own slot (`ctx->unk16`, from `allocateNpcSlot`) is a chain of one. Nothing links after it: every
  `popNpcSlotFromTail(X, ...)` in `src/` uses a category anchor (`D_main_bss_80139560[k]`, `8013957C`,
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

## Kind 9: "set / event" message

**Contract.** The message is a struct of 0x1C bytes or more, with a u8 sub-kind at **0x18**. Words 0x00-0x17 carry
data that depends on the sub-kind. Senders write only the fields their sub-kind uses. Each receiver switches on
byte 0x18 and reads only that sub-kind's fields. Two receivers, the turret and the destruction debris, also fall
through into another case (findings D2-1 and D2-2).

### Sub-kind contracts (what senders write and receivers read)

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

### Senders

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

### Receivers (case 9)

AT-AT, AT-PT, AT-ST, debris field, ground transport, ground troop, shuttle, tank droid, TIE variant, train car,
turret, vortex, water craft, wingman, World Devastator (`npcWordDevastatorUpdate`), snow speeder (both switches),
phased destruction, destruction debris (`updateDestructionDebrisNpc`). The offsets read are in the sub-kind table.
All end in `break`/`return` except:
- **`npcTurretUpdate`**: case 9 falls into case 7 (`dispatchSlotAction5IfActive(self, arg2)`). See D2-1.
- **`updateDestructionDebrisNpc`**: case 9 falls into case 11, which writes into `arg`. See D2-2.

Cross-check result: for every sender/receiver pair that can actually meet, each receiver reads only bytes its
sub-kind's senders write. The exceptions are the two fall-throughs.

---

## Kind 10 (0xA): "set parameter" for projectile / cue NPCs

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

## Kind 11 (0xB): "what type are you" query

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

## Kind 12 (0xC): reset / respawn, no payload

**Contract.** `arg` is NULL at all 4 sites: debris_npcs.c:1532 (`sendSlotActionTwelve`), hud_and_pause_menu.c:1719
(HUD slot), mission_flow.c:872 (player slot), npc_mounted_animation.c:346 (anchor `8013959C`, mounted-animation NPCs).
No receiver reads `arg`: `craftMountedAnimationNpcHandler` (falls into case 2, which is empty), `handleHUD`,
`multiEventTemplateNpcHandler`, the nine `player*Update` and `playerAtStUpdate`.
`playerSnowSpeederUpdate` handles 12 the same way. No finding.

## Kind 14 (0xE): draw a heavy-mech sub-effect

**Contract.** `arg` is the sender's own message-4 draw argument: a pointer whose first word is the render context,
whose first word is a list head. Or `arg` is NULL, which only refreshes the transform. Senders:
explosion_effects.c:2555, textured_effect_npcs.c:1846 and npc_at_st.c:1684 (each inside its own case 4, passing
`arg2`), and heavy_mech_effects.c:137 (self, NULL). Every target id comes from `spawnHeavyMechSubEffect`.
The only receiver, `heavyMechSubEffectNpcHandler`, NULL-checks `arg` (`beqz s5` at 0x80079914) before
`lw 0(s5)` at 0x80079954. No finding.

## Kind 15 (0xF): heavy-mech part landed

**Contract.** `HmMsg {u16 id; u16 pad; f32 pos[3]}` (0x10 bytes; pad unset and never read). The receiver may write
`id = 0xFFFF` to stop the effect. Sender: heavy_mech_effects.c:172, to the parent through a private link anchor.
Receivers: `func_main_80077AF0` (`PgDebrisMsg`: u16@0, pos@4; writes @0), `npcWordDevastatorUpdate`
(`WdPartDoneMsg`: u16@0, pos@4; does not write) and `playerAtStUpdate` (writes u16@0). No finding.

## Kind 0x1000: two unrelated contracts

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

## Findings

| ID | Status | Kind | Sender | Receiver | Offset/width | Problem | Reach | Evidence |
|---|---|---|---|---|---|---|---|---|
| P8-D2-1 | **Confirmed** (code path); reach **Possible** | 9 | any message 9 to a turret | `npcTurretUpdate` → `dispatchSlotAction5IfActive` | reads s32@4; if == 1, a pointer@8, then `*(u16*)ptr`, and u16@2 as a slot id | Case 9 has no `break` and falls into case 7 for every sub-kind, also after the sub-8 body. The sub-kind-9 payload is read as a message-7 `{.., u16 target@2, s32 flag@4, u16 *amount@8}`. With flag == 1 it dereferences bytes 8-11 and sends message 5 (damage) to the slot in bytes 2-3. No message-9 sender fills 4/8/2 that way: sub 1 has s32@4 = count threshold and bytes 8-0xB = {u8,u8,u8,**unset**}; subs 2, 3 and 6 leave @4 unset; sub 8 (`despawnEffectOnNamedDatItem`) leaves 0x04-0x17 unset. **This contradicts ISSUES.md §8 (was P1)**, which says `dispatchSlotAction5IfActive` is reached only from case 7 handlers. | No current sender reaches a turret with message 9: `despawnEffectOnNamedDatItem` has no callers; `spawnEffectOnNamedDatItem` is called only with train-engine names (lv_8.c:56/71/145, lv_c.c:160); the scripted senders need `dispatchEffectByActorType`, which the turret never calls; the anchor sends (lists 15, 17, `80139580`) hold no turrets. It is reachable through a stale or reused slot id, or through new level data naming a turret | 0x800CA038 `lbu v1,24(s0)`; 0x800CA040 `bne` → 0x800CA124; 0x800CA128 `jal dispatchSlotAction5IfActive` (a1 = s0 = msg). In the callee: 0x800EFD8C `lw v1,4(a0)`, 0x800EFD9C `lw v1,8(a0)`, 0x800EFDB0 `lhu v0,0(v1)`, 0x800EFDC0 `lhu a0,2(a0)`, 0x800EFDC4 `jal slotDispatcherIter` (kind 5) |
| P8-D2-2 | **Confirmed** (code path); effect **Possible** | 9 | any message 9 to a dat type-20 NPC | `updateDestructionDebrisNpc` | writes u16@2 = 0x14, s32@4 = health | Case 9 has no `break` and falls into case 11 for every sub-kind, which overwrites bytes 2-7 of the sender's message-9 buffer. Every message-9 object is at least 0x19 bytes, so nothing outside the object is written. It changes fields: sub-5 `unk04` (f32), sub-0/1/4 words @4; on the global `D_mission_overlay_8010C480` it would overwrite bytes 2-3 of the stored `char *` (re-set by cmd 0x4E before each send). It matters only if a sender reuses the buffer or the walk continues to another NPC. | Type-20 NPCs get message 9 only from `spawnEffectOnNamedDatItem` (train-engine names) and are on none of the anchor lists used by kind-9 senders. Not reached in current code or level calls | 0x8006D76C `lbu v1,24(s0)`; 0x8006D774 `bne` and 0x8006D794 `blez` → 0x8006D890; the end of the sub-8 body at 0x8006D88C runs on into 0x8006D890 `li v0,20`, 0x8006D894 `sh v0,2(s0)`, 0x8006D8B8 `sw v1,4(s0)` |
| P8-D2-3 | Possible | 11 | npc_cues_emitters.c:377 (`CueTypeQuery`, 4 bytes at sp+0x80); object_orientation_steering.c:89 (`ProbeQueryMsg`, 4 bytes) | `updateDestructionDebrisNpc` | s32 write @+4 | The debris receiver writes 8 bytes, but these two senders pass 4-byte objects, so the reply overwrites the next stack word (sp+0x84 in `audioCueDispatcherNpcHandler`). | Not reached normally: the cue owner is the firing actor (debris fires no cues), and debris never joins list 14. It needs a stale or reused `s->owner` id | 0x8005CBF4/0x8005CBF8 (`sh` to 128/130(sp)); 0x8006D8B8 `sw v1,4(s0)` |
| P8-D2-4 | Possible | 11 | `getDatItemHealth` (dat_item_helpers.c:158), objective_tracking.c:186 | `npcTurretUpdate`, `npcWingmanUpdate` | read s32@4 | When `type != -1` the sender takes the health from +4, which only the debris receiver writes. A turret or wingman reply sets the type but leaves +4 unset, so the sender returns an uninitialised stack word as the health. | Both senders query only NPCs whose `unk10` (pooled object) is NULL. Turret and wingman get it from `createAndInitObject`, which fails only if the object pool is empty | 0x800C7BC8 `lh v1,18(sp)`, 0x800C7BD8 `lw v0,20(sp)` |
| P8-D2-5 | Possible | 0x1000 | (a) npc_spawn_groups.c ×5 (`void **`, 4 bytes); (b) guided_effect_npcs.c:644, npc_cues_emitters.c:549 (`DebrisMsg`, 0x20) | `randomBurstNpcHandlerVariant` / `byteAnimatedDebrisNpcHandler` | (a) payload into the debris handler: `lhu` @0x10, then @0..0x1C, beyond the 4-byte object; (b) payload into the burst handler: pointer stored @0 | One kind carries two incompatible payloads. A crossed delivery makes the debris handler read 0x10+ past a 4-byte local (and use those bytes as pos/frames). The other way overwrites the trail template's x with a pointer (harmless). | Only with a stale id. `s->trail` is not revalidated, and the trail can be evicted by `spawnNpcOfType` when the context pool is empty | 0x8004C798 `lhu v0,16(s2)`; 0x8004045C `sw s1,0(s0)` |

## Checked, not a problem

- Kind 9: every sub-kind pairing in the table above matches (offsets and widths). The s32 0 read as f32 0.0 (sub 5
  `unk08`, kind-10 `TrailCueCmd.zero`) has the same bits.
- Kind 9 sub 14 round trip: speeder → AT-AT (u16 slot@0, s32@4) → AT-AT stores them → sends 0xE back with s32@4 →
  speeder reads @4 only.
- Kind 10 `hud_targeting.c:1193` sets only the id. Its target is guided type 0xE, which reads only the id
  (0x800603AC-0x800603C4).
- Kind 10 wingman 1229/1248/1250 leave w4, f8 and b14 unset. The audio cue reads only @2, @0xC and @0x10.
- Kinds 12, 0xE and 0xF: see their sections.

## Unresolved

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
