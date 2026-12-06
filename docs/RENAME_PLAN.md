# Source file renames

**Status: done on 2026-12-06** (branch `claude/rename-source-files`). The C files that were named by ROM offset now
have descriptive names. The proposal was written on 2026-12-01 and re-checked against the code on 2026-12-06, when
all but three functions were in C; the table below is the final mapping, so every new name can be traced back to its
splat segment and ROM offset. Nothing here was checked against the game itself.

## How the names were chosen

- Names are `snake_case`, describe what the file mostly contains, and stay in the file's segment folder.
- A name says what the file is **mostly** about. Many files are ROM-offset blocks that mix several jobs, so the
  confidence column says how well the name fits.
- Existing descriptive names are kept: `jfif_handling`, the `level_objective_handling/lv_*` files and the zlib files.
  The `lv_*` letters are level IDs that have not been matched to mission names yet; rename them after that is done.
- `intro_crawl_handling.c` was renamed too: every function in it belongs to the model viewer.
- Every new name is unique inside its segment and does not match a game-wide header in `include/*.h`. A segment
  header named like one (the first try, `mission_overlay/radar.h`) shadows it: `#include "radar.h"` inside
  `include/mission_overlay/radar.h` finds the file itself first, and the build breaks.
- Hand-written assembly segments (`main/080E0`, `main/192E0`, `main/25480`, `main/8F970`, `main/94A80`, `main/9E3D0`,
  `main/6B8B0_hasm`) and data or bss segments named by address keep their names; they are not C files.
- `mission_overlay/0E4C70.c` became `unidentified_0E4C70.c`: its one function is an NPC handler that has no name yet.

| Confidence | Meaning | Files |
|---|---|---:|
| High | the functions clearly share one job | 57 |
| Medium | one main job with some unrelated functions | 52 |
| Low | mixed contents, a tiny file, or a guess; rename again when more of the code is understood | 18 |
| Keep | already descriptive, unchanged | 30 |

## Changes from the 2026-12-01 proposal

| File | Proposed | Final | Why |
|---|---|---|---|
| `main/080E0.c`, `main/94A80.c` | `math_int_helpers.c`, `musyx_rate_math.c` | (not renamed) | now hand-written `hasm` segments, not C files |
| `main/07F80.c` | `periodic_callback.c` (Low) | same name, Medium | it also has `installPeriodicCallback` now |
| `main/4D900.c` | `effect_object_transforms.c` | `effect_objects.c` | shorter; the transform helpers serve the effect objects |
| `main/61FC0.c` | `font_and_text_anim.c` | `font_and_player_anim.c` | the animation half drives player-slot channels, not text |
| `main/6B8B0.c` | `level_config.c` (Low) | same name, High | the collider and decryption helpers moved to `main/6B8B0_hasm` |
| `main/84830.c` | `musyx_sequencer.c` | `musyx_synth.c` | it is the synth voices and macro interpreter; the sequencer is `song_sequencer.c` |
| `mission_overlay/0AEFF0.c` | `craft_physics_cutscene.c` | `player_craft_physics.c` | the craft physics dominate; still Low |
| `mission_overlay/0C4DB0.c` | `radar.c` | `radar_display.c` | `radar.h` would shadow `include/radar.h` |
| `mission_overlay/0C89C0.c` | `npc_actor_init_turrets.c` | `npc_turret.c` | the matched code is turret behaviour |
| `mission_overlay/0DDED0.c` | `npc_enemy_craft.c` | `npc_ground_transport.c` | the functions are the ground transport NPC |
| `mission_overlay/0E0790.c` | `npc_spline_craft.c` | `npc_train_car.c` | the spline craft are the train cars |
| `mission_overlay/0F09E0.c` | `npc_targeting_helpers.c` | `npc_actor_helpers.c` | the helpers serve every NPC actor, not only targeting |
| `menu_overlay/intro_crawl_handling.c` | `model_viewer.c` (Low) | same name, High | every function is a model viewer one |

## What the rename touched

`roguesquadron.yaml` (code, rodata, data and bss entries), every `INCLUDE_ASM` / `INCLUDE_RODATA` path and
`#include`, `include/<segment>/<file>.h` and its include guard, the `Makefile` compiler pins, `provisional.ld` and
`roguesquadron.ld`, the per-file reports in `docs/breadth_pass/reports/`, and the other docs and tool docstrings.
Then a re-split, a clean build (ROM sha1 `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`), `check_func.py --snapshot`
and `check_all.sh` (157 files, 0 failing). Older docs that quoted an offset now quote the new name; this table is
the way back.

## Mapping


### `src/main/` (70 files)

