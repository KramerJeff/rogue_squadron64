# Code audit: open issues

C in this repo that compiles to the original ROM but breaks C rules: it can behave differently under another compiler,
optimisation level or architecture, or it carries a bug from the original game. This file is a work list for
developers and agents.

**State checked:** the second audit (roadmap phase 4), 2026-12-06, branch `claude/code-audit-2`. Line numbers drift;
search by function name. The matching ROM proves none of these is safe.

**Source:** the first audit (tier A port pass, rechecked at `1666558`), then the phase 4 audit: the scripts in
[`tools/audit/`](../../tools/audit/) run over every C file, the P8 message-struct sweep, a matching-trick inventory and
a host sanitizer run. The working reports of phase 4 (one per sweep, with instruction addresses for every Confirmed
item) are in [`phase4/`](phase4/). Items were checked by reading the code and, where stated, the target assembly
(`mips-linux-gnu-objdump -d --disassemble=<func> build/tyler.elf`, byte-identical to the original). Nothing here has
been observed in the running game.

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
| U8 | `createEmblemShadowSprites`, `src/menu_overlay/menu_screens.c` | **Fixed 2026-12-06.** `why2_son_of_why` was set only when `arg0 != 0` but passed as both size arguments on both paths; the original passes the constant 64 (`li a1,64` at `0x800C0658`). The C now passes `0x40U` and sets the label's alpha through a small inline with an `s8` parameter, which gives the original's register allocation without the unset variable. | `OBJECT MATCH`; details in the file's report, "Trick investigation, 2026-12-06". |

## 2. Reads and writes outside an object

