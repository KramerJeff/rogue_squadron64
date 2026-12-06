# P8 spawn messages, part 1 of 3

Files covered: `src/main/dat_npc_setup.c` (26 calls), `src/cinematic_overlay/cutscene_player.c` (1),
`src/main/craft_npc_spawning.c` (2), `src/main/terrain_grid_raster.c` (1), `src/main/npc_slots.c` (0 outside the
excluded `spawnInheritedNpcVariantA/B/C`; line 838 is the definition), `src/main/heavy_mech_effects.c` (1),
`src/main/guided_effect_npcs.c` (1). 32 call sites, 31 distinct handler/arg pairs.

## Method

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
- `D_main_bss_80137CE4` (difficulty index used as `[d + k]`) is `gGameSettings.unk02`. Its only non-zero writer
  is menu state 4 ("CHOOSE DIFFICULTY:", `menu_init_and_unlocks.c:159`); no code sets
  `D_menu_overlay_800CFF50` to 4 (callers of `menuOverlayInit` pass 1, 2, 3, 8, 9; the loop writes 0, 1, 2, 5,
  6, 8, 10, 11, 12). It is also zeroed at boot and set to 0 at `:176`, `:277`, `main_game_loop.c:120` and by
  `cutscene_player.c:192`. So d = 0 in retail, and all record sizes below are checked at d = 0.

## Findings

| ID | Status | Sender (file) | Handler | Offset / width read | What the sender does there | Reach | Evidence |
|---|---|---|---|---|---|---|---|
| P8-S1-1 | Possible (unreachable in retail) | `setupNpcUpdateFunctions` (`dat_npc_setup.c`) | `npcTurretUpdate` init callback `initNpcActorFromSpawnMessage`; `npcDebrisFieldUpdate` callback `npcInitChildLinkedToParent`; `npcGroundTroopUpdate` callback `applyCraftAnimDetailParamsB` | (b) Per-difficulty f32/s32 read at `base + 4*d`: turret `+0xBC+4d` (record ends at 0xC0 for subtypes 0x0D, 0x28, 0x41); debris field `+0xC8+4d` (0x21 ends at 0xCC); stormtrooper 0x3B `+0xB8+4d` (ends at 0xBC). At d >= 1 each reads the first bytes of the item name string as a float or count. (Shuttle 0x24/0x2C `attachDist` at `+0xE0+4d`, record end 0xE4, is the same pattern in a later message; not address-checked.) More generally these `[d + k]` windows overlap the next field inside the record for any d > 0 (turret turn rate `+0x9C+4d` reads 2000.0 from `+0xA0` at d = 1). | Record is file data; it simply ends there. | d is always 0 (see Method), so not reached. Same in the original. | `lwc1 $f0,188(vX)` at `0x800C7EE4`, `0x800C7F30`, `0x800C7F7C`, `0x800C7FC4` (turret, one per kind case); `lw v0,200(v0)` at `0x800D4F50`, `0x800D4F74`, `0x800D4F90` (debris); `lwc1 $f0,184(v0)` at `0x800E89B8` (troop). |
| P8-S1-2 | Possible (asset data) | `spawnSplineWalkerCraft` (`craft_npc_spawning.c`), called from `npcAtAtHandleDestruction` (`mission_overlay/npc_at_at.c:653`, `:655`, `:680`) | `splineWalkerCraftNpcHandler` -> `advanceNpcOnCurvedPath(NULL, NULL, args->unk0, ctx)` | The template is fully set, but `unk0` is a forwarded pointer that message 1 reads as a `BankingBasis` (`pos`, `fwd`, `up`, 0x00-0x23). The AT-AT passes `&tex`, a stack `UnkHmtTex30` filled only by `lookupHmtTextureByName`, which writes nothing when the attach-point name is not found in the mesh. | Sender writes all of 0x00-0x0D; the pointee is set only if the lookup succeeds. | Every AT-AT death. Safe if `atat` has the two attach points (same names `spawnInheritedNpcVariantC` relies on, which section 4 already lists as "asset data not checked"). The other 10 callers pass an NPC frame (`Mat4x3` rows pos/fwd/up at 0) or `&player->posX`, all set. | Path reads `lwc1 28(s2)`, `20(s2)`, `32(s2)`, `16(s2)`, `12(s2)`, `0(s2)`, `24(s2)` at `0x8006BEF8`-`0x8006BF38`; the handler passes `lw a2,0(s2)` at `0x8006C44C`. |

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

## Checked, no problem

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

## Not resolved

None. Every handler is a direct symbol.

## Other observations (not message fields)

- Handlers that `rs_malloc` a fresh context in message 1 (`npcDebrisFieldUpdate`, `npcWaterCraftUpdate`) or reuse
  the slot context then read fields that only the `createAndInitObject` callback sets (`ctx->unkC9`, `unk50`,
  `unk54` in the debris field; `unkA0` in the water craft; `unk58` in ground troops; `unkD8` in the ground
  transport). The callback is skipped only if `allocObjectPoolNode` returns NULL (heap exhaustion), in which case
  these reads see uninitialised heap; several handlers would already dereference the NULL object. Same in the
  original.
- The scratch copies of the DAT files and the size scripts were not kept. Extracting the DAT files from the ROM
  (`docs/dat_files/`) and taking the minimum name offset per subtype gives the per-subtype record sizes again.
