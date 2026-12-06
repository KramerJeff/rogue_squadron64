# Branch summary: `claude/roadmap-phase1`

Work done unattended on 2026-11-29, following [`ROADMAP.md`](ROADMAP.md). Branched from `origin/master` at
`334e87d`. Pushed to origin; no PR opened. Every commit on this branch was made with the ROM hash matching
(`ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`) and `check_all.sh` reporting 0 failing, unless a section below says
otherwise.

## Needs your attention

1. **Open the PR** when you have reviewed the branch (`git log origin/master..origin/claude/roadmap-phase1`).
2. **Owner decisions taken on your answers** (2026-11-29): the non-volatile `sqrt.s` helper is not approved, so
   `normalize_vector`, `buildOrientedFaceGeometry` and `transformLimbStrideAnchorsLocal` stay drafts; new matches
   that need a legal-C codegen trick are committed with a comment.
3. Items below marked **decide**.

## Phase 1: audit fixes

| Item | Result | Commit |
|---|---|---|
| C11, C6, C8, B5 | Fixed, still matching | `d194d35` |
| U1, U2 | Not reachable (traced in asm); moved to `ISSUES.md` section 8 | `d95641f` |
| C4 | Fixed (comma expression sequences the reads) | `e50b62e` |
| C10 | Matches the original exactly (no-op branch emits nothing); section 8 | `e50b62e` |
| C5 | Fixed | `b9850ee` |
| U4, U5, U6 | Not reachable with game data; section 8 | `b9850ee` |
| B9 | Fixed locally in `player_craft_physics.c` with a vector view; header retype still open (see below) | `b9850ee` |
| C3 | Fixed (real float types on both sides) | `bd2360a`, `cb08815` |
| C7, C9 | Fixed; also matched `soundMacroOpGosubRandomLoop` | `4aa8e1c` |
| B2, B3, B4, B7 | Fixed, still matching (B4 uses an integer address, noted in section 7) | `cb08815` |
| B1 | Fixed with a union in `include/hob.h` | `35ed7fa` |
| U3, U7 | Real in the original; moved to `INCLUDE_ASM` with corrected drafts (scores 2, 3). Function count -2 | `35ed7fa` |
| C1, C2 | Fixed | `ba5c7f1` |
| P1-P7 | Investigated read-only; safe items to section 8, five new open items (P2a, P3b, P5c, P6b, P9) | `ce6fdb6` |

**decide:** B4 (`spawnOrientedEffectWithEasedSpin`, `craft_select_menus.c`) matches only by forming the base address as a `u32`.
It is legal C but assumes 32-bit pointers. Alternative: move it to a draft.

| C12, C13, 1c | Done by the header worker: one prototype per symbol in its owning header, local copies removed, four conflicting globals typed; new headers `explosion_effects.h`, `terrain_sampling.h`, `menu_voice_lines.h`, `dat_event_triggers.h`, `slot_action_dispatch.h`. 124 files | `349a37a` |
| P7 tidy-up | `arg0 + 5` instead of `arg0[5]` | `192a8a1` |

Left in `// AUDIT:` form by 1c (each keeps a cast that reproduces what the original passes): `craft_select_menus.c`
`initCraftSelectScreen` calling `initPlayerSlotAnimationChannelFull`; `song_slots_cues.c` `preloadSceneReferencedSongs`
calling `parseLoadedSndSection`; four old declarations of `D_main_bss_80139574` (needs that symbol dropped from the
symbol files, see below).

## Phase 2: breadth (Sonnet workers)

| File | Result | Commit |
|---|---|---|
| `main/94A80.c` | 0: all nine functions are hand-written MusyX assembly | `2612b15` |
| `main/level_config.c`, `080E0.c`, `controller_input.c` | 0 matched, 2 drafts; 3 + 2 functions hand-written assembly | `f50204e` |
| `main/render_mode_profiler.c` | 2 matched, 1 draft (score 2, see below) | `ef7e8cd` |
| `main/boot_threads.c` | 1 matched, 4 drafts | `96d43e8` |
| `main/npc_slots.c` | draft reshaped (score 11) | `a14c8ac` |
| `main/save_eeprom_pak.c` | 4 matched, 4 drafts | `7fb6629` |
| `mission_overlay/player_vwing.c`, `player_naboo_starfighter.c` | 1 + 3 functions instruction-identical, **not committed yet**: they differ only because `D_main_bss_80137DBC` is `gPlayers + 4` | pending |

**decide:** `main/94A80.c`, `main/080E0.c` and three functions of `main/level_config.c` are hand-written assembly, not compiler
output. Suggest making them assembly segments in the yaml (phase 6) instead of C files.

**decide:** `u64DivU64` at 0x800074E0 is libgcc's `__udivdi3`; renaming the symbol would let `emitProfilerBarSegment`
(score 2) match. CLAUDE.md forbids renames in a matching change, so this was left for you.

**Policy applied:** `saveLoadDispatcher` and `loadOrSaveEepromRecord` (save_eeprom_pak) leave `result` unset exactly as the
original, on a switch default no caller reaches (all pass mode 1 or 2), the same judgement as U6. If you would rather
have them as drafts, put `= 0` back and restore `INCLUDE_ASM`.

| `menu_overlay/menu_init_and_unlocks.c`, `main/main_game_loop.c` | 1 matched, drafts for `menuOverlayInit` (65) and `mainGameLoop` (46) | `f3fcb3c`, `34651b7` |
| `mission_overlay/player_falcon.c` | 2 matched, 1 draft | `51216f4` |
| `main/grid_cell_cache.c`, `mission_overlay/objective_tracking.c`, `vector_angle_helpers.c` | 2 matched, 3 drafts | `0da7aff`..`b2643f7` |
| `menu_overlay/menu_screens.c` | 4 matched, 5 drafts | `0f5d997` |
| `main/effect_objects.c` | 4 matched, 3 drafts | `3b44497` |
| `mission_overlay/player_snow_speeder.c` | 4 matched (after the `gPlayers + 4` fix) | `a8a9364` |
| `mission_overlay/player_vwing.c`, `player_naboo_starfighter.c` | 1 + 3 matched (after the `gPlayers + 4` fix) | `20d7884`, `9f641a4` |

## Phase 3: depth (Opus workers)

| File | Result | Commit |
|---|---|---|
| `cinematic_overlay/cutscene_player.c` | 4 matched (incl. `npcIncomingMissileUpdate`, new), `cinematicLoopBody` draft 20; P6 tidy-up | `4dba0c9` |
| `main/musyx_synth.c` | 4 matched, three drafts improved (`allocateSynthVoice` 102 -> 20) | `825002e` |
| `main/explosion_effects.c` | 2 matched (`npcWakeUpdate`, `npcWaterSprayUpdate`), drafts at 1 and 8 | `55782bb` |
| `main/math_vec_trig.c` | 0 matched; drafts improved / added | `9c14d31` |
| `mission_overlay/npc_at_st.c` | 1 matched, `updatePlayerAtStBehavior` draft at 2 | `b0419b5` |
| `main/textured_effect_npcs.c` | 2 matched, vacuum debris draft 107 -> 4 | `0b73351` |
| `main/sky_and_walker_effects.c` | 2 matched, 2 drafts | `6608fab` |
| `mission_overlay/player_awing.c` | 4 matched (after the `gPlayers + 4` fix) | `3c3b303` |
| `menu_overlay/model_viewer.c` | 1 matched, 2 drafts | `247103f` |
| `reloc_addrs.txt` | 125 lines naming `D_main_bss_80137DBC` as `gPlayers+0x4` | `e357c02` |

**decide (sqrt helper):** declining the non-volatile `sqrt.s` helper also blocks `convertMat3x4ToQuat` (score 2) and
`quatFromAxisAngleSafe` (15) in `math_vec_trig.c`: the original's `sqrt.s` was not scheduled by the compiler, which only an
asm helper reproduces. Five drafts in total now depend on that decision.

**Codegen tricks accepted under your policy** (legal C, each commented in the source):
- nested `do { } while (0)` blocks: `findActiveVoiceByKeyPair` (musyx_synth, six of them), `initSceneForMission` (cutscene_player),
  `spawnDatDrivenAudioVisualEmitters` (textured_effect_npcs);
- shared code written out in each branch so the jump pass merges it: `spawnDatDrivenAudioVisualEmitters`,
  `npcQuatOrientedMultiPhaseUpdate` (textured_effect_npcs), `updateEngineThrustEffect` (player_awing);
- ten per-field views of one bss record: `resetChannelStateRecord` (musyx_synth); goes away if those symbols are dropped;
- unreferenced locals to size the frame: `updateWalkerParticlePositions` (sky_and_walker_effects), `setNewAndPreviousButtonsPressed`
  draft (controller_input).

## State when the run stopped (owner asked to stop)

The last gate passed at `3c3b303`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, reference objects
snapshotted, `check_all.sh` 159 files, 0 failing. Nothing is uncommitted. The hourly heartbeat was cancelled and no
worker is running.

## Not done yet (next steps)

- The drain-point fixes below were handed to one worker, which was stopped before it changed anything. The brief is
  reusable: [`depth_pass/DRAIN_TODO.md`](depth_pass/DRAIN_TODO.md) lists every item with exact prototypes and ROM offsets.
- Phase 1: 1f (B6, B8), the B9 header retype, P8.
- Phase 3: stage 1 permuter batch, more stage 2 files (`display_list_builder`, `terrain_sampling`, `player_ywing`, `npc_wingman` and the 40 files with
  one or two targets), stage 3.

## Second run (owner asked to continue the loop)

**State when the second run stopped (owner asked):** last gate at `3ea7cbe`: hash matches, `check_all.sh` 159
files, 0 failing, refs snapshotted. Seven workers were stopped mid-task. `effect_objects` matched and was committed; the other
six files (`cutscene_player`, `save_eeprom_pak`, `npc_slots`, `grid_cell_cache`, `menu_screens`, `player_falcon`) were mid-experiment (`OBJECT DIFFERS`), so their
edits are parked on branch `claude/roadmap-phase1-wip` (pushed, not matching, reference only) and this branch has the
committed versions.

**Queued for the next drain pass** (needs no worker running; each is a symbol/reloc/header change):
- `rom:0xB8B98 reloc:MIPS_HI16 symbol:D_main_bss_80138D18`, then enable `spawnTexturedExplosionBurst` (player_ywing, score 1).
- `rom:0xD27C/0xD2A0/0xD2C4` MIPS_HI16 and `0xD280/0xD2A4/0xD2C8` MIPS_LO16 `symbol:D_main_bss_801142C2`, then enable
  `submitGfxFrame` (display_list_builder) and delete its 14 `INCLUDE_RODATA` lines `D_main_800005A0..80000608`.
- `D_main_bss_80138458` is `D_main_bss_80138268 + 0x1F0`: reloc lines, then retry the two score-2 drafts in effect_objects.
- `rom:0x69AD4 reloc:MIPS_LO16 symbol:D_main_bss_80136DC0` (terrain_sampling `sampleTerrainAtNpcPosition` draft).
- `D_main_bss_80130B63` is `gGameSettings + 0x23`: reloc lines for every site, then random_effect_npcs can read
  `gGameSettings.unk23` instead of a struct-cast view; drop the extern in `bss_80130B10.h`.
