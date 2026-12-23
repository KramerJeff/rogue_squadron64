# Work log

The record of what was done in this project, pass by pass and wave by wave, from the port pass of 2026-11-28 to the
second code audit and the file renames of 2026-12-06: what matched, at which commit and score, what was tried and
failed, the owner's decisions and the lessons each wave taught. Entries are in order and are not updated after the
fact; a later entry records how an open item was settled. Until 2026-12-06 this file was `docs/BRANCH_SUMMARY.md`.

For the current state read the [README](../README.md) (progress, setup, architecture) and the
[roadmap](ROADMAP.md). Open problems in the code are in [`code_audit/ISSUES.md`](code_audit/ISSUES.md); per-file
detail (structs, what was tried) is in [`matching/reports/`](matching/reports/).

**The gate.** Unless an entry says otherwise, every wave ended with the same gate: a build whose ROM sha1 is
`ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, `check_func.py --snapshot` to refresh `build/ref`, and `check_all.sh`
with 0 failing (159 files until the hasm move of 2026-12-04, 157 after). "Gate: `abc1234`" names the commit it ran
after. Every commit was made with the hash matching.

File names below are the descriptive names of 2026-12-06; commits made before then name the ROM-offset file. The
[last section](#file-renames-2026-12-06) maps each name back.

The breadth and depth worker briefs and hand-offs that entries mention (`docs/breadth_pass/`, `docs/depth_pass/`)
were merged on 2026-12-06 into [`matching/WORKER_BRIEF.md`](matching/WORKER_BRIEF.md) and
[`matching/HANDOFF.md`](matching/HANDOFF.md); the per-file reports moved to `matching/reports/`.

## Contents

- [Port pass from the build-check fork](#port-pass-from-the-build-check-fork-2026-11-28) (2026-11-28)
- [Roadmap phases 1-3, first run](#roadmap-phases-1-3-first-run-2026-11-29) (2026-11-29): audit fixes, breadth, first depth
- [Drain pass 2](#drain-pass-2-2026-11-29) (2026-11-29): the queued relocation and symbol fixes
- [Phase 3 stage 1: permuter batch](#phase-3-stage-1-permuter-batch-2026-11-29) (2026-11-29)
- [Phase 1f: B6 and B8](#phase-1f-b6-and-b8-2026-11-29) (2026-11-29)
- [Depth wave 1](#depth-wave-1-2026-11-29) (2026-11-29)
- [Phase 1f leftover and depth wave 2](#phase-1f-leftover-and-depth-wave-2-2026-11-30) (2026-11-30)
- [Depth wave 3](#depth-wave-3-2026-11-30) (2026-11-30)
- [Depth wave 4: first giants](#depth-wave-4-first-giants-2026-11-30) (2026-11-30)
- [Depth wave 5: giants](#depth-wave-5-giants-2026-11-30) (2026-11-30), and the header fixes after it
- [Depth wave 6: giants](#depth-wave-6-giants-2026-11-30) (2026-11-30)
- [Depth wave 7: giants with fork leads](#depth-wave-7-giants-with-fork-leads-2026-11-30) (2026-11-30)
- [Depth wave 8: giants](#depth-wave-8-giants-2026-11-30) (2026-11-30)
- [Depth waves 9 and 10: giants](#depth-waves-9-and-10-giants-2026-11-30) (2026-11-30)
- [Depth wave 11: giants](#depth-wave-11-giants-2026-11-30) (2026-11-30)
- [Depth wave 12](#depth-wave-12-2026-12-01) (2026-12-01), with totals for waves 6-12
- [Reloc drain and permuter batches](#reloc-drain-and-permuter-batches-2026-12-01) (2026-12-01)
- [Original-game bugs reproduced](#original-game-bugs-reproduced-2026-12-01) (2026-12-01)
- [Depth wave 13](#depth-wave-13-2026-12-0203) (2026-12-02/03)
- [Depth wave 14](#depth-wave-14-2026-12-03) (2026-12-03): read the RTL dumps first
- [Depth wave 15](#depth-wave-15-2026-12-03) (2026-12-03): port the fork's version first
- [Depth wave 16](#depth-wave-16-2026-12-03) (2026-12-03)
- [Depth wave 17](#depth-wave-17-2026-12-03) (2026-12-03)
- [Depth waves 18 and 19](#depth-waves-18-and-19-2026-12-03) (2026-12-03): `spawnNpcBurstAlongSegment`
- [Depth wave 20](#depth-wave-20-2026-12-03) (2026-12-03)
- [Owner decisions applied](#owner-decisions-applied-2026-12-04) (2026-12-04)
- [MusyX wave](#musyx-wave-2026-12-04) (2026-12-04)
- [Last-four pass](#last-four-pass-2026-12-06) (2026-12-06)
- [Second code audit, roadmap phase 4](#second-code-audit-roadmap-phase-4-2026-12-06) (2026-12-06)
- [Documentation consolidated](#documentation-consolidated-2026-12-06) (2026-12-06)
- [Declaration wave: high-class functions](#declaration-wave-high-class-functions-2026-12-06) (2026-12-06)
- [Declaration wave: high-class globals](#declaration-wave-high-class-globals-2026-12-06) (2026-12-06)
- [Shared structs for two globals](#shared-structs-for-two-globals-2026-12-06) (2026-12-06)
- [Declaration wave: medium class](#declaration-wave-medium-class-2026-12-06) (2026-12-06)
- [Declaration wave: low class](#declaration-wave-low-class-2026-12-06) (2026-12-06)
- [File renames](#file-renames-2026-12-06) (2026-12-06)
- [Thor port milestone 1: native compile](#thor-port-milestone-1-native-compile-2026-12-13) (2026-12-13)
- [Thor port: patches instead of shared edits](#thor-port-patches-instead-of-shared-edits-2026-12-13) (2026-12-13)
- [Thor port milestone 2a: headless boot](#thor-port-milestone-2a-headless-boot-2026-12-13) (2026-12-13)
- [Thor port milestone 3a: input and menus](#thor-port-milestone-3a-input-and-menus-2026-12-17) (2026-12-17)
- [Thor port milestone 3b: the demo mission draws](#thor-port-milestone-3b-the-demo-mission-draws-2026-12-18) (2026-12-18)
- [Thor port milestone 3: level 0 by hand and every level loads](#thor-port-milestone-3-level-0-by-hand-and-every-level-loads-2026-12-19) (2026-12-19)
- [Thor port milestone 6: both screens](#thor-port-milestone-6-both-screens-2026-12-20) (2026-12-20)
- [Native port moved to its own repository](#native-port-moved-to-its-own-repository-2026-12-20) (2026-12-20)
- [Simplification pass](#simplification-pass-2026-12-23) (2026-12-23)

## Port pass from the build-check fork (2026-11-28)

Another fork had C for many functions that were still `INCLUDE_ASM` here. The port pass brought that C over, one
file at a time, and kept only what matched in **this** build. Branch `port-build-check-matches` (the trial, PR #4),
then the tier A waves on `claude/rogue-squadron-port-handoff-e078ab` (PRs #5 and #6, merged at `334e87d`, where the
roadmap run branched).

**Source.** `https://github.com/MikeSemicolonD/rogue_squadron64`, branch `build-check`, commit
`b470215ddbbe09f340b8ffd7eed8247472acbe56` (2026-10-19), cloned outside the repo
(`git clone -c core.autocrlf=false -b build-check <url> <dir>`, later kept at WSL `~/rs64_work/build-check-fork`).
Only its source was read: its `Makefile`, scripts and `tools/modern-asn64.py` differ from ours and were never run or
copied. Its branch was not built or verified by us, so its C is a lead, not a proven match. Commit messages name the
fork and branch.

**Tiers.** A text scan of each fork function body, plus the names it uses, sorted the 521 functions then still in
assembly here (the scan could be wrong, and it does not see non-asm tricks such as unset-variable reads, duplicated
`case` bodies or pointless branches):

| Tier | What the fork's version contains | Functions | Instructions | Action |
|---|---|---|---|---|
| A | No asm, or only `sqrt.s` / `abs.s` helpers | 238 | 40768 | port first |
| B | Symbol aliases (`__asm__("name")`), none of the tier C tricks | 168 | 57816 | replace each alias with a real declaration, cast or header fix |
| C | Barriers, register pins or hand-written instructions | 48 | 15317 | never copy; use the control flow, types and locals as a draft start |
| D | Still asm there, or no definition found by name | 67 | 50339 | nothing to port |

**Trial.** 12 of the smallest tier A candidates (10 to 51 instructions); 11 matched and the full ROM matched
afterwards. Six needed little change. The sample was small and deliberately easy.

| Function | What it took |
|---|---|
| `setCraftAnimationSlotParams` | Nothing |
| `getUsableRdramSize` | Dropped the fork's file-level `.byte` rodata block; ours already had those bytes |
| `consumeVoiceSamples` | The fork's version reads unset locals; replaced with a permuter-found form that does not |
| `beginCameraViewTransition` | Two of the fork's local typedefs |
| `parseDatSpawnPositions` | One extern |
| `floatMatrixToFixed` | One of the fork's typedefs |
| `setPoolEntryPhase` | The fork's local struct differs from ours: mapped the field by **offset**, not by name |
| `initPiDmaWorker` | `volatile` on `D_main_bss_801126B8` (changed the delay slot) |
| `resetCraftAnimationStateForSlot` | Removed an `INCLUDE_RODATA` line, emitted the padding word as a `const u32` |
| `saveServiceWorker` | `gGameSettings+0x2C` is a `u8` (header fixed); `(u8)` cast on a call result |
| `vec3NormalizeInto` | Header return type fixed to `f32`; the fork's `SQRTF_PURE` replaced by `sqrtfAsm` |
| `loadShieldPalette` | **No match** under any of 12 compiler settings. Target keeps `%hi` in `s0`; cause unknown |

