# Code audit: open issues

C in this repo that compiles to the original ROM but breaks C rules: it can behave differently under another compiler,
optimisation level or architecture, or it carries a bug from the original game. This file is a work list for
developers and agents.

**State checked:** commit `1666558` (2026-11-29). Line numbers are from that commit and will drift; search by function
name. The matching ROM proves none of these is safe.

**Source:** a read-only audit run during the tier A port pass, redone against the commit above. The compiler warnings,
static analyzer and declaration comparison were rerun, and the entries in sections 1 to 3 were then checked by reading
the code (or the assembly, where stated). Nothing here has been observed or tested in the running game.

## How to work on an item

Read [`CLAUDE.md`](../../CLAUDE.md) first. The project owner's rule for this work: **legitimate code is more important
than a match, and the ROM must still match.** In order of preference:

1. Write correct C that still matches (real types and fields, the real containing symbol, a union, a fixed prototype).
2. If the only remaining difference is relocation names, keep the correct C and add `reloc_addrs.txt` entries.
3. If no legitimate form matches, restore `INCLUDE_ASM` and keep the corrected C below it as a `NON_MATCHING` draft.
   This is likely wherever the original game has the bug. Say in a comment what behaviour you chose. Exception (owner, 2026-12-01): where the original game has the bug, reproduce it in C with a comment instead (section 4).

Finish with `python3 tools/check_func.py <file.c>` ending in `OBJECT MATCH`. After a header change, run the full
build, hash check and `bash tools/check_all.sh`. Do not rename functions or globals. Delete an item here when it is
done.

**Status words used below**

| Word | Meaning |
|---|---|
| **Confirmed** | The rule break is visible in the current code. This does not say the game ever triggers it. |
| **Possible** | A tool reported it, or it depends on data or callers that were not traced. Investigate first. |

## 1. Unset values (highest priority)

| ID | Where | Problem | Can the game reach it? |
|---|---|---|---|

## 2. Reads and writes outside an object

| ID | Where | Problem | Notes |
|---|---|---|---|
| B6 | `FACE_VTXBUF`, `src/main/display_list_builder.c:391-394` | An `__asm__` symbol alias plus `[-1]` reaches the variable that precedes `D_main_bss_8011A450`. | **Fixed** (phase 1f): one `struct FaceVtxLoad` at `D_main_bss_8011A44C`, reloc lines for the asm. `emitFaceDLCommands` went back to `INCLUDE_ASM` (draft, score 17: the target reads the count through two different addresses). |
| B8 | `src/main/video_scheduler.c` | Pointer arithmetic from one global into its neighbours, including `vs += 10` from a single object. | **Fixed** (phase 1f): one `FbArbiter` struct at `D_main_bss_80128E98`, `SpSchedFlags` at `8011A89B`, `PostSwapFlags` at `8011A8C8`, a `ViModeCopy` union (`OSViMode` + halfword view) at `80128C90`, `D2C` volatile in `bss_801128E0.h`; 46 reloc lines for the asm. No aliases or cross-symbol arithmetic left; every function still matches and `viRetraceHandlerThread` now matches too. Left: display_list_builder.c still declares the per-byte symbols (`8011A8C8` is `u8` there). |
| B9 | `src/mission_overlay/player_craft_physics.c:212-224` | `pos = &arg0->posX; pos[2]` reaches `posZ` through the `posX` field. | **Fixed locally** with a `PlayerPosView` cast in `player_craft_physics.c` (still a struct pun). **To do (header):** declare the position in `struct inner_player_struct` (`include/player.h`) as a `Vec3f`, or 0x04-0x33 as a 3x4 frame, since many sites pass `&p->posX` as a whole frame. About 128 `posX/posY/posZ` uses in 10 files (`player_craft_physics`, `player_xwing`, `player_falcon`, `player_tie_interceptor`, `player_t16`, `npc_at_st`, `mission_flow`, `effect_objects`, `craft_npc_spawning`, ...) then change, and the `PlayerPosView` cast goes. SN gcc rejects anonymous unions, so the names cannot be kept. |

## 3. Calls and expressions that are undefined

| ID | Where | Problem | Status |
|---|---|---|---|
| C15 | `preloadSceneReferencedSongs`, `src/mission_overlay/song_slots_cues.c` | Calls `parseLoadedSndSection` through an `(s32 (*)(s16))` cast (signed load, unmasked); the real prototype takes `u16`, which `cutscene_player.c` needs. Marked `// AUDIT:`. | **Confirmed.** |