- Drop `func_mission_overlay_800E9B10` from `symbol_files/mission_overlay.txt` (it is the second half of
  `initObjectAnimAndDetail`, npc_at_pt) and its `INCLUDE_ASM` line.
- `parseDatSpawnPositions(u8 *, s32)` in `include/main/dat_npc_setup.h` and `src/main/dat_npc_setup.c` (the dat_event_triggers caller passes a1).

**decide:** two more matches that only work by reading a variable left unset, as the original does:
`computeNamedAttachPointTransform` (mesh_objects, draft score 2: only `i & 1` is used, so the value does not matter) and
`emitEffectParticlesAlongPath` (cinematic_camera, draft score 8: unset only if every point is 1000+ away and `maxDist >= 1000`;
the only caller passes 3.2f). Both are drafts now; say if you want them enabled under the `saveLoadDispatcher` rule.

**decide:** `tickHangarDisplayItemAnimations` (`mission_overlay/hangar_display_npc.c`) leaves `color` unset when an item name's
sixth character is not `r`, `g` or `w`, exactly as the original (no default case). It matches only that way; the
data has not been checked. Same judgement as `saveLoadDispatcher`; move it to a draft if you disagree.

| Item | Result | Commit |
|---|---|---|
| `mission_overlay/npc_wingman` | 5 matched; file fully in C | `786c5e2` |
| `mission_overlay/player_ywing` | 4 matched (Y-wing); `spawnTexturedExplosionBurst` draft score 1 (reloc-blocked) | `5e2b87c` |
| `mission_overlay/player_vwing` | 3 matched (V-wing); `updateVwingEngineEffect` draft 9 | `0966648` |
| `main/display_list_builder` | 2 matched; `submitGfxFrame` draft 6 (reloc-blocked, instructions identical), 2 new drafts | `b173a64` |
| `main/effect_objects` | 2 matched; four drafts improved (two at score 2, reloc-blocked) | `3ea7cbe` |
| `main/random_effect_npcs`, `mission_overlay/object_context_pool`, `player_tie_interceptor` | 2 matched each | `76c956e`, `7271ba5`, `939549c` |
| `player_xwing`, `player_t16`, `hangar_display_npc`, `resource_tracking`, `terrain_sampling`, `npc_at_st` | 1 matched each, plus drafts | `8d0d689`, `8774077`, `ba9b0dc`, `3965866`, `ca5df41`, `e46eb98` |
| Drafts only | `npc_at_pt`, `npc_spawn_groups`, `dat_event_triggers`, `cinematic_camera`, `shield_ripple_npcs`; improved `playWeaponFireSound` 193→52, `computeT16Transform` 121→28 | various |
| Drain pass ([`DRAIN_TODO.md`](depth_pass/DRAIN_TODO.md)) | `D_main_bss_80139574` → `D_main_bss_80139560[10]` (73 relocs; the explosion_effects `__asm__` alias and all four AUDIT sites gone); `D_main_bss_801163DC..F8` → `D_main_bss_801163D8[n]` (52); `D_main_bss_80140A17..95` → `D_main_bss_80140A10 + n` (20; `resetChannelStateRecord`'s ten field views gone); draft relocs for `menuOverlayInit`, `mainGameLoop`, `runModelViewerLoop`; a dozen header prototypes fixed and local copies deleted; C14 fixed (`initPlayerSlotAnimationChannelFull` is `(u16, s8, u16, s16, s16, u8, f32)`, both casts dropped). No draft became a match; scores improved (menuOverlayInit 65→50, mainGameLoop 46→35, partitionFramebufferMemory 56→37). 58 files | see `git log` |

## Drain pass 2 (branch `claude/roadmap-drain-2`, from `origin/master` at `62c2605`)

Every item queued under "Queued for the next drain pass" above, done by the orchestrator alone (no workers).

| Item | Result | Commit |
|---|---|---|
| `0xB8B98` HI16 `D_main_bss_80138D18` | `spawnTexturedExplosionBurst` (player_ywing) matches | `f43c30d` |
| Six `D_main_bss_801142C2` lines at `0xD27C..0xD2C8` | `submitGfxFrame` (display_list_builder) matches; 14 `INCLUDE_RODATA` lines deleted | `8c07245` |
| `D_main_bss_80138458` = `D_main_bss_80138268 + 0x1F0` (also `80138740` = `+ 0x4D8`) | `resetEffectObjectVecQuads` (effect_objects) matches; `activateSceneNodeAndAudioListener` stays at score 2 (an `addu` order, not the reloc) | `c7ae5e6` |
| `0x69AD4` LO16 `D_main_bss_80136DC0` | Done; `sampleTerrainAtNpcPosition` 393 -> 392 (the rest is code, stays a draft) | `ad68224` |
| `D_main_bss_80130B63` = `gGameSettings + 0x23` | 32 reloc lines; all ten C readers use `gGameSettings.unk23`, the extern and random_effect_npcs's `ExpansionFlagView` cast are gone; npc_at_st's `extern u32 gGameSettings[]` view replaced by `unlockAndSettingsFlags[0]` | `ad68224` |
| `func_mission_overlay_800E9B10` | Was spimdisasm's split, not a symbol-file entry: fixed with `size:0x114` on `initObjectAnimAndDetail`; tail `INCLUDE_ASM` removed. splat now writes one line to `undefined_funcs_auto.txt`, committed so a split leaves the tree clean | `ad68224` |
| `parseDatSpawnPositions(u8 *, s32)` | Header and definition; dat_event_triggers draft's cast dropped | `ad68224` |

Gate after the last commit: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh`
159 files, 0 failing. Not pushed when written; no PR.

<!-- Later sections are appended as work continues. -->

## Phase 3 stage 1: permuter batch (2026-11-29)

`permute_drafts.py --time 600 --parallel 6 -j 2` over 63 drafts. Skipped: the 15 drafts the depth hand-off already
permuted, the six that correct original-game bugs, the three that read unset values, the four that need the
declined `sqrt.s` helper, three blocked outside the code, the four giants, and nine with earlier permuter runs.
Results: 4 reached score 0, 46 improved, 7 unchanged, 6 found nothing better than the draft. Then a seeded pass
(`--seed --time 1200`) over the 12 improved drafts closest to 0.

| Function | Result | Commit |
|---|---|---|
| `partitionFramebufferMemory` (boot_threads) | matches: a named temp for `0x100000` | `e6b2c6b` |
| `copySaveUnk08` (save_eeprom_pak) | matches: `do { memcpy(...); } while (0)` | `1412574` |
| `runMenuContentStateMachine` (menu_overlay/menu_screens) | matches: `u16 key`; the permuter's two alias temps were not needed | `30276e6` |
| `dispatchOverlaySetupByParentAssetName` (resource_tracking) | **not taken**: score 0 only by reading `i` before it is set (UB). Every legal variant stays at 7; noted in the draft | `cba2a0a` |
| `applyLevelScreenAndCameraSettings` (level_config, seeded) | matches. The permuter's 0 dropped one store on one path (it does not score jump targets); the store written in both branches keeps the behaviour and matches | `21d4170` |
| `setupWalkerSpriteTileQuad` (sky_and_walker_effects) | draft 4 -> 2 (a matrix-pointer temp) | `56ccec0` |

Seeded pass, no other zeros: `popNpcSlotFromTail` 60 -> 15, `writeSaveDataBodyToEeprom` 75 -> 40, `initializeRadar`
250 -> 195, `parseDatEventTriggers` 210 -> 190, `claimSongSlotForCurrentHandle` 255 -> 215 (permuter units, 10 per
check_func point). Candidates are in `~/permuter_runs/<func>/` in WSL.

## Phase 1f: B6 and B8 (2026-11-29)

| Item | Result | Commit |
|---|---|---|
| B6 (display_list_builder) | One `struct FaceVtxLoad { Gfx *buf; u8 count; }` at `D_main_bss_8011A44C`; 58 reloc lines name `8011A450` as `+0x4`; the `__asm__` aliases and the `[-1]` macro are gone. `emitFaceDLCommands` went back to `INCLUDE_ASM` (draft score 17: the target reads the count through two different addresses, which only a second symbol gives) | `5fe2c97` |
| B8 (video_scheduler) | Real structs: `FbArbiter` at `D_main_bss_80128E98`, `SpSchedFlags` (volatile) at `8011A89B`, `PostSwapFlags` at `8011A8C8`, a `ViModeCopy` union at `80128C90`; `8011A862/864/865` as `D_main_bss_8011A860[]`. 46 reloc lines rename the arbiter in the asm. Every `__asm__` alias and cross-symbol pointer step in the file is gone; all 27 matches kept and `viRetraceHandlerThread` (was a score-2 draft) now matches. **Left:** `display_list_builder.c` still declares `8011A8C8/C9`, `89D/89E` and `EAA..EAF` as separate `u8` symbols (one an `__asm__` alias), so `D_main_bss_8011A8C8` had two types across files. **Done:** the structs are in `include/main/bss_801128E0.h` and display_list_builder uses them (see the display_list_builder report) | `246917f` |

Gate after `246917f`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing. Pushed; no PR.

## Phase 3 stage 2: depth wave (four Opus workers, 2026-11-29)

Started after B8 was committed, one worker per file group, sharing this checkout (no builds or splits while they
ran). Each file was checked with `check_func` (`OBJECT MATCH`) and its diff read before committing. Two struct-cast
views the workers used were replaced by real declarations (noted in the reports).

| File | Result | Commit |
|---|---|---|
| `menu_overlay/menu_screens.c` | 6 matched: `postLevelSaveInit`, `updateVwingTrailGeometry`, `readAccountForSelectionScreen`, `transformSceneMeshVertices`, `driveFalconAnimationKeyframes`, `animateMenuSceneTransform`. The menu light's two direction vectors are now fields of `UnkMenuObjColor` (was a cast to a second struct type) | `c8b87ef` |
| `main/effect_objects.c` | 4 matched: `activateSceneNodeAndAudioListener`, `computeBootConfigScaledVec4`, `buildEffectObjectWorldTransform` (new, 452 insns), `updateEffectObjectTransformPieces` (after two reloc lines naming `0x51CF4/8` `gPlayers+0x254`). `destroyEffectObjectAndAssets` stays at 12. `D_8010BDD8` is now `struct UnkStickXY[]` (was `f32[]` with a cast view) | `3afc983`, `8193495` |
| `main/npc_slots.c` | `popNpcSlotFromTail` matched | `68778ff` |
| `main/grid_cell_cache.c` | 3 matched: `clampGridCellLookup`, `allocAndInitGridCellArray`, `getGridCellValueAt`; new drafts `loadLevelTextureCache` (score 1, a loop.c giv) and `processGridCellByDistance` (66) | `d250793` |
| `mission_overlay/player_falcon.c` | `playerFalconInit` matched; new drafts `computeFalconFlightTransform` (3) and `playerFalconMainUpdate` (26) | `3c3f41c` |
| `mission_overlay/player_naboo_starfighter.c` | `triggerNabooEngineEffect` matched; new draft `buildNabooSubmodelTransform` (3) | `5f4311f` |

Leads the player_falcon worker found but did not test in other files: the `thr = ...; if (k < thr) k = thr;` construct
after the speed line may fix the saved-register numbering in the `computeT16Transform` (player_t16),
`computeTieInterceptorTransform` (player_tie_interceptor) and `playWeaponFireSound` (player_xwing) drafts, and writing the
`quatFromAxisAngleSafe` call in both arms of its branch (what matched `triggerNabooEngineEffect`) may fix
`playerXwingFireBlaster` (player_xwing).

Still queued (header change, needs no worker running): move the video_scheduler structs (`PostSwapFlags`, `SpSchedFlags`,
`FbArbiter`) to a shared header and convert `display_list_builder.c`'s separate `u8` declarations and its `__asm__` alias of
`8011A8C9`.

Gate after `8193495`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing. Pushed; no PR.

## Phase 1f leftover and depth wave 2 (2026-11-30)

`fecf900` moved `FbArbiter`, `SpSchedFlags`, `PostSwapFlags` and `ViModeCopy` from `video_scheduler.c` to
`include/main/bss_801128E0.h` and converted `display_list_builder.c` to them (three `__asm__` aliases gone, 12 reloc lines for the
asm). Every match kept; `timeSnapshotFiller` needed a volatile same-type read of the arbiter. The
`buildAndRegisterDefaultMaterial` draft went 33 -> 41.

Then four Opus workers, 13 functions matched:

| File | Result | Commit |
|---|---|---|
| `menu_overlay/menu_screens.c` | 4 matched: `tickMenuSelectionActiveState`, `runMenuShipSelectScreen`, `runMenuModelViewerScreen`, `setupCraftPreviewModel`. Orchestrator cleanup: the `VWL` cast view of `D_menu_overlay_800CCC58` (missed in wave 1) replaced by its `dir1` field; `UnkVwingTrailObj` gained `Mat4x3 mat` at 0x28 | `9bef95d` |
| `mission_overlay/player_t16.c` | `computeT16Transform` | `7864083` |
| `mission_overlay/player_tie_interceptor.c` | `computeTieInterceptorTransform` | `f3c4a71` |
| `mission_overlay/player_xwing.c` | `playWeaponFireSound`, `playerXwingFireBlaster`; `XwFire` merged into `XwState`, the blaster buffer is `f32[4]` (was a byte struct cast to `f32 *`) | `6f626de` |
| `mission_overlay/npc_at_st.c` | `updatePlayerAtStBehavior`; `spawnScaledBootVec4Effect` 7 -> 6 | `5f26c69` |
| `mission_overlay/player_falcon.c` | `computeFalconFlightTransform`; `playerFalconMainUpdate` 26 -> 14 | `4765944` |
| `mission_overlay/player_naboo_starfighter.c` | `buildNabooSubmodelTransform` | `625ec0c` |
| `main/explosion_effects.c` | `randomParticleWithParentNpcHandler`, `npcPowerGeneratorHandleDestruction` | `927ba15` |
| `main/textured_effect_npcs.c` | no match; draft notes updated | `61b6e89` |

The trick behind most of the craft matches: sched1 gives top priority to an insn whose destination is set only
once, so writing a constant or load into a variable assigned more than once (`thr = state->one; tmp = 5.625f;
tmp *= thr;`) restores the target's order and registers. Details are in the player_t16 and player_falcon reports.

Gate after `625ec0c`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing. Pushed; no PR.

## Depth wave 3 (2026-11-30)

Four Opus workers, 14 functions matched (counting the two the orchestrator enabled after symbol fixes):

| File | Result | Commit |
|---|---|---|
| `main/effect_objects.c` | `spawnScatteredDebrisParticles`, `updatePlayerVehicleByControlMode`, `updateEffectObjectOrientationQuat`; new draft `updateMultiNodeAudioListeners` (555, loop givs) | `370db3f` |
| `main/display_list_builder.c` | `renderLitTexturedMeshFaces`, `renderFlatMeshFaceGroup`, then `transformSceneLights` after `8010E8A8/AC` became `struct FaceBuckets` (26 reloc lines, `__asm__` alias gone); `heapFreeListDequeue` 41 -> 8. Orchestrator: three mesh-node views merged into one `SceneMeshNode`, two word/byte casts replaced by field reads | `297305f`, `39c2c88` |
| `main/song_sequencer.c` | `stepActiveSongTracks`, `startSongSequence` | `6d6ced5` |
| `main/musyx_synth.c` | `evaluateVoiceModulatorRecord`; `isAudioFaderRampActive` 10 -> 8 | `e7de4ff` |
| `menu_overlay/menu_screens.c` | `tickMenuSelectionEnterState`, `handleNabooFlightInput`, `postLevelStatScreen`, `allocT16EffectContext` (was 102), then `runMenuRandomBackdropScreen` after a `%lo` reloc line; new draft `updateMenuPerFrame` (18) | `71a4799`, `2c7e9ab` |

Header fixes: `samplePlayerAnimChannel` returns `f32` (the y offset; a caller uses it), `setMenuAnimGroupFrame` takes
`(f32, f32)`. Both had been called through function-pointer casts.

Still open: `renderLitTexturedMeshFaces` reads a fourth argument its only caller never passes (the original does the
same; the C keeps it K&R). In `sng.h`, `unkE78[0x10]` is two event pointers followed by per-channel program words, so
song_sequencer casts `&unkE78[2]` to `u32 *`; split the field. `8011A8B4/8B8` look like one struct
(`buildAndRegisterDefaultMaterial` still uses three aliases in its draft).

Gate after `2c7e9ab`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing.

## Depth wave 4: first giants (2026-11-30)

Owner: "keep doing depth passes until I stop you", with a giant in the next pass. Four NPC message handlers over 800
instructions matched from no draft, each by one Opus worker in one to two hours, with no permuter result used. Each
report has the structs, what decided the match and timings; read `npc_debris_field.md` and `npc_ground_troops.md` before the next giant.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/npc_debris_field.c` | giant `npcDebrisFieldUpdate` (886); file all C | `1dc0dbf` |
| `mission_overlay/npc_ground_troops.c` | giant `npcGroundTroopUpdate` (1010) and `transformCraftAnchorsApplySubFx3`; file all C | `dab755e` |
| `mission_overlay/npc_water_craft.c` | giant `npcWaterCraftUpdate` (1055); file all C | `0b9eae9` |
| `main/textured_effect_npcs.c` | giant `npcWordDevastatorUpdate` (1129); 37 `INCLUDE_RODATA` lines gone | `29f4d05` |
| `main/save_eeprom_pak.c` | `initSaveData`; `writeSaveBodyToEeprom` 24 -> 13. Orchestrator: `SaveCopyHeader` gained `header`/`body` fields (byte offsets gone) | `e6c3f2a`, `3cc9ce5` |
| `cinematic_overlay/cutscene_player.c` | `cinematicLoopBody` | `077746b` |
| `main/terrain_sampling.c` | `sampleTerrainSurfaceAtWorldXz`, `sampleHmpTileHeightBicubic`; `sampleTerrainAtNpcPosition` 392 -> 55 | `99bf92e` |
| `mission_overlay/player_vwing.c` | `updateVwingEngineEffect` after the `player.h` fix below; file all C | `3e46bbd`, `c275a13` |
| `main/boot_threads.c` | `runVideoFrameTick` after naming `0x47490` as the linker symbol `main_bss_BSS_SIZE` | `1bbbaeb` |

Header and symbol fixes between waves:
- `player.h`: `inner_player_struct.unk250` is `struct PlayerMtx { f32 m[4][3]; }` and `unk280` a `Struct3f`.
  `effect_objects`'s `updateEffectObjectTransformPieces` keeps its byte-address form, with a comment, because the field form
  changes the base register.
- `game_config.h`: the video mode block is 10 bytes and the display block has a byte at 0x06 and a u16 at 0x08.
  `boot_threads`'s four view structs and its `#define` include workaround are gone, and so is `cutscene_player`'s byte view of
  `gBootConfig`.
- `registerTextureAnimSlot` takes `u8` slot arguments.
- `symbol_files/ignored_symbols.txt`: `0x47490` is `main_bss_BSS_SIZE`. `D_15B0`/`D_1B30`/`D_2EC0` equal the
  cinematic/mission/menu overlay BSS sizes, so they are probably the same kind of symbol.

**Decided (owner, 2026-11-30):** `writeSaveBodyToEeprom` and `writeSaveDataBodyToEeprom` (save_eeprom_pak) are enabled
with `result` left uninitialised, as in the original (unhandled pfs error codes leave it unset). Each carries a comment
that we believe this is how the original code worked. This is an owner-approved exception to the no-UB rule for these
two functions only.

Still open: `sng.h` `unkE78` split (song_sequencer casts); `8011A8B4/8B8` as one struct (display_list_builder draft aliases);
`inner_player_struct.object`'s type (`(u8 *)p->object + 0x28` in player_craft_physics/player_vwing/npc_at_st/player_falcon).

Gate after `1bbbaeb`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing.

## Depth wave 5: giants (2026-11-30)

Nine giants matched and one drafted, each by one Opus worker from no draft (one to four hours each). Every file below
except `npc_at_at` is now all C apart from its `fake_func_*` padding line.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/npc_at_st.c` | `npcAtStUpdate` (1155) | `bc7432e` |
| `mission_overlay/npc_at_pt.c` | `npcAtPtUpdate` (1257, rewritten from the score-457 u8 * draft); 46 `INCLUDE_RODATA` lines gone; `initObjectAnimAndDetail` 58 -> 3 | `d6eb607` |
| `mission_overlay/npc_turret.c` | `npcTurretUpdate` (1151), `spawnNpcDestructionEffect`, `updateNpcOrientationFromMotion` | `b507d9c` |
| `mission_overlay/npc_ground_transport.c` | `npcGroundTransportUpdate` (1243), `tickEnemyCraftWithDestruction` | `05bf1b5` |
| `mission_overlay/npc_shuttle.c` | `npcShuttleUpdate` (1420) | `4c4827e` |
| `mission_overlay/npc_train_car.c` | `npcTrainCarUpdate` (1543) | `e0b5a65` |
| `main/craft_npc_spawning.c` | `updateDestructionDebrisNpc` (851) | `254b1db` |
| `main/npc_cues_emitters.c` | `audioCueDispatcherNpcHandler` (1078) | `4a12602` |
| `main/object_collision.c` | `collideSegmentAgainstObjectNodes` (917, geometry); its three other functions retyped without byte offsets | `ae4d78c` |
| `main/debris_npcs.c` | `multiEventTemplateNpcHandler` (1007) | `83661b5` |
| `mission_overlay/npc_at_at.c` | **draft** `npcAtAtUpdate` (1536, score 25): matches once callers see `checkAndReturnByteFlagAsU8` returning int (see below) | `12bf87b` |

The tricks are in each file's report. The most reusable are stack-slot control (inline bodies and `({ ... })` blocks
free their slots, block arrays never do), two-arm branches that cross-jumping deletes, one variable per message for
values the target keeps in different registers, and RTL dumps (`cc1n64 -dS/-dg/-dl/-dscl`) to settle a question
in minutes.

Queued for the next quiet window (none done yet; all change shared headers):
- `checkAndReturnByteFlagAsU8`: defined returning `u8` and matches that way, but its callers use the full register
  (the original callers saw an int declaration). Take the prototype out of `main/mesh_objects.h`, give callers a commented
  `s32` declaration, enable the AT-AT draft, and drop the `#define ..._hdr` include workarounds in `npc_at_st` and
  `npc_at_pt`.
- Refresh the `build/ref` split so `initObjectAnimAndDetail` (npc_at_pt, score 3) can be checked.
- Prototypes: `attachDebrisModelVariant` returns u8 (craft_npc_spawning.h); `spawnInheritedNpcVariantA/C` and
  `updateDestructionDebrisNpc`, `npcGroundTransportUpdate` need header prototypes; the object_collision collision functions need
  a shared header (effect_objects/npc_cues_emitters/craft_npc_spawning still declare old `u8 *` / `u32` parameter types).
- Type unification: the older functions in `npc_shuttle` (shuttle) and `npc_train_car` (train) still use partial or byte-offset
  views; `sng.h` `unkE78`; `inner_player_struct.object`; `8011A8B4/8B8` in display_list_builder.

Gate after `83661b5`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing.

### Header fixes after wave 5 (2026-11-30)

- `48d516f`: `checkAndReturnByteFlagAsU8` is no longer declared in `main/mesh_objects.h` (defined returning u8; the original
  callers used the whole return register). Each caller has a commented `s32` declaration, the `#define ..._hdr`
  include workarounds in `npc_at_st`/`npc_at_pt` are gone, and the giant **`npcAtAtUpdate` (1536) matches**.
- `attachDebrisModelVariant` returns `u8` (craft_npc_spawning.h); the `(u8)` cast at its call is gone.

Then the rest of the queue (owner: "do the rest"):

| Change | Commit |
|---|---|
| `spawnInheritedNpcVariantA/B/C` declared in `main/npc_slots.h` (u16 slot, pointer arguments); callers' local prototypes gone, the original-bug drafts keep their scores | `474d41f` |
| `main/dat_npc_setup.c`: the 25 registered NPC handlers prototyped with the handler signature; 31 `(npc_update)` casts gone | `ca17fb9` |
| New `include/main/object_collision.h` for the four segment collision functions and `SegmentSphereHit`; eight files drop conflicting local declarations | `27b9c91` |
| `initObjectAnimAndDetail` (npc_at_pt): scores 3 against the refreshed refs; note corrected | `f129a85` |
| `sng.h`: two inline `SongBank`s at 0x004 and `channelProgram[16]` at 0xE80 (`unkEB8/EBC` were its last words); 29 casts in song_sequencer gone | `6c474ec` |
| `inner_player_struct.object` is the craft's mesh instance; the four `(u8 *)p->object + 0x28 / 0xC` offsets are fields | `1f792b8` |
| New `include/npc_common.h` (`UnkObjectiveArgs`, `UnkColor4b`, `DatNode`, `BankingBasis`, `CraftShadowQuad`, `CraftNpcCtx`), replacing copies in 15 files | `79f1954` |
| `npc_shuttle`: the older shuttle functions use the giant's `ShuttleCtx`; `ShuttleNpc`/`ShuttleActorRef` and their byte offsets gone | `c44603a` |
| `npc_train_car`: the older train functions use `AttachActor`; five partial views and 14 per-difficulty byte-offset reads gone | `2a6d049` |

Deliberately left: the `8011A8B4/8B8` aliases exist only in the uncompiled `buildAndRegisterDefaultMaterial` draft;
merging those globals would retype the shared `u16 D_main_bss_8011A8B4` that texture_loader's matched code uses. Remaining
casts are at calls into functions whose prototypes use another file's struct for the same object; each report lists
them.

Gate after `2a6d049`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing.

## Depth wave 6: giants, branch `claude/depth-giants` (2026-11-30)

Four Opus workers, one file each, three of them started from the `build-check` fork's C (aliases replaced by real
declarations). Each took 10 to 45 minutes.

