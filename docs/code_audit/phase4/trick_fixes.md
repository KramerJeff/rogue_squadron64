# Trick cleanup: workers A to E (phase 4 step 5, 2026-12-06)

The five workers that went through the 71 `replace` rows of [`tricks_inventory.md`](tricks_inventory.md), one set
of files each. Each section lists every inventory row the worker handled: what the trick was, what replaced it (or
why it was kept), what was tried and the scores. Line numbers are from the inventory, before any edit, and may have
moved since. The status of each kept trick is in [`../ISSUES.md`](../ISSUES.md) section 11.

| Worker | Files |
|---|---|
| [A](#worker-a-asset_dma_manifest-font_and_player_anim-model_animation-streamed_voices_3d_audio) | `asset_dma_manifest.c`, `font_and_player_anim.c`, `model_animation.c`, `streamed_voices_3d_audio.c` |
| [B](#worker-b-craft_npc_spawning-voice_pool-npc_cues_emitters-speech_playback-debris_npcs) | `craft_npc_spawning.c`, `voice_pool.c`, `npc_cues_emitters.c`, `speech_playback.c`, `debris_npcs.c` |
| [C](#worker-c-display_list_builder-gcc-272--o3) | `display_list_builder.c` |
| [D](#worker-d-musyx_synth-gcc-272--o2) | `musyx_synth.c` |
| [E](#worker-e-mesh_objects-textured_effect_npcs-effect_objects-controller_si_polling-and-four-mission_overlay-files) | `mesh_objects.c`, `textured_effect_npcs.c`, `effect_objects.c`, `controller_si_polling.c`, `npc_actor_helpers.c`, `player_craft_physics.c`, `npc_at_st.c`, `hud_and_pause_menu.c` |

## Worker A: asset_dma_manifest, font_and_player_anim, model_animation, streamed_voices_3d_audio

| file:line (pre-edit) | function | what it was | outcome | what was tried |
|---|---|---|---|---|
| src/main/asset_dma_manifest.c:345 | find_manifest_entry (inventory: subscribeEventHandler) | `__asm__` .rodata block defining `D_main_80000470` = "/" + `extern char[]` | replaced | literal `"/"` at both `rs_strcat` calls; gcc pools them into one word before `zlib_version`. First try matched. |
| src/main/asset_dma_manifest.c:609 | initDmaSlots / mainEventQueueWorker | `asm(".set dataBlockHeaderSize, 0x40")` | left for orchestrator (per instructions) | - |
| src/main/asset_dma_manifest.c:30 | file scope | `volatile u8 dmaSlotMutex` (legitimate) | comment added | says it is polled via getDmaSlotMutex from pi_dma_worker.c |
| src/main/font_and_player_anim.c:341 | loadFontAsset (inventory: activateAnimationKeyframe) | `__asm__` .rodata block defining `D_main_8003B730` = "fonts/%s" + extern | replaced | literal in the `sprintf`; first try matched |
| src/main/font_and_player_anim.c:1154 | end of file | anonymous `__asm__` padding word 0x19C00016 | replaced by C | `const u32 rodata_padding_font_and_player_anim[] = { 0x19C00016 };` with the standard padding comment (unique name; `rodata_junk` is already a global in vec3_matrix_utils.c) |
| src/main/font_and_player_anim.c:752 | startPlayerSlotAnimationChannelLooping | `do { } while (0);` before `goto end` (permuter) | replaced | `return ret;` instead of `goto end;` (end: is only `return ret;`) matches. Other variants: none 22, for 22, swapped compare 22, while(1)/break 68, goto loop 69, guarded do-while 11, n as counter 45 |
| src/main/model_animation.c:432/441/450 | allocateModelAnimSlot / getModelAnimChannelEntryDuration / sampleModelAnimKeyframeVec3 | three `__asm__` .rodata blocks (1.0f, 1.0f, 1/256) + externs | replaced | `1.0f`, `1.0f`, `(1.0f / 256.0f)`; first try matched |
| src/main/model_animation.c:142 | findModelAnimKeyframeByPhase | do{}while(0) around the `zero:` goto target (justify) | justified (comment improved) | rechecked: without it score 15 (t2/t3/t4 swap); comment now says so |
| src/main/streamed_voices_3d_audio.c:391/400/883/892/901/910/919 | play3DSoundEvent, play3DSoundEventVariant, two unk84 setters, the 0.08/0.15 compare fn, update3DAudioFrame | seven `__asm__` .rodata blocks (127.0f x4, 0.08f, 0.15f, 0.3f) + externs | replaced | literals in place; first try matched |
| src/main/streamed_voices_3d_audio.c:846 | update3DAudioFrame | `*(volatile s32 *)&node->unk34 != -1` (justify) | replaced (volatile removed) | plain compare: score 2 (branch targets). `+1 != 0` 11, `~x` 11, u32 compare 2, `((s32*)node)[13]` 2. Match: `s32 handle = call(); node->unk34 = handle; if (handle == -1)` in both arms, then a plain `node->unk34 != -1` |

### Proposed edits for other files
None. No relocation overrides needed (the four files' extern-to-literal changes compare as OBJECT MATCH, and no
other file, asm or symbol file references the removed symbols).

### Final check_func.py lines
- src/main/asset_dma_manifest.c: 32 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/font_and_player_anim.c: 39 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/model_animation.c: 16 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/streamed_voices_3d_audio.c: 25 matched in C, 1 still asm, 0 not matching / OBJECT MATCH

### Reusable lessons
- An `__asm__` .rodata block that defines a named float/string read through an `extern` converts directly to the
  literal in the using function: gcc 2.7.2/2.8.1 emit each function's constants at its end (strings while the
  function is compiled), so the literal lands where the asm block sat as long as no other function between them
  emits rodata. All 12 such blocks here matched on the first try.
- `*(volatile T *)&p->f` used to stop gcc 2.7.2 from jump-threading a re-test of a field just stored from a call
  result: store the result in a local, store the local to the field, and test the local. The later
  `p->f != -1` test then survives unthreaded.
- A permuter `do { } while (0);` right before `goto end` where `end:` is just `return x;` can be replaced by
  `return x;` directly.

## Worker B: craft_npc_spawning, voice_pool, npc_cues_emitters, speech_playback, debris_npcs

No header, Makefile, yaml, symbol or reloc file was edited.

### Items

| file:line | function | what it was | outcome | what was tried / how |
|---|---|---|---|---|
| voice_pool.c:84 | allocAndConfigureNewVoice | alias `speechSampleOffsets` as `u32 *` | replaced | one `extern void *speechSampleOffsets` at the top, `((u32 *)speechSampleOffsets)[sample]` at the use; first try |
| voice_pool.c:85 | allocAndConfigureNewVoice | alias `numSpeechSamples` as `u32` | replaced | `sample < (u32)numSpeechSamples`; first try |
| voice_pool.c:86 | allocAndConfigureNewVoice | alias `speechFile` as `u32` | replaced | `+ (u32)speechFile`; first try |
| voice_pool.c:83 | allocAndConfigureNewVoice | alias `D_main_80153420` as UnkVoiceStreamAlloc[] | replaced | one `struct UnkSpeechVoiceStream` (the name the header forward-declares) covering 0x11DD..0x1228; one `extern struct UnkSpeechVoiceStream D_main_80153420[]` |
| voice_pool.c:280 | serviceVoicePoolFrame | alias `D_main_80153420` as UnkVoicePoolStream[] | replaced | same struct |
| voice_pool.c:302 | setVoiceMixByKey / serviceVoicePoolFrame | alias `D_main_80153420` as UnkVoicePoolStreamFull[] (`VOICE_POOL`) | replaced | same struct, macro removed |
| voice_pool.c:32 (cat 1 + cat 4) | serviceVoicePoolFrame, stopVoiceSlotSynced, isVoiceHandleActive, getVoicePlaybackProgressByKey | volatile alias `D_speechSlotsVol` of `D_main_bss_80154620` | replaced | `volatile u8 unk0` (slot state) in the single `struct UnkSpeechVoiceSlot` declaration; really shared with `serviceVoicePoolFrame` (SI callback) and busy-waited on in `findFreeSpeechVoiceSlot`; comment says so. The non-volatile users still match |
| voice_pool.c:33 (cat 1 + cat 4) | stopVoiceSlotSynced | volatile alias `D_speechSlot18Vol` of `D_main_bss_80154638` | replaced | the one declaration of `D_main_bss_80154638` is now `volatile` (stop countdown, shared with the SI callback), comment |
| voice_pool.c:68 | findVoiceSlotByAge / allocAndConfigureNewVoice | `volatile u8 unk1200` member | justified | comment added: same byte as the slot state, shared with the SI callback |
| voice_pool.c:214/215 | isVoiceHandleActive | identical-arm `if` | justified | `TODO(revisit)` marker added to the existing comment |
| npc_cues_emitters.c:781 | sprayEffectEmitterNpcHandler | alias `D_main_bss_80139568` as u16[] | replaced | `((struct { u16 v; } *)&D_main_bss_80139568)->v` (cast at the use, the accepted form from the worker brief). Plain scalar: score 15 (load hoisted above the state stores). `D_main_bss_80139560[4]`: identical code, relocation name only (`D_main_bss_80139560+0x8`) |
| npc_cues_emitters.c:782 | sprayEffectEmitterNpcHandler | alias `D_main_bss_80139738` as u16[] | replaced | `((struct { u16 v; } *)&D_main_bss_80139738)->v`. `((u16 *)&x)[0]` folds back to the scalar and does not help |
| npc_cues_emitters.c:1011, 1035 | dispatchCueByCategory | duplicated case bodies | justified | checked in build/ref: four separate `jal func_mission_overlay_800EFD6C`, so the repeats are real; comment added |
| speech_playback.c:200 | enqueueSpeechClip | union alias of `D_main_bss_80139BA8` | replaced | the existing `extern s16 D_main_bss_80139BA8` plus `((u8 *)&D_main_bss_80139BA8)[1]` for the low byte; first try, comment |
| speech_playback.c:462 | getSpeechPlaybackElapsedTime | original-bug comment | approved, no change | listed in docs/code_audit/ISSUES.md (line 82) |
| debris_npcs.c:340 | orientedNpcHandler | alias `D_main_bss_80139870` as u16[] | replaced | file-local declaration changed from `u8[]` to `u16[]` (one declaration). A `((u16 *)D_main_bss_80139870)[i]` cast at the use does NOT match (+6 insns, the two arms stop cross-jumping) |
| debris_npcs.c:1065 | walkDatTreeAndVisitChildren | depth-1 `do {} while (0)` with no comment | replaced (removed) | not needed: OBJECT MATCH without it |
| debris_npcs.c:185 | npcDebris1Update | volatile cast pair | justified, no change | comment already present |
| debris_npcs.c:543 | orientedNpcHandler (meAttachOwner) | comment on inline written with a load per arm | justified, no change | the arms differ (not identical arms, not dead code), so no `TODO(revisit)`; comment already explains it |
| debris_npcs.c:1574 | (file end) | `.word` padding block | justified, no change | comment present; the allowed form |
| craft_npc_spawning.c:241 | loadCraftShadowTextures | asm-defined global `D_main_8003C960` | replaced | literal `"pl_crafts/shadows_TM"` at the call; first try |
| craft_npc_spawning.c:650 | load_naboo_starfighter | asm-defined global `D_main_8003C9B0` + 10 junk bytes | replaced | literal `"pl_crafts/koelsch_HMT"` at both uses; junk bytes as `const u16 rodata_junk_koelsch_HMT_0 = 0x8005;` + `const u32 rodata_junk_koelsch_HMT_1[] = { 0x45010004, 0 };` after getPlayerField2. A `const u8[10]` is word-aligned by MIPS gcc (lands at 0x68, .rodata 0x10 too big) |
| craft_npc_spawning.c:40 | splineWalkerCraftNpcHandler | `volatile f32 pos[3]` | replaced | volatile removed; only needed to keep the slot-index load below the pos stores, which the aggregate read below now does |
| craft_npc_spawning.c:54 | splineWalkerCraftNpcHandler | file-local `extern volatile u16 D_main_bss_80139594` | replaced | non-volatile (as resource_tracking.c), read as `((struct { u16 v; } *)&D_main_bss_80139594)->v`. `D_main_bss_80139560[26]` also gives identical code, relocation name only |
| craft_npc_spawning.c:60 | stubNpcHandler | `volatile f32 pos[3]` | replaced | volatile removed; was not needed at all |
| craft_npc_spawning.c:920 / 918 | updateDestructionDebrisNpc | depth-1 `do {} while (0)` | justified, no change | comment present; re-tested, still needed (OBJECT DIFFERS without it) |
| craft_npc_spawning.c:1022 | (file end) | `.word` padding block | justified, no change | comment present; the allowed form |
| craft_npc_spawning.c:310 | allocateAndInitCraftNpcContext | comment | legitimate, no change | |

Kept with a "no legitimate form found" comment: none.

### Proposed edits for other files (orchestrator)

1. **Slot-pool reads (optional, better C).** `D_main_bss_80139568` and `D_main_bss_80139594` are elements [4] and
   [26] of `D_main_bss_80139560` (u16[0x20], include/main/bss_80139020.h). Replacing the struct-cast reads with
   `D_main_bss_80139560[4]` (npc_cues_emitters.c, sprayEffectEmitterNpcHandler) and `D_main_bss_80139560[26]`
   (craft_npc_spawning.c, splineWalkerCraftNpcHandler) gives identical code; only the relocation name differs, so the
   ROM bytes are the same. These functions are in C, so no `reloc_addrs.txt` line is needed for the build; the change
   needs a full `make` + hash check + `check_func.py --snapshot` to move build/ref to the new names. I left the
   struct-cast form so both files stay OBJECT MATCH against the current build/ref.
2. **`D_main_bss_80139870` type.** Add `extern u16 D_main_bss_80139870[];` to include/main/random_effect_npcs.h (next
   to `D_main_bss_80139900[6]`), then drop the local `extern u8 D_main_bss_80139870[];` and the `(u16 *)` casts in
   src/main/random_effect_npcs.c (:83, :122, :330, :332), src/main/explosion_effects.c (:555; :594 assigns it to an
   s32 field, keep the `(s32)` cast), src/cinematic_overlay/cutscene_player.c (:2669) and src/main/debris_npcs.c (:70).
   Re-check each with `check_func.py`.
3. **Link check.** `D_main_8003C960` and `D_main_8003C9B0` were globals defined by craft_npc_spawning.o's asm blocks;
   they are no longer defined (check_func's symbol check found no other object referencing them). The next full
   build should confirm the link and the hash. `symbol_files/main_overlay.txt:144` still names `D_main_8003C9B0`,
   which is harmless.

### Final check_func lines

- src/main/craft_npc_spawning.c: 17 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/voice_pool.c: 19 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/npc_cues_emitters.c: 13 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/speech_playback.c: 20 matched in C, 0 still asm, 0 not matching / OBJECT MATCH
- src/main/debris_npcs.c: 21 matched in C, 1 still asm, 0 not matching / OBJECT MATCH

### Reusable lessons

- A scalar global that the target keeps below stores through a struct pointer was an aggregate member in the
  original (gcc's MEM_IN_STRUCT rule, gcc 2.8.1 as well as 2.7.2). Earlier fixes used a `u16[]` alias or `volatile` on
  the neighbouring struct stores. Reading it as `((struct { T v; } *)&sym)->v`, or as `array[k]` when the splat
  scalar is really an element of a known array, fixes it, and the volatile members can go
  (craft_npc_spawning's SplineWalkerState/StubMarkerState).
- `*(T *)&x` and `((T *)&x)[0]` with T the variable's own type fold back to `x` and do nothing.
- A cast at the use `((u16 *)arr)[i]` in place of a `u16[]` declaration can stop cross-jumping of two otherwise
  identical arms (different RTL shape); fix the declaration's element type instead.
- MIPS gcc word-aligns `char`/`u8` arrays (DATA_ALIGNMENT). Junk bytes that start at a halfword offset after a string
  literal need a `const u16` followed by a `const u32[]`.
- A volatile alias of a slot table can often become a `volatile` field in the single declaration, even where some
  functions used a non-volatile view (voice_pool, gcc 2.7.2).

## Worker C: display_list_builder (gcc 2.7.2 -O3)

| file:line | function | what it was | outcome | what was tried / how |
|---|---|---|---|---|
| display_list_builder.c:18 | recordDeferredDrawRefC/D | `extern u8 D_main_bss_801163BC_s __asm__` scalar view of the `u8[]` count | **replaced** | One declaration `extern u8 D_main_bss_801163BC;`. C/D use it directly (lui/%lo per access, as the alias did). A/B, which want the address in a register for load+store, use a local `u8 *count = &D_main_bss_801163BC; D_..B8[(*count)++]`. `(*(u8 *)&x)++` is folded back to `x` (score 8); `(*(u8 *)arr)++` and `arr[0]` give the register form, so the array declaration could not serve C/D. |
| :98 | heapWalker | `struct { u8 v; }` alias of 8011A899 | **replaced** | Cast at the use `((struct { u8 v; } *)&D_main_bss_8011A899)->v` for the five reads after the list stores (in-struct, reloaded after each store). A local `u8 *frame` pointer is folded to the symbol by CSE (score 14/55). |
| :99 | heapWalker | second `struct { u8 w; }` alias (separate SYMBOL_REF) | **replaced** | The six frame-list pointer assignments became `static inline void selectFrameDLLists(void)` (in-struct cast read of the index inside); the inlined body gives the symbol an address of its own. The same helper now also replaces the identical six lines at the end of three emitters (old :2340, :2464, :3130); all still match. A plain read in the helper fails (sched1 hoists it above the stores, score 55). A struct-typed declaration of 8011A899 for every use breaks submitGfxFrame's `^= 1` (score 5), which needs the plain scalar form. |
| :917 | timeSnapshotFiller | `u32 osClockRateWords[2] __asm__("osClockRate")` | **replaced** | Real `u64 osClockRate` (PR/os_system.h), low word `((u32 *)&osClockRate)[1]` as `OS_CLOCK_RATE_LO`. `(u32)osClockRate` loads both words (score 33). |
| :921 | timeSnapshotFiller | second osClockRate alias (separate SYMBOL_REF) | **replaced** | `static inline f32 cyclesToSec(u32 c)` used for the three tick-to-seconds conversions (the first one too). The swapA/swapB divisions stay as expressions: through the helper they lose the shared address register (score 19). |
| :923 (and cat. 4 :923) | timeSnapshotFiller | `extern volatile f32 D_main_bss_8011A8F4_v __asm__` | **replaced** | Not needed: plain reads of `D_main_bss_8011A8F4` match. |
| :3204 | processSceneNode | `struct { s32 v; }` alias of 8011A894 | **replaced** | Cast at the use, the same form the frame-counter update already uses (:3843). |
| :2270 | submitSceneNodeRender (inventory says closeFaceColLoad) | empty `do { } while (0);` barrier | **kept with comment** (`// Matching trick, no legitimate form found yet: ...`) | Without it: score 2 (sched2 puts the 256.0f load in the reload's latency slot). Tried: j line inside the clamp's do/while (7), same with `256.0f * z` (7), z load inside too (40), z loaded before `if (arg4)` (14), clamp as static inline on `world[3][2]` (102, two shapes) or on `j` (60). Earlier session (report) also tried a dead float clamp (2), an int dead test (2), `do { z = ...; } while (0)` (34). Permuter: `permute_func.py` refuses (no asm/nonmatchings .s for a matched function); an older run in ~/permuter_runs had base scores ~52000, so it is not usable on this giant anyway. |
| :2275 | submitSceneNodeRender | do/while(0) around the j clamp | justified (comment already present) | no change |
| :2950 | renderLitMeshFaceGroup | do/while(0) around the LUT word | justified (comment already present) | no change |
| :608 | setActiveRenderListPtr | "Matching trick" comment on the written-out gDPFillRectangle | justified (comment already present) | no change |
| :950 | timeSnapshotFiller | in-struct cast store to 8011A8F4 | **justified**, comment rewritten | Still needed (score 22 as a plain store). See proposal 1 for a struct that removes it. |
| :960 / cat. 4 :962 | timeSnapshotFiller | volatile cast read of FbArbiter.minRetraces | **justified**, comment rewritten | Comment now says the VI retrace thread really updates it and that the cast is local (FbArbiter is not volatile). |
| cat. 4 :1075, :1076 | submitGfxFrame | `volatile u8 *flag, *flagE` locals | **justified**, comment extended | Says the scheduler flags are really shared with the interrupt side (SpSchedFlags is volatile). |
| :1124 | submitGfxFrame | `(*(u32 *)&D_main_bss_8011A890)++` non-struct access | **justified**, comment rewritten | Cast at the use of the one-field-struct declaration. |
| :2665 | renderUnlitMeshFaces | sqrtfAsmMovable | approved, untouched | |
| :985, :4110, :1279, :1797, :2007 | | legitimate rows | untouched | |

Replaced: 7 aliases (6 inventory alias rows + the category-4 duplicate of the volatile alias). Kept with comment: 1
(the empty do/while). Justified: 8 rows (4 already commented, 4 comments added or rewritten).

### Proposed edits for other files

None required: all changes are in `src/main/display_list_builder.c`, no header, symbol or reloc change.

Optional follow-up (orchestrator, needs a full build + hash + re-snapshot because only relocation names change):

1. Replace in `src/main/display_list_builder.c` the two declarations
   `extern f32 D_main_bss_8011A8F4;` and `extern struct FrameTimeAccum D_main_bss_8011A8F8;` by one
   `extern struct FrameTimeAccum D_main_bss_8011A8F4;` with `struct FrameTimeAccum { f32 count; f32 a; f32 b; };`
   (frame count + two sums; averages are sum / count), and write `D_main_bss_8011A8F4.count = n;` in place of the
   cast store. Tested: timeSnapshotFiller instructions identical, check_func score 2 from relocation names only
   (`D_main_bss_8011A8F4+0x4` where the ref has `D_main_bss_8011A8F8`). No asm file references 8011A8F8 that I
   know of, so no reloc_addrs.txt line should be needed; `symbol_files` would keep 8011A8F8 harmlessly.

### Final check

`python3 tools/check_func.py src/main/display_list_builder.c`:
`src/main/display_list_builder.c: 77 matched in C, 1 still asm, 0 not matching` / `OBJECT MATCH`
(the 1 asm is `fake_func_800186D8`, alignment padding).

### Reusable lessons (for the worker brief)

- gcc 2.7.2 address forms: a plain scalar global's MEM uses its DECL_RTL symbol directly (`lui`/`%lo` at every
  access). Array elements, struct fields and pointer dereferences go through `memory_address`, which puts the
  constant address in a pseudo that CSE shares (`lui; addiu r; lbu 0(r); sb 0(r)`). For the register form of one
  scalar read-modify-write, `T *p = &g; (*p)++;` gives it with no pun. A local pointer does not give MEM_IN_STRUCT
  though: CSE folds it back to the symbol, so for in-struct ordering keep the struct-view cast.
- An `__asm__` alias used only to get a "separate SYMBOL_REF" for one late read can usually become a
  `static inline` helper around that read and the statements after it: in an inlined body the symbol address is not
  CSE'd with the caller's. Look for the same statement block elsewhere in the file; here the helper fitted four
  functions.
- `(u32)u64global` loads both words in gcc 2.7.2; `((u32 *)&g)[1]` loads only the low word, the same rtx as a
  `u32[2]` alias.
- Before replacing a volatile alias, test the plain declaration: here it was not needed at all.

## Worker D: musyx_synth (gcc 2.7.2 -O2)

tickAudioChannel and its draft are untouched.

| file:line | function | what it was | outcome | what was tried / done |
|---|---|---|---|---|
| musyx_synth.c:1262 | allocateSynthVoice | ALIAS `D_main_bss_8013ACF4_nv` (non-volatile view) | replaced | One `extern volatile u8 D_main_bss_8013ACF4`, with a comment: MusyX synthIdleWaitActive, set by anyAudioSlotActive (sndIsIdle, polled from menu code on the game thread) and read by the voice allocator. A plain declaration breaks initMusyXEngine/setDisplayMode/reapplyDisplayMode (the store goes into a delay slot). The volatile read in allocateSynthVoice still matches. |
| musyx_synth.c:4330 | anyAudioSlotActive etc. | VOLATILE-GLOBAL ACF4 (justify) | justified | Same single declaration, with the comment above (it was moved to :1262). |
| musyx_synth.c:1270 | allocateSynthVoice, tickAllAudioChannels | ALIAS `D_main_bss_8013D939_b` | replaced | One `extern struct UnkPoolByte D_main_bss_8013D939[]`. The duplicate `struct UnkVoiceSlotRecord` (the same layout) is deleted. Strict match. |
| musyx_synth.c:1514 | findActiveVoiceByKeyPair | ALIAS volatile `D8D5_v` | replaced | `D_main_8013D880[i].unk54` (new `u16 unk54` at +0x54 in UnkVoicePoolEntry) is passed to the `u8` parameter, and gcc narrows the MEM to an `lbu` of +0x55. |
| musyx_synth.c:1515 | findActiveVoiceByKeyPair | ALIAS volatile `D8D4_v` | replaced | `D_main_8013D880[i].unk54` read and write. |
| musyx_synth.c:1516 | findActiveVoiceByKeyPair, applyNoteEventToGroup | ALIAS volatile `D890_v` | replaced | `D_main_8013D880[x].unk10` (existing field). |
| musyx_synth.c:1517 | findActiveVoiceByKeyPair, applyNoteEventToGroup | ALIAS volatile `D894_v` | replaced | `D_main_8013D880[x].unk14` (existing field). |
| musyx_synth.c:1514-1517 (cat. 4) | (same 4) | VOLATILE-ALIAS | replaced | Same as above. One base symbol gives gcc the real overlap, so the store and load order is kept without volatile. |
| musyx_synth.c:1513 (cat. 6) | | "Volatile aliases: needed to match" comment | removed | It went with the aliases. A comment above findActiveVoiceByKeyPair now explains the one-symbol form. |
| musyx_synth.c:1549 (cat. 5 nest) | findActiveVoiceByKeyPair | WHILE0-NEST depth 6 | replaced | Removed. With the struct form, a plain `oldKey = D_main_8013D880[i].unk54;` matches. |
| musyx_synth.c:1551 (cat. 5 barrier) | findActiveVoiceByKeyPair | WHILE0-BARRIER | removed | Part of the same nest. |
| musyx_synth.c:2700 | soundMacroOpPlaySampleKeymap | ALIAS `D_main_bss_8013ACA0_u` (scalar view) | replaced | The seven UnkWordBox/UnkByteBox externs (0x8013ACA0..B8) become one `struct UnkSampleInfo D_main_bss_8013ACA0` (MusyX SAMPLE_INFO `newsmp`, the same layout as the stack record in streamed_voices_3d_audio.c). `musyxInitVoiceFromSample(slot, &D_main_bss_8013ACA0, ...)` replaces `(u8 *)&ACA8 - 8`. With the struct alone, CSE shared the `&ACA0` pseudo across the rate call (s0, score 5). The fix is a small inline `setVoicePlaybackRateInline(v, info)` (MusyX DoSetPitch): its return label ends the CSE block. |
| musyx_synth.c:2699 (cat. 6) | lookupSampleRecordInline | "Scalar view" comment | removed | It went with the alias. |
| musyx_synth.c:3158 (cat. 5 nest) | pushEffectEventInline | WHILE0-NEST depth 4 | replaced | soundMacroPushEffectEvent is rewritten in MusyX's inpAddCtrl shape (`n = arg0->count++; arg0->events[n].type/value/amount = ...`, no `ev` pointer). It matches out of line and inlined, so the `pushEffectEventInline` copy is deleted and seqCmdHandler40-46 call soundMacroPushEffectEvent. |
| musyx_synth.c:3158 (cat. 5 barrier) | pushEffectEventInline | WHILE0-BARRIER | removed | Part of the same nest. |
| musyx_synth.c:1897 | musyxQuerySequenceLocked | "Permuter fake match" duplicate branch | kept with comment | Written as `// Matching trick, no legitimate form found yet: ...`. Cause (from the `-dL` dump): the always-true `if (D_main_bss_8013D8E4)` and its second arm survive until after loop.c. They pad the loop to 123 real insns, so moving the loop-test `-1` (life 1, savings 1) is "not desirable". Without the fake the loop has 87 insns, the `-1` is hoisted into t3, and the score is 6. Tried: the MusyX synthFXSetCtrl shape with else-break (6) and else-return in an inline (28), a `for` loop (6), and the break-form loop in an inline helper called between the mutex calls (25). |
| musyx_synth.c:2123 | spreadVoiceParamLockedVariant | the same fake | kept with comment | Same mechanism (score 6 without it). The comment points to the first one. |
| musyx_synth.c:1898 (cat. 7) | musyxQuerySequenceLocked | IFELSE identical arms | justified | Covered by the trick comment above. |
| musyx_synth.c:2124 (cat. 7) | spreadVoiceParamLockedVariant | IFELSE identical arms | justified | Covered by the trick comment above. |
| musyx_synth.c:2716 (cat. 6) | soundMacroOpPlaySampleKeymap | two calls for the branchy third argument | justified | Now a `// TODO(revisit):` comment. These were tried and both score 20 (sltiu/xori, record address in s0): MusyX's one call with `(flags & 0x200) == 0`, and a flag local set by if/else. |
| musyx_synth.c:4543 | shutdownMusyXEngine, musyxNoopStub | `void *volatile D_main_bss_8013AF14` | justified | Removal test: without volatile there is one load where the target has two (score 7). No C or assembly writes the symbol, so its sharer is unknown. The comment says so, with `TODO(revisit)`. |
| musyx_synth.c:197, 1610, 1649, 1705, 1719, 1723, 1796, 3127, 4174, 3929 | (legitimate rows) | | no change | |

Counts: 13 replace rows replaced (7 aliases, 4 volatile views, 2 nests), 2 kept with comments (the permuter fakes).
Of the justify rows, 2 were removed along with their construct (the 1551 and 3158 barriers), 2 comments were removed
the same way (1513, 2699), 4 got comments (ACF4, AF14, two-call, IFELSE x2 via the trick comment), and the volatile
ACF4 became a single declaration.

### Relocation names: the orchestrator must rebuild and snapshot

findActiveVoiceByKeyPair, applyNoteEventToGroup and soundMacroOpPlaySampleKeymap now emit relocations against
`D_main_8013D880+0x10/0x14/0x54/0x55` and `D_main_bss_8013ACA0+0x4..0x18`. build/ref has splat's per-address
names there (`D_main_bss_8013D890/D894/D8D4/D8D5`, `D_main_bss_8013ACA4..ACB8`). Every differing line is the same
instruction with a renamed relocation; I checked each `!` line of the strict diff. Both name sets are defined at
the same addresses in `build/tyler.elf.map` (for example `D_main_8013D880` = 0x8013d880 and `D_main_bss_8013D8D4` =
0x8013d8d4), so the linked ROM is byte-identical.

- **No `reloc_addrs.txt` change is needed.** These functions are C, and `reloc_addrs` only shapes splat's asm.
- **Needed:** a full `make`, the sha1 check, then `check_func.py --snapshot` and `check_all.sh`.
- **Address-resolving check** (a scratch script, not kept; worth adding to `check_func.py` as `--by-address`):
  It is check_func.py with one change in `normalized()`: an external symbol named `D_[main_][bss_]XXXXXXXX` is
  compared as the absolute address XXXXXXXX plus its addend. It prints `OBJECT MATCH` for the file.
- **Proposal:** add this as a `--by-address` option to `tools/check_func.py`, so struct-ifying per-field bss symbols
  can be verified without a rebuild.

No edits to other files are proposed. The header `include/main/musyx_synth.h` is unchanged, and so are the
signatures of all non-static functions.

### Final check lines

- `python3 tools/check_func.py src/main/musyx_synth.c` (strict, against the current build/ref):
  `159 matched in C, 2 still asm, 3 not matching` / `OBJECT DIFFERS`. The 3 functions differ only in relocation
  names (see above).
- The address-resolving check:
  `src/main/musyx_synth.c: 162 matched in C, 2 still asm, 0 not matching` / `OBJECT MATCH`.

## Worker E: mesh_objects, textured_effect_npcs, effect_objects, controller_si_polling and four mission_overlay files

### Replace items

| File:line | Function | What it was | Outcome | What was tried / what matched |
|---|---|---|---|---|
| src/main/mesh_objects.c:722,726,732,757 | rebuildMeshInstanceNodesInline | 4 do/while(0) nests, 10 levels, regalloc weights | **kept with comment** ("Matching trick, no legitimate form found yet") | No-nest forms, scores setMesh/addNpc/selectMesh: plain nested for + inner do/while 21/21/21 (loop.c reduces &m->unk08 in the inner loop; count loses v1); goto inner + for outer 23/23/23; goto + do/while outer 23/34/23; while outer 32; m as n + count 32. The goto inner loop is required (target's giv belongs to the outer loop). About 20 min; permuter not run (three callers must agree). |
| src/main/textured_effect_npcs.c:2509 | npcShieldGeneratorUpdate | 2-deep nest in the debris loop | **replaced** | Plain `for (i = 0; i < n; i++)` with the statements written out matches. The nest predates the fabsfAsm fix. |
| src/main/textured_effect_npcs.c:2807 | npcSpawnInitTimedEffect | `if ((s32)ctx > 0)` identical arms | **replaced** by `if (ctx != NULL)` (identical arms kept, TODO(revisit)) | `ctx == NULL` and `ctx` also match; `obj`/`data` tests score 7-9. No if: 35; do/while(0): 36; NULL check on the stores only (real branch): 4. |
| src/main/effect_objects.c:2433 | destroyEffectObjectAndAssets | `if ((s32)item2 > 0)` identical arms | **replaced** by `if (item2 != NULL)` (identical arms + depth-1 do/while kept, TODO(revisit)) | Without the do/while, or plain statements: 12 (item2/index swap v1/a0). Also 12: a `type` local, flags load moved, `item` reused for both lookups. Real NULL check: 21. |
| src/main/controller_si_polling.c:196 | serviceRumblePakMotors | empty `do { } while (0);` after osMotorStop | **replaced by a statement macro** `STOP_RUMBLE_MOTOR(pfs)` = `do { osMotorStop(pfs); } while (0)` | Honest caveat: the macro's loop notes are still what match (without any do/while loop.c hoists 4 and &gSIEventMesgQueue, two more s-regs). It is now the standard macro-wrapper shape, not an empty loop; the comment says so. Owner may still class it as a barrier. |
| src/mission_overlay/npc_actor_helpers.c:582 | resolveNpcAttachmentPos | empty `do {} while (0);` | **replaced** | `fabsfAsm(angle)` (approved helper, already in the file) in place of `fabsf(angle)`: the 0.1f literal then loads after abs.s. |
| src/mission_overlay/player_craft_physics.c:281 | populateCutsceneSubtitleTextIds | `do {why = var_v1;} while(0); // Permuter magic` | **replaced** | `for (i = 0; i < 14; i++) D[i] = 0;` matches: gcc 2.8.1 loop reversal gives the count-down bgez loop. Count-down sources (for/while/do, pointer, inline, copies) all score 4. Unused `why`/`temp` removed. |
| src/mission_overlay/player_craft_physics.c:803 | loadPlayerStartPosition | `*(volatile f32 *)&item->margin` | **replaced** | `item->margin` read at all four uses, no `margin` local. Other orders of a local scored 2-23. |
| src/mission_overlay/npc_at_st.c:1235,1243 | updatePlayerAtStBehavior | `volatile f32 *row` + volatile sx read | **replaced** | Plain `stick = D[pad][1]; sx = D[pad][0];` matches in either order; the existing owner-approved dead `if (sx < 0.0f) k = sx;` keeps the dead sx load. Its comment updated. |
| src/mission_overlay/hud_and_pause_menu.c:84,129,130 | updateHudHealthIndicator | local named `permuter` (and `magic`) | **replaced** | Renamed `flashPhase` / `flashPulse`. |

### Justify rows (comments)

| File:line | Function | Outcome |
|---|---|---|
| hud_and_pause_menu.c:809 | evalPauseMenuInputMode | "!! NOTE !!" rewritten: says what the modern-asn64 fix was (commit 05c9860). |
| hud_and_pause_menu.c:1771 | probeNumberedAssetFilename | comment already present, no change. |
| controller_si_polling.c:14 | bss_padding | comment added (unreferenced 4 bytes at 0x8010FF6C, keeps later addresses). |
| controller_si_polling.c:18-20 | volatile flags | comment added: 0x741 set/cleared by siServiceThread and busy-waited by waitForSerialIdle, 0x742 bus-held flag; 0x740 has no proven cross-thread access (said so). |
| effect_objects.c:1328/1329 | computeBootConfigScaledVec4 | comment reworded (block boundary keeps the t1[0] reload below the stores; permuter find, no plain order found). |
| effect_objects.c:1389, 1682, 2432 | - | comments already present, no change. |
| effect_objects.c:2038 | spawnScatteredDebrisParticles | TODO(revisit) added to the three identical arms. |
| effect_objects.c:2427 | destroyEffectObjectAndAssets | TODO(revisit) added (see above). |
| mesh_objects.c:720/724, 740 | rebuildMeshInstanceNodesInline | covered by the new "Matching trick" block comment and the existing inline comments. |
| mesh_objects.c:1590 | applyFlagsToMeshdef1List | frustration comment made neutral. |
| textured_effect_npcs.c:545, 1456 | - | comments already present. |
| textured_effect_npcs.c:2778/2781 | npcSpawnInitTimedEffect | TODO(revisit) added. |
| npc_actor_helpers.c:140 | func_mission_overlay_800EFDE0 | inline reason comment already on :141. |
| npc_actor_helpers.c:162/172 | func_mission_overlay_800EFDE0 | comment added: cases 7-10 set flags and fall through into 0-3 (not duplicates). |
| npc_at_st.c:1583, 1722 | - | TODO(revisit) marker already on the line above. |
| player_craft_physics.c:281, 802 | - | resolved by the replacements. |

### Proposed edits outside my files

- `docs/matching/WORKER_BRIEF.md` ("Memory, aliasing and volatile"): the bullet "Target loads a field twice where yours
  reuses the first load (CSE): read one of them through a volatile cast ... (loadPlayerStartPosition ...)" is now
  wrong for its own example. Replace its first sentence with: "Target loads a field twice where yours reuses the
  first load: read the field at each use instead of caching it in a local; a store to a global in between makes gcc
  reload it (loadPlayerStartPosition, mission_overlay/player_craft_physics: no volatile needed)." Keep the
  updateSplineCraftTransform half.
- No header, reloc, symbol or Makefile change needed.

### Final check_func.py lines

- src/main/mesh_objects.c: 36 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/textured_effect_npcs.c: 23 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/effect_objects.c: 35 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/controller_si_polling.c: 16 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/mission_overlay/npc_actor_helpers.c: 49 matched in C, 0 still asm, 0 not matching / OBJECT MATCH
- src/mission_overlay/player_craft_physics.c: 28 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/mission_overlay/npc_at_st.c: 13 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/mission_overlay/hud_and_pause_menu.c: 13 matched in C, 1 still asm, 0 not matching / OBJECT MATCH

### Reusable lessons

1. A count-down `bgez` loop with a decrementing address giv can be gcc 2.8.1 loop reversal of a plain count-up
   `for (i = 0; i < N; i++) a[i] = 0;`. Try the count-up form before any barrier (populateCutsceneSubtitleTextIds).
2. Target loads a field twice: read it at every use instead of through a local (loadPlayerStartPosition); volatile
   was never needed.
3. Identical-arm ifs: the test is deleted with the cross-jumped branch, so any side-effect-free test of the same
   register gives the same code. Write a real NULL check (`p != NULL`), not `(s32)p > 0`.
4. Re-test old barriers after later fixes: the npcShieldGeneratorUpdate nest and the updatePlayerAtStBehavior
   volatile reads were both unneeded once fabsfAsm / the approved dead branch were in place.
5. An empty barrier that keeps a literal load below an `abs.s` is the `fabsfAsm` helper's job (resolveNpcAttachmentPos).