## 4. Original game bugs

These were ported, then returned to `INCLUDE_ASM` because no legitimate C matched. The ROM keeps the original
behaviour. Each has a corrected draft next to it and a note in its file's report under
[`docs/breadth_pass/reports/`](../breadth_pass/reports/). The open work is finding legitimate C that matches. **A
draft that picks a replacement value or behaviour is a choice, not a proven fix.**

**Update 2026-12-01 (owner decision):** where the original game has the bug, the C now **reproduces** it, with a
`// original game bug, kept to match` comment. These nine are now in C and match: `freeTextureDataSlot`,
`emitEffectParticlesAlongPath`, `runModelViewerSoundDemo`, `downscaleImageHalfResBoxFilter`,
`spawnInheritedNpcVariantA`, `B` and `C`, `computeNamedAttachPointTransform` and `getSpeechPlaybackElapsedTime`.
The table below describes the original behaviour that the C now keeps. `heavyAttachedAudioEmitterNpcHandler` is
still a draft (score 99).

| Function | File | Draft score | Original problem and reach |
|---|---|---:|---|
| `freeTextureDataSlot` | `src/main/texture_loader.c` | 87 | Reads the palette format one entry past a table. **Normal path.** |
| `emitEffectParticlesAlongPath` | `src/mission_overlay/cinematic_camera.c` | 8 | Unset index. The only caller passes values that avoid it. |
| `runModelViewerSoundDemo` | `src/menu_overlay/model_viewer.c` | 3 | NULL read if a craft count is 0. The counts are 3, 4, 4, 4. |
| `downscaleImageHalfResBoxFilter` | `src/main/image_downscale.c` | 1 | Stores unset width and height if `fmt & 0x8000`. Asset data not checked. |
| `spawnInheritedNpcVariantA` | `src/main/npc_slots.c` | 3 | Sends unset message fields that the receiver reads. |
| `spawnInheritedNpcVariantB` | `src/main/npc_slots.c` | 4 | Same. |
| `spawnInheritedNpcVariantC` | `src/main/npc_slots.c` | 17 | Ignores a failed attach point lookup. Asset data not checked. |
| `heavyAttachedAudioEmitterNpcHandler` | `src/main/shield_ripple_npcs.c` | 99 | Passes three unset matrix values on. The draft uses zeros; intent unknown. |
| `computeNamedAttachPointTransform` | `src/main/mesh_objects.c` | 2 | Was U3: `i` unset on the `name == NULL` path; only its parity is used, so the draft's `i = 0` gives the same result. **Normal path** (`spawnChildNpcWithTransform`). |
| `loadTextureTile` | `src/main/texture_loader.c` | - | Matched directly with the bug kept (2026-12-03). Format 6 with flag 0xC000 (IA16): the mip-level loop never does `lod++`, so every level after the first gets the first level's shift values in its `SetTile`. Every other format increments it. Reach depends on whether any multi-level HMT texture uses that format; asset data not checked. |
| `menuControllerInput` | `src/menu_overlay/menu_screens.c` | - | Matched directly with the bugs kept (2026-12-03, wave 16). `resetMenuSelectionGlobalState` returns nothing, but its `v0` is read as the elite state (two sites). `playerVwingMainUpdate` is called with an extra argument, so its `f32` parameter is always 1.0f. |
| `thread3_video_handle` | `src/main/boot_threads.c` | - | Matched with the bug kept (2026-12-03, wave 16 gate). When `cfg->unk00 != 0`, the framebuffer width, height, depth and the two offsets (`s1`..`s5`) are used without being set. Reach depends on the game config; the shipped default was not checked. |
| `getSpeechPlaybackElapsedTime` | `src/main/speech_playback.c` | 3 | Was U7: `total` unset if `serviceVoicePoolFrame` frees the voice slot between two unlocked calls. The draft uses 0. |

## 5. Needs investigation

All **Possible**.

