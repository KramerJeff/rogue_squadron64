# Declaration mismatches

Generated list for section 6 of [`ISSUES.md`](ISSUES.md), from commit `1666558`. It is the raw output of a name-by-name
comparison of the preprocessed sources with Clang 18, **not reviewed by hand**. Regenerating or fixing code makes it stale.

How to read it: `ret decl X def Y` means a declaration says it returns `X` and the definition returns `Y`;
`p0` is the first parameter; `count` shows both parameter lists. `s32`/`u32` also stand for `long`. Paths are relative to
`src/` unless they start with `include/`. "still asm" means there is no C definition, so two declarations disagree and
the assembly decides which is right.

- The high class covers only differences that include a change of return or value class, or of parameter count.
- The low class covers pointer types, pointer against 32-bit integer, signedness, narrow widths and `()` lists. It was
  recorded only for symbols touched by the tier A port, so older code has more low-class mismatches than shown.
- Globals are likewise listed only where the port touched one of the declarations, with up to three sites per type.

## High class (113 symbols)

| Symbol | Definition (or first declaration) | Differing declarations: difference |
|---|---|---|
| `addNpcToVisibilityBucket` | main/mesh_objects.c:767 | main/debris_npcs.c:182, main/debris_npcs.c:371, main/textured_effect_npcs.c:1217, mission_overlay/cinematic_camera.c:30, mission_overlay/player_xwing.c:163, mission_overlay/player_falcon.c:104, mission_overlay/player_tie_interceptor.c:99, mission_overlay/player_t16.c:103, mission_overlay/npc_at_st.c:860, mission_overlay/npc_phased_destruction.c:250: ret decl void def s32<br>mission_overlay/unidentified_0E4C70.c:15: ret decl u8 def s32 |
| `allocateAndInitCraftNpcContext` | main/craft_npc_spawning.c:312 | mission_overlay/player_xwing.c:160, mission_overlay/player_falcon.c:100, mission_overlay/player_tie_interceptor.c:96, mission_overlay/player_t16.c:100, mission_overlay/npc_probe_droid.c:281, mission_overlay/npc_wingman.c:542: p2 decl s32 def u16 |
| `allocateCraftAnimationStateForSlot` | mission_overlay/craft_animation_slots.c:91 | mission_overlay/player_xwing.c:159, mission_overlay/player_falcon.c:99, mission_overlay/player_tie_interceptor.c:95, mission_overlay/player_t16.c:99: p1 decl s32 def u8 |
| `applyDatObjectiveTriggerEffect` | main/dat_npc_setup.c:291 | mission_overlay/dat_event_triggers.c:26: p1 decl s32 def u8 |
| `assignNpcTargetAndPosition` | main/npc_spawn_groups.c:530 | mission_overlay/npc_wingman.c:358: p0 decl s32 def u16 |
| `broadcastSceneEventWithPayload` | mission_overlay/hud_and_pause_menu.c:288 | mission_overlay/mission_flow.c:902: p1 decl f32 def s32 |
| `buildRandomCameraFacingOrientation` | main/explosion_effects.c:796 | mission_overlay/npc_probe_droid.c:318: p5 decl s32 def u8 |
| `buildRotationMatrixSlot2` | main/math_vec_trig.c:283 | mission_overlay/npc_wingman.c:450: ret decl s32 def void |
| `byteAnimatedDebrisNpcHandler` | main/grid_cell_mesh.c:1001 | main/npc_cues_emitters.c:804, main/explosion_effects.c:859: p1 decl u16 def s32 |
| `checkAndReturnByteFlagAsU8` | main/mesh_objects.c:1271 | main/shield_ripple_npcs.c:167: ret decl s32 def u8 |
| `checkComplexObjectives` | mission_overlay/objective_tracking.c:132 | mission_overlay/mission_flow.c:274: count decl ['f32'] def [] |
| `checkObjectiveHandles` | mission_overlay/scripted_actor_effects.c:2186 | mission_overlay/mission_flow.c:275: ret decl void def s32 |
| `clearPendingAndDestroyChildNpc` | mission_overlay/object_context_pool.c:128 | mission_overlay/npc_probe_droid.c:287, mission_overlay/npc_tank_droid.c:266, mission_overlay/npc_wingman.c:545, mission_overlay/npc_phased_destruction.c:239: ret decl void def s32 |
| `computeActorAnchorDeltaAfterLOS` | mission_overlay/npc_actor_helpers.c:139 | main/textured_effect_npcs.c:383, mission_overlay/npc_at_at.c:256, mission_overlay/npc_at_st.c:246, mission_overlay/npc_tank_droid.c:90, mission_overlay/npc_ground_transport.c:304, mission_overlay/npc_train_car.c:512, mission_overlay/npc_water_craft.c:286, mission_overlay/npc_ground_troops.c:35, mission_overlay/npc_at_pt.c:137: ret decl u8 def s32 |
| `computeTurnVectorTowardTarget` | mission_overlay/npc_actor_helpers.c:1012 | mission_overlay/npc_at_st.c:662: count decl ['f32 *', 'AtStMtx *', 'AtStVec3 *'] def ['f32 (*)[3]', 'f32 *', 'Struct3f *', 'f32 *'] |
| `copyRandomPipeDelimitedField` | mission_overlay/npc_actor_helpers.c:1483 | mission_overlay/npc_dat_item_actor.c:60: ret decl void def s32 |
| `createAndInitObject` | mission_overlay/object_context_pool.c:86 | main/textured_effect_npcs.c:1563, main/textured_effect_npcs.c:1964, mission_overlay/npc_probe_droid.c:279, mission_overlay/npc_tank_droid.c:261, mission_overlay/npc_wingman.c:537, mission_overlay/npc_phased_destruction.c:227: ret decl void def s32 |
| `createHudSpritePair` | menu_overlay/format_text_elements.c:847 | menu_overlay/menu_screens.c:2724: p6 decl s32 def u8 |
| `cutsceneActorNpcHandler` | main/terrain_grid_raster.c:854 | mission_overlay/mission_flow.c:125: ret decl void def s32; count decl [] def ['void **', 'u16', 'void *'] |
| `dispatchCueByCategory` | main/npc_cues_emitters.c:562 | main/guided_effect_npcs.c:123: ret decl s32 def u16<br>mission_overlay/player_awing.c:36, mission_overlay/npc_at_st.c:665: ret decl void def u16<br>mission_overlay/npc_actor_helpers.c:1408: p4 decl u8 def s32 |
| `dispatchDatSubtypeByRandomIndex` | main/debris_npcs.c:524 | mission_overlay/npc_probe_droid.c:283, mission_overlay/unidentified_0E4C70.c:10: ret decl void def s32 |
| `dispatchEffectObjectBehavior` | main/effect_objects.c:770 | mission_overlay/player_craft_physics.c:1044: p1 decl u16 def s32 |
| `dispatchSlotAction5IfActive` | mission_overlay/slot_action_dispatch.c:21 | mission_overlay/npc_tank_droid.c:296, mission_overlay/npc_wingman.c:566, mission_overlay/npc_phased_destruction.c:258, mission_overlay/npc_dat_item_actor.c:65: ret decl void def s32 |
| `distanceAndDopplerNpcHelper` | main/explosion_effects.c:49 (still asm) | mission_overlay/npc_probe_droid.c:300, mission_overlay/npc_wingman.c:1194: ret decl void def u16 |
| `enqueueMeshForDeferredRelease` | main/display_list_builder.c:272 | include/main/display_list_builder.h:62, menu_overlay/model_viewer.c:371: ret decl void def s32 |
| `evaluateTargetTrackingVisibility` | mission_overlay/npc_actor_helpers.c:177 | mission_overlay/npc_tank_droid.c:272: ret decl u8 def s32<br>mission_overlay/npc_train_car.c:391: p1 decl s32 def f32; p2 decl s32 def f32 |
| `factor5RemoveListNode` | main/streamed_voices_3d_audio.c:386 | mission_overlay/npc_probe_droid.c:284, mission_overlay/npc_tank_droid.c:107, mission_overlay/npc_wingman.c:543, mission_overlay/npc_ground_transport.c:310, mission_overlay/npc_train_car.c:518, mission_overlay/npc_phased_destruction.c:235: ret decl void def s32 |
| `factor5SortedTableInsertVoiceRecord` | main/musyx_synth.c:684 | main/snd_file_parsing.c:107: ret decl void def s32 |
| `factor5SortedTableRemoveVoiceRecord` | main/musyx_synth.c:724 | main/snd_file_parsing.c:126: ret decl void def s32 |
| `findActiveNpcInSlotChain` | main/npc_slots.c:561 | mission_overlay/npc_probe_droid.c:292: ret decl s32 def u16 |
| `findCharEntryAltValueByKey` | main/font_and_player_anim.c:1083 | menu_overlay/craft_select_menus.c:1106: p1 decl s32 def u8 |
| `findMatchingTextureRecursive` | main/texture_loader.c:868 | include/main/texture_loader.h:56: ret decl void def u16 |
| `findNameTreeEntryIndexByName` | main/mesh_objects.c:1480 | main/debris_npcs.c:453: ret decl s32 def u8 |
| `func_mission_overlay_800AA6D0` | mission_overlay/dat_event_triggers.c:29 | mission_overlay/npc_probe_droid.c:289, mission_overlay/npc_tank_droid.c:268, mission_overlay/npc_wingman.c:548, mission_overlay/npc_phased_destruction.c:241: ret decl void def s32 |
| `func_mission_overlay_800EFD6C` | mission_overlay/song_slots_cues.c:1427 | main/npc_cues_emitters.c:555, mission_overlay/npc_tank_droid.c:290, mission_overlay/npc_wingman.c:1200: count decl ['s32'] def [] |
| `func_mission_overlay_800EFDE0` | main/textured_effect_npcs.c:1566 (still asm) | mission_overlay/npc_tank_droid.c:270: ret decl u8 def void |
| `generatePerpEmitDirectionWithJitter` | mission_overlay/npc_actor_helpers.c:1348 | mission_overlay/npc_turret.c:55, mission_overlay/npc_probe_droid.c:80, mission_overlay/npc_at_st.c:89: p2 decl s32 def u8 |
| `getObjectNpcTypeId` | mission_overlay/npc_actor_helpers.c:1152 | main/textured_effect_npcs.c:314, mission_overlay/npc_turret.c:59, mission_overlay/npc_at_at.c:168, mission_overlay/npc_train_car.c:132, mission_overlay/npc_at_pt.c:95: ret decl s16 def u16 |
| `getPlayerField2` | main/craft_npc_spawning.c:658 | mission_overlay/npc_wingman.c:561: ret decl s32 def u16 |
| `initActorAsType1WithAnchor` | mission_overlay/scripted_actor_effects.c:1810 | mission_overlay/dat_item_helpers.c:106: ret decl u8 def s32 |
| `initActorRenderDescriptorIfUninit` | mission_overlay/npc_actor_helpers.c:820 | mission_overlay/npc_probe_droid.c:285, mission_overlay/npc_tank_droid.c:265, mission_overlay/npc_wingman.c:544, mission_overlay/npc_phased_destruction.c:238: ret decl void def s32; p1 decl s32 def u8; p3 decl s32 def u8 |
| `initNpcContextFromTransform` | main/npc_spawn_groups.c:428 | cinematic_overlay/cutscene_player.c:1803: count decl ['CutsceneBurstTemplate *', 'void *', 's32'] def ['NpcCtxInit *', 'u8 *']<br>main/debris_npcs.c:85: count decl ['UnkBurstVariantTemplate *', 'void *', 's32'] def ['NpcCtxInit *', 'u8 *']<br>mission_overlay/npc_wingman.c:356: count decl ['WbCtx *', 'void *', 's32'] def ['NpcCtxInit *', 'u8 *']<br>mission_overlay/npc_train_car.c:1141: count decl ['WalkerBurstTemplate *', 'AttachActor *', 's32'] def ['NpcCtxInit *', 'u8 *'] |
| `initPlayerSlotAnimationChannelFull` | main/font_and_player_anim.c:637 | menu_overlay/craft_select_menus.c:227: p3 decl s16 def u16; p4 decl s16 def u16; p5 decl s16 def s8 |
| `isAnimInstanceActive` | main/font_and_player_anim.c:1015 | menu_overlay/craft_select_menus.c:80: ret decl u8 def s32 |
| `isAudioVoiceActive` | main/streamed_voices_3d_audio.c:245 | mission_overlay/npc_wingman.c:452: ret decl u8 def u16 |
| `isHudSecondaryWeaponActive` | mission_overlay/hud_targeting.c:338 | mission_overlay/radar_display.c:732: ret decl u8 def s32 |
| `isPendingChildNpcActive` | mission_overlay/npc_actor_helpers.c:24 | main/textured_effect_npcs.c:382, mission_overlay/npc_at_at.c:255, mission_overlay/npc_at_st.c:245, mission_overlay/npc_tank_droid.c:89, mission_overlay/npc_ground_transport.c:236, mission_overlay/npc_train_car.c:387, mission_overlay/npc_water_craft.c:234, mission_overlay/npc_ground_troops.c:34, mission_overlay/npc_at_pt.c:136: ret decl u8 def s32 |
| `isPointInsideTriggerVolume` | mission_overlay/npc_actor_helpers.c:1055 | mission_overlay/npc_dat_item_actor.c:63: ret decl u8 def s32 |
| `isSongHandleActive` | main/song_sequencer.c:774 | mission_overlay/song_slots_cues.c:1068, mission_overlay/song_slots_cues.c:110, mission_overlay/song_slots_cues.c:635: ret decl u8 def s32 |
| `isSongHandleFree` | main/song_sequencer.c:1184 | mission_overlay/song_slots_cues.c:1069: ret decl u8 def s32 |
| `isStructUninitialized` | main/font_and_player_anim.c:1067 | menu_overlay/craft_select_menus.c:78: ret decl u8 def s32 |
| `isTerrainCellBlockedAtWorldXz` | main/terrain_sampling.c:28 | main/npc_cues_emitters.c:318, main/explosion_effects.c:673, main/textured_effect_npcs.c:961, mission_overlay/player_craft_physics.c:369, mission_overlay/npc_probe_droid.c:159, mission_overlay/npc_at_at.c:666, mission_overlay/npc_wingman.c:1036: count decl ['f32', 'f32', 'void *'] def ['f32', 'f32']<br>main/debris_npcs.c:185: count decl ['f32', 'f32', 's32'] def ['f32', 'f32'] |
| `loadDatFile` | main/terrain_grid_raster.c:1123 (still asm) | include/main/dat_file_loading.h:8: ret decl dat_file_header * def void<br>menu_overlay/craft_select_menus.c:219, menu_overlay/model_viewer.c:70: ret decl void * def void |
| `loadLevelAssets` | main/terrain_grid_raster.c:1141 | cinematic_overlay/cutscene_player.c:221: p0 decl u16 def s32 |
| `load_hmt_and_hob` | main/mesh_objects.c:110 | cinematic_overlay/cutscene_player.c:227, cinematic_overlay/cutscene_player.c:2756, main/npc_cues_emitters.c:687, menu_overlay/craft_select_menus.c:222, menu_overlay/menu_screens.c:77, mission_overlay/mission_flow.c:808: p2 decl u32 def u16<br>main/debris_npcs.c:842, main/explosion_effects.c:80: p2 decl s32 def u16 |
| `lookupHmtTextureByName` | main/mesh_objects.c:925 | main/textured_effect_npcs.c:65, mission_overlay/player_awing.c:32, mission_overlay/player_ywing.c:36, mission_overlay/player_falcon.c:31, mission_overlay/player_t16.c:203, mission_overlay/npc_turret.c:54, mission_overlay/npc_at_at.c:15, mission_overlay/npc_at_st.c:86, mission_overlay/npc_shuttle.c:45, mission_overlay/npc_tank_droid.c:36, mission_overlay/npc_wingman.c:101, mission_overlay/npc_ground_transport.c:70, mission_overlay/npc_train_car.c:124, mission_overlay/npc_water_craft.c:76, mission_overlay/npc_at_pt.c:96: ret decl void def s32 |
| `mallocVoiceLineStruct` | menu_overlay/menu_voice_lines.c:72 | menu_overlay/hangar_scene.c:49, menu_overlay/craft_select_menus.c:102: p2 decl s32 def u8 |
| `musyxNoteEventLockedDispatch` | main/musyx_synth.c:1683 | main/streamed_voices_3d_audio.c:679: p0 decl u16 def s16 |
| `parseLoadedSndSection` | main/audio_listener_snd_load.c:292 | mission_overlay/song_slots_cues.c:764: p0 decl s16 def u16 |
| `parseSndFiles` | main/snd_file_parsing.c:152 | main/audio_listener_snd_load.c:137, mission_overlay/song_slots_cues.c:1007: ret decl void def s32 |
| `play3DSoundEventVariant` | main/streamed_voices_3d_audio.c:332 | cinematic_overlay/cutscene_player.c:1292, main/textured_effect_npcs.c:1930: p6 decl s32 def u16; p7 decl s32 def u16; p8 decl s32 def u8; p9 decl s32 def u8<br>menu_overlay/model_viewer.c:132, mission_overlay/npc_probe_droid.c:282, mission_overlay/npc_at_at.c:273, mission_overlay/npc_at_st.c:263, mission_overlay/npc_tank_droid.c:106, mission_overlay/npc_wingman.c:1185, mission_overlay/npc_ground_transport.c:309, mission_overlay/npc_train_car.c:517, mission_overlay/npc_phased_destruction.c:230: ret decl void def s32; p6 decl s32 def u16; p7 decl s32 def u16; p8 decl s32 def u8; p9 decl s32 def u8 |
| `playSongById` | main/snd_file_parsing.c:291 | menu_overlay/craft_select_menus.c:215, menu_overlay/model_viewer.c:131, mission_overlay/song_slots_cues.c:117: p0 decl s32 def u16; p1 decl s32 def u16 |
| `playSongByIdLockCtl` | main/snd_file_parsing.c:251 | main/song_sequencer.c:1041: p4 decl s32 def u8 |
| `playSpeechClip` | main/speech_playback.c:278 | mission_overlay/player_craft_physics.c:1244, mission_overlay/player_craft_physics.c:133, mission_overlay/player_craft_physics.c:713, mission_overlay/dat_item_helpers.c:209, mission_overlay/npc_wingman.c:174, mission_overlay/unidentified_0E4C70.c:20: p1 decl s32 def u8; p3 decl s32 def u16 |
| `processMeshdef1ForLod` | main/display_list_builder.c:1881 | main/mesh_objects.c:102, main/mesh_objects.c:1603: ret decl void def s32 |
| `projectModelBoundsToScreen` | main/model_projection_helpers.c:19 | menu_overlay/hangar_scene.c:134: ret decl u8 def s32; count decl ['void *', 'void *', 'void *', 'void *', 's32', 's32'] def ['BoundsView *', 'void *', 'f32 *', 'f32 *', 'u8'] |
| `queueAudioVoiceCmd` | main/song_sequencer.c:983 | menu_overlay/craft_select_menus.c:1186, menu_overlay/craft_select_menus.c:473: p0 decl s32 def u8; p1 decl s32 def u16; p3 decl s32 def u8 |
| `rand` | main/random_numbers.c:18 | cinematic_overlay/cutscene_player.c:1808, main/heavy_mech_effects.c:313, main/heavy_mech_effects.c:362, mission_overlay/npc_tank_droid.c:273, mission_overlay/npc_wingman.c:175, mission_overlay/npc_actor_helpers.c:1117, mission_overlay/npc_actor_helpers.c:1454, mission_overlay/npc_actor_helpers.c:237: ret decl s16 def u16<br>main/resource_tracking.c:192, main/random_effect_npcs.c:70, mission_overlay/npc_probe_droid.c:6, mission_overlay/npc_debris_field.c:7, mission_overlay/npc_phased_destruction.c:37: ret decl s32 def u16 |
| `readFirstNameTreeEntry` | main/mesh_objects.c:1522 | main/textured_effect_npcs.c:537: ret decl u8 def s32 |
| `readFirstNameTreeEntryFromNode` | main/mesh_objects.c:1541 | main/textured_effect_npcs.c:538: ret decl u8 def s32 |
| `refreshAllSceneNodeInverseTransforms` | main/effect_objects.c:932 | mission_overlay/mission_flow.c:286: count decl ['f32'] def [] |
| `register3DAudioListenerNode` | main/streamed_voices_3d_audio.c:510 | menu_overlay/model_viewer.c:133: ret decl void def s32; p9 decl s32 def u8 |
| `reset_model_animations` | mission_overlay/scripted_actor_effects.c:2161 | mission_overlay/mission_flow.c:100: ret decl void def s32 |
| `resolvePlayerAnimChannelKeyValue` | main/font_and_player_anim.c:879 | include/main/font_and_player_anim.h:13: ret decl u16 def s16 |
| `returnOne_80023334` | main/texture_loader.c:1019 | main/grid_cell_cache.c:9: count decl ['u16', 'void *'] def [] |
| `returnOne_8002335C` | main/texture_loader.c:1027 | main/grid_cell_cache.c:10: count decl ['u16', 'void *'] def [] |
| `returnZero_800F3258` | mission_overlay/npc_actor_helpers.c:1492 | mission_overlay/scripted_actor_effects.c:113: ret decl u8 def s32; count decl ['UnkScriptOwner *', 's32'] def [] |
| `rs_memset` | main/string_utils.c:200 | menu_overlay/jfif_handling.c:6, mission_overlay/npc_wingman.c:7: p1 decl s32 def u8 |
| `safeLookup3DSoundEntry` | main/musyx_synth.c:1893 | mission_overlay/npc_wingman.c:1197: ret decl void def s32 |
| `selectGridCellTileVariant` | main/grid_layer.c:100 | main/terrain_grid_raster.c:295: count decl ['GridMesh *', 'GridFace *', 's32', 's32'] def ['SelCell *'] |
| `setActiveRenderListPtr` | main/display_list_builder.c:468 | main/effect_objects.c:114, mission_overlay/mission_flow.c:288: ret decl void def s32 |
| `setFrameLevelStateBytes` | main/display_list_builder.c:2153 | main/terrain_grid_raster.c:1125, mission_overlay/mission_flow.c:289: ret decl void def s32; p0 decl u8 def s32; p1 decl u8 def s32; p2 decl u8 def s32<br>main/game_settings_save.c:58, menu_overlay/menu_screens.c:2361: ret decl void def s32 |
| `setMusyX3DProperties` | main/streamed_voices_3d_audio.c:475 | menu_overlay/model_viewer.c:238: p5 decl s32 def u8 |
| `setNpcHealth` | mission_overlay/npc_actor_helpers.c:899 | main/explosion_effects.c:1606, mission_overlay/npc_probe_droid.c:7, mission_overlay/npc_shuttle.c:43, mission_overlay/npc_debris_field.c:66, mission_overlay/npc_tank_droid.c:14, mission_overlay/npc_radar_dish.c:35, mission_overlay/npc_ground_troops.c:40, mission_overlay/npc_phased_destruction.c:501: ret decl void def s32 |
| `setPoolEntryPhase` | main/animation_phase_pools.c:144 | mission_overlay/npc_train_car.c:395: p1 decl s32 def f32 |
| `setRenderStateFlagByteOne` | main/display_list_builder.c:2162 | main/effect_objects.c:115: ret decl void def s32<br>mission_overlay/mission_flow.c:290: ret decl void def s32; p0 decl u8 def s32 |
| `setRenderStateFlagByteThree` | main/display_list_builder.c:2176 | main/effect_objects.c:117, menu_overlay/menu_screens.c:2359: ret decl void def s32 |
| `setRenderStateFlagByteTwo` | main/display_list_builder.c:2169 | main/effect_objects.c:116, menu_overlay/menu_screens.c:2360: ret decl void def s32 |
| `slotDispatcherIter` | main/npc_slots.c:138 | mission_overlay/npc_probe_droid.c:315: ret decl void def s32<br>mission_overlay/npc_tank_droid.c:43: ret decl void def s32; p0 decl s32 def u16 |
| `spawnDatStructureNpcByType` | main/dat_npc_setup.c:134 | mission_overlay/npc_dat_item_actor.c:64: ret decl void def u16 |
| `spawnDestructionDebris` | main/debris_npcs.c:89 | mission_overlay/npc_shuttle.c:214: ret decl void def u16 |
| `spawnDestructionEffectBurst` | main/explosion_effects.c:201 | mission_overlay/npc_probe_droid.c:321, mission_overlay/npc_shuttle.c:210, mission_overlay/npc_tank_droid.c:277: ret decl void def u16<br>mission_overlay/npc_at_at.c:532, mission_overlay/npc_at_st.c:438: ret decl void def u16; p1 decl s32 def u16 |
| `spawnDirectionalDebrisBurst` | main/explosion_effects.c:302 | mission_overlay/npc_probe_droid.c:322, mission_overlay/npc_shuttle.c:215: ret decl void def u16 |
| `spawnEffectNpcWithRampedScale` | main/explosion_effects.c:1424 | mission_overlay/player_craft_physics.c:597: p1 decl u16 def s16<br>mission_overlay/npc_at_at.c:528: ret decl void def u16; p1 decl s32 def s16 |
| `spawnMinimalRandomNpc` | main/random_effect_npcs.c:301 | main/explosion_effects.c:676: p1 decl f32 def s32 |
| `spawnNpcAnchoredEffectSlot` | mission_overlay/scripted_actor_effects.c:2091 | mission_overlay/npc_probe_droid.c:157, mission_overlay/npc_wingman.c:1034: ret decl u8 def s32 |
| `spawnRandomBurstNpcVariantWrapper` | main/npc_spawn_groups.c:486 | mission_overlay/npc_wingman.c:357: ret decl s32 def u16 |
| `spawnRandomParticleWithParent` | main/explosion_effects.c:1365 | mission_overlay/player_craft_physics.c:1120: p1 decl u16 def s16 |
| `spawnStubMarkerNpc` | main/craft_npc_spawning.c:587 | main/explosion_effects.c:678: ret decl void def u16; p2 decl f32 def s32; p3 decl f32 def s32; p4 decl s32 def s16 |
| `spawnWaterSprayNpc` | main/explosion_effects.c:1455 | main/textured_effect_npcs.c:1931: ret decl u16 def s32 |
| `stageSoundCueRequestByIdAndParam` | mission_overlay/song_slots_cues.c:1373 | mission_overlay/mission_flow.c:556: count decl ['s32', 's32', 's32', 's32'] def ['s32', 's32'] |
| `startPlayerSlotAnimationChannel` | main/font_and_player_anim.c:603 | menu_overlay/hangar_scene.c:821, menu_overlay/craft_select_menus.c:82: ret decl void def u8 |
| `startPlayerSlotAnimationChannelExt` | main/font_and_player_anim.c:581 | menu_overlay/hangar_scene.c:810: p0 decl s32 def u16; p2 decl s32 def u16; p3 decl s32 def u16; p4 decl s32 def s16; p5 decl s32 def s16 |
| `stopVoiceByHandle` | main/voice_pool.c:195 | main/speech_playback.c:123: ret decl void def s32 |
| `tickHudInstanceTargetingAndSpawns` | mission_overlay/player_xwing.c:64 (still asm) | mission_overlay/player_falcon.c:59: p4 decl s32 def u8 |
| `tickMultiPartVoiceLine` | menu_overlay/menu_voice_lines.c:26 | menu_overlay/hangar_scene.c:195, menu_overlay/craft_select_menus.c:1173: ret decl u8 def s32 |
| `triggerCueWithSlotEffect` | mission_overlay/npc_actor_helpers.c:1410 | main/textured_effect_npcs.c:68, mission_overlay/npc_at_at.c:169, mission_overlay/npc_at_st.c:91, mission_overlay/npc_tank_droid.c:39, mission_overlay/npc_ground_transport.c:73, mission_overlay/npc_train_car.c:128, mission_overlay/npc_water_craft.c:79: p4 decl s32 def u8<br>mission_overlay/npc_turret.c:57, mission_overlay/npc_wingman.c:1080: ret decl s32 def u16; p4 decl s32 def u8<br>mission_overlay/npc_probe_droid.c:82, mission_overlay/npc_ground_troops.c:39: ret decl void def u16; p4 decl s32 def u8 |
| `triggerObjectDestructionEffects` | main/explosion_effects.c:700 | main/debris_npcs.c:186: ret decl void def s32; count decl ['void *', 'void *', 'u16', 's32'] def ['f32 *', 'f32 *', 'u16'] |
| `unlinkMusyXListNode` | main/streamed_voices_3d_audio.c:555 | main/audio_listener_snd_load.c:275: ret decl void def s32 |
| `updateActive3DAudioSource` | main/streamed_voices_3d_audio.c:220 | menu_overlay/model_viewer.c:239, mission_overlay/npc_phased_destruction.c:249: ret decl void def s32 |
| `validateActorTargetLOS` | mission_overlay/npc_actor_helpers.c:103 | main/textured_effect_npcs.c:1567, mission_overlay/npc_probe_droid.c:291, mission_overlay/npc_tank_droid.c:271, mission_overlay/npc_wingman.c:1078, mission_overlay/npc_wingman.c:494, mission_overlay/npc_ground_transport.c:240, mission_overlay/npc_water_craft.c:238: ret decl u8 def s32 |
| `vec3NormalizeInto` | main/math_vec_trig.c:316 | main/textured_effect_npcs.c:389, mission_overlay/npc_probe_droid.c:152, mission_overlay/npc_at_at.c:262, mission_overlay/npc_at_st.c:251, mission_overlay/npc_ground_transport.c:306, mission_overlay/npc_train_car.c:514, mission_overlay/npc_water_craft.c:289: ret decl void def f32 |
| `walkDatTreeAndCollectSubtypes` | main/debris_npcs.c:1224 | mission_overlay/npc_probe_droid.c:286, mission_overlay/unidentified_0E4C70.c:12: count decl ['void *', 'void *'] def ['DatNode *'] |

