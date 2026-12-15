# Thor port: boot fixes

What the native build needed, beyond milestone 1's patches, to boot headless from the user's ROM through the main
loop, the first 32 frames and the save-data load (milestone 2a). Every game-code fix is a patch in `port/patches/`;
`src/` and `include/` are unchanged. Line numbers are in `src/` as of this milestone.

The 8 MiB RDRAM arena sits at the fixed address `0x10000000` (`port/src/rdram.c`), so RDRAM addresses fit in 31 bits
and survive the game's `s32`/`u32` storage unchanged. Everything else in the low 4 GiB is reserved with no access, so a
pointer to a global, a `malloc` block or a stack that is cut to 32 bits faults at once. Most fixes below are such
pointers.

## Game code (patches)

| File | Line | What | Why |
|---|---|---|---|
| `src/main/boot_threads.c` | 69-110 | `partitionFramebufferMemory` and its callers keep addresses in `intptr_t`; RAM top is the arena end (or arena base + 4 MiB on the 4 MiB path); `mainBssEnd` returns the arena base | the N64 heap and framebuffers start after the game's bss in RDRAM; natively they live in the arena |
| `src/main/boot_threads.c` | 294, 329 | `initVideoBootWrapper` and `advanceVideoFrame` take `&gVideoBufferAddresses[0]` and `[6]` as `uintptr_t` | those two are addresses of game globals, cut to 32 bits by the `(s32)` casts |
| `include/main/display_list_builder.h`, `src/main/display_list_builder.c` | 93-94; 4116, 4145 | the same two parameters are `uintptr_t` in the prototypes and definitions | as above |
| `src/main/display_list_builder.c` | 3996-3997 | `initRenderSubsystem` reads the two matrix-buffer addresses as 32-bit words | `gVideoBufferAddresses` holds 32-bit arena addresses, read through a `Gfx **` |
| `src/main/main_heap.c` | throughout | pointer arithmetic through `(uintptr_t)` instead of `(u32)` | `(u32)` cuts a pointer before it is added to |
| `src/main/service_workers.c` | 26-60 | message and worker sizes use `sizeof`; the stack top and message buffer are computed in `uintptr_t` | the original sizes assume 4-byte pointers |
| `src/main/asset_dma_manifest.c` | 160-240 | swap the data block headers, block header and manifest entries to host order after DMA; read the headers from cart addresses `0xB0144340`/`0xB0144380` directly | the ROM is big-endian; the placeholders for the two linker symbols are not ROM addresses |
| `include/main/asset_dma_manifest.h` | 70 | `AssetRequest.loadState` is `uintptr_t[11]` | `struct asset_load` overlays it with pointers, which overran the `u32` area |
| `src/main/asset_dma_manifest.c` | 314, 730-744 | `asset_req.handle` is `intptr_t`; `svc_reply` and `svc_request` follow the native `ServiceMessage` layout | both view a `ServiceMessage` at its 32-bit offsets |
| `src/main/display_list_builder.c` | 1046 | `OS_CLOCK_RATE_LO` is the low word of `osClockRate` as a value | it read word 1 of the `u64`, the low word only on a big-endian host; natively it divided by 0 |
| `src/main/asset_dma_manifest.c` | 397 | `odd` is bit 0 of `req->size` | it read byte `0xB`, the low byte of `size` only on the N64 layout |
| `src/main/asset_dma_manifest.c` | 626 | the heap test reads byte 2 of `memoryConfig.dlPoolSize` as a value | it read byte `0x31` of `game_config`, which moves when pointers are 8 bytes and the host is little-endian |
| `src/main/game_settings_save.c` | 394 | the mono flag is bit 7 of `unlockAndSettingsFlags[1]` | it read byte `0x13`, that word's low byte only on a big-endian host |
| `src/main/display_list_builder.c` | 3720-3723 | the projection depth scale and offset decode elements 10 and 14 from their matrix words | `struct MtxHalves` reads them as big-endian half-words |
| `src/main/boot_threads.c` | 322 | `applyVideoConfig` rebuilds the main heap from the arena base | it started the heap at a global plus the low 32 bits of a placeholder's address |
| `src/main/scene_bss_clear.c` | 24 | `addOverlayGapToHeap` sets no gap heap | the gap between the overlay region and the heap exists only in the N64 memory map; the placeholders gave a host-address difference as its size |
| `src/main/overlay_loading.c` | 87 | `loadOverlay` skips `processOverlayDmaStruct` | overlay code and data are linked into the executable and their bss starts zeroed |
| `src/main/main_game_loop.c`, `src/main/game_settings_save.c` | 75; 116, 127 | `rs64_milestone("main_loop")`, `("first_frame")`, `("save_loaded")` | boot progress for `--exit-at` and the `boot_headless` test |
| `src/main/musyx_synth.c` | `SynthVoice`, `UnkChannelVoice`, `UnkSynthVoice`, `SdirTabRef` | the voice-id list pointer, macro step pointer, trap pointers and sample header pointer are 32-bit; the voice-id list is in the low block (2b Task 7) | the voice views of the 0x17C-byte pool and the 12-byte sample directory entries moved with 8-byte pointers; the first real synth frame crashed in `macHandleActive` |
| `src/main/musyx_synth.c` | `mcmdAddKey`, `mcmdStartSample` | the note for the pitch maths is `(u8)curNote` (2b Task 7) | they read byte 1 of the `u16`, the low byte only on a big-endian host; notes were 0 and 1 |
| `src/main/musyx_synth.c` | `sndIsIdle` | calls `osYieldThread` while a voice is active (2b Task 7) | the game busy-waits on it; natively the retrace thread that ends the voices never ran |

