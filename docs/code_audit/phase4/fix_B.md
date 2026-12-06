# Worker B: trick cleanup (phase 4, step 5), 2026-12-06

Files: craft_npc_spawning.c, voice_pool.c, npc_cues_emitters.c, speech_playback.c, debris_npcs.c.
No header, Makefile, yaml, symbol or reloc file was edited. Line numbers are from the inventory (before edits).

## Items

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
| npc_cues_emitters.c:781 | sprayEffectEmitterNpcHandler | alias `D_main_bss_80139568` as u16[] | replaced | `((struct { u16 v; } *)&D_main_bss_80139568)->v` (cast at the use, the accepted form from the depth brief). Plain scalar: score 15 (load hoisted above the state stores). `D_main_bss_80139560[4]`: identical code, relocation name only (`D_main_bss_80139560+0x8`) |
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

## Proposed edits for other files (orchestrator)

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

## Final check_func lines

- src/main/craft_npc_spawning.c: 17 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/voice_pool.c: 19 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/npc_cues_emitters.c: 13 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/speech_playback.c: 20 matched in C, 0 still asm, 0 not matching / OBJECT MATCH
- src/main/debris_npcs.c: 21 matched in C, 1 still asm, 0 not matching / OBJECT MATCH

## Reusable lessons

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