| ID | Where | What to find out |
|---|---|---|
| P2a | `teardownGridLayerWorker`, `src/main/grid_cell_cache.c` | Unregisters the HUD texture worker without waiting for an in-flight `setupAssetDma` reply (busy flags in `D_main_bss_80137A20`). A late reply from the event queue worker (`asset_dma_manifest.c`) goes to a dead id, the `service_workers.c` lookup returns NULL and `osSendMesg` touches 0x1D0. Same in the original. Whether level teardown always runs after the requests drain was not traced. Also: `shutdownFormatMessageWorker` (menu) has no `-1` guard; its 5 init/shutdown pairs look screen-local but were not proven. |
| P3b | `commitMeshDrawBatchRefs`, `src/main/display_list_builder.c` | Meshes drawn by `renderLitMeshFaceGroup` get flags 0x10 but no `c[0]`/refs lists (all its `emitAllocatedDLCommand` calls pass 0); if 0x20 or 0x40 is ever set on one, the tail walks dereference NULL. Same as the original; the 0x40 setter was not found. |
| P5c | `tickSpeechSubsystem`, `src/main/speech_playback.c` | `D_main_80139B80[D_main_80139C73 - 1]` reads index -1 (0x80139B7C, an unused bss word) when `enqueueSpeechClip` failed and returned 0, e.g. while a menu voice line holds the single stream slot. In bounds, no crash; the subtitle is then timed against handle 0. Same in the original. |
| P6b | `cutsceneDispatchSlotsByFlag`, `src/cinematic_overlay/cutscene_player.c` | A child can be attached to `ENTRY_NODE(parent)` of a 0x80 (hob) entry, whose node is never cleared by the per-frame reset loop, so its child list would carry over between frames. Same as the original; needs cuts-file data to say whether any cutscene does this. |
| P9 | `initOrUpdatePauseScreenDim`, `src/mission_overlay/hud_and_pause_menu.c` | Indexes the 84-byte table `D_mission_overlay_80109D80` (21 levels x 4) with `gCurrentLevel * 4 + idx` and no bound. Safe if `gCurrentLevel` is always below 21; not verified. |
| P8 | Stack structs sent through `slotDispatcherIter` and `spawnNpcOfType` | **The largest gap.** Most handlers were not read to see which message fields they use. U1 and U2 are this kind of bug, so there may be more. |

## 6. Declarations that disagree with definitions

Calling a function through a declaration that does not match its definition is undefined, even when it happens to
work. The comparison at this commit found the groups below. Counts and every site are in the
generated list.

**Status 2026-11-29:** the high class was fixed in commit `349a37a` (one prototype per symbol in its owning header,
local copies deleted); what is left of it is C14 and C15 above. The generated list below is from before that
commit and is stale; regenerate it in phase 4.

- **High class:** return type, parameter count or value class differs. Listed in full in
  [`declaration_mismatches.md`](declaration_mismatches.md).
- **Low class:** pointer type, pointer against 32-bit integer, signedness, narrow width, or an empty `()` list. Also
  listed there.
- **Globals** declared with different types in different files. Also listed there. Check `D_main_bss_80137F3C`
  (`u16` against `u32`: on this big-endian CPU the `u16` view reads the **upper** half),
  `D_main_bss_80139574` and `D_main_bss_80139900` (scalar or `u8` array against `u16` array) and
  `D_mission_overlay_8010BEA8` (`f32` against `s32`) first.

Suggested order:

1. C3 above (`f32` against `s32`).
2. A caller declares a **narrower or different result** than the definition returns, for example `u8` for `s32`
   (`validateActorTargetLOS`, `isPendingChildNpcActive`, `computeActorAnchorDeltaAfterLOS`) or `s16` for `u16`
   (`rand`, `getObjectNpcTypeId`). Check that the values fit.
3. A caller declares a result where the definition is `void` (`buildRotationMatrixSlot2`, `npc_wingman.c:450`; its calls
   there ignore the result).
4. Declared `void` but the definition returns a value, and extra or missing parameters.
5. The low class, one symbol at a time, preferably by moving each prototype into an owning header.

## 7. Portability to current compilers

These do not affect the SN compiler that builds the ROM.

- Clang 18 reports **errors** (mostly integer and pointer conversions without a cast) in 20 files. Most are in
  `mesh_objects.c`, `display_list_builder.c` and `objective_tracking.c`; the rest are in `boot_threads`, `main_heap`, `controller_si_polling`, `asset_dma_manifest`, `pi_dma_worker`, `debug_text`, `npc_spawn_groups`,
  `asset_subchunk_loading`, `text_files`, `lookup_tables_asset_load`, `game_settings_save`, `musyx_synth`, `dat_item_helpers`, `npc_actor_helpers`, `mission_flow`, `infblock` and `inflate`.