| Old name | New name | Confidence | Functions | Key functions | What is in it |
|---|---|---|---:|---|---|
| `01720.c` | `overlay_loading.c` | Medium | 2 | `loadOverlay`, `getGameConfig` | loads the overlays and reads the game config |
| `01850.c` | `boot_threads.c` | High | 12 | `isPreNmiPending`, `returnZeroStub`, `mainBootstrapWorker` | boot, video-frame, idle and pre-NMI threads, plus rs_main |
| `02420.c` | `main_heap.c` | High | 13 | `queueDeferredClearRequest`, `clearFrameReadyFlag`, `ensureHeapInitialized` | the main heap allocator (rs_malloc, rs_free) and a few frame-flag helpers |
| `031B0.c` | `fatal_error_halt.c` | Medium | 3 | `getResetVectorRegion`, `fatalErrorHalt`, `getUsableRdramSize` | reset region, fatal error halt, usable RAM size |
| `03290.c` | `vi_mode_timing.c` | Medium | 5 | `computeElapsedMillis`, `getViModePeriod`, `getViModeType` | VI mode getters and setters, elapsed milliseconds |
| `033C0.c` | `controller_si_polling.c` | High | 16 | `processPolledControllerData`, `startRumbleEffect`, `stopRumbleEffect` | SI polling thread, controller data, rumble pak |
| `03F80.c` | `overlay_dma_flags.c` | Low | 3 | `setVideoReadyFlag`, `clearDmaReadyFlag`, `processOverlayDmaStruct` | three tiny helpers: video-ready flag, DMA-ready flag, overlay DMA struct |
| `04030.c` | `random_numbers.c` | High | 2 | `rand`, `setRngSeed` | rand and the seed setter |
| `04080.c` | `asset_dma_manifest.c` | High | 33 | `submitDmaSlot`, `waitDmaSlotComplete`, `pollDmaSlotStep` | DMA slots, asset manifest lookups and the event ring buffer |
| `05F80.c` | `rs_heap_blocks.c` | Medium | 5 | `initRsMallocHeap`, `getRsHeapMaxAllocSize`, `allocRsHeapBlock` | second heap: init, allocate and free blocks |
| `06170.c` | `pi_dma_worker.c` | High | 7 | `piDmaWorker`, `dispatchPendingPiDmaInline`, `submitDmaRequestBatch` | PI DMA worker and request batching |
| `06560.c` | `save_eeprom_pak.c` | High | 10 | `initMemoryPack`, `writeSaveBodyToEeprom`, `writeSaveDataBodyToEeprom` | EEPROM and Controller Pak save and load |
| `07800.c` | `service_workers.c` | Medium | 18 | `initServiceRegistry`, `returnTrueServiceStub`, `startServiceWorker` | service thread registry and message passing |
| `07F80.c` | `periodic_callback.c` | Medium | 2 | `installPeriodicCallback`, `periodicCallbackWorker` | installs and runs the periodic callback thread |
| `08120.c` | `string_utils.c` | High | 12 | `lowerChar`, `rs_strcasecmp`, `rs_strcpy` | rs_str* functions, tolower, strcasecmp |
| `08510.c` | `display_list_builder.c` | High | 91 | `clearFourWordTable`, `heapFreeListInsert`, `heapWalker` | RDP display list buffers, materials, mesh face emitters (largest renderer file) |
| `1A410.c` | `video_scheduler.c` | High | 29 | `awaitFrameSyncMesgBlock`, `signalFrameSyncMesgNonblock`, `viRetraceHandlerThread` | VI retrace thread, SP task scheduler, frame sync |
| `1D000.c` | `math_vec_trig.c` | High | 32 | `sinfApprox`, `constMinusSinfApprox`, `atan2Approx` | sqrt, sin, atan2, matrix and vector helpers |
| `1EE30.c` | `texture_loader.c` | High | 44 | `initTextureLUTAndAllocBuffers`, `destroyTextureLUTs`, `packTlutEntriesRgba5551` | texture and TLUT loading, image file parsing |
| `24570.c` | `render_mode_profiler.c` | Medium | 7 | `emitMaterialRenderModeDL`, `emitMaterialRenderModeDLAlt`, `recordFrameTimestamp` | material render mode display lists and the profiler bar |
| `24D30.c` | `debug_text.c` | High | 5 | `flushDebugTextOverlay`, `queueDebugTextGlyph`, `setDebugTextCursor` | debug text overlay and glyph queue |
| `3EB20.c` | `scene_bss_clear.c` | Low | 2 | `clearSceneBssRegion`, `clearDeferredClearRequest` | clears the scene BSS region |
| `3EBA0.c` | `main_game_loop.c` | High | 1 | `mainGameLoop` | mainGameLoop, the only function |
| `3F160.c` | `npc_slots.c` | High | 31 | `initNpcSlotList`, `allocateNpcSlot`, `npcPriorityOf` | NPC slot list, allocation and dispatcher |
| `40F10.c` | `npc_spawn_groups.c` | Medium | 15 | `allocAndInitParticlePool`, `randomBurstNpcHandlerVariant`, `spawnNpcFormationWithRandomOrientation` | particle pools, burst and formation spawners |
| `42AF0.c` | `terrain_grid_raster.c` | High | 18 | `allocAndInitDoublyLinkedNodePool12`, `rasterizeEdgeXSpansAscending`, `rasterizeEdgeXSpansDescending` | triangle scan conversion, terrain grid binning and streaming, level HMP load |
| `463D0.c` | `grid_layer.c` | Medium | 6 | `initGridLayerFromLevelData`, `updateGridLayerScroll`, `selectGridCellTileVariant` | grid layer init and scrolling, craft select grid |
| `47220.c` | `dat_file_loading.c` | High | 13 | `parseDatItemCommon`, `loadDatFile`, `updateActiveGridCellState` | dat file parser and dat item lookup |
| `48A50.c` | `grid_cell_cache.c` | Medium | 10 | `allocAndInitGridCellArray`, `loadLevelTextureCache`, `buildGridCellAdjacencyTable` | grid cell arrays, adjacency table, texture cache |
| `4A300.c` | `grid_cell_mesh.c` | Medium | 12 | `flushPendingGridCellTiles`, `emitGridCellTileStrip`, `emitGridCellTileStripAdjacent` | grid cell mesh and tile strip emitters |
| `4D900.c` | `effect_objects.c` | Medium | 38 | `startSceneNodeTransitionInline`, `applyPlayerVehicleStateUpdate`, `rotateObjectMatrixAboutStoredAxis` | effect objects, player vehicle state, many transform helpers (2,728 lines, mixed) |
| `544B0.c` | `resource_tracking.c` | Low | 8 | `trackResourceListWithMappingTables`, `dispatchOverlaySetupByParentAssetName`, `updateAnimatedTextureStreaming` | resource list tracking, animated texture streaming, overlay setup (mixed) |
| `55250.c` | `animation_phase_pools.c` | Medium | 10 | `tickWrappingTimerAccumulatorList`, `loadAssetIntoNewSlot`, `allocAnimationPhasePool` | timer accumulators, phase pools and texture animation slots |
| `55AF0.c` | `asset_subchunk_loading.c` | Medium | 4 | `loadAssetAndIterateSubchunks`, `loadSpriteSheetTextureFrames`, `full_header_image_offset_convert` | asset loading and sprite sheet frames |
| `561F0.c` | `player_struct_init.c` | Low | 1 | `initPlayerStructs` | one function: initPlayerStructs |
| `562A0.c` | `text_files.c` | High | 7 | `loadTxtFile`, `loadGameOrFrontTxtFile`, `getGameOrFrontText` | text and voice text file loading |
| `56630.c` | `voice_subtitles.c` | High | 8 | `initVoiceSubtitleSystem`, `linkHudNodeAndComputeScreenPos`, `forceSubtitleText` | subtitle display and active voice line |
| `56F50.c` | `mesh_objects.c` | Medium | 38 | `initNpcBookkeepingTables`, `load_hmt_and_hob`, `isHobObjectLoaded` | HOB and HMT loading, mesh instances, release (1,641 lines) |
| `5A750.c` | `matrix_frame_math.c` | Medium | 8 | `mat34CrossRowsAndCopyPos`, `mat34CrossRowsAndCopyPosPtr`, `extractOrthonormalFrameFromStruct` | matrix rows, Euler rotation, orthonormal frames |
| `5AD20.c` | `sky_and_walker_effects.c` | Low | 8 | `loadTopCloudsAsset`, `updateWalkerParticlePositions`, `loadSkyHorizonHob` | sky horizon, clouds, walker particles, spline walker NPC |
| `5D220.c` | `npc_cues_emitters.c` | Low | 14 | `checkTrackedNpcProximityForCue`, `findNpcInScaledBoxRegionInl`, `audioCueDispatcherNpcHandler` | cue dispatcher, spray emitter, proximity checks, weapon HOBs |
| `5FA70.c` | `guided_effect_npcs.c` | Medium | 6 | `steerOrientationTowardTarget`, `levelOrientationToReferenceAxis`, `findTrailPuffTargets` | guided effect NPC handler, trail puffs |
| `61290.c` | `random_effect_npcs.c` | Medium | 9 | `randomlyScaledEffectNpcHandler`, `randomlyScaledColoredEffectNpcHandler`, `minimalRandomNpcHandler` | randomly scaled effect NPC handlers, explosion textures |
| `61FC0.c` | `font_and_player_anim.c` | Medium | 44 | `buildCharLookupTable`, `loadCharTextureSet`, `loadFontAsset` | font loading and glyph placement, then the player-slot animation channels |
| `64EA0.c` | `lookup_tables_asset_load.c` | Medium | 10 | `insertLookupEntry`, `removeLookupTableEntry`, `rebuildActiveDisplayObjectList` | lookup table entries and load_asset |
| `65540.c` | `dat_npc_setup.c` | Medium | 8 | `load_dat_file_assets`, `setupNpcUpdateFunctions`, `spawnDatStructureNpcByType` | dat asset loading and NPC handler registration |
| `66660.c` | `model_projection_helpers.c` | Low | 5 | `buildPositionAndCallTransformHelper`, `projectModelBoundsToScreen`, `applyDatItemWorldOffset` | screen projection, easing, lerp (small) |
| `66FB0.c` | `audio_listener_snd_load.c` | Medium | 10 | `loadSndFiles`, `initAudioListenerFromCamera`, `loadSongAssetByName` | audio listener and .snd loading |
| `67690.c` | `speech_playback.c` | High | 27 | `stopSpeechHandleInline`, `stopSpeechSlotInline`, `resetSpeechStateInline` | speech clips, slots, volume |
| `68990.c` | `terrain_sampling.c` | High | 5 | `wrapAngleToCyclicRange`, `sampleTerrainSurfaceAtWorldXz`, `sampleHmpTileHeightBicubic` | terrain height and surface sampling |
| `6A6F0.c` | `object_collision.c` | Medium | 3 | `collideSegmentAgainstObjectNodes`, `findSegmentObjectSphereHit`, `projectPointOntoObjectSphereHit` | segment against object spheres and nodes |
| `6B8B0.c` | `level_config.c` | High | 15 | `applyLevelScreenAndCameraSettings`, `getLevelConfigWordA`, `getBootConfigField12` | level and boot config getters; its first three (hand-written) functions are now the `main/6B8B0_hasm` segment |
| `6C310.c` | `craft_npc_spawning.c` | Medium | 17 | `loadCraftShadowTextures`, `applyCentripetalBankingToNpcCorners`, `allocateAndInitCraftNpcContext` | craft NPC contexts, spline walker craft |
| `6E500.c` | `game_settings_save.c` | High | 43 | `runIdleFramesAndLoadSaveData`, `applySaveSlotToMissionState`, `loadDefaultHighScores` | settings, unlocks, high scores, save slots |
| `700B0.c` | `debris_npcs.c` | Low | 22 | `spawnDestructionDebris`, `npcDebris1Update`, `orientedNpcHandler` | destruction debris, oriented NPCs, dat tree buffers (mixed) |
| `738F0.c` | `explosion_effects.c` | Medium | 39 | `initWaterSprayParticles`, `npcWaterSprayUpdate`, `spawnDestructionEffectBurst` | explosions, water spray, debris bursts |
| `79E80.c` | `heavy_mech_effects.c` | Medium | 7 | `heavyMechSubEffectNpcHandler`, `concatChildTransformAlongChain`, `initWaterSprayEffectAndSfx` | heavy mech sub-effects |
| `7A8E0.c` | `controller_input.c` | High | 12 | `setNewAndPreviousButtonsPressed`, `getControllerButtonAndStick`, `initNewAndPreviousButtonsPressed` | buttons pressed and stick values |
| `7ACF0.c` | `image_downscale.c` | High | 2 | `sampleRgbBoxFilter2x2AtSubpixel`, `downscaleImageHalfResBoxFilter` | half-resolution box filter |
| `7B470.c` | `shield_ripple_npcs.c` | Medium | 8 | `allocateNpcMeshVertexBuffer`, `transformMeshVerticesForNpc`, `npcDeformingMeshUpdate` | shield and ripple NPCs, mesh vertex deformation |
| `7CEA0.c` | `textured_effect_npcs.c` | Medium | 28 | `initNpcTexturedEffectFromTemplate`, `npcTexturedEffectUpdate`, `npcTexturedEffectUpdateVariant` | textured effect NPC updates, world devastator debris |
| `82E70.c` | `cheat_codes_crc.c` | High | 5 | `applyCheatCodeFromInput`, `isCheatCodeIndexAllowed`, `rs_crc32` | cheat code check and CRC32 |
| `832A0.c` | `model_animation.c` | High | 18 | `isAnimSlotActiveInline`, `isAnimSlotActive`, `findModelAnimKeyframeByPhase` | model animation slots and keyframes |
| `84830.c` | `musyx_synth.c` | High | 189 | `allocateSynthVoice`, `tickAudioChannel`, `audioSeqMallocZero` | MusyX synth voices and the sound macro interpreter (`tickAudioChannel` is MusyX's `macHandleActive`) |
| `94F50.c` | `song_sequencer.c` | High | 45 | `findSongSlotByHandleAlt`, `releaseSongEvents`, `initSongBank` | song bank, sequences, tracks, events |
| `97D20.c` | `snd_file_parsing.c` | High | 20 | `resetSongSubsystemCounter`, `findSndChunkById`, `bindMacroIdsToSoundGroup` | .snd chunk and table registration |
| `98960.c` | `streamed_voices_3d_audio.c` | Medium | 27 | `clearStreamedVoiceFlags`, `serviceStreamedVoices`, `flushStreamedVoiceBuffers` | streamed voices and 3D source mixing |
| `9A850.c` | `vec3_matrix_utils.c` | Medium | 4 | `transformVec3ByAffineMatrix`, `normalizeVec3`, `crossProductVec3` | affine transform, normalize, cross product |
| `9BB60.c` | `voice_pool.c` | High | 25 | `findVoiceSlotByAge`, `lockSpeechQueue`, `unlockSpeechQueue` | voice slot allocation and mix control |
| `9CED0.c` | `voice_decode.c` | Medium | 4 | `computeVoicePanCoefficients`, `updateVoiceChannelParams`, `updateVoiceChannelParamsLarge` | voice channel parameters, GSM frame unpacker |

### `src/zlib/` (8 files)

| Old name | New name | Confidence | Functions | Key functions | What is in it |
|---|---|---|---:|---|---|
| `adler32.c` | (unchanged) | Keep | 1 | `adler32` | zlib file, name already descriptive |
| `infblock.c` | (unchanged) | Keep | 5 | `inflate_blocks_reset`, `inflate_blocks_new`, `inflate_blocks` | zlib file, name already descriptive |
| `infcodes.c` | (unchanged) | Keep | 3 | `inflate_codes_new`, `inflate_codes`, `inflate_codes_free` | zlib file, name already descriptive |
| `inffast.c` | (unchanged) | Keep | 1 | `inflate_fast` | zlib file, name already descriptive |
| `inflate.c` | (unchanged) | Keep | 7 | `inflateReset`, `inflateEnd`, `inflateInit2_` | zlib file, name already descriptive |
| `inftrees.c` | (unchanged) | Keep | 6 | `huft_build`, `inflate_trees_bits`, `inflate_trees_dynamic` | zlib file, name already descriptive |
| `infutil.c` | (unchanged) | Keep | 2 | `inflate_flush`, `func_main_80029CC0` | zlib file, name already descriptive |
| `zutil.c` | (unchanged) | Keep | 2 | `zcalloc`, `zcfree` | zlib file, name already descriptive |

### `src/mission_overlay/` (69 files)

| Old name | New name | Confidence | Functions | Key functions | What is in it |
|---|---|---|---:|---|---|
| `0AA780.c` | `vector_angle_helpers.c` | Medium | 8 | `computeAngleToTargetFromTransform`, `buildOrientationFromPosAndAngles`, `stepAngleTowardTarget` | angle toward target, vector scale and clamp |
| `0AB2D0.c` | `dat_event_triggers.c` | Medium | 2 | `func_mission_overlay_800AA6D0`, `parseDatEventTriggers` | dat event trigger parsing |
| `0AB6E0.c` | `player_snow_speeder.c` | Medium | 9 | `playerSnowSpeederInit`, `poseSpeederFlap`, `speederBootVec` | snow speeder craft plus effect object transforms |
| `0ADF80.c` | `cinematic_camera.c` | Medium | 14 | `computeTrackedObjectWorldAnchor`, `updateCinematicCameraStateMachine`, `buildTrackedPointMatrix` | camera state machine, tracked anchor, effect model pool |
| `0AEFF0.c` | `player_craft_physics.c` | Low | 34 | `scheduleSceneFormatMessageTimedInline`, `initPlayerCraftTrailBuffers`, `computeCraftSelectTurnFromInput` | player craft physics and trails, plus cutscene objects and subtitles (2,224 lines, mixed) |
| `0B4EC0.c` | `player_xwing.c` | High | 7 | `playerXwingInit`, `weaponSlotReadyInline`, `playWeaponFireSound` | X-wing init, update, fire, sounds |
| `0B64C0.c` | `player_awing.c` | High | 9 | `playerAwingInit`, `poseAwingNode`, `poseAwingTrailNode` | A-wing init, update, lock-on |
| `0B81D0.c` | `player_ywing.c` | High | 8 | `playerYwingInit`, `tickCraftAbilityCooldown`, `poseYwingNode` | Y-wing init, update, effects |
| `0B9600.c` | `player_vwing.c` | High | 6 | `playerVwingInit`, `poseVwingNode`, `updateVwingEngineEffect` | V-wing init, update, engine audio |
| `0BAFF0.c` | `player_falcon.c` | High | 11 | `playerFalconInit`, `computeFalconFlightTransform`, `triggerFalconEngineEffect` | Millennium Falcon craft |
| `0BC930.c` | `player_tie_interceptor.c` | High | 5 | `playerTieInterceptorInit`, `computeTieInterceptorTransform`, `triggerTieInterceptorEffect` | TIE interceptor craft |
| `0BD840.c` | `player_t16.c` | High | 5 | `playerT16Init`, `computeT16Transform`, `playerT16MainUpdate` | T-16 craft |
| `0BE650.c` | `player_naboo_starfighter.c` | High | 6 | `playerNabooStarfighterInit`, `buildNabooSubmodelMatrix`, `buildNabooSubmodelTransform` | Naboo starfighter craft |
| `0BF800.c` | `player_hud_tracking.c` | Medium | 11 | `func_mission_overlay_800BEC00`, `applyDemoRecordedHudEvents`, `clearPlayerSlotHudTracking` | per-player HUD tracking and indicators |
| `0C00A0.c` | `attached_sound_emitter.c` | Medium | 1 | `attached3DSoundEmitterNpcHandler` | attached 3D sound emitter NPC handler |
| `0C0390.c` | `hud_and_pause_menu.c` | High | 14 | `updateHudHealthIndicator`, `setHudSecondaryWeaponInfo`, `findHudElementExtremes` | HUD, pause screen, pause menu state machine |
| `0C4DB0.c` | `radar_display.c` | High | 14 | `plotRadarBlipColumn`, `plotRadarBlipRow`, `initializeRadar` | radar blips, sweep and minimap (not `radar.c`: `include/mission_overlay/radar.h` would shadow `include/radar.h`) |
| `0C70B0.c` | `hangar_display_npc.c` | Medium | 9 | `initHangarDisplayItemTimers`, `tickHangarDisplayItemAnimations`, `hangarVehicleDisplayNpcHandler` | hangar vehicle display NPC and config helpers |
| `0C7EB0.c` | `objective_tracking.c` | High | 29 | `initializeObjectiveTracking`, `func_mission_overlay_800C72E8`, `calculateFriendliesSaved` | objective booleans, damage to dat items, friendlies saved |
| `0C84A0.c` | `dat_item_helpers.c` | Medium | 15 | `calculateDatItemDistanceToPlayer`, `getScaledPlayerCraftSpeed`, `spawnEffectOnNamedDatItem` | dat item distance, health and spawn helpers |
| `0C89C0.c` | `npc_turret.c` | Medium | 12 | `initNpcActorFromSpawnMessage`, `playNpcStateChangeEffect`, `spawnNpcDestructionEffect` | turret NPCs: actor init from the spawn message, turret bones, state-change effects |
| `0CAE70.c` | `npc_probe_droid.c` | High | 5 | `initNpcActorVariant`, `spawnProbeDroidGroundImpactEffect`, `initProbeDroidScatterLaunch` | probe droid |
| `0CC9A0.c` | `npc_at_at.c` | High | 11 | `findNearestNpcWithinRange`, `initActorFromSpawnTemplate`, `tickActorTexturedSoundEffect` | AT-AT |
| `0CFB20.c` | `npc_at_st.c` | High | 15 | `advanceAtStEffectPhaseSound`, `tickAtStCannonFireEffect`, `updateAtStBodyKinematics` | AT-ST NPC and player AT-ST |
| `0D38A0.c` | `npc_shuttle.c` | High | 9 | `npcInitWithMotionParams`, `npcTickEffectChannelA`, `npcTickEffectChannelB` | shuttle NPC |
| `0D5AD0.c` | `npc_debris_field.c` | Medium | 3 | `npcInitChildLinkedToParent`, `advanceNpcSpinOrientation`, `npcDebrisFieldUpdate` | debris field NPC and child link init |
| `0D6BE0.c` | `npc_tank_droid.c` | High | 9 | `npcInitSimpleModel`, `npcTickEffectChannelShared`, `npcTankDroidComputeAimMotion` | tank droid |
| `0D8450.c` | `npc_wingman.c` | High | 22 | `npcWingmanResetState`, `func_mission_overlay_800D7974`, `npcWingmanStateEffectShared` | wingman behaviour |
| `0DCF00.c` | `npc_radar_dish.c` | High | 5 | `npcRadarDishComputeAimMotion`, `npcRadarDishUpdate`, `npcInitMinimalNoAnim` | radar dish NPC |
| `0DDED0.c` | `npc_ground_transport.c` | Medium | 14 | `npcInitFullModel`, `npcTickEffectChannelC`, `npcTickEffectChannelD` | ground transport NPCs with destruction and the bob motion |
| `0E0790.c` | `npc_train_car.c` | Low | 24 | `applyCraftAnimAndDetailParams`, `playAttachmentMaterialSoundVariantA`, `playAttachmentMaterialSoundVariantB` | train car NPCs on splines and their attachment sound cues |
| `0E4C70.c` | `unidentified_0E4C70.c` | Low | 1 | `func_mission_overlay_800E4070` | one unnamed function; keep the address until it is understood |
| `0E5080.c` | `npc_water_craft.c` | Medium | 14 | `resetCraftInstanceMotionState`, `playDualTextureAttachmentCueB`, `playAttachmentMaterialSoundSimpleB` | water craft and structures with destruction |
| `0E7DD0.c` | `npc_ground_troops.c` | Medium | 7 | `gtFireCue`, `transformCraftAnchorsApplySubFx3`, `tickFighterSquadronWithSplinePaths` | ground troop NPC and fighter squadron splines |
| `0E9640.c` | `npc_phased_destruction.c` | Medium | 3 | `runDestructionPhaseSequence`, `tickCraftWithPhasedDestruction`, `initNpcHealthAndDetailFromChild` | craft destruction phases |
| `0EA6E0.c` | `npc_at_pt.c` | Medium | 8 | `initObjectAnimAndDetail`, `playStateGatedDestroySound`, `spawnObjectImpactEffectWithSound` | AT-PT NPC |
| `0EC590.c` | `npc_power_up.c` | High | 1 | `npcPowerUpUpdate` | power-up NPC (one function) |
| `0ECD10.c` | `object_context_pool.c` | Medium | 6 | `allocObjectPoolNode`, `unlinkAndFreeChildNpcNode`, `resetObjectContextPool` | object context pool nodes |
| `0ED2F0.c` | `npc_mounted_animation.c` | Low | 3 | `tickCraftMountedAnimationEffect`, `craftMountedAnimationNpcHandler`, `dispatchSlotActionTwelveByGlobalId` | craft-mounted animation effect |
| `0EDA10.c` | `npc_dat_item_actor.c` | Low | 1 | `datItemActorNpcHandler` | dat item actor NPC handler (one function) |
| `0EDD50.c` | `song_slots_cues.c` | High | 31 | `claimSongSlotForCurrentHandle`, `findSongSlot`, `freeSongSlot` | song slots, fades, sound cue requests |
| `0F0980.c` | `slot_action_dispatch.c` | Low | 1 | `dispatchSlotAction5IfActive` | one tiny dispatcher |
| `0F09E0.c` | `npc_actor_helpers.c` | Low | 60 | `func_mission_overlay_800EFDE0`, `isPendingChildNpcActive`, `isVectorWithinConeAndRangeInline` | NPC actor helpers: line of sight, tracking, attachment positions (59 functions, mixed) |
| `0F3E90.c` | `scripted_actor_effects.c` | Medium | 37 | `getScriptObjectiveBoolean`, `resolveScriptedNameTokenList`, `computeRandomizedOrientationFrame` | actor type effects driven by script commands |
| `0FAE50.c` | `mission_flow.c` | High | 17 | `func_mission_overlay_800FA250`, `func_mission_overlay_800FA6A4`, `flashMissionAlertObjectsAndPrint` | mission init, end transition, teardown |
| `0FCA20.c` | `hud_targeting.c` | High | 12 | `configurePlayerSecondaryWeaponHud`, `resetHudInstancesAndUnbindNpcs`, `findNearestTargetableNpcInRange` | targeting, crosshair, secondary weapon HUD |
| `0FFB10.c` | `object_orientation_steering.c` | Low | 1 | `findProbeNpcHit`, `stepObjectOrientationTowardTarget` | probe hit test and orientation steering |
| `100A00.c` | `craft_animation_slots.c` | Medium | 12 | `resolveCraftAnimationNodeHandles`, `applyCraftAnimationKeyframePose`, `despawnCraftAnimationSlotNpcs` | craft animation state per slot |
| `level_objective_handling/lv_0.c` | (unchanged) | Keep | 6 | `lv0_initializeObjectTracking`, `lv0_checkComplexObjectives`, `func_mission_overlay_801018EC` | already named; level IDs not yet mapped to mission names |
| `level_objective_handling/lv_1.c` | (unchanged) | Keep | 11 | `lv1_initializeObjectTracking`, `func_mission_overlay_80101AD8`, `func_mission_overlay_80101AF8` | already named |
| `level_objective_handling/lv_2.c` | (unchanged) | Keep | 23 | `lv2_initializeObjectTracking`, `lv2_checkComplexObjectives`, `func_mission_overlay_801026CC` | already named |
| `level_objective_handling/lv_3.c` | (unchanged) | Keep | 33 | `lv3_initializeObjectTracking`, `lv3_checkComplexObjectives`, `func_mission_overlay_80102E50` | already named |
| `level_objective_handling/lv_4.c` | (unchanged) | Keep | 21 | `lv4_initializeObjectTracking`, `lv4_checkComplexObjectives`, `func_mission_overlay_80103994` | already named |
| `level_objective_handling/lv_5.c` | (unchanged) | Keep | 15 | `lv5_initializeObjectTracking`, `func_mission_overlay_80103E5C`, `func_mission_overlay_80103F4C` | already named |
| `level_objective_handling/lv_6.c` | (unchanged) | Keep | 8 | `lv6_checkComplexObjectives`, `lv6_initializeObjectTracking`, `lv6_8010443C` | already named |
| `level_objective_handling/lv_7.c` | (unchanged) | Keep | 4 | `lv7_checkComplexObjectives`, `lv7_initializeObjectTracking`, `lv7_80104A58` | already named |
| `level_objective_handling/lv_8.c` | (unchanged) | Keep | 10 | `lv8_checkComplexObjectives`, `func_mission_overlay_80104CCC`, `lv8_initializeObjectTracking` | already named |
| `level_objective_handling/lv_9.c` | (unchanged) | Keep | 44 | `lv9_initializeObjectTracking`, `lv9_checkComplexObjectives`, `func_mission_overlay_80105304` | already named |
| `level_objective_handling/lv_a.c` | (unchanged) | Keep | 26 | `lva_initializeObjectTracking`, `func_mission_overlay_80105E28`, `func_mission_overlay_80105E44` | already named |
| `level_objective_handling/lv_b.c` | (unchanged) | Keep | 8 | `lvb_initializeObjectTracking`, `lvb_checkComplexObjectives`, `func_mission_overlay_8010695C` | already named |
| `level_objective_handling/lv_c.c` | (unchanged) | Keep | 17 | `lvc_initializeObjectTracking`, `lvc_checkComplexObjectives`, `func_mission_overlay_80106E94` | already named |
| `level_objective_handling/lv_d.c` | (unchanged) | Keep | 6 | `lvd_initializeObjectTracking`, `lvd_80107290`, `lvd_calculateFriendliesSaved` | already named |
| `level_objective_handling/lv_e.c` | (unchanged) | Keep | 4 | `lve_initializeObjectTracking`, `lve_checkComplexObjectives`, `lve_80107E58` | already named |
| `level_objective_handling/lv_f.c` | (unchanged) | Keep | 13 | `lvf_initializeObjectTracking`, `lvf_checkComplexObjectives`, `func_mission_overlay_80108260` | already named |
| `level_objective_handling/lv_g.c` | (unchanged) | Keep | 6 | `lvg_checkComplexObjectives`, `func_mission_overlay_80108A64`, `func_mission_overlay_80108A70` | already named |
| `level_objective_handling/lv_h.c` | (unchanged) | Keep | 12 | `lvh_initializeObjectTracking`, `func_mission_overlay_80108C98`, `func_mission_overlay_80108D1C` | already named |
| `level_objective_handling/lv_i.c` | (unchanged) | Keep | 13 | `lvi_checkComplexObjectives`, `func_mission_overlay_801090CC`, `func_mission_overlay_801090F0` | already named |
| `level_objective_handling/lv_j.c` | (unchanged) | Keep | 4 | `lvj_initializeObjectTracking`, `lvj_80109628`, `lvj_calculateFriendliesSaved` | already named |
| `level_objective_handling/lv_k.c` | (unchanged) | Keep | 7 | `lvk_checkComplexObjectives`, `func_mission_overlay_80109558`, `func_mission_overlay_80109574` | already named |

### `src/menu_overlay/` (9 files)

| Old name | New name | Confidence | Functions | Key functions | What is in it |
|---|---|---|---:|---|---|
| `110410.c` | `hangar_scene.c` | High | 23 | `loadCutsceneAssetsByIndex`, `hangarExtractName`, `hangarAddBay` | hangar bays, camera, selection frame |
| `115E00.c` | `craft_select_menus.c` | Medium | 17 | `initCraftSelectScreen`, `tickCraftSelectScreen`, `handleCraftSelectInput` | craft select and level select screens, menu widgets |
| `1197D0.c` | `format_text_elements.c` | Medium | 30 | `buildFormatMessageGlyphBuffer`, `allocFormatTextElement`, `loadNamedTextureDescriptor` | format message glyph buffers and text render targets |
| `11B970.c` | `menu_screens.c` | Low | 89 | `menuControllerInput`, `updateShipPartAnimation`, `buildHudAmmoReadout` | menu controller input, accounts, banners, animations (5,890 lines, mixed) |
| `12CA40.c` | `menu_init_and_unlocks.c` | Medium | 12 | `menuOverlayInit`, `drawRadarIcon`, `runResultsTextScreenLoop` | menu overlay init, results text screen, unlock flags |
| `132FA0.c` | `menu_voice_lines.c` | Low | 3 | `tickMultiPartVoiceLine`, `mallocVoiceLineStruct`, `setVoiceLineLoopFlag` | multi-part voice line helpers (small) |
| `1331E0.c` | `medals_and_rank.c` | High | 6 | `loadMedalInfo`, `getMissionMedal`, `calculatePlayerRank` | medal info, rank, shot accuracy |
| `intro_crawl_handling.c` | `model_viewer.c` | High | 16 | `runModelViewerLoop`, `initModelViewer`, `buildModelViewerTextPage` | every function belongs to the model viewer; the old name was misleading |
| `jfif_handling.c` | (unchanged) | Keep | 22 | `loadJfifAsset`, `resetJfifDecodeState`, `freeJfifDecodeState` | JPEG (JFIF) decoder, already named |

### `src/cinematic_overlay/` (1 files)

| Old name | New name | Confidence | Functions | Key functions | What is in it |
|---|---|---|---:|---|---|
| `1381D0.c` | `cutscene_player.c` | High | 63 | `cinematicLoopBody`, `load_cutscene`, `sampleTrackKey` | cutscene loading, slots, effect dispatch (3,808 lines) |