### Milestone 2c: to the legal screen

| File | Line | What | Why |
|---|---|---|---|
| `src/menu_overlay/menu_init_and_unlocks.c` | 144 | `menuOverlayInit` adds the mode table address as `uintptr_t` | `(u32)modeTable` cut a global's address to 32 bits |
| `src/main/boot_threads.c` | 310 | `applyVideoConfig`'s framebuffer branch also rebuilds the main heap from the arena base | it started the heap at a global plus the N64 bss size |
| `src/menu_overlay/format_text_elements.c` | 377 | `allocBlankTextureContext` names its texture in a writable array | it wrote a letter into the string literal `"P____"`, which is read-only natively |
| `src/main/display_list_builder.c` | 3476 | `SubtitleNode`'s second word is pointer-sized | it views a `ui_element`, whose second field is a pointer |
| `src/menu_overlay/menu_screens.c` | 164 | `MenuCameraSetup`'s `scene`, `lights`, `late` and `early` are `intptr_t`, and the 14 stores into them cast to `intptr_t` | they held pointers in `s32` fields, which `setupCameraMatrices` reads as pointers |
| `src/main/asset_subchunk_loading.c` | 46, 120, 211 | the three full-header image loaders rebuild the file with `rs64_image_file_replace` / `rs64_image_single_replace` and drop their offset adding | the files are big-endian, and their `texture_entry` holds 32-bit offsets where the native struct holds 8-byte pointers |
| `src/main/debug_text.c`, `src/main/font_and_player_anim.c`, `src/menu_overlay/format_text_elements.c` | 159, 168; 411; 291 | partial-header images are swapped in place with `rs64_image_fix_partial`; the debug font reads its flags as the high byte of `flags_type` | the 12-byte header is big-endian; its byte view of `flags_type` is the other byte on a little-endian host |
| `include/main/asset_dma_manifest.h` | 41 | `ServiceMessage.flagtype.as_struct` puts `type` before `flag` | the asset worker reads the request type from the second byte of the flag word, which is the other byte on a little-endian host; every read and close request fell through to the open branch and no asset data arrived |
| `src/main/save_eeprom_pak.c` | 374 | `initSaveData` swaps the save description record after copying it | the record is big-endian data from the blob |
| `src/main/text_files.c` | 41, 48, 63 | `loadTxtFile` swaps the header, the string offset table and the voice offset table after reading them | text files are big-endian |
| `src/main/mesh_objects.c` | 170-190 | `load_hmt_and_hob` rebuilds the HMT with `rs64_hmt_load` and drops its offset adding | the HMT is big-endian, and its texture section and `texture_entry` hold 32-bit file offsets where the native structs hold pointers |
| `include/hob.h` | 26, 67, 91, 100, 108 | `meshdef1.sourceMesh`, `meshdef1_prelude.meshdef1_offsets_mostly`, `object_entry.offs.hdr.namedEntryTables` and `header_end_offset` are `uintptr_t`; `face.material.as_pair` puts `unk0A` first | they hold pointers once loaded; the game writes the material as `index << 16` and reads it through the halfword view, which is the other half on a little-endian host |
| `src/main/mesh_objects.c` | 205-260, 1076-1150 | `load_hmt_and_hob` rebuilds the HOB with `rs64_hob_load`; `meshdef1_offset_convert` and `meshdef0_offset_convert` keep only the flags, the material remap and the node matrices | the HOB is big-endian and every link in it is a 32-bit file offset |
| `src/main/mesh_objects.c` | 421, 521-543 | instance sizes and the mesh offset inside an instance come from `sizeof` / `offsetof` | the code used the N64 sizes `0x4C`, `0x5C` and `0x58` |
| `src/menu_overlay/menu_screens.c` | 2078 | `drawTitleTrademarks` calls `rs64_milestone("title_screen")` the first time it draws the title | boot progress for `--exit-at` |