- Many calls have **no declaration in scope** (`-Wimplicit-function-declaration`), among them the zlib internals,
  most of the teardown calls in `mission_flow.c`, and `rs_strncmp`, `rs_strncpy`, `rs_memset` and `rand` in several files.
  Add the owning header.
- Raw offset access through `u8 *` casts, type punning between struct views, and assumptions of 32-bit pointers and
  big-endian layout are used throughout. They were not audited and are outside this list.
- `spawnOrientedEffectWithEasedSpin` (`src/menu_overlay/craft_select_menus.c`, was B4) keeps the address of `positions[-4]` as a `u32` so that no out-of-range pointer is formed; it assumes 32-bit pointers.

## 8. Checked and judged not a problem

Recorded so they are not reported again. The tool warns, but the code is safe as written (judged by reading it).

| Where | Why |
|---|---|
| `src/main/display_list_builder.c:1552`, `:1567` (`lut`) | `last` starts at `0xFFFF`, so the first flagged material sets `lut`. It would stay unset only for `matIdx == 0xFFFF`. |
| `src/main/mesh_objects.c:201` (`slash`) and `:339` (`orig`) | Each is used only under the same condition that set it. |
| `src/main/math_vec_trig.c:163` (`p`) | The loop that sets it always runs 3 times. |
| `src/main/math_vec_trig.c:55` (`x`) | Judged a false positive in the first audit; not rechecked. |
| `src/mission_overlay/radar_display.c:566` (`bestDist`) | `best < 0 \|\|` short-circuits until it is set. |
| `src/menu_overlay/jfif_handling.c:544`, `:595` | `ncomps` is limited to 1 or 3, the array size. |
| `src/main/terrain_grid_raster.c:607` | The index is guarded by `lod > 0`. |
| `src/main/sky_and_walker_effects.c:286`, `src/main/guided_effect_npcs.c:202`, `menu_screens.c` `sp10` | Judged false positives in the first audit; not rechecked. |
| `spawnMultiEventNpcWrapper`, `src/main/debris_npcs.c` (was U1) | `tmpl.unk04` is unset in the original too, but `multiEventTemplateNpcHandler` reads its copy (`data+0xB`, at `0x80070590`) only when `data+0xC >= 0`, and the wrapper sets `tmpl.unk08` (copied to `data+0xC`) to -1. |
| `spawnNamedTexturedEmitterNpc` / `npcVortexUpdate`, `src/main/textured_effect_npcs.c` (was U2) | `unk9C` is read only in message 3, under the same cinematic flag `D_main_bss_80130B39` that guards setting `v.src`; the flag changes only outside the NPC lifetime (`cinematicLoopBody`, `runIdleFramesAndLoadSaveData`). |
| `heavyRandomBurstNpcHandler`, `src/main/explosion_effects.c` (was C10) | `if (vis == NULL) vis = NULL;` emits no code; the original also dereferences the message pointer unconditionally for message 4, so the C behaves as the original for every input. It stays as a recorded codegen trick (it blocks `-fcse-skip-blocks`) for the phase 4 inventory. |
| `update3DAudioFrame`, `src/main/streamed_voices_3d_audio.c` (was U4) | Nodes join the list only through `play3DSoundEvent` / `play3DSoundEventVariant`, whose callers all pass flags 7 or 0xF, and bit 0 is never cleared while listed, so `mix[]` is always filled. |
| `decodeRdpFormatFlags` / `decodeRdpSizeFlags`, `src/main/texture_loader.c` (was U6) | The original also leaves `ret` unset for unlisted values, but the only input is an HMT `flags_type` type nibble of 0 to 5, all listed, and its output is the format decoder's only input. |
| `tryPlaySpatialSoundWithGates`, `src/mission_overlay/player_craft_physics.c` (was U5) | `unk0B4` is the craft id; every craft init stores a constant 0 to 8 and the switch covers all of them. The original has no default either. |
| `dispatchSlotAction5IfActive`, `src/mission_overlay/slot_action_dispatch.c` (was P1) | Unreachable: it is called only from `case 7` handlers and no code sends message 7 (every `slotDispatcherIter` call site passes a constant, none is 7). The original leaves offset 2 unset as well; `padC` is stack padding past the real 12-byte message `{src, owner, kind, amount, hit}`. |
| Thread lookups in `src/main/service_workers.c` (was P2) | The original has no NULL checks either. Ids are `++gServiceWorkerNextId`, never reused; the main, event-queue and PI DMA workers are never unregistered, the save and song workers are guarded by `-1`, and the HUD texture worker is created, used and torn down under the same `gCurrentLevel != 10` test. See P2a for one race. |
| `commitMeshDrawBatchRefs`, `src/main/display_list_builder.c` (was P3) | Each tag-k ref is recorded immediately before exactly one push onto list k (`emitAllocatedDLCommand` / `reserveAndEmitDLEntry`), and all three lists are walked oldest first, so the named list is never NULL when its tag comes up. See P3b for the opposite case. |
| `drawTextGlyphRect`, `src/main/display_list_builder.c` (was P4) | `allocateDisplayListBuffer` returns the chunk + 8 after writing through it, so it never returns NULL; exhaustion would fault inside `reclaimDisplayListChunk`, unchecked in the original too. |
| `initSpeechSubsystem` and `tickSpeechSubsystem`, `src/main/speech_playback.c` (was P5a, P5b) | All 6 callers of `initSpeechSubsystem` pass mode 0. `slot->clip` is below 0x2F4 (the table size): `playSpeechClip` checks it and the only `queueSpeechClipWithPriority` caller passes at most 0x2EA. See P5c. |
| `cutsceneNodeAddChild` and `cutsceneDispatchSlotsByFlag`, `src/cinematic_overlay/cutscene_player.c` (was P6) | `par` is always `&gCutsceneEntries[k].unk004`; the `unk050` behind `HOB_NODE` is set and dereferenced for every 0x80 entry by the loader. The `.x` vector read is the right address (a 16-byte `struct CinematicVec3`); only the expression is untidy. |
| `binPolygonIntoTerrainGrid`, `src/main/terrain_grid_raster.c` (was P7) | `D_main_bss_80130C10` is 0x3C bytes, `Vec3f[5]` (map), a centre and four corners; the walk only compares against one past the end. |