**Outcome.** Tier A was then ported file by file in worker waves on 2026-11-28 (one file per worker, under the
breadth hand-off's rules); the commits name the fork. Tier B was never run as a pass of its
own: from depth wave 6 on, the fork's version became the first lead for every giant and draft, and "port the fork's
version first" was the lesson of [depth wave 15](#depth-wave-15-2026-12-03). The per-function tier lists and the
`candidates.csv` snapshot were dropped once only 3 functions were left in assembly.

**How a port was done, and the lessons:**
- The fork's definition is often under a **stand-in name** bound with an alias, `void xImpl(...) __asm__("realName");`
  followed by the body of `xImpl`. Search its file for `"realName"`. A search by name misses renamed functions
  (`spawnCutsceneDebrisField` is `dfImpl` there), so a name search that finds nothing means "not found by name", not
  "no C in the fork".
- Bring along what the body needs from above it (typedefs, externs, prototypes, `static inline` helpers), but keep
  our names, prototypes and struct types; translate the fork's struct accesses **by offset**, not by field name.
- Common first fixes: a `.rodata` size problem means deleting the `INCLUDE_RODATA` line the compiler now emits (keep
  padding words as `const`); a wrong load or store width, or a stray `andi 0xff`, means a field or return type
  differs; a delay slot filled differently points at the fork's `volatile` qualifiers; a conflicting declaration may
  be a wrong header.
- Replace `SQRTF*` / `FABSF*` macros with `sqrtfAsm` / `fabsfAsm` and recheck: `volatile` or not changes scheduling.
- The quality bar: no inline asm beyond the helpers (no `__asm__("name")` aliases, empty `asm` barriers, register
  pins, `.word` instructions or file-level asm defining data); a match that needs undefined behaviour is reworked or
  flagged for the owner; no renames. A port that does not match goes back to `INCLUDE_ASM`, with the fork's version
  as a draft only if it scores better than the draft already there.
- Where the fork compiled a file with other settings (`display_list_builder`, `voice_decode`, `musyx_synth`), our
  file's compiler stays: never change a file's compiler for one function.

## Roadmap phases 1-3, first run (2026-11-29)

Work done unattended on branch `claude/roadmap-phase1`, following the [roadmap](ROADMAP.md). Branched from
`origin/master` at `334e87d`; merged as PR #7.

Owner decisions taken at the start (2026-11-29): the non-volatile `sqrt.s` helper was not approved, so
`normalize_vector`, `buildOrientedFaceGeometry` and `transformLimbStrideAnchorsLocal` stayed drafts (reversed on
2026-12-04, see [Owner decisions applied](#owner-decisions-applied-2026-12-04)); new matches that need a legal-C codegen
trick are committed with a comment.

### Phase 1: audit fixes

| Item | Result | Commit |
|---|---|---|
| C11, C6, C8, B5 | Fixed, still matching | `d194d35` |
| U1, U2 | Not reachable (traced in asm); moved to `ISSUES.md` section 8 | `d95641f` |
| C4 | Fixed (comma expression sequences the reads) | `e50b62e` |
| C10 | Matches the original exactly (no-op branch emits nothing); section 8 | `e50b62e` |
| C5 | Fixed | `b9850ee` |
| U4, U5, U6 | Not reachable with game data; section 8 | `b9850ee` |
| B9 | Fixed locally in `player_craft_physics.c` with a vector view; header retype still open (see below) | `b9850ee` |
| C3 | Fixed (real float types on both sides) | `bd2360a`, `cb08815` |
| C7, C9 | Fixed; also matched `soundMacroOpGosubRandomLoop` | `4aa8e1c` |
| B2, B3, B4, B7 | Fixed, still matching (B4 uses an integer address, noted in section 7) | `cb08815` |
| B1 | Fixed with a union in `include/hob.h` | `35ed7fa` |
| U3, U7 | Real in the original; moved to `INCLUDE_ASM` with corrected drafts (scores 2, 3). Function count -2 | `35ed7fa` |
| C1, C2 | Fixed | `ba5c7f1` |
| P1-P7 | Investigated read-only; safe items to section 8, five new open items (P2a, P3b, P5c, P6b, P9) | `ce6fdb6` |
| C12, C13, 1c | Done by the header worker: one prototype per symbol in its owning header, local copies removed, four conflicting globals typed; new headers `explosion_effects.h`, `terrain_sampling.h`, `menu_voice_lines.h`, `dat_event_triggers.h`, `slot_action_dispatch.h`. 124 files | `349a37a` |
| P7 tidy-up | `arg0 + 5` instead of `arg0[5]` | `192a8a1` |

B4 (`spawnOrientedEffectWithEasedSpin`, `craft_select_menus.c`) matches only by forming the base address as a `u32`.
It is legal C but assumes 32-bit pointers; integer address arithmetic later became one of the accepted trick classes
(wave 6).

Left in `// AUDIT:` form by 1c (each keeps a cast that reproduces what the original passes): `craft_select_menus.c`
`initCraftSelectScreen` calling `initPlayerSlotAnimationChannelFull`; `song_slots_cues.c` `preloadSceneReferencedSongs`
calling `parseLoadedSndSection`; four old declarations of `D_main_bss_80139574` (needs that symbol dropped from the
symbol files, see below).

### Phase 2: breadth (Sonnet workers)

| File | Result | Commit |
|---|---|---|
| `main/94A80.c` | 0: all nine functions are hand-written MusyX assembly | `2612b15` |
| `main/level_config.c`, `080E0.c`, `controller_input.c` | 0 matched, 2 drafts; 3 + 2 functions hand-written assembly | `f50204e` |
| `main/render_mode_profiler.c` | 2 matched, 1 draft (score 2, see below) | `ef7e8cd` |
| `main/boot_threads.c` | 1 matched, 4 drafts | `96d43e8` |
| `main/npc_slots.c` | draft reshaped (score 11) | `a14c8ac` |
| `main/save_eeprom_pak.c` | 4 matched, 4 drafts | `7fb6629` |
| `menu_overlay/menu_init_and_unlocks.c`, `main/main_game_loop.c` | 1 matched, drafts for `menuOverlayInit` (65) and `mainGameLoop` (46) | `f3fcb3c`, `34651b7` |
| `mission_overlay/player_falcon.c` | 2 matched, 1 draft | `51216f4` |
| `main/grid_cell_cache.c`, `mission_overlay/objective_tracking.c`, `vector_angle_helpers.c` | 2 matched, 3 drafts | `0da7aff`..`b2643f7` |
| `menu_overlay/menu_screens.c` | 4 matched, 5 drafts | `0f5d997` |
| `main/effect_objects.c` | 4 matched, 3 drafts | `3b44497` |
| `mission_overlay/player_snow_speeder.c` | 4 matched (after the `gPlayers + 4` fix) | `a8a9364` |
| `mission_overlay/player_vwing.c`, `player_naboo_starfighter.c` | 1 + 3 matched (after the `gPlayers + 4` fix: they were instruction-identical, differing only because `D_main_bss_80137DBC` is `gPlayers + 4`) | `20d7884`, `9f641a4` |

Found: `main/94A80.c`, `main/080E0.c` and three functions of `main/level_config.c` are hand-written assembly, not
compiler output (made `hasm` segments on 2026-12-04). `u64DivU64` at 0x800074E0 is libgcc's `__udivdi3`; renaming the
symbol lets `emitProfilerBarSegment` (score 2) match, which CLAUDE.md forbids in a matching change (renamed on
2026-12-04).

**Policy applied:** `saveLoadDispatcher` and `loadOrSaveEepromRecord` (save_eeprom_pak) leave `result` unset exactly as the
original, on a switch default no caller reaches (all pass mode 1 or 2), the same judgement as U6.

### Phase 3: depth (Opus workers)

| File | Result | Commit |
|---|---|---|
| `cinematic_overlay/cutscene_player.c` | 4 matched (incl. `npcIncomingMissileUpdate`, new), `cinematicLoopBody` draft 20; P6 tidy-up | `4dba0c9` |
| `main/musyx_synth.c` | 4 matched, three drafts improved (`allocateSynthVoice` 102 -> 20) | `825002e` |
| `main/explosion_effects.c` | 2 matched (`npcWakeUpdate`, `npcWaterSprayUpdate`), drafts at 1 and 8 | `55782bb` |
| `main/math_vec_trig.c` | 0 matched; drafts improved / added | `9c14d31` |
| `mission_overlay/npc_at_st.c` | 1 matched, `updatePlayerAtStBehavior` draft at 2 | `b0419b5` |
| `main/textured_effect_npcs.c` | 2 matched, vacuum debris draft 107 -> 4 | `0b73351` |
| `main/sky_and_walker_effects.c` | 2 matched, 2 drafts | `6608fab` |
| `mission_overlay/player_awing.c` | 4 matched (after the `gPlayers + 4` fix) | `3c3b303` |
| `menu_overlay/model_viewer.c` | 1 matched, 2 drafts | `247103f` |
| `reloc_addrs.txt` | 125 lines naming `D_main_bss_80137DBC` as `gPlayers+0x4` | `e357c02` |

The sqrt helper: declining the non-volatile `sqrt.s` helper also blocked `convertMat3x4ToQuat` (score 2) and
`quatFromAxisAngleSafe` (15) in `math_vec_trig.c`: the original's `sqrt.s` was not scheduled by the compiler, which only an
asm helper reproduces. Five drafts depended on it until the owner approved `sqrtfAsmMovable` on 2026-12-04.

**Codegen tricks accepted under the owner's policy** (legal C, each commented in the source):
- nested `do { } while (0)` blocks: `findActiveVoiceByKeyPair` (musyx_synth, six of them), `initSceneForMission` (cutscene_player),
  `spawnDatDrivenAudioVisualEmitters` (textured_effect_npcs);
- shared code written out in each branch so the jump pass merges it: `spawnDatDrivenAudioVisualEmitters`,
  `npcQuatOrientedMultiPhaseUpdate` (textured_effect_npcs), `updateEngineThrustEffect` (player_awing);
- ten per-field views of one bss record: `resetChannelStateRecord` (musyx_synth); goes away if those symbols are dropped;
- unreferenced locals to size the frame: `updateWalkerParticlePositions` (sky_and_walker_effects), `setNewAndPreviousButtonsPressed`
  draft (controller_input).

The owner stopped the run after the gate at `3c3b303`. Left for later: the drain-point fixes (handed to one worker,
stopped before it changed anything; done in the second run and drain pass 2 below), phase 1f (B6, B8), the B9 header
retype, P8, and more of phase 3.

### Second run (owner asked to continue the loop)

The owner stopped the second run after the gate at `3ea7cbe`. Seven workers were stopped mid-task. `effect_objects`
matched and was committed; the other six files (`cutscene_player`, `save_eeprom_pak`, `npc_slots`, `grid_cell_cache`,
`menu_screens`, `player_falcon`) were mid-experiment (`OBJECT DIFFERS`), so their edits are parked on branch
`claude/roadmap-phase1-wip` (pushed, not matching, reference only).

The relocation, symbol and header fixes this run found were queued and are all done in
[drain pass 2](#drain-pass-2-2026-11-29).

Two matches that only work by reading a variable left unset, as the original does, were held as drafts:
`computeNamedAttachPointTransform` (mesh_objects, score 2: only `i & 1` is used, so the value does not matter) and
`emitEffectParticlesAlongPath` (cinematic_camera, score 8: unset only if every point is 1000+ away and `maxDist >= 1000`;
the only caller passes 3.2f). Both matched under the [2026-12-01 decision](#original-game-bugs-reproduced-2026-12-01)
to reproduce original-game bugs. `tickHangarDisplayItemAnimations` (`mission_overlay/hangar_display_npc.c`) was
committed matching under the `saveLoadDispatcher` rule: it leaves `color` unset when an item name's sixth character is
not `r`, `g` or `w`, exactly as the original (no default case); the data has not been checked.

| Item | Result | Commit |
|---|---|---|
| `mission_overlay/npc_wingman` | 5 matched; file fully in C | `786c5e2` |
| `mission_overlay/player_ywing` | 4 matched (Y-wing); `spawnTexturedExplosionBurst` draft score 1 (reloc-blocked) | `5e2b87c` |
| `mission_overlay/player_vwing` | 3 matched (V-wing); `updateVwingEngineEffect` draft 9 | `0966648` |
| `main/display_list_builder` | 2 matched; `submitGfxFrame` draft 6 (reloc-blocked, instructions identical), 2 new drafts | `b173a64` |
| `main/effect_objects` | 2 matched; four drafts improved (two at score 2, reloc-blocked) | `3ea7cbe` |
| `main/random_effect_npcs`, `mission_overlay/object_context_pool`, `player_tie_interceptor` | 2 matched each | `76c956e`, `7271ba5`, `939549c` |
| `player_xwing`, `player_t16`, `hangar_display_npc`, `resource_tracking`, `terrain_sampling`, `npc_at_st` | 1 matched each, plus drafts | `8d0d689`, `8774077`, `ba9b0dc`, `3965866`, `ca5df41`, `e46eb98` |
| Drafts only | `npc_at_pt`, `npc_spawn_groups`, `dat_event_triggers`, `cinematic_camera`, `shield_ripple_npcs`; improved `playWeaponFireSound` 193→52, `computeT16Transform` 121→28 | various |
| Drain pass (from the drain brief, now the drain template in `matching/HANDOFF.md`, every item with exact prototypes and ROM offsets) | `D_main_bss_80139574` → `D_main_bss_80139560[10]` (73 relocs; the explosion_effects `__asm__` alias and all four AUDIT sites gone); `D_main_bss_801163DC..F8` → `D_main_bss_801163D8[n]` (52); `D_main_bss_80140A17..95` → `D_main_bss_80140A10 + n` (20; `resetChannelStateRecord`'s ten field views gone); draft relocs for `menuOverlayInit`, `mainGameLoop`, `runModelViewerLoop`; a dozen header prototypes fixed and local copies deleted; C14 fixed (`initPlayerSlotAnimationChannelFull` is `(u16, s8, u16, s16, s16, u8, f32)`, both casts dropped). No draft became a match; scores improved (menuOverlayInit 65→50, mainGameLoop 46→35, partitionFramebufferMemory 56→37). 58 files | see `git log` |

## Drain pass 2 (2026-11-29)

Branch `claude/roadmap-drain-2`, from `origin/master` at `62c2605`. Every item the second run queued, done by the
orchestrator alone (no workers).

| Item | Result | Commit |
|---|---|---|
| `0xB8B98` HI16 `D_main_bss_80138D18` | `spawnTexturedExplosionBurst` (player_ywing) matches | `f43c30d` |
| Six `D_main_bss_801142C2` lines at `0xD27C..0xD2C8` | `submitGfxFrame` (display_list_builder) matches; 14 `INCLUDE_RODATA` lines deleted | `8c07245` |
| `D_main_bss_80138458` = `D_main_bss_80138268 + 0x1F0` (also `80138740` = `+ 0x4D8`) | `resetEffectObjectVecQuads` (effect_objects) matches; `activateSceneNodeAndAudioListener` stays at score 2 (an `addu` order, not the reloc) | `c7ae5e6` |
| `0x69AD4` LO16 `D_main_bss_80136DC0` | Done; `sampleTerrainAtNpcPosition` 393 -> 392 (the rest is code, stays a draft) | `ad68224` |
| `D_main_bss_80130B63` = `gGameSettings + 0x23` | 32 reloc lines; all ten C readers use `gGameSettings.unk23`, the extern and random_effect_npcs's `ExpansionFlagView` cast are gone; npc_at_st's `extern u32 gGameSettings[]` view replaced by `unlockAndSettingsFlags[0]` | `ad68224` |
| `func_mission_overlay_800E9B10` | Was spimdisasm's split, not a symbol-file entry: fixed with `size:0x114` on `initObjectAnimAndDetail`; tail `INCLUDE_ASM` removed. splat now writes one line to `undefined_funcs_auto.txt`, committed so a split leaves the tree clean | `ad68224` |
| `parseDatSpawnPositions(u8 *, s32)` | Header and definition; dat_event_triggers draft's cast dropped | `ad68224` |

Gate: `ad68224`.

## Phase 3 stage 1: permuter batch (2026-11-29)

`permute_drafts.py --time 600 --parallel 6 -j 2` over 63 drafts. Skipped: the 15 drafts the depth hand-off already
permuted, the six that correct original-game bugs, the three that read unset values, the four that need the
declined `sqrt.s` helper, three blocked outside the code, the four giants, and nine with earlier permuter runs.
Results: 4 reached score 0, 46 improved, 7 unchanged, 6 found nothing better than the draft. Then a seeded pass
(`--seed --time 1200`) over the 12 improved drafts closest to 0.

| Function | Result | Commit |
|---|---|---|
| `partitionFramebufferMemory` (boot_threads) | matches: a named temp for `0x100000` | `e6b2c6b` |
| `copySaveUnk08` (save_eeprom_pak) | matches: `do { memcpy(...); } while (0)` | `1412574` |
| `runMenuContentStateMachine` (menu_overlay/menu_screens) | matches: `u16 key`; the permuter's two alias temps were not needed | `30276e6` |
| `dispatchOverlaySetupByParentAssetName` (resource_tracking) | **not taken**: score 0 only by reading `i` before it is set (UB). Every legal variant stays at 7; noted in the draft | `cba2a0a` |
| `applyLevelScreenAndCameraSettings` (level_config, seeded) | matches. The permuter's 0 dropped one store on one path (it does not score jump targets); the store written in both branches keeps the behaviour and matches | `21d4170` |
| `setupWalkerSpriteTileQuad` (sky_and_walker_effects) | draft 4 -> 2 (a matrix-pointer temp) | `56ccec0` |

Seeded pass, no other zeros: `popNpcSlotFromTail` 60 -> 15, `writeSaveDataBodyToEeprom` 75 -> 40, `initializeRadar`
250 -> 195, `parseDatEventTriggers` 210 -> 190, `claimSongSlotForCurrentHandle` 255 -> 215 (permuter units, 10 per
check_func point). Candidates are in `~/permuter_runs/<func>/` in WSL.

## Phase 1f: B6 and B8 (2026-11-29)

| Item | Result | Commit |
|---|---|---|
| B6 (display_list_builder) | One `struct FaceVtxLoad { Gfx *buf; u8 count; }` at `D_main_bss_8011A44C`; 58 reloc lines name `8011A450` as `+0x4`; the `__asm__` aliases and the `[-1]` macro are gone. `emitFaceDLCommands` went back to `INCLUDE_ASM` (draft score 17: the target reads the count through two different addresses, which only a second symbol gives) | `5fe2c97` |
| B8 (video_scheduler) | Real structs: `FbArbiter` at `D_main_bss_80128E98`, `SpSchedFlags` (volatile) at `8011A89B`, `PostSwapFlags` at `8011A8C8`, a `ViModeCopy` union at `80128C90`; `8011A862/864/865` as `D_main_bss_8011A860[]`. 46 reloc lines rename the arbiter in the asm. Every `__asm__` alias and cross-symbol pointer step in the file is gone; all 27 matches kept and `viRetraceHandlerThread` (was a score-2 draft) now matches. **Left:** `display_list_builder.c` still declares `8011A8C8/C9`, `89D/89E` and `EAA..EAF` as separate `u8` symbols (one an `__asm__` alias), so `D_main_bss_8011A8C8` had two types across files. **Done:** the structs are in `include/main/bss_801128E0.h` and display_list_builder uses them (see the display_list_builder report) | `246917f` |

Gate: `246917f`.

## Depth wave 1 (2026-11-29)

Phase 3 stage 2, four Opus workers. Started after B8 was committed, one worker per file group, sharing this checkout (no builds or splits while they
ran). Each file was checked with `check_func` (`OBJECT MATCH`) and its diff read before committing. Two struct-cast
views the workers used were replaced by real declarations (noted in the reports).

| File | Result | Commit |
|---|---|---|
| `menu_overlay/menu_screens.c` | 6 matched: `postLevelSaveInit`, `updateVwingTrailGeometry`, `readAccountForSelectionScreen`, `transformSceneMeshVertices`, `driveFalconAnimationKeyframes`, `animateMenuSceneTransform`. The menu light's two direction vectors are now fields of `UnkMenuObjColor` (was a cast to a second struct type) | `c8b87ef` |
| `main/effect_objects.c` | 4 matched: `activateSceneNodeAndAudioListener`, `computeBootConfigScaledVec4`, `buildEffectObjectWorldTransform` (new, 452 insns), `updateEffectObjectTransformPieces` (after two reloc lines naming `0x51CF4/8` `gPlayers+0x254`). `destroyEffectObjectAndAssets` stays at 12. `D_8010BDD8` is now `struct UnkStickXY[]` (was `f32[]` with a cast view) | `3afc983`, `8193495` |
| `main/npc_slots.c` | `popNpcSlotFromTail` matched | `68778ff` |
| `main/grid_cell_cache.c` | 3 matched: `clampGridCellLookup`, `allocAndInitGridCellArray`, `getGridCellValueAt`; new drafts `loadLevelTextureCache` (score 1, a loop.c giv) and `processGridCellByDistance` (66) | `d250793` |
| `mission_overlay/player_falcon.c` | `playerFalconInit` matched; new drafts `computeFalconFlightTransform` (3) and `playerFalconMainUpdate` (26) | `3c3f41c` |
| `mission_overlay/player_naboo_starfighter.c` | `triggerNabooEngineEffect` matched; new draft `buildNabooSubmodelTransform` (3) | `5f4311f` |

Leads the player_falcon worker found but did not test in other files: the `thr = ...; if (k < thr) k = thr;` construct
after the speed line may fix the saved-register numbering in the `computeT16Transform` (player_t16),
`computeTieInterceptorTransform` (player_tie_interceptor) and `playWeaponFireSound` (player_xwing) drafts, and writing the
`quatFromAxisAngleSafe` call in both arms of its branch (what matched `triggerNabooEngineEffect`) may fix
`playerXwingFireBlaster` (player_xwing).

Gate: `8193495`. The move of the video_scheduler structs to a shared header followed in the next entry.

## Phase 1f leftover and depth wave 2 (2026-11-30)

`fecf900` moved `FbArbiter`, `SpSchedFlags`, `PostSwapFlags` and `ViModeCopy` from `video_scheduler.c` to
`include/main/bss_801128E0.h` and converted `display_list_builder.c` to them (three `__asm__` aliases gone, 12 reloc lines for the
asm). Every match kept; `timeSnapshotFiller` needed a volatile same-type read of the arbiter. The
`buildAndRegisterDefaultMaterial` draft went 33 -> 41.

Then four Opus workers, 13 functions matched:

| File | Result | Commit |
|---|---|---|
| `menu_overlay/menu_screens.c` | 4 matched: `tickMenuSelectionActiveState`, `runMenuShipSelectScreen`, `runMenuModelViewerScreen`, `setupCraftPreviewModel`. Orchestrator cleanup: the `VWL` cast view of `D_menu_overlay_800CCC58` (missed in wave 1) replaced by its `dir1` field; `UnkVwingTrailObj` gained `Mat4x3 mat` at 0x28 | `9bef95d` |
| `mission_overlay/player_t16.c` | `computeT16Transform` | `7864083` |
| `mission_overlay/player_tie_interceptor.c` | `computeTieInterceptorTransform` | `f3c4a71` |
| `mission_overlay/player_xwing.c` | `playWeaponFireSound`, `playerXwingFireBlaster`; `XwFire` merged into `XwState`, the blaster buffer is `f32[4]` (was a byte struct cast to `f32 *`) | `6f626de` |
| `mission_overlay/npc_at_st.c` | `updatePlayerAtStBehavior`; `spawnScaledBootVec4Effect` 7 -> 6 | `5f26c69` |
| `mission_overlay/player_falcon.c` | `computeFalconFlightTransform`; `playerFalconMainUpdate` 26 -> 14 | `4765944` |
| `mission_overlay/player_naboo_starfighter.c` | `buildNabooSubmodelTransform` | `625ec0c` |
| `main/explosion_effects.c` | `randomParticleWithParentNpcHandler`, `npcPowerGeneratorHandleDestruction` | `927ba15` |
| `main/textured_effect_npcs.c` | no match; draft notes updated | `61b6e89` |

The trick behind most of the craft matches: sched1 gives top priority to an insn whose destination is set only
once, so writing a constant or load into a variable assigned more than once (`thr = state->one; tmp = 5.625f;
tmp *= thr;`) restores the target's order and registers. Details are in the player_t16 and player_falcon reports.

Gate: `625ec0c`.

## Depth wave 3 (2026-11-30)

Four Opus workers, 14 functions matched (counting the two the orchestrator enabled after symbol fixes):

| File | Result | Commit |
|---|---|---|
| `main/effect_objects.c` | `spawnScatteredDebrisParticles`, `updatePlayerVehicleByControlMode`, `updateEffectObjectOrientationQuat`; new draft `updateMultiNodeAudioListeners` (555, loop givs) | `370db3f` |
| `main/display_list_builder.c` | `renderLitTexturedMeshFaces`, `renderFlatMeshFaceGroup`, then `transformSceneLights` after `8010E8A8/AC` became `struct FaceBuckets` (26 reloc lines, `__asm__` alias gone); `heapFreeListDequeue` 41 -> 8. Orchestrator: three mesh-node views merged into one `SceneMeshNode`, two word/byte casts replaced by field reads | `297305f`, `39c2c88` |
| `main/song_sequencer.c` | `stepActiveSongTracks`, `startSongSequence` | `6d6ced5` |
| `main/musyx_synth.c` | `evaluateVoiceModulatorRecord`; `isAudioFaderRampActive` 10 -> 8 | `e7de4ff` |
| `menu_overlay/menu_screens.c` | `tickMenuSelectionEnterState`, `handleNabooFlightInput`, `postLevelStatScreen`, `allocT16EffectContext` (was 102), then `runMenuRandomBackdropScreen` after a `%lo` reloc line; new draft `updateMenuPerFrame` (18) | `71a4799`, `2c7e9ab` |

Header fixes: `samplePlayerAnimChannel` returns `f32` (the y offset; a caller uses it), `setMenuAnimGroupFrame` takes
`(f32, f32)`. Both had been called through function-pointer casts.

Still open: `renderLitTexturedMeshFaces` reads a fourth argument its only caller never passes (the original does the
same; the C keeps it K&R). In `sng.h`, `unkE78[0x10]` is two event pointers followed by per-channel program words, so
song_sequencer casts `&unkE78[2]` to `u32 *` (split after wave 5). `8011A8B4/8B8` look like one struct
(`buildAndRegisterDefaultMaterial` still uses three aliases in its draft).

Gate: `2c7e9ab`.

## Depth wave 4: first giants (2026-11-30)

Owner: "keep doing depth passes until I stop you", with a giant in the next pass. Four NPC message handlers over 800
instructions matched from no draft, each by one Opus worker in one to two hours, with no permuter result used. Each
report has the structs, what decided the match and timings; read `npc_debris_field.md` and `npc_ground_troops.md` before the next giant.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/npc_debris_field.c` | giant `npcDebrisFieldUpdate` (886); file all C | `1dc0dbf` |
| `mission_overlay/npc_ground_troops.c` | giant `npcGroundTroopUpdate` (1010) and `transformCraftAnchorsApplySubFx3`; file all C | `dab755e` |
| `mission_overlay/npc_water_craft.c` | giant `npcWaterCraftUpdate` (1055); file all C | `0b9eae9` |
| `main/textured_effect_npcs.c` | giant `npcWordDevastatorUpdate` (1129); 37 `INCLUDE_RODATA` lines gone | `29f4d05` |
| `main/save_eeprom_pak.c` | `initSaveData`; `writeSaveBodyToEeprom` 24 -> 13. Orchestrator: `SaveCopyHeader` gained `header`/`body` fields (byte offsets gone) | `e6c3f2a`, `3cc9ce5` |
| `cinematic_overlay/cutscene_player.c` | `cinematicLoopBody` | `077746b` |
| `main/terrain_sampling.c` | `sampleTerrainSurfaceAtWorldXz`, `sampleHmpTileHeightBicubic`; `sampleTerrainAtNpcPosition` 392 -> 55 | `99bf92e` |
| `mission_overlay/player_vwing.c` | `updateVwingEngineEffect` after the `player.h` fix below; file all C | `3e46bbd`, `c275a13` |
| `main/boot_threads.c` | `runVideoFrameTick` after naming `0x47490` as the linker symbol `main_bss_BSS_SIZE` | `1bbbaeb` |

Header and symbol fixes between waves:
- `player.h`: `inner_player_struct.unk250` is `struct PlayerMtx { f32 m[4][3]; }` and `unk280` a `Struct3f`.
  `effect_objects`'s `updateEffectObjectTransformPieces` keeps its byte-address form, with a comment, because the field form
  changes the base register.
- `game_config.h`: the video mode block is 10 bytes and the display block has a byte at 0x06 and a u16 at 0x08.
  `boot_threads`'s four view structs and its `#define` include workaround are gone, and so is `cutscene_player`'s byte view of
  `gBootConfig`.
- `registerTextureAnimSlot` takes `u8` slot arguments.
- `symbol_files/ignored_symbols.txt`: `0x47490` is `main_bss_BSS_SIZE`. `D_15B0`/`D_1B30`/`D_2EC0` equal the
  cinematic/mission/menu overlay BSS sizes, so they are probably the same kind of symbol.

**Decided (owner, 2026-11-30):** `writeSaveBodyToEeprom` and `writeSaveDataBodyToEeprom` (save_eeprom_pak) are enabled
with `result` left uninitialised, as in the original (unhandled pfs error codes leave it unset). Each carries a comment
that we believe this is how the original code worked. This is an owner-approved exception to the no-UB rule for these
two functions only.

Also open then: `inner_player_struct.object`'s type (`(u8 *)p->object + 0x28` in player_craft_physics/player_vwing/
npc_at_st/player_falcon), fixed after wave 5.

Gate: `1bbbaeb`.

## Depth wave 5: giants (2026-11-30)

Nine giants matched and one drafted, each by one Opus worker from no draft (one to four hours each). Every file below
except `npc_at_at` is now all C apart from its `fake_func_*` padding line.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/npc_at_st.c` | `npcAtStUpdate` (1155) | `bc7432e` |
| `mission_overlay/npc_at_pt.c` | `npcAtPtUpdate` (1257, rewritten from the score-457 u8 * draft); 46 `INCLUDE_RODATA` lines gone; `initObjectAnimAndDetail` 58 -> 3 | `d6eb607` |
| `mission_overlay/npc_turret.c` | `npcTurretUpdate` (1151), `spawnNpcDestructionEffect`, `updateNpcOrientationFromMotion` | `b507d9c` |
| `mission_overlay/npc_ground_transport.c` | `npcGroundTransportUpdate` (1243), `tickEnemyCraftWithDestruction` | `05bf1b5` |
| `mission_overlay/npc_shuttle.c` | `npcShuttleUpdate` (1420) | `4c4827e` |
| `mission_overlay/npc_train_car.c` | `npcTrainCarUpdate` (1543) | `e0b5a65` |
| `main/craft_npc_spawning.c` | `updateDestructionDebrisNpc` (851) | `254b1db` |
| `main/npc_cues_emitters.c` | `audioCueDispatcherNpcHandler` (1078) | `4a12602` |
| `main/object_collision.c` | `collideSegmentAgainstObjectNodes` (917, geometry); its three other functions retyped without byte offsets | `ae4d78c` |
| `main/debris_npcs.c` | `multiEventTemplateNpcHandler` (1007) | `83661b5` |
| `mission_overlay/npc_at_at.c` | **draft** `npcAtAtUpdate` (1536, score 25): matches once callers see `checkAndReturnByteFlagAsU8` returning int (see below) | `12bf87b` |

The tricks are in each file's report. The most reusable are stack-slot control (inline bodies and `({ ... })` blocks
free their slots, block arrays never do), two-arm branches that cross-jumping deletes, one variable per message for
values the target keeps in different registers, and RTL dumps (`cc1n64 -dS/-dg/-dl/-dscl`) to settle a question
in minutes.

The wave left a queue of shared-header changes, done straight after it (next section):
- `checkAndReturnByteFlagAsU8`: defined returning `u8` and matches that way, but its callers use the full register
  (the original callers saw an int declaration). Take the prototype out of `main/mesh_objects.h`, give callers a commented
  `s32` declaration, enable the AT-AT draft, and drop the `#define ..._hdr` include workarounds in `npc_at_st` and
  `npc_at_pt`.
- Refresh the `build/ref` split so `initObjectAnimAndDetail` (npc_at_pt, score 3) can be checked.
- Prototypes: `attachDebrisModelVariant` returns u8 (craft_npc_spawning.h); `spawnInheritedNpcVariantA/C` and
  `updateDestructionDebrisNpc`, `npcGroundTransportUpdate` need header prototypes; the object_collision collision functions need
  a shared header (effect_objects/npc_cues_emitters/craft_npc_spawning still declare old `u8 *` / `u32` parameter types).
- Type unification: the older functions in `npc_shuttle` (shuttle) and `npc_train_car` (train) still use partial or byte-offset
  views; `sng.h` `unkE78`; `inner_player_struct.object`; `8011A8B4/8B8` in display_list_builder.

Gate: `83661b5`.

### Header fixes after wave 5 (2026-11-30)

- `48d516f`: `checkAndReturnByteFlagAsU8` is no longer declared in `main/mesh_objects.h` (defined returning u8; the original
  callers used the whole return register). Each caller has a commented `s32` declaration, the `#define ..._hdr`
  include workarounds in `npc_at_st`/`npc_at_pt` are gone, and the giant **`npcAtAtUpdate` (1536) matches**.
- `attachDebrisModelVariant` returns `u8` (craft_npc_spawning.h); the `(u8)` cast at its call is gone.

Then the rest of the queue (owner: "do the rest"):

| Change | Commit |
|---|---|
| `spawnInheritedNpcVariantA/B/C` declared in `main/npc_slots.h` (u16 slot, pointer arguments); callers' local prototypes gone, the original-bug drafts keep their scores | `474d41f` |
| `main/dat_npc_setup.c`: the 25 registered NPC handlers prototyped with the handler signature; 31 `(npc_update)` casts gone | `ca17fb9` |
| New `include/main/object_collision.h` for the four segment collision functions and `SegmentSphereHit`; eight files drop conflicting local declarations | `27b9c91` |
| `initObjectAnimAndDetail` (npc_at_pt): scores 3 against the refreshed refs; note corrected | `f129a85` |
| `sng.h`: two inline `SongBank`s at 0x004 and `channelProgram[16]` at 0xE80 (`unkEB8/EBC` were its last words); 29 casts in song_sequencer gone | `6c474ec` |
| `inner_player_struct.object` is the craft's mesh instance; the four `(u8 *)p->object + 0x28 / 0xC` offsets are fields | `1f792b8` |
| New `include/npc_common.h` (`UnkObjectiveArgs`, `UnkColor4b`, `DatNode`, `BankingBasis`, `CraftShadowQuad`, `CraftNpcCtx`), replacing copies in 15 files | `79f1954` |
| `npc_shuttle`: the older shuttle functions use the giant's `ShuttleCtx`; `ShuttleNpc`/`ShuttleActorRef` and their byte offsets gone | `c44603a` |
| `npc_train_car`: the older train functions use `AttachActor`; five partial views and 14 per-difficulty byte-offset reads gone | `2a6d049` |

Deliberately left: the `8011A8B4/8B8` aliases exist only in the uncompiled `buildAndRegisterDefaultMaterial` draft;
merging those globals would retype the shared `u16 D_main_bss_8011A8B4` that texture_loader's matched code uses. Remaining
casts are at calls into functions whose prototypes use another file's struct for the same object; each report lists
them.

Gate: `2a6d049`.

## Depth wave 6: giants (2026-11-30)

Branch `claude/depth-giants` (waves 6 to 12, merged as PR #9). Four Opus workers, one file each, three of them started from the `build-check` fork's C (aliases replaced by real
declarations). Each took 10 to 45 minutes.

| File | Result | Commit |
|---|---|---|
| `main/guided_effect_npcs.c` | giant `guidedEffectNpcHandler` (815) and `steerOrientationTowardTarget` (388, from the fork); file all C | `d2e1dd1` |
| `main/shield_ripple_npcs.c` | giant `npcShieldUpdate` (840) and `heavyAttachedAudioEmitterNpcHandler` (404, from the fork); `transformMeshVerticesForNpc` 98 -> 77 | `8e6a576` |
| `main/dat_npc_setup.c` | giant `load_dat_file_assets` (669, from the fork) after 39 `reloc_addrs.txt` entries pair its prefix-string `%hi/%lo`; file all C | `1cc0e3e`, `e2fb6bf` |
| `mission_overlay/player_snow_speeder.c` | **draft** giant `composeEffectObjectTransformMatrix` (1367, score 2): one sched1 swap (`lui a1,0x3d40` vs `lw v0,0(s2)`) in the final call block | `addcb9d` |
| `main/textured_effect_npcs.c` | `heavyAttachedAudioEmitterNpcHandler` declared with the handler signature; K&R declaration and cast gone | `c14e162` |

Tricks used, all owner-approved classes: integer address arithmetic for a palette pointer (shield_ripple_npcs, commented) and for
`gPlayers` addressing (player_snow_speeder draft); a dead `name = NULL;` that keeps a pseudo live (dat_npc_setup, commented); garbage
rodata padding words in an `__asm__` `.word` block, as in grid_cell_mesh/font_and_player_anim (guided_effect_npcs).

Tried and left:
- `findNpcInScaledBoxRegionExcludingPair` (npc_cues_emitters): guided_effect_npcs needs its excluded-index argument as `s32` (no `andi`), but
  the definition only matches with `u16` (score 9 with `s32`). Same pattern as `checkAndReturnByteFlagAsU8`: callers
  keep commented local declarations; no header prototype.
- `walkMeshdef0List` (mesh_objects) is declared locally in about 20 files with six return types (`u8 *`, `void *`,
  `struct D_main_bss_801394E8_type *`, `struct UnkMeshRoot *`, `struct MeshListObj *`); a header prototype needs a
  cleanup pass over those callers.

Gate: `c14e162`.

## Depth wave 7: giants with fork leads (2026-11-30)

Four Opus workers, each starting from the `build-check` fork's C; each took 7 to 19 minutes. Every giant matched.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/hud_targeting.c` | giant `tickHudInstanceTargetingAndSpawns` (767), `findNearestTargetableNpcInRange` (193), `dispatchHudInstanceWeaponEffect` (486; the fork's register pin replaced by a block-local base pointer) | `d76a722` |
| `main/explosion_effects.c` | giant `func_main_80077AF0` (1235), the power generator NPC handler (dat item type 74) | `228d877` |
| `main/dat_file_loading.c` | giant `loadDatFile` (761; the fork's `__asm__` barrier replaced by an extra reference), `parseDatItemSubtypes1To5` (214), then `updateActiveGridCellState` (270) after 6 addend relocs; file all C | `746ec50`, `e76cdcd` |
| `cinematic_overlay/cutscene_player.c` | giant `spawnCutsceneEffectsAndCues` (763) after 17 `gCutsceneEntries` relocs; six `INCLUDE_RODATA` lines gone | `5d1d3bb`, `e76cdcd` |
| `include/mission_overlay/hud_targeting.h` | real prototypes for `tickHudInstanceTargetingAndSpawns` and `dispatchHudInstanceWeaponEffect`; the wrong one in `player_xwing.h`, hud_targeting's `#define` rename and nine local declarations gone | `87375c2` |

Orchestrator lessons (now in the depth hand-off): re-split while a relocation-blocked draft is still
`INCLUDE_ASM` (splat writes no `.s` for functions without one); a label at `sym+N` needs `addend:` reloc lines, a
symbol size does not fold it. Worker lessons (spill-slot order, loop-hoisting threshold, block-local base pointer,
barrier replacement, masked returns) are in the depth worker brief's "Giants" section.

Still open: `hud.h` `hud_struct` types (0x008 u8 + pad, 0x020/0x20C/0x214/0x218 f32, 0x208 u16, 0x21C a 12-byte
struct); hud_targeting uses a local full-layout `HudInstance` view with two casts until it is fixed. `strCb1` in
`symbol_files/main_overlay.txt` now only labels a compiler-emitted string (harmless).

Gate: `87375c2`.

## Depth wave 8: giants (2026-11-30)

Four Opus workers; each took 5 to 12 minutes. Every giant matched, three of them ported from the `build-check` fork.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/hud_and_pause_menu.c` | giant `initOrUpdatePauseScreenDim` (788, fork; matched on the first compile with a local `PauseScreenHud` view) | `77dc978` |
| `cinematic_overlay/cutscene_player.c` | giant `spawnCutsceneDebrisField` (1057, fork's `dfImpl`); `D_cinematic_overlay_800A52F0/52FC` are now `static const` C objects | `2cd8d2b` |
| `menu_overlay/menu_screens.c` | giant `setupMenuData` (1105, fork); `UnkMenuView.baseY` is `s16` | `07e9477` |
| `mission_overlay/hud_targeting.c` | giant `updatePlayerHudFrame` (1094, from the assembly); file all C | `4d5bfb9` |
| `include/mission_overlay/hud_targeting.h` | `updatePlayerHudFrame` prototyped; ten local declarations gone, npc_at_st includes the header, two `(s32)` mesh arguments are now `(void *)`. Stale symbol `mallocCraftSelectionData` (a float literal of the giant) removed | `79f947a` |

New lessons are in the depth worker brief ("Giants": renamed fork functions, fork callee types, chained assignments,
halfword signedness, shared constants, nested-ternary clamps, rodata order, frame holes) and the hand-off (fork name
search, moving prototypes into headers).

Queued for a quiet window (shared headers; each is used by one `.c` file today but `hud.h` is included widely):
- `hud.h` `hud_struct`: 0x008 u8 + pad, 0x020/0x20C/0x214/0x218 f32, 0x208 u16, 0x21C a 12-byte struct (hud_targeting has the
  full layout as a local `HudInstance` view).
- `hud.h` `func_800C0084_type`: fields at 0x258/0x25C/0x260 and 0x7BC-0x7C5 are inside `rest01`/`rest02`;
  `current_entry` (0xD68) s16, `unkD6C` u8, `unkD78/D7C` f32; the `vertices` comment says 0xD58 for a field at 0xD48
  (hud_and_pause_menu has the full layout as a local `PauseScreenHud`).
- `main/npc_slots.h`: `findActiveNpcInSlotChain` / `revalidateNpcSlotIterator` are declared `u16`; cutscene_player's caller uses an
  `s32` return (local `_hdr` rename). Probably the same caller/definition split as `checkAndReturnByteFlagAsU8`.
- `spawnEffectNpcWithRampedScaleExt` (explosion_effects) has no header; cutscene_player needs `u16 arg1` where the definition has `s16`.

Gate: `79f947a`.

## Depth waves 9 and 10: giants (2026-11-30)

Wave 9 was stopped after its four workers at the owner's request (usage limit); wave 10 ran after usage reset, with
wave 9's last worker counted as one of its four slots.

| File | Result | Commit |
|---|---|---|
| `menu_overlay/menu_screens.c` | giant `eliteRoguesMenuHandler` (822, from an old m2c draft in `docs/save_data`); 35 `INCLUDE_RODATA` lines gone | `2eba9c3` |
| `mission_overlay/scripted_actor_effects.c` | giant `executeActorType1Effect` (858, the fork's `executeActorType1EffectS`); giant `executeActorType4Effect` (1079) after an ignored stray label | `1117312`, `8716faf` |
| `mission_overlay/player_craft_physics.c` | `tickCinematicObjectStateMachine` (514); **draft** giant `tickCutsceneObject` (810, score 4: one float default scheduled two slots early) | `62923c0` |
| `mission_overlay/hud_and_pause_menu.c` | giant `runPauseMenuStateMachine` (1401, from m2c, three permuter runs) | `51f0d09` |
| `main/voice_decode.c` | giant `decodeAndFillVoiceBlock` (946, the GSM frame unpacker; 2.7.2); file all C | `cc9ab06` |
| `menu_overlay/menu_screens.c` | giant `menuSubtype02Handler` (966) after 9 `reloc_addrs.txt` lines | `86da2f2`, `8716faf` |
| `menu_overlay/jfif_handling.c` | **draft** giant `buildDebrisMeshFromCells` (923, score 88: register allocation only) | `1f0ac26` |

Orchestrator fixes: `D_mission_overlay_800F93B0` ignored in the mission overlay (padding words of `lv_4.c`'s
`fake_func` read as `lui`/`addiu` and put a label inside `executeActorType4Effect`); 9 `MIPS_LO16` lines for
`gConcertHallDisplayIndex`. Both drafts matched unchanged after the re-split.

New lessons are in the depth worker brief ("Giants") and the hand-off (stray labels, batching drafts, pacing).

Still open: `D_mission_overlay_80109F24` is sized 0x58 but `runPauseMenuStateMachine` reads +0x70..+0x78 (local
`PauseLight` view); `decodeAndFillVoiceBlock` is declared `void` in `main/voice_pool.c` but returns `s32` 0 (unused). The
wave 8 header queue (`hud.h`, `npc_slots.h`, `spawnEffectNpcWithRampedScaleExt`) is unchanged.

20 giants are left, 3 of them drafts (`composeEffectObjectTransformMatrix` 2, `tickCutsceneObject` 4,
`buildDebrisMeshFromCells` 88). The rest are mostly the largest: the `display_list_builder` renderer (2.7.2 `-O3`), the `musyx_synth`
audio tickers, `menuControllerInput` (3645), the hangar pair, `updatePlayerCraftPhysics`, `handleHUD`,
`initVideoSubsystem`, `loadTextureTile`, `parseImageFile`, `stepObjectOrientationTowardTarget`.

Gate: `8716faf`.

## Depth wave 11: giants (2026-11-30)

| File | Result | Commit |
|---|---|---|
| `mission_overlay/object_orientation_steering.c` | giant `stepObjectOrientationTowardTarget` (956), the file's only function; `--try-compilers` confirms the default gcc 2.8.1 -O2 | `19bc3b3` |
| `mission_overlay/player_craft_physics.c` | giant `updatePlayerCraftPhysics` (1733) after 2 relocs for a `lui` in a `bc1fl` delay slot | `1c1e95f`, `aff3fbf` |
| `main/musyx_synth.c` | **draft** giant `tickAudioChannel` (871): 104, then 60 after 44 `D_main_bss_8013ACC0` addend relocs (default-case cross-jump and one `lui` remain). The file's macro-op functions now use typed step fields; the `s32 pad[2]` hacks are gone | `b7a1fe1`, `aff3fbf` |
| `mission_overlay/hud_and_pause_menu.c` | giant `handleHUD` (1720); file all C. `handleHUD` takes `u16 msg` (definition and `hud_and_pause_menu.h`) | `2b44884`, `aff3fbf` |

17 giants are left, 4 of them drafts: `composeEffectObjectTransformMatrix` (2), `tickCutsceneObject` (4),
`tickAudioChannel` (60), `buildDebrisMeshFromCells` (88). The other 13: the six `display_list_builder` renderer functions (2.7.2
`-O3`, in file order), `tickAllAudioChannels`, `parseImageFile` and `loadTextureTile` (texture_loader, 2.7.2),
`initVideoSubsystem`, the hangar pair (hangar_scene), `menuControllerInput` (3645).

Gate: `aff3fbf`.

## Depth wave 12 (2026-12-01)

| File | Result | Commit |
|---|---|---|
| `main/musyx_synth.c` | **draft** giant `tickAllAudioChannels` (1005, score 2): code identical; the sweep loop's `%hi/%lo` needs two `addend:+0x4C` lines on `D_main_8013D880` (rom `0x8D800`/`0x8D804`) | `bfdeea4` |
| `main/texture_loader.c` | giant `parseImageFile` (908, 2.7.2). Keeps an original-game bug with a comment: the 32-bit keyed-alpha test reads the next pixel's bytes, up to 3 bytes past the level's data but inside the loaded file buffer | `eb9d1e2` |
| `main/display_list_builder.c` | giant `emitFrameRdpInitDl` (906, 2.7.2 `-O3`), the first renderer giant; frame-state reads through one-field `MEM_IN_STRUCT` views | `843bb6b` |
| `menu_overlay/hangar_scene.c` | **draft** giant `hangarInitialize` (1678, score 11): 7 points are unpaired `%lo(gHangarBayDescriptorArrayPtr)` (7 reloc lines in the report, rom `0x111C34`-`0x111C94`), 4 are the one-pass list loop. Hangar view/camera/bay structs typed for `updateHangarBayScene` | `32cb415` |

The owner stopped the waves here. Gate: `32cb415`.

### Totals for the `claude/depth-giants` branch (waves 6-12)

22 giants matched, plus 7 smaller functions; 6 giant drafts (36 of 51 giants match counting waves 4-5). Overall: 111
functions left in asm (about 48,000 instructions), 95.0% of functions and 82.9% of code bytes in C (README
"Progress"). 15 giants are left.

Header items the branch left open:
- `include/menu_overlay/hangar_scene.h`: `hangarInitialize` takes a `u8` first parameter (hangar_scene uses a `_hdr`
  rename); change it if the `menu_init_and_unlocks.c` caller still matches.
- `load_hmt_and_hob` is defined with an `s16` third parameter, but hangar_scene passes `0x8000` unextended (local `u32`
  prototype). This is probably a caller/definition split, so leave it.
- `8011A838..8011A86E` (display_list_builder) behave as one struct in the original. A struct with reloc renames would
  remove the in_struct views (done as `FrameRenderState` in the second code audit, B13).
- Carried over from waves 8-10: the two `hud.h` layouts, `npc_slots.h` `u16` versus `s32` returns,
  `spawnEffectNpcWithRampedScaleExt`, the `D_mission_overlay_80109F24` size, and `decodeAndFillVoiceBlock`'s `void`
  declaration in voice_pool.

## Reloc drain and permuter batches (2026-12-01)

Branch `claude/reloc-drain-3` (through wave 15, merged as PRs #10 and #11). No workers. The relocation lines wave 12
left: re-split **while the drafts are still `INCLUDE_ASM`**, rebuild, hash, snapshot, then switch the drafts on.

- `tickAllAudioChannels` (main/musyx_synth, 1005) matches after its two addend lines, `rom:0x8D800 reloc:MIPS_HI16`
  and `rom:0x8D804 reloc:MIPS_LO16`, `symbol:D_main_8013D880 addend:+0x4C` (14 giants left).
- `func_mission_overlay_800FA250` (277) matches after `D_8009EC44` became a normal symbol; mission_flow is all C.
- `hangarInitialize`: 11 -> 4 after seven `MIPS_LO16` lines; still a draft.
- `try_enable_drafts.py --all` enabled nothing else.

Permuter batch on the same branch: 51 drafts, 600 s each, 6 at a time (about 90 minutes). Skipped: drafts that
correct an original-game bug, `thread3_video_handle`, `rs_main`, `emitProfilerBarSegment`, and the ones the depth
hand-off lists as already through two passes. 2 reached 0 and both are committed: `samplePlayerAnimChannel`
(main/font_and_player_anim) and `findModelAnimKeyframeByPhase` (main/model_animation). 34 improved without matching, 15 did not move. The
candidates are in `~/permuter_runs/`; log in `~/rs64_work/permute_20261201.log`. Lowest improved scores (permuter
scale, for a `--seed` pass): `normalize_vector` 10 (needs the declined sqrt helper), `allocateSynthVoice` 50,
`updateMenuPerFrame` 735 -> 100, `spawnScaledBootVec4Effect` 110, `loadLevelTextureCache` 120.

Seeded pass on the same branch: the 18 closest drafts from that batch, 2400 s each (about two hours). 2 reached 0.
`hangarVehicleDisplayNpcHandler` (mission_overlay/hangar_display_npc) is committed. `spawnScaledBootVec4Effect` was rejected: its
candidate reads uninitialised locals. 10 others improved and 6 did not move. Best lead left: `menuOverlayInit`
(menu_overlay/menu_init_and_unlocks), permuter score 735 -> 10; try its candidate's edits by hand against the repo draft.

`menuOverlayInit` (menu_overlay/menu_init_and_unlocks, the `menuOverlayInit` lead above) matches. One Opus worker, about five minutes,
with three edits: a hoisted `u16` copy of `t->uE`, the table base in a local, and the entry address as integer
arithmetic. Lessons are in the depth worker brief. 105 functions left in asm.

Third seeded pass (8 drafts, 5400 s each, one thread each): 0 reached 0 and all 8 improved a little. Permuter scores
now: `tickProgressChannel` 150, `claimSongSlotForCurrentHandle` 115, then 230-395 for `spawnRandomBurstNpc`,
`emitFaceDLCommands`, `dealDamagetoDatItem`, `renderRadarSweep`, `initializeRadar`, `parseDatEventTriggers`. Two
passes in a row found nothing new on these; further random search is unlikely to pay. A worker reading the assembly is
the next step for them, starting with `tickProgressChannel`.

## Original-game bugs reproduced (2026-12-01)

Owner decision: reproduce the original game's bugs in C with a `// original game bug, kept to match` comment when the
target assembly shows them (rule in CLAUDE.md, README, the depth brief and `docs/code_audit/ISSUES.md` section 4). No
workers: the nine drafts that only differed by their deliberate fix matched once the fix was taken out:
`freeTextureDataSlot`, `emitEffectParticlesAlongPath`, `runModelViewerSoundDemo`, `downscaleImageHalfResBoxFilter`,
`spawnInheritedNpcVariantA`/`B`/`C`, `computeNamedAttachPointTransform`, `getSpeechPlaybackElapsedTime`. 96 functions
left in asm, 55 drafts. Still blocked by more than a bug: `thread3_video_handle` and `rs_main` (linker symbols),
`heavyAttachedAudioEmitterNpcHandler` (99), `dispatchOverlaySetupByParentAssetName` (7, its permuter match reads an
unset `i` that the target may not show).

## Depth wave 13 (2026-12-02/03)

Same branch, `claude/reloc-drain-3`. Four Opus workers, with each slot refilled as it came back (eight workers in all), then one re-split gate.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/npc_actor_helpers.c` | `tickProgressChannel` (draft 9, past three permuter passes: the division written in every switch arm) and `func_mission_overlay_800EFDE0` (567, fork port); file all C | `1de5302` |
| `main/display_list_builder.c` | giant `beginFrameDLChunk` (877, fork), drafts `heapFreeListDequeue` (8) and `emitFaceDLCommands` (17); `buildAndRegisterDefaultMaterial` 41 -> 33 with no `__asm__` aliases | `96fe707` |
| `main/video_scheduler.c` | giant `initVideoSubsystem` (1480): code identical, matched after 6 addend relocs at the gate | `c34a68f`, `defde48` |
| `mission_overlay/npc_radar_dish.c` | `npcRadarDishComputeAimMotion` (252), `npcRadarDishUpdate` (726), fork ports | `eef9684` |
| `main/texture_loader.c` | giant `loadTextureTile` (1770), with an original-game bug kept (case 6 / 0xC000 has no `lod++`); file all C | `b400b4f` |
| `mission_overlay/craft_animation_slots.c` | `resolveCraftAnimationNodeHandles`, `applyCraftAnimationKeyframePose`, fork ports matched after 6 addend relocs; file all C | `00ae548`, `defde48` |
| `menu_overlay/hangar_scene.c` | **draft** giant `updateHangarBayScene` (2374): 38, then 28 after 10 addend relocs; scheduling in the `t == 1.0f` anchor copy and one swap in case 4 | `d6bd61f`, `defde48` |
| `main/display_list_builder.c` | **draft** giant `submitSceneNodeRender` (1056, score 5): entry spill order and one constant load | `cb9fbf9` |
| `main/grid_layer.c` | `initGridLayerFromLevelData` (228), `updateGridLayerScroll` (308) | `2b9d4f3` |

13 functions matched, 3 of them giants (11 giants left). 2 new giant drafts. `buildOrientedFaceGeometry` (display_list_builder, 13) still differs only by the
volatile `sqrtfAsm` (the declined sqrt-helper decision).
Gate: `defde48`. The initVideoSubsystem stack symbol had to become `D_main_bss_8011A920 + 0x2008` (see the depth
hand-off).

## Depth wave 14 (2026-12-03)

Four Opus workers at a time, each slot refilled as it came back (12 workers), then one re-split gate. The lesson of
the wave: **read the RTL dumps first.** Drafts that the permuter and long edit lists had not moved for days matched
in minutes from `.sched`/`.lreg`/`.loop`.

| File | Result | Commit |
|---|---|---|
| `mission_overlay/npc_power_up.c` | `npcPowerUpUpdate` (479, fork port) | `472e7a9` |
| `mission_overlay/player_craft_physics.c` | giant `tickCutsceneObject` (draft 4): one assignment moved below a call, from the `.sched` dump | `b24b3f2` |
| `mission_overlay/player_snow_speeder.c` | giant `composeEffectObjectTransformMatrix` (draft 2): a twice-set local defeats sched1's register-birth priority | `7ce9e1d` |
| `main/display_list_builder.c` | giants `setupCameraMatrices` (915) and `drawSubtitleText` (1188); **draft** giant `renderLitMeshFaceGroup` (1924, score 4, one clamp temp in s5) | `bb53d7c`, `4ab202f`, `8126b80` |
| `menu_overlay/craft_select_menus.c` | `runScriptedCraftCinematicEvent` (719, fork port), after two `MIPS_LO16` relocs at the gate | `a9a8c0a`, gate commit |
| `main/textured_effect_npcs.c` | drafts `npcSpawnInitTimedEffect` (3) and `spawnWorldDevastatorVacuumDebris` (4): identical-arm no-op branches, a store-order sweep | `201058d` |
| `main/explosion_effects.c` | draft `distanceAndDopplerNpcHelper` (2): stores in field order; file all C | `08c2d48` |
| `main/sky_and_walker_effects.c` | draft `setupWalkerSpriteTileQuad` (2); `loadSkyHorizonHob` draft 343 -> 132 | `d630040` |
| `main/grid_cell_cache.c` | draft `loadLevelTextureCache` (1): the loop written counting up; `processGridCellByDistance` 66 -> 6 | `1992725` |
| `main/musyx_synth.c` | draft `isAudioFaderRampActive` (8). `allocateSynthVoice` matches but is parked (see below); `tickAudioChannel` unchanged at 60 | `82009f6` |
| `menu_overlay/hangar_scene.c` | `updateHangarBayScene` draft 28 -> 13; `hangarInitialize` unchanged at 4 | `1edf2c3` |
| `mission_overlay/npc_at_st.c`, `npc_at_pt.c` | no change (`playerAtStUpdate` 4, `spawnScaledBootVec4Effect` 6, `initObjectAnimAndDetail` 3); analyses in the reports | `92cde45`, `e4e2b4e` |

12 functions matched, 4 of them giants (7 giants left, 5 of them drafts: `renderLitMeshFaceGroup` 4,
`hangarInitialize` 4, `submitSceneNodeRender` 5, `updateHangarBayScene` 13, `tickAudioChannel` 60, plus
`buildDebrisMeshFromCells` 88 and `menuControllerInput` undrafted).

`allocateSynthVoice` (main/musyx_synth) matched only with `do { } while (0)` nested up to 18 levels deep, used as
flow loop-depth weights to steer register allocation. That is not one of the approved trick classes, so the matching C
was parked under `#if 0` with a `// PENDING_OWNER:` note and the function stayed in asm (the owner declined the nest;
it matched without it in the [MusyX wave](#musyx-wave-2026-12-04)).

Gate: after the craft_select_menus commit.

## Depth wave 15 (2026-12-03)

Four Opus workers at a time, each slot refilled as it came back (about 30 workers, one 429 usage-limit pause), paused
by the owner with every open draft saved. The lesson of the wave: **port the build-check fork's version first.** Ten
of the matches were fork ports, most on the first compile, once its `__asm__` aliases became the real callees (with
corrected prototypes) or in_struct array reads, and its `register asm` pins became plain C (one variable in several
roles, the cse copy-chain source, a dead clamp). `forkports.py` in the session scratchpad lists the functions still
in asm here that the fork has in C.

| File | Result | Commit |
|---|---|---|
| `main/resource_tracking.c` | `dispatchOverlaySetupByParentAssetName` draft 7 -> 2 | `7079bbb` |
| `main/effect_objects.c` | `destroyEffectObjectAndAssets`; `updateMultiNodeAudioListeners` draft 555 -> 18 | `a170bd7` |
| `main/npc_spawn_groups.c` | `computeNpcGroupCentroidAndCull`; `spawnRandomBurstNpc` draft 8 -> 4 | `e9610b3` |
| `menu_overlay/jfif_handling.c` | `loadJfifAsset` (fork port, 12 -> 5 -> 0); `buildDebrisMeshFromCells` draft 88 -> 25 | `f2dc9f3`, `bc4894f` |
| `mission_overlay/player_falcon.c` | `playerFalconMainUpdate`; file all C | `2d3b989` |
| `main/grid_cell_mesh.c` | `emitGridCellTileStripDiagonal` (sqrtfAsm) | `92ebb77` |
| `main/controller_input.c` | `setNewAndPreviousButtonsPressed` draft 13 -> 6 | `a5f29b3` |
| `mission_overlay/radar_display.c` | `renderRadarSweep`, `initializeRadar` | `8432522` |
| `mission_overlay/objective_tracking.c` | `dealDamagetoDatItem` | `54191dd` |
| `mission_overlay/npc_at_at.c` | `spawnAtAtFootstepDustBurst` | `b6a6b10` |
| `mission_overlay/song_slots_cues.c` | `claimSongSlotForCurrentHandle` (compound no-op branch, flagged to the owner) | `13cfebd` |
| `main/main_game_loop.c` | `mainGameLoop` (`deadSum` dead store; owner rejected it, back to a draft, score 9) | `649f318` |
| `main/terrain_sampling.c` | `sampleTerrainAtNpcPosition` | `33d9b4d` |
| `mission_overlay/cinematic_camera.c` | `updateCinematicCameraStateMachine` | `16e7731` |
| `menu_overlay/menu_screens.c` | `updateMenuPerFrame`; **draft** giant `menuControllerInput` (131) | `677189b` |
| `menu_overlay/model_viewer.c` | drafts `buildModelViewerTextPage` 44 -> 7, `runModelViewerLoop` 50 -> 7 | `51d41be` |
| `mission_overlay/dat_event_triggers.c` | `parseDatEventTriggers` (draft 54) | `0af8cfa` |
| `main/model_projection_helpers.c` | `buildPositionAndCallTransformHelper` (fork port); file all C | `582dba8` |
| `mission_overlay/npc_mounted_animation.c` | `tickCraftMountedAnimationEffect` (fork port) | `b2b93f8` |
| `main/shield_ripple_npcs.c` | `transformMeshVerticesForNpc` (draft 77; two dead counters kept, flagged) | `760fd60` |
| `main/model_animation.c` | `parseModelAnimType2Entry` (draft 99; 90-order statement sweep) | `20fa695` |
| `main/npc_slots.c` | `spawnChildNpcWithTransform` (fork port; `== 2` no-op branch rejected by the owner, back to a draft, score 54) | `5c171d1` |
| `main/debug_text.c` | `flushDebugTextOverlay` (fork port) | `489197c` |
| `mission_overlay/player_awing.c` | `playerAwingInit` (fork port); file all C | `a4f8c33` |
| `mission_overlay/npc_at_st.c` | `playerAtStUpdate`, `spawnScaledBootVec4Effect` (dead clamps, flagged); file all C | `2557eb3` |
| `main/math_vec_trig.c` | `transformVec3ToNpcLocalWithScale` draft 54 -> 18 (matches with a modern-asn64 fix) | `f9b269e` |
| `main/font_and_player_anim.c` | `measurePlayerSlotTextLayout` draft 64 -> 37 (paused) | `f44004d` |
| `main/display_list_builder.c` | `buildAndRegisterDefaultMaterial` draft 33 -> 25 (paused; matches with a struct rebase) | `ef9ec64` |
| `cinematic_overlay/cutscene_player.c` | `spawnNpcBurstAlongSegment` draft 193 -> 58 (paused); `despawnCutsceneNpcSlot` unchanged at 8 | `303815e` |

25 functions matched by the workers.

**Rejected 2026-12-03:** the `(s32)self == 2` no-op branch in `spawnChildNpcWithTransform` (npc_slots) and the `deadSum`
store in `mainGameLoop` (main_game_loop). Both functions are drafts again, without the trick (scores 54 and 9); the wave 15
total drops from 27 to 25 functions.

**Decided 2026-12-03:** the dead counters (shield_ripple_npcs), the dead clamps (npc_at_st) and the compound no-op branch (song_slots_cues) are
approved, each with a `TODO(revisit)` comment to look for the original source shape later.

Gate after the wave: `tools/modern-asn64.py` now inserts the mulmul `nop` when it moves a delay-slot
`mul.s`/`mul.d` out in front of a branch right after another cop1 multiply (new test; 13 tests pass). The four menu_screens
relocs are in `reloc_addrs.txt`; re-split and clean build. `transformVec3ToNpcLocalWithScale` (main/math_vec_trig) is
enabled and the hash still matches. The `menuControllerInput` draft re-measures at 127 (was 131).

SpSchedFlags rebase (after the gate): the scheduler flags are now the `sched` field of `SpSchedState` at
0x8011A89A (one leading byte), so the volatile dpDone store is at a nonzero offset and gets gcc 2.7.2's direct
`sb %lo(sym+1)`. `buildAndRegisterDefaultMaterial` (main/display_list_builder) matches. Users in main_heap, display_list_builder and video_scheduler renamed; the
`8011A89B+n` relocs moved to `8011A89A+(n+1)`. Re-split, clean build, gate passed. (A struct at 0x8011A898, as first
proposed, broke submitGfxFrame and heapWalker; see the display_list_builder report.)

Wave 15 total: 27 functions matched.

## Depth wave 16 (2026-12-03)

Branch `claude/depth-wave-16` (merged as PR #13), from `origin/master` at
`a1761d1`. Four Opus workers at a time, each slot refilled as it came back. The depth
queue is close to empty: what is left is blocked (sqrt), waiting on the owner, or has resisted several waves.

| File | Result | Commit |
|---|---|---|
| `main/streamed_voices_3d_audio.c` | `compute3DSourceSpatialMix` (fork port) | `af8a06d` |
| `main/terrain_grid_raster.c` | `load_level_hmp` (a `const s32` parameter, flagged below) | `0c2464f` |
| `main/display_list_builder.c` | `renderLitMeshFaceGroup`; `submitSceneNodeRender` draft 5 -> 2 | `0498222` |
| `main/effect_objects.c` | `updateMultiNodeAudioListeners` (integer address arithmetic, flagged below) | `df89d49` |
| `menu_overlay/jfif_handling.c` | `buildDebrisMeshFromCells`; file all C | `5422a4f` |
| `menu_overlay/menu_screens.c` | giant `menuControllerInput` (127 -> 0; two original-game bugs kept, in ISSUES.md section 4) | `ed2c3d6` |
| `main/resource_tracking.c` | `dispatchOverlaySetupByParentAssetName` (fork port) | `92c1a13` |
| `main/boot_threads.c` | `thread3_video_handle`, `rs_main` (28 and 10 -> relocation only, enabled at the gate); file all C | `d12b256`, `66a33dc` |
| `main/main_game_loop.c` | `mainGameLoop` (9 -> relocation only, without the rejected accumulator; enabled at the gate) | `2d659b6`, `36b465d` |
| `mission_overlay/npc_at_pt.c` | `initObjectAnimAndDetail` (3 -> 0, enabled at the gate); file all C | `83e5aa8`, `79da89a` |
| `main/sky_and_walker_effects.c` | `loadSkyHorizonHob` draft 132 -> 1 | `4d66ac1` |
| `menu_overlay/hangar_scene.c` | `updateHangarBayScene` draft 13 -> 11 (`hangarInitialize` unchanged at 4) | `7969d0f` |
| `main/musyx_synth.c` | `tickAudioChannel` draft 60 -> 58 | `bb4dc56` |
| `main/npc_spawn_groups.c` | `spawnRandomBurstNpc` draft 4 -> 2 | `6d9398c` |
| `cinematic_overlay/cutscene_player.c` | `spawnNpcBurstAlongSegment` draft 58 -> 48 (`despawnCutsceneNpcSlot` unchanged at 8) | `5aa79c5` |
| `menu_overlay/model_viewer.c`, `main/grid_cell_cache.c`, `main/font_and_player_anim.c`, `main/controller_input.c`, `main/npc_slots.c` | no change (logged) | `8d9de9e`, `bc45310`, `7a121bc`, `d453919`, `4fc938c` |

11 functions matched.

**Flagged for the owner:**
- `load_level_hmp` (terrain_grid_raster) matches with its parameter declared `const s32`, which lets a reload move above stores.
  Legal C, but a new kind of change.
- `updateMultiNodeAudioListeners` (effect_objects) uses `(u8 *)&gPlayers[0].inner.unk250 - -i * sizeof(struct player_struct)`
  integer address arithmetic with a `TODO(revisit)` comment. If rejected it goes back to a draft at score 8.
- `spawnChildNpcWithTransform` (npc_slots) matches with an identical-arms branch on the message type
  (`if (msg->type == 2) a = arg2; else a = arg2;`). Held as the score-54 draft until the owner approved it on
  2026-12-04.
- The font_and_player_anim worker downloaded gcc sources into `~/rs64_work/` without asking. Nothing from it is in the repo; later
  worker prompts forbid downloads.

Gate (2026-12-03): relocation overrides for `mainGameLoop` (`gMissionState+0xC`) and `thread3_video_handle`
(`D_main_bss_8010D59C+0x804`, the pre-NMI stack top, as commented integer address arithmetic: a new bss symbol for the
stack got no `dlabel`), `D_238C2` un-ignored and defined in `provisional.ld` for `rs_main`. Re-split, build, hash,
snapshot; the four drafts enabled (`initObjectAnimAndDetail` by hand, then a second build, hash and snapshot to drop
the `func_mission_overlay_800E9B10` alabel split from `build/ref`); `check_all.sh` 0 failing.

## Depth wave 17 (2026-12-03)

Four Opus workers at a time, refilled as they came back, until no unblocked target was left.

| File | Result | Commit |
|---|---|---|
| `main/sky_and_walker_effects.c` | `loadSkyHorizonHob` (dead clamp, `TODO(revisit)`); `"sky"` is a literal now | `ca26b92` |
| `main/display_list_builder.c` | giant `submitSceneNodeRender` (one empty `do { } while (0);`, commented as a compiled-out macro) | `38054c8` |
| `menu_overlay/hangar_scene.c` | giants `hangarInitialize` (plain C) and `updateHangarBayScene` (integer address arithmetic, found by a `PERM_RANDOMIZE` permuter run); file all C | `3782135`, `4a6f0fa` |
| `main/npc_spawn_groups.c` | `spawnRandomBurstNpc` (pointer local; the wave 16 s32/unprototyped-call casts removed, struct-view read kept) | `20fa8f7` |
| `menu_overlay/model_viewer.c` | `buildModelViewerTextPage` (dead store + dead clamp), `runModelViewerLoop` (dead store); file all C | `b3be50c` |
| `main/font_and_player_anim.c` | `measurePlayerSlotTextLayout` (plain C: a parameter copied into a local after the first call) | `57964ee` |
| `main/controller_input.c` | `setNewAndPreviousButtonsPressed` (always-false NULL check, approved by the owner this wave) | `1a6395b` |
| `cinematic_overlay/cutscene_player.c` | `spawnNpcBurstAlongSegment` draft 48 -> 35; `despawnCutsceneNpcSlot` unchanged at 8 (dead end) | `5388255` |
| `main/musyx_synth.c` | `tickAudioChannel` unchanged at 58: needs an invisible insn after the default case (an empty `__asm__` gives 2) | `8af94da` |
| `main/grid_cell_cache.c` | `processGridCellByDistance` unchanged at 6 (about 450 compiles) | `794c15a` |

10 functions matched.

**Decided 2026-12-03:** an always-false NULL check guarding a dead store is allowed (owner: "allow the always false
null checks"). It does not cover the npc_slots identical-arms `type == 2` match, which is still held.

Put to the owner after this wave (settled in [Owner decisions applied](#owner-decisions-applied-2026-12-04) and the
[MusyX wave](#musyx-wave-2026-12-04)): `tickAudioChannel` (no approved trick gives an invisible insn for gcc 2.7.2
jump2 cross-jumping), `spawnChildNpcWithTransform` (npc_slots), `allocateSynthVoice`, the `u64DivU64` rename
(render_mode_profiler), the hand-written asm files (94A80, 080E0, level_config). Also flagged: the `const` parameter
(terrain_grid_raster), the `- -i*sizeof` arithmetic (effect_objects) and the single empty `do { } while (0);` barriers
(display_list_builder; the second code audit kept one, accepted with `TODO(revisit)`).

Gate: clean build. Depth queue left: 10 drafts, all blocked (sqrt helper, owner decisions) or worked to a dead end.

## Depth waves 18 and 19 (2026-12-03)

Wave 18, one worker (the only target still moving): `spawnNpcBurstAlongSegment` (cinematic_overlay/cutscene_player)
draft 35 -> 6 by statement order alone (cases 0-5 match; case 6 has one `li` pair swapped and two stores early),
`33f4139`. The branch was pushed to origin before this wave (owner approved).

Wave 19, one worker: `spawnNpcBurstAlongSegment` matches by case-6 statement order alone, no tricks (`d06e2cb`):
193 -> 58 -> 48 -> 35 -> 6 -> 0 over waves 15-19. Gate: `d06e2cb`.

Depth queue now: every remaining draft is blocked on an owner decision or the sqrt helper, or was declared a dead end
(`processGridCellByDistance` 6, `despawnCutsceneNpcSlot` 8).

## Depth wave 20 (2026-12-03)

Two workers on the last drafts not blocked on the owner.

| File | Result | Commit |
|---|---|---|
| `main/grid_cell_cache.c` | `processGridCellByDistance` (integer address arithmetic, an always-false NULL-check dead store, one `do { } while (0)` around a test); file all C | `40f8dd9` |
| `cinematic_overlay/cutscene_player.c` | `despawnCutsceneNpcSlot` unchanged at 8: the 0xFFFF constant's live length is doubled by `REG_EQUIV`, and no legal second set survives cse and flow | `153e2b3` |

Gate: `153e2b3`. Every remaining function is now blocked on an owner decision or the sqrt helper, or (`despawnCutsceneNpcSlot`)
has been worked by five workers.

## Owner decisions applied (2026-12-04)

The owner approved four of the open items. allocateSynthVoice and tickAudioChannel stay in assembly for now.

| Decision | Result | Commit |
|---|---|---|
| Rename `u64DivU64` to `__udivdi3` | `emitProfilerBarSegment` matches (main/render_mode_profiler) | `cdaecb9` |
| Non-volatile `sqrtfAsmMovable` helper | `normalize_vector`, `quatFromAxisAngleSafe`, `convertMat3x4ToQuat` (main/math_vec_trig) and `buildOrientedFaceGeometry` (main/display_list_builder) match | `dd6c1f2`, `17ea8bb` |
| Identical-arms branch on `type == 2` | `spawnChildNpcWithTransform` matches (main/npc_slots) | `a34a700` |
| Hand-written assembly as `hasm` segments | `main/080E0`, `main/94A80` and the first three functions of `main/level_config` (now `main/6B8B0_hasm`) leave the C queue | `094e961` |

Gate: `094e961`; `check_all.sh` now covers 157 files (two C files became assembly).

Still open: `allocateSynthVoice` (deep `do { } while (0)`; next step is to check MusyX's own source for its natural
form), `tickAudioChannel` (needs an insn cross-jumping cannot see), `despawnCutsceneNpcSlot` (8, worked out).

## MusyX wave (2026-12-04)

Both functions left in `main/musyx_synth.c` are MusyX code: Factor 5's sound library is this game's audio engine. The
wave used a decompiled MusyX to find the shapes the original source most likely had, before falling back to tricks.

**Owner decisions (2026-12-04):**
- Reading the reference is approved: a shallow clone of `main` at WSL `~/rs64_work/musyx_ref`, outside the repo,
  never built or run.
- The `LOOP_WEIGHT` nest (the 18-level `do { } while (0)` of wave 14) is **not accepted**: if `allocateSynthVoice`
  did not reach 0 without it, it would stay in assembly.
- The identical-arms default for `tickAudioChannel` was not approved, so the workers skipped it (tested in the
  [last-four pass](#last-four-pass-2026-12-06): 119).
- The two functions ran one after the other: both are in one file, and two workers never share a file.
- **Rule for workers:** read MusyX for structure, types and control flow; write our own C against our structs; do not
  paste its functions, and do not rename anything in a matching change.

**The reference.** [AxioDL/musyx](https://github.com/AxioDL/musyx) (CC0, active as of 2026-12-02) is a decompiled
MusyX runtime: the GameCube library, versions 1.5 to 2.0 behind `MUSY_VERSION` switches, as used by Metroid Prime. No
decompilation of an N64 MusyX game was found. Ours is an older (1998) N64 build: the same design with a different
shape, not the same source.

- **`allocateSynthVoice` is the ancestor of `voiceAllocateFind`** (`src/musyx/runtime/synthvoice.c`). The globals
  and fields line up:

  | Ours | MusyX (GameCube) |
  |---|---|
  | `D_main_bss_8013ACF4` | `synthIdleWaitActive` |
  | arg0 / arg1 / arg2 / arg3 | `priority` / `maxVoices` / `allocId` / `fxFlag` |
  | `D_main_bss_8013B038` / `80141AD1` / `80141AD0` | `synthInfo.maxSFX` / `maxMusic` / `voiceNum` |
  | `D_main_8013D880` + i * 0x17C | `synthVoice[i]` (one struct array, not 8 arrays) |
  | +0xB9 / +0x50 / +0x24 bit 0 | `.block` / `.fxFlag` / `.cFlags` (bit 1 on GameCube) |
  | +0x2E / +0x28 / +0xB6 | `.prio` / `.age` / `.allocId` |

  The GameCube version walks priority-sorted lists. Ours scans the voices in a flat loop and tracks two candidates
  (fxFlag group and allocId key) in one pass. MusyX's `goto _do_alloc` / `_skip_alloc` structure matches the
  `goto search` our draft already needed.
- **`tickAudioChannel` is `macHandleActive`** (`synthmacros.c`). The static `cstep` (our `D_main_bss_8013ACC0`), the
  `do { ... switch (op & 0x7F) } while (!ex)` loop and `ex = 0` before the switch had all been tried. Two leads had
  not: most GameCube cases are `mcmdX(svoice, &cstep); break;` and do not set `ex` (only the ops that can end the
  macro return a value), and the loop starts with `if (++DebugMacroSteps > 32) break;`.
- `tickAllAudioChannels` is MusyX `macHandle` / `synthHandle`. The MusyX names (`voiceAllocateFind`,
  `macHandleActive`, `mcmd*`, `synthVoice`, `cstep`) fit this code well; applying them would be a rename change, not
  done.

| File | Result | Commit |
|---|---|---|
| `main/musyx_synth.c` | `allocateSynthVoice` matches with no tricks: MusyX's nested-if best-candidate update (`if (best != -1) { if (better) best = i; } else { best = i; }`, one `best = i` per arm) gives `i` the weight the 18-level nest used to fake, and replaces the no-op branch | `26381d4` |
| `main/musyx_synth.c` | `tickAudioChannel` closed at 58: the target has no step guard, and every case assigns `done`, even after the ops that always return 0, so neither MusyX lead applies. It stays in assembly unless an invisible insn before the loop-test label can be written in allowed C | this log commit |

For the owner: an earlier function in main/musyx_synth (around line 1551) still uses a 6-level `do { } while (0)` nest. It
was committed in an earlier pass and is the same kind of trick that was just declined for allocateSynthVoice. The
nested-if shape may replace it. (The second code audit's trick inventory removed most deep nests; see ISSUES
section 11.)

## Last-four pass (2026-12-06)

Branch `claude/last-four-functions` (merged as PR #14), from `origin/master` at `f6e424a` (PR #13 merged). One session and no worker agents, on the four functions
still in assembly.

| File | Result | Commit |
|---|---|---|
| `cinematic_overlay/cutscene_player.c` | `load_cutscene` matches. Its text had matched for months; the strings it shares were still named through `extern`s in two functions matched since, and plain literals fixed that | `e12f890` |
| `main/math_vec_trig.c` | `mat3x3InverseInto` stays in assembly; the draft is now in the standard shape at score 12. It matches exactly without `-ffast-math`, but the file needs that flag, and under it `combine` folds the cofactor's `neg` into its `sub`. Reusing a variable keeps the `neg` but breaks sched1's birthing rule (67-70); an identical-arms boundary gives 38 | `7e72ead` |
| `cinematic_overlay/cutscene_player.c` | `despawnCutsceneNpcSlot` unchanged at 8. Permuter, 15 minutes, about 20,000 iterations: nothing better than base | - |
| `main/musyx_synth.c` | `tickAudioChannel` unchanged at 58. Tested, not committed: the identical-arms default (`if (c) done = 0; else done = 0;`, with the default moved last, as the target has it) scores 119. jump merges the arms early, and the other cases' `done = 0` tails cross-jump into it | - |

Permuter on the `mat3x3InverseInto` variable-reuse version (15 minutes, about 13,000 iterations): best 180 against a base of 385 (permuter units), from a `q = new_var` copy; no match.

Gate passed. `match_queue.py`: 3 functions left (1,124 instructions).

Lessons added to the depth worker brief (Scheduling): the `-ffast-math` neg fold with its `--try-compilers` test,
and re-checking stale "blocked on rodata" notes.

## Second code audit, roadmap phase 4 (2026-12-06)

Branch `claude/code-audit-2`, from `origin/master` at `c40c22d` (PR #15, the [file renames](#file-renames-2026-12-06)). One orchestrating session with read-only
agents for P8 and the inventory, five trick-cleanup workers on disjoint files, one triage agent and one host
sanitizer agent. Findings are in `docs/code_audit/ISSUES.md`, the working reports in `docs/code_audit/phase4/`.

| Roadmap step | Result |
|---|---|
| 1-2. Scripts in `tools/`, rerun | `tools/audit/audit.py` (Clang warnings, analyzer, GCC `-Wmaybe-uninitialized`, declarations) and `check_drafts.py`. All 157 files: 1,802 warnings, 153 analyzer reports (2 files still stop it), 2,767 GCC diagnostics; `declaration_mismatches.md` regenerated for the whole tree (27 high function mismatches, 21 high globals) |
| 3. GCC pass and sanitizers | Triage of every uninitialised read and bounds report against the target assembly (`phase4/triage.md`); host ASan/UBSan run (`tools/audit/host/`, `phase4/host_sanitizers.md`): three original bugs the game hits (a 1-byte chroma over-read on every colour backdrop, a 1,408-byte leak per JPEG decode, the CRC table leak on the HALIFAX cheat path), commented in the C; five unreached ones listed in ISSUES section 4 |
| 4. P8 | Every `spawnNpcOfType` and `slotDispatcherIter` site checked against the receiving handler. New items P10-P15 and the bug comments in `npc_probe_droid.c`, `npc_cues_emitters.c`, `npc_turret.c`, `craft_npc_spawning.c` (ISSUES sections 4, 5, 8) |
| 5. Trick inventory | 486 rows. All 26 `__asm__` aliases and every symbol-defining asm block removed, most deep nests and volatile devices replaced; five tricks kept for an owner decision (ISSUES section 11) |
| 6. Drafts | The 3 drafts compile; scores 8, 12, 58 as written |
| 7. Emulator | Booted by the owner in an emulator: ran without problems |
| 8. Fixes | C16-C18, B10, M-2, the analyzer blockers, missing prototypes in zlib and 6 other files, the `f32 dt` objective-check signature across the 16 level files, `dataBlockHeaderSize` moved to `provisional.ld` |

Gate passed; `match_queue.py`: 3 functions left (unchanged).

The five kept tricks in ISSUES section 11 and U8 went to the owner (settled in the next subsection). Optional follow-ups the workers proposed, not applied: one `u16[]` declaration for `D_main_bss_80139870` in a header
(drops local copies in 4 files), a `FrameTimeAccum` struct in `display_list_builder.c`, a `--by-address` option for
`check_func.py`.

Lessons added to the depth worker brief ("Replacing matching tricks") and the breadth brief (struct view cast instead
of an `__asm__` alias).

### Owner decisions on section 1 (2026-12-06, same branch)

The owner asked for the five kept tricks and U8 to be investigated, and approved `-fno-builtin` for C19. Five
investigator agents, one per file, each with the permuter on a hand-built target from the matching C:

| Item | Outcome |
|---|---|
| `musyx_synth.c` duplicated-arm `if (array)` (2 functions) | **Removed**: the MusyX 14-bit controller setter; its hoisted invariants lower loop.c's move threshold |
| `controller_si_polling.c` `STOP_RUMBLE_MOTOR` | **Removed**: the store common to both arms written once after the join |
| `menu_screens.c` U8 unset variable | **Removed**: `0x40U` literal, alpha set through an inline with an `s8` parameter |
| `mesh_objects.c` nests in `rebuildMeshInstanceNodesInline` | Kept: global-alloc needs ~21 weighted refs on `count`; best trick-free 23 (registers only) |
| `display_list_builder.c` empty `do {} while (0)` | Kept: a sched priority no rewording changes; best trick-free 2 |
| C19 library prototypes | **Fixed**: `-fno-builtin` for `asset_dma_manifest.c` and `save_eeprom_pak.c`; the six files include `compiler/gcc/string.h` or `PR/os_libc.h` |

Gate passed; the 3 drafts compile. The owner accepted the two remaining tricks with `TODO(revisit)` (marked in the
C). Lessons added to the depth worker brief ("Replacing matching tricks").

### B12-B15: one declaration per object (2026-12-06, same branch)

B15 (`resource_tracking.c` field pairs as arrays) and B14 (thread stacks `preNmiThreadStack`/`viRetraceThreadStack`
in `provisional.ld`) by the orchestrator; B12 (`song_slots_cues.c`, `craft_select_menus.c`: 88 bounds warnings to 0)
and B13 (`display_list_builder.c`: `struct FrameRenderState` over `8011A870`, the light array, 6 warnings to 0) by two
Opus workers. Every changed function differed from the old refs only by relocation name. Gate passed. Then, on the
owner's go-ahead, `FrameRenderState` moved into `include/main/bss_801128E0.h` and its separate field symbols
(`8011A890`, `898`, `899`, `89A`, `8A4`, `8B4`) went from the header and four other files; one
`buildAndRegisterDefaultMaterial` read uses the file's `frameStateU16` accessor to keep its own `lui/lhu`.

### ISSUES section 5 settled (2026-12-06, same branch)

Six read-only Opus investigators, one per group of section 5 items, each checking the C, the target assembly and the
shipped data extracted from the ROM (cutscene, HOB and DAT files). Reports: `docs/code_audit/phase4/section5.md`.

- **Not a problem** (section 8): P3b, P6b, P9, P11, P12, P13, P14, P15, the `shutdownFormatMessageWorker` half of
  P2a, P8-D2-5; also `spawnInheritedNpcVariantC` (section 4) is not reached and the power generator coil index is
  always in range.
- **Original game bugs, commented in the C** (section 4): `tickSpeechSubsystem` drops a clip and reads index -1
  (reached in normal play, was P5c); `teardownGridLayerWorker` (was P2a, not reached by timing);
  `allocObjectPoolNode` never uses slot 3 (reached, harmless) and does not check its block `rs_malloc`;
  `findProbeNpcHit` gets an 8-byte reply to a 4-byte query (reached, harmless, was P8-D2-3);
  `reinsertNpcIntoSortedFreeList` keeps the deferred-destroy bit (needs eviction).
- **Left in section 5**, all needing an emulator measurement: whether the 192-context NPC pool ever fills (P10, A3),
  World Devastator children outliving it (A4), the menu format worker's reply race (AF2), heap exhaustion in the
  object pool (A1-pool).

Comment-only source changes; ROM hash unchanged, the five files `OBJECT MATCH`.

## Documentation consolidated (2026-12-06)

Branch `claude/code-audit-2`. The process documents had grown to more than forty files. Merged: the breadth and depth
worker briefs into `matching/WORKER_BRIEF.md`; the two hand-offs and `DRAIN_TODO.md` into `matching/HANDOFF.md` (its
"Header declarations that are wrong" list re-checked: seven workarounds live, eleven fixed); `MUSYX_PLAN.md`,
`port_pass/` and `RENAME_PLAN.md` into this file; the 22 phase 4 audit reports into seven
(`code_audit/phase4/README.md` indexes them). Moved: `breadth_pass/reports/` to `matching/reports/`,
`BRANCH_SUMMARY.md` to this file. `ROADMAP.md` rewritten short (phases with dates, what is left, the gate); the README
progress table re-measured (3 of 2,216 functions in assembly). Dropped as stale: November queues, counts and
reservation lists, finished-pass costs, the port-pass candidate CSV.

## Declaration wave: high-class functions (2026-12-06)

Branch `claude/code-audit-2`, roadmap step 1 (ISSUES section 6). The orchestrator put one prototype per function in
its owning header for the 27 high-class symbols (three new headers) and retyped six definitions; five Sonnet workers
then removed the local copies from 54 files, with casts where a file uses its own view struct. Two kept copies were
revisited: `findNpcInScaledBoxRegionExcludingPair` was fixed in the definition (an `s32` parameter narrowed into a
local), so `guided_effect_npcs.c` includes the header again; `initVideoBootWrapper` stays a kept copy in
`boot_threads.c` (DIFF 22 either way). High class 27 to 1; globals high 21 to 20 as a side effect. Details and the
other exceptions are in ISSUES section 6. Lessons: the brief ("Types, addressing and expressions", narrow
parameters) and the hand-off ("A declaration wave").

## Declaration wave: high-class globals (2026-12-06)

Same method as the functions wave. The orchestrator declared 17 globals once each in the bss headers, moved
`struct UnkLevelDat` into `bss_80136FD0.h` and defined `osMemSize` in `provisional.ld`; five Sonnet workers removed
the local externs from 51 files (about six minutes). `boot_threads.c` and `fatal_error_halt.c` differed from the old
refs only by the relocation name (`osMemSize` against `D_80000318`); the full build matched and the refs were
re-snapshotted. One kept copy (`D_main_bss_80130B58[]` in `attached_sound_emitter.c`, DIFF 9 as a scalar). High-class
globals 20 to 3; the two struct-view globals are left for a pass of their own. Details in ISSUES section 6.

## Shared structs for two globals (2026-12-06)

The two high-class globals read through per-file struct views. `D_main_bss_80136DC0` (the orchestrator): every view
was a renaming of `struct hmp_context` offsets, so the 84 uses were rewritten to its fields by script and all ten
files matched at once. `D_main_bss_80138D18` (one Opus worker, about 11 minutes): 18 views merged into
`struct SceneViewSlot` in `include/main/scene_slots.h`; flat camera fields gave DIFF 51 in
`initPlayerVehicleStateTables`, which keeps a pointer to slot+8, so the camera is a sub-struct. About 40
`(struct UnkEffectObject *)` casts in `effect_objects.c` went with the move of that struct into the header. 59 includers
checked, gate passed. High-class globals 3 to 1.

## Declaration wave: medium class (2026-12-06)

Integer width and signedness mismatches, 27 functions. Three Sonnet workers, each owning a family of symbols with both
their definitions and callers (about four minutes each). 26 fixed; six definitions retyped to what the callers'
code shows, including `initVideoBootWrapper`, which the high-class wave had left as a kept copy: narrowing every
parameter into a local of the old type, with the parameters typed as the caller passes them, matched both sides.
One worker stopped with background work still running and was stopped before the gate. Medium class 27 to 1
(`load_hmt_and_hob`). Details in ISSUES section 6.

## Declaration wave: low class (2026-12-06)

Pointer-type, qualifier, array-bound and `()`-list mismatches: 85 functions and 27 globals across about 75 files.
Too many symbols for the orchestrator to write every prototype, so the wave ran in two phases. Phase A: three Sonnet
workers owned the defining files and headers and wrote one declaration per symbol from the definition (about four to
25 minutes). Phase B: five Sonnet workers on disjoint sets of user files deleted the local copies, included the
headers and cast at the calls (about four to seven minutes). The orchestrator's review corrected two phase A types
that did not follow the reference (`D_main_bss_8010FCB0` had become `u8 *`, `801398C0`/`80139920` `u8[]`, which
had forced odd code in a user), then fixed six files no worker owned. Low class 85 + 27 to 0. Details in ISSUES
section 6.

## Portability tranche 1 (2026-12-06)

The start of ISSUES section 7, done by the orchestrator alone in 20 source files and 8 headers. Every call now has
a declaration in scope (clang `-Wimplicit-function-declaration` 37 to 0), and every function-pointer type error is
gone (21 to 0): callbacks take the signature of the pointer they are registered through. Two large NPC handlers
changed register allocation that way and are cast at the registration instead. `-Wint-conversion` errors went from
257 to 264, because the newly declared calls are now checked. Details and the method in ISSUES section 7.

## Portability tranche 2 (2026-12-06)

The clang `-Wint-conversion` errors, 350 to 0. The 264 counted before was capped by clang's 20-errors-per-file limit;
the audit's warnings pass now runs with `-ferror-limit=0`. The orchestrator retyped about 20 callee parameters
(headers and definitions) and stripped the `(s32)` casts at every caller with a small script, then fixed the
explicit-cast cases. Four Sonnet workers then took the NPC files in parallel (`npc_wingman`, `npc_turret`, the tank
and probe droids, ten small mission files), using a shared `struct NpcRenderMsg` the orchestrator added to
`npc_slots.h` first. Each worker took one to two minutes; no fix needed a matching trick, and every retype
matched at the first try. Clang now reports no errors at all. Details in ISSUES section 7.

## File renames (2026-12-06)

Branch `claude/rename-source-files`, merged as PR #15. The C files that were named by ROM offset now have
descriptive names. The proposal was written on 2026-12-01 and re-checked against the code on 2026-12-06, when all but
three functions were in C. The mapping below is final: it traces every new name back to its splat segment and ROM
offset, and older docs and commits that quote an offset can be read through it. Nothing here was checked against the
game itself.

### How the names were chosen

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

### Changes from the 2026-12-01 proposal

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

### What the rename touched

`roguesquadron.yaml` (code, rodata, data and bss entries), every `INCLUDE_ASM` / `INCLUDE_RODATA` path and
`#include`, `include/<segment>/<file>.h` and its include guard, the `Makefile` compiler pins, `provisional.ld` and
`roguesquadron.ld`, the per-file reports in `docs/matching/reports/`, and the other docs and tool docstrings.
Then a re-split, a clean build (ROM sha1 `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`), `check_func.py --snapshot`
and `check_all.sh` (157 files, 0 failing).

### Mapping

#### `src/main/` (70 files)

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

#### `src/zlib/` (8 files)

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

#### `src/mission_overlay/` (69 files)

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

#### `src/menu_overlay/` (9 files)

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

#### `src/cinematic_overlay/` (1 files)

| Old name | New name | Confidence | Functions | Key functions | What is in it |
|---|---|---|---:|---|---|
| `1381D0.c` | `cutscene_player.c` | High | 63 | `cinematicLoopBody`, `load_cutscene`, `sampleTrackKey` | cutscene loading, slots, effect dispatch (3,808 lines) |

## Naming waves (2026-12-06)

The naming plan in [`ROADMAP.md`](ROADMAP.md#naming-and-documentation-plan), run on branch `claude/naming`. Each
wave: workers propose global names read-only (`docs/matching/NAMING_BRIEF.md`, phase 1); the orchestrator reviews,
applies them with `tools/rename_symbols.py`, re-splits and gates; the same workers then name parameters, locals and
file-local fields, write top-of-file comments (phase 2) and list wrong existing function names and shared-header
field names; the orchestrator applies the function names as a second batch and one agent renames the shared-header
fields. The commit message of each wave lists its global renames.

- **Wave 0.** `tools/rename_symbols.py`, `tools/naming_progress.py`, the naming brief, and 29 of the 30
  most-referenced globals.
- **Wave 1, rendering** (16 files, 6 workers). 274 globals, 159 wrong function names (the "effect object" code is
  the camera system, `font_and_player_anim.c` is fonts and text, the display-list "heap" helpers are chunk
  allocators), and the fields of `FrameRenderState`, `CameraObject` (was `UnkEffectObject`), `Font` (was
  `someFontThing`), `MeshInstance` (was `D_main_bss_801394E8_type`), `meshdef1` and `timeSnapshotFiller_arg0`.
  Lessons: workers find more wrong existing names than `D_*` names, so the brief asks for them in phase 1; two
  workers gave the same name to different symbols three times, so `merge.py`-style duplicate checks come before
  `rename_symbols.py`; renaming a shared-header field is safest by renaming it in the header and following the
  "has no member named" compile errors, which find exactly the uses of that struct.
- **Wave 2, terrain and level data** (21 files, 6 workers). 171 globals and functions from phase 1, 28 wrong
  function names from phase 2, and the fields of `hmp_context`, `LevelDat` (was `UnkLevelDat`),
  `hmp_related_linked_list`, `SegmentSphereHit`, `heapBlockHeader` and `ServiceMessage`, with tags `ManifestSegment`,
  `AssetHandle`, `AssetRequest`, `HeapFixedRegion`, `DataBlockHeader` and `GlowNode`. Finds: `grid_layer.c` is the
  level's animated water, `grid_cell_mesh.c` is terrain vertex lighting, `sky_and_walker_effects.c` is the sky, and
  the "cutscene actor" handler is the terrain renderer. Lesson: phase 1 of the next wave can run (read-only) while
  this wave's workers are in phase 2; only the applies and gates have to wait for a quiet tree.
- **Wave 3, NPC system** (41 files, 10 workers). 292 globals and functions from phase 1, 117 wrong function
  names from phase 2, and the fields of the NPC slot context (`D_80130BB8_type`: `ctx`, `frame`, `mesh`, `object`,
  `flags`, `slot`...), its slot nodes and iterator, `GlowNode`, `CraftNpcCtx` (the craft shadow) and
  `inner_player_struct.npcSlot`. Finds: `npc_mounted_animation.c` is music zones, `hangar_display_npc.c` is the
  cockpit model, `textured_effect_npcs.c` is the World Devastator and its turrets, the "spline walker" handlers
  are craft shadows, and the "anim substruct" helpers are the NPC gun fire cycle. Lesson: a renamed overlay
  symbol whose symbol-file entry has no `segment:` attribute keeps its auto name in the split (the shared overlay
  vram makes splat ignore it), so the link fails; `rename_symbols.py` now adds the attribute.
- **Wave 4, player crafts, physics, HUD, targeting** (18 files, 7 workers). 237 globals and functions from phase 1,
  5 wrong function names from phase 2, and the fields of `inner_player_struct` and `player_struct`, the HUD context
  and cockpit part (tags `HudContext` and `HudCockpitPart`, were `func_800C0084_type`/`_d84_type`), `hud_struct`,
  `struct Radar` and `demoInput`. The nine crafts share one scheme: `player<Craft>UpdateFlight`, `UpdateWeapons`,
  `FireBlaster(s)`, and `g<Craft>ShotScale`/`CraftAnimList`/`CockpitBlasterOffsets`. Finds: `unidentified_0E4C70.c`
  is static structures, `player_hud_tracking.c` is controller input and demo playback, and the rumble patterns.
  Lessons: per-craft workers each invent a scheme, so unify them at review; symbols that alias fields of
  `gMissionState`/`gGameSettings` are named `g<Struct><Field>` (applied in wave 6).
- **Wave 5, audio** (14 files, 5 workers). 516 globals and functions from phase 1, 27 wrong function names from
  phase 2, and the fields and tags of the song sequencer (`include/sng.h`: `SeqInstance`, `SeqTrack`, `SeqPattern`,
  `SeqNote` and the SNG file records), the boot audio config (`game_config_0x1C`), the MusyX 3D-audio types
  (`SndEmitter`, `SndListener`, `SndFVector`), the speech streams and `VoiceLineSequence`. The audio files are
  Factor 5's MusyX, so most names are the SDK's (`synthHandle`, `macHandleActive`, `hwDisableIrq`, `HandleNotes`,
  the SYNTH_VOICE fields). Finds: `voice_decode.c` is a GSM 06.10 decoder, `sndInit`'s argument is the voice count
  (the symbol comments still called it a display mode), `isSpeechBusyOrQueued` returned 1 when idle (now
  `isSpeechIdle`), and `applyQueuedLevelSong` assigns inside an `if` (possibly an original bug).
- **Wave 6, menus, hangar, save, controller** (15 files, 5 workers). 449 globals and functions from phase 1,
  20 wrong function names from phase 2, and the fields of `GameSettings`, the save records (`account_data`,
  `gSaveDataBody`), the boot config (`videoMode`, `soundConfig`, `memoryConfig`), `some_texture_context`,
  `ui_element.tileRows` and the tags `RumblePakSlot` and `DropShadow`. Symbols that alias fields of
  `gMissionState`/`gGameSettings` are named `g<Struct><Field>` (`gGameSettingsMusicVolume`). Finds:
  `craft_select_menus.c` is the bridge level select, `model_viewer.c` the mission intro crawl,
  `format_text_elements.c` the backdrop JPEG decode worker, screen fade and drop shadows; several menu struct
  tags named after crafts were the letter wheel, screen wipe and save slots; the "EEPROM" Mempak path is the
  Controller Pak and is never selected. Lesson: names the linker map does not have (bytes inside a sized data
  symbol listed in `undefined_syms_auto.txt`, C statics) are renamed by hand; stage `undefined_syms_auto.txt`
  before the post-split `git checkout` so the restore keeps the edit.
- **Wave 7, cinematics, mission flow, objectives** (31 files, 5 workers). 431 globals and functions from phase 1,
  23 wrong function names from phase 2, and the fields of `LevelObjectiveScript` (was `D_8010A450_type`,
  `handlePlayerRespawn`), `MissionState.missionResult`, `ServiceMessage`, the rest of the boot config and the
  service worker record (`ServiceWorker`). Level scripts use `lvN_` functions and `gLv<N>` globals (two of three
  level workers chose the level index, and `gLvK` keeps level globals apart from the AT-ST NPC's `gAtSt*`); every
  level's slot-1 function is `lvN_handlePlayerRespawn`. 207 stale symbol-file entries for mission-overlay addresses
  without a `segment:` attribute (never applied) were deleted. Finds: `cinematic_camera.c` is the snowspeeder tow
  cable, cutscene "action slots" are the X-wing wing moves, the level 3 special cutscene is the ending with the
  medal tier and level 0x13 type 2 the boot logos, and mission flow runs from event-request bits
  (`gMissionEventRequests`) and a mode (`gMissionMode`). Lesson: splat does not apply symbol names in the
  hand-written entry segment, so `func_entry_80000400`/`8000040C` keep theirs.
- **Wave 8, leftovers** (5 workers across the whole tree). 150 globals and functions: 63 level-script callbacks
  named from their voice lines, `zlibVersion`, 60 overlay globals (31 rodata name strings) and 24 main globals;
  zlib's last parameters take zlib's names. Header fields and tags: `GlowNode`, `CraftShadow` (was `CraftNpcCtx`),
  `CameraObject`, `SndEmitterNode` (was `factor5_list_node`, MusyX SND_EMITTER), `TextureContext`, hob.h
  (`parent`/`firstChild`, `material`, `namedEntryTables`), `inner_player_struct`, `GameSettings`, `SaveDataBody`,
  `NpcContext` (was `D_80130BB8_type`), `NpcSlotLink`, the cutscene file records and others. Left on purpose:
  rodata constants of functions still in assembly, padding words, write-only globals, and fields whose fix is a
  type change (packed medals, `hud_struct.unknown_words208`...), listed for later. Finds: several globals are
  aliases into arrays (`D_menu_overlay_800CD774` is `gHangarCamWatchPositions - 0xC`), `GameSettings.languageSelect`
  sits at the wrong offset (the code uses 0xA8), and the NPC context member called `path` is the craft shadow.
- **Wave 9, leftovers after the data wave** (2026-12-13, branch `claude/naming-leftovers`, 11 workers: Opus for the
  files with hundreds of `unkXX`, Sonnet for the rest). The data wave had put about 300 `D_*` definitions into C;
  nearly all turned out to be padding, instruction words split as data, write-only bss or compiler constants that
  only `8F970.s` reads, so only 56 names were applied: the font descriptors and glyph-width tables
  (`gFontItalic35`...), the per-craft camera defs, cockpit light lists and hangar voice-clip lists, and 8 wrong
  names (`getObjectNpcTypeId` is `getActorTargetSlot`, `tickMenuOptionEntry` is `updateNoControllerNotice`,
  `extrapolateNpcPositionForCurrentMode` is `spawnNpcHitImpactEffects`, the menu "song configs" are echo configs).
  The bulk was phase 2: `unkXX` in `.c` files fell from 2,788 to 648 (world_devastator, menu_screens,
  cutscene_player, hangar_scene, the vehicle NPCs and the effect templates), about 70 file-local struct tags lost
  their offset or `Unk` names (the MusyX tables take the SDK names `DataTab`, `LayerTab`, `SdirTab`, `FxTab`...),
  and `ActorObject`, `GlowNode` got shared-header names. Main files that read `gMissionMode`, `gMissionFlags` and
  `gMissionEventRequests` through `undefined_syms_auto.txt` aliases now use the names. Finds: message 0xA has two
  layouts, `GuidedSetMsg` for cues 0xA/0xB and `CueSetMsg` for cues 4/5; `buildSongTempoSchedule` (8F970) builds an
  echo delay line. Lesson: an `extern` of a bss global in a header its defining file includes moves that global to
  the front of the file's `.bss` (`gControllerBindings` jumped 0x178 bytes), so the alias `D_8010BE18` stays.
- **Wave 9 follow-up** (same day, 4 workers). The open items it left were closed with type changes, each checked by
  `OBJECT MATCH` and the full hash: `SeqInstance` gets `trackMute[2]`, `tickFrac`, `tickStep`, `halfTickStep`,
  `bpm` and its cross-fade tail (`struct SongCmd crossInfo`, `crossSeqIdPtr`, `crossActive`), so `song_sequencer.c`
  lost its union view; one `struct EchoConfig` (`include/echo_config.h`, tap arrays as arrays) replaces the menu
  and intro crawl copies, and the 8F970 functions are `configureEchoDelayLine` / `setEchoConfig`, called through
  `setEchoConfigIfSynthActive`; `CutsceneEmitterTemplate` splits into `cullRadius` and `pos[3]`;
  `TextureContext` gets `imageWidth` / `imageHeight`; `IdleCameraArgs` starts with the `CameraSetup` pointers;
  message-0xA floats are `f32`. `gHomingCueTurnRate` / `setHomingCueTurnRate` are `gHomingShotMaxSpeed` /
  `setHomingShotMaxSpeed` (the only reader sends it as `GuidedSetMsg.maxSpeed`). The last five `main` aliases
  (`D_8010BDD8`, `BE18`, `BE1E`, `BE38`, `BEA8`) are gone: `effect_objects.c` declares `gStickNormalized`,
  `gControllerBindings` and `gButtonHoldTime` itself with the defining types, which keeps their bss order. Find:
  `npcTieVariantTickEffects` sends a homing shot three unset message fields (ISSUES section 4).

## Last declaration copies, C15, C20 and B11 (2026-12-07)

Branch `claude/issues-2-4`. The generated `declaration_mismatches.md` is empty: `attached_sound_emitter.c` reads
`gGameSettings.cheatCodeFlags[0]` (a member keeps the array copy's schedule), and `load_hmt_and_hob` has one
prototype, with the hangar's one `0x8000` call through a cast function pointer because the original files disagree
on the parameter's width. C15: `pushSndGroup` takes `s32`, so the song preload calls it plainly. C20:
`getGlyphTextureIdA` takes the character as `s32` and narrows it. B11: five workers gave the objects that lead with
a frame a frame member (wingman and TIE contexts, phased craft, static structures, the World Devastator family),
made `Struct3f` vectors unions with `f32 v[3]`, and laid `gHangarView` out as one 0x5C struct with the camera tables
indexed from their real base. GCC bounds diagnostics 26 to 11 (the rest are `Mat4x3` false positives and one
unrelated `char *[1]` read); clang `-Wincompatible-pointer-types` 1,164 to 1,044. Hash, `check_all.sh` (157 files,
0 failing) and the decls audit pass. Lessons: `matching/HANDOFF.md`, "A declaration wave".

## libultra from source (2026-12-07)

Branch `claude/libultra`. libultra is compiled from the `ultralib` submodule instead of splat's assembly: version
2.0I, the final-ROM build (`-D_FINALROM`, with `-DF3DEX_GBI`), IDO 5.3 (`ido-static-recomp`, downloaded by the
`Makefile` into `tools/compilers/ido5.3`), with ultralib's version-I flags and its modern-linker fix-ups
(`set_o32abi_bit.py`, `strip -N`, no `.mdebug`). How it was settled: every one of the 115 code files was compiled
and its `.text` compared with splat's object. With 2.0I and plain flags, 65 were identical; the `_FINALROM` build
removed the partner-tools code from `exceptasm`, `initialize` and `timerintr`, and `F3DEX_GBI` gave `sptask`'s
yield size (0xC00); after that, 66 were identical and 48 differed only in relocations (constants for hardware
registers, section-relative references, `__osContPifRam+0x3C` against a splat label). `mtxutil` is followed by 96
zero bytes the 2.0I source does not produce (an `. += 0x60` in `provisional.ld`). The bss needed no new layout:
each object's `.bss` replaces the per-file `.bss` splat already split, in the same order (`kdebugserver` holds
only `__osThreadSave` in a final-ROM build). `provisional.ld` names `build/ultralib/<dir>/<file>.o` for all 121
files (115 with code, six data-only); the Makefile builds exactly those and no longer assembles `asm/libultra`
or `asm/data/libultra`. Clean build hash and `check_all.sh` (157 files, 0 failing) unchanged.

## macHandleActive (2026-12-07)

`macHandleActive` (`main/musyx_synth`, 953 instructions, the last giant) matches. Two functions are left in assembly:
`destroyCutsceneEntryEmitter` and `mat3x3InverseInto`.

The draft had been at score 58 since wave 16 because the default case's `done = 0` block has to sit last without
jump2 cross-jumping other cases into it. The known fix, a union local initialised in the default case, left a
`(clobber (reg))` that cross-jumping cannot pass, but cost a stack slot. The `.lreg` dump showed the reason: a
register that appears only in a CLOBBER has no register class (`ST_REGS or none`). Clobbering the existing local
`word` (now a one-member union, assigned `(MacroWord){ 0 }` in the default case) gives the clobber a register for
free, and as a second set of `word` it also settled the loop-top rows. The owner approved the trick the same day; it
is marked `TODO(revisit)` and listed in `ISSUES.md` section 11. The lesson is in `WORKER_BRIEF.md`, "cse, combine and
jump".

Also tried that day, without a match (details in the reports' and the roadmap's notes): a 96-setting compiler and
flag sweep of the three files, 12 shapes of `destroyCutsceneEntryEmitter` (best 8, unchanged), and three batches of
shared-temporary variants of `mat3x3InverseInto` (4,044 compiles; best 24 with the `neg.s` kept, against the draft's 12).

## destroyCutsceneEntryEmitter (2026-12-12)

`destroyCutsceneEntryEmitter` (`cinematic_overlay/cutscene_player`, 38 instructions) matches; the cinematic overlay
is fully in C. One function is left in assembly: `mat3x3InverseInto`.

The draft had been at score 8 since wave 20: the `0xFFFF` constant, a set-once register whose length local-alloc
doubles, lost `s0` to the slot id. The union-constructor clobber from `macHandleActive` is a set and a reference that
costs no code, so two of them on a union holding the constant lifted its priority past the slot id's. Two smaller
differences then showed (the address temporary's register and one instruction's place) and fell to an always-false
NULL check on the entries pointer and an index copy. The owner approved the three tricks together; they are marked
`TODO(revisit)` and listed in `ISSUES.md` section 11, and the lessons are in `WORKER_BRIEF.md`, "Register
allocation".

The same clobber does not help `mat3x3InverseInto`: gcc 2.7.2 gives a one-float union or struct an integer mode, so
the clobber lands on an integer copy of the product, costs an `mfc1`, and the negation is still folded (512 variants,
best 27 at 132 instructions).

## mat3x3InverseInto: every function in C (2026-12-12)

`mat3x3InverseInto` (`main/math_vec_trig`, 132 instructions) matches with no trick. `match_queue.py` reports 0
files, 0 functions left.

The function had matched only without `-ffast-math`, in a file pinned to that flag for ten other functions. A search
for sister decomps found none for the other Factor 5 games, but the MusyX decomp has the same routine
(`salInvertMatrix`) with a plain `-(a - b)`. A file split by flags was the next idea and the layout ruled it out: no
padding in `.text` or `.rodata` at the boundaries, so it was one source file with one flag set. The other reading
held: without the flag, the ten functions match once three `sqrtf` calls use the existing `sqrtfAsmMovable` helper
and three half-angle expressions multiply by a folded constant. `-ffast-math` is no longer used anywhere in the
build. The lesson is in `WORKER_BRIEF.md` and `HANDOFF.md`.

## Housekeeping batch (2026-12-12)

Branch `claude/housekeeping`. No byte of the ROM changed.

**File renames.** Nine files whose name had stopped describing them, found by the naming waves (README, "Code
architecture"). Every reference in `roguesquadron.yaml`, `provisional.ld`, `roguesquadron.ld`, `#include` lines,
include guards, `INCLUDE_ASM` paths, per-file reports and docs changed with them; this file keeps the old names.

| Old name | New name | What it is |
|---|---|---|
| `mission_overlay/cinematic_camera` | `tow_cable` | the snowspeeder tow cable |
| `mission_overlay/unidentified_0E4C70` | `npc_static_structure` | the static-structure NPC |
| `mission_overlay/hangar_display_npc` | `cockpit_model` | the cockpit model NPC |
| `mission_overlay/npc_mounted_animation` | `music_zones` | music zones |
| `mission_overlay/player_hud_tracking` | `input_and_demo_playback` | controller input and demo playback |
| `main/textured_effect_npcs` | `world_devastator` | the World Devastator, its turrets, shield generator and vortices |
| `main/sky_and_walker_effects` | `sky` | the level sky |
| `menu_overlay/craft_select_menus` | `bridge_level_select` | the bridge level select screen |
| `menu_overlay/model_viewer` | `intro_crawl` | the mission intro crawl |

**Types.**

- `account_data` bytes 0x06-0x0A are `packedMedals[5]` (2 bits per level, 19 levels); `parseAccountDataBytes` and
  `packAccountProgressBits` index it instead of casting the struct to bytes.
- `SaveDataBody.unkA3[8]` is `unlockBits[8]`. Its byte 5 (0xA8) is where the language is saved, and byte 6 the
  Expansion Pak flag; the field named `languageSelect` at 0xAB was never used and is `unkAB`. The roadmap's "wrong
  offset" note meant this: `GameSettings.languageSelect` at 0x06 is right. Extro unlock bits could reach byte 5; that
  is ISSUES section 5, "U-bits".
- `CutsceneEntry.unk0BC[0x80]` is `struct SndEmitter emitter` (0xBC), `u8 soundVolume` (0x100) and `struct GlowNode
  glow` (0x104); all 26 uses in `cutscene_player.c` lost their casts.
- `CraftShadow` embeds the engine's own structs from `hob.h`: `struct meshdef0_inner node` (0x20, the scene node; the old `posX/posY/posZ` are `node.mtx[3]`), `struct meshdef1 mesh` (0x6C) and `struct facegroup faceGroup` (0xC8). Only `craft_npc_spawning.c` reads them.
- The unused `struct D_main_bss_801375D8_type` left `dat.h` (the global is `gLevelDat`).
- Already settled before this batch: `inner_player_struct.cockpitNpcSlot` at 0x28E, `SeqInstance.unk110[6]`, and
  the alias symbols (`D_menu_overlay_800CD774` is gone; `gCutsceneShadowDrawList` and the two preset-mode tables
  are referenced from no C).

**Documentation.** The seven hand-written assembly blocks in `main` are described in
[`hand_written_asm`](hand_written_asm/hand_written_asm.md): what each holds, and the signs that rule out the
compiler (`$at` used as a register, 64-bit `ld`/`sd`, `bal` to read the program counter).

## Data and bss in C (2026-12-12 to 12-13)

Branch `claude/data-bss`. All game data, rodata and bss in `main`, the three overlays and `zlib` is now defined in
the C file that owns it and linked from the C objects. Every wave ended with the hash matching. Left in splat's
assembly on purpose: libultra's (built from `ultralib`), the data of the hand-written segments (`8F970`'s bss,
`A2360`, `A2380`, `A2390`) and `main/381C0`, an unreferenced table whose owner the link order cannot decide.

**New tools.** `tools/data_queue.py` (with `tools/data_owners.txt`) lists what is still in assembly, proposes owner
ranges for a bss blob, and `--check` rejects a range that is not 16-aligned or does not tile its object, and any
C-defined symbol still assigned in `undefined_syms_auto.txt` or `undefined_funcs_auto.txt`. `check_func.py` absorbs
the split asm pieces a file replaces, so one file can be checked without a full build. `modern-asn64.py` gives small
commons their natural alignment.

**Lessons.**

- Main's bss was one splat blob per range with several owners. Alias symbols (`D_main_bss_<addr>` used as a part of a
  bigger object) became struct fields; the other files now read the field instead of the address.
- Bss order is the order of first declaration in the file, so the first `extern` or definition a file sees fixes the
  object's place. Statics come before globals in the object, so a file that mixes them cannot use `static`.
- Filler bytes between objects are genuine: do not delete them or shrink an array to hide them. They are part of
  the original layout.
- When the original code loads a sub-object name as its own symbol (`curSeqIdByte` inside `curSeqId`), the C keeps
  an `extern` and a `provisional.ld` assignment resolves it (`curSeqIdByte = curSeqId + 3;`). The `addend:` line in
  `reloc_addrs.txt` is for references from hand-written asm (`synthInfoPbInfo` in `8F970.s`).
- A converted symbol left in a linker symbol file silently overrides the C definition, so a misplaced object still
  links to the right address. That is why `--check` looks for it.
- The shared `include/main/bss_*.h` headers are gone. Declarations are `extern` in the owner's header; types that
  several headers need (`video_types.h`, `scene_slot_types.h`) sit in types-only headers so the include order
  cannot break the declarations.
- Data used across segments (`9EAE0`, `9F850`, `80130B10`, `80130BD0`) stays global with an `extern` in a shared
  header.

A tidy-up followed: `data_queue.py --check` now fails when `mips-linux-gnu-nm` or the built objects are missing, `gXWingCameraDefs` and `gCutsceneCameraItemName` got one shared declaration each, and the leftovers are listed in `code_audit/ISSUES.md`, "Left from the data and bss wave".

## Asset extraction (2026-12-13)

Branch `claude/asset-extraction`. The data blob (`0x144340` to the ROM's end) is no longer one splat `bin`:
`tools/extract_assets.py` unpacks it on the first `make` into `assets/blob/` (804 decompressed files, `layout.json`,
and in `zz/` the 131 original zlib streams Python's zlib does not reproduce), and `tools/pack_assets.py` packs it
back on every build into `build/assets/the_data_blob.bin`. The hash matches, an edited file repacks with everything
after it moved, and `tools/test_assets.py` (18 tests) includes a byte-for-byte round trip of the real blob. Design
and plan: `docs/superpowers/specs/2026-12-13-asset-extraction-design.md`, `docs/superpowers/plans/2026-12-13-asset-extraction.md`.

**Lessons.**

- The layout follows rules, so nothing positional needs recording: assets in manifest order at 8-byte alignment
  with zero padding, `compressed_size` = stream + 10, directory sizes derived from their descendants
  (`data_blob.md`, "Layout rules"). The one exception, `data/sound`'s `decompressed_size` 3,240 above the rule, is
  kept as a recorded difference so an edit does not lose it.
- The 10 bytes past each stream overlap the next asset, and for the last asset of a block they reach into the
  manifest: slicing a block at `block_size` breaks the last stream. Only the real-ROM round trip caught it.
- 534 of 665 streams are Python zlib level 9 (zlib 1.3 in WSL). A different zlib (zlib-ng) would silently change
  them, so `layout.json` keeps each stream's sha1 and the packer stops with "zlib output differs" instead of
  building a ROM that does not match. Re-extracting under the new zlib saves those streams in `zz/`.
- splat's re-split leaves `assets/blob/` alone, so edits survive it; `make` only extracts when `layout.json` is
  missing.

## Image converter (2026-12-13)

Branch `claude/image-converter`. `tools/convert_images.py` writes the game's images to `assets/png/`: 1,777 HMT
textures, 251 images from 105 full-header files, 54 extra greyscale layers and 61 JFIF files, decoded by the rules of
`parseImageFile`, `packTlutEntriesRgba5551` and `loadTextureToMemory` (`texture_loader.c`); `image_files.md` has the
table. `tools/test_convert_images.py` has 31 tests. Spec and plan: `docs/superpowers/specs/2026-12-13-image-converter-design.md`,
`docs/superpowers/plans/2026-12-13-image-converter.md`.

**Lessons.**

- The matching C settles format questions the old notes guessed at: the flags are the top bits of the 16-bit
  `flags_type` word, the "always 1" byte is the mipmap count and "bit depth" is the extra layer's size shift, type 3
  is RGB888 unless alpha is embedded, and the HMT texture count is a u16.
- Follow the game's loader for containers too, not just pixels: full-header chains step by `(size + 7) & ~3`. A parser
  that required an exact chain silently missed 13 files; the review caught it by reading `loadAssetAndIterateSubchunks`.
- Report what a classifier rejects when it half-matches, or coverage gaps stay invisible.
- `koelsch_HMT` is the Naboo Starfighter's texture file, encrypted with the cheat hash (`decrypt_ns_hmt`).

Left from the review (none changes today's output): keyed I4 at odd widths is skewed by the game (it advances
`w >> 1` bytes a row; `radardish_HMT` `sensor.0`), the type 3 keyed next-pixel bug is not in the doc table, a zero
offset is read as a real one (the game treats it as NULL), an HMT texture offset of 0 is not handled, a bad layer
drops its good main image, old outputs stay in `assets/png/`, and names keep 32 bytes where the game keeps 16.

## Thor port milestone 1: native compile (2026-12-13)

Branch `claude/ayn-thor-native-port-d5f197`. Design: `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`;
plan: `docs/superpowers/plans/2026-12-13-thor-port-m0-m1-native-compile.md`. Every game C file now compiles with
clang 18 (`port/CMakeLists.txt`, object library `rs64_game`, 157 of 157), with the ROM hash and `check_all.sh`
unchanged. The shared changes: `INCLUDE_ASM` / `INCLUDE_RODATA` expand to nothing under `TARGET_NATIVE`; the 49
local copies of `fabsfAsm` / `sqrtfAsm` / `sqrtfAsmMovable` became one header, `include/fp_asm_helpers.h`; the
15 rodata padding blocks and `video_scheduler.c`'s two microcode address initialisers sit in `#ifndef` /
`#ifdef TARGET_NATIVE`. Port-only shims: `port/include/PR/ultratypes.h` (fixed-width types, static asserts) and
`compiler/gcc/string.h` / `memory.h` (libultra's defined `size_t` as 32 bits).

`tools/port/undefined_symbols.py` writes `docs/port/undefined_symbols.md`, the work list for milestone 2: 222
symbols, of which 62 libultra, 49 hand-written assembly, 69 rodata still in assembly, 29 linker, 9 libc and 4
other. CTest `undefined_symbols_current` fails when the list is stale.

Milestone 0, the display probe, has not run: this machine has no Android SDK. Its verdict is still open.

**Lessons.**

- A fresh worktree's submodules check out with CRLF unless `core.autocrlf=false` is set in each submodule; IDO then
  fails on `kdebugserver.c` with "Unknown control character \015".
- ninja does not rebuild when a new `port/include` header starts shadowing one further down the include path; build
  with `--clean-first` after adding one.
- clang flags two places in `npc_actor_helpers.c` (lines 504 and 1229) that compare a `u32` with a pointer, a
  real hazard on a 64-bit host for milestone 2.

## Thor port: patches instead of shared edits (2026-12-13)

Owner decision: port work never edits the decomp's `src/` or `include/`, so the native port cannot disturb the
matching code. The native build copies both trees into `build/native/patched/` and applies `port/patches/`, one
patch per changed file, with `tools/port/patches.py` (`apply`, `check`, `save`, `import`). The milestone 1 shared
changes moved into 53 patches; `include/fp_asm_helpers.h` became the native-only `port/include/fp_asm_helpers.h`.
`src/` and `include/` match `master` again; the ROM hash and `check_all.sh` are unchanged. CTest
`port_patches_apply` fails when a decomp change stops a patch from applying.

## Thor port milestone 2a: headless boot (2026-12-13)

`build/native/rs64` boots the game on the desktop from the user's ROM through the main loop, its first 32 frames
and the save-data load; `boot_headless` passed ten runs in a row. Port code in `port/src/os/` replaces libultra:
one host thread per game thread under a cooperative priority scheduler with a 5 s watchdog, message queues and
events, a 60 Hz VI thread, PI DMA from the ROM in memory, graphics and audio tasks that complete at once, one
controller and a 512-byte EEPROM file. The ROM must be the USA 1.0 `.z64` (sha1 checked); ROM-backed rodata is
copied from it at start through `port/src/data_symbols.tsv`, and nothing from the ROM is committed. `rs64` links
generated stubs that exit with `unimplemented: <name>` for anything still missing.

There are 63 patches. The boot needed 18 game-code fixes and 8 port additions, listed in `docs/port/boot_fixes.md`.
86 symbols remain undefined: 4 libultra (libc maths and `strchr`, which glibc provides), 47 hand-written assembly,
4 rodata in assembly, 20 linker, 9 libc, 2 other.

Lessons:
- Put the 8 MiB RDRAM arena at a fixed address below 2 GiB (`0x10000000`). The game keeps RDRAM addresses in `s32`
  and `u32` through dozens of calls; with the arena low they survive unpatched, and the low-memory guard still makes
  any other pointer cut to 32 bits fault. Most remaining boot crashes were addresses of globals passed as `s32`.
- Structs that view another struct at fixed 32-bit offsets (`asset_load` over `AssetRequest`, `svc_request` over
  `ServiceMessage`) break silently on 64-bit; check every overlay view of a struct that holds a pointer.
- Byte reads at N64 offsets (`((u8 *)p)[0x13]`) give wrong values without crashing. The boot test cannot see them;
  grep for byte casts on each new path.
- WSL has no debugger: `rs64` prints its own backtrace, and the native flags carry `-g -fasynchronous-unwind-tables`
  so it reaches game frames.
- A test run must rebuild first; `native_object_count` caught boots run against a stale binary.
- The final review found a thread-slot bug the boot never hit: destroying a worker and creating it again on the
  same `OSThread` (the save service does this on every save) left the old host thread parked on the slot. Test
  thread lifecycles with churn and address reuse, not only the boot path.
- Patches apply with `--fuzz=0`; with fuzz, a hunk whose context changed could land in the wrong place.

On the device (same day): the NDK r30 arm64 build of `rs64` booted headless through `save_loaded` three times out of
three on an AYN Thor (Android 13, kernel 5.15, over wireless `adb`), and all nine port tests passed there. The fixed
arena address is accepted. Android reserves regions of 1-4 GiB at start, so the guard warns that pointers in them,
cut to 32 bits, would land in the arena: truncation bugs are less likely to fault on the device than on the desktop.

## Thor port milestone 2c: the renderer up to the title screen (2026-12-14)

`port/src/gfx/` runs the game's Factor 5 graphics microcode in C (command formats in `docs/port/f5_microcode.md`) and
`port/src/gles/` draws each frame with OpenGL ES 3, in an SDL window or off screen through EGL. `rs64 --exit-at
title_screen --screenshot` writes the title once it has faded in; it matches a real N64 capture by eye on the
desktop, and `golden_title` compares it with a local reference in the ignored `build/golden/`. On the Thor the same
build renders the title; 1.2% of its pixels differ from the desktop's (texel ties in the stretched photo), so the
device comparison allows 2%. There are 95 patches; 53 symbols remain undefined (4 libultra, 21 hand-written assembly,
0 rodata in assembly, 19 linker, 7 libc, 2 other). Calls no screen has confirmed are in `docs/port/open_guesses.md`;
the TM mark on the title (guess 25) is deferred by owner decision.

Lessons:
- Get a real N64 capture of each screen before judging it. The title looked plausible with its photo's colours
  scrambled; only the capture showed it.
- Game code that writes 16- or 32-bit texture or palette data on the CPU writes host byte order, while the renderer
  reads N64 order. Check every such store on a new screen (the photo decoder, the image parser and the palette
  packer each needed a patch), and check a reader's input order as well as its output.
- Draws must not write screen alpha: the screenshot came out 92% transparent.
- `rs64` must export no symbols. With `ENABLE_EXPORTS` the executable exported its 4,358 names; the Adreno shader
  compiler on the Thor then failed to link a shader and crashed. CTest `rs64_exports_nothing` guards it.
- Tests that pass on the desktop can still fail on the device: Android has no `/tmp`, and the Thor oversleeps.
  Run every test program on the Thor, not only `rs64`.

## Thor port milestone 2b: audio (2026-12-14)

The MusyX voice code and synth frame (`main/8F970`, `main/94A80`) run as C in `port/src/audio/`, each piece checked
against N64Recomp output of the original MIPS on random inputs. The GSM speech decoder (`main/9E3D0`) is C too; its
test also runs the original instructions in a small MIPS interpreter, since N64Recomp mistranslates that file. The
sound files are converted to native byte order on load. Factor 5's audio microcode is described in
`docs/port/f5_audio_microcode.md` and mixed in C (`mixer.c`) on each audio task; `audio_replay` compares it byte for
byte with a local RSPRecomp replay of the original microcode (`tools/port/rsp_replay.py`) on recorded tasks
(`RS64_AUDIO_CAPTURE`). The intro and title play from boot; the owner compared a recording with a real N64 by ear.
There are 99 patches; 37 symbols remain undefined (4 libultra, 5 hand-written assembly, 0 rodata in assembly,
19 linker, 7 libc, 2 other). The audio guesses still open (29-32, 36, 37, 39) need a real N64 to settle.

Lessons:
- Byte views of big-endian words are the audio version of the texture byte-order trap. The game reads a voice's
  slot as byte 0x67 of the word at 0x64; natively that byte is 0, so every voice was set up as slot 0 and the music
  played as scattered half-second bursts. A test that compiled the patched file and read every partial view of
  the voice struct found five such fields. Check every struct that overlays another for byte and halfword views.
- A mixer that is byte-exact with the original microcode proves nothing about its input. Listening found what 92
  replay comparisons could not; log the inputs (bad addresses, idle voices) and ask for a listen early.
- The RSP cuts DMA addresses to 24 bits, and the native heap sits at 0x10000000, so a replay of the original
  microcode must map captures into one 16 MiB window.
- The microcode ignores a block's record count; it mixes until the record that names an output buffer.
- Writing capture files inside the audio task hook made each task 25 ms on WSL's `/mnt/c`, enough to hang the boot.
  An audio task slower than about 16 ms deadlocks the game's retrace wait (`boot_fixes.md`, known gaps).
- Two boots to the title give different audio (load timing shifts the intro), so the boot test checks only that
  sound plays; exactness belongs to the replay comparison.
- Delegated agents rewrote a shared scratch script; give each agent its own scripts and check shared ones after.

## Asset and image extraction completed (2026-12-14)

Branch `claude/finish-asset-extraction`. Closed the remaining items from the asset extraction and image converter
reviews and added the last three image formats to `tools/convert_images.py`:

- **Asset packer and build:** `pack_assets.py` raises `PackError` (instead of a `KeyError` traceback) when an
  unchanged file's `zz/` stream is missing while still allowing edited files to recompress without it, and exposes
  `--deps` so the `Makefile` notices deleted `files/` or `zz/` entries. `data_blob.md` documents the 36,016 bytes
  (`0x8CB0`) of `0xFF` free space at the end of the ROM, and `test_assets.py` covers nested directories, missing `zz/`
  streams and `make` deleted-asset detection (22 tests).
- **Partial-header images and raw backdrops (44 files):** `convert_images.py` decodes the 15 font glyph sheets and
  icon/medal images in `data/fonts/`, the 28 raw backdrops in `data/backdrop/`, and `dbg_data/dbg_font` (paletted
  partial-header files place their palette at `0x0C` before the pixels).
- **Terrain textures (1,397 tiles):** `convert_images.py` unswizzles the `0x820`-byte `64×64` CI4 + `RGBA5551` TLUT
  records in `data/level/tex` (`terrainTextureLoaderWorker`, `grid_cell_cache.c`) to `assets/png/data/level/tex/`.
- **Converter review items:** zero file offsets map to `None` (`NULL`), HMT `texture_offset == 0` returns `[]`, a
  broken extra layer no longer drops its main image, texture names stop at 16 bytes, stale outputs in `assets/png/`
  are pruned, and `image_files.md` / `hmp.md` document the two `parseImageFile` original-game quirks (`test_convert_images.py`: 42 tests).

## Thor port milestone 3a: input and menus (2026-12-17)

A gamepad or keyboard drives the game through `osContGetReadData` (`port/src/input/`), with the owner's default
mapping. On the desktop, `--input <script>` replaces the pad with scripted presses keyed to screen milestones the
patches emit. Each press is held until the game has read it, and a `wait` on an unknown milestone fails at load.
From a fresh save, the `menus_*` tests go from the title through account select, name entry ("AAA", read back from
the save), the bridge and the hangar to the launch of level 0, and back out with B. Three hand-written routines
are now C, each difftested against N64Recomp: `evalCubicSplineAtTime` (the test runtime gained the FPU FR bit),
`transformAndEmitFaceVertices` with `normalizeVec3InPlace` (CPU lighting), and `applyMeshDLPatches` now holds arena
offsets. Other changes:
- Graphics tasks draw on a host render thread, so game threads of any priority run meanwhile, as on the N64.
- The renderer culls back faces.
- Each overlay's data and bss live in their own sections, restored on every real overlay switch.
- A crashed run no longer writes a WSL core dump.
- Every native test carries a tier label (`unit`, `slow`, `boot`, `menus`), and CLAUDE.md says which tiers run when.

There are 100 patches; 35 symbols remain undefined (4 libultra, 3 hand-written assembly, 0 rodata in assembly,
19 linker, 7 libc, 2 other). The hangar craft draws untextured white; guesses 48-50 wait for real N64 captures of
the menu screens.

Lessons:
- Every menu bug was a layout leftover: a raw blob with N64 offsets, 4-byte pointer slots or padding, a pointer cut
  to `s32`, or a byte view of a big-endian word. Each showed as a crash or a wrong value far from the cause: a
  frame held for 160 retraces, a pool overflowing into `gPostSwapFlags`, a flag write landing on a scene pointer.
  For each struct a screen touches, test it by compiling the patched file and checking its fields by name.
- Game code that builds 16-bit pairs on the CPU for a word the renderer reads must store them in the order the word
  reads natively (t first for texture coordinates); the letter wheel, wipe tiles and shadow faces all had s and t
  crossed.
- Drawing on the game's highest-priority thread starved low-priority threads once frames ran long. The bug showed
  only in the full parallel suite, so treat a failure seen only under `-j4` as a bug, not a flaky test.
- A heap block taken once and kept (the MusyX audio task) is reused after a screen change rebuilds the heap.
  Anything the original kept in bss belongs in the low block.
- WSL ignores `ulimit -c 0` and writes about 550 MB per crash to `%LOCALAPPDATA%\Temp\wsl-crashes`; turn dumps
  off in the crash handler instead. A debugging session filled the disk.
- Screenshots must wait until a screen is still: `--exit-at <milestone>+<seconds>` with `--screenshot`.

## Thor port milestone 3b: the demo mission draws (2026-12-18)

Left idle on the title, the game now plays its attract demos through the level cutscene into the mission and draws
the world: textured terrain, the sky, models with their materials and colours, fog, the radar map and the HUD.
`boot_demo` plays the first demo for 3,600 mission frames (a minute of flight) with no crash, and
`boot_demo_repeat` plays demo 0 (Mos Eisley) twice to frame 300 and checks both runs reach the same craft position,
so the recorded input replays the same way each run. `rs64 --demo <0-5>` picks the first demo. Other changes:
- A sweep of mission code patched every byte, halfword and offset view of big-endian data by name, each with a test
  that compiles the patched file (`test_game_*`).
- DAT item bodies are converted by (list type, subtype) from a table of every pair in the blob's 24 DATs; a DAT the
  converter rejects stops the game, naming the reason.
- The renderer draws Factor 5's 0x05 terrain-tile generator on the CPU and fogs vertices by depth (move-words 8 and
  0xA); 0xBE writes other mode high, so textures are filtered.
- Game code links libultra's `sinf` and `cosf` from `port/src/n64_libm.c` (checked bit for bit by `difftest_libm`),
  since glibc's differ often enough to make a replayed demo drift.
- `weapon_info` and the demo input are swapped on load; every self-built hit message gets a real pointer field.
- `golden_demo` checks demo 0 at mission frame 300, and golden tests skip rather than pass when there is no EGL.

There are 123 patches; 29 symbols remain undefined (2 libultra, 3 hand-written assembly, 0 rodata in assembly,
15 linker, 7 libc, 2 other). The demo golden image waits for the owner's N64 capture of the same frame; the
arm64 fused multiply-add question (open guess 70) waits for a run on the Thor.

Lessons:
- N64 views of big-endian data were again the main class of bug: a byte or halfword read of a word, a pointer cut to
  `s32`, a struct padded to N64 offsets, an N64 alias given a zero stand-in at link. They showed as a 256-times
  damage table (players killed in two demos), a view matrix written over the camera's `fov`, the depth clear drawn
  as a white fill, and every face of a model taking its file's first material. Sweep for the class first, then fix
  by name with a test that compiles the patched file.
- 0xBE is the other-mode-high write (microcode IMEM 0x12E4), not low: the renderer had put the texture filter bits
  into the render mode, so every texture was point sampled. Read the microcode's handler before trusting an F3D name.
- The owner's captures settled guesses no test could: the blue Mos Eisley sky, the radar's orange wedge, the Y-wing
  chase view and the smooth title. Ask for a capture as soon as a ruling rests on how a screen looks.
- A host libm differs from libultra's in the last bit often enough to move a replayed flight; anything a demo
  replays through must be bit for bit.

## Thor port milestone 3: level 0 by hand and every level loads (2026-12-19)

Milestone 3 is done. Plan 3c made a mission playable by hand; plan 3d made every level load. On 2026-12-19 the
owner flew level 0 by hand in the Thor app (build 678bab4) to the results screen and back to the bridge: the controls
felt right, the voices played and nothing stuttered. Nothing needed fixing.

3c, level 0 by hand (`9a3c11b` to `dec0f1b`):
- A live-mission test harness: scripted input from a fresh save through the menus into level 0, and desktop-only
  flags `--input`, `--complete-mission` and `--fixed-step`. The Android build has none of them (the `strings` check
  prints 0).
- New milestones: `pause_menu`, `player_respawn`, `mission_end`, `extro_cutscene` and `results_screen`.
- CTests for the whole loop:
  - `mission_fly`: a minute of flight using every control, with weapons held down.
  - `mission_roundtrip`: pause, a setting changed, quit, then the save read back.
  - `mission_game_over`: three crashes to game over.
  - `mission_results`: mission complete, the extro, the results screen and a second launch.
- The picture is placed as the N64 VI does, from libultra's own VI mode table. The game writes `vStart` by 16-bit
  halves, and natively they were swapped.
- `floatToInt` is now in C, checked against N64Recomp.
- Flight code first met when flying by hand got its big-endian views fixed by name, each with a test. These covered
  the intro crawl, the HUD camera, the player craft, the cockpit, and the probe query that overwrote an iterator and
  hung the game.
- The Elite Rogues table after a game over read a kept original bug's return value; natively it returns the state.
- Golden targets `mission` and `results` run with `--fixed-step`. Both skip until the owner sends N64 captures.
- Side fixes:
  - Decoded textures are kept across frames, which took the title from 300 to 600 frames in 10 s.
  - Port and game code build at `-O2`, with a switch back to `-O0`.
  - Retrace delivery no longer starves lower threads under heavy load.
  - Nine overlapping tests were removed (owner).

3d, every level loads (`1c33208` to `4b49757`):
- `__udivdi3` and `decrypt_ns_hmt` are in C, so no hand-written assembly remains.
- `--mission <level>`, `--craft`, `--cutscene` and `--cheat` (desktop only) boot straight into a level.
- The Naboo Starfighter unlocks natively and its `koelsch` HMT decrypts and loads.
- N64 data layouts were fixed in code first met on other levels: the AT-AT and AT-ST, the TIE Interceptor, train
  cars, the Y-wing cockpit and water spray.
- `level_load_<nn>` reaches mission frame 60 on every level, with and without its cutscene.
- The final review's fix pass made the Task 4 tests drive the real functions rather than helpers.

The fibers thread layer that the owner had asked to plan after milestone 3 was dropped instead (owner, 2026-12-18;
`port/enhancements.md`). Thread hand-offs measured 12-30 µs, and the slowdown under load came from texture work.

There are 130 patches. 10 symbols remain undefined: 2 libultra, 0 hand-written assembly, 0 rodata in assembly,
0 linker, 6 libc and 2 other. The full native suite had 170 tests at the end of 3d. The `mission`, `results` and `demo` golden
images, and guesses 79-93, wait for owner N64 captures.

Lessons:
- Big-endian views stayed the main class of bug on every new path. The worst were a 4-byte query answered with
  8 bytes and a 16-bit pair written by halves. Each was fixed by field name with a test that drives the patched
  function, not a copy of its arithmetic.
- A slowdown under load needs a profile before a design. The planned fibers layer would not have helped: the cost
  was texture decoding.
- A scripted run that only waits a fixed time after a milestone proves nothing about what happens after it. Expect a
  line that only the running code can print.

## Thor port milestone 4: sound (2026-12-20)

Most of milestone 4 landed early: 2b put the MusyX synth, its audio microcode and the GSM speech decoder in C, and
the 2026-12-19 cutscene fix made the voices play. The owner heard music, effects and voices on the Thor (build
678bab4) with no stutter. The last known gap was `SetFXParameters` in `streamed_voices_3d_audio.c`, which turns 3D
volume, pan and doppler floats into integers: on the N64 `trunc.w.s` keeps the low bits and then clamps, so a
negative pan gives 127, while arm64's `fcvtzu` gave 0. A patch converts through `f32ToU32TruncWS` (`port/include/fp_asm_helpers.h`),
and `test_game_sound` runs under `-fsanitize=float-cast-overflow`.

Lessons:
- A float cast to an unsigned type is undefined in C and differs across MIPS, arm64 and x86; a test of it needs the
  float-cast-overflow sanitizer, or x86 can pass by luck.
- libultra enables the FPU invalid-operation trap, so a NaN or out-of-range conversion stops the N64 rather than
  giving 0x7FFFFFFF; the native helper returns the clamp instead of stopping (guess 130).
- Milestone 5 Task 6 (lid close, Home, resume) passed on the Thor the same day: Android kept the EGL context across
  three background trips, so the context rebuild path has still run only on Mesa.

## Thor port milestone 6: both screens (2026-12-20)

Milestone 6 is done. The Thor's bottom screen now shows the radar, objectives, shields, lives and secondary weapon,
and the top screen drops all four (owner, 2026-12-20). Five commits: d667274 (one placement table in port code, and
the top HUD skip), 05652d8 (a HUD snapshot copied on the game thread, with the game's art and fonts decoded for the
bottom), 79c9ebd8 (the bottom frame builder, its GL target, the desktop second window, `--one-screen`,
`--screenshot-bottom` and `golden_bottom`), 3b0a6657 (the Android `Presentation` on the second display) and 38c25ff1
(the owner-check fixes below). The owner checked it on the Thor ("it all works") and re-checked after the fixes
("worked great"); the numbers are in `docs/port/thor_app.md`, "Milestone 6".

The owner check found four faults, all fixed in 38c25ff1: the bottom screen stayed lit over the lock screen, a lid
close did not pause, the bottom did not return after a minimise, and the bottom surface was 1240x1025, not
1240x1080 (the window now fills the full panel).

Lessons:
- The present thread may read only copies made on the game thread. The first art API read the game's tables from the
  present thread and raced with the game; fonts and art are now loaded on the game thread and handed over as copies.
- Save and restore the read and draw framebuffers separately. Restoring one `GL_FRAMEBUFFER` binding collapsed the
  two that the present code relies on.
- Android does not hide a `Presentation` with its activity (guess 135 was wrong). The app dismisses it in `onStop`
  and shows it again in `onStart`.
- Ask the owner for screenshots and photos early. The desktop second window's picture was only ever seen in
  screenshots, and the size fault (1025 against 1080) only showed on the device.

Deferred minors, by area:
- Snapshot and HUD: lives read as `u8` where the game uses `s8`; an unknown weapon id shows "MISSILES"; the cone has a
  fixed width; the craft is dimmer than the mockup; circle edges are stepped; the cockpit view has no test.
- Art loading: the data blob offset is a literal; several texture formats and the text wrap's newline path are
  untested; glyph widths are capped only for fonts 0 and 5.
- Desktop window: an exposed bottom window repaints only on the next top frame; closing and minimising it are
  untested; the bottom build and swap can delay the next top frame.
- Android: a presentation the system dismissed while its display remains returns only on a later start; a surface
  change with the same window asks for no new blit; the 250 ms timeout can release a window the present thread still
  uses (as for the top screen); the `bottom:` average counts idle frames; a lid close during the pause menu's fade-out
  does not pause; if the system ignores hiding the bars, a bar could cover the bottom 55 px.
- Tests: the default placement and its initial availability are never checked; `test_bottom_surface` reads `opened`
  without atomics and has no case for two threads losing the surface together.

## Native port moved to its own repository (2026-12-20)

The port (`port/`, `docs/port/`, `tools/port/` and its specs and plans in `docs/superpowers/`) moved to
[rogue_squadron64_port](https://github.com/KramerJeff/rogue_squadron64_port), which keeps the full history. The
port sections above stay as a record; their links to port files point at files now in that repository.

## Simplification pass (2026-12-23)

Branch `claude/simplify-project`. Nothing here is meant to change a byte of the ROM.

- **Port leftovers removed:** `tools/build_hd_pack.py`, `tools/hd_upscale.py` and their tests. They live in the port
  repository.
- **Dead headers removed:** `include/zlib/inflate.h`, `include/zlib/deflate.h`, `include/data_blob.h`. Nothing included
  them.
- **Inline-asm helpers:** `include/asm_helpers.h` now holds `fabsfAsm`, `sqrtfAsm` and `sqrtfAsmMovable`. The 57
  per-file copies are gone.
- **Declarations:** about 100 redundant local `extern` lines, 155 redundant local prototypes and 130 duplicate include
  and declaration lines deleted from `src/`. `include/main/player_struct_init.h` gained `gMissionDifficulty`,
  `D_main_bss_80138058[]` and `gDebugFreeCameraActive`.
- **Makefile:** tracks headers (`-MMD`, `build/src/**/*.d`), keeps the `.i` and `.s` files, and relinks when
  `undefined_funcs_auto.txt` or `undefined_syms_auto.txt` changes. The unused `SYMBOL_FILES` is gone.
- **Tools:** `check_all.sh` runs in parallel (`JOBS=N`, default 10). The data wave's tooling is gone:
  `tools/data_owners.txt`, the owner ranges in `check_func.py` and its snapshot of the asm data objects, and every
  mode of `data_queue.py` but `--check`, which keeps two guards: stale symbol-file assignments and stale asm sources.
- **`.gitignore`** lists the ROM, `roguesquadron.d`, `tools/wibo-x86_64`, `.superpowers/` and `.claude/worktrees/`. Stale
  entries dropped.
- **Docs** brought in line with a tree where every function is in C. The roadmap's finished phases and waves were cut,
  since they are logged above. Its naming counts moved here:

| What | Before wave 0 | After wave 8 | After the data wave | After wave 9 |
|---|---:|---:|---:|---:|
| Data symbols still named `D_*` (linker map) | 2,168 | 506 | 379 | 331 |
| ... of those referenced from `src/` or `include/` | 1,766 | 106 | 297 | 249 |
| Functions still named `func_*` (referenced from C) | 237 | 6 | 6 | 5 |
| `unkXX` struct fields (headers) | 616 | 115 | 118 | 109 |
| `unkXX` struct fields (`.c` files) | 20,207 | 2,940 | 2,788 | 648 |
| `argN` parameters in `.c` files | 12,034 | 87 | 96 | 82 |

**Lessons.**

- Keep a helper in one header. Copies in each file only hide that there are three of them.
- Declare a symbol once, in its owner's header. Workers added local copies so as not to touch shared headers, and nobody
  removed them afterwards.
- A redundant `extern` is not always dead. Four in `src/mission_overlay/mission_flow.c` (`gMissionEventRequests`,
  `gMissionModeTimer`, `gMissionModeStep`, `gMissionFlags`) must stay local: deleting them changes code generation. Run
  `check_func.py` after each deletion.