## Low class (159 symbols)

| Symbol | Definition (or first declaration) | Differing declarations: difference |
|---|---|---|
| `accumulateVectorInObjectFrame` | mission_overlay/hangar_display_npc.c:113 | mission_overlay/player_awing.c:33: p2<br>mission_overlay/player_ywing.c:37: p0; p1; p2 |
| `acquireNpcTargetsInAimCone` | mission_overlay/npc_actor_helpers.c:504 | main/guided_effect_npcs.c:122: p0 |
| `addNpcToVisibilityBucket` | main/mesh_objects.c:767 | mission_overlay/cinematic_camera.c:30, mission_overlay/player_xwing.c:163, mission_overlay/player_tie_interceptor.c:99, mission_overlay/player_t16.c:103, mission_overlay/npc_tank_droid.c:287, mission_overlay/npc_wingman.c:554, mission_overlay/unidentified_0E4C70.c:15, mission_overlay/npc_phased_destruction.c:250: p0 decl s32 def UnkRenderCtx *; p1; p2<br>mission_overlay/player_falcon.c:104: p0 decl s32 def UnkRenderCtx *; p1 decl s32 def D_main_bss_801394E8_type *; p2 |
| `addVec3At0x24` | main/math_vec_trig.c:175 | main/sky_and_walker_effects.c:166, main/heavy_mech_effects.c:35, main/textured_effect_npcs.c:1584, mission_overlay/npc_tank_droid.c:258, mission_overlay/npc_wingman.c:536, mission_overlay/npc_phased_destruction.c:225: p0 |
| `advanceNpcOnCurvedPath` | main/craft_npc_spawning.c:356 | mission_overlay/player_xwing.c:164, mission_overlay/player_falcon.c:105, mission_overlay/player_tie_interceptor.c:100, mission_overlay/player_t16.c:104, mission_overlay/npc_probe_droid.c:309, mission_overlay/npc_phased_destruction.c:251: p0 decl s32 def CraftNode **; p1 decl s32 def void *; p2; p3<br>mission_overlay/npc_wingman.c:555: p0 decl s32 def CraftNode **; p1 decl s32 def void *; p2; p3 decl s32 def CraftNpcCtx * |
| `allocateAndInitCraftNpcContext` | main/craft_npc_spawning.c:312 | mission_overlay/player_xwing.c:160, mission_overlay/player_falcon.c:100, mission_overlay/player_tie_interceptor.c:96, mission_overlay/player_t16.c:100, mission_overlay/npc_probe_droid.c:281, mission_overlay/npc_phased_destruction.c:234: ret<br>mission_overlay/npc_wingman.c:542: ret decl s32 def CraftNpcCtx * |
| `allocateCraftAnimationStateForSlot` | mission_overlay/craft_animation_slots.c:91 | mission_overlay/player_xwing.c:159, mission_overlay/player_falcon.c:99, mission_overlay/player_tie_interceptor.c:95, mission_overlay/player_t16.c:99: p0; p2 |
| `applyDatObjectiveTriggerEffect` | main/dat_npc_setup.c:291 | mission_overlay/dat_event_triggers.c:26: p0 |
| `applyFlagsToMeshTreeOrList` | main/mesh_objects.c:1385 | main/sky_and_walker_effects.c:160: p0; p1 decl s32 def meshdef1 *; p2; p3<br>menu_overlay/menu_screens.c:79, mission_overlay/cinematic_camera.c:154: p0; p1 |
| `assignNpcTargetAndPosition` | main/npc_spawn_groups.c:530 | mission_overlay/npc_wingman.c:358: p2 |
| `attached3DSoundEmitterNpcHandler` | mission_overlay/attached_sound_emitter.c:54 | mission_overlay/player_xwing.c:166, mission_overlay/player_falcon.c:107, mission_overlay/player_tie_interceptor.c:102, mission_overlay/player_t16.c:106: unprototyped |
| `attachedMeshOverlayNpcHandler` | main/resource_tracking.c:109 | mission_overlay/player_xwing.c:167, mission_overlay/player_falcon.c:108, mission_overlay/player_tie_interceptor.c:103, mission_overlay/player_t16.c:107: unprototyped |
| `buildGridCellLabel` | main/grid_layer.c:139 | main/grid_cell_mesh.c:36: ret; p0 |
| `buildRandomCameraFacingOrientation` | main/explosion_effects.c:796 | mission_overlay/npc_probe_droid.c:318: p0 decl s32 def f32 *; p1 |
| `buildRotationMatrixSlot0` | main/math_vec_trig.c:223 | mission_overlay/npc_tank_droid.c:96: p0 |
| `buildRotationMatrixSlot1` | main/math_vec_trig.c:253 | mission_overlay/npc_tank_droid.c:97: p0 |
| `buildRotationMatrixSlot2` | main/math_vec_trig.c:283 | mission_overlay/npc_wingman.c:450: p0 decl s32 def f32 (*)[3] |
| `checkAndReturnByteFlagAsU8` | main/mesh_objects.c:1271 | main/shield_ripple_npcs.c:167: p1 decl void * def s32 |
| `cinematicSplineWalkerNpcHandler` | main/sky_and_walker_effects.c:190 | main/terrain_grid_raster.c:841: p0; p2 |
| `clearModelAnimChannelEntry` | main/model_animation.c:332 | mission_overlay/npc_at_pt.c:260: p0 |
| `clearPendingAndDestroyChildNpc` | mission_overlay/object_context_pool.c:128 | main/textured_effect_npcs.c:1565, mission_overlay/npc_probe_droid.c:287, mission_overlay/npc_tank_droid.c:266, mission_overlay/npc_wingman.c:545, mission_overlay/npc_phased_destruction.c:239: p0 |
| `clearPendingChildNpc` | mission_overlay/npc_actor_helpers.c:1169 | mission_overlay/npc_tank_droid.c:294: p0 decl s32 def UnkPendingChildOwner *<br>mission_overlay/npc_phased_destruction.c:256: p0 |
| `clearVec4QuadStruct` | main/math_vec_trig.c:170 | main/textured_effect_npcs.c:1583, mission_overlay/npc_tank_droid.c:283: p0 |
| `composeQuatToMat3x4` | main/math_vec_trig.c:572 | main/textured_effect_npcs.c:1586, mission_overlay/npc_tank_droid.c:285: p0; p1 |
| `composeRandomRotationMatrix` | main/debris_npcs.c:937 | mission_overlay/npc_probe_droid.c:294, mission_overlay/npc_tank_droid.c:274, mission_overlay/npc_wingman.c:1188, mission_overlay/npc_phased_destruction.c:42: p0; p1 |
| `computeActorAnchorDeltaAfterLOS` | mission_overlay/npc_actor_helpers.c:139 | mission_overlay/npc_tank_droid.c:90, mission_overlay/npc_ground_troops.c:35: p0 decl s32 def UnkLosActor *<br>mission_overlay/npc_at_pt.c:137: p0 |
| `computeNamedAttachPointTransform` | main/mesh_objects.c:986 | main/npc_slots.c:9: p0; p1 decl s32 def u8 *; p4; p5 decl s32 def f32 (*)[3] |
| `craftMountedAnimationNpcHandler` | mission_overlay/npc_mounted_animation.c:72 | main/dat_npc_setup.c:23: unprototyped |
| `createAndInitObject` | mission_overlay/object_context_pool.c:86 | main/textured_effect_npcs.c:1563, main/textured_effect_npcs.c:1964: p0; p2; p3; p4<br>mission_overlay/npc_probe_droid.c:279, mission_overlay/npc_tank_droid.c:261, mission_overlay/npc_wingman.c:537, mission_overlay/npc_phased_destruction.c:227: p0; p2; p3; p4 decl s32 def UnkObjectSpawnData * |
| `datItemActorNpcHandler` | mission_overlay/npc_dat_item_actor.c:67 | main/dat_npc_setup.c:24: unprototyped |
| `destroyObjectOwnedNpcSlot` | mission_overlay/object_context_pool.c:141 | main/textured_effect_npcs.c:1569, mission_overlay/npc_phased_destruction.c:248: p0<br>mission_overlay/npc_probe_droid.c:303, mission_overlay/npc_tank_droid.c:282, mission_overlay/npc_wingman.c:553: p0 decl s32 def UnkOwnedNpcObject * |
| `dispatchCueByCategory` | main/npc_cues_emitters.c:562 | main/guided_effect_npcs.c:123: p2 decl TrailCue * def s32; p3<br>mission_overlay/player_awing.c:36: p2 decl f32 * def s32; p3<br>mission_overlay/player_ywing.c:38, mission_overlay/player_falcon.c:32, mission_overlay/player_t16.c:204: p2 decl void * def s32; p3 |
| `dispatchDatSubtypeByRandomIndex` | main/debris_npcs.c:524 | mission_overlay/npc_probe_droid.c:283, mission_overlay/unidentified_0E4C70.c:10: p0; p1 |
| `dispatchEffectByActorType` | mission_overlay/scripted_actor_effects.c:1955 | mission_overlay/npc_tank_droid.c:269, mission_overlay/npc_wingman.c:549: p0 decl s32 def UnkType1Actor *<br>mission_overlay/npc_phased_destruction.c:242: p0 |
| `dispatchEffectObjectBehavior` | main/effect_objects.c:770 | mission_overlay/player_craft_physics.c:1044: p2 decl f32 * def s32 |
| `dispatchHudInstanceWeaponEffect` | mission_overlay/player_xwing.c:65 (still asm) | mission_overlay/player_falcon.c:60: p3 decl s32 def void * |
| `dispatchSlotAction5IfActive` | mission_overlay/slot_action_dispatch.c:21 | main/textured_effect_npcs.c:1579, mission_overlay/npc_tank_droid.c:296, mission_overlay/npc_wingman.c:566, mission_overlay/npc_phased_destruction.c:258: p0 decl void * def s32; p1<br>mission_overlay/npc_dat_item_actor.c:65: p0 decl D_80130BB8_type * def s32; p1 |
| `distanceAndDopplerNpcHelper` | main/explosion_effects.c:49 (still asm) | mission_overlay/npc_probe_droid.c:300, mission_overlay/npc_wingman.c:1194: p0 |
| `enqueueFormatMessage` | menu_overlay/format_text_elements.c:653 | menu_overlay/menu_screens.c:663: p0 decl s32 def some_texture_context *; p1 |
| `enqueueMeshTypeForCleanup` | main/mesh_objects.c:1564 | mission_overlay/player_xwing.c:162, mission_overlay/player_tie_interceptor.c:98, mission_overlay/player_t16.c:102: p0<br>mission_overlay/player_falcon.c:103: p0 decl s32 def UnkCleanupMesh * |
| `evaluateTargetTrackingVisibility` | mission_overlay/npc_actor_helpers.c:177 | mission_overlay/npc_tank_droid.c:272: p0 decl s32 def UnkLosActor * |
| `extractOrthonormalFrameFromStruct` | main/matrix_frame_math.c:38 | main/sky_and_walker_effects.c:162, main/textured_effect_npcs.c:1581: p0; p1 |
| `extrapolateNpcPositionForCurrentMode` | main/explosion_effects.c:1158 | main/textured_effect_npcs.c:1573, mission_overlay/npc_probe_droid.c:317, mission_overlay/npc_tank_droid.c:288, mission_overlay/npc_wingman.c:560, mission_overlay/unidentified_0E4C70.c:18, mission_overlay/npc_phased_destruction.c:252: p0 |
| `factor5RemoveListNode` | main/streamed_voices_3d_audio.c:386 | mission_overlay/npc_probe_droid.c:284, mission_overlay/npc_tank_droid.c:107, mission_overlay/npc_wingman.c:543, mission_overlay/npc_phased_destruction.c:235: p0 |
| `fillTextureDescriptorNoCopy` | main/texture_loader.c:953 | main/animation_phase_pools.c:34: p1 |
| `findActiveNpcInSlotChain` | main/npc_slots.c:561 | mission_overlay/npc_probe_droid.c:292: p1 decl s32 def findActiveNpcInSlotChain_arg1 * |
| `findHudElementExtremes` | mission_overlay/hud_and_pause_menu.c:172 | mission_overlay/hangar_display_npc.c:12: p0; p1 |
| `findSegmentObjectSphereHit` | main/object_collision.c:21 | main/npc_cues_emitters.c:13: p0 decl u32 def u8 **; p3<br>mission_overlay/npc_at_st.c:171: p0 decl u32 def u8 **; p1; p3<br>mission_overlay/npc_actor_helpers.c:400: p0; p1; p3 |
| `flattenAnimTreeAndAllocateSlot` | main/model_animation.c:227 | mission_overlay/npc_at_pt.c:262: ret; p0 decl s32 def UnkAnimHandleNode *; p1 decl s32 def UnkAnimHeader * |
| `func_mission_overlay_800AA6D0` | mission_overlay/dat_event_triggers.c:29 | mission_overlay/npc_probe_droid.c:289, mission_overlay/npc_tank_droid.c:268, mission_overlay/npc_wingman.c:548, mission_overlay/npc_phased_destruction.c:241: p0; p2 |
| `func_mission_overlay_800E4070` | mission_overlay/unidentified_0E4C70.c:35 | main/dat_npc_setup.c:27: unprototyped |
| `gameStateByteGatedNpcHelper` | main/debris_npcs.c:1131 | mission_overlay/npc_shuttle.c:209: p1 decl void * def s32<br>mission_overlay/npc_phased_destruction.c:45: p1 decl Struct3f * def s32 |
| `generatePerpEmitDirectionWithJitter` | mission_overlay/npc_actor_helpers.c:1348 | mission_overlay/npc_turret.c:55, mission_overlay/npc_probe_droid.c:80: p0 decl s32 def UnkEmitter *; p1 |
| `getActorCurrentValueByType` | mission_overlay/scripted_actor_effects.c:2022 | mission_overlay/npc_wingman.c:1201: p0 decl s32 def UnkType1Actor * |
| `getDatItemByName` | main/dat_file_loading.c:113 | menu_overlay/craft_select_menus.c:220: p0 |
| `getEffectIntensity` | mission_overlay/npc_actor_helpers.c:1391 | mission_overlay/npc_wingman.c:1079: p0 decl s32 def UnkEffectIntensity * |
| `getLevelDatItemByName` | main/dat_file_loading.c:78 | mission_overlay/npc_tank_droid.c:262, mission_overlay/npc_wingman.c:538: ret decl s32 def void *<br>mission_overlay/npc_phased_destruction.c:228: p0 |
| `getNpcContextField8` | main/npc_slots.c:706 | main/textured_effect_npcs.c:1564, mission_overlay/npc_wingman.c:556: ret |
| `getNpcCurrentHealth` | mission_overlay/npc_actor_helpers.c:916 | main/textured_effect_npcs.c:1572, mission_overlay/npc_phased_destruction.c:237: p0<br>mission_overlay/npc_probe_droid.c:316, mission_overlay/npc_tank_droid.c:264, mission_overlay/npc_wingman.c:559: p0 decl s32 def UnkNpcHealth * |
| `getNpcHealthPercentage` | mission_overlay/npc_actor_helpers.c:937 | mission_overlay/npc_wingman.c:173: p0 decl s32 def UnkNpcHealth * |
| `getObjectDetailLevel` | mission_overlay/npc_actor_helpers.c:1099 | mission_overlay/npc_tank_droid.c:289, mission_overlay/npc_wingman.c:1199: p0 decl s32 def UnkNpcDetail * |
| `getObjectMeshTransformOrLocal` | mission_overlay/npc_actor_helpers.c:1136 | mission_overlay/npc_turret.c:58: ret decl s32 def void *; unprototyped<br>mission_overlay/npc_probe_droid.c:77: ret; p0 decl s32 def UnkNpcRenderSource *<br>mission_overlay/npc_tank_droid.c:91: ret; p0 decl s32 def UnkNpcRenderSource *; p1<br>mission_overlay/npc_ground_troops.c:36: p0 decl s32 def UnkNpcRenderSource *; p1<br>mission_overlay/npc_at_pt.c:138: ret; p0; p1 |
| `getObjectNpcTypeId` | mission_overlay/npc_actor_helpers.c:1152 | mission_overlay/npc_turret.c:59, mission_overlay/npc_at_pt.c:95: p0 decl s32 def UnkObjectNpcOwner *<br>mission_overlay/npc_shuttle.c:169: p0 |
| `getPlayerAnimChannelEntryByIds` | main/font_and_player_anim.c:1026 | menu_overlay/craft_select_menus.c:1104: p0 |
| `getTextureTlutEntry` | main/texture_loader.c:1023 | main/grid_cell_cache.c:8: ret |
| `initActorRenderDescriptorIfUninit` | mission_overlay/npc_actor_helpers.c:820 | mission_overlay/npc_probe_droid.c:285, mission_overlay/npc_tank_droid.c:265, mission_overlay/npc_wingman.c:544: p0 decl s32 def UnkActorRenderOwner *; p2; p4<br>mission_overlay/npc_phased_destruction.c:238: p0; p2; p4 |
| `initVec4TripletFromArgs` | main/math_vec_trig.c:199 | main/sky_and_walker_effects.c:155, mission_overlay/npc_tank_droid.c:255, mission_overlay/npc_wingman.c:532, mission_overlay/npc_phased_destruction.c:221: p0 |
| `isAudioVoiceActive` | main/streamed_voices_3d_audio.c:245 | mission_overlay/npc_wingman.c:452: p0 |
| `isPendingChildNpcActive` | mission_overlay/npc_actor_helpers.c:24 | mission_overlay/npc_tank_droid.c:89, mission_overlay/npc_ground_troops.c:34: p0 decl s32 def UnkPendingChildHolder *<br>mission_overlay/npc_at_pt.c:136: p0 |
| `layoutHudSpriteScreenRect` | menu_overlay/format_text_elements.c:875 | menu_overlay/menu_screens.c:2760: p2 |
| `linkHudNodeAndComputeScreenPos` | main/voice_subtitles.c:70 | cinematic_overlay/cutscene_player.c:404, mission_overlay/mission_flow.c:283: p0 |
| `loadAndDecodeTexture` | main/texture_loader.c:970 | main/animation_phase_pools.c:35: p0 |
| `loadAssetAndIterateSubchunks` | main/asset_subchunk_loading.c:14 | main/npc_spawn_groups.c:17, main/random_effect_npcs.c:191: ret decl s32 def u16 *; p2 |
| `lookupHmtMaterialByName` | main/mesh_objects.c:1309 | main/heavy_mech_effects.c:25: ret; p0; p1 decl s32 def u8 *; p2<br>main/textured_effect_npcs.c:1562: p0; p1; p2<br>menu_overlay/menu_screens.c:80: ret; p0; p1<br>mission_overlay/npc_tank_droid.c:260: ret decl s32 def u8 *; p0; p1; p2<br>mission_overlay/npc_wingman.c:10: ret; p0 decl s32 def UnkHmtOwner *; p1 |
| `lookupHmtTextureByName` | main/mesh_objects.c:925 | mission_overlay/player_awing.c:32: p0 decl s32 def D_main_bss_801394E8_type *; p1; p4 decl s32 def f32 (*)[3]<br>mission_overlay/player_ywing.c:36, mission_overlay/npc_tank_droid.c:36: p0 decl s32 def D_main_bss_801394E8_type *; p1; p3; p4 decl s32 def f32 (*)[3]<br>mission_overlay/player_falcon.c:31: p0 decl s32 def D_main_bss_801394E8_type *; p1 decl s32 def u8 *; p3; p4<br>mission_overlay/player_t16.c:203, mission_overlay/npc_wingman.c:101, mission_overlay/npc_at_pt.c:96: p0; p1; p3; p4 decl s32 def f32 (*)[3]<br>mission_overlay/npc_turret.c:54: p0 decl s32 def D_main_bss_801394E8_type *; p1; p3; p4<br>mission_overlay/npc_shuttle.c:45: p0; p1; p3; p4<br>mission_overlay/hud_targeting.c:193: p1 |
| `markModelAnimChannelEntryActive` | main/model_animation.c:322 | mission_overlay/npc_at_pt.c:263: ret; p0; p1 |
| `mat34CrossRowsAndCopyPos` | main/matrix_frame_math.c:7 | main/sky_and_walker_effects.c:164, main/heavy_mech_effects.c:34, mission_overlay/npc_probe_droid.c:277, mission_overlay/npc_tank_droid.c:92, mission_overlay/npc_wingman.c:550, mission_overlay/npc_phased_destruction.c:243: p0; p1 |
| `mat34CrossRowsAndCopyPosPtr` | main/matrix_frame_math.c:22 | mission_overlay/npc_wingman.c:1187, mission_overlay/unidentified_0E4C70.c:9: p0; p1; p2 |
| `mat3x3InverseInto` | include/main/math_vec_trig.h:9 (still asm) | mission_overlay/npc_tank_droid.c:93: p0; p1 |
| `mat3x4Multiply` | include/main/192E0.h:6 (still asm) | main/model_projection_helpers.c:16, main/heavy_mech_effects.c:27, main/textured_effect_npcs.c:1580: p0; p1; p2 |
| `mostlyMusyxFlagGatedHelper` | main/streamed_voices_3d_audio.c:416 | mission_overlay/attached_sound_emitter.c:50, mission_overlay/npc_wingman.c:1196: p0 |
| `npcProbeDriod` | mission_overlay/npc_probe_droid.c:334 | main/dat_npc_setup.c:12: unprototyped |
| `npcTankDroidUpdate` | mission_overlay/npc_tank_droid.c:314 | main/dat_npc_setup.c:18: unprototyped |
| `npcTieVariantUpdate` | mission_overlay/npc_wingman.c:1203 | main/dat_npc_setup.c:10: unprototyped |
| `npcWingmanState2` | mission_overlay/npc_wingman.c:907 | mission_overlay/npc_wingman.c:47: unprototyped |
| `npcWingmanState3` | mission_overlay/npc_wingman.c:930 | mission_overlay/npc_wingman.c:48: unprototyped |
| `npcWingmanState4` | mission_overlay/npc_wingman.c:955 | mission_overlay/npc_wingman.c:49: unprototyped |
| `npcWingmanState5` | mission_overlay/npc_wingman.c:972 | mission_overlay/npc_wingman.c:50: unprototyped |
| `npcWingmanState6` | mission_overlay/npc_wingman.c:1001 | mission_overlay/npc_wingman.c:51: unprototyped |
| `npcWingmanUpdate` | mission_overlay/npc_wingman.c:574 | main/dat_npc_setup.c:20: unprototyped |
| `orthonormalizeFrame` | main/matrix_frame_math.c:86 | main/sky_and_walker_effects.c:163, main/guided_effect_npcs.c:14, main/heavy_mech_effects.c:33, mission_overlay/npc_probe_droid.c:156: p0 |
| `parseDatItemCommon` | main/dat_file_loading.c:22 | mission_overlay/unidentified_0E4C70.c:11, mission_overlay/npc_actor_helpers.c:817: p1<br>mission_overlay/npc_dat_item_actor.c:59: p0; p1 |
| `parseSndFiles` | main/snd_file_parsing.c:152 | main/audio_listener_snd_load.c:137, mission_overlay/song_slots_cues.c:1007: p0 decl s32 def u8 *; p2; p3 decl s32 def u8 *; p4 decl s32 def u8 * |
| `play3DSoundEventVariant` | main/streamed_voices_3d_audio.c:332 | cinematic_overlay/cutscene_player.c:1292, main/textured_effect_npcs.c:1930, menu_overlay/model_viewer.c:132, mission_overlay/npc_probe_droid.c:282, mission_overlay/npc_at_at.c:273, mission_overlay/npc_at_st.c:263, mission_overlay/npc_tank_droid.c:106, mission_overlay/npc_wingman.c:1185, mission_overlay/npc_ground_transport.c:309, mission_overlay/npc_train_car.c:517, mission_overlay/npc_phased_destruction.c:230: p0; p1; p2 |
| `playNpcAmbientEffect` | mission_overlay/npc_turret.c:291 | mission_overlay/npc_turret.c:49: unprototyped |
| `playNpcStateChangeEffect` | mission_overlay/npc_turret.c:112 | mission_overlay/npc_turret.c:51: unprototyped |
| `playSongById` | main/snd_file_parsing.c:291 | main/song_sequencer.c:1040: p2 decl s32 def SNG_file_header *<br>menu_overlay/craft_select_menus.c:215, menu_overlay/model_viewer.c:131, mission_overlay/song_slots_cues.c:117: p2 decl s32 def SNG_file_header *; p3 decl s32 def SongStartOpts * |
| `playSongByIdLockCtl` | main/snd_file_parsing.c:251 | main/song_sequencer.c:1041: p2 decl s32 def SNG_file_header * |
| `popNpcSlotFromTail` | include/main/npc_slots.h:40 (still asm) | main/textured_effect_npcs.c:1561, mission_overlay/npc_probe_droid.c:278, mission_overlay/npc_tank_droid.c:259, mission_overlay/npc_wingman.c:539, mission_overlay/npc_phased_destruction.c:226: p1 |
| `projectPointOntoObjectSphereHit` | main/object_collision.c:64 | mission_overlay/npc_actor_helpers.c:720: p0 |
| `quatFromAxisAngle` | main/math_vec_trig.c:391 | mission_overlay/npc_tank_droid.c:104: p0; p1<br>mission_overlay/npc_wingman.c:1037: p1 |
| `register3DAudioListenerNode` | main/streamed_voices_3d_audio.c:510 | menu_overlay/model_viewer.c:133: p0 |
| `releaseMeshAsset` | main/mesh_objects.c:617 | main/sky_and_walker_effects.c:161, mission_overlay/npc_probe_droid.c:288, mission_overlay/npc_tank_droid.c:267, mission_overlay/npc_wingman.c:546, mission_overlay/unidentified_0E4C70.c:13, mission_overlay/npc_phased_destruction.c:240: p0 |
| `releaseModelAnimSlot` | main/model_animation.c:305 | mission_overlay/npc_at_pt.c:261: p0 |
| `resolveNpcAttachmentPos` | mission_overlay/npc_actor_helpers.c:321 | mission_overlay/npc_shuttle.c:47: p0; p1<br>mission_overlay/npc_tank_droid.c:37, mission_overlay/npc_ground_troops.c:37: p0 decl s32 def void *; p1 |
| `rotateVec3ByMat3x3` | include/main/192E0.h:8 (still asm) | main/resource_tracking.c:30: p0; p1; p2<br>main/sky_and_walker_effects.c:159: p0 |
| `rotateVec3ByQuat` | main/math_vec_trig.c:412 | mission_overlay/npc_tank_droid.c:105: p0; p1; p2<br>mission_overlay/npc_wingman.c:1038: p1; p2 |
| `rs_memset` | main/string_utils.c:200 | mission_overlay/npc_wingman.c:7: p0; p2 |
| `sampleTerrainAtNpcPosition` | main/effect_objects.c:122 (still asm) | main/craft_npc_spawning.c:210, mission_overlay/hud_targeting.c:194: p3<br>mission_overlay/npc_actor_helpers.c:399: p0; p3 |
| `scaleVec3ByRandomRange` | main/debris_npcs.c:975 | mission_overlay/npc_probe_droid.c:295, mission_overlay/npc_tank_droid.c:275, mission_overlay/npc_wingman.c:1189, mission_overlay/npc_phased_destruction.c:43: p0 |
| `setMaterialFlagByIdInMeshTree` | main/mesh_objects.c:1393 | menu_overlay/menu_screens.c:2164: p0 |
| `setModelAnimSlotCycleDuration` | main/model_animation.c:394 | mission_overlay/npc_at_pt.c:264: p0 |
| `setMusyX3DProperties` | main/streamed_voices_3d_audio.c:475 | menu_overlay/model_viewer.c:238: p0; p1; p2 |
| `setNpcHealth` | mission_overlay/npc_actor_helpers.c:899 | mission_overlay/npc_turret.c:52, mission_overlay/npc_probe_droid.c:7, mission_overlay/npc_tank_droid.c:14, mission_overlay/npc_wingman.c:8, mission_overlay/npc_ground_troops.c:40: p0 decl s32 def UnkNpcHealth *; p1; p2<br>mission_overlay/npc_shuttle.c:43, mission_overlay/npc_debris_field.c:66, mission_overlay/npc_phased_destruction.c:501: p0; p1; p2 |
| `setObjectDetailLevel` | mission_overlay/npc_actor_helpers.c:1091 | mission_overlay/npc_turret.c:53, mission_overlay/npc_probe_droid.c:8, mission_overlay/npc_tank_droid.c:15, mission_overlay/npc_wingman.c:9, mission_overlay/npc_ground_troops.c:41: p0 decl s32 def UnkNpcDetail *<br>mission_overlay/npc_shuttle.c:44, mission_overlay/npc_debris_field.c:67: p0 |
| `setObjectFlagBit4` | mission_overlay/npc_actor_helpers.c:1187 | main/textured_effect_npcs.c:1578, mission_overlay/npc_probe_droid.c:314, mission_overlay/npc_tank_droid.c:295, mission_overlay/npc_wingman.c:565, mission_overlay/npc_phased_destruction.c:257: p0 |
| `setObjectSubstructF10IfReady` | mission_overlay/npc_actor_helpers.c:1321 | mission_overlay/npc_at_pt.c:97: p0 decl s32 def u8 * |
| `setupCameraMatrices` | cinematic_overlay/cutscene_player.c:405 (still asm) | main/effect_objects.c:118, main/game_settings_save.c:59: p0 |
| `slotDispatcherIter` | main/npc_slots.c:138 | mission_overlay/npc_shuttle.c:170, mission_overlay/npc_tank_droid.c:43: p2 |
| `spawnByteAnimDebrisDefault` | main/npc_cues_emitters.c:806 | mission_overlay/npc_probe_droid.c:299, mission_overlay/npc_tank_droid.c:279, mission_overlay/npc_wingman.c:1193, mission_overlay/npc_phased_destruction.c:40: p0 |
| `spawnDatStructureNpcByType` | main/dat_npc_setup.c:134 | mission_overlay/npc_dat_item_actor.c:64: p0 |
| `spawnDebris1Npc` | main/debris_npcs.c:997 | mission_overlay/npc_probe_droid.c:296, mission_overlay/npc_tank_droid.c:276, mission_overlay/npc_wingman.c:1190: p0 decl void * def s32; p1 decl void * def s32<br>mission_overlay/npc_shuttle.c:213: p0 decl f32 * def s32; p1 decl f32 * def s32<br>mission_overlay/npc_phased_destruction.c:44: p0 decl Struct3f * def s32; p1 decl Struct3f * def s32 |
| `spawnDestructionEffectBurst` | main/explosion_effects.c:201 | mission_overlay/npc_probe_droid.c:321, mission_overlay/npc_shuttle.c:210, mission_overlay/npc_tank_droid.c:277: p0 |
| `spawnDirectionalDebrisBurst` | main/explosion_effects.c:302 | mission_overlay/npc_probe_droid.c:322, mission_overlay/npc_shuttle.c:215: p0 |
| `spawnNpcAnchoredEffectSlot` | mission_overlay/scripted_actor_effects.c:2091 | mission_overlay/npc_probe_droid.c:157, mission_overlay/npc_wingman.c:1034: p0 decl s32 def UnkType1Actor * |
| `spawnNpcImpactEffectVariant` | mission_overlay/npc_turret.c:144 | mission_overlay/npc_turret.c:50: unprototyped |
| `spawnNpcType0xAFromTemplate` | main/random_effect_npcs.c:241 | main/textured_effect_npcs.c:1570: p0 decl f32 * def s32<br>mission_overlay/npc_probe_droid.c:298, mission_overlay/npc_shuttle.c:208, mission_overlay/npc_tank_droid.c:278, mission_overlay/npc_wingman.c:1192, mission_overlay/npc_phased_destruction.c:41: p0 decl void * def s32 |
| `spawnOrientedEffectIfBudgetOk` | main/debris_npcs.c:1034 | mission_overlay/npc_probe_droid.c:297, mission_overlay/npc_wingman.c:1191: p0; p1 decl s32 def UnkVec3 * |
| `spawnOrientedNpc` | main/debris_npcs.c:1099 | mission_overlay/npc_probe_droid.c:319: p1; p2 |
| `spawnRandomScaleEffectDefault` | main/random_effect_npcs.c:233 | main/textured_effect_npcs.c:1571, mission_overlay/npc_probe_droid.c:320: p0 decl void * def s32 |
| `spawnWaterSprayDebrisAndBurst` | main/explosion_effects.c:1475 | mission_overlay/npc_probe_droid.c:301, mission_overlay/npc_wingman.c:1195: p0 |
| `startStreamedSampleVoice` | main/streamed_voices_3d_audio.c:93 | main/voice_pool.c:301: p1 decl s32 def u16 *; p2; p8 |
| `strlen` | menu_overlay/menu_screens.c:1657 (still asm) | menu_overlay/menu_screens.c:1657: ret; unprototyped |
| `syncType1ActorFrameToAnchorIfZeroGate` | mission_overlay/scripted_actor_effects.c:2049 | mission_overlay/npc_wingman.c:558: p0 decl s32 def UnkType1Actor * |
| `tallyMidDetailObject` | mission_overlay/npc_actor_helpers.c:1496 | mission_overlay/npc_probe_droid.c:313, mission_overlay/npc_tank_droid.c:293, mission_overlay/npc_wingman.c:564, mission_overlay/npc_phased_destruction.c:255: p0 |
| `tickCraftWithPhasedDestruction` | mission_overlay/npc_phased_destruction.c:262 | main/dat_npc_setup.c:30: unprototyped |
| `tickHudInstanceTargetingAndSpawns` | mission_overlay/player_xwing.c:64 (still asm) | mission_overlay/player_falcon.c:59: p3 decl s32 def void * |
| `tickMultiPartVoiceLine` | menu_overlay/menu_voice_lines.c:26 | menu_overlay/hangar_scene.c:195, menu_overlay/craft_select_menus.c:1173: p0 |
| `tickProgressChannel` | mission_overlay/npc_turret.c:56 (still asm) | mission_overlay/npc_at_at.c:167: p0 decl void * def s32; p1; p3 decl s32 def f32 *<br>mission_overlay/npc_at_st.c:90, mission_overlay/npc_ground_transport.c:72, mission_overlay/npc_water_craft.c:78: p0 decl void * def s32; p1<br>mission_overlay/npc_shuttle.c:48: p0 decl u8 * def s32<br>mission_overlay/npc_tank_droid.c:38, mission_overlay/npc_ground_troops.c:38: p1<br>mission_overlay/npc_train_car.c:127: p0 decl void * def s32; p1; p2 decl void * def s32<br>mission_overlay/npc_actor_helpers.c:1374: p0 decl UnkProgressOwner * def s32; p1 |
| `transformLimbStrideAnchorsLocal` | main/explosion_effects.c:764 | mission_overlay/npc_phased_destruction.c:38: p1; p2 decl s32 def f32 * |
| `transformMeshPartIntoWorld` | main/object_collision.c:90 | mission_overlay/npc_phased_destruction.c:39: p0; p1 |
| `transformVec3ByMat34` | include/main/192E0.h:7 (still asm) | main/resource_tracking.c:31, mission_overlay/npc_tank_droid.c:94: p0; p1; p2<br>mission_overlay/npc_phased_destruction.c:245: p0 |
| `triggerCueWithSlotEffect` | mission_overlay/npc_actor_helpers.c:1410 | mission_overlay/npc_turret.c:57, mission_overlay/npc_probe_droid.c:82, mission_overlay/npc_wingman.c:1080, mission_overlay/npc_at_pt.c:99: p0 decl s32 def UnkNpcRenderSource *; p2 decl void * def s32; p3 decl void * def s32<br>mission_overlay/npc_shuttle.c:49: p0; p2 decl void * def s32; p3 decl void * def s32<br>mission_overlay/npc_tank_droid.c:39: p0 decl s32 def UnkNpcRenderSource *; p2 decl TickMtx * def s32; p3 decl void * def s32<br>mission_overlay/npc_ground_troops.c:39: p0 decl s32 def UnkNpcRenderSource *; p2 decl AttachMtx * def s32; p3 decl void * def s32 |
| `tryPlaySpatialSoundWithGates` | mission_overlay/player_craft_physics.c:1125 | mission_overlay/player_xwing.c:161, mission_overlay/player_falcon.c:102, mission_overlay/player_tie_interceptor.c:97, mission_overlay/player_t16.c:101: p1 |
| `unregisterAndFreeNpcSlot` | main/npc_slots.c:112 | main/textured_effect_npcs.c:1574, mission_overlay/npc_probe_droid.c:311, mission_overlay/npc_tank_droid.c:291, mission_overlay/npc_wingman.c:562, mission_overlay/npc_phased_destruction.c:253: p1 |
| `updateActive3DAudioSource` | main/streamed_voices_3d_audio.c:220 | menu_overlay/model_viewer.c:239, mission_overlay/attached_sound_emitter.c:49, mission_overlay/npc_probe_droid.c:310, mission_overlay/npc_tank_droid.c:286, mission_overlay/npc_wingman.c:453, mission_overlay/npc_phased_destruction.c:249: p0; p1; p2 |
| `updateAnimatedTextureStreaming` | cinematic_overlay/cutscene_player.c:842 (still asm) | main/resource_tracking.c:101: p0; p1 |
| `updateObjectFlags110` | mission_overlay/scripted_actor_effects.c:1984 | mission_overlay/npc_tank_droid.c:263, mission_overlay/npc_wingman.c:1186: p0 decl s32 def UnkType1Actor *<br>mission_overlay/npc_phased_destruction.c:229: p0 |
| `updatePlayerHudFrame` | mission_overlay/player_xwing.c:165 (still asm) | mission_overlay/npc_at_st.c:862: p2 |
| `uploadTextureDescriptorData` | main/texture_loader.c:1004 | main/animation_phase_pools.c:36: p0 |
| `validateActorTargetLOS` | mission_overlay/npc_actor_helpers.c:103 | main/textured_effect_npcs.c:1567, mission_overlay/npc_probe_droid.c:291, mission_overlay/npc_tank_droid.c:271, mission_overlay/npc_wingman.c:1078, mission_overlay/npc_wingman.c:494: p0 decl s32 def UnkLosActor * |
| `vec3Cross` | include/main/192E0.h:9 (still asm) | mission_overlay/npc_tank_droid.c:102: p0; p1; p2 |
| `vec3Dot` | main/math_vec_trig.c:326 | mission_overlay/npc_tank_droid.c:99: p0; p1 |
| `vec3Length` | main/math_vec_trig.c:297 | mission_overlay/npc_shuttle.c:216, mission_overlay/npc_tank_droid.c:100: p0 |
| `vec3NormalizeInto` | main/math_vec_trig.c:316 | mission_overlay/npc_tank_droid.c:95: p0; p1 |
| `walkDatTreeAndScaleLeafByFloat` | main/debris_npcs.c:1243 | mission_overlay/npc_probe_droid.c:304, mission_overlay/unidentified_0E4C70.c:14: p0; p1 decl void * def s32 |
| `walkDatTreeAndVisitChildren` | main/debris_npcs.c:630 | mission_overlay/npc_probe_droid.c:308, mission_overlay/unidentified_0E4C70.c:16: p0; p1; p2 |
| `walkMeshdef0List` | main/mesh_objects.c:374 | main/sky_and_walker_effects.c:149, menu_overlay/menu_screens.c:78, mission_overlay/player_xwing.c:156, mission_overlay/player_falcon.c:97, mission_overlay/player_tie_interceptor.c:92, mission_overlay/player_t16.c:96, mission_overlay/npc_turret.c:61, mission_overlay/npc_probe_droid.c:275, mission_overlay/npc_tank_droid.c:253, mission_overlay/npc_wingman.c:530, mission_overlay/unidentified_0E4C70.c:8: ret; p0<br>main/shield_ripple_npcs.c:166, mission_overlay/npc_phased_destruction.c:219: ret; p0 decl s32 def u8 * |
| `wrapAngleToCyclicRange` | main/effect_objects.c:123 (still asm) | main/npc_cues_emitters.c:317, main/explosion_effects.c:48, main/textured_effect_npcs.c:1033, mission_overlay/player_craft_physics.c:459, mission_overlay/npc_probe_droid.c:158, mission_overlay/npc_at_at.c:721, mission_overlay/npc_at_st.c:169, mission_overlay/npc_wingman.c:1035, mission_overlay/npc_train_car.c:1060, mission_overlay/scripted_actor_effects.c:213: p3 decl s32 def f32 *<br>main/craft_npc_spawning.c:176, main/debris_npcs.c:184, main/heavy_mech_effects.c:29: p3 |