| ID | Where | Problem | Notes |
|---|---|---|---|
| B6 | `FACE_VTXBUF`, `src/main/display_list_builder.c:391-394` | An `__asm__` symbol alias plus `[-1]` reaches the variable that precedes `D_main_bss_8011A450`. | **Fixed** (phase 1f): one `struct FaceVtxLoad` at `gVtxLoad`, reloc lines for the asm. `emitFaceDLCommands` went back to `INCLUDE_ASM` (draft, score 17: the target reads the count through two different addresses). |
| B8 | `src/main/video_scheduler.c` | Pointer arithmetic from one global into its neighbours, including `vs += 10` from a single object. | **Fixed** (phase 1f): one `FbArbiter` struct at `gFbArbiter`, `SpSchedFlags` at `8011A89B`, `PostSwapFlags` at `8011A8C8`, a `ViModeCopy` union (`OSViMode` + halfword view) at `80128C90`, `D2C` volatile in `bss_801128E0.h`; 46 reloc lines for the asm. No aliases or cross-symbol arithmetic left; every function still matches and `viRetraceHandlerThread` now matches too. Left: display_list_builder.c still declares the per-byte symbols (`8011A8C8` is `u8` there). |
| B9 | `struct inner_player_struct`, `include/player.h` | `pos = &arg0->posX; pos[2]` reached `posZ` through the `posX` field, and `&p->posX` was passed as a whole 4x3 frame. | **Fixed** (2026-12-06): 0x004-0x033 is `union PlayerFrame frame` (rows `v.pos`, `v.fwd`, `v.up`, `v.vel`; `m` as a `Mat4x3`; `f` as 12 floats for the HUD aim functions and the frame pointer weapon NPCs keep). The `PlayerPosView` and `CraftFrame` casts are gone. Same code. |
| B10 | `bridgeLoadShipBlueprints`, `src/menu_overlay/bridge_level_select.c` | `bridgeShipBlueprintTextureIds` was declared `[8]`; the loop writes 9 entries (same in the original, `sltiu 9` at `0x800B17D0`; the symbol is 0x20 bytes). | **Fixed** (phase 4): declared `[9]`. |
| B11 | `&v.x` / `&obj->unk010` (first float of an x,y,z triple) passed or indexed as a `Vec3f` | 205 GCC sites and 5 analyzer sites in 22 files (pattern P1 in [`phase4/triage.md`](phase4/triage.md#out-of-bounds-null-and-related-diagnostics)). | **Mostly fixed** (2026-12-06): the file-local triples are `{ f32 v[3]; }` structs or `f32[3]` members in 19 files, the player frame as B9, and `submitMeshInstanceIfVisible` takes the `Vec3f` it reads (it only transforms the position) with frame callers passing row 0. Left: `hangar_scene.c` (the bay table read through `gHangarLaunchProgress`, DIFF when retyped; `setMat34Identity(HANGAR_VIEW.unk2C)` over several globals, needs B12-style data layout), shared `struct Struct3f` (`include/common_types.h`) members passed as vectors, and 8 `submitMeshInstanceIfVisible` calls that pass a whole context (`world_devastator.c` 3, `npc_wingman.c` 2, `npc_phased_destruction.c`, `npc_tank_droid.c`, `npc_static_structure.c`) whose position is the first member. Three GCC reports of 48 bytes in 12 (`npc_turret.c` `aimTurretAtTarget`, `npc_at_pt.c` `aimAtPtGunAtTarget`, `explosion_effects.c` beam matrix) pass a real `Mat4x3` member; GCC false positives. **Rest fixed 2026-12-07:** objects that lead with a 4x3 frame have a frame member (`union PlayerFrame` in `npc_wingman.c` `WmObj`/`TvObj` and `npc_static_structure.c`; a file-local union with struct rows where a row is copied whole, in `npc_phased_destruction.c` and `world_devastator.c`), and every call passes the member (`frame.v.pos`, `frame.m`), with a cast only to a callee's view type of the same bytes (`SndFVector`, `MovingPoint`, `BankingBasis`...). `Struct3f` locals and file-local members that are passed as vectors are unions of `f32 v[3]` and the struct (`npc_actor_helpers.c`, `npc_at_st.c`, `intro_crawl.c`, `explosion_effects.c`); `Struct3f` itself is unchanged. `hangar_scene.c`: `gHangarView` is one 0x5C `struct HangarView` (view matrix at 0x2C), and the launch and watch camera tables are indexed from their real base (`gHangarCamStartPositions[bay - 1]`); the `HangarView`/`HangarDrawList` views over `HangarModelLink` are gone. Three relocations now name the real base plus an offset; the ROM is unchanged. The other whole-object calls (`debris_npcs.c`, `npc_train_car.c`, `npc_tank_droid.c`, two in `world_devastator.c`) pass the position member. GCC bounds diagnostics: 26 to 11, all of them the `Mat4x3` false positive above (now also in `npc_wingman.c` ×3 and `world_devastator.c` ×4, sites that passed the whole object before) except `speech_playback.c:190` (`char *[1]` read at index 1, not this pattern). Per-file notes: the "B11 fix, 2026-12-07" sections of the reports. |
| B12 | Globals declared smaller than the object they name, then cast to the real struct | 86 GCC `-Warray-bounds` + 2 writes: the song, cue and music-bank symbols in `song_slots_cues.c`, `gBridgeScenes` in `bridge_level_select.c` (pattern P6). | **Fixed 2026-12-06:** `gMusicRequestedSong`/`8010C140` are `struct SongDesc`, `gMusicBank` is `struct MusicBankFull` (0x30), the interior symbols are members, and the song key is read through a `SongDescKey` view of the same descriptor; `bridgeSceneObjects` is `struct BridgeSceneEntry[4]` (the 0x68 `UnkBridgeScene` was the same object). 88 warnings to 0. |
| B13 | One global's address computed from another | `display_list_builder.c` (`8011437C` from `80114300`; the fog colour at `8011A873` as `8011A8B8 - 0x45`; `8011A870`), `musyx_synth.c` (`8013ACA8 - 8`, removed in phase 4) (pattern P7). | **Fixed 2026-12-06:** the light loop clears `gLightCacheValidMask[d]`; `struct FrameRenderState` (0x4C, `include/main/bss_801128E0.h`) over `8011A870` is the only declaration of the fog, overlay, frame, scheduler (`sched`), SI callback, material count and bucket-count fields, used by `display_list_builder.c`, `video_scheduler.c`, `texture_loader.c`, `main_heap.c` and `render_mode_profiler.c`. |
| B14 | Thread stack tops formed from unrelated small symbols | `PRE_NMI_STACK_TOP`, `VI_RETRACE_STACK_TOP` (pattern P8). | **Fixed 2026-12-06:** `preNmiThreadStack` (0x800) and `viRetraceThreadStack` (0x2000) are defined in `provisional.ld` (splat emits no bss label for an address no code references) and the C uses each array's end. |
| B15 | `(&self->unk1C)[i]`, `src/main/resource_tracking.c` | Neighbouring scalar fields indexed as an array (pattern P9). | **Fixed 2026-12-06:** `unk14[2]` (the "eng_a"/"eng_b" nodes) and `unk1C[2]`. |

## 3. Calls and expressions that are undefined

| ID | Where | Problem | Status |
|---|---|---|---|
| C15 | `preloadSceneReferencedSongs`, `src/mission_overlay/song_slots_cues.c` | Calls `pushSndGroup` through an `(s32 (*)(s16))` cast (signed load, unmasked); the real prototype takes `u16`, which `cutscene_player.c` needs. Marked `// AUDIT:`. | **Fixed 2026-12-07:** `pushSndGroup` takes `s32 gid` (header and definition; the callee hands it on to `sndPushGroup`); the call is a plain `pushSndGroup(p->groupId)`, and every caller still matches. |
| C16 | `processSceneNode` → `renderLitTexturedMeshFaces`, `src/main/display_list_builder.c` | Called with 3 arguments; the definition takes 4 and `transformAndEmitFaceVertices` dereferences the fourth (`ctx->lights`, `0x800189E0`). The original gets `ctx` by register coincidence (a3 untouched). | **Fixed** (phase 4): real prototype, `ctx` passed explicitly; same code. |
| C17 | `checkComplexObjectives`, `src/mission_overlay/objective_tracking.c` | The level handlers were called through `s32 (*)(void)`; `lv8`, `lvb`, `lvc`, `lvf`, `lvg` take `f32 dt` and read it from `$f12`. | **Fixed** (phase 4): the table type is `s32 (*)(f32 dt)` (`include/level_objectives.h`), every `lv_*` handler takes `dt`, the call passes it. |
| C18 | `gHudOpacity`, `src/mission_overlay/mission_flow.c` | An `f32` declared `s32` and set to integer 0 (correct only because 0 and 0.0f share their bits). | **Fixed** (phase 4): `f32`, `0.0f`. |
| C19 | Library prototypes that differed from the C library on purpose | `memcpy(..., u32)` in `asset_dma_manifest.c` and `save_eeprom_pak.c` stopped SN gcc treating `memcpy` as a builtin (otherwise the small copies are inlined); `bzero` in `voice_decode.c` and `strlen` in `hangar_scene.c`, `menu_screens.c` (×4) and `intro_crawl.c` were local copies. | **Fixed 2026-12-06 (owner decision):** the two `memcpy` files get `-fno-builtin` in the `Makefile`; every file now includes `compiler/gcc/string.h` or `PR/os_libc.h` instead of its own prototype. All six files `OBJECT MATCH`. |
| C20 | Prototypes that differ from the definition and are needed to match | `getGlyphTextureIdA` in `bridge_level_select.c` (the header's `u16, u8` adds masking, DIFF 2), `load_hmt_and_hob` in `hangar_scene.c` (the header's `s16` turns `0x8000` into `-32768`, DIFF 1; the callee tests bits 0-2 only). | **Fixed 2026-12-07, one call kept:** `getGlyphTextureIdA(u16 fontId, s32 charCode)` narrows the character into a `u8` local, so the `-1` the bridge passes stays unmasked; the local prototype is gone. `load_hmt_and_hob` has one prototype (`s16 flags`), but the original files disagreed: `mission_flow.c` passes `-0x7FFF` sign-extended and `cutscene_player.c` needs the `s16` too, while the hangar passes `0x8000` unextended (as an unprototyped call does); a `u16` or `s32` parameter breaks one side. The hangar's `#define`/`#undef` and local prototype are gone; its one Naboo starfighter call goes through a cast function pointer, with a comment. Same behaviour. |

## 4. Original game bugs

These were ported, then returned to `INCLUDE_ASM` because no legitimate C matched. The ROM keeps the original
behaviour. Each has a corrected draft next to it and a note in its file's report under
[`docs/matching/reports/`](../matching/reports/). The open work is finding legitimate C that matches. **A
draft that picks a replacement value or behaviour is a choice, not a proven fix.**

**Update 2026-12-01 (owner decision):** where the original game has the bug, the C now **reproduces** it, with a
`// original game bug, kept to match` comment. These nine are now in C and match: `freeTextureDataSlot`,
`countTowCableLaps`, `startIntroCrawlAudio`, `downscaleImageHalfResBoxFilter`,
`spawnInheritedNpcVariantA`, `B` and `C`, `computeNamedAttachPointTransform` and `getSpeechPlaybackElapsedTime`.
The table below describes the original behaviour that the C now keeps. `attachedShieldNpcHandler` is
still a draft (score 99).

| Function | File | Draft score | Original problem and reach |
|---|---|---:|---|
| `freeTextureDataSlot` | `src/main/texture_loader.c` | 87 | Reads the palette format one entry past a table. **Normal path.** |
| `countTowCableLaps` | `src/mission_overlay/tow_cable.c` | 8 | Unset index. The only caller passes values that avoid it. |
| `startIntroCrawlAudio` | `src/menu_overlay/intro_crawl.c` | 3 | NULL read if a craft count is 0. The counts are 3, 4, 4, 4. |
| `downscaleImageHalfResBoxFilter` | `src/main/image_downscale.c` | 1 | Stores unset width and height if `fmt & 0x8000`. 43 ROM textures have that format, but the only caller that downscales (the sky loader) loads only 0x0303 textures (phase 4 host run), so not reached. |
| `spawnInheritedNpcVariantA` | `src/main/npc_slots.c` | 3 | Sends unset message fields that the receiver reads. |
| `spawnInheritedNpcVariantB` | `src/main/npc_slots.c` | 4 | Same. |
| `spawnInheritedNpcVariantC` | `src/main/npc_slots.c` | 17 | Ignores a failed attach point lookup. **Not reached** (section 5 run, 2026-12-06): its callers ask the AT-AT models for "sb"/"sh" and the one power generator model (`pwrgen_HOB`) for "cb1".."cb8", and every one is present. |
| `attachedShieldNpcHandler` | `src/main/shield_ripple_npcs.c` | 99 | Passes three unset matrix values on. The draft uses zeros; intent unknown. |
| `computeNamedAttachPointTransform` | `src/main/mesh_objects.c` | 2 | Was U3: `i` unset on the `name == NULL` path; only its parity is used, so the draft's `i = 0` gives the same result. **Normal path** (`spawnChildNpcWithTransform`). |
| `loadTextureTile` | `src/main/texture_loader.c` | - | Matched directly with the bug kept (2026-12-03). Format 6 with flag 0xC000 (IA16): the mip-level loop never does `lod++`, so every level after the first gets the first level's shift values in its `SetTile`. Every other format increments it. Reach depends on whether any multi-level HMT texture uses that format; asset data not checked. |
| `runMainMenu` | `src/menu_overlay/menu_screens.c` | - | Matched directly with the bugs kept (2026-12-03, wave 16). `resetEliteRoguesState` returns nothing, but its `v0` is read as the elite state (two sites). `drawSaveSlotLogos` is called with an extra argument, so its `f32` parameter is always 1.0f. |
| `thread3_video_handle` | `src/main/boot_threads.c` | - | Matched with the bug kept (2026-12-03, wave 16 gate). When `cfg->unk00 != 0`, the framebuffer width, height, depth and the two offsets (`s1`..`s5`) are used without being set. Reach depends on the game config; the shipped default was not checked. |
| `getSpeechPlaybackElapsedTime` | `src/main/speech_playback.c` | 3 | Was U7: `total` unset if `serviceVoicePoolFrame` frees the voice slot between two unlocked calls. The draft uses 0. |

Found in phase 4 and commented in the C (`// original game bug, kept to match`); all match, the "draft score" column
does not apply:

| Function | File | Original problem and reach |
|---|---|---|
| `updatePlayerHudFrame` | `src/mission_overlay/hud_targeting.c` | Camera mode 3: if vehicle slot 0 is inactive, `m[9..11]` is read unset (`s5` at `0x800FD5A8`, again at `0x800FDC74`). Probably unreachable (slot 0 is the player's). |
| `updateTowCable` | `src/mission_overlay/tow_cable.c` | If all four tracked frames are 1000 or more away, the unset or stale `best` vector moves the trail point (`sp+32` read at `0x800AD9C0`). Rare. Same pattern as `countTowCableLaps`. |
| `writePakSaveRecord`, `readPakSaveRecord` | `src/main/save_eeprom_pak.c` | Controller Pak codes 6, 10, 11 leave `result` unset (owner-accepted, 2026-11-30). Unreachable: every caller passes mode 1 (EEPROM). |
| `writeSaveRecord`, `readSaveRecord` | `src/main/save_eeprom_pak.c` | A mode other than 1 or 2 returns `result` unset (`move v0,s1` at `0x80006900`, `0x80006A74`). Unreachable: the mode is only ever 1 or 2. |
| `npcTurretUpdate` | `src/mission_overlay/npc_turret.c` | `case 9` has no `break` and falls into `case 7`: `dispatchSlotAction5IfActive` reads the message-9 payload as a 12-byte hit message (unset `+4`, `+8..11`) and may send message 5 (`0x800CA128`). No current sender delivers message 9 to a turret (P8-D2-1). |
| `updateDestructionDebrisNpc` | `src/main/craft_npc_spawning.c` | `case 9` falls into `case 11` and overwrites bytes 2-7 of the sender's message (inside its object). Not reached by current senders (P8-D2-2). |
| `findNpcHitAlongVelocity`, `findNpcHitAlongVelocityExcluding` and the inline copies in the audio cue and spray handlers | `src/main/npc_cues_emitters.c` | Every candidate writes its hit into the caller's buffer, so the nearest NPC is sent a farther NPC's hit and part (P8-D1-2). Effects: the AT-AT reads the wrong part name; the coil handler (`npcPowerGeneratorUpdate`) computes `name[7] - '1'` as an index with no range check (always 0-7 in the shipped game: the only "cb_" parts in any model are the one power generator's "cb_trns1".."cb_trns8"); the Word Devastator looks up the wrong part's health. **Likely in normal play** whenever two NPCs on list 14 lie on the segment. |
| `npcProbeDroid` | `src/mission_overlay/npc_probe_droid.c` | Its message-6 reply writes a byte at `+2` (`sb v0,2(s3)` at `0x800CB8D0`) of senders that pass a 2-byte slot id: stack padding in every sender checked, C-level out-of-object write (P8-D1-1). |
| `tickSpeechSubsystem` | `src/main/speech_playback.c` | Was P5c. **Reached in normal play:** when a level script stops a playing objective line (`requestMissionFailed`/`8`) and queues a zero-delay one in the same tick, the single stream slot is still stopping (5 retraces), so `enqueueSpeechClip` fails. The clip is dropped, not retried, and the subtitle is timed against `gSpeechVoiceHandles[-1]` (an unwritten padding word, 0); no crash. Sites: `lv_3.c`, `lv_4.c`, `lv_6.c`, `lv_c.c`, `lv_f.c`, `lv_g.c`. The crash and death lines in `player_craft_physics.c` are dropped the same way when they cut off a voice (`0x80067424`, `0x80067490`). The menu scenario first suspected cannot happen: this runs only in missions and cutscenes. |
| `freeTerrainTextureCache` | `src/main/grid_cell_cache.c` | Was P2a. Unregisters the HUD texture worker without waiting for an in-flight `setupAssetDma` reply; a late reply would fault in the event-queue worker (`osSendMesg` to 0x1D0) and hang the main thread. Not reached as far as timing shows: both teardown paths first wait in `bufferArbiterProducerScanWait` (at least one retrace), and the worker's backlog of at most 32 uncompressed 0x820-byte reads takes about 13-15 ms. |
| `allocObjectPoolNode` | `src/mission_overlay/object_context_pool.c` | (a) **Reached, harmless:** the slot search is `i < 4 - n` (`0x800EC238`), so slot 3 of each 0x6C0-byte block is never used (0x1AC bytes lost per block) and the full-block list `gObjectPoolFullBlocks` is never used. (b) The block-growth `rs_malloc` (`0x800EC258`) is not checked; reach depends on running out of heap mid-level (section 5, A1-pool). |
| `findProbeNpcHit` (in `deflectCraftFromCollisions`) | `src/mission_overlay/object_orientation_steering.c` | Was P8-D2-3. **Reached, harmless:** debris NPCs do join list 14 (`craft_npc_spawning.c`, `0x8006CE3C`), so every frame the player craft moves, each type-20 building in range (955 records in 18 levels) answers the 4-byte type query with an s32 at +4, one word past `q` (sp+0x474), which nothing reads. |
| `applyQueuedLevelSong` | `src/mission_overlay/song_slots_cues.c` | Found 2026-12-07. The loop that should replace the old level song in the music zone stack assigns instead of comparing (`sh` then `beqz` at `0x800EDE28`), so all 8 entries, used or not, take the new level song, including one saved for an outer music zone; if the old level song's group were 0, every entry's group would be cleared instead. **Reached** when a level script switches to stage music (`triggerStageMusicForNamedDatItem`); audible only if the player is inside nested music zones at that moment (leaving the inner zone then plays the new level song, not the outer zone's). |
| `freeNpcDataBlock` | `src/main/npc_slots.c` | Clears only bits 0-1 of the context flags (`0x8003ED60`), so bit 8 (deferred destroy) survives the free; a stale send to the context would destroy it again and push it onto the pool twice. Needs a stale send, i.e. eviction (section 5, P10). Also: with no evictable context `spawnNpcOfType` reads `gNpcContextArrayPtrs[-1]` (`0x80040088`); that needs all 192 contexts mid-dispatch, not reached. |

Found by the host sanitizer run ([`phase4/host_sanitizers.md`](phase4/host_sanitizers.md): the portable C built for
x86 under ASan/UBSan and run on the ROM's own data). All are in C and match. The first three are commented in the
code; the rest are not reached by any caller or by the shipped data, so they are listed here only.

| ID | Function | File | Original problem and reach |
|---|---|---|---|
| J1 | the chroma smoothing loops of the JFIF decoder | `src/menu_overlay/jfif_handling.c` | The edge test compares the absolute column with the tile width (`tileWidth - 1`), not the image width, so at the right edge the smoothing reads 1 byte past the chroma buffer. **Every colour backdrop**; on the N64 one pixel's colour is slightly off. |
| J2 | `freeJfifDecodeState` | `src/menu_overlay/jfif_handling.c` | Never frees `rangeLimit5`: 1,408 bytes leaked per backdrop decode. **Normal path.** |
| H1 | `applyCheatCodeFromInput` | `src/main/cheat_codes_crc.c` | The HALIFAX path returns without freeing the 1 KiB CRC table. Whenever that code is entered. |
| Z1 | `processAssetLoadStep` | `src/main/asset_dma_manifest.c` | A ranged read of a compressed asset that ends before the stream's end never finishes (inflate keeps returning `Z_OK` with no output space); for odd sizes the `chunk--` fix-up wraps `avail_in` and `srcOff`. The partial reads in the code are all of uncompressed assets. |
| L1 | `find_manifest_entry` | `src/main/asset_dma_manifest.c` | A directory name makes `strchr` return NULL and `rs_strncpy` copy a huge count. No caller asks for one. |
| L2 | `find_manifest_entry` and its path building | `src/main/asset_dma_manifest.c` | A path component of 24 or more characters, or a path of 255 or more, overflows the stack buffers. Manifest names are at most 16 characters. |
| H3 | `rs_strncat` | `src/main/asset_dma_manifest.c` | Ignores its size argument. No callers. |
| D2 | `downscaleImageHalfResBoxFilter` | `src/main/image_downscale.c` | Writes past a 1x3 or 3x1 image and divides by zero for heights 4 and 5. No ROM texture has those sizes. |

Also original behaviour, judged not a problem for the shipped game: the old zlib's leaks and window overrun on
corrupt streams (Z2, Z3; every shipped stream is valid), `slerpQuaternions(q, -q)` leaving `w` uninterpolated (H2),
`floatModulo(x, 0)` and the unused `floatMatrixToFixed` converting out-of-range floats (M1), and a JFIF tile width that
does not divide the image width (J3; the game always uses dividing widths).

## 5. Needs investigation

All **Possible**. Every item open on 2026-12-06 was investigated that day (one read-only agent per group, the shipped
data extracted from the ROM; reports in [`phase4/section5.md`](phase4/section5.md)). What it settled is now in section 4 (original bugs) or
section 8 (not a problem). What is left needs a run-time measurement, which only an emulator with breakpoints or a
memory watch can give.

| ID | Where | What to find out |
|---|---|---|
| P10 | NPC context eviction, `spawnNpcOfType` (`src/main/npc_slots.c`) | Slot ids have no generation counter and a freed id is reused LIFO, but every holder of a long-lived id (`trail`, `owner`, `unkE8`, `unkF0`, `vortex[]`, `fx[]`, `unkAC`, `link`) is told before its target dies, except when the 192-context pool is full and `spawnNpcOfType` evicts the lowest-priority context (0x80040024-0x80040068). Does the pool ever fill in a shipped level? Measure the low-water mark of `gNpcNextOpenSlot` (0x80130BC8) per level, or break on the eviction `jal` at 0x80040068. If it never fires, P10, P8-D2-1's stale route, A3 and the `freeNpcDataBlock` bug (section 4) all close. ([`phase4/section5.md`](phase4/section5.md#p10-stale-npc-slot-ids-with-p8-d2-3-and-p8-d2-5-s5slots)) |
| A3 | `allocateNpcSlot` / `spawnNpcOfType`, `src/main/npc_slots.c` | With all 2048 slot nodes in use `allocateNpcSlot` returns 0xFFFF and `spawnNpcOfType` writes `gNpcSlotList[0xFFFF]`, far outside the array. 192 contexts x 16 nodes plus anchors does not rule it out; same measurement as P10. |
| A4 | World Devastator children, `src/main/world_devastator.c` | A killed emitter (dies in about 4 frames) and a shrinking vortex in `deadVortex[]` read the World Devastator through `obj->link` / `s->unk4C` every frame. If the World Devastator is freed inside that window (state 4, or 21 frames out of range), the read goes through a NULL `unk08`. Not traced whether it can. |
| AF2 | `runMainMenu`, `src/menu_overlay/menu_screens.c` | The backdrop decode worker (`runBackdropDecodeWorker`) does a synchronous JFIF `setupAssetDma` and can be unregistered while it waits for the reply (the P2a race, section 4). Four of its five shutdowns follow `bufferArbiterProducerScanWait`, which gives the reply time to arrive; in `runMainMenu` the shutdown comes before the wait. Needs the main menu JFIF sizes against the menu's last-frame timing, or an emulator trace. |
| A1-pool | `allocObjectPoolNode`, `src/mission_overlay/object_context_pool.c` | The block-growth `rs_malloc` is not checked (section 4). Does the heap ever run out during a level? Measure free heap per level. |
| U-bits | `setUnlockBitAndPersist` / `isUnlockBitSet`, `src/main/game_settings_save.c`; callers in `src/cinematic_overlay/cutscene_player.c` | `SaveDataBody.unlockBits` (0xA3) is a bit array, but byte 5 (0xA8) also stores the language and byte 6 the Expansion Pak flag. Intro cutscenes set bit `level + 6` and extros bit `level + 0x16`, so an extro for level 0x12 or higher would set bit 40+ and change the saved language. Is an extro (type 1) ever played for a level that high? Read the cutscene table, or watch byte 0x8013A668 after each extro. Found 2026-12-12. |

P8 (the message-struct sweep) was done in phase 4: 104 spawn sites and all 144 `slotDispatcherIter` sends, by message
kind, with a contract per kind ([`phase4/p8_messages.md`](phase4/p8_messages.md)). Its Confirmed items are in section 4; P8-D2-3 and
P8-D2-5 were settled in the section 5 run (sections 4 and 8); P10 above is the one that depends on run time. Reads
past a DAT record at difficulty above 0 (P8-S1-1) are unreachable: the difficulty index is always 0 in the shipped
game.

### Left from the data and bss wave

Small open items from `claude/data-bss`. None changes the hash.

- `hangar_scene`: `gHangarLaunchSongCmd` fade times sit in its pad bytes; the `SndListener` byte struct is duplicated in `hangar_scene` and `intro_crawl`.
- `npc_at_st`: `gAtStCameraDefs` is `u32[90]` holding float bits.
- `npc_train_car`, `npc_ground_transport`, `npc_water_craft`: the struct field notes lost in the data move belong in their reports.
- `hud_and_pause_menu`: a detached comment; its report says `missionObjectiveSpeechIds[88]` while the code has `[84]`.
- `check_func`: the field-alias span for unsized candidate globals runs to the next symbol (the hash backstops it); there is no test for the old `undefined_names.txt` format.
- Raw word tables worth typing later: `craftShadowQuadTemplate` (`u32[40]`), `gMaterialCombineModes` (raw `Gfx` words).
- `sng.h` `SeqInstance` lacks fields at +0xEC8, +0xEF0 and +0xEF4 (`song_sequencer` uses a union tail view).
- `player_struct_init`'s bss range 0xD10-0x1E90 is the softest owner call (same bytes either way).
- `381C0` stays assembly: unreferenced, and the owner is undecidable between `boot_threads`, `main_heap` and `fatal_error_halt`.
- Stale untracked `asm/nonmatchings` `str*.s` files from converted strings are harmless; a re-split clears them.

### Left from naming wave 9

Open items from `claude/naming-leftovers` (2026-12-13). None changes the hash.

- `undefined_syms_auto.txt` aliases still used from `main` C files: `D_8010BDD8` (`gStickNormalized`, read as a
  struct `{x, y}` array), `D_8010BE18` (`gControllerBindings`: declaring it in `controller_settings.h` moves it in
  `input_and_demo_playback`'s bss), `D_8010BE1E` / `D_8010BE38` (fields of `gControllerBindings[0]`) and
  `D_8010BEA8` (`gButtonHoldTime`, read as `s32`). Each needs the reader's type changed and a hash check.
- Type changes the names wait on: `sng.h` `SeqInstance.unk110[6]` is two track mute masks, the tick fraction, the
  tick step, half the step and the bpm (`song_sequencer.c`); `CutsceneEmitterTemplate.unk00[4]` holds a cull radius
  and a position; the echo configs name only the first element of their tap arrays; `TextureContext.pad20` holds
  the image width and height at +0x30/+0x32 (`menu_screens.c`); `IdleCameraArgs.unk00`; `npc_turret.c`'s
  message-0xA `lifetime` and `maxSpeed` are `s32` zeros that the receiver reads as `f32`.
- `IntroCrawlEchoConfig` (intro_crawl) and `MenuEchoConfig` (menu_screens) are one struct declared twice; the
  hand-written `buildSongTempoSchedule` and `tickAudioBufferUpdate` (`main/8F970`) build and run that echo delay
  line, not a song schedule.
- `D_main_bss_80138926` is read in three subsystems (debug free camera, a HUD mission flag, skipping hit damage) but
  never written in C: likely a debug flag. `func_mission_overlay_800EFD64` / `800EFD6C` are empty stubs called from
  hit handlers; their purpose is not shown.
- `npc_wingman.c` sets the message-0xA `maxSpeed` from `gHomingCueTurnRate`: one of the two names is wrong.
- Many `u32` data tables defined in C (about 40 across the overlays) hold MIPS instruction words between functions'
  rodata; they are kept as padding.

## 6. Declarations that disagree with definitions

Calling a function through a declaration that does not match its definition is undefined, even when it happens to
work. The comparison at this commit found the groups below. Counts and every site are in the
generated list.

**Status 2026-11-29:** the high class was fixed in commit `349a37a` (one prototype per symbol in its owning header,
local copies deleted).

**Status 2026-12-06 (phase 4):** regenerated for the whole tree with `python3 tools/audit/audit.py decls --markdown
docs/code_audit/declaration_mismatches.md`, which now also has a medium class (integer width or signedness) and the
globals: 27 high, 29 medium and 88 low function symbols; 21 high and 27 low globals. Nearly all high-class entries are
local prototypes in `.c` files that disagree with the definition (the triage in
[`phase4/triage.md`](phase4/triage.md#part-3-high-class-entries-of-declaration_mismatchesmd) part 3 checked each: none changes behaviour, because the caller
ignores a result declared `void` elsewhere or a pointer and an integer travel in the same register). The fix is the
one from `349a37a`: delete the local copy and include the owning header. The real cases (C16 to C18) are fixed.
`gLevelDat` is a struct in `dat_file_loading.c` and a pointer elsewhere; every user reads its first word.

**Status 2026-12-06 (roadmap step 1, high-class functions):** 26 of the 27 fixed. Each now has one prototype in its
owning header (new headers `menu_overlay/jfif_handling.h`, `main/voice_decode.h`, `main/image_downscale.h`), the
local copies in 54 files are gone, and callers that use a file-local view struct cast at the call. Definitions
retyped as the triage proposed: `allocAndSetupModelInstance` takes `void *`, `sndSeqCrossFade` the song
command pointers, `spawnHeavyMechSubEffect` a `char *` name, `findMeshInstanceNodeByName` returns `void *`, the two
`runMenu*Screen` take the unused `s32` their caller passes, and `findNpcHitAlongVelocityExcluding` takes the
excluded index as `s32` and narrows it into a `u16` local (the caller in `guided_effect_npcs.c` passes an int).
Regenerated counts: 1 high, 26 medium, 88 low function symbols; 20 high, 27 low globals. Left, each with an
`AUDIT` comment:

- `initVideoBootWrapper`: `boot_threads.c` keeps its own wider prototype. The original caller passed `u16`/`s32`
  unextended; the header's (the definition's) `s16`/`u8`/`u16` gives DIFF 22 in `thread3_video_handle`, and widening
  the definition gives DIFF 22 in `initVideoBootWrapper`.
- `load_hmt_and_hob` (medium class): `hangar_scene.c` passes `0x8000` unextended into the `s16` parameter, so it
  keeps a `u32` prototype and hides the header's copy with a `#define`/`#undef` around `#include "main/mesh_objects.h"`.
- `loadControllerModel` (`menu_screens.c`): the struct-pointer return of `instantiateHobObjectByName` gives DIFF 9 against a
  `void *` return, so that one call goes through a cast function pointer.
- `sndStreamAlloc`'s callback is typed `u8 (*)(u16 *, u32, u16 *, u32, s32)`; `voice_pool.c` passes
  `updateSpeechStreamCallback`, an `s32 (s32 x5)`, through a cast. The callee masks the `u8` it reads.
- `initServiceRegistry` returns `s32` in the header; `boot_threads.c` casts the result to `u8`, which the original
  tests (medium class).

**Status 2026-12-06 (high-class globals):** 17 of the 20 fixed; the regenerated list has 0 high, 27 medium and 85 low
function symbols, 3 high and 27 low globals. Each fixed global has one declaration in the bss header for its address
(`bss_801128E0.h`, `bss_80130B10.h`, `bss_80130BD0.h`, `bss_80136FD0.h`) or in `effect_objects.h`; local externs are
gone from 51 files. `D_80000318` is libultra's `osMemSize` (added to `provisional.ld`), `gspTask` is an `OSTask`
(the local `GspTaskYield` and `RsOSTask` copies are gone), `struct LevelDat` moved into `bss_80136FD0.h` and the
files that viewed `gLevelDat` as their own pointer type now cast its field `file`, `gLevelClearColor`
is a `struct rgba`, and `terrain_grid_raster.c` uses `gGameSettings.unlockAndSettingsFlags[0]`. Left:

- `gGameSettingsCheatCodeFlags`: `attached_sound_emitter.c` keeps `extern s32 gGameSettingsCheatCodeFlags[];` (AUDIT): as a scalar
  the load is scheduled above a store, DIFF 9.
- ~~`gLevelTerrain` and `gSceneViewSlots`~~: done the same day, see below.

**Status 2026-12-06 (struct-view globals):** high-class globals 3 to 1 (only the `gGameSettingsCheatCodeFlags[]` copy above).
`gLevelTerrain` is the level's `struct hmp_context`, declared once in `bss_80130BD0.h`; its four views
(`TerrainGridInfo`, `GridHdr`, `SkyCameraSet`, a `mission_flow.c` view) are gone and their field names are comments in
`hmp.h`. `gSceneViewSlots` is `struct SceneViewSlot[]` (0x144 bytes; the game has one slot) in the new
`include/main/scene_slots.h`, with the camera block as a sub-struct (`initSceneViewSlots` keeps a pointer
to it) and `struct CameraObject` moved there from `effect_objects.c`; the 18 per-file views are gone. Left for the
low class: `gPrimaryViewCamera`, `80138D20` and `80138D24` are separately declared symbols inside that slot
(`camera`, `cam`, `cam.lights`), `80138D1C` with its own view in 16 files. `requestCableCam`'s test of `unk08` (now `slotIndex`) was checked
2026-12-07 and is intended (section 8).

**Status 2026-12-06 (medium class):** 26 of the 27 fixed; the regenerated list has 0 high, 1 medium, 85 low function
symbols and 1 high, 27 low globals. The one left is `load_hmt_and_hob` (the hangar copy above). Each symbol has one
prototype in its owning header (new: `mission_overlay/npc_wingman.h`). Where the caller's narrower or wider view was
the original, the definition moved instead:

- `initVideoBootWrapper` and `advanceVideoFrame` take the caller's `u16`/`s32` parameters and narrow them into
  locals; the `boot_threads.c` copy (and its AUDIT comment) is gone.
- `isMeshSphereVisible` returns `s32` (its four callers use the result unmasked).
- `spawnEffectNpcWithRampedScaleExt`, `spawnGatedDistanceEffectPair`, `spawnSpeedGatedTrailEffect` take a `u16`
  first parameter.
- `musicZoneNpcHandler` has the `npc_update` signature and narrows the message into an `s32` local.

Casts that remain, each needed for the match:

- `npcWingmanUpdate` and `npcTieVariantUpdate` take the message as `s32` (a `u16` parameter is zero-extended on entry:
  DIFF 86 and 99), so `dat_npc_setup.c` casts them to `npc_update` in the spawn calls. A function called through a
  pointer of a different type: harmless here (same registers), listed for section 7.
- `cutscene_player.c` calls `findActiveNpcInSlotChain` and `revalidateNpcSlotIterator` through `s32`-returning
  function-pointer casts (`findActiveNpcInSlotChainS32`, the form `npc_actor_helpers.c` already uses): the target
  uses the `u16` result unmasked (DIFF 40 with the header).
- `game_settings_save.c` compares `(u32)getUsableRdramSize()`; `menu_screens.c` passes `(u8)` to
  `createAccountProfile`.

**Status 2026-12-06 (low class):** all 85 low function symbols and 27 low globals fixed; the regenerated list has
0 high, 1 medium, 0 low function symbols and 1 high, 0 low globals. What is left in section 6 is the two kept copies:
`load_hmt_and_hob` in `hangar_scene.c` and `gGameSettingsCheatCodeFlags[]` in `attached_sound_emitter.c` (DIFF 9 as a
scalar). Each symbol has one declaration, in the header of the file that defines it or, for bss, the
`include/main/bss_<start>.h` covering its address. New headers: `main/rs_heap_blocks.h`, `main/bss_8010D200.h`,
`mission_overlay/npc_turret.h`, `attached_sound_emitter.h`, `npc_at_at.h`, `npc_probe_droid.h`, `npc_tank_droid.h`,
`npc_phased_destruction.h`, `npc_static_structure.h`.

- Most prototypes name a struct that stays local to the defining file through a forward declaration
  (`struct GridCell;`); callers with their own view cast at the call. Types whose fields users need moved into the
  header (`Emitter3DSpawn`, `FramebufferPartition`).
- The scene-slot globals are in `main/scene_slots.h`: `gPrimaryViewCamera` is `struct CameraObject *` (the 16
  per-file views are gone or reached through one cast), `gPlayerCraftMatrices` is `struct ScenePlayerMtxSlot[]`,
  `gCrashCameras` is `struct SceneEffectSlot[]`.
- `gBootConfigPtr` is `struct game_config *` (fields at `0x44` are `memoryConfig.flags`); `gSmokeColorRampAlt` and
  `80139920` are `u8[16][4]`, which keeps `loadExplosionTextures` in its natural form.
- `gCurrentLevel` is `enum Level` everywhere. A `switch` on it compiles as an unsigned range check (`sltiu`), where
  the original used `slti`: three switches read `switch ((s32)gCurrentLevel)`.
- The four NPC update handlers in `dat_npc_setup.c` (`npcProbeDroid`, `npcTankDroidUpdate`,
  `npcPhasedCraftUpdate`, `updateDestructionDebrisNpc`) keep their own parameter types (the `npc_update`
  signature moves code: DIFF 80, 3, 32) and are cast to `npc_update` at the spawn call, like the wingman handlers.
- One union tag renamed to avoid a clash: `union DebrisMsg` in `craft_npc_spawning.c` is `union DestructionDebrisMsg`.
- Call sites that pass a differently typed pointer without a cast still warn (`-W`); they compile the same and are
  section 7 material.

**Status 2026-12-07 (the two kept copies):** both gone; the regenerated list has no entries.

- `gGameSettingsCheatCodeFlags`: `attached_sound_emitter.c` reads `gGameSettings.cheatCodeFlags[0]`, the struct member
  at `0x80130B58` (`include/game_settings.h`). A member, like the array copy before it, is in-struct memory for gcc,
  so the load keeps the original schedule. The relocation names `gGameSettings+0x18` instead of the alias; the ROM is
  unchanged.
- `load_hmt_and_hob`: one prototype (`s16 flags`); the hangar's one `0x8000` call goes through a cast (C20).

- **High class:** return type, parameter count or value class differs. Listed in full in
  [`declaration_mismatches.md`](declaration_mismatches.md).
- **Low class:** pointer type, pointer against 32-bit integer, signedness, narrow width, or an empty `()` list. Also
  listed there.
- **Globals** declared with different types in different files. Also listed there. Check `gPlayer0FlagWord`
  (`u16` against `u32`: on this big-endian CPU the `u16` view reads the **upper** half),
  `D_main_bss_80139574` and `gIonExplosionTextures` (scalar or `u8` array against `u16` array) and
  `gButtonHoldTime` (`f32` against `s32`) first.

Suggested order:

1. C3 above (`f32` against `s32`).
2. A caller declares a **narrower or different result** than the definition returns, for example `u8` for `s32`
   (`validateActorTargetLOS`, `isPendingChildNpcActive`, `computeActorAnchorDeltaAfterLOS`) or `s16` for `u16`
   (`rand`, `getActorTargetSlot`). Check that the values fit.
3. A caller declares a result where the definition is `void` (`buildRotationMatrixZ`, `npc_wingman.c:450`; its calls
   there ignore the result).
4. Declared `void` but the definition returns a value, and extra or missing parameters.
5. The low class, one symbol at a time, preferably by moving each prototype into an owning header.

## 7. Portability to current compilers

These do not affect the SN compiler that builds the ROM.

- **Counts** (`tools/audit/audit.py warnings`, clang 18). Phase 4: 1,802 distinct diagnostics. Start of the portability
  work (2026-12-06): 1,976, with 257 `-Wint-conversion` errors, 21 `-Wincompatible-function-pointer-types` errors and
  37 `-Wimplicit-function-declaration` warnings. **Those error counts were capped:** clang stops after 20 errors in
  a file, so the files with the most errors were undercounted, and the warnings after their 20th error were never
  printed. The pass now runs with `-ferror-limit=0`; measured that way, the tree after tranche 1 had 350
  `-Wint-conversion` errors and 1 function-pointer error. **After tranche 2: no errors at all** (2,000 warnings;
  most are `-Wincompatible-pointer-types`, 1,164, and `-Wpointer-sign`, 378).
- **Tranche 1, done 2026-12-06** (branch `claude/portability`; ROM hash and `check_all.sh` unchanged):
  - Every call now has a declaration in scope (was 37 sites). The owning header is included. New prototypes:
    `loadTowCableSegments` and `renderTowCable` (`tow_cable.h`),
    `fadeOutSpeechForDatItem` (`dat_item_helpers.h`), and `fabsf` (`math_vec_trig.h`, the gcc builtin, as
    `math_vec_trig.c` already declares `fabs`). The calls in `bridge_level_select.c` were implicit;
    the definition now takes the character as `s32` (C20).
  - Every function-pointer error is gone (was 21). NPC update handlers and `createAndInitObject` init callbacks take
    the callback's own signature and convert to their private type in a first local:
    `terrainPointLightNpcHandler`, `terrainRenderNpcHandler`, `attached3DSoundEmitterNpcHandler`,
    `initWdTurretActor`, `initPhasedCraftObject`, `initProbeDroidObject`,
    `initTankDroidObject`, `npcWingmanResetState`, `initShieldGeneratorActor`. `siServiceThread` takes `void *`,
    `piDmaWorker` `OSId *`, and zlib's `check_func` has the `const` of the real zlib.
  - **Method note:** the first-local conversion changed register allocation in two large handlers
    (`worldDevastatorTurretNpcHandler` DIFF 3, `npcShieldGeneratorUpdate` DIFF 21), so those two keep their own
    types and are cast to `npc_update` where `world_devastator.c` registers them. Try the signature first, then
    fall back to the cast at the registration.
- `layoutFontText` (`font_and_player_anim.c`) compared a `char` with `0xFF`, which only works where
  `char` is unsigned: **fixed** in phase 4 (`include/font.h` field is `u8 *`).
- **Tranche 2, done 2026-12-06** (same branch; ROM hash and `check_all.sh` unchanged): every `-Wint-conversion`
  error is gone (350 to 0, in about 60 files).
  - Pattern A, parameters typed `s32` that hold pointers, retyped in the header and the definition, with the
    `(s32)` casts at every caller removed: `spawnExplosionSprite`, `spawnRandomScaleEffectDefault`,
    `spawnDebris1Npc`, `spawnOrientedNpc` (colour), `spawnOrientedEffectIfBudgetOk(Alt)`,
    `spawnShockwaveAtFrame`, `advanceMeshGlowBlink`, `spawnEffectNpcWithRampedScale(Ext)`,
    `spawnRandomParticleWithParent`, `setupPlayerViewCamerasByCraft`, `dispatchSlotAction5IfActive`,
    `checkGunLineOfFireAhead`, `createDropShadowSprites`, `loadDatFile` (`char *`), `walkMeshdef0TreeApplyAnimColors`,
    `findLoadedSongFile` (returns the `struct SNG_file_header *` it holds, as do the `unk10` fields of the three
    song command structs). The spawn templates in `debris_npcs.c`, `random_effect_npcs.c` and
    `explosion_effects.c` hold `void *` positions.
  - Pattern B, NPC objects read as `*(s32 *)(npc + 0x38)`: the NPC files' private structs have pointer fields, raw
    reads are `*(void **)` or the callee's struct type, and the render message is read through the new
    `struct NpcRenderMsg` (`include/main/npc_slots.h`: `ctx` at 0, `path` at 8). Globals holding pointers are
    pointers (`gSndSdirData/50/54` sound files, `gHangarCraftNameText`/`800CDA7C` animation state,
    `gDLPatchBlock` a block of words).
  - Patterns C and E: explicit casts (`osCreateThread` stack tops as `u8 *`, the HOB relocation fix-ups in
    `mesh_objects.c` cast back to their struct pointer, `findAssetAcrossSegments` results cast to `void *`).
  - **Casts kept on purpose**, where the value really is a word: `loadSpeechFile((s32)asset)` (the callee tests the
    address bits), `checkGunLineOfFire(..., (s32)state->unkB4, ...)` in `npc_train_car.c` (the parameter is an
    integer at every other caller), the forwarded words of `advanceVideoFrame`/`initVideoBootWrapper` cast to the
    material builder's pointer types, `spawnDirectionalDebrisBurstAnchored`'s `arg2`/`arg5`, and
    `load_hmt_and_hob(path, (f32 *)nabooStarfighterCheatHash, ...)` in `mission_flow.c`: the original passes the
    cheat hash word in the `animColors` slot. `renderTowCable` still takes `s32 *` (its caller
    in `tow_cable.c` casts); `struct NpcRenderMsg *` would be its real type.
- **Tranche 3, started 2026-12-12** (branch `claude/portability-warnings`; ROM hash and `check_all.sh` unchanged):
  functions that take a name or a string now take `char *`, so string literals pass without `-Wpointer-sign`
  (378 to 139; 1,874 warnings to 1,635): `rs_strcpy`, `rs_strncpy`, `rs_strcat`, `rs_strcmp` (they read through
  `u8 *` locals, as the C library compares unsigned bytes), `instantiateHobObjectByName`,
  `instantiateNamedMeshInstance`, `getHobObjectByName`, `computeAttachPointTransform`, `findMeshInstanceNodeByName`,
  `loadGameOrFrontTxtFile`, `loadVoiceTxtFile`, `get_manifest_entry_type`, the five name lookups in
  `dat_item_helpers.h`, `dealDamagetoDatItem` and `startCutsceneCamera`. `rs_strncat` keeps `u8 *`: its loop tests a
  byte read through the parameter, so `char *` would change `lbu` to `lb`.
  - **No `-Wpointer-sign` left** (2026-12-12, second commit; 1,496 warnings in all). Stale `(u8 *)` casts at call
    sites became `(char *)` or went (string literals). Name fields and tables are `char`: the manifest entry and data
    block names, `ManifestSegment.pathPrefix`, `texture_name`, the attach-point cursor in `mesh_objects.c`, the menu
    save slot name, the AT-AT hit part, the model animation cache, the probe point and Falcon blaster tables.
    `rs_strncmp`, `rs_strcasecmp`, `find_manifest_entry`, `setManifestPathPrefix`, `loadTxtFile`,
    `createAccountProfile` and `applyCheatCodeFromInput` take `char *`; `getFontCharToGlyph` returns the `u8 *`
    table it holds. **Method note:** where code reads the name's bytes and compares or sums them (the name hashes in
    `mesh_objects.c`, the `ply` test in `dat_event_triggers.c`, the `'-'` test in `npc_phased_destruction.c`), keep
    a `u8 *` local and cast at the call, since `char` there turns `lbu` into `lb`.
  - **`-Wincompatible-pointer-types`, first pass** (2026-12-12; 1,044 to 255, 711 warnings in all).
    `struct SndEmitter` (0x44, `fade` at 0x40) is public in `factor5_list.h` and replaces `SndEmitterNode`,
    `SndEmitterUpdateView` and `Unk3DVec`; `rs_memset` takes `void *`. Six workers cleared the twelve NPC and
    cutscene files with the most warnings (`npc_wingman`, `npc_tank_droid`, `npc_train_car`,
    `world_devastator`, `npc_water_craft`, `npc_at_st`, `npc_probe_droid`, `npc_at_at`,
    `npc_phased_destruction`, `npc_turret`, `npc_ground_transport`, `cutscene_player`): stack `u8[0x30]` buffers are
    `Mat4x3` (pass `m[0]` where a callee wants `f32 *`), emitter fields are `struct SndEmitter`, mesh fields are
    `struct MeshInstance *`. Where a callee takes a different opaque view of the same object (`UnkNpcHealth`,
    `UnkNpcDetail`, `UnkObjectFlags14`, `UnkNpcHealthStats`, `UnkVec3`...) the call casts.
  - **Method notes:** a `struct NpcContext *nc = (struct NpcContext *)npc;` local can cost a register and break a
    match; cast inline at each call instead. Retyping `u8 *mesh` to a struct pointer changes every `mesh + N`
    (scale by struct size): write `(u8 *)mesh + N`. gcc 2.8.1 rejects anonymous structs in unions; name the member.
  - **One actor type** (2026-12-12): the object `createAndInitObject` allocates is `struct ActorObject`
    (`object_context_pool.h`): pool bookkeeping at 0, `struct ActorTargeting targeting` at 0x114,
    `struct ActorGun guns[2]` at 0x138, health at 0x190, `npcSlot`/`detailLevel` at 0x198, the status bytes at 0x1A4
    (a union, because `initActorRenderDescriptorIfUninit` tests two of them with one word mask), `payload` at 0x1A8.
    It replaces 21 views in `npc_actor_helpers.c` (`UnkLosActor`, `UnkNpcHealth`, `UnkNpcDetail`,
    `UnkProgressOwner`, `UnkAnimTick`...) and `UnkPooledObject`/`UnkOwnedNpcObject` in `object_context_pool.c`, and
    three private views in the NPC files. `setObjectFlagBit4`/`clearObjectFlagBit4` take `struct NpcContext *` (the
    flags at 0x14 are the context's). 81 casts at callers went with it. Some NPC files keep their own structs for
    the handler data (`payload`), which is not this object.
  - **Handlers as `npc_update`** (2026-12-12): `handleHUD`, `updateDestructionDebrisNpc`, `npcStaticPropUpdate`,
    `skyNpcHandler` and `npcProbeDroid` now have the exact `npc_update` signature, so 24 `(npc_update)` casts at
    `spawnNpcOfType` calls are gone. 11 remain, on handlers whose retype changes code: `npcTankDroidUpdate`
    (score 2 with a `u8 *self` local), `npcPhasedCraftUpdate` (55), `npcWingmanUpdate`/`npcTieVariantUpdate`
    (`u16 action` scores 41/47; they keep `s32`), `worldDevastatorTurretNpcHandler` and `npcShieldGeneratorUpdate`
    (not tried).
  - **Tranche 4** (2026-12-12): `insertLookupEntry`/`setLookupEntryActive` take `void *` (the table holds both UI
    element layouts), `handlePlayerCraftHit` takes its message as `void *`, `setMeshInstanceFlags` takes
    `struct MeshInstance *`. Six workers then took 13 files to 0 (`menu_screens` 6, `npc_static_structure` 3, both
    waiting on headers): the craft select and hangar menus, menu screens, model viewer, debris and explosions, sky
    effects, `npc_static_structure` and six player crafts. Private mesh views became `struct MeshInstance`: the
    matrix at 0x28 is `meshdef0[0].mtx`, 0x1C is `meshdef0[0].meshdef1_pointer`, 0x58 is `meshdef1`, 0x64 is
    `meshdef1[0].flags`. Pointer-type warnings 240 -> 108; 564 warnings in all.
  - **Header fixes** (2026-12-12): `zmemcpy` (and its eight local prototypes) takes `void *`;
    `releaseMeshInstanceId` and `createMeshGlows` take `struct MeshInstance *`; `requestVoiceLineFadeOut` takes
    `struct VoiceLineSequence *`; `startScreenFade`, `accumulateVectorInObjectFrame`,
    `allocateCraftAnimationStateForSlot`, `setNpcHealth` (template), `spawnNpcHitImpactEffects` and the
    `spawnOrientedNpc`/`spawnOrientedEffectIfBudgetOkAlt` positions take `void *` with a typed local, because callers
    pass several layouts of the same thing. 177 casts at callers went. Pointer-type warnings 108 -> 89; 545 in all.
    Removing a cast in front of pointer arithmetic (`(u8 *)p + n`) changes the scaling: the cast stays there.
  - **Zero** (2026-12-12): six workers cleared the last 47 files (stray `&` on arrays, some real types, otherwise one
    cast at the call). Then: the dat-item name helpers (`playStageMusicForNamedDatItem`, `startCutsceneCamera`,
    `calculateDatItemDistanceToPlayer`, `rampNamedDatItemPathSpeed`, `dealDamagetoDatItem`,
    `switchStageMusicForDatItem`) take `const char *`, and the level files' name arrays are `const char` (same
    rodata bytes); the const stops at those wrappers with one cast each, because the lookups below them are not
    const yet. `findModelChildNodeByName` takes `struct MeshInstance *`; `setupActorAnchorTransformType1`,
    `applyDatObjectiveTriggerEffect`, `spawnDatStructureNpcByType` and `getObjectMeshTransformOrLocal` take `void *`
    with a typed local. `-Wincompatible-pointer-types`, its discards-qualifiers form and `-Wpointer-sign` are all 0;
    411 warnings in all (unused parameters and variables, sign compares, maybe-uninitialized).
  - **The rest** (2026-12-12): `include/common.h` defines `UNUSED` (`__attribute__((unused))`; both SN compilers
    accept it and emit nothing). Six workers then cleared 108 files: unused parameters marked `UNUSED`; unused locals
    deleted where the file still matched, otherwise marked (many are frame padding: deleting a `pad[]` moves the
    frame); sign compares and format arguments cast to the type C already converts to; a few `default: break;`.
    411 -> 59 warnings. Then: the two format arrays with padding after the NUL became a struct of the text and the
    padding bytes (same symbol, size and bytes), the K&R definition of `renderLitTexturedMeshFaces` became a
    prototype one (no promoted parameter types, so no change), and the always-false mask compare got a `(u16)` cast
    (a local instead changes the code). 59 -> 54. Self-initialising a local (`u32 ret = ret;`) keeps the match but
    clang still warns. **Then 54 -> 0** (2026-12-12): `include/common.h` defines `UB_INIT(value)`, empty unless
    `AVOID_UB` is defined, and `tools/audit/audit.py` preprocesses with `-DAVOID_UB`. Each of the 53 maybe-unset
    locals has `UB_INIT(0)` (`UB_INIT({0})` for the three structs), and the `menu_screens.c` call that passes game
    text as the `sprintf` format uses `"%s"` under `#ifdef AVOID_UB`. The matching build is unchanged; the audit,
    and any port, see the defined version. Note that the clang analyzer (`audit.py analyze`) now also reads the
    `AVOID_UB` version, so the original-game unset reads in section 4 no longer show up there. Before that: 53
    maybe-uninitialized locals (an initializer adds code in every case tried; some are
    original-game bugs from section 4), two K&R definitions kept to match in `display_list_builder.c`, two format
    strings with an embedded NUL and one runtime format (`menu_screens.c` `sprintf(buf, text)`), all ROM data, and
    one always-false mask compare the original also has (`grid_cell_cache.c`).
  - **Left:** many single casts at calls where a header type is still a placeholder. `updatePlayerHudFrame` (a
    `void *` message with a local scores 93) and `queueMeshGlowsForDraw`
    (`struct MeshInstance *` scores 17-34) keep their types and the casts at callers; `allocFaceRefChunk` returns a
    display-list buffer that callers use as `Gfx **`; `struct ui_element_mk2.prev/next` are `struct ui_element *`;
    `TextureDescriptor`, `SndListener` and the song command structs are private or incomplete; `meshdef1.vertex_pointers` holds
    `Vec3f *` in the bridge hob; `resolveNpcAttachmentPos`'s second parameter is a position, not a `Mat4x3`;
    `ActorObject.health` holds either a value or an `s32 *` table by `status.b.hasSpawnData`.
- **Before tranche 3** (2026-12-07, after the B11 fixes: 1,873 in all, 1,044 `-Wincompatible-pointer-types`, 378
  `-Wpointer-sign`). `-Wincompatible-pointer-types` is mostly struct views of one object passed between
  files, and most of it goes away as structs get real names (the naming plan in the roadmap). `findAssetAcrossSegments`
  still returns `s32`; several callers keep the result in an integer.
- Raw offset access through `u8 *` casts, type punning between struct views, and assumptions of 32-bit pointers and
  big-endian layout are used throughout. They were not audited and are outside this list.
- `updateBridgeBlueLightHobs` (`src/menu_overlay/bridge_level_select.c`, was B4) keeps the address of `positions[-4]` as a `u32` so that no out-of-range pointer is formed; it assumes 32-bit pointers.

## 8. Checked and judged not a problem

Recorded so they are not reported again. The tool warns, but the code is safe as written (judged by reading it).

| Where | Why |
|---|---|
| `src/main/display_list_builder.c:1552`, `:1567` (`lut`) | `last` starts at `0xFFFF`, so the first flagged material sets `lut`. It would stay unset only for `matIdx == 0xFFFF`. |
| `src/main/mesh_objects.c:201` (`slash`) and `:339` (`orig`) | Each is used only under the same condition that set it. |
| `src/main/math_vec_trig.c:157` (`p`) | The loop that sets it always runs 3 times. |
| `src/main/math_vec_trig.c:55` (`x`) | Judged a false positive in the first audit; not rechecked. |
| `src/mission_overlay/radar_display.c:566` (`bestDist`) | `best < 0 \|\|` short-circuits until it is set. |
| `src/menu_overlay/jfif_handling.c:544`, `:595` | `ncomps` is limited to 1 or 3, the array size. |
| `src/main/terrain_grid_raster.c:607` | The index is guarded by `lod > 0`. |
| `src/main/sky.c:286`, `src/main/guided_effect_npcs.c:202`, `menu_screens.c` `sp10` | Judged false positives in the first audit; not rechecked. |
| `spawnTrailNpc`, `src/main/debris_npcs.c` (was U1) | `tmpl.unk04` is unset in the original too, but `trailNpcHandler` reads its copy (`data+0xB`, at `0x80070590`) only when `data+0xC >= 0`, and the wrapper sets `tmpl.unk08` (copied to `data+0xC`) to -1. |
| `spawnWorldDevastatorVortices` / `npcVortexUpdate`, `src/main/world_devastator.c` (was U2) | `unk9C` is read only in message 3, under the same cinematic flag `gCinematicActive` that guards setting `v.src`; the flag changes only outside the NPC lifetime (`cinematicLoopBody`, `runIdleFramesAndLoadSaveData`). |
| `heavyRandomBurstNpcHandler`, `src/main/explosion_effects.c` (was C10) | `if (vis == NULL) vis = NULL;` emits no code; the original also dereferences the message pointer unconditionally for message 4, so the C behaves as the original for every input. It stays as a recorded codegen trick (it blocks `-fcse-skip-blocks`) for the phase 4 inventory. |
| `s3dHandle`, `src/main/streamed_voices_3d_audio.c` (was U4) | Nodes join the list only through `sndAddEmitter` / `sndAddEmitterEx`, whose callers all pass flags 7 or 0xF, and bit 0 is never cleared while listed, so `mix[]` is always filled. |
| `textureFormatToImageType` / `imageTypeToTextureFormat`, `src/main/texture_loader.c` (was U6) | The original also leaves `ret` unset for unlisted values, but the only input is an HMT `flags_type` type nibble of 0 to 5, all listed, and its output is the format decoder's only input. |
| `handlePlayerCraftHit`, `src/mission_overlay/player_craft_physics.c` (was U5) | `unk0B4` is the craft id; every craft init stores a constant 0 to 8 and the switch covers all of them. The original has no default either. |
| `dispatchSlotAction5IfActive`, `src/mission_overlay/slot_action_dispatch.c` (was P1) | No code sends message 7 (every `slotDispatcherIter` call site passes a constant, none is 7). **Corrected in phase 4:** `npcTurretUpdate` also reaches it by falling through from `case 9` (section 4), so "unreachable" holds only while no sender delivers message 9 to a turret. The original leaves offset 2 unset as well; `padC` is stack padding past the real 12-byte message `{src, owner, kind, amount, hit}`. |
| `layoutNextCreditsPage`, `src/menu_overlay/menu_screens.c` | Writes `buf[-1]` if a page begins with plain text; every page start in the shipped credits text (`gCreditsTextPtr`) begins with a `#` directive, so it is never reached. |
| `color` in `src/mission_overlay/cockpit_model.c` | Every hangar item name is `ckpg?r/g/w`, so a colour letter is always found (checked in phase 4; the C comment still says "not yet checked"). |
| The P8 contracts | Kind 2 (destroy, NULL), 3 (`f32 *dt`), 8 (`DatSpawnParams`), 10 (per-handler parameter block), 12 (NULL), 0xE, 0xF: every sender and receiver that can meet agree. Details in [`phase4/p8_messages.md`](phase4/p8_messages.md). |
| Thread lookups in `src/main/service_workers.c` (was P2) | The original has no NULL checks either. Ids are `++gServiceWorkerNextId`, never reused; the main, event-queue and PI DMA workers are never unregistered, the save and song workers are guarded by `-1`, and the HUD texture worker is created, used and torn down under the same `gCurrentLevel != 10` test. The P2a race is in section 4 (`freeTerrainTextureCache`). |
| `applyMeshDLPatches`, `src/main/display_list_builder.c` (was P3) | Each tag-k ref is recorded immediately before exactly one push onto list k (`openVtxLoad` / `openColLoad`), and all three lists are walked oldest first, so the named list is never NULL when its tag comes up. The opposite case (was P3b) is below. |
| `drawTextGlyphRect`, `src/main/display_list_builder.c` (was P4) | `allocateDisplayListBuffer` returns the chunk + 8 after writing through it, so it never returns NULL; exhaustion would fault inside `reclaimDisplayListChunk`, unchecked in the original too. |
| `initSpeechSubsystem` and `tickSpeechSubsystem`, `src/main/speech_playback.c` (was P5a, P5b) | All 6 callers of `initSpeechSubsystem` pass mode 0. `slot->clip` is below 0x2F4 (the table size): `playSpeechClip` checks it and the only `queueSpeechClipWithPriority` caller passes at most 0x2EA. The failed-enqueue case (was P5c) is in section 4 (`tickSpeechSubsystem`). |
| `cutsceneNodeAddChild` and `buildCutsceneSceneGraph`, `src/cinematic_overlay/cutscene_player.c` (was P6) | `par` is always `&gCutsceneEntries[k].unk004`; the `unk050` behind `HOB_NODE` is set and dereferenced for every 0x80 entry by the loader. The `.x` vector read is the right address (a 16-byte `struct CinematicVec3`); only the expression is untidy. |
| `binPolygonIntoTerrainGrid`, `src/main/terrain_grid_raster.c` (was P7) | `gTerrainViewFrustum` is 0x3C bytes, `Vec3f[5]` (map), a centre and four corners; the walk only compares against one past the end. |
| `buildCutsceneSceneGraph`, `src/cinematic_overlay/cutscene_player.c` (was P6b) | All 34 loadable cutscene files (495 records) checked: 312 name a parent, none a 0x80 (hob) entry; all 195 hob entries are leaves. Nothing changes the flags at run time, so every node that gets a child is cleared by the per-frame reset. |
| `applyMeshDLPatches`, `src/main/display_list_builder.c` (was P3b) | The commit list holds only HOB mesh instances; bit 30 of `unk0C` (which sends a mesh to `renderLitMeshFaceGroup`) is 0 in all 867 meshdef1 records of the 149 non-empty HOB files and nothing sets it later. The four meshes `renderLitMeshFaceGroup` does draw are sprites never in that list. No 0x40 setter exists. |
| `spawnChildNpcWithTransform`, `src/main/npc_slots.c` (was P14) | Reached only through the three `spawnInheritedNpcVariant*` wrappers (AT-ST, World Devastator at `world_devastator.c:710`, AT-AT, power generator). Every parent stores `unk08` before spawning and never clears it; destroying the parent unlinks the child, whose parent check then fails before `par` is read. |
| `updatePauseMenu`, `src/mission_overlay/hud_and_pause_menu.c` (was P9) | `gCurrentLevel` comes from the level select (0-18), the demo table (0, 5, 7, 10, 11, 17) or the AT-ST cheat (20); index at most 83, the table's last byte. |
| `attached3DSoundEmitterNpcHandler`, `src/mission_overlay/attached_sound_emitter.c` (was P12) | The 139 wingman records in the 24 DAT files use types 0-5 and 7, so `kind` is at most 16 of 18. |
| `updateActorTargetSelection`, `src/mission_overlay/npc_actor_helpers.c` (was P13) | Every DAT record and type-7 command 0x20 that can reach it gives a mode in 0-10. |
| `getDatItemHealth` and the `objective_tracking.c` type query (was P15) | `allocObjectPoolNode` returns NULL only with no live pooled object and a failed `rs_malloc`; the turret or wingman then faults in its own first update or spawn (`0x800EFE2C`, `initActorGun`), before any health query. |
| Unchecked HOB lookups (was P11) | Every name looked up without a check ("sb", "sh", "a", "b", "sf1".."sf4", the AT-AT leg names, "shld", "01".."04", "vacu0", "cb1".."cb8", "03") is present in every model the lookup can run against (all 347 objects of the 172 HOB files and the NPC records of all 21 levels checked). |
| `shutdownBackdropDecodeWorker` (menu overlay, was half of P2a) | Its 4 inits and 5 shutdowns pair up inside single `menuOverlayInit` cases with no early return, so the `-1` initial id never reaches `unregisterServiceWorker`. The in-flight reply race is section 5, AF2. |
| P8-D2-5 (two message 0x1000 payloads) | All five senders of the 4-byte payload take the id from a burst spawned in the same call or from the cutscene's anchor, re-checked every frame; `resolveNpcContextByIndex` has no callers. The reverse direction needs eviction (section 5, P10) and is harmless. |
| `initSpeechSubsystem`, `src/main/speech_playback.c` (GCC: subscript above the bounds of `char *[1]`, checked 2026-12-07) | `speechAssetNames` has one entry (`size:0x4`), and the `mode != 0` branch would index it with `mode`. All six callers pass 0, so that branch is unused code. |
| `requestCableCam`, `src/main/effect_objects.c` (checked 2026-12-07) | It tests the camera's `slotIndex` (0x08, the player's view camera 0-4) against 3, not the view mode at 0x04. That is intended: camera 3 is tested the same way at five other sites in the file, and line 2106 tests the inverse condition (`(flags & 0x10) && slotIndex != 3`). |

The first audit also dismissed the unset `mm[9..11]` values in `attachedShieldNpcHandler`. **That was
wrong**; see section 4.

## 9. Fixed since the first audit

Do not reopen these: results used from `dealDamageToNpc` and `isNpcWithinActiveReferenceRange` while declared
`void`; `syncMusyXIfActive` argument forwarding; the `float`/`int` prototype group found in the ported code, including
the swapped arguments of `tickActorGun`; indexing before `D_main_bss_80137DBC` (now `gPlayers`);
`TrailAimQuery.hits` sized for 32; the `normalize_vector` return type; duplicated include guards in five headers; and the
missing declarations named in that audit (others remain, see section 7).

Fixed in phase 4 (2026-12-06): C16 to C18, B10, the `char` comparison in `layoutFontText`, the analyzer
blockers in `display_list_builder.c`, `font_and_player_anim.c`, `game_settings_save.c`, `grid_cell_cache.c` and
`hangar_scene.c`, the `attached3DSoundEmitterNpcHandler` declared as data in `npc_wingman.c`, the end of rspboot
read through the unrelated `findModelAnimKeyframeByPhase` (now `rspbootTextEnd`), and the missing declarations in
`infblock.c`, `inflate.c`, `infcodes.c`, `lookup_tables_asset_load.c`, `texture_loader.c`, `mission_flow.c` and
`math_vec_trig.c`. The matching tricks removed are in section 11.

## 10. Coverage and how to rerun

**Covered in phase 4:** every active C file (157) by all four static passes; every `spawnNpcOfType` and
`slotDispatcherIter` site (P8); every matching trick (section 11); the three `NON_MATCHING` drafts (all compile, scores
8, 12 and 58 as written); a host ASan/UBSan run of the code that runs without the hardware (zlib inflate and the asset loader on all 665
compressed ROM streams plus fuzzing, the manifest lookup, the JFIF decoder on the 61 ROM JPEGs, string, CRC, RNG and
math helpers, the image downscaler on 319 ROM textures; findings in section 4).

**Not covered**

- Code still in assembly (3 functions) and the hand-written assembly segments.
- General aliasing, NULL dereferences that cross files, and array bounds with run-time indices beyond what the tools
  reported and the triage read.
- The analyzer still stops on `asset_dma_manifest.c` and `world_devastator.c` (section 7).
- The host run cannot see reads of unset memory (MemorySanitizer has no 32-bit runtime), threads or timing, and did
  not fuzz the JFIF decoder or the manifest parser.
- The owner's emulator run (2026-12-06, ran without problems) was a smoke test, not a check of these items.

**To rerun** (in WSL; outputs go to `~/rs64_audit/`, never the repo):

```
python3 tools/audit/audit.py all                    # warnings, analyzer, GCC -Wmaybe-uninitialized, declarations
python3 tools/audit/audit.py decls --markdown docs/code_audit/declaration_mismatches.md
python3 tools/audit/check_drafts.py                 # every NON_MATCHING draft compiles; its score is still right
bash tools/audit/host/run_host_sanitizers.sh        # see tools/audit/host/README.md
```

**Standing gate after each wave:** `python3 tools/audit/audit.py warnings <touched files>` and `python3
tools/audit/audit.py decls --touching <touched files> --fail-on-high`; reject new high-class mismatches before
committing.

## 11. Matching tricks (phase 4 inventory)

Every construct in `src/` that exists only to steer the compiler was listed (486 rows in 8 categories; the list with
line numbers from before the cleanup is [`phase4/tricks_inventory.md`](phase4/tricks_inventory.md)) and given a
verdict: approved by the owner, legitimate C, justified (kept with a comment saying why) or replace. Five workers then
went through the 71 `replace` rows, one set of files each (report [`phase4/trick_fixes.md`](phase4/trick_fixes.md) and the "Phase 4
trick cleanup" sections of the per-file reports).

**Removed** (each file still `OBJECT MATCH`; ROM hash unchanged):

- All 26 `__asm__("symbol")` alias declarations: `voice_pool.c` 8, `display_list_builder.c` 7, `musyx_synth.c` 7,
  `npc_cues_emitters.c` 2, `speech_playback.c` 1, `debris_npcs.c` 1. They became one declaration per object (a struct
  over the real layout, the real base symbol of a struct array, a struct view cast at the use, or a `static inline`
  around the late read).
- Every `__asm__` block that defined a named symbol or constant: 12 floats and strings became literals in the
  functions that use them, the `.set dataBlockHeaderSize` became an absolute symbol in `provisional.ld`, and the
  padding blocks in `grid_cell_cache.c`, `font_and_player_anim.c` and `craft_npc_spawning.c` became `const` arrays.
- The deep `do {} while (0)` nests in `musyx_synth.c` (6 and 4 deep) and `world_devastator.c`; the volatile
  matching devices in `craft_npc_spawning.c`, `display_list_builder.c`, `musyx_synth.c`, `npc_at_st.c`,
  `player_craft_physics.c` and `streamed_voices_3d_audio.c`; the meaningless `(s32)p > 0` tests (now `p != NULL`,
  same code); the "Permuter magic" barriers in `player_craft_physics.c`, `font_and_player_anim.c` and
  `npc_actor_helpers.c`; the local named `permuter`.

**Kept, accepted by the owner 2026-12-06 with `TODO(revisit)`** (each marked `// TODO(revisit)` above its
`// Matching trick, no legitimate form found yet:` comment, which says what was tried).
A second investigation on 2026-12-06 (one agent per trick, permuter included; the "Trick investigation, 2026-12-06"
sections of the per-file reports) removed three of the five and confirmed why the other two are needed:

| Where | Trick | Score without it | Why it stays |
|---|---|---|---|
| `rebuildMeshInstanceNodesInline`, `src/main/mesh_objects.c` | four `do {} while (0)` nests, 10 levels, used as loop weights | 23 (setMesh/addNpc/selectMesh), registers only | global-alloc ranks pseudos by weighted refs / live length; `count` needs about 21 weighted refs to take `v1` first, and plain code gives it 7. The permuter's best (140 from 170) only added fake uses of `count`. |
| `submitSceneNodeRender`, `src/main/display_list_builder.c` | an empty `do {} while (0);` | 2 | gcc 2.7.2 sched gives the 256.0f constant priority 1, so it always fills the reload's latency slot; only a note or label between the two changes that. The permuter's only score-0 candidate was the trick. |

**Added 2026-12-07, accepted by the owner with `TODO(revisit)`:** `macHandleActive`, `src/main/musyx_synth.c`. The
local `word` is a one-member union (`MacroWord`) and the switch's default case ends with `word = (MacroWord){ 0 };`.
gcc 2.7.2 expands that to a lone `(clobber (reg))`: no code, but jump2 does not cross-jump the other cases into the
default block past it, and it counts as a second set of `word` for sched1. Score without it: 58. The constructor is
a GNU extension (section 7).

**Added 2026-12-12, accepted by the owner with `TODO(revisit)`:** `destroyCutsceneEntryEmitter`,
`src/cinematic_overlay/cutscene_player.c`. Three tricks, all needed: (1) the `0xFFFF` constant is held in a
one-member union `none` that is assigned a constructor twice at the end (two code-free clobbers: the constant is no
longer a set-once `REG_EQUIV` register and has six refs, so it outranks the slot id; score 7 without); (2) the
entries pointer is read into `base` and tested in an always-false `if (base == NULL) emitter = 0;`, which makes it a
multi-block pseudo that local-alloc cannot tie to the address temporary (score 2 without); (3) `u32 i = entry;`
puts the index's zero-extension before the pointer load (score 2 without).

**Removed by the 2026-12-06 investigation:**

- `sndFXPedal`, `sndFXReverb` (`musyx_synth.c`): the always-true `if (array)` with
  duplicated arms. The value now goes through the MusyX 14-bit controller setter (`value << 7`, then `>> 7` /
  `& 0x7F`); its invariants, hoisted first, lower loop.c's move threshold so the loop-test `-1` stays in the loop.
- `stopAllRumbleEffects` (`controller_si_polling.c`): the `STOP_RUMBLE_MOTOR` do/while macro. The common
  `unk6A = 0` store is written once after the if/else, so cse does not share the address across the arms.
- `createEmblemShadowSprites` (`menu_screens.c`): the unset variable (U8, above).

**Justified** (kept with a comment): 227 rows, mostly single `do {} while (0)` scheduling barriers (re-tested where
listed in the fix reports), `volatile` on data really shared with an interrupt handler or another thread (the six
scheduler fields, `dmaSlotMutex`, the voice slot table, `synthIdleWaitActive`), and rodata padding: 15 files still end
in an unnamed `__asm__(".section .rodata\n.word ...")` block, the form the worker brief prescribes for garbage words
after the last literal (they define no symbol; a `const u32` array, as in `grid_cell_cache.c`, is the C alternative
where the words must not move). The
`void *volatile` at `D_main_bss_8013AF14` in `musyx_synth.c` (score 7 without it; no writer found) and the remaining
identical-arms branches are marked `TODO(revisit)`.