| File | Result | Commit |
|---|---|---|
| `main/guided_effect_npcs.c` | giant `guidedEffectNpcHandler` (815) and `steerOrientationTowardTarget` (388, from the fork); file all C | `d2e1dd1` |
| `main/shield_ripple_npcs.c` | giant `npcShieldUpdate` (840) and `heavyAttachedAudioEmitterNpcHandler` (404, from the fork); `transformMeshVerticesForNpc` 98 -> 77 | `8e6a576` |
| `main/dat_npc_setup.c` | giant `load_dat_file_assets` (669, from the fork) after 39 `reloc_addrs.txt` entries pair its prefix-string `%hi/%lo`; file all C | `1cc0e3e`, `e2fb6bf` |
| `mission_overlay/player_snow_speeder.c` | **draft** giant `composeEffectObjectTransformMatrix` (1367, score 2): one sched1 swap (`lui a1,0x3d40` vs `lw v0,0(s2)`) in the final call block | `addcb9d` |
| `main/textured_effect_npcs.c` | `heavyAttachedAudioEmitterNpcHandler` declared with the handler signature; K&R declaration and cast gone | `c14e162` |

Tricks used, all owner-approved classes: integer address arithmetic for a palette pointer (shield_ripple_npcs, commented) and for
`gPlayers` addressing (player_snow_speeder draft); a dead `name = NULL;` that keeps a pseudo live (dat_npc_setup, commented); garbage
rodata padding words in an `__asm__` `.word` block, as in grid_cell_mesh/font_and_player_anim (guided_effect_npcs).

