# Section 5 investigation: P2a and P5c (s5threads, 2026-12-06)

## P2a (first half): `teardownGridLayerWorker`, `src/main/grid_cell_cache.c`

### Question

`teardownGridLayerWorker` frees the layer table, unregisters the HUD texture worker (`D_main_bss_80137A40`) and
then calls `teardownAssetDma`. If the worker is blocked inside `setupAssetDma` at that moment, waiting for the event
queue worker's reply, the reply is later sent to a dead id. Can level teardown run while such a request is in
flight?

### How the pieces fit (from the C)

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

### Callers of the teardown and what runs before it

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

### Why it is not reached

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

### Verdict: **Original game bug, not reached**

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

## P2a (second half): `shutdownFormatMessageWorker`, `src/menu_overlay/format_text_elements.c`

### Question

`shutdownFormatMessageWorker` unregisters `D_menu_overlay_800CC858` with no `-1` guard. Does every shutdown follow
its own init?

### Evidence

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

### Verdict: **Not a problem**

All 5 shutdowns follow their own init on every path, so the `-1` (the `.data` initial value of
`D_menu_overlay_800CC858`) never reaches `unregisterServiceWorker`.

## P5c: `tickSpeechSubsystem`, `src/main/speech_playback.c`

### Question

When `enqueueSpeechClip` returns 0, `D_main_80139C73` becomes 0 and `setActiveVoiceLine(...,
D_main_80139B80[D_main_80139C73 - 1])` reads index -1 (0x80139B7C). When can the enqueue fail in the shipped
game?

### When `enqueueSpeechClip` fails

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

### Target assembly

`tickSpeechSubsystem`: `jal enqueueSpeechClip` (0x80067424), `sb v0, D_main_80139C73` (0x80067434), then
`lbu v0, D_main_80139C73` / `addiu v0,v0,-1` / `sll v0,v0,2` / `addu v0,v0,&D_main_80139B80` / `lw a1,0(v0)` /
`jal setActiveVoiceLine` (0x80067490-0x800674A8). There is no check for 0, as in the C.

### Effect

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

### Verdict: **Original game bug, reached**

It is reached when an objective (ducking) voice line is still playing when a level script calls
`setHudEnableBit4/8` and queues a zero-delay objective line (`lv_4.c:73-74` and the other sites above). The fade
stops the old voice with the slot left in state 3 for 5 retraces. The next tick's `enqueueSpeechClip` fails, the
new line is not played, and its subtitle is keyed to handle 0, the bss word at 0x80139B7C, so it never starts.

Suggested comment for `tickSpeechSubsystem` (`speech_playback.c:348`):
`// original game bug, kept to match: if enqueueSpeechClip failed (slot still stopping) D_main_80139C73 is 0 and this reads D_main_80139B80[-1]`

## Also found

### AF1: dropped speech clips when the stream slot is still stopping (`tickSpeechSubsystem`)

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

### AF2: `shutdownFormatMessageWorker` has the same in-flight race as P2a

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