The first audit also dismissed the unset `mm[9..11]` values in `heavyAttachedAudioEmitterNpcHandler`. **That was
wrong**; see section 4.

## 9. Fixed since the first audit

Do not reopen these: results used from `dealDamageToNpc` and `isNpcWithinActiveReferenceRange` while declared
`void`; `syncMusyXIfActive` argument forwarding; the `float`/`int` prototype group found in the ported code, including
the swapped arguments of `applyToObjectSubstructByFlag`; indexing before `D_main_bss_80137DBC` (now `gPlayers`);
`TrailAimQuery.hits` sized for 32; the `normalize_vector` return type; duplicated include guards in five headers; and the
missing declarations named in that audit (others remain, see section 7).

## 10. Coverage and how to rerun

**Not covered**

- The static analyzer did not run on `src/main/asset_dma_manifest.c`, `src/main/game_settings_save.c` or `src/mission_overlay/mission_flow.c`.
- Only active C was checked. `NON_MATCHING` drafts and code still in assembly were not.
- Most callees that receive stack structs or buffers, array bounds with run-time indices, general aliasing, and
  NULL dereferences that cross files.
- No GCC `-Wmaybe-uninitialized` pass, no sanitizers, no run in an emulator.

**To rerun** (in WSL, writing outputs outside the repo): preprocess each `src/**/*.c` with `mips-linux-gnu-cpp`
using the Makefile's include paths and `-D_LANGUAGE_C`; then run `clang --target=mips-linux-gnu -x cpp-output
-std=gnu89` with (a) `-fsyntax-only -Wall -Wextra -Wconditional-uninitialized -Warray-bounds-pointer-arithmetic`,
and (b) `--analyze -Xclang -analyzer-checker=core,unix,alpha.core.CastSize,alpha.security.ArrayBoundV2`. For (b), add
`-Wno-int-conversion -Wno-incompatible-function-pointer-types`, or files with those errors are skipped. The
declaration comparison used `-Xclang -ast-dump`, comparing every `FunctionDecl` and file-scope `VarDecl` by name.
Those scripts are not in the repo.
