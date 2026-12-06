# P8 audit, spawn messages, part 2 of 3

Scope: every `spawnNpcOfType` call in `src/main/explosion_effects.c` (12), `npc_cues_emitters.c` (11),
`textured_effect_npcs.c` (9), `debris_npcs.c` (7), `random_effect_npcs.c` (5), `npc_spawn_groups.c` (3): 47 sites.
`spawnRandomBurstNpcVariantWrapper` (npc_spawn_groups.c:782) passes its argument through, so its 9 senders inside
these files were audited as well (and the 8 outside them were skimmed, see the last section). Instruction addresses
are from `build/tyler.elf` (matches the ROM). U1 and U2 (ISSUES.md section 8) are not repeated.

Background fact used below: `lookupHmtTextureByName` (mesh_objects.c:926) writes **9 floats (0x24 bytes)**
(`transformVec3ByMat34` + two `rotateVec3ByMat3x3`), and nothing when the name is not found. Several senders pass a
0x30-byte frame buffer to it and then send all 0x30 bytes.

## Findings

| ID | Status | Sender (file) | Handler | Offset / width read | What the sender does there | Reach | Evidence |
|---|---|---|---|---|---|---|---|
| P8-S2-1 | Confirmed (c), no effect found | `spawnDatDrivenAudioVisualEmitters` (textured_effect_npcs.c:602) | `npcShieldGeneratorUpdate` msg 1 passes the message `sh` on as `createAndInitObject(..., npcSpawnInitMarkActive, sp)`; `createAndInitObject` treats it as `UnkObjectSpawnData` | `sh+0x14` and `sh+0x10`, s32, stored as `obj->unk19C` / `obj->unk1A0`, which are `s32 *` counters (`(*unk19C)--`, `(*unk1A0)++` in `initActorRenderDescriptorIfUninit`) | Those bytes are `sh.unk00[0x10..0x17]` = floats `out[4]`, `out[5]` (the "shld" attach point's second vector) written by `lookupHmtTextureByName`. Float bits become "pointers". Non-NULL spawn also sets `obj->unk1A7 = 1` | Every shield generator spawned by a dat emitter. Not dereferenced: a scan of the whole ELF for `lw ...,412(`/`416(` finds only `initActorRenderDescriptorIfUninit` reading object +0x19C/+0x1A0 (0x800f1f50, 0x800f1f68, 0x800f1f80), and it is only ever called with each NPC's own `ctx->obj`, never the shield generator's `s->unk34`. Same in the original | `createAndInitObject` 0x800ec5f8 `lw v0,20(s3)`, 0x800ec600 `lw v0,16(s3)`; sender passes `s1`=msg as 5th arg at 0x800814b4 |
| P8-S2-2 | Confirmed (a), copied then overwritten: safe | four senders, see rows a-d | | | Row 3 (frame +0x24..0x2F) is never written, because `lookupHmtTextureByName` fills only 0x24 bytes | Normal path for all four | see rows |
| P8-S2-2a | Confirmed, safe | `spawnDatDrivenAudioVisualEmitters` (textured_effect_npcs.c:568-588) | `attachedAudioVisualEmitterNpcHandler` msg 1 | copies spawn+0x04..+0x33 (0x30) into `obj` pos/fwd/up/vel; spawn+0x28..0x33 (`av.unk04[0x24..0x2F]`) unset | lookup writes av+0x04..0x27 only | `obj->vel` is zeroed right after the copy | copy loop 0x800801a8-0x800801cc; zero stores 0x800801dc-0x800801e4 |
| P8-S2-2b | Confirmed, safe | `spawnDatDrivenAudioVisualEmitters` (:602) | `npcShieldGeneratorUpdate` msg 1 | copies sh+0x00..0x2F into `s->tex`; sh+0x24..0x2F unset | lookup "shld" writes sh+0..0x23 | `s->tex.unk24` zeroed after the copy | copy 0x800813dc-0x800813f8 loop; zero 0x80081410-0x80081418 |
| P8-S2-2c | Confirmed, safe | `spawnNamedTexturedEmitterNpc` (:702, :706) | `npcVortexUpdate` msg 1 | copies v+0x00..0x2F into `s->tex`; v+0x24..0x2F unset | lookup "0N" writes v+0..0x23 | `s->tex.unk24` zeroed after the copy | copy 0x80081b68 loop; zero 0x80081b9c-0x80081ba4 |
| P8-S2-2d | Confirmed, safe | `spawnNamedTexturedEmitterNpc` (:726), `h.tex = v.tex` | `heavyAttachedAudioEmitterNpcHandler` msg 1 (still `INCLUDE_ASM`) | copies h+0x00..0x2F into `d->frame` (d+0x08..0x37); row 3 = d+0x2C..0x37 gets the unset h+0x24..0x2F | never set (copied from unset `v.tex.unk24`) | Msg 1 does not read row 3 (only rows 0-2 go through `transformVec3ByMat34`). The sender sends message 3 immediately after the spawn (line 728), whose `*(HaV3 *)d->frame[3] = ctx[3]` overwrites it before anything else runs. `npc->unk08 = d->frame` exposes the row in between, but nothing runs in between | copy loop 0x8007bc94-0x8007bcb8; msg 3 store 0x8007bec4-0x8007becc |
| P8-S2-3 | Confirmed (d), guarded: safe | every sender of `randomBurstNpcHandlerVariant`: `spawnRandomBurstNpc` (npc_spawn_groups.c:701) and the 9 wrapper senders in scope | `randomBurstNpcHandlerVariant` msg 1 `zmemcpy(s, arg, 0x80)`, then `spawnNpcFormationWithRandomOrientation` reads the copy (msg 4) | +0x60 (s32, child handler), +0x6E (u16, frame count); +0x76 and +0x7E are copied but never read | No sender here sets +0x60 except `tmpl.unk60 = twoPointPositionedNpcHandler` (textured:1451). +0x6E is set only by `spawnDirectionalDebrisBurst` (0x1400) and `spawnDestructionDebris` (0x1E00 / 0). `initNpcContextFromTransform` and `initCtxInl` set neither. `spawnRandomBurstNpc` stores no +0x60/+0x6E/+0x76/+0x7E (stores 0x800419a0-0x80041a84) | +0x60 is read only when `h7C & 0x40`; the only sender with 0x40 (0x41 at textured:1450) sets +0x60. +0x6E is read only when `b6C >= 2` and `h7C & 0x30`; the senders with 0x10 (0x1B, 0x19) set +0x6E, and `spawnDestructionDebris` clears 0x10 when it zeroes +0x6E | memcpy 0x80040480/0x80040484; guard `andi 0x40` 0x80040ee4, read `lw a0,96(s3)` 0x80040f18; guards `lbu 108` 0x80040f70-74 and `andi 0x30` 0x80040f90, read `lhu 110(s3)` 0x80040f9c |
| P8-S2-4 | Confirmed (d), guarded: safe | `spawnNpcChildForActivePlayerCell` (debris_npcs.c:1520) | `multiEventTemplateNpcHandler` | Not a message byte: `data->offset` (heap, data+0x28) is copied from `*tmpl.unk10` only if `unk10 != NULL`, and this sender always passes NULL, so it stays as `rs_malloc` left it. msg 4 reads it | `tmpl.unk08` (copied to data+0xC) comes from `computeNamedAttachPointTransform(..., name, idx, &tmpl.unk08, ...)` | Read only when data+0xC < 0. With a non-NULL name, a successful lookup stores `count >= 0`; msg 4 calls it with name NULL, which does not write it. All 28 entries of the six non-empty `CraftAnimList` tables (`D_mission_overlay_801097BC`, `...986C`, `...98DC`, `...996C`, `...9A40`, `...9AAC`; two lists are empty) have non-NULL name pointers (dumped from the ELF), so the unset `offset` is never used. If a name were NULL, `computeNamedAttachPointTransform` would read the unset `tmpl.unk08` as a skip count and leave it unset: not reachable with the shipped tables | conditional copy 0x8007024c-0x8007026c; guard `lw v0,12(s1)` / `bltz` 0x80070550-0x80070554; read `addiu a1,s1,40` 0x800705f0 |
| P8-S2-5 | Confirmed (c), value unchanged | `spawnWaterSprayNpc`, `spawnWaterSprayDebrisAndBurst`, `spawnWaterSprayInline`, `spawnColoredWaterSprayInline` (explosion_effects.c) | `npcWaterSprayUpdate` | type read as u8 at +0x1F | written as s16/u16 at +0x1E with values 0..3 (big-endian low byte = value) | normal path | `lbu v0,31(s0)` 0x80072fe8 |
| P8-S2-5b | Confirmed (c), value unchanged | `dispatchCueByCategory` (npc_cues_emitters.c:1066/1069) | `sprayEffectEmitterNpcHandler` | kind read as u8 at +0x17 | `tmpl.type` is s32 at +0x14, values 8/9 | normal path | `lbu v0,23(s1)` 0x8005dd28 |
| P8-S2-6 | Possible | `spawnDatDrivenAudioVisualEmitters` ("shld", :601), `spawnNamedTexturedEmitterNpc` ("01".."04", :696) | `npcShieldGeneratorUpdate`, `npcVortexUpdate`, `heavyAttachedAudioEmitterNpcHandler` | the whole frame (+0x00..0x23) | `lookupHmtTextureByName`'s return value is ignored; if the name is missing from the model's attach-point list, `sh.unk00` / `v.tex` stay unset (first iteration) or keep the previous vortex's frame, and are sent as the NPC's position and axes. P8-S2-1's "pointers" would then be unset stack words | Depends on HOB asset data, not checked. (The `av` loop in the same function cannot miss: its names come from the same list via `readFirstNameTreeEntry`.) | C: textured_effect_npcs.c:601, :696 |

Handlers that write into the sender's stack message (no reader afterwards, recorded for completeness):
`byteAnimatedDebrisNpcHandler` msg 1 does `arg->flags |= 3`; `npcDebris1Update` negates `arg->unk10`;
`audioCueDispatcherNpcHandler` does `t->type &= 0x1F` and, on Taloraan, `t->unk1A = 0`. None of the senders reads the
message again.

## Checked, no problem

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
| textured_effect_npcs.c:602 | `spawnDatDrivenAudioVisualEmitters` | `npcShieldGeneratorUpdate` (+ `createAndInitObject`, `npcSpawnInitMarkActive`) | `ShieldSpawn_7CEA0` (0x48) | +0x30 f32, +0x44 u16 set; `setNpcHealth` reads `sh+0x34` as `s32[D_main_bss_80137CE4]`, the 0x10 bytes copied from `unkBC` (in range for an index of 0..3); see P8-S2-1, -2b |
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

## Not resolved / out of scope

- Senders of `spawnRandomBurstNpcVariantWrapper` outside the six files (skimmed only): `cutscene_player.c:2882/2889/2891`,
  `npc_at_at.c:769`, `npc_train_car.c:1171-1181`, `npc_wingman.c:506/532/557`. None sets 0x40; the 0x10 cases set
  +0x6E; `m`/`arg0` passed to `initNpcContextFromTransform` are non-NULL there, so no finding, but they are not in
  the table above.
- P8-S2-6 depends on HOB attach-point data ("shld", "01".."04") that was not checked.
- `audioCueDispatcherNpcHandler` indexes `D_main_bss_801395E0[type]` whose entries 7, 8, 9 are NULL (no weapon
  name). Type 7 would reach it through `dispatchCueByCategory`'s default arm. That is a callers-of-`dispatchCueByCategory`
  question (not a message-field one) and was not traced.
- `slotDispatcherInner` (which gives non-1/4/5 cue NPCs their `self->unk04`) was not read.