## Port code

| File | What | Why |
|---|---|---|
| `port/src/rdram.c` | the arena at `0x10000000`, the low-memory guard (it warns about any mapping that, cut to 32 bits, lands in the arena), a crash handler on its own signal stack (signal, address, pc, backtrace) | see above; WSL has no debugger |
| `port/src/byteswap.c` | `rs64_swap32`, `rs64_swap16`, `rs64_swap_manifest_entries` | byte order of ROM data after DMA |
| `port/src/hand_asm.c` | `swizzleTextureRowsToTmem` in C | hand-written assembly; the debug font textures need it |
| `build/native/port_include/PR/gbi.h` | generated from ultralib's with `Mtx_t` as `int[4][4]` | a native `Mtx` must be 64 bytes, the 16 words the game steps through its matrix pool by |
| `port/src/os/gu.c` | `guPerspective`, `guScale`, `guMtxCatL` | the boot frames set up a camera; the plan had them in milestone 2c |
| `port/src/audio/musyx_hw.c`, `musyx_voice.c` | the MusyX setup, audio thread, lock and voice functions in C (2b Task 6); `audio_stub.c` is gone; the shutdown waits yield, since native threads switch only at OS calls | — |
| `port/src/audio/musyx_frame.c`, `musyx_cpu_mix.c`, `capture.c` | the per-frame synth (voice render, key-on records, stream and decode caches), the unused CPU mixer, and the audio task capture (2b Task 7) | the synth frame builds and submits real audio tasks; nothing runs them until Task 8 |
| `port/src/hand_asm.c` | `zmemcpy` in C | hand-written assembly; zlib and the menu use it |
| `port/src/assets/convert.c`, `port/src/assets/images.c`, `port/src/assets/hmt.c`, `port/src/assets/hob.c` | the field-table converter, and the image, HMT and HOB converters | asset files are big-endian with 32-bit offsets |
| `port/src/data_templates.c` | the four glyph material and texture templates as real structs | `INCLUDE_RODATA` data with pointers cannot be copied from the ROM; their name pointer was null |
| `port/src/os/pi.c` | prints a backtrace before aborting on a DMA past the ROM end | find the caller |
| `port/src/os/thread.c` | `RS64_OS_TRACE=1` prints every thread switch; `--timeout` dumps the threads from the watchdog thread; the watchdog also stops a thread that runs 10 s without an OS call, and sends `SIGABRT` to the stuck thread so the crash handler prints its stack; destroyed and finished threads free their slots and host threads | diagnose hangs; the save service destroys and recreates its worker |

## Known gaps

- On the N64, switching back to an overlay reloads its data and clears its bss. Natively an overlay keeps the state
  it had when the game last left it. The boot loads only the menu overlay, so nothing depends on this yet.
- With no overlay gap heap, allocations the menu and cinematic code would place in the gap come from wherever
  `rs_malloc` falls back to.
- If a mapping's addresses, cut to 32 bits, fall in the arena, `rs64` warns at start: a truncated pointer there writes
  game memory instead of faulting. Odd arena corruption on a run that printed the warning may be such a pointer;
  a rerun gets a new address layout.
- Six image readers outside the title path (`animation_phase_pools.c`, `craft_npc_spawning.c`, `explosion_effects.c`,
  `resource_tracking.c`, `bridge_level_select.c`, `hangar_scene.c`) still relocate full-header images in place with
  `full_header_image_offset_convert`, which is wrong natively.
- A native HOB keeps a raw copy of its file for the tables nothing converts yet (table 0, the attach points and the
  collision shapes, the last two swapped in place), so a loaded HOB takes about twice its file size.
- `copyMode` HOBs no longer share the geometry of meshes outside the exclude table with the original file: each copy
  gets its own.
- `data_symbols.tsv` still lists `D_B0144340`, `D_B0144380` and `dataBlockHeaderSize`, which no patched code uses.

## Milestone 2c: legal screen, intro cutscene and main menu

What the boot needed to get from the save-data load to `milestone: title_screen` (CTest `boot_title`). Most fixes fall
into a few kinds; the table lists them by kind, then the one-off fixes.

The arena is now 32 MiB (`0x10000000`-`0x12000000`): the intro cutscene and menu need more than 8 MiB once native
structs are larger than the N64's.

### Port code

