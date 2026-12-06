# ISSUES section 5 investigations (2026-12-06)

Six investigators settled the open "Possible" items of [`../ISSUES.md`](../ISSUES.md) section 5 against the
matching C, `build/tyler.elf` disassembly and the shipped data extracted from the ROM (cutscene, HOB and DAT files).
What they settled is now in ISSUES section 4 (original bugs) or 8 (checked, not a problem); what is still open is
in section 5. All read-only; scratch scripts and ROM-derived files are in `~/rs64_work/<investigator>/` (WSL), none
in the repository.

| Investigator | Items |
|---|---|
| [s5threads](#p2a-and-p5c-s5threads) | P2a (`teardownGridLayerWorker`, `shutdownFormatMessageWorker`), P5c (`tickSpeechSubsystem`) |
| [s5nulls](#p3b-and-p14-s5nulls) | P3b (`commitMeshDrawBatchRefs`), P14 (`spawnChildNpcWithTransform`) |
| [s5cuts](#p6b-s5cuts) | P6b (`cutsceneDispatchSlotsByFlag`) |
| [s5data](#p9-p12-p13-p15-s5data) | P9, P12, P13, P15 |
| [s5slots](#p10-stale-npc-slot-ids-with-p8-d2-3-and-p8-d2-5-s5slots) | P10, P8-D2-3, P8-D2-5 |
| [s5assets](#p11-spawn-reads-that-depend-on-asset-data-s5assets) | P11 |

## P2a and P5c (s5threads)

### P2a (first half): `teardownGridLayerWorker`, `src/main/grid_cell_cache.c`

#### Question

`teardownGridLayerWorker` frees the layer table, unregisters the HUD texture worker (`D_main_bss_80137A40`) and
then calls `teardownAssetDma`. If the worker is blocked inside `setupAssetDma` at that moment, waiting for the event
queue worker's reply, the reply is later sent to a dead id. Can level teardown run while such a request is in
flight?

#### How the pieces fit (from the C)

- **Request path.** During the render dispatch, `processGridCellByDistance` claims a free busy slot
  (`D_main_bss_80137A20[i] = 1`, at most 0x20), fills `D_main_bss_80137620[i]` and posts it to the HUD worker with
  a non-blocking `sendServiceMessage`. The HUD worker (`hudDisplayUpdateWorker`, priority 10, mailbox 0x42) takes
  one request at a time and calls `setupAssetDma(*arg0, NULL, ...)`. That call is synchronous: it posts a 0x8002
  request to the event queue worker and blocks in `recvServiceMessage` until the 0x80FF reply. The worker clears
  the busy flag only after the reply. So at most one HUD request is ever in the event queue, and at most 0x20 are
  waiting in the HUD mailbox.
- **Nothing waits on the busy flags.** The only reads of `D_main_bss_80137A20` are the free-slot search in
  `processGridCellByDistance`; `loadLevelTextureCache` resets them. No teardown code reads them.
- **Event queue worker** (`mainEventQueueWorker`, priority 0x20). It handles its ring strictly in order (the head
  `D_main_bss_80111240`), and replies with `sendServiceMessage(self, req->unk14, ...)`. That call looks the target
  up by id. For an unregistered id the lookup leaves `s0 = NULL`, and the target asm does
  `addiu a0,s0,464` / `jal osSendMesg` (0x80006FF8, `sendServiceMessage`), so `osSendMesg` gets queue address
  0x1D0. `osSendMesg` reads `validCount` and `msgCount` there. KUSEG is unmapped (only `osMapTLBRdb`'s 0xC0000000
  entry exists), so this is a TLB-miss exception in the event queue worker. The asset worker would stop, and the
  main thread would then hang in the `teardownAssetDma` that follows. A real crash, not a harmless write.
- **The event worker blocks during a transfer.** `pollDmaSlotStep` waits with `osRecvMesg(..., OS_MESG_BLOCK)` for
  each PI transfer. That is the only time a priority-10 thread can run while a request is in the queue.
- `level/tex` (segment 0) is stored **uncompressed** (manifest compressed size 0xFFFFFFFF, flags 0; read from
  `~/rs64_work/s5cuts/rom/lookup_index.tsv`, made by `tools/audit/host/extract_rom_inputs.py`). So every HUD request
  is one 0x820-byte PI read, with no inflate.

#### Callers of the teardown and what runs before it

`teardownGridLayerWorker` has one caller, `teardownAnimatedMapGridLayer` (`terrain_grid_raster.c`, under
`gCurrentLevel != 10`). That function has two callers:

1. `endMissionCleanup` (`mission_flow.c:823`). It runs after `func_mission_overlay_800FA6A4` (the mission loop)
   returns. The loop's last frame sends HUD requests during its render dispatch, then calls `submitGfxFrame`. The
   loop then exits and calls `bufferArbiterProducerScanWait()` (`mission_flow.c:477`). In `endMissionCleanup`,
   `freeTxtFile` makes one synchronous `teardownAssetDma` before the teardown; `waitForAnyAudioSlot` is a spin and
   does not block.
2. `cinematicShutdownAudioAndAssets` (`cutscene_player.c:3640`). The cutscene loop also loads grid cells and
   renders each frame, then calls `bufferArbiterProducerScanWait()` (`:353`), `cinematicDeactivator`,
   `waitForAnyAudioSlot` (spin), and then the teardown.

#### Why it is not reached

- The main thread and the HUD worker are both priority 10 (`mainBootstrapWorker` is registered with 0xA,
  `boot_threads.c:304`). libultra does not time-slice, so the HUD worker runs only while the main thread is
  blocked. A spin such as `waitForAnyAudioSlot` gives it no time.
- `bufferArbiterProducerScanWait` blocks the main thread on the RDP-done message for the frame just submitted,
  then loops on `awaitFrameSyncMesgBlock` until no framebuffer is in state 3 or 4. A buffer goes from 3 to 4 at one
  retrace (`viRetraceHandlerThread` swaps it) and from 4 to 5 at the next. So the main thread is blocked for the
  rest of the last frame's RDP work plus at least one full retrace interval (16.7 ms NTSC).
- The HUD worker's backlog at that point is at most 0x20 requests: 0x20 x 0x820 = 66,560 bytes of uncompressed PI
  reads. With this ROM's domain-1 timing (header word 0x80371240: LAT 0x40, PWD 0x12, PGS 7, RLS 3), that is about
  5 MB/s, so 13-15 ms in all, or roughly 0.4-0.5 ms per request including the thread switches. The backlog is
  normally far smaller, because the same drain runs every frame in `waitForPrevFrameDone`.
- With the mailbox empty, the HUD worker sits in `recvServiceMessage` on its own queue. `osDestroyThread` and
  `rs_free` are then harmless. The only request the main thread could still meet in flight is one the worker
  starts after the main thread's own synchronous `freeTxtFile` request, and the worker only starts one if its
  mailbox is not empty.
- A worker that has had its reply but not yet run, or that has unprocessed mail, is also harmless. It cannot run
  between `rs_free(D_main_bss_80137614)` and `unregisterServiceWorker`, because the main thread does not block
  there, and the mail is dropped with the thread. `loadLevelTextureCache` clears the busy flags on the next load.

#### Verdict: **Original game bug, not reached**

The code has no drain: nothing waits on `D_main_bss_80137A20` or on the worker. A HUD request still in flight at
unregister would kill the event queue worker (TLB miss at queue address 0x1D0, `sendServiceMessage` 0x80006FF8)
and hang the game. In the shipped game the backlog is bounded: at most 32 uncompressed reads of 0x820 bytes, about
13-15 ms. That is shorter than the time the main thread is always blocked in `bufferArbiterProducerScanWait`
before either teardown path. This is a timing margin, not a proof. It assumes that no other long request (for
example a large compressed asset load from another thread) is at the head of the event queue during the last
frame. Static reading cannot rule that out, and the host harness cannot model it (`host_sanitizers.md`: threads
are single-threaded shims). An emulator trace of the last mission frame would settle it.

Suggested comment for `teardownGridLayerWorker`:
`// original game bug, kept to match: unregisters the HUD texture worker without waiting for an in-flight setupAssetDma reply (safe only because the mailbox drains during the last frame's wait)`

### P2a (second half): `shutdownFormatMessageWorker`, `src/menu_overlay/format_text_elements.c`

#### Question

`shutdownFormatMessageWorker` unregisters `D_menu_overlay_800CC858` with no `-1` guard. Does every shutdown follow
its own init?

#### Evidence

Every reference is in C. `asm/` has no call to either function, and every `INCLUDE_ASM` left in
`src/menu_overlay/` is a `fake_func_*` padding block. There are 4 calls to `initFormatMessageWorker(5)` and 5 to
`shutdownFormatMessageWorker`. They form 5 pairs: two pairs share `initVwingHudAndSlotState`, and one shutdown goes
through `shutdownMenuMessagingAndSpeech`.

| Screen (called from the `menuOverlayInit` switch, `menu_init_and_unlocks.c`) | init | shutdown |
|---|---|---|
| case 1: `drawRadarIcon` (`:270-274`) | `initCraftSelectScreen` (`craft_select_menus.c:368`) | `drainAudioAndFinalizeSpeechBuffer` (`:1273`) |
| case 2: `menuControllerInput` (`menu_screens.c:618`) | `initVwingHudAndSlotState` (`:703` -> `:2373`) | `shutdownMenuMessagingAndSpeech(1)` (`:1824` -> `:6649`) |
| case 3: `runMenuRandomBackdropScreen` | `initVwingHudAndSlotState` (`:4744`) | `:4890` |
| case 8: `runMenuShipSelectScreen` | `initMenuScreenRenderContext` (`:5306` -> `:5418`) | `:5391` |
| case 10: `menuSubtype02Handler` | `initInteractiveSceneContext` (`:6140` -> `:6483`) | `:6446` |

- Each screen calls its init before its frame loop and its shutdown after it, in straight-line code. None of the
  five screen functions, nor the four init helpers before their `initFormatMessageWorker` call, has a `return`
  (checked by scanning each body; the gotos in `menuControllerInput` all stay inside its frame loop).
- Each init helper has exactly the callers listed. No screen calls another paired screen, so the inits never nest.
  Each switch iteration runs one screen.
- `enqueueFormatMessage` (the only sender) is used only by menu screens while their worker is registered.

#### Verdict: **Not a problem**

All 5 shutdowns follow their own init on every path, so the `-1` (the `.data` initial value of
`D_menu_overlay_800CC858`) never reaches `unregisterServiceWorker`.

### P5c: `tickSpeechSubsystem`, `src/main/speech_playback.c`

#### Question

When `enqueueSpeechClip` returns 0, `D_main_80139C73` becomes 0 and `setActiveVoiceLine(...,
D_main_80139B80[D_main_80139C73 - 1])` reads index -1 (0x80139B7C). When can the enqueue fail in the shipped
game?

#### When `enqueueSpeechClip` fails

It returns 0 if `clip >= 0x2F4` (excluded, section 8) or if `allocAndConfigureNewVoice` returns -1. In a mission
that means the **single** stream slot `D_main_bss_80154620[0].unk0` is not 0: state 1 (starting), 2 (playing) or 3
(stopping).

- **The menu voice-line scenario in ISSUES.md is not possible.** `tickSpeechSubsystem` is called only from the
  mission loop (`mission_flow.c:377`) and the cutscene loop (`cutscene_player.c:345`). `menu_voice_lines.c` is in
  the menu overlay, which shares vram with both. Each mode also calls `initSpeechSubsystem` ->
  `initMusyXVoiceTable`, which zeroes the slot state and the handle counter.
- **The real cause is a stop that drops the handle while the slot is still stopping.** `stopSpeechSlotInline`
  calls `stopVoiceByHandle` -> `stopVoiceSlotSynced`, which moves a playing voice to state 3 with a countdown of 4
  (`unk1218`), and then sets `D_main_80139B80[C73-1] = -1`. `serviceVoicePoolFrame` frees the slot only on its
  5th call after that, and it is a retrace callback: it is in the `siCallbacks` table run by
  `viRetraceHandlerThread` (`video_scheduler.c:128`) once per VI retrace, so that takes 5 retraces, 83 ms on NTSC.
  Meanwhile `isSpeechSlotActiveInline2(C73)` sees handle -1 and reports "inactive" at once. So if the queue head is
  due (`D_main_bss_80139C78 <= 0`), the very next game tick tries to enqueue. The next tick is 2-3 retraces later
  at 20-30 fps, and the slot is still in state 3.
- **A stop like that happens before the next clip is queued:**
  - `initSpeechPlaybackState`, reached through `setHudEnableBit4` / `setHudEnableBit8` (`objective_tracking.c:349,
    356`) and `dispatchHudEffectUpdate` (`dat_item_helpers.c:218`). It resets the queue, sets `C8C = 1` (only
    0x40-flagged clips are accepted after that) and `C7C = 1.0`. `tickSpeechSubsystem` then fades the voice over
    0.5 s and stops it at `:383`.
  - `beginSpeechTimingWindow` (pause, `mission_flow.c:539`): the same fade and stop.
  - Clips with flag 0x10 (`0x30` at `player_craft_physics.c:1044, 1678, 1727`): they stop the voice and reset the
    queue.
- **The clip queued after the stop must be due at once.** `playSpeechClip` raises a delay below 0.5 s to 0.5 s
  when `C8F == 0 && (flags & 6)`. A 0.5 s wait (about 30 retraces) lets the slot free, so no failure. `C8F` is
  already 1 while any ducking line (flags 2, 3 or `0x43`) is waiting or playing: it is set at `:362` and cleared
  only 0.25 s after the queue empties and the voice ends (`:372-377`). So the failing case is: an objective or
  ducking line is still playing 0.5 s after a level script calls `setHudEnableBit4/8` and then queues a
  `playObjectiveVoiceLine1` (`0x43`, delay 0) or a `playObjectiveVoiceLine2(..., 0.0f)` (`0x43`).

  Shipped sites with that exact pattern include:
  - `playObjectiveVoiceLine1`: `lv_4.c:73-74` (clip 0xC), `lv_6.c:11-12` (0x65), `lv_f.c:43/50/56/61` (0x250).
  - `playObjectiveVoiceLine2(..., 0.0f)`: `lv_3.c:50-51`, `lv_8.c:55, :63`, `lv_9.c:45`, `lv_a.c:142, :146`,
    `lv_c.c:31-46`, `lv_g.c:49-158`, `lv_h.c:80-81`, `lv_i.c:35`.

  `0x43 & 1` is set, so unless bit 0x10 of `D_main_bss_80130B50` (the subtitles-off bit) is set, the `-1` read is
  executed. When two clips are queued at delay 0 (for example `lv_3.c:50-51`, `lv_c.c:31-32`), the second one is
  tried on the next tick, while the slot can still be in state 3. It can fail and read -1 again.
- The other two stops do not reach the read. The 0x30 crash lines carry no subtitle bit, and while `C8C == 1` only
  0x40-flagged clips (`0x43`, delay forced to 0.5 s unless `C8F` is 1, which is the case above) can follow. The
  pause path queues only flag 0x80 (`hud_and_pause_menu.c:1106`), which has no subtitle bit. Both of those clips
  can still be dropped; see "Also found".

#### Target assembly

`tickSpeechSubsystem`: `jal enqueueSpeechClip` (0x80067424), `sb v0, D_main_80139C73` (0x80067434), then
`lbu v0, D_main_80139C73` / `addiu v0,v0,-1` / `sll v0,v0,2` / `addu v0,v0,&D_main_80139B80` / `lw a1,0(v0)` /
`jal setActiveVoiceLine` (0x80067490-0x800674A8). There is no check for 0, as in the C.

#### Effect

- 0x80139B7C is the alignment gap between `D_main_bss_80139B74` and `D_main_80139B80` (`build/tyler.elf.map`: no
  symbol at 0x80139B78-0x80139B7F). No code writes it, so it holds its zeroed-bss value 0.
- The subtitle is therefore keyed to handle 0. `initMusyXVoiceTable` resets the handle counter
  (`D_main_bss_80154648 = 0`, `voice_pool.c:424`) each time a mission or cutscene starts, so handle 0 is the first
  voice of that mission. That voice has long finished, or is the one now stopping (state 3).
  `getVoicePlaybackProgressByKey(0)` then returns 0 (handle not found, or not state 2). So
  `tickVoiceSubtitleDisplay` lays out the text but never starts its timer (`unk03` stays 0, `voice_subtitles.c:179-187`).
  The subtitle stays pending until the next `setActiveVoiceLine` or `clearActiveVoiceLine`.
- The clip itself is dropped: the queue head advances (`:350-351`), and nothing retries it.
- No crash: the read is in bounds of bss. Whether a pending subtitle is visible on screen was not checked.

#### Verdict: **Original game bug, reached**

It is reached when an objective (ducking) voice line is still playing when a level script calls
`setHudEnableBit4/8` and queues a zero-delay objective line (`lv_4.c:73-74` and the other sites above). The fade
stops the old voice with the slot left in state 3 for 5 retraces. The next tick's `enqueueSpeechClip` fails, the
new line is not played, and its subtitle is keyed to handle 0, the bss word at 0x80139B7C, so it never starts.

Suggested comment for `tickSpeechSubsystem` (`speech_playback.c:348`):
`// original game bug, kept to match: if enqueueSpeechClip failed (slot still stopping) D_main_80139C73 is 0 and this reads D_main_80139B80[-1]`

### Also found

#### AF1: dropped speech clips when the stream slot is still stopping (`tickSpeechSubsystem`)

**What happens.** The P5c mechanism also drops clips that have no subtitle bit. Each time, the queue head advances
past a failed `enqueueSpeechClip`, the clip is never played, and `D_main_80139C73` becomes 0.

**Where it happens.**
- The `0x30` crash or death line (`player_craft_physics.c:1044, 1678, 1727`), when the voice it interrupts was
  playing (state 2). The next tick is 2-3 retraces later and the slot needs 5.
- The pause-menu objective reminder (flag 0x80, `hud_and_pause_menu.c:1106`), if it is queued within 5 retraces of
  the pause fade's stop. It is queued only when `getSpeechPlaybackElapsedTime(NULL) < 0`, which becomes true as soon
  as the handle is cleared, while the slot is still stopping. `objectiveSpeechIdx` advances anyway, so that
  reminder is skipped.

**Verdict: original game bug.** The crash-line case is reached whenever that line cuts off a playing voice. The
pause case depends on `objective_highlight_countdown`, whose value at pause entry was not checked.

Suggested comment, the same site as P5c:
`// original game bug, kept to match: a clip whose enqueue fails (stream slot still stopping) is dropped, not retried`

#### AF2: `shutdownFormatMessageWorker` has the same in-flight race as P2a

**What happens.** `tickFormatMessageWorker` (priority 5, below the main thread's 10) calls
`buildFormatMessageGlyphBuffer(..., *arg0)`, which loads JFIF data with a synchronous
`setupAssetDma(dmaCtx, NULL, ...)` (`jfif_handling.c:160`). Like the HUD worker, it can be unregistered while it
waits for that reply. The consequence would be the same: a reply to a dead id, then a TLB miss at 0x1D0 in the
event queue worker.

**How close the shutdowns come to the risk.** Four of the five shutdowns come right after a
`bufferArbiterProducerScanWait`: `drainAudioAndFinalizeSpeechBuffer` and the three in `menu_screens.c` at `:4890`,
`:5391` and `:6446`. In `menuControllerInput` the order is reversed: `shutdownMenuMessagingAndSpeech(1)` (`:1824`)
comes *before* the wait (`:1825`). So that shutdown follows the last frame's `submitGfxFrame` directly. The worker
there runs only while the menu thread is blocked, and a request whose PI wait spans the moment the main thread
wakes would still be in flight when the main thread reaches `:1824`.

**Verdict: still open.** Whether a format request can be pending when the main menu exits depends on JFIF sizes
and frame timing. That needs an emulator trace, or a check of the JFIF assets the main menu formats (size and
compressed or not) against the length of the menu's last frame. The other four sites have the same margin as P2a.

## P3b and P14 (s5nulls)

Read-only investigation of two "Possible" items from `docs/code_audit/ISSUES.md` section 5. Scratch scripts are in
`~/rs64_work/s5nulls/` (WSL): `hobflags.py` (meshdef1 flag survey of every HOB in the ROM), `hobcount.py` (HOB
manifest coverage), `luiscan.py` (scan of the remaining `asm/nonmatchings` for high flag words stored to offset 0xC).
The HOB inputs are the decompressed streams already extracted by `tools/audit/host/extract_rom_inputs.py` to
`~/rs64_audit/host/inputs/zz/`.

### P3b: `commitMeshDrawBatchRefs` (`src/main/display_list_builder.c`)

**Question.** `renderLitMeshFaceGroup` sets `flags |= 0x10` (when `flags & 8`) but never fills `col[]` (`c[]`) or `e`
(the refs list): all its `emitAllocatedDLCommand` calls pass 0, so `recordDeferredDrawRefVariant` records nothing,
and it never calls `reserveAndEmitDLEntry`. If such a mesh reaches `commitMeshDrawBatchRefs` with `0x20` or `0x40`
also set, the tail walks (`dlB->next`, `refs->next`) dereference NULL. Can that happen?

**What reaches `commitMeshDrawBatchRefs`.** Its only caller is `submitGfxFrame`, which walks
`D_main_bss_8010E090[0 .. D_main_bss_8010DFD4)`. The only writer of that list is `processSceneNode`
(`D_main_bss_8010E090[D_main_bss_8010DFD4++] = lod;`), and only on the `node->flags & 4` path, with
`lod = node->lod` (offset 0x08).

**Which nodes have flag 4, and what their `lod` is.** Every meshdef1 with bit 2 of `unk0C` set is an instance
copy built in `src/main/mesh_objects.c`: `m[idx].unk0C = 4` / `m->unk0C = four` with `m->unk08 = *offs`
(lines 425-467), the rebuild inline (`m->unk08 = *offs`, line 749) and line 1269-1270
(`unk08 = meshdef1_prelude_offsets[0]->meshdef1_offsets_mostly[0]`, `unk0C = 4`). In every case `lod` is a
meshdef1 from a HOB file's meshdef1 prelude. Every other literal store to a meshdef1 `unk0C`/`flags` in `src/`
lacks bit 2: `0x02970008` (sky clouds), `0x09000009` (bridge lights), `0x06C6000B` / `0x06D6000B` (menu),
`0x02560000` (HUD), `0x2770000` (radar), `0x49000000` (four sprite meshes, below).

**Can a HOB meshdef1 be drawn by `renderLitMeshFaceGroup`?** That needs `lod->flags & 0x40000000` (and not bit 31).
- Shipped data: `hobflags.py` walked all 149 non-empty HOB files in the ROM (the other 22 manifest entries, the
  `level/lv_*/opkg2_HOB` and `lv_j/opkg_HOB` files, are 8-byte stubs). It found 867 meshdef1 records (through
  both the meshdef1 preludes for all four lods and the meshdef0 tree). `unk0C` is **0 in all 867**.
- Load time: `meshdef1_offset_convert` ORs in `0x100008`; `load_hmt_and_hob`'s `matFlags` is 0 or `0x10000`
  at every caller (the one data-driven caller, `cutscene_player.c:1036`, passes `(flags & 0x20) != 0) << 16`).
- Later: every `applyFlagsToMeshTreeOrList` / `applyFlagsToMeshdef1List` / `walkListAndUpdateFlagsAt0xC` set
  mask is one of `0x09010000, 0x10000, 0x20000000, 0x10000000, 0x14800000, 0x40000, 0x60000, 0x470000, 0x9070000,
  0x70000, 0x460008, 0x200000, 0x20, 0x120, 0xA0`; the other ORs are `|= 8`, `|= 0x10000`
  (`npc_cues_emitters.c:1130`), `|= 0x1000000` (`menu_screens.c:2406`), `|= 0x20` (bridge lights). None contains
  bit 30 or bit 31.
- Remaining assembly: `luiscan.py` found no `lui` with bit 14 of the immediate set (bits 30/31 of the word) followed
  by a store to offset 0xC anywhere in `asm/nonmatchings` (546 files).

So `processSceneNode`'s `lod->flags & 0x40000000` test is never true in the shipped game, and no mesh in the commit
list is ever drawn by `renderLitMeshFaceGroup`.

**The meshes `renderLitMeshFaceGroup` does draw.** There are exactly four sprite meshes with bit 30, all stored as
the literal `0x49000000` with `unk08` (the lod pointer) set to 0: `D_cinematic_overlay_800B0A50`
(`cutscene_player.c:624`), `D_menu_overlay_800CFE90` (`menu_screens.c:6565`), the per-NPC `s->mesh` of the
particle handler at `explosion_effects.c:1095-1098`, and `cam->unkE8` in `mission_flow.c:411` (`unkF4` is its
`unk0C`). The two globals are rewritten to `0x49000000` every time they are set up; nothing else writes `unk0C` of
any of the four. They reach `renderLitMeshFaceGroup` through the non-lod path of `processSceneNode` and never enter
the commit list. They also never have bit 3 (`8`), so `renderLitMeshFaceGroup` never takes its
`node->flags & 8` branch for them and never sets `0x10`; `commitMeshDrawBatchRefs` would return at its first test even
if they were listed.

**On the 0x40 bit.** No setter of bit 6 on a meshdef1 `unk0C` exists in the C or in the remaining assembly (the
`| 0x40` hits in `src/` are the u16 `unk180.flags` of the player crafts and a grid cell flag). `0x20` is set only on
HOB meshes (the `0x120`/`0xA0` toggle in `mesh_objects.c` 854-903, the bridge and logo menus) and on the bridge
light mini-meshes, none of which is drawn by `renderLitMeshFaceGroup`.

**Verdict: Not a problem.** No mesh drawn by `renderLitMeshFaceGroup` can reach `commitMeshDrawBatchRefs`: the commit
list holds only HOB meshdef1s (lod targets of flag-4 instance nodes), and no HOB meshdef1 ever carries bit 30 (all
867 shipped records have `unk0C == 0`, and no runtime OR adds it). Independently, the only four bit-30 meshes never
get bit 3, so they never get `0x10`. The missing `col[]`/`e` lists are never walked. (The `0x10` branch inside
`renderLitMeshFaceGroup` is dead in the shipped game.)

### P14: `spawnChildNpcWithTransform` (`src/main/npc_slots.c`)

**Question.** `PARENT_MTX(par, idx)` sets `par = gNpcSlotList[idx].unk00 ? ->unk08 : NULL`. Message 1 types 0 and 2,
and message 3 types 0, 1 and 2, dereference `par` without a check. Can `par` be NULL?

**Callers.** `spawnChildNpcWithTransform` is reached only through the three spawn wrappers in the same file (no
other reference in `src/`, `asm/` or the symbol files), and each wrapper has callers only in C:

| Wrapper (type) | Caller | Parent slot | Parent's `unk08` set before the spawn |
|---|---|---|---|
| `spawnInheritedNpcVariantA` (2) | `npc_at_st.c:729` | `self->unk16` | `self->unk08 = ctx` at line 713 (known safe) |
| `spawnInheritedNpcVariantB` (0) | `textured_effect_npcs.c:710` `spawnNamedTexturedEmitterNpc` | `arg0->unk38->unk198` | see below |
| `spawnInheritedNpcVariantC` (1) | `npc_at_at.c:966`, `:968` | `self->unk16` | `self->unk08 = ctx` at line 948 |
| `spawnInheritedNpcVariantC` (1) | `explosion_effects.c:2375` (`func_main_80077AF0`) | `self->unk16` | `self->unk08 = ctx` at line 2362 |

**The `textured_effect_npcs.c:710` parent.** `spawnNamedTexturedEmitterNpc` calls VariantB only when
`D_main_bss_80130B39 == 0`; the cinematic caller (`cutscene_player.c:1091`) passes `arg0 = NULL` under that flag and
never reaches it. The other caller is the World Devastator handler's message 1 (`textured_effect_npcs.c:1729`).
There `arg0` is the WD's own ctx; `ctx->obj` was created at line 1727 by `createAndInitObject(..., self, ...)`,
which stores `obj->unk198 = npc->unk16` (`object_context_pool.c:247`), so the parent slot is the World Devastator
itself. `self->unk08 = ctx` is stored at line 1715, before both calls, and `ctx` is the non-NULL `rs_malloc`
result. The wrapper and line 702 also dereference `gNpcSlotList[parent].unk00` before the spawn, so the slot is
occupied.

**Message 1** (types 0 and 2) therefore always reads a non-NULL `par` (type 1 does not read `par` in message 1).

**Message 3.** `par` is read only after `pid == buf->parentSlot`, where `pid` is the `unk16` of the NPC linked after
`buf->linkSlot` (the link entry message 1 created with `popNpcSlotFromTail(slot, parent)`, which records it in the
parent's `unk1C`). `unk08` of an NPC is cleared only by `destroyNpcSlotByIndex` (`npc_slots.c:316`; no parent
handler writes its `unk08` again: `npc_at_at.c`, `npc_at_st.c`, `explosion_effects.c` and `textured_effect_npcs.c`
store it once, in message 1). `destroyNpcSlotByIndex` either defers (`unk1A != 0`: only flag 8 is set, `unk08` and
the links stay) or clears `unk08`, sends the parent message 2 and then unlinks every slot in the parent's `unk1C`,
the child's link entry included. The parents' message 2 handlers only destroy their own children and free assets;
none sends message 3. After the unlink `linkSlot`'s `next_idx` is 0xFFFF, `pid` becomes 0xFFFF, and the child
destroys itself instead of reading `par`. So whenever the link test passes, the parent is live and its `unk08` is
the ctx it stored in message 1.

**Verdict: Not a problem.** Every parent (AT-ST, AT-AT, the `func_main_80077AF0` NPC, World Devastator) stores a
non-NULL `unk08` before it spawns a child, never clears it, and the link-chain test in message 3 fails before
`unk08` is cleared by `destroyNpcSlotByIndex`. `PARENT_MTX`'s NULL result is never produced on a path that is used.

### Also found

Nothing new. One note for readers of `PARENT_MTX`: `destroyNpcSlotByIndex` does not clear
`gNpcSlotList[npc->unk16].unk00`, so the macro's `unk00 != NULL` test does not detect a dead parent; the real
liveness check is the link chain (`pid == buf->parentSlot`). The code relies on that and is correct for every
caller above.

## P6b (s5cuts)

### P6b: `cutsceneDispatchSlotsByFlag`, `src/cinematic_overlay/cutscene_player.c`

#### Question

Each frame `cutsceneDispatchSlotsByFlag` rebuilds the cutscene scene tree. The reset loop clears the node of every
entry: for a 0x80 (hob) entry it clears `prev`/`next`/`parent` of `HOB_NODE(i)` (`unk050 + 0xC`), for any other
entry all four words of `ENTRY_NODE(i)` (`gCutsceneEntries[i].unk004..unk010`). The link loop then attaches each
entry whose parent field (`flags & 0x3F`) is not 0x3F with
`cutsceneNodeAddChild(<own node>, ENTRY_NODE(parent))`. If `parent` were a 0x80 entry, its `ENTRY_NODE` is never
cleared (the reset loop only touches `HOB_NODE` for it) and is not part of the tree, so its `child` pointer would
survive from frame to frame. Does any shipped cutscene do that?

#### What the C reads

- Per entry, the byte at `cuts_13D8_type + 0x1F` (the low byte of the big-endian `flags` word): bit 7 = hob entry
  (loaded as a model by the loader at line ~994, which is also the only place `unk050` is set), bit 6 unrelated
  here, bits 0-5 = parent index, 0x3F = root (pushed onto the list head).
- The flag byte is never written at run time: `processCutsceneActions` only edits `unk0058[]`, and the logo
  `KOELSCH` cheat and the vehicle swap (lines ~400 and ~2924) only `memcpy` new names into `unk13D8[].unk00`.
  So the shipped file bytes are exactly what the link loop sees.
- Files: `load_cutscene` loads `cuts/id%d_%s` with `intro` / `extro` / `special`.

#### What was checked

Extracted the ROM with `tools/audit/host/extract_rom_inputs.py` (into `~/rs64_work/s5cuts/rom`, outside the repo)
and parsed every cutscene file it lists: all 34 of them (`cuts/id0..id15_intro`, `cuts/id0..id15_extro`,
`cuts/id3_special`, `cuts/id19_special`; `cuts/cutsave` is 32 bytes and not a `cuts_file_constant`). Parser:
`~/rs64_work/s5cuts/parents.py`, output `~/rs64_work/s5cuts/parents.txt`. For each file it reads
`unk13D8_active_count` at 0x4A and the 0x4C-byte records at 0x13D8, and for each record with a parent checks the
parent's own bit 7.

#### Evidence

- 495 entries in 34 files: 195 hob (0x80) entries, 300 others.
- 312 entries have a parent. **None of the 312 parents is a 0x80 entry**, and no parent index is out of range
  (`>= unk13D8_active_count`).
- Hob entries are always leaves: 193 hang under a non-hob "slave"/"translate_*" node (e.g. `id0_extro`:
  `xwing2_main` (root) -> `xwing2_slave` -> `pl_crafts/xwing_2` (0x81)), and 2 are roots
  (`id19_special` entry 36 `factor` 0xBF, `id5_intro` entry 0 `atpt_imp` 0xFF).
- So `par` passed to `cutsceneNodeAddChild` is always `ENTRY_NODE` of a non-hob entry, whose four words the reset
  loop clears every frame, and which is itself in the tree (pushed or attached). The child list is rebuilt from
  empty every frame. This also confirms the section 8 row "cutsceneNodeAddChild ... (was P6)": `par` is always
  `&gCutsceneEntries[k].unk004`, and in the shipped data `k` is never a hob entry.

#### What would happen if a file did it (not reached)

Frame 1 starts from the loader's `rs_memset`, so it links correctly, but to a node outside the tree (the hob's tree
node is `HOB_NODE`, not `ENTRY_NODE`), so the child would not be drawn. On frame 2 the parent's `child` still points
at the first child, whose `next` the reset loop has just cleared: with one child, the append walks to that same
node and sets `n->next = n` (a self-loop, relinked the same way every frame, harmless since nothing walks it); with
two or more children, the first append makes that self-loop and the second spins forever in
`while (p->next != NULL)`, hanging the cutscene. No shipped cutscene has this shape.

#### Verdict

**Not a problem.** In all 34 shipped cutscene files (495 records), no entry names a 0x80 (hob) entry as its parent,
and nothing changes the flag byte at run time, so `cutsceneNodeAddChild` is only ever called with a parent node the
reset loop has cleared that frame.

## P9, P12, P13, P15 (s5data)

Data source for every check below: the ROM's level files, decompressed by
`~/rs64_work/s5assets/dump_all.py` (it reuses `tools/audit/host/extract_rom_inputs.py`'s manifest walk) into
`~/rs64_work/s5assets/files/data/`. Parsers are in `~/rs64_work/s5data/` (`dat.py` walks a DAT file's type-0 and
type-7 offset lists, `wing.py` and `modes.py` do the checks). Levels are `level/lv_0` .. `level/lv_k`, 21 files,
index = `enum Level`.

### P9: `initOrUpdatePauseScreenDim`, `src/mission_overlay/hud_and_pause_menu.c`

#### Question

The objective-speech step reads `D_mission_overlay_80109D80[idx + gCurrentLevel * 4]` (84 bytes, 21 rows of 4) with
no bound. `idx` is `objectiveSpeechIdx`, always 0-3 (set to 0, then `(idx + 1) % 4`). What values can
`gCurrentLevel` hold while this runs?

#### Writers of `gCurrentLevel`

Every reference is in C (no function in `asm/nonmatchings` names it). Two writers:

- `func_mission_overlay_800FA250` (`mission_flow.c:164`), the mission init: `gCurrentLevel = gGameSettings.currentLevel`.
  `main_game_loop.c` calls it on both paths that start a mission (the normal path and the AT-ST cheat path).
- `cinematicLoopBody` (`cutscene_player.c:191`). The cinematic overlay shares vram with the mission overlay, so this
  cannot run while the pause HUD runs, and the mission init overwrites it anyway.

So the question is the value of `gGameSettings.currentLevel` when a mission starts.

#### Writers of `gGameSettings.currentLevel` and the paths into a mission

Writers: `cinematicLoopBody` (the cutscene level: 0x13 for the logo, 3 for the ending, 0..15 in the showcase loop,
otherwise the current level), `applySaveSlotToMissionState` (`acct->unk05` from EEPROM), `resetGameSettingsAndMissionStats`
(0, also the `rs_memset`), `main_game_loop.c` (0 twice, 0x14 for the AT-ST cheat, `+1` only while `< 0x10`, so at
most 0x10), `menuOverlayInit` demo branch (`dLevelByDemoId[demoId]`) and `drawRadarIcon` (`arg0->currentLevel =`
the level-select result). Nothing copies a block over `gGameSettings` (only `rs_strcpy` of the name at +7).

A mission starts only after `menuOverlayInit(gs, 1 or 2, lvl)` at `menuLoop` returns, or on a retry (`case 2`,
`continue` of the inner loop) with the level just played. Following the menu state machine
(`D_menu_overlay_800CFF50`), the exits that lead to a mission are:

- state 1 (`drawRadarIcon`) accepted, then state 0 (hangar) / 6 (crawl) / 11. `drawRadarIcon` stores
  `tickCraftSelectScreen()`, which returns `bridgeMenuDesiredLevel` (`craft_select_menus.c:479`). That starts at a
  set bit below 19 of `1 << min(var_a2, currentLevel)` (`initCraftSelectScreen` loop `i < 19`, falling back to bit 0),
  goes down to 0 at least, and goes up only onto a bit of the mask `(1 << (var_a2 + 1)) - 1` with `var_a2 <= 0x12`.
  So 0..18.
- state 2 demo branch: `dLevelByDemoId[demoId]`, `demoId` only ever 0..5 (`cycleIdleDemoId`, `% 6`). The table at
  0x800CD404 is `00 05 07 0A 0B 11` (+ two zero pad bytes): levels 0, 5, 7, 10, 11, 17.
- state 2 AT-ST cheat (`cheatCodeFlags & 0x2000000`): the main loop sets 0x14 (20) before the mission.
- Other exits do not start a mission: state 10 with 0x400 goes to the cutscene showcase (which ends with level 0),
  state 8 (credits) goes back to state 2 when reached from the menu, and mode 3 / 8 / 9 calls are followed by a
  return to `menuLoop`.

The saved `acct->unk05` (up to 19 after Hoth) and the logo's 0x13 are therefore always replaced by one of the values
above before a mission starts.

#### Verdict

**Not a problem.** In a mission `gCurrentLevel` is 0..18 or 20, so the largest index is `20 * 4 + 3 = 83`, the last
byte of the 84-byte table (row 20 is `FF FF FF FF`, "no line").

### P12: `attached3DSoundEmitterNpcHandler` index, `src/mission_overlay/attached_sound_emitter.c`

#### Question

`npcWingmanUpdate` spawns the emitter with `kind = s0->type + 9`, which indexes the 18-entry
`D_mission_overlay_80109B00` without a bound (`0x800BF510`). Types 0..8 are in range. Which types do the levels use?

#### What was checked

`s0->type = arg2[0x8F]`, the low byte of the big-endian word at +0x8C of the DAT record. Wingmen are spawned only by
`setupNpcUpdateFunctions` `case 39` (`dat_npc_setup.c:489`), so the records are DAT type-0 items with subtype 39 (0x27,
`DAT_TYPE_0_WINGMAN_POSITION`). `wing.py` walked every type-0 item of all 21 level DATs and the three frontend DATs.

- 139 wingman records, in levels 0..18 (none in `lv_j`, `lv_k` or the frontend DATs).
- Word +0x8C: 0 (49 records), 1 (31), 2 (20), 3 (11), 4 (14), 5 (5), 7 (9). The high three bytes are always 0.
- The other spawners (`player_*.c`, `buf.args[1] = p->unk0B4`) are player craft, not this item.

#### Verdict

**Not a problem.** Type is at most 7, so `kind` is at most 16 < 18.

### P13: `func_mission_overlay_800EFDE0`, `src/mission_overlay/npc_actor_helpers.c`

#### Question

A `mode` outside 0..10 matches no `case`, leaves `ids[0]` unset and uses it as a table index (`lhu v0,24(v0)` at
0x800F0144). Where do `mode` and `alt` come from, and do the shipped values stay in 0..10?

#### Sources

`mode` and `alt` are the two arguments, or the overrides `pending.unk18` / `unk19` (object +0x12C / +0x12D) when they
are not 6. All stores to +0x12C / +0x12D in the ROM (`objdump` of `build/tyler.elf`, `sb` to offsets 300 / 301):
`createAndInitObject` (6 and 6) and `updateNpcEffectIntensity` `case 0x20` (`scripted_actor_effects.c`), which takes
them from a level DAT type-7 command (`D_main_bss_801375D8->cmds`, DAT header +0x3C) of subtype 0x20, words at +0x44
and +0x48, stored as `s8`. The two hits in `initVoiceModulatorRecords` / `tickAudioChannel` are other structs.

The arguments, per caller, are words of the NPC's own DAT record (the same record via `setupNpcUpdateFunctions` or
`spawnDatStructureNpcByType`), checked in every level DAT for the subtypes that reach that call:

| Caller | Subtypes | Record words | Values found |
|---|---|---|---|
| `npcAtAtUpdate` | 15 | +0xA8, +0xAC (the other call passes 6, 6) | 0, 2, 3, 4, 5, 8 |
| `npcAtPtUpdate` | 71 | +0xAC, +0xB0 | 0, 1, 2, 4, 6, 8 |
| `npcAtStUpdate` | 31 | +0xAC, +0xB0 | 0..6 |
| `npcGroundTransportUpdate` | 43, 45, 46 | +0xB0, +0xB4 | 1, 2, 4, 6 |
| `npcGroundTroopUpdate` | 59 only (`ctx->anim == 0`) | +0xA8, alt 6 | 0, 4, 5, 6, 7 |
| `npcProbeDriod` | 14 | +0x98, +0x9C | 0..6 |
| `npcRadarDishUpdate` | 42 | +0x9C, alt 6 | 2, 6 |
| `npcShuttleUpdate` | 36, 44, 72 (`type` 0..2) | +0xC4; +0xC8 only for 72 | 0, 1, 2, 4, 6; 0 |
| `npcTankDroidUpdate` | 37 | +0xA8, +0xAC | 0, 1, 3, 7 |
| `npcTrainCarUpdate` | 47, 48, 49, 52, 53 | +0xC8, +0xCC | 0, 1, 2, 8, 10 |
| `npcTurretUpdate` | 13, 30, 40, 65, 66 | +0x94, alt 6 | 0, 1, 2, 4, 5, 7, 9 |
| `npcWaterCraftUpdate` | 62, 64 | +0xB0, +0xB4 | 3, 4, 5 |
| `npcWingmanUpdate` | 39 | +0xB8, +0xBC | 1..6, 8, 9 |
| `npcTieVariantUpdate` | 12, 18, 19, 41, 67 | +0xBC, alt 6 | 0..7, 9 |
| `attachedAudioVisualEmitterNpcHandler` | the 5 items named at +0xE4..+0xF4 of each World Devastator (55) record (all subtype 73) | +0x7C, +0x80 | 2, 3, 10 |
| type-7 command 0x20 (43 commands) | | +0x44, +0x48 (as `s8`) | 1, 2, 3, 4, 6, 10 |

Words outside 0..10 exist only where the call is not reached: civilians and rebel pilots (subtypes 60, 61) hold name
text at +0xA8 but take `anim` 1/2, not the `anim == 0` branch; shuttles 36/44/77 hold 60.0f at +0xC8, read only by
`type == 2` (subtype 72).

#### Verdict

**Not a problem.** Every mode and alt the shipped levels pass is in 0..10 (6 being "none"), so `ids[0]` is always
set.

### P15: message-11 health reads, `getDatItemHealth` (`dat_item_helpers.c`) and `objective_tracking.c`

#### Question

Both senders query (message 11) only an NPC whose `unk10` (pooled object) is NULL, then return `query.unk4`. A turret
or wingman reply sets the type but not +4. For a turret or wingman `unk10` is NULL only if `createAndInitObject`
failed. Can that happen in the shipped game?

#### The allocator

`createAndInitObject` fails only when `allocObjectPoolNode(extra + 0x1AC)` returns NULL. The pool is not fixed: it
grows in 0x6C0-byte blocks of 4 slots from the main heap (`rs_malloc(0x6C0, 1)`) and frees a block when it empties.
Callers use `extra` 0, 0x80 or 0xE0, so an object takes `n` = 1 or 2 slots.

- The only `return NULL` is at the top (0x800EC144): the free-block list head is NULL and `rs_malloc` failed.
- The block search tries start slots `i < 4 - n` (`slt v0,t0,t1` with `t1 = 4 - n`, 0x800EC238), so slot 3 is never
  handed out by the search, and a new block's object goes in slot 0. With `n <= 2` a block never fills, so it never
  leaves the free list. Once any pooled object is alive the head is non-NULL.
- When the head is non-NULL and no block fits, the second `rs_malloc(0x6C0, 1)` (0x800EC258) is not checked:
  `sb v0,0(a1)` at 0x800EC268 writes through NULL. That is a fault, not a NULL return.

So `createAndInitObject` returns 0 only when no pooled object exists at all and the heap has no free 0x6C0-byte chunk.

#### What happens to a turret or wingman after a failure

- Turret: `setupNpcUpdateFunctions` sends message 3 right after the spawn. State 0 calls
  `func_mission_overlay_800EFDE0(ctx->obj = NULL, ...)`, whose first load is `lbu v0,33(s2)` with `s2 = obj + 0x114`
  (0x800EFE2C): a read of address 0x135. The game sets up no TLB mapping for page 0 (`osMapTLBRdb` only), so this is
  a TLB-miss exception.
- Wingman: still inside the spawn, `func_mission_overlay_800D7974` switches on the type (0..7 in every record, see
  P12) and calls `initObjectAnimSubstruct(obj = NULL, ...)`, which writes at +0x138.

Either way the NPC faults before any objective check can query it.

#### Verdict

**Not a problem.** The unset +4 cannot be read: a turret or wingman with a NULL `unk10` needs a failed pool
allocation, and that failure faults in the NPC's own spawn or first update before any health query. Whether the main
heap can run out during a level was not measured (it needs an emulator run); the analysis above does not depend on it.

### Also found

#### A1: `allocObjectPoolNode` does not check its second `rs_malloc` (`src/mission_overlay/object_context_pool.c`)

The block-growth path writes `blk->free = 4` through the result of `rs_malloc(0x6C0, 1)` with no NULL check
(`sb v0,0(a1)` at 0x800EC268, after the call at 0x800EC258). Because blocks never fill (A2), the free list is
never empty while a pool object is alive, so every new block after the first comes from this path, and a heap that
runs out during a level faults here rather than returning NULL.

**Original game bug; reach not settled.** It is reached only if the main heap has no free 0x6C0-byte chunk during a
level. Heap use per level was not measured. Suggested comment:
`// original game bug, kept to match: the result of this rs_malloc is not checked, so a full heap writes through NULL`

#### A2: `allocObjectPoolNode` never uses the last slot of a block

The search loop is `for (i = 0; i < 4 - n; i++)` (0x800EC238 `slt v0,t0,t1`, `t1 = 4 - n`), so it never tries the last
start position. With the sizes used (`n` 1 or 2) slot 3 of every block stays free for ever: each 0x6C0-byte block
holds at most 3 objects (wasting 0x1AC bytes), no block reaches `free == 0`, and the full-block list
`D_mission_overlay_8010C0D4` is never used.

**Original game bug, reached** in every level that creates pooled objects. Harmless apart from the wasted memory.
Suggested comment:
`// original game bug, kept to match: i < 4 - n skips the last start slot, so slot 3 is never used and blocks never fill`

## P10: stale NPC slot ids, with P8-D2-3 and P8-D2-5 (s5slots)

Investigator: s5slots, 2026-12-06. Read-only; evidence is the matching C, `build/tyler.elf` disassembly, and the
level DAT files from the ROM (parsed with the s5data investigator's `~/rs64_work/s5data/dat.py`).

### How slot ids are allocated and freed (`src/main/npc_slots.c`)

- **No generation counter.** A slot id is an index into the 0x800-entry `gNpcSlotList` (8 bytes per entry: `unk00`
  context pointer, `prev_idx`, `next_idx`). The free nodes form a LIFO stack threaded through `next_idx`, with
  `gNpcSlotListTail` as its top. `allocateNpcSlot` pops the top (sets `unk00 = NULL`, 0x8003E65C); every free
  (`destroyNpcSlotByIndex`, `unregisterAndFreeNpcSlot`, `destroyNpcSlotChain`) pushes the node back. **A freed id is
  handed out again by the very next allocation.**
- The context pool (`gNpcContextArrayPtrs`, 192 entries) is LIFO too. `destroyNpcSlotByIndex` frees a context's slot
  ids from `unk1C[unk1B-1]` down to `unk1C[0]`, so the primary id (`unk1C[0]`, from `allocateNpcSlot` at spawn) ends
  on top of the free stack. **The next `spawnNpcOfType` therefore gets both the same context and the same primary
  id.** A stale primary id held across a destroy and a spawn usually names the next NPC spawned, not an idle context.
- What a freed slot keeps: `unk00` (the old context pointer), and the context keeps `update_func`.
  `reinsertNpcIntoSortedFreeList` sets `unk04 = NULL` (except for `unk14 & 4` contexts, whose `unk04` is `rs_free`d but
  not cleared) and `destroyNpcSlotByIndex` sets `unk08 = NULL`.
- What a stale send does: `slotDispatcherIter` checks only `unk00 != NULL`, then walks `next_idx`. If the stale id
  is now a free node, the walk continues down the free stack and delivers the message to every old context below it
  (most of them reused by live NPCs of any type, some idle with `unk04 = NULL`), until a handler returns 0. If it is now
  a list-membership node of another NPC, the rest of that list gets the message too.
- **The game's death-safe handle.** `findFreeNpcSlotByKey(owner, target)` allocates an anchor node (`unk00 = NULL`)
  and links a membership node of the target after it. The target's death frees that membership node, which unlinks it
  from the anchor, so `getNextSlotNpcTypeId(anchor)` / `findActiveNpcInSlotChain(anchor)` return 0xFFFF afterwards.
  Users: heavy-mech sub-effects (their parent), the burst NPC's `h140`, the cutscene `unk0B8`, the guided missile's
  `targetChain`, the cue tracker's `slot`. These are safe by construction.
- **The one way a target dies without its holder's knowledge: eviction.** When the pool is empty, `spawnNpcOfType`
  (and its copies `spawnNpcWithSubtype`, `spawnNpcOfTypeInline`) walks list 0 from the low-priority end
  (`gNpcSlotList[1].prev_idx`) and destroys the first context with `unk1A == 0` (0x80040024-0x80040068). The victim
  gets message 2, but nothing tells the holders of its id. List 0 is sorted by `unk19` (priority) descending, so the
  lowest-priority context not currently in dispatch is the victim.

### P10: the holders

| Holder | Where stored | Target dies how | Holder told / guarded? | Verdict |
|---|---|---|---|---|
| `s->trail` (guided missile) | `guided_effect_npcs.c:513`, spawned in case 1 | Only by the holder (case 2 destroys it), teardown, or eviction. The trail has no lifetime: its spawn flags are 0x100, case 1 adds 3, and only flag 0x200 makes `byteAnimatedDebrisNpcHandler` destroy itself (0x8004CA2C `andi 0x200`, 0x8004CA3C) | The holder owns it; priority is holder + 10 (22 or 45) | Not a problem, except by eviction |
| `s->trail` (cue tracker) | `npc_cues_emitters.c:395` | Same; the lifetime path destroys it and sets 0xFFFF (:437-439) | Same | Not a problem, except by eviction |
| `s->owner` (cue tracker, guided missile) | `t->owner` at spawn | Its shooter can die while the bolt flies (common) | Never sent to after spawn. Later uses are comparisons only (`excl`, `== getPlayerField2(0)`, the `owner` field of a kind-5 message, `triggerObjectDestructionEffects` arg2), and no kind-5 receiver sends to the owner field (`p8_messages.md`, dispatch kind 5 table). The one send, `slotDispatcherIter(s->owner, 0xB, &q)` (:380), is in case 1, synchronous with the shooter's own call | Not a problem |
| `ctx->unkE8` (AT-AT) | `npc_at_at.c:1408`, from the speeder's sub-14 message = speeder's `p->unk0B6 = self->unk16` | The player speeder | Sent once (:1105), on the AT-AT's next tick (`unk6C = 1` forces `unk80 = 1.0`), then `unkE6 = 2`; the player cannot be destroyed in between | Not a problem |
| `st->unkF0` (speeder, the reverse direction) | `player_snow_speeder.c:458/475` | AT-AT | Used only while `unk2C && unk2D` (the wrap); re-acquired by `findNearestNpcWithinRange` every frame otherwise; the AT-AT cannot die mid-wrap | Not a problem |
| `obj->link` (WD attached emitter) | `textured_effect_npcs.c:2156` = WD's id | WD | WD case 2 destroys every tracked emitter (:1752). A killed emitter is untracked (:1975) and destroys itself within about 4 frames (count 3, timer ≤ 2/30 s) | Not a problem for tracked emitters; see Also found A4 |
| `ctx->vortex[]` (WD) | `:702` | Vortex | The vortex dies only after the WD sends it 0x10, and the WD clears `vortex[i]` at that send (:1655, :1881); WD case 2 destroys the rest (:1762). `deadVortex[]` is cleared by the vortex's 0xF/kind-2 report (:1999) or destroyed by the WD (:1933) | Not a problem, except by eviction (priority WD + 1) |
| `ctx->fx[]` (power generator, `explosion_effects.c`) | `:2616, :2623` | Heavy-mech sub-effect | The sub-effect's timer expiry sends 0xF to the parent (0x800795A8); the parent matches `fx[i]`, sets `done->slot = 0xFFFF`, so the sub-effect stays alive and inert (`unk08 = NULL`); it dies only when the parent is gone (anchor check, 0x80079548) | Not a problem, except by eviction |
| `pl->unkAC` (player AT-ST head) | `npc_at_st.c:1623` | Heavy-mech sub-effect | Spawned with `unk18 = -3.0f`, so the timer never expires (`HF(0x40) >= 0` fails); it dies only after the AT-ST does | Not a problem, except by eviction |

**Verdict for P10: Not a problem on every non-eviction path.** Each holder either owns the target (destroys it in
its own message 2 and clears the id where it can live on), clears the id at the send that makes the target die, or
uses the target only synchronously. **The eviction route is Still open:** every child above has priority parent + 1
or + 10, so it is evicted only when the 192-context pool is full *and* no lower-priority context outside dispatch
exists (bolts 12, effects and debris 15, priority-10 NPCs all go first, and the parent is evicted before its child
unless the parent is mid-dispatch). Whether the shipped game ever fills the pool was not measured. Missing: a runtime
low-water mark of `gNpcNextOpenSlot` (0x80130BC8) per level, e.g. an emulator breakpoint on the eviction call at
0x80040068 in `spawnNpcOfType` and the two inlined copies. If it never fires, P10 is closed as Not a problem.

What a stale id would do if eviction did happen: the evicting spawn takes the freed context and primary id at once,
so the stale id names that new NPC. For the guided missile the evicting spawns are its own case 1 to 3 spawns
(multi-event, cue, debris, random-scale effect) or the hit target's explosion bursts; its case 2 would then destroy
that new NPC, and its 0x1000 sends would go to it (only `byteAnimatedDebrisNpcHandler` and
`randomBurstNpcHandlerVariant` handle 0x1000; no asm-only function has the constant).

### P8-D2-3: 4-byte type query answered with 8 bytes

**Question.** Do the two 4-byte message-11 senders reach `updateDestructionDebrisNpc` (dat type 20), whose case 11
writes `type` at +2 and an s32 health at +4 (0x8006D890 `li v0,20`, 0x8006D8B8 `sw v1,4(s0)`)?

**Sender 1, `audioCueDispatcherNpcHandler` (`npc_cues_emitters.c:380`): Not a problem.** The query goes to
`s->owner` in case 1 only, when `t->unk1A != 0` and the owner is not the player. Every `dispatchCueByCategory` caller
passes the firing NPC's own live id: player crafts `p->unk0B6 = self->unk16`; actors via `triggerCueWithSlotEffect`,
`arg0->unk198 = npc->unk16` (`object_context_pool.c:247`); the player AT-ST `pl->unk72 = self->unk16`. The cutscene
passes 0xFFFF (no send), and `guided_effect_npcs.c:346` (the only caller with a held owner) passes `arg4 = 0`, which
skips the query. A type-20 building never fires a cue, so it is never the owner.

**Sender 2, `findProbeNpcHit` in `stepObjectOrientationTowardTarget` (`object_orientation_steering.c:89`):
Original game bug, reached, harmless.** P8's premise that debris never joins list 14 is wrong:
`updateDestructionDebrisNpc` case 1 joins list 14 whenever the object is not already destroyed
(`craft_npc_spawning.c:778`; 0x8006CE3C `lhu a0,-27268(v0)` = `D_main_bss_8013957C`, 0x8006CE40 `jal
popNpcSlotFromTail`) and sets `unk0C` to its mesh. The probe list is `D_mission_overlay_8010B4EC = {0x000E, 0xFFFF}`,
i.e. list 14, and the player craft runs this every frame it moves, for 6 probe points, against every list-14 member
with `unk0C != 0`. The shipped level DATs have 955 type-20 records in 18 of the 21 levels. So the 8-byte reply happens
in normal play. Where it lands: `q` is at sp+0x470 (0x800FF254 `addiu a2,sp,1136`; `q.type` read at 0x800FF268
`lh v0,1138(sp)`); the s32 goes to sp+0x474. No instruction in the function touches sp+0x474..0x477 (`hitTmp` is
sp+0x440..0x467, `iter` sp+0x468, the next object sp+0x478, written fresh at 0x800FFCF0 before use). The write is
dead. Suggested comment at the `struct ProbeQueryMsg q;` in `findProbeNpcHit`:

`// original game bug, kept to match: a type-20 building replies with an s32 health at +4, past this 4-byte query, into an unused stack word`

### P8-D2-5: the two message-0x1000 payloads

**Question.** Can a `void **` (4-byte) 0x1000 send reach `byteAnimatedDebrisNpcHandler` (which would read flags at
+0x10 and pos/frames beyond the object), or a `DebrisMsg` reach `randomBurstNpcHandlerVariant`?

**Verdict: Not a problem.** The harmful direction cannot happen. All five `void **` senders
(`assignNpcTargetAndPosition`, its inline copy in `spawnRandomBurstNpc`, `attachChildNpcByIndex`,
`setNpcForwardVectorByIndex`, `resolveNpcContextByIndex`) get their id either straight from
`spawnRandomBurstNpcVariantWrapper` / `spawnNpcOfType(randomBurstNpcHandlerVariant, ...)` in the same call
(`debris_npcs.c:107`, `explosion_effects.c:496/550/604/681/1785`, `textured_effect_npcs.c:1452/1493`,
`npc_train_car.c:1171-1185`, `npc_wingman.c:506/532/557`, `cutscene_player.c:2882`), or through an anchor that is
re-checked every frame (`tickCutsceneNpcSlots`: `getNextSlotNpcTypeId(unk0B8)` then `setNpcForwardVectorByIndex`;
the anchor holds only the burst). `resolveNpcContextByIndex` has no callers. The other direction (a stale trail id
naming a burst) needs the trail to be evicted (see P10); the burst would only store its state pointer into
`tmpl.unk00`, a per-frame stack template (0x8004045C), which is harmless.

P8-D2-1 (message 9 into a turret through a stale id) depends on the same eviction route: the held ids that receive
kind 9 (`unkE8`, `unkF0`, `vortex[]`, `link`) are otherwise always live.

### Also found

**A1. The deferred-destroy flag survives the free. Original game bug, not reached (only after a stale send, the P10
route).** When an NPC is destroyed during its own dispatch (the usual `destroyNpcSlotByIndex(self->unk16)` in
message 3), `destroyNpcSlotByIndex` sets `unk14 |= 8` (0x8003EDB4) and `slotDispatcherIter` finishes the destroy.
`reinsertNpcIntoSortedFreeList` then clears only bits 0-1 (0x8003ED60 `andi 0xfffc`). A later stale send to that
context takes the flag-8 branch and calls `destroyNpcSlotByIndex` again: message 2 runs with `unk04 = NULL` and the
context is pushed onto the pool a second time, so two later spawns would share it. Only a spawn clears the flag.
Suggested comment in `reinsertNpcIntoSortedFreeList`:
`// original game bug, kept to match: bit 8 (deferred destroy) is not cleared, so a stale send re-destroys the freed context`

**A2. Spawning with no evictable context reads `gNpcContextArrayPtrs[-1]`. Original game bug, not reached.** If the
eviction walk finds no context with `unk1A == 0`, `spawnNpcOfType` falls through (0x80040034/0x80040080 to
0x80040088) with `gNpcNextOpenSlot = -1`. That needs all 192 contexts to be in dispatch at once; dispatch nesting
is a few calls deep.

**A3. Slot-node exhaustion. Still open.** If all 2048 nodes are in use, `allocateNpcSlot` returns 0xFFFF and
`spawnNpcOfType` writes `gNpcSlotList[0xFFFF].unk00`, 0x7FFF8 bytes past the 16 KiB array. The bound is 192
contexts x 16 nodes (3072) plus anchors, so the code does not rule it out; a runtime high-water mark of the free stack
is needed (same instrumentation as P10).

**A4. World Devastator children outliving the WD. Still open.** WD case 2 destroys only the emitters and vortices
it still tracks. A killed emitter (untracked at :1975, dies within about 4 frames) and a shrinking vortex in
`deadVortex[]` (dies when `unk38[1]` reaches 0 at 3/s) read their parent every frame through
`getNpcContextField8(obj->link)` (:2180) and `getNpcContextByIndex(s->unk4C)->unk0C` / `getNpcContextField8(s->unk4C)`
(:2625, :2632). If the WD is destroyed in that window, the read goes through a freed context (`unk08 = NULL`, a
NULL dereference, unless the context was already reused). The WD destroys itself only in state 4 or after 21
frames out of range (:1812, :1818); state 3 is set in `npcWalkerUpdate` (0x8007E228). Whether state 4 can follow a
part kill within that window was not traced.

## P11: spawn reads that depend on asset data (s5assets)

Investigator: s5assets. Read only; scripts and ROM-derived files are in `~/rs64_work/s5assets/` (WSL), none in the
repository.

### P11: unchecked attach point lookups on the spawn paths

#### The question

`lookupHmtTextureByName` (`src/main/mesh_objects.c`) and `computeNamedAttachPointTransform` (same file) search the
attach point list of a HOB object (`object_entry->unknown_offsets[2]`, the "unknown offset type 2" block in
`docs/hob_files/hob_files.md`: 6-byte name, mesh index, count, `count` x 9 floats). If the name is not there they
return 0 and write nothing. These callers ignore the result, so a missing name would send an unset frame:

| Caller | Call (address of the `jal`) | Model searched | Names |
|---|---|---|---|
| `npcAtAtHandleDestruction` (`mission_overlay/npc_at_at.c`), P8-S1-2 | `0x800CCD0C`, `0x800CD080`, `0x800CD0D8` | `actor->unk30 = walkMeshdef0List("atat")` | "sb", "sh" |
| `spawnDatDrivenAudioVisualEmitters` (`main/textured_effect_npcs.c:601`), P8-S2-6 | `0x8007D408` | `ctx->mesh = walkMeshdef0List("wrld_dvstr")` (`npcWordDevastatorUpdate`) | "shld" |
| `spawnNamedTexturedEmitterNpc` (`textured_effect_npcs.c:696`), P8-S2-6, in game | `0x8007D588` | the same `wrld_dvstr` mesh (`arg0->unk30`) | "01" .. "04" |
| `spawnNamedTexturedEmitterNpc`, cinematic (`cutscene_player.c:1091`) | same | `gCutsceneEntries[i].unk050` for asset index 14 | "01" .. "04" |
| `spawnInheritedNpcVariantC` (`main/npc_slots.c`, section 4 row) | `0x8003FA64` | `parent->unk0C` of its two callers, below | see below |
| `spawnInheritedNpcVariantC` from the AT-AT (`npc_at_at.c:966`, `:968`) | | `self->unk0C = ctx->unk30` = "atat" | "sb", "sh" |
| `spawnInheritedNpcVariantC` from the power generator `func_main_80077AF0` (`explosion_effects.c:2375`) | | `self->unk0C = ctx->mesh = walkMeshdef0List(tmpl->meshName)` | "cb1" .. "cb8" |

#### Which files the lookup can be made against

- **AT-AT.** `setupNpcUpdateFunctions` (`dat_npc_setup.c`) loads `imp_stuff/atat` when `gGameSettings.unk23 != 0`,
  else `imp_stuff/atat_lo`, for every dat item of subtype 0x0F. Dat items of subtype 0x0F exist in levels 3, 6, b
  and i (10 AT-ATs in all). Of the 172 HOB files in the ROM, only these two contain an object named "atat", so
  `walkMeshdef0List("atat")` can only return one of them. The cutscene table entry 11 (`imp_stuff/atat`) loads the
  same file but does not run `npcAtAtUpdate`.
- **World Devastator.** Subtype 0x37 loads `imp_stuff/wrld_dvstr` (and `wrld_dvfx`); 3 items, all in level f.
  `wrld_dvstr_HOB` is the only HOB with an object named "wrld_dvstr". The cinematic call fires for cutscene entries
  whose asset index (`unk002`) is 14; `gCutsceneAssetPaths[14]` is `{"imp_stuff/wrld_dvstr", "wrld_dvstr", flags
  0x44}` (dumped from `asm/data/cinematic_overlay/cutscene_player.data.s`, 32 entries). Flag 0x10 is clear, so
  `unk050 = walkMeshdef0List("wrld_dvstr")`: the same object.
- **Power generator.** Subtype 0x4A (74) loads `imp_stuff/pwrgen`. One item in the whole game: level d,
  `Power_Transmitter_01`, whose `meshName` (+0x5C) is `"b_pwrtran_hi"`. That object is only in `pwrgen_HOB`.

Method: `dump_all.py` walks both manifests with `extract_rom_inputs.walk` and writes all 804 assets
(decompressed); `hob_attach.py` reads every object of every `*_HOB` (347 objects) and lists its type-2 block;
`dat_items.py` walks the type-0 item list of all 21 `data/level/*/dat` files by subtype.

#### Evidence: the attach point lists (name[mesh index, count])

```
atat_HOB    atat        sb[3,1] b[6,1] a[7,1] sh[9,1] sn[10,1] rlft[12,1] rlfb[13,1] sf2[16,1] llrt[18,1] llrb[19,1]
                        sf4[22,1] llft[24,1] llfb[25,1] sf1[28,1] rlrt[30,1] rlrb[31,1] sf3[34,1]
atat_lo_HOB atat        (identical list)
wrld_dvstr  wrld_dvstr  btg1-10, btm3, btm3_, btm9, sdh1-7, spt1-2, tpt1,2,4,5, vacu0-6, glwb[0,9], glwa[0,4],
                        shld[0,1], 04[6,1], 02[7,1], 01[8,1], 03[10,1]
pwrgen_HOB  b_pwrtran_hi glwa[1,4] glwb[4,1] 03[6,1] cb7[7,1] cb6[8,1] cb4[9,1] cb2[10,1] cb1[11,1] cb8[12,1]
                        cb5[13,1] cb3[14,1]
```

Every name these callers look up is present, with count >= 1, in every file the lookup can be made against: "sb"
and "sh" in both AT-AT models; "shld" and "01".."04" in `wrld_dvstr`; "cb1".."cb8" in `b_pwrtran_hi`. The match is
exact (both strings end at the same byte), and every caller passes index 0, which is below every count.

The other unchecked AT-AT lookups on the same model were checked too and are present: "a" and "b"
(`tickActorTexturedSoundEffect`, `:1125`), "sf1".."sf4" (`processAtAtSubFeatureSlot`), and the eight leg names of
`D_mission_overlay_8010A65C` ("llft", "llrt", "rlrt", "rlft", "llfb", "llrb", "rlrb", "rlfb";
`findNearestNpcWithinRange`, whose list 16 only AT-ATs join, `npc_at_at.c:1021`). So are the power generator's
other unchecked lookups: "03" (`explosion_effects.c:2378`, `:2540`) and the coil tags (next section), and the
World Devastator's "vacu0".

#### Verdict

**Not a problem.** No shipped model lacks a name these paths look up, so the unset frame is never sent. The code
still ignores the return value (same in the original), but nothing in the shipped game or data can make the
lookup fail.

**Section 4 row `spawnInheritedNpcVariantC`:** its "Asset data not checked" can become **not reached**: its only
two callers look up "sb"/"sh" on the AT-AT (both `atat` models) and "cb1".."cb8" on `b_pwrtran_hi` (the one power
generator, level d), and all ten names are present, so `computeNamedAttachPointTransform` always writes `mtx` and
`attach`.

### Also found

#### A1: the coil index in `func_main_80077AF0` is bounded by the shipped data

Section 4 (`findNpcInScaledBoxRegion`, P8-D1-2) says the coil handler computes `name[7] - '1'` as an index with no
range check, and that the hit part may belong to another NPC. The index is taken only when the part name starts
with "cb_" (`explosion_effects.c:2576`). The only part names in any HOB that start with "cb_" are
"cb_trns1".."cb_trns8", all in `pwrgen_HOB` (a byte search of all 172 HOB files), and there is one power generator
in the game. So `idx` is always 0..7 (in range of `coilHealth[8]`), and the `"cb" + name[7]` tag looked up at
`:2588` is always one of "cb1".."cb8", which exist. **Not a problem** (for this index; the wrong-NPC hit itself is
the section 4 row and is unchanged).