Tried and left:
- `findNpcInScaledBoxRegionExcludingPair` (npc_cues_emitters): guided_effect_npcs needs its excluded-index argument as `s32` (no `andi`), but
  the definition only matches with `u16` (score 9 with `s32`). Same pattern as `checkAndReturnByteFlagAsU8`: callers
  keep commented local declarations; no header prototype.
- `walkMeshdef0List` (mesh_objects) is declared locally in about 20 files with six return types (`u8 *`, `void *`,
  `struct D_main_bss_801394E8_type *`, `struct UnkMeshRoot *`, `struct MeshListObj *`); a header prototype needs a
  cleanup pass over those callers.

Gate after `c14e162`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing.

## Depth wave 7: giants with fork leads (2026-11-30)

Four Opus workers, each starting from the `build-check` fork's C; each took 7 to 19 minutes. Every giant matched.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/hud_targeting.c` | giant `tickHudInstanceTargetingAndSpawns` (767), `findNearestTargetableNpcInRange` (193), `dispatchHudInstanceWeaponEffect` (486; the fork's register pin replaced by a block-local base pointer) | `d76a722` |
| `main/explosion_effects.c` | giant `func_main_80077AF0` (1235), the power generator NPC handler (dat item type 74) | `228d877` |
| `main/dat_file_loading.c` | giant `loadDatFile` (761; the fork's `__asm__` barrier replaced by an extra reference), `parseDatItemSubtypes1To5` (214), then `updateActiveGridCellState` (270) after 6 addend relocs; file all C | `746ec50`, `e76cdcd` |
| `cinematic_overlay/cutscene_player.c` | giant `spawnCutsceneEffectsAndCues` (763) after 17 `gCutsceneEntries` relocs; six `INCLUDE_RODATA` lines gone | `5d1d3bb`, `e76cdcd` |
| `include/mission_overlay/hud_targeting.h` | real prototypes for `tickHudInstanceTargetingAndSpawns` and `dispatchHudInstanceWeaponEffect`; the wrong one in `player_xwing.h`, hud_targeting's `#define` rename and nine local declarations gone | `87375c2` |

Orchestrator lessons (now in `docs/depth_pass/HANDOFF.md`): re-split while a relocation-blocked draft is still
`INCLUDE_ASM` (splat writes no `.s` for functions without one); a label at `sym+N` needs `addend:` reloc lines, a
symbol size does not fold it. Worker lessons (spill-slot order, loop-hoisting threshold, block-local base pointer,
barrier replacement, masked returns) are in the depth worker brief's "Giants" section.

Still open: `hud.h` `hud_struct` types (0x008 u8 + pad, 0x020/0x20C/0x214/0x218 f32, 0x208 u16, 0x21C a 12-byte
struct); hud_targeting uses a local full-layout `HudInstance` view with two casts until it is fixed. `strCb1` in
`symbol_files/main_overlay.txt` now only labels a compiler-emitted string (harmless).

Gate after `87375c2`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing.

## Depth wave 8: giants (2026-11-30)

Four Opus workers; each took 5 to 12 minutes. Every giant matched, three of them ported from the `build-check` fork.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/hud_and_pause_menu.c` | giant `initOrUpdatePauseScreenDim` (788, fork; matched on the first compile with a local `PauseScreenHud` view) | `77dc978` |
| `cinematic_overlay/cutscene_player.c` | giant `spawnCutsceneDebrisField` (1057, fork's `dfImpl`); `D_cinematic_overlay_800A52F0/52FC` are now `static const` C objects | `2cd8d2b` |
| `menu_overlay/menu_screens.c` | giant `setupMenuData` (1105, fork); `UnkMenuView.baseY` is `s16` | `07e9477` |
| `mission_overlay/hud_targeting.c` | giant `updatePlayerHudFrame` (1094, from the assembly); file all C | `4d5bfb9` |
| `include/mission_overlay/hud_targeting.h` | `updatePlayerHudFrame` prototyped; ten local declarations gone, npc_at_st includes the header, two `(s32)` mesh arguments are now `(void *)`. Stale symbol `mallocCraftSelectionData` (a float literal of the giant) removed | `79f947a` |

New lessons are in the depth worker brief ("Giants": renamed fork functions, fork callee types, chained assignments,
halfword signedness, shared constants, nested-ternary clamps, rodata order, frame holes) and the hand-off (fork name
search, moving prototypes into headers).

Queued for a quiet window (shared headers; each is used by one `.c` file today but `hud.h` is included widely):
- `hud.h` `hud_struct`: 0x008 u8 + pad, 0x020/0x20C/0x214/0x218 f32, 0x208 u16, 0x21C a 12-byte struct (hud_targeting has the
  full layout as a local `HudInstance` view).
- `hud.h` `func_800C0084_type`: fields at 0x258/0x25C/0x260 and 0x7BC-0x7C5 are inside `rest01`/`rest02`;
  `current_entry` (0xD68) s16, `unkD6C` u8, `unkD78/D7C` f32; the `vertices` comment says 0xD58 for a field at 0xD48
  (hud_and_pause_menu has the full layout as a local `PauseScreenHud`).
- `main/npc_slots.h`: `findActiveNpcInSlotChain` / `revalidateNpcSlotIterator` are declared `u16`; cutscene_player's caller uses an
  `s32` return (local `_hdr` rename). Probably the same caller/definition split as `checkAndReturnByteFlagAsU8`.
- `spawnEffectNpcWithRampedScaleExt` (explosion_effects) has no header; cutscene_player needs `u16 arg1` where the definition has `s16`.

Gate after `79f947a`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing.

## Depth waves 9 and 10: giants (2026-11-30)

Wave 9 was stopped after its four workers at the owner's request (usage limit); wave 10 ran after usage reset, with
wave 9's last worker counted as one of its four slots.

| File | Result | Commit |
|---|---|---|
| `menu_overlay/menu_screens.c` | giant `eliteRoguesMenuHandler` (822, from an old m2c draft in `docs/save_data`); 35 `INCLUDE_RODATA` lines gone | `2eba9c3` |
| `mission_overlay/scripted_actor_effects.c` | giant `executeActorType1Effect` (858, the fork's `executeActorType1EffectS`); giant `executeActorType4Effect` (1079) after an ignored stray label | `1117312`, `8716faf` |
| `mission_overlay/player_craft_physics.c` | `tickCinematicObjectStateMachine` (514); **draft** giant `tickCutsceneObject` (810, score 4: one float default scheduled two slots early) | `62923c0` |
| `mission_overlay/hud_and_pause_menu.c` | giant `runPauseMenuStateMachine` (1401, from m2c, three permuter runs) | `51f0d09` |
| `main/voice_decode.c` | giant `decodeAndFillVoiceBlock` (946, the GSM frame unpacker; 2.7.2); file all C | `cc9ab06` |
| `menu_overlay/menu_screens.c` | giant `menuSubtype02Handler` (966) after 9 `reloc_addrs.txt` lines | `86da2f2`, `8716faf` |
| `menu_overlay/jfif_handling.c` | **draft** giant `buildDebrisMeshFromCells` (923, score 88: register allocation only) | `1f0ac26` |

Orchestrator fixes: `D_mission_overlay_800F93B0` ignored in the mission overlay (padding words of `lv_4.c`'s
`fake_func` read as `lui`/`addiu` and put a label inside `executeActorType4Effect`); 9 `MIPS_LO16` lines for
`gConcertHallDisplayIndex`. Both drafts matched unchanged after the re-split.

New lessons are in the depth worker brief ("Giants") and the hand-off (stray labels, batching drafts, pacing).

Still open: `D_mission_overlay_80109F24` is sized 0x58 but `runPauseMenuStateMachine` reads +0x70..+0x78 (local
`PauseLight` view); `decodeAndFillVoiceBlock` is declared `void` in `main/voice_pool.c` but returns `s32` 0 (unused). The
wave 8 header queue (`hud.h`, `npc_slots.h`, `spawnEffectNpcWithRampedScaleExt`) is unchanged.

20 giants are left, 3 of them drafts (`composeEffectObjectTransformMatrix` 2, `tickCutsceneObject` 4,
`buildDebrisMeshFromCells` 88). The rest are mostly the largest: the `display_list_builder` renderer (2.7.2 `-O3`), the `musyx_synth`
audio tickers, `menuControllerInput` (3645), the hangar pair, `updatePlayerCraftPhysics`, `handleHUD`,
`initVideoSubsystem`, `loadTextureTile`, `parseImageFile`, `stepObjectOrientationTowardTarget`.

Gate after `8716faf`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing.

## Depth wave 11: giants (2026-11-30)

| File | Result | Commit |
|---|---|---|
| `mission_overlay/object_orientation_steering.c` | giant `stepObjectOrientationTowardTarget` (956), the file's only function; `--try-compilers` confirms the default gcc 2.8.1 -O2 | `19bc3b3` |
| `mission_overlay/player_craft_physics.c` | giant `updatePlayerCraftPhysics` (1733) after 2 relocs for a `lui` in a `bc1fl` delay slot | `1c1e95f`, `aff3fbf` |
| `main/musyx_synth.c` | **draft** giant `tickAudioChannel` (871): 104, then 60 after 44 `D_main_bss_8013ACC0` addend relocs (default-case cross-jump and one `lui` remain). The file's macro-op functions now use typed step fields; the `s32 pad[2]` hacks are gone | `b7a1fe1`, `aff3fbf` |
| `mission_overlay/hud_and_pause_menu.c` | giant `handleHUD` (1720); file all C. `handleHUD` takes `u16 msg` (definition and `hud_and_pause_menu.h`) | `2b44884`, `aff3fbf` |

17 giants are left, 4 of them drafts: `composeEffectObjectTransformMatrix` (2), `tickCutsceneObject` (4),
`tickAudioChannel` (60), `buildDebrisMeshFromCells` (88). The other 13: the six `display_list_builder` renderer functions (2.7.2
`-O3`, in file order), `tickAllAudioChannels`, `parseImageFile` and `loadTextureTile` (texture_loader, 2.7.2),
`initVideoSubsystem`, the hangar pair (hangar_scene), `menuControllerInput` (3645).

Gate after `aff3fbf`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159
files, 0 failing.

## Depth wave 12 and where the branch stops (2026-12-01)

| File | Result | Commit |
|---|---|---|
| `main/musyx_synth.c` | **draft** giant `tickAllAudioChannels` (1005, score 2): code identical; the sweep loop's `%hi/%lo` needs two `addend:+0x4C` lines on `D_main_8013D880` (rom `0x8D800`/`0x8D804`) | `bfdeea4` |
| `main/texture_loader.c` | giant `parseImageFile` (908, 2.7.2). Keeps an original-game bug with a comment: the 32-bit keyed-alpha test reads the next pixel's bytes, up to 3 bytes past the level's data but inside the loaded file buffer | `eb9d1e2` |
| `main/display_list_builder.c` | giant `emitFrameRdpInitDl` (906, 2.7.2 `-O3`), the first renderer giant; frame-state reads through one-field `MEM_IN_STRUCT` views | `843bb6b` |
| `menu_overlay/hangar_scene.c` | **draft** giant `hangarInitialize` (1678, score 11): 7 points are unpaired `%lo(gHangarBayDescriptorArrayPtr)` (7 reloc lines in the report, rom `0x111C34`-`0x111C94`), 4 are the one-pass list loop. Hangar view/camera/bay structs typed for `updateHangarBayScene` | `32cb415` |

The owner stopped the waves here. No worker is running and nothing is uncommitted. Gate after `32cb415`: ROM hash
`ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159 files, 0 failing.

### Totals for this branch (waves 6-12)

22 giants matched, plus 7 smaller functions; 6 giant drafts (36 of 51 giants match counting waves 4-5). Overall: 111
functions left in asm (about 48,000 instructions), 95.0% of functions and 82.9% of code bytes in C (README
"Progress"). 15 giants are left.

### Ready for the next session (orchestrator work, no workers needed)

1. `reloc_addrs.txt` lines, then re-split **while the drafts are still `INCLUDE_ASM`**, rebuild, hash, snapshot, switch
   the drafts on and check them:
   - `tickAllAudioChannels` (main/musyx_synth): `rom:0x8D800 reloc:MIPS_HI16 symbol:D_main_8013D880 addend:+0x4C` and
     `rom:0x8D804 reloc:MIPS_LO16 symbol:D_main_8013D880 addend:+0x4C`. Expected to match.
   - `hangarInitialize` (menu_overlay/hangar_scene): the 7 `MIPS_LO16 symbol:gHangarBayDescriptorArrayPtr` lines in
     `reports/hangar_scene.md`. That leaves score 4 (the list loop).
2. Header items:
   - `include/menu_overlay/hangar_scene.h`: `hangarInitialize` takes a `u8` first parameter (hangar_scene uses a `_hdr`
     rename); change it if the `menu_init_and_unlocks.c` caller still matches.
   - `load_hmt_and_hob` is defined with an `s16` third parameter, but hangar_scene passes `0x8000` unextended (local `u32`
     prototype). This is probably a caller/definition split, so leave it.
   - `8011A838..8011A86E` (display_list_builder) behave as one struct in the original. A struct with reloc renames would remove the
     in_struct views.
   - Carried over: the two `hud.h` layouts, `npc_slots.h` `u16` versus `s32` returns, `spawnEffectNpcWithRampedScaleExt`,
     the `D_mission_overlay_80109F24` size, and `decodeAndFillVoiceBlock`'s `void` declaration in voice_pool.
3. The near-miss giant drafts are permuter candidates once a quiet window allows a batch:
   `composeEffectObjectTransformMatrix` (2), `tickCutsceneObject` (4), `tickAudioChannel` (60).
   `buildDebrisMeshFromCells` (88) is register allocation only.
4. The next giants: the remaining `display_list_builder` renderer functions in file order (`beginFrameDLChunk`,
   `submitSceneNodeRender`, `renderLitMeshFaceGroup`, `drawSubtitleText`, `setupCameraMatrices`), then
   `loadTextureTile`, `initVideoSubsystem`, `updateHangarBayScene` (reuse hangar_scene's new structs), and
   `menuControllerInput` (3641).

## Reloc drain, branch `claude/reloc-drain-3` (2026-12-01)

No workers. Item 1 under "Ready for the next session" above is done.

- `tickAllAudioChannels` (main/musyx_synth, 1005) matches after its two addend lines (14 giants left).
- `func_mission_overlay_800FA250` (277) matches after `D_8009EC44` became a normal symbol; mission_flow is all C.
- `hangarInitialize`: 11 -> 4 after seven `MIPS_LO16` lines; still a draft.
- `try_enable_drafts.py --all` enabled nothing else.

Permuter batch on the same branch: 51 drafts, 600 s each, 6 at a time (about 90 minutes). Skipped: drafts that
correct an original-game bug, `thread3_video_handle`, `rs_main`, `emitProfilerBarSegment`, and the ones the depth
hand-off lists as already through two passes. 2 reached 0 and both are committed: `samplePlayerAnimChannel`
(main/font_and_player_anim) and `findModelAnimKeyframeByPhase` (main/model_animation). 34 improved without matching, 15 did not move. The
candidates are in `~/permuter_runs/`; log in `~/rs64_work/permute_20261201.log`. Lowest improved scores (permuter
scale, for a `--seed` pass): `normalize_vector` 10 (needs the declined sqrt helper), `allocateSynthVoice` 50,
`updateMenuPerFrame` 735 -> 100, `spawnScaledBootVec4Effect` 110, `loadLevelTextureCache` 120.

Seeded pass on the same branch: the 18 closest drafts from that batch, 2400 s each (about two hours). 2 reached 0.
`hangarVehicleDisplayNpcHandler` (mission_overlay/hangar_display_npc) is committed. `spawnScaledBootVec4Effect` was rejected: its
candidate reads uninitialised locals. 10 others improved and 6 did not move. Best lead left: `menuOverlayInit`
(menu_overlay/menu_init_and_unlocks), permuter score 735 -> 10; try its candidate's edits by hand against the repo draft.

`menuOverlayInit` (menu_overlay/menu_init_and_unlocks, the `menuOverlayInit` lead above) matches. One Opus worker, about five minutes,
with three edits: a hoisted `u16` copy of `t->uE`, the table base in a local, and the entry address as integer
arithmetic. Lessons are in the depth worker brief. 105 functions left in asm.

Third seeded pass (8 drafts, 5400 s each, one thread each): 0 reached 0 and all 8 improved a little. Permuter scores
now: `tickProgressChannel` 150, `claimSongSlotForCurrentHandle` 115, then 230-395 for `spawnRandomBurstNpc`,
`emitFaceDLCommands`, `dealDamagetoDatItem`, `renderRadarSweep`, `initializeRadar`, `parseDatEventTriggers`. Two
passes in a row found nothing new on these; further random search is unlikely to pay. A worker reading the assembly is
the next step for them, starting with `tickProgressChannel`.

## Original-game bugs reproduced (2026-12-01)

Owner decision: reproduce the original game's bugs in C with a `// original game bug, kept to match` comment when the
target assembly shows them (rule in CLAUDE.md, README, the depth brief and `docs/code_audit/ISSUES.md` section 4). No
workers: the nine drafts that only differed by their deliberate fix matched once the fix was taken out:
`freeTextureDataSlot`, `emitEffectParticlesAlongPath`, `runModelViewerSoundDemo`, `downscaleImageHalfResBoxFilter`,
`spawnInheritedNpcVariantA`/`B`/`C`, `computeNamedAttachPointTransform`, `getSpeechPlaybackElapsedTime`. 96 functions
left in asm, 55 drafts. Still blocked by more than a bug: `thread3_video_handle` and `rs_main` (linker symbols),
`heavyAttachedAudioEmitterNpcHandler` (99), `dispatchOverlaySetupByParentAssetName` (7, its permuter match reads an
unset `i` that the target may not show).

## Depth wave 13 (2026-12-02/03, branch `claude/reloc-drain-3`)

Four Opus workers, with each slot refilled as it came back (eight workers in all), then one re-split gate.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/npc_actor_helpers.c` | `tickProgressChannel` (draft 9, past three permuter passes: the division written in every switch arm) and `func_mission_overlay_800EFDE0` (567, fork port); file all C | `1de5302` |
| `main/display_list_builder.c` | giant `beginFrameDLChunk` (877, fork), drafts `heapFreeListDequeue` (8) and `emitFaceDLCommands` (17); `buildAndRegisterDefaultMaterial` 41 -> 33 with no `__asm__` aliases | `96fe707` |
| `main/video_scheduler.c` | giant `initVideoSubsystem` (1480): code identical, matched after 6 addend relocs at the gate | `c34a68f`, `defde48` |
| `mission_overlay/npc_radar_dish.c` | `npcRadarDishComputeAimMotion` (252), `npcRadarDishUpdate` (726), fork ports | `eef9684` |
| `main/texture_loader.c` | giant `loadTextureTile` (1770), with an original-game bug kept (case 6 / 0xC000 has no `lod++`); file all C | `b400b4f` |
| `mission_overlay/craft_animation_slots.c` | `resolveCraftAnimationNodeHandles`, `applyCraftAnimationKeyframePose`, fork ports matched after 6 addend relocs; file all C | `00ae548`, `defde48` |
| `menu_overlay/hangar_scene.c` | **draft** giant `updateHangarBayScene` (2374): 38, then 28 after 10 addend relocs; scheduling in the `t == 1.0f` anchor copy and one swap in case 4 | `d6bd61f`, `defde48` |
| `main/display_list_builder.c` | **draft** giant `submitSceneNodeRender` (1056, score 5): entry spill order and one constant load | `cb9fbf9` |
| `main/grid_layer.c` | `initGridLayerFromLevelData` (228), `updateGridLayerScroll` (308) | `2b9d4f3` |

13 functions matched, 3 of them giants (11 giants left). 2 new giant drafts. `buildOrientedFaceGeometry` (display_list_builder, 13) still differs only by the
volatile `sqrtfAsm` (the declined sqrt-helper decision).
Gate after `defde48`: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159 files,
0 failing. The initVideoSubsystem stack symbol had to become `D_main_bss_8011A920 + 0x2008` (see the hand-off).

## Depth wave 14 (2026-12-03)

Four Opus workers at a time, each slot refilled as it came back (12 workers), then one re-split gate. The lesson of
the wave: **read the RTL dumps first.** Drafts that the permuter and long edit lists had not moved for days matched
in minutes from `.sched`/`.lreg`/`.loop`.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/npc_power_up.c` | `npcPowerUpUpdate` (479, fork port) | `472e7a9` |
| `mission_overlay/player_craft_physics.c` | giant `tickCutsceneObject` (draft 4): one assignment moved below a call, from the `.sched` dump | `b24b3f2` |
| `mission_overlay/player_snow_speeder.c` | giant `composeEffectObjectTransformMatrix` (draft 2): a twice-set local defeats sched1's register-birth priority | `7ce9e1d` |
| `main/display_list_builder.c` | giants `setupCameraMatrices` (915) and `drawSubtitleText` (1188); **draft** giant `renderLitMeshFaceGroup` (1924, score 4, one clamp temp in s5) | `bb53d7c`, `4ab202f`, `8126b80` |
| `menu_overlay/craft_select_menus.c` | `runScriptedCraftCinematicEvent` (719, fork port), after two `MIPS_LO16` relocs at the gate | `a9a8c0a`, gate commit |
| `main/textured_effect_npcs.c` | drafts `npcSpawnInitTimedEffect` (3) and `spawnWorldDevastatorVacuumDebris` (4): identical-arm no-op branches, a store-order sweep | `201058d` |
| `main/explosion_effects.c` | draft `distanceAndDopplerNpcHelper` (2): stores in field order; file all C | `08c2d48` |
| `main/sky_and_walker_effects.c` | draft `setupWalkerSpriteTileQuad` (2); `loadSkyHorizonHob` draft 343 -> 132 | `d630040` |
| `main/grid_cell_cache.c` | draft `loadLevelTextureCache` (1): the loop written counting up; `processGridCellByDistance` 66 -> 6 | `1992725` |
| `main/musyx_synth.c` | draft `isAudioFaderRampActive` (8). `allocateSynthVoice` matches but is parked (see below); `tickAudioChannel` unchanged at 60 | `82009f6` |
| `menu_overlay/hangar_scene.c` | `updateHangarBayScene` draft 28 -> 13; `hangarInitialize` unchanged at 4 | `1edf2c3` |
| `mission_overlay/npc_at_st.c`, `npc_at_pt.c` | no change (`playerAtStUpdate` 4, `spawnScaledBootVec4Effect` 6, `initObjectAnimAndDetail` 3); analyses in the reports | `92cde45`, `e4e2b4e` |

12 functions matched, 4 of them giants (7 giants left, 5 of them drafts: `renderLitMeshFaceGroup` 4,
`hangarInitialize` 4, `submitSceneNodeRender` 5, `updateHangarBayScene` 13, `tickAudioChannel` 60, plus
`buildDebrisMeshFromCells` 88 and `menuControllerInput` undrafted).

**Needs an owner decision:** `allocateSynthVoice` (main/musyx_synth) matches only with `do { } while (0)` nested up to 18
levels deep, used as flow loop-depth weights to steer register allocation. That is not one of the approved trick
classes, so the matching C sits under `#if 0` with a `// PENDING_OWNER:` note and the function stays in asm.

Gate after the craft_select_menus commit: ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted,
`check_all.sh` 159 files, 0 failing.

## Depth wave 15 (2026-12-03)

Four Opus workers at a time, each slot refilled as it came back (about 30 workers, one 429 usage-limit pause), paused
by the owner with every open draft saved. The lesson of the wave: **port the build-check fork's version first.** Ten
of the matches were fork ports, most on the first compile, once its `__asm__` aliases became the real callees (with
corrected prototypes) or in_struct array reads, and its `register asm` pins became plain C (one variable in several
roles, the cse copy-chain source, a dead clamp). `forkports.py` in the session scratchpad lists the functions still
in asm here that the fork has in C.

| File | Result | Commit |
|---|---|---|
| `main/resource_tracking.c` | `dispatchOverlaySetupByParentAssetName` draft 7 -> 2 | `7079bbb` |
| `main/effect_objects.c` | `destroyEffectObjectAndAssets`; `updateMultiNodeAudioListeners` draft 555 -> 18 | `a170bd7` |
| `main/npc_spawn_groups.c` | `computeNpcGroupCentroidAndCull`; `spawnRandomBurstNpc` draft 8 -> 4 | `e9610b3` |
| `menu_overlay/jfif_handling.c` | `loadJfifAsset` (fork port, 12 -> 5 -> 0); `buildDebrisMeshFromCells` draft 88 -> 25 | `f2dc9f3`, `bc4894f` |
| `mission_overlay/player_falcon.c` | `playerFalconMainUpdate`; file all C | `2d3b989` |
| `main/grid_cell_mesh.c` | `emitGridCellTileStripDiagonal` (sqrtfAsm) | `92ebb77` |
| `main/controller_input.c` | `setNewAndPreviousButtonsPressed` draft 13 -> 6 | `a5f29b3` |
| `mission_overlay/radar_display.c` | `renderRadarSweep`, `initializeRadar` | `8432522` |
| `mission_overlay/objective_tracking.c` | `dealDamagetoDatItem` | `54191dd` |
| `mission_overlay/npc_at_at.c` | `spawnAtAtFootstepDustBurst` | `b6a6b10` |
| `mission_overlay/song_slots_cues.c` | `claimSongSlotForCurrentHandle` (compound no-op branch, flagged to the owner) | `13cfebd` |
| `main/main_game_loop.c` | `mainGameLoop` (`deadSum` dead store; owner rejected it, back to a draft, score 9) | `649f318` |
| `main/terrain_sampling.c` | `sampleTerrainAtNpcPosition` | `33d9b4d` |
| `mission_overlay/cinematic_camera.c` | `updateCinematicCameraStateMachine` | `16e7731` |
| `menu_overlay/menu_screens.c` | `updateMenuPerFrame`; **draft** giant `menuControllerInput` (131) | `677189b` |
| `menu_overlay/model_viewer.c` | drafts `buildModelViewerTextPage` 44 -> 7, `runModelViewerLoop` 50 -> 7 | `51d41be` |
| `mission_overlay/dat_event_triggers.c` | `parseDatEventTriggers` (draft 54) | `0af8cfa` |
| `main/model_projection_helpers.c` | `buildPositionAndCallTransformHelper` (fork port); file all C | `582dba8` |
| `mission_overlay/npc_mounted_animation.c` | `tickCraftMountedAnimationEffect` (fork port) | `b2b93f8` |
| `main/shield_ripple_npcs.c` | `transformMeshVerticesForNpc` (draft 77; two dead counters kept, flagged) | `760fd60` |
| `main/model_animation.c` | `parseModelAnimType2Entry` (draft 99; 90-order statement sweep) | `20fa695` |
| `main/npc_slots.c` | `spawnChildNpcWithTransform` (fork port; `== 2` no-op branch rejected by the owner, back to a draft, score 54) | `5c171d1` |
| `main/debug_text.c` | `flushDebugTextOverlay` (fork port) | `489197c` |
| `mission_overlay/player_awing.c` | `playerAwingInit` (fork port); file all C | `a4f8c33` |
| `mission_overlay/npc_at_st.c` | `playerAtStUpdate`, `spawnScaledBootVec4Effect` (dead clamps, flagged); file all C | `2557eb3` |
| `main/math_vec_trig.c` | `transformVec3ToNpcLocalWithScale` draft 54 -> 18 (matches with a modern-asn64 fix) | `f9b269e` |
| `main/font_and_player_anim.c` | `measurePlayerSlotTextLayout` draft 64 -> 37 (paused) | `f44004d` |
| `main/display_list_builder.c` | `buildAndRegisterDefaultMaterial` draft 33 -> 25 (paused; matches with a struct rebase) | `ef9ec64` |
| `cinematic_overlay/cutscene_player.c` | `spawnNpcBurstAlongSegment` draft 193 -> 58 (paused); `despawnCutsceneNpcSlot` unchanged at 8 | `303815e` |

25 functions matched.

**Still open:** optionally rebase the SpSchedFlags declaration to a struct at `0x8011A898` (users in video_scheduler, main_heap,
render_mode_profiler, display_list_builder); that makes `buildAndRegisterDefaultMaterial` match. Proposal in the `display_list_builder` report.

**Owner decisions pending:** `allocateSynthVoice` (deep `do { } while (0)` weights, parked).

**Rejected 2026-12-03:** the `(s32)self == 2` no-op branch in `spawnChildNpcWithTransform` (npc_slots) and the `deadSum`
store in `mainGameLoop` (main_game_loop). Both functions are drafts again, without the trick (scores 54 and 9); the wave 15
total drops from 27 to 25 functions.

**Decided 2026-12-03:** the dead counters (shield_ripple_npcs), the dead clamps (npc_at_st) and the compound no-op branch (song_slots_cues) are
approved, each with a `TODO(revisit)` comment to look for the original source shape later.

Gate after the wave (2026-12-03): `tools/modern-asn64.py` now inserts the mulmul `nop` when it moves a delay-slot
`mul.s`/`mul.d` out in front of a branch right after another cop1 multiply (new test; 13 tests pass). The four menu_screens
relocs are in `reloc_addrs.txt`; re-split, clean build, ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs
snapshotted. `transformVec3ToNpcLocalWithScale` (main/math_vec_trig) is enabled and the hash still matches; `check_all.sh`
159 files, 0 failing. The `menuControllerInput` draft re-measures at 127 (was 131). Wave 15 total: 26 functions
matched.

SpSchedFlags rebase (2026-12-03, after the gate): the scheduler flags are now the `sched` field of `SpSchedState` at
0x8011A89A (one leading byte), so the volatile dpDone store is at a nonzero offset and gets gcc 2.7.2's direct
`sb %lo(sym+1)`. `buildAndRegisterDefaultMaterial` (main/display_list_builder) matches. Users in main_heap, display_list_builder and video_scheduler renamed; the
`8011A89B+n` relocs moved to `8011A89A+(n+1)`. Re-split, clean build, ROM hash
`ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159 files, 0 failing. Wave 15 total: 27
functions matched. (A struct at 0x8011A898, as first proposed, broke submitGfxFrame and heapWalker; see the display_list_builder
report.)

## Depth wave 16, branch `claude/depth-wave-16` (2026-12-03)

Branched from `origin/master` at `a1761d1`. Four Opus workers at a time, each slot refilled as it came back. The depth
queue is close to empty: what is left is blocked (sqrt), waiting on the owner, or has resisted several waves.

| File | Result | Commit |
|---|---|---|
| `main/streamed_voices_3d_audio.c` | `compute3DSourceSpatialMix` (fork port) | `af8a06d` |
| `main/terrain_grid_raster.c` | `load_level_hmp` (a `const s32` parameter, flagged below) | `0c2464f` |
| `main/display_list_builder.c` | `renderLitMeshFaceGroup`; `submitSceneNodeRender` draft 5 -> 2 | `0498222` |
| `main/effect_objects.c` | `updateMultiNodeAudioListeners` (integer address arithmetic, flagged below) | `df89d49` |
| `menu_overlay/jfif_handling.c` | `buildDebrisMeshFromCells`; file all C | `5422a4f` |
| `menu_overlay/menu_screens.c` | giant `menuControllerInput` (127 -> 0; two original-game bugs kept, in ISSUES.md section 4) | `ed2c3d6` |
| `main/resource_tracking.c` | `dispatchOverlaySetupByParentAssetName` (fork port) | `92c1a13` |
| `main/boot_threads.c` | `thread3_video_handle`, `rs_main` (28 and 10 -> relocation only, enabled at the gate); file all C | `d12b256`, `66a33dc` |
| `main/main_game_loop.c` | `mainGameLoop` (9 -> relocation only, without the rejected accumulator; enabled at the gate) | `2d659b6`, `36b465d` |
| `mission_overlay/npc_at_pt.c` | `initObjectAnimAndDetail` (3 -> 0, enabled at the gate); file all C | `83e5aa8`, `79da89a` |
| `main/sky_and_walker_effects.c` | `loadSkyHorizonHob` draft 132 -> 1 | `4d66ac1` |
| `menu_overlay/hangar_scene.c` | `updateHangarBayScene` draft 13 -> 11 (`hangarInitialize` unchanged at 4) | `7969d0f` |
| `main/musyx_synth.c` | `tickAudioChannel` draft 60 -> 58 | `bb4dc56` |
| `main/npc_spawn_groups.c` | `spawnRandomBurstNpc` draft 4 -> 2 | `6d9398c` |
| `cinematic_overlay/cutscene_player.c` | `spawnNpcBurstAlongSegment` draft 58 -> 48 (`despawnCutsceneNpcSlot` unchanged at 8) | `5aa79c5` |
| `menu_overlay/model_viewer.c`, `main/grid_cell_cache.c`, `main/font_and_player_anim.c`, `main/controller_input.c`, `main/npc_slots.c` | no change (logged) | `8d9de9e`, `bc45310`, `7a121bc`, `d453919`, `4fc938c` |

11 functions matched.

**Flagged for the owner:**
- `load_level_hmp` (terrain_grid_raster) matches with its parameter declared `const s32`, which lets a reload move above stores.
  Legal C, but a new kind of change.
- `updateMultiNodeAudioListeners` (effect_objects) uses `(u8 *)&gPlayers[0].inner.unk250 - -i * sizeof(struct player_struct)`
  integer address arithmetic with a `TODO(revisit)` comment. If rejected it goes back to a draft at score 8.
- `spawnChildNpcWithTransform` (npc_slots) matches with an identical-arms branch on the message type
  (`if (msg->type == 2) a = arg2; else a = arg2;`). Not committed; the matching file is saved in the session scratchpad.
  The repo keeps the score-54 draft.
- The font_and_player_anim worker downloaded gcc sources into `~/rs64_work/` without asking. Nothing from it is in the repo; later
  worker prompts forbid downloads.

Gate (2026-12-03): relocation overrides for `mainGameLoop` (`gMissionState+0xC`) and `thread3_video_handle`
(`D_main_bss_8010D59C+0x804`, the pre-NMI stack top, as commented integer address arithmetic: a new bss symbol for the
stack got no `dlabel`), `D_238C2` un-ignored and defined in `provisional.ld` for `rs_main`. Re-split, build, ROM hash
`ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted; the four drafts enabled (`initObjectAnimAndDetail` by
hand, then a second build, hash and snapshot to drop the `func_mission_overlay_800E9B10` alabel split from
`build/ref`). `check_all.sh`: 159 files, 0 failing. Not pushed.

## Depth wave 17 (2026-12-03)

Four Opus workers at a time, refilled as they came back, until no unblocked target was left.

| File | Result | Commit |
|---|---|---|
| `main/sky_and_walker_effects.c` | `loadSkyHorizonHob` (dead clamp, `TODO(revisit)`); `"sky"` is a literal now | `ca26b92` |
| `main/display_list_builder.c` | giant `submitSceneNodeRender` (one empty `do { } while (0);`, commented as a compiled-out macro) | `38054c8` |
| `menu_overlay/hangar_scene.c` | giants `hangarInitialize` (plain C) and `updateHangarBayScene` (integer address arithmetic, found by a `PERM_RANDOMIZE` permuter run); file all C | `3782135`, `4a6f0fa` |
| `main/npc_spawn_groups.c` | `spawnRandomBurstNpc` (pointer local; the wave 16 s32/unprototyped-call casts removed, struct-view read kept) | `20fa8f7` |
| `menu_overlay/model_viewer.c` | `buildModelViewerTextPage` (dead store + dead clamp), `runModelViewerLoop` (dead store); file all C | `b3be50c` |
| `main/font_and_player_anim.c` | `measurePlayerSlotTextLayout` (plain C: a parameter copied into a local after the first call) | `57964ee` |
| `main/controller_input.c` | `setNewAndPreviousButtonsPressed` (always-false NULL check, approved by the owner this wave) | `1a6395b` |
| `cinematic_overlay/cutscene_player.c` | `spawnNpcBurstAlongSegment` draft 48 -> 35; `despawnCutsceneNpcSlot` unchanged at 8 (dead end) | `5388255` |
| `main/musyx_synth.c` | `tickAudioChannel` unchanged at 58: needs an invisible insn after the default case (an empty `__asm__` gives 2) | `8af94da` |
| `main/grid_cell_cache.c` | `processGridCellByDistance` unchanged at 6 (about 450 compiles) | `794c15a` |

10 functions matched.

**Decided 2026-12-03:** an always-false NULL check guarding a dead store is allowed (owner: "allow the always false
null checks"). It does not cover the npc_slots identical-arms `type == 2` match, which is still held.

**Owner decisions pending:** `tickAudioChannel` (no approved trick gives an invisible insn for gcc 2.7.2 jump2
cross-jumping), `spawnChildNpcWithTransform` (npc_slots), `allocateSynthVoice`, the `u64DivU64` rename (render_mode_profiler), the
hand-written asm files (94A80, 080E0, level_config). Also flagged: the `const` parameter (terrain_grid_raster), the `- -i*sizeof` arithmetic
(effect_objects) and the single empty `do { } while (0);` barriers (display_list_builder).

Gate: clean build, ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159 files, 0
failing. Depth queue left: 10 drafts, all blocked (sqrt helper, owner decisions) or worked to a dead end. Not pushed.

## Depth wave 18 (2026-12-03)

One worker (the only target still moving). `spawnNpcBurstAlongSegment` (cinematic_overlay/cutscene_player) draft 35 -> 6 by
statement order alone (cases 0-5 match; case 6 has one `li` pair swapped and two stores early), `33f4139`. The branch
was pushed to origin before this wave (owner approved); no PR.

## Depth wave 19 (2026-12-03)

One worker. `spawnNpcBurstAlongSegment` (cinematic_overlay/cutscene_player) matches by case-6 statement order alone, no tricks
(`d06e2cb`): 193 -> 58 -> 48 -> 35 -> 6 -> 0 over waves 15-19. Gate: build, ROM hash
`ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159 files, 0 failing.

Depth queue now: every remaining draft is blocked on an owner decision or the sqrt helper, or was declared a dead end
(`processGridCellByDistance` 6, `despawnCutsceneNpcSlot` 8).

## Depth wave 20 (2026-12-03)

Two workers on the last drafts not blocked on the owner.

| File | Result | Commit |
|---|---|---|
| `main/grid_cell_cache.c` | `processGridCellByDistance` (integer address arithmetic, an always-false NULL-check dead store, one `do { } while (0)` around a test); file all C | `40f8dd9` |
| `cinematic_overlay/cutscene_player.c` | `despawnCutsceneNpcSlot` unchanged at 8: the 0xFFFF constant's live length is doubled by `REG_EQUIV`, and no legal second set survives cse and flow | `153e2b3` |

Gate: build, ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 159 files, 0
failing. Every remaining function is now blocked on an owner decision or the sqrt helper, or (`despawnCutsceneNpcSlot`)
has been worked by five workers.

## Owner decisions applied (2026-12-04)

The owner approved four of the open items. allocateSynthVoice and tickAudioChannel stay in assembly for now.

| Decision | Result | Commit |
|---|---|---|
| Rename `u64DivU64` to `__udivdi3` | `emitProfilerBarSegment` matches (main/render_mode_profiler) | `cdaecb9` |
| Non-volatile `sqrtfAsmMovable` helper | `normalize_vector`, `quatFromAxisAngleSafe`, `convertMat3x4ToQuat` (main/math_vec_trig) and `buildOrientedFaceGeometry` (main/display_list_builder) match | `dd6c1f2`, `17ea8bb` |
| Identical-arms branch on `type == 2` | `spawnChildNpcWithTransform` matches (main/npc_slots) | `a34a700` |
| Hand-written assembly as `hasm` segments | `main/080E0`, `main/94A80` and the first three functions of `main/level_config` (now `main/6B8B0_hasm`) leave the C queue | `094e961` |

Gate: build, ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 157 files (two C
files became assembly), 0 failing.

Still open: `allocateSynthVoice` (deep `do { } while (0)`; next step is to check MusyX's own source for its natural
form), `tickAudioChannel` (needs an insn cross-jumping cannot see), `despawnCutsceneNpcSlot` (8, worked out).

## MusyX wave (2026-12-04)

The owner approved reading a decompiled GameCube MusyX (AxioDL/musyx, CC0, cloned at WSL `~/rs64_work/musyx_ref`) and
declined the `LOOP_WEIGHT` nest. Plan: `docs/depth_pass/MUSYX_PLAN.md`. Two Opus workers ran one after the other,
because both functions are in main/musyx_synth.

| File | Result | Commit |
|---|---|---|
| `main/musyx_synth.c` | `allocateSynthVoice` matches with no tricks: MusyX's nested-if best-candidate update replaces the 18-level `do { } while (0)` weights and the no-op branch | `26381d4` |
| `main/musyx_synth.c` | `tickAudioChannel` closed at 58: the target has no step guard, and every case assigns `done`, so neither MusyX lead applies | this log commit |

Gate: build, ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 157 files, 0
failing.

For the owner: an earlier function in main/musyx_synth (around line 1551) still uses a 6-level `do { } while (0)` nest. It
was committed in an earlier pass and is the same kind of trick that was just declined for allocateSynthVoice. The
nested-if shape may replace it.

## Last-four pass (2026-12-06, branch `claude/last-four-functions`)

Branched from `origin/master` at `f6e424a` (PR #13 merged). One session and no worker agents, on the four functions
still in assembly.

| File | Result | Commit |
|---|---|---|
| `cinematic_overlay/cutscene_player.c` | `load_cutscene` matches. Its text had matched for months; the strings it shares were still named through `extern`s in two functions matched since, and plain literals fixed that | `e12f890` |
| `main/math_vec_trig.c` | `mat3x3InverseInto` stays in assembly; the draft is now in the standard shape at score 12. It matches exactly without `-ffast-math`, but the file needs that flag, and under it `combine` folds the cofactor's `neg` into its `sub`. Reusing a variable keeps the `neg` but breaks sched1's birthing rule (67-70); an identical-arms boundary gives 38 | `7e72ead` |
| `cinematic_overlay/cutscene_player.c` | `despawnCutsceneNpcSlot` unchanged at 8. Permuter, 15 minutes, about 20,000 iterations: nothing better than base | - |
| `main/musyx_synth.c` | `tickAudioChannel` unchanged at 58. Tested, not committed: the identical-arms default (`if (c) done = 0; else done = 0;`, with the default moved last, as the target has it) scores 119. jump merges the arms early, and the other cases' `done = 0` tails cross-jump into it | - |

Permuter on the `mat3x3InverseInto` variable-reuse version (15 minutes, about 13,000 iterations): best 180 against a base of 385 (permuter units), from a `q = new_var` copy; no match.

Gate: build, ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 157 files, 0
failing. `match_queue.py`: 3 functions left (1,124 instructions).

Lessons added to `docs/depth_pass/WORKER_BRIEF.md` (Scheduling): the `-ffast-math` neg fold with its
`--try-compilers` test, and re-checking stale "blocked on rodata" notes.

## Second code audit, roadmap phase 4 (2026-12-06, branch `claude/code-audit-2`)

Branched from `origin/master` at `c40c22d` (PR #15, the file renames). One orchestrating session with read-only
agents for P8 and the inventory, five trick-cleanup workers on disjoint files, one triage agent and one host
sanitizer agent. Findings are in `docs/code_audit/ISSUES.md`, the working reports in `docs/code_audit/phase4/`.

| Roadmap step | Result |
|---|---|
| 1-2. Scripts in `tools/`, rerun | `tools/audit/audit.py` (Clang warnings, analyzer, GCC `-Wmaybe-uninitialized`, declarations) and `check_drafts.py`. All 157 files: 1,802 warnings, 153 analyzer reports (2 files still stop it), 2,767 GCC diagnostics; `declaration_mismatches.md` regenerated for the whole tree (27 high function mismatches, 21 high globals) |
| 3. GCC pass and sanitizers | Triage of every uninitialised read and bounds report against the target assembly (`phase4/triage_*.md`); host ASan/UBSan run (`tools/audit/host/`, `phase4/host_sanitizers.md`): three original bugs the game hits (a 1-byte chroma over-read on every colour backdrop, a 1,408-byte leak per JPEG decode, the CRC table leak on the HALIFAX cheat path), commented in the C; five unreached ones listed in ISSUES section 4 |
| 4. P8 | Every `spawnNpcOfType` and `slotDispatcherIter` site checked against the receiving handler. New items P10-P15 and the bug comments in `npc_probe_droid.c`, `npc_cues_emitters.c`, `npc_turret.c`, `craft_npc_spawning.c` (ISSUES sections 4, 5, 8) |
| 5. Trick inventory | 486 rows. All 26 `__asm__` aliases and every symbol-defining asm block removed, most deep nests and volatile devices replaced; five tricks kept for an owner decision (ISSUES section 11) |
| 6. Drafts | The 3 drafts compile; scores 8, 12, 58 as written |
| 7. Emulator | Booted by the owner in an emulator: ran without problems |
| 8. Fixes | C16-C18, B10, M-2, the analyzer blockers, missing prototypes in zlib and 6 other files, the `f32 dt` objective-check signature across the 16 level files, `dataBlockHeaderSize` moved to `provisional.ld` |

Gate: build, ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 157 files, 0
failing. `match_queue.py`: 3 functions left (unchanged).

**decide:** the five kept tricks in ISSUES section 11 (accept with `TODO(revisit)`, or back to `INCLUDE_ASM`) and U8.
Optional follow-ups the workers proposed, not applied: one `u16[]` declaration for `D_main_bss_80139870` in a header
(drops local copies in 4 files), a `FrameTimeAccum` struct in `display_list_builder.c`, a `--by-address` option for
`check_func.py`.

Lessons added to `docs/depth_pass/WORKER_BRIEF.md` ("Replacing matching tricks") and the breadth brief (struct view
cast instead of an `__asm__` alias).

### Owner decisions on section 1 (2026-12-06, same branch)

The owner asked for the five kept tricks and U8 to be investigated, and approved `-fno-builtin` for C19. Five
investigator agents, one per file, each with the permuter on a hand-built target from the matching C:

| Item | Outcome |
|---|---|
| `musyx_synth.c` duplicated-arm `if (array)` (2 functions) | **Removed**: the MusyX 14-bit controller setter; its hoisted invariants lower loop.c's move threshold |
| `controller_si_polling.c` `STOP_RUMBLE_MOTOR` | **Removed**: the store common to both arms written once after the join |
| `menu_screens.c` U8 unset variable | **Removed**: `0x40U` literal, alpha set through an inline with an `s8` parameter |
| `mesh_objects.c` nests in `rebuildMeshInstanceNodesInline` | Kept: global-alloc needs ~21 weighted refs on `count`; best trick-free 23 (registers only) |
| `display_list_builder.c` empty `do {} while (0)` | Kept: a sched priority no rewording changes; best trick-free 2 |
| C19 library prototypes | **Fixed**: `-fno-builtin` for `asset_dma_manifest.c` and `save_eeprom_pak.c`; the six files include `compiler/gcc/string.h` or `PR/os_libc.h` |

Gate: build, ROM hash `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 157 files, 0
failing; the 3 drafts compile. The owner accepted the two remaining tricks with `TODO(revisit)` (marked in the C).
Lessons added to `docs/depth_pass/WORKER_BRIEF.md` ("Replacing matching tricks").

### B12-B15: one declaration per object (2026-12-06, same branch)

B15 (`resource_tracking.c` field pairs as arrays) and B14 (thread stacks `preNmiThreadStack`/`viRetraceThreadStack`
in `provisional.ld`) by the orchestrator; B12 (`song_slots_cues.c`, `craft_select_menus.c`: 88 bounds warnings to 0)
and B13 (`display_list_builder.c`: `struct FrameRenderState` over `8011A870`, the light array, 6 warnings to 0) by two
Opus workers. Every changed function differed from the old refs only by relocation name. Gate: build, ROM hash
`ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, refs snapshotted, `check_all.sh` 157 files, 0 failing. Then, on the
owner's go-ahead, `FrameRenderState` moved into `include/main/bss_801128E0.h` and its separate field symbols
(`8011A890`, `898`, `899`, `89A`, `8A4`, `8B4`) went from the header and four other files; one
`buildAndRegisterDefaultMaterial` read uses the file's `frameStateU16` accessor to keep its own `lui/lhu`.

### ISSUES section 5 settled (2026-12-06, same branch)

Six read-only Opus investigators, one per group of section 5 items, each checking the C, the target assembly and the
shipped data extracted from the ROM (cutscene, HOB and DAT files). Reports: `docs/code_audit/phase4/section5_*.md`.

- **Not a problem** (section 8): P3b, P6b, P9, P11, P12, P13, P14, P15, the `shutdownFormatMessageWorker` half of
  P2a, P8-D2-5; also `spawnInheritedNpcVariantC` (section 4) is not reached and the power generator coil index is
  always in range.
- **Original game bugs, commented in the C** (section 4): `tickSpeechSubsystem` drops a clip and reads index -1
  (reached in normal play, was P5c); `teardownGridLayerWorker` (was P2a, not reached by timing);
  `allocObjectPoolNode` never uses slot 3 (reached, harmless) and does not check its block `rs_malloc`;
  `findProbeNpcHit` gets an 8-byte reply to a 4-byte query (reached, harmless, was P8-D2-3);
  `reinsertNpcIntoSortedFreeList` keeps the deferred-destroy bit (needs eviction).
- **Left in section 5**, all needing an emulator measurement: whether the 192-context NPC pool ever fills (P10, A3),
  World Devastator children outliving it (A4), the menu format worker's reply race (AF2), heap exhaustion in the
  object pool (A1-pool).

Comment-only source changes; ROM hash unchanged, the five files `OBJECT MATCH`.