| File | What |
|---|---|
| `port/src/rdram.c` | 32 MiB arena; `rs64_low_alloc`, a 1 MiB block at `0x0F000000` for globals whose address the game keeps in 32 bits (`gExplosionTextures`) |
| `port/src/fn_handle.c` | `rs64_fn_handle` / `rs64_fn_ptr`: function pointers kept in 32-bit template fields are stored as small handles |
| `port/src/hand_asm.c` | `vec3Cross`, `rotateVec3ByMat3x3`, `transformVec3ByMat34`, `convertMat3x4ToN64Mtx`, `mat3x4Multiply` from `asm/main/192E0.s` |
| `PR/gbi.h` copy generated by `port/CMakeLists.txt` | `Gsetcolor.color` and `TexRect` words are `unsigned int`, so `Gfx` stays 8 bytes; before this the game built 16-byte display-list commands |
| `port/src/collider.c` | `transformObjectColliderCenter`, `intersectSegmentWithObjectSphere` from `asm/main/6B8B0_hasm.s` |
| `port/src/assets/` | animation, HMP, DAT and cutscene converters; HOB fixes (facegroup material halfwords, `unk10`, file tail) |

### Game code (patches), by kind

| Kind | Files | Fix |
|---|---|---|
| Hard-coded N64 struct sizes in `rs_malloc`, `rs_memset` and copies | `debris_npcs`, `explosion_effects`, `npc_cues_emitters`, `npc_spawn_groups`, `shield_ripple_npcs`, `world_devastator`, `game_settings_save`, `font_and_player_anim`, `jfif_handling`, `menu_screens`, `bridge_level_select`, `terrain_grid_raster`, `dat_file_loading`, `cutscene_player`, `menu_init_and_unlocks`, every `player_*` craft, `cockpit_model`, `hud_and_pause_menu`, `npc_debris_field`, `npc_probe_droid`, `npc_water_craft`, `tow_cable` | `sizeof` of the real type |
| Views with N64 byte offsets into native structs | `menu_screens` (MenuModelObject, menu mesh nodes, volume slider), `terrain_grid_raster` (TerrainRenderNode), `debris_npcs`, `explosion_effects`, `hangar_scene`, `npc_spawn_groups` (emitter views), `cutscene_player` (KeywordHolder, list nodes), `display_list_builder` (face and sort views), `format_text_elements` (backdrop, drop-shadow and JPEG size views), `jfif_handling` (MCU block owner), `mesh_objects` (node lookup by name) | offsets from `offsetof` on the native types, with `_Static_assert`s |
| Service-message headers | `grid_cell_cache`, `format_text_elements`, `menu_screens` | header padding is `offsetof(struct ServiceMessage, senderId)` |
| Pointers kept in `s32` | `menu_screens` and `cutscene_player` render lists, `terrain_grid_raster` near-face list, `grid_cell_mesh` light frames, `debris_npcs`/`guided_effect_npcs` trail arguments, `format_text_elements` tile entry | widened to `intptr_t` or pointers; arena-only addresses stay 32 bits and are widened on read |
| Emitter templates | `npc_spawn_groups`, `world_devastator`, `debris_npcs`, `explosion_effects`, `npc_at_at`, `cutscene_player` | sprite and palette fields are `u32` arena addresses; the child handler is a function handle |
| Particle records | `npc_spawn_groups` | native record is 0x78 bytes; `PO()` maps N64 field offsets |
| NPC data block | `npc_slots` | native header size, entries 0x100/0x200 |
| Byte order | `display_list_builder` (face halfwords), `include/hob.h` (material pair), `cutscene_player` (cuts flags read as `u8`) | read the field, not the N64 byte |
| N64 address tests | `texture_loader` | TLUT slot test is `< 0x10000`, not `0x80000000` |
| Mesh lists | `mesh_objects` | per-node mesh lists hold `uintptr_t` entries; the two walkers read them as `uintptr_t` |
| String literals the game writes to | `cutscene_player` (`createSolidBackdrop`) | a local `char[]` copy of the texture name |
| `TextureContext` | `include/textures.h` | the padding that holds a drop shadow is sized for the native shadow (3 pointers and a float) |
| Display-list chunk header | `include/main/video_types.h` | `DisplayListBuffer` is `prev, next, displayList`, so `next` is the slot just before the commands, as the microcode expects (see `f5_microcode.md`) |
| Triangle inline words | `display_list_builder` (`emitTexturedFaceDl`) | the colour-offset word and the s/t words are built with shifts, not as bytes and halfwords |
| Face-reference blocks | `display_list_builder` (`recordDeferredDrawRefA`-`D` and the two readers in the cached-mesh paths) | a chunk holds `FACE_REFS_PER_CHUNK` pointers (32 natively, 64 on the N64); 64 native pointers overran the next chunk's header and commands |

