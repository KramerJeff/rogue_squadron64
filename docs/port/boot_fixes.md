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
| `port/src/audio_stub.c` | `initAudioSubsystem` and `reapplyAudioConfig` fail, so MusyX stays inactive; the MusyX voice and IRQ helpers do nothing | no audio until milestone 4; the sound data is still big-endian, and its parsers loop on it |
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