## Globals with conflicting types (25)

```text
D_main_bss_80130B4C
    u32: [menu_overlay/hangar_scene.c:661, mission_overlay/hud_targeting.c:23 ]
    s32: [mission_overlay/mission_flow.c:515]
D_main_bss_80130B50
    s32: [cinematic_overlay/cutscene_player.c:2099, cinematic_overlay/cutscene_player.c:680, main/terrain_grid_raster.c:845]
    u32: [mission_overlay/player_craft_physics.c:1214, mission_overlay/player_craft_physics.c:130, mission_overlay/player_hud_tracking.c:155 ]
D_main_bss_80130B58
    s32: [cinematic_overlay/cutscene_player.c:678, mission_overlay/player_tie_interceptor.c:15 , mission_overlay/player_t16.c:20 ]
    s32[]: [mission_overlay/attached_sound_emitter.c:46 ]
D_main_bss_80130C04
    s32: [cinematic_overlay/cutscene_player.c:1800, main/debris_npcs.c:83, main/explosion_effects.c:193]
    void  : [main/npc_spawn_groups.c:15 , main/textured_effect_npcs.c:1292]
D_main_bss_80130C08
    u8  : [cinematic_overlay/cutscene_player.c:1799, main/debris_npcs.c:458, mission_overlay/npc_at_at.c:662]
    void  : [main/npc_spawn_groups.c:16 ]
    s32: [main/explosion_effects.c:194, main/textured_effect_npcs.c:957, mission_overlay/npc_wingman.c:355 ]
D_main_bss_80136DC0
    hmp_context: [main/terrain_grid_raster.c:20, main/grid_cell_mesh.c:34, mission_overlay/player_craft_physics.c:456]
    GridHdr: [main/grid_layer.c:81 ]
    SkyCameraSet: [main/sky_and_walker_effects.c:139 ]
    TerrainGridInfo: [main/terrain_sampling.c:17 ]
    D_main_bss_80136DC0_view: [mission_overlay/mission_flow.c:801]
D_main_bss_80136E08
    SkyLightDir  : [main/sky_and_walker_effects.c:140 ]
    CurvedPathRefA  : [main/craft_npc_spawning.c:205]
D_main_bss_801375D8
    UnkLevelDat: [main/dat_file_loading.c:18 ]
    DatObjectList  : [mission_overlay/dat_event_triggers.c:25 ]
    SceneObjectList  : [mission_overlay/player_craft_physics.c:408]
    (unnamed at mission_overlay/npc_train_car.c:892:8)  : [mission_overlay/npc_train_car.c:895]
    CmTable  : [mission_overlay/npc_mounted_animation.c:68 ]
    SceneDat  : [mission_overlay/song_slots_cues.c:757]
D_main_bss_80137A5C
    GridCellNode  : [main/grid_cell_cache.c:37 ]
    GridCell  : [main/grid_cell_mesh.c:33]
D_main_bss_80137F3C
    u16: [mission_overlay/attached_sound_emitter.c:47 , mission_overlay/radar_display.c:728]
    u32: [mission_overlay/mission_flow.c:668]
D_main_bss_8013800C
    (unnamed at main/effect_objects.c:136:8)[]: [main/effect_objects.c:139 ]
    UnkPlayerMtx[]: [mission_overlay/player_craft_physics.c:192]
    u8[]: [mission_overlay/npc_at_st.c:77]
    u8[][]: [mission_overlay/mission_flow.c:83]
D_main_bss_80138268
    UnkEffectObject[][]: [main/effect_objects.c:105 ]
    D_main_bss_80138268_view[]: [mission_overlay/mission_flow.c:84]
D_main_bss_8013889C
    u32: [include/main/bss_80136FD0.h:11, main/terrain_grid_raster.c:660, main/mesh_objects.c:108]
    s32: [mission_overlay/mission_flow.c:78]
D_main_bss_80138A28
    (unnamed at main/effect_objects.c:140:8)[]: [main/effect_objects.c:143 ]
    UnkSlot3E0[]: [mission_overlay/player_craft_physics.c:594]
D_main_bss_80138D18
    CameraHolder: [main/terrain_grid_raster.c:847]
    UnkSceneNode[]: [main/effect_objects.c:102 ]
    (unnamed at mission_overlay/cinematic_camera.c:29:8): [mission_overlay/cinematic_camera.c:29 ]
    UnkSceneSlot144[]: [mission_overlay/player_craft_physics.c:549]
    XwCell[]: [mission_overlay/player_xwing.c:61 ]
    u8[]: [mission_overlay/player_awing.c:29 ]
    EffectCueMeta[]: [mission_overlay/player_ywing.c:32 ]
    FalconUpdCam[]: [mission_overlay/player_falcon.c:93 ]
    TieCell[]: [mission_overlay/player_tie_interceptor.c:89 ]
    T16Cell[]: [mission_overlay/player_t16.c:93 ]
    AtStViewEntry[]: [mission_overlay/npc_at_st.c:829]
    UnkTriggerVolume[]: [mission_overlay/npc_actor_helpers.c:1053]
    D_main_bss_80138D18_view[]: [mission_overlay/mission_flow.c:85]
D_main_bss_80138D1C
    void  : [cinematic_overlay/cutscene_player.c:505]
    u8  : [main/terrain_grid_raster.c:1192, main/terrain_grid_raster.c:654, main/resource_tracking.c:104 ]
    UnkListenerSource  : [main/audio_listener_snd_load.c:173]
    CurvedPathRefB  : [main/craft_npc_spawning.c:206]
    UnkCameraObject  : [main/explosion_effects.c:43]
    RadarCamRef  : [mission_overlay/radar_display.c:727]
D_main_bss_80139560
    u16[]: [include/main/bss_80139020.h:19, main/textured_effect_npcs.c:1559 , main/textured_effect_npcs.c:1924]
    AtStNpcSlotHeads: [mission_overlay/npc_at_st.c:828]
    u8[]: [mission_overlay/npc_tank_droid.c:249 , mission_overlay/npc_wingman.c:567 ]
D_main_bss_80139574
    u16: [main/npc_spawn_groups.c:114 , main/craft_npc_spawning.c:132, main/debris_npcs.c:178]
    u16[]: [main/random_effect_npcs.c:69 , mission_overlay/npc_dat_item_actor.c:58 ]
D_main_bss_801398C0
    u8[][]: [main/random_effect_npcs.c:188 ]
    u8[]: [main/explosion_effects.c:671, main/textured_effect_npcs.c:959, mission_overlay/npc_at_at.c:664]
D_main_bss_80139900
    u8[]: [main/random_effect_npcs.c:67 ]
    u16[]: [main/debris_npcs.c:364]
D_main_bss_80139920
    u8[][]: [main/random_effect_npcs.c:189 ]
    u8[]: [main/explosion_effects.c:672, main/textured_effect_npcs.c:960, mission_overlay/npc_at_at.c:665]
D_mission_overlay_8010BE18
    ControllerSettings[]: [include/mission_overlay/player_hud_tracking.h:29, mission_overlay/player_xwing.c:60 , mission_overlay/player_falcon.c:18 ]
    AtStSettingsBE18: [mission_overlay/npc_at_st.c:827]
D_mission_overlay_8010BEA8
    f32[][]: [include/mission_overlay/player_hud_tracking.h:30, mission_overlay/player_hud_tracking.c:44]
    s32[][]: [mission_overlay/player_tie_interceptor.c:17 , mission_overlay/player_t16.c:22 ]
D_mission_overlay_8010CA1C
    u32: [include/mission_overlay/mission_flow.h:10, mission_overlay/player_craft_physics.c:602, mission_overlay/player_craft_physics.c:706]
    s32: [mission_overlay/npc_at_st.c:832]
D_mission_overlay_8010CA20
    u32: [include/mission_overlay/mission_flow.h:11, mission_overlay/player_craft_physics.c:1215, mission_overlay/player_craft_physics.c:131]
    s32: [mission_overlay/npc_wingman.c:177 ]
```