### Known gaps found on the way

- `bufferArbiterAllocSlot` (mode 2) can return with `gRetraceWaitActive` set; with audio tasks slower than a frame this deadlocks the boot in `waitForMusyXAudioTaskDone` (2b Task 7; see `decisions.md`).
- `display_list_builder.c` builds `(w & 0xFFFFFF) | 0x80000000` segment addresses in one display-list fixup.
- `voice_pool.c` tests `0x80000000` on the speech RAM path.
- `mesh_objects.c` `UnkHmtOwnerInner` still has N64 offsets for `meshdef0Prelude` (only `findMeshInstanceNodeByName`
  was fixed).
- Not yet checked: `GridMesh.pad00[0x14]`, the `pad4[0x14]` message structs (`DebrisSetMsg`, `WdTurretDeathMsg`,
  `LblCell`), `animation_phase_pools` header, `SndEmitter`/`SndListener` buffers, the `MenuSaveSlot` stride,
  `allocScreenWipeMesh`'s raw blob, mission NPC raw offsets, mission DAT views, AT-AT/AT-ST animation views, the
  flat-mesh `UnlitMat`, and `grid_cell_mesh.c` reading light colours as bytes of a 32-bit word.
- Still unimplemented hand assembly: `quaternionToMat3x4`, `normalizeVec3InPlace`, `projectPointToScreen`.
- `applyMeshDLPatches` rebuilds command addresses as `(w & 0xFFFFFF) | 0x80000000` (the fixup above). It has not run on
  the way to the title; it will crash when a mesh with changing vertices or colours is drawn.
- `texture_loader.c` `findOrCreateMaterial` calls `(Gfx *)mat->dl - 1`, the slot before the chunk, not its header.
  The same on the N64; harmless while material lists fit one chunk.

## Thor (Task 16)

- `rs64` crashed in the Adreno driver while linking the first textured shader ("INTERNAL ERROR: no main() function!", then a jump to address 0). `rs64` exported every symbol, including game functions named like C library functions. With `port/rs64.map` making every symbol local, the boot runs to the title and writes the screenshot.

## Milestone 3a: input and menus

### The title's frame rate (Task 1)

Once the title was up the game sent one graphics task about every 2.7 s (160 retraces), headless too. The main loop
sat in `waitForPostSwapAck`, waking on every retrace: the retrace thread's `postSwapRdpReset` found no free
framebuffer slot, because the frame on screen had to stay up for `gFbArbiter.minRetraces` = 160 retraces.
`menuOverlayInit` set the menu's video mode through two views with N64 offsets into `gBootConfig`
(`BootConfigView.u18` at 0x18, `.mixerParam` at 0x24, `BootConfigBytes.maxSfxVoices` at 0x22). On the N64
`videoMode` starts at 0x10, so those are `videoMode.minRetraces`, `soundConfig.mixerParam` and
`soundConfig.maxSfxVoices`. Natively the two function pointers at 0x04 and 0x08 are 8 bytes, so `videoMode` starts at
0x1C: the title's `mixerParam` 0xA0 landed in `videoMode.minRetraces`, `maxSfxVoices` in the high byte of
`videoMode.depth`, and the wanted `minRetraces` (1 on the title) in `periodicCallbackMs`. The intro was not hit
because its entries have `mixerParam` 0, so `minRetraces` was 0 there.

| File | Line | What | Why |
|---|---|---|---|
| `src/menu_overlay/menu_init_and_unlocks.c` | 52-64, 157-163 | the three stores write `gBootConfig.videoMode.minRetraces`, `soundConfig.maxSfxVoices` and `soundConfig.mixerParam`; the two views are gone | the views used N64 offsets of `struct game_config` |

CTest `title_rate` boots to the title and counts frames for 10 s with `--exit-at title_screen+10`: 3 before the fix,
301 after.

Found on the way, not fixed: `getScreenWidth` / `getScreenHeight` (`src/main/level_config.c:453-458`) read
`gBootConfig` at N64 offsets 0x12 and 0x14 (`videoMode.width` / `.height`); natively those bytes are inside
`bootWorkerEntry`. Callers: `sky.c`, `effect_objects.c`, `voice_subtitles.c`, `hud_and_pause_menu.c`,
`mission_flow.c`. `main_game_loop.c` passes `videoMode + 0x1C` and `+ 0xC` to `applyVideoConfig`, which happen to be
right natively too.
