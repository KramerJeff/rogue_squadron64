# Roadmap to a full decompilation

Written 2026-11-29 from `origin/master` at `57491e7`. Counts come from `tools/match_queue.py`,
`tools/depth_queue.py` and a scan of `src/` at that commit; rerun the tools for live numbers.
The procedures already exist and are not repeated here: [breadth hand-off](breadth_pass/HANDOFF.md),
[depth hand-off](depth_pass/HANDOFF.md), [port hand-off](port_pass/HANDOFF.md) and the
[audit work list](code_audit/ISSUES.md). This file sets the order and the scope of each phase.

**Status 2026-12-06** (branch `claude/code-audit-2`; the tables below are the 2026-11-29 snapshot): phases 0 to 5
are done. 3 of 2,220 functions are left in assembly (1,124 instructions), all near-miss drafts that dedicated passes
could not close: `despawnCutsceneNpcSlot` (score 8), `mat3x3InverseInto` (12) and `tickAudioChannel` (58). The
README's progress table has the per-segment numbers. What remains is phase 6 and the open items in
[`code_audit/ISSUES.md`](code_audit/ISSUES.md). Each wave is logged in [`BRANCH_SUMMARY.md`](BRANCH_SUMMARY.md).

## Where master stands

| | Count |
|---|---:|
| Functions in C | 2,031 of 2,324 (87.4%) |
| Code bytes in C | 52.7% |
| Functions still `INCLUDE_ASM` | 293, in 88 of 159 files (129,621 instructions) |
| Near-miss drafts (`NON_MATCHING`) | 52 (21 at score 10 or less, 15 at 11-30, 10 at 31-80, 6 higher) |
| Open audit items in `ISSUES.md` | 7 unset values, 9 out-of-bounds, 13 undefined calls or expressions, 8 to investigate, 113 high-class declaration mismatches |

What is left, by size:

| Instructions | Functions | Has a draft | Owner phase |
|---|---:|---|---|
| up to 200 | 105 | 23 | Breadth (82 undrafted), depth (drafts) |
| 201-800 | 137 | 29 | Depth (108 undrafted, 43,506 instructions) |
| over 800 | 51 | 0 | Giants (about 63,000 instructions, 49% of what is left) |

By segment: `main` 148 functions (55,605 instructions), `mission_overlay` 99 (48,317), `menu_overlay` 36 (20,925),
`cinematic_overlay` 10 (4,774).

Three things the function count hides:

- **The hand-offs no longer carry queues.** Their file-by-file tables dated from 637 functions left and were
  replaced in phase 0 by pointers to the tools and to this file. The breadth hand-off's "orchestrator fixes" table
  is still the old one and has not been rechecked.
- **Half of the remaining work is in 51 functions.** The function percentage will pass 95% while the byte percentage
  is still near 75%.
- **Some matched C does not meet the project's own rules.** Besides the items in `ISSUES.md`, `src/` holds 48
  `__asm__("symbol")` alias declarations (8 files, mostly `display_list_builder.c`, `video_scheduler.c`, `musyx_synth.c`, `voice_pool.c`), 18 file-level
  `__asm__(".section .rodata ...")` blocks (8 files) and one `asm(".set ...")` in `asset_dma_manifest.c`. `CLAUDE.md` forbids
  defining symbols or data this way. Only B6 of these is in `ISSUES.md`.

## Order of phases

| Phase | What | Needs a drained pool | Agent cost |
|---|---|---|---|
| 0 | Baseline | yes | none |
| 1 | Audit fixes from `ISSUES.md` | yes for headers | low to medium |
| 2 | Breadth: finish the small functions | no | medium |
| 3 | Depth: drafts and 201-800 | stages 0, 1, 3 yes | medium to high |
| 4 | Second code audit | yes | medium |
| 5 | Giants | no | high |
| 6 | Beyond functions | yes | varies |

Phase 1 comes before more matching because most of its fixes change shared headers, and a header may only change
while no worker is editing. Doing it first also stops workers copying wrong prototypes into new code.

Run the gate below at the end of every phase and every wave:

```
make -j10 && sha1sum build/tyler.z64       # ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d
python3 tools/check_func.py --snapshot
bash tools/check_all.sh                    # 0 failing
```

## Phase 0: baseline

**Done 2026-11-29** at `57491e7`: the ROM hash matched after a fresh split, `build/ref` was snapshotted from that
build, and `check_all.sh` reported 159 files, 0 failing.

1. Fast-forward local `master` to `origin/master`. Re-split, restore the two files splat rewrites, build, check the
   hash, snapshot, run `check_all.sh`.
2. Replace the "where things stand", queue and "ready now" sections of the breadth and depth hand-offs with a
   pointer to the tools, or regenerate them. Workers are told to read these files.
3. Delete U8 from `ISSUES.md`: commit `6752ab0` fixed it and is on master.

## Phase 1: audit fixes

The rule from `ISSUES.md` applies: legitimate code first, the ROM must still match, and a function with no
legitimate matching form goes back to `INCLUDE_ASM` with the corrected C as a draft. **Expect the function count to
drop by a few here.** That is the intended trade.

Work in this order. Each step is one or two commits and ends with the gate.

| Step | Items | Notes |
|---|---|---|
| 1a | C11, C6, C8, B5 | One-line or type-only changes; likely to keep matching |
| 1b | C3, then C1, C2, C12, C13 | Prototype fixes on both sides of a call. Read the target assembly to decide each real type |
| 1c | Section 6 high class, 113 symbols | Follow the suggested order in `ISSUES.md`. Move each prototype into its owning header and delete the local copies in the same commit. Start with the four globals named there (`D_main_bss_80137F3C` first: the `u16` view reads the upper half) |
| 1d | U1 to U7 | U1 and U2 are reachable in normal play; trace what reads the unset field before choosing a value. U3 to U7 are local |
| 1e | B1 to B4, B7, B9 | Real array sizes and vector types. B9's pattern (`&obj->posX` indexed as an array) probably repeats; grep for it once and fix all sites |
| 1f | B6, B8 | Both need one struct covering several bss symbols, so they also remove alias declarations in `display_list_builder.c` and `video_scheduler.c`. Pair with the video_scheduler depth drafts, which want the same struct |
| 1g | C4, C5, C7, C9, C10 | Unordered expressions and deliberate NULL dereferences used as matching tricks. The most likely to fall back to `INCLUDE_ASM` |
| 1h | P1 to P7 | Investigations. Each ends as a fix, a new numbered item, or a line in section 8 |

Left for later phases: P8 (phase 4), section 4's eight original-game bugs (phase 3, as drafts), section 7
portability (phase 4).

Steps 1a, 1d, 1e and 1g touch single files and can be given to workers, one file each. Steps 1b, 1c and 1f change
headers and belong to the orchestrator.

## Phase 2: breadth

Goal: no undrafted function of 200 instructions or less. 82 remain.

**Wave 1: the 16 files no worker has visited** (55 functions). These have no report in `breadth_pass/reports/`.

| Worker | Files (functions left) | Notes |
|---|---|---|
| 1 | `main/94A80.c` (9) | compiler unknown; neighbours musyx_synth and song_sequencer are gcc 2.7.2, so try `--cc 272` first |
| 2 | `main/save_eeprom_pak.c` (8) | |
| 3 | `main/boot_threads.c` (5), `main/render_mode_profiler.c` (3) | both pinned to 2.7.2 |
| 4 | `main/level_config.c` (4), `main/080E0.c` (2, unknown), `main/controller_input.c` (1), `mission_overlay/objective_tracking.c` (1) | |
| 5 | `mission_overlay/player_naboo_starfighter.c` (5, unknown) | |
| 6 | `mission_overlay/player_vwing.c` (5, unknown) | |
| 7 | `mission_overlay/player_snow_speeder.c` (5) | four of 201-400, one giant; breadth brief allows up to 600 |
| 8 | `menu_overlay/menu_init_and_unlocks.c` (2), `mission_overlay/npc_radar_dish.c` (2), `main/main_game_loop.c` (1, unknown) | all mid-sized |

`npc_power_up.c` and `object_orientation_steering.c` hold one large function each and no C; leave them for phases 3 and 5, but have a worker
establish their compiler now (`--try-compilers`).

**Wave 2: second visits for small functions in visited files.** `menu_overlay/menu_screens.c` (9 small, 25 left in
total), `main/effect_objects.c` (7 small, 16 left), `main/npc_slots.c` (4), `main/grid_cell_cache.c` (3), `mission_overlay/player_falcon.c` (3),
then the files with one or two (list from `match_queue.py`). Name the functions in the prompt and tell the worker to
read the report first.

**Use the fork as a lead.** Tier B of the port pass (up to 168 functions with C in the `build-check` fork that
uses symbol aliases) has never been tried. In every second visit, give the worker the fork's version of each
function as a starting draft, with the port hand-off's quality bar: each alias becomes a real declaration, cast or
header fix.

Pool size four to six. Orchestrator applies reported header fixes and Makefile pins between waves.

## Phase 3: depth

Follow the depth hand-off's stages; only the inputs have changed.

**Stage 0, no agents.** Finish the breadth hand-off's "orchestrator fixes" that are still open, then run
`try_enable_drafts.py --all`:

- `D_8009EC44` in `symbol_files/ignored_symbols.txt` blocks `func_mission_overlay_800FA250` (score 2, `.text`
  identical).
- Replace the 18 rodata `__asm__` blocks with literals in the C that uses them, and move `dataBlockHeaderSize` to
  the linker script or a symbol file.
- Check the remaining entries of that table against master and delete the ones that are done. It was written
  before the port pass and was not rechecked for this roadmap.

**Stage 1, permuter.** `permute_drafts.py` over the 52 drafts with the hand-off's skip list. About 90 minutes at
`--time 600 --parallel 6`. Then a seeded 40-minute pass over those that improved.

Do not permute the six drafts whose difference is an original-game bug the draft deliberately corrects
(`downscaleImageHalfResBoxFilter`, `spawnInheritedNpcVariantA/B/C`, `runModelViewerSoundDemo`,
`emitEffectParticlesAlongPath`). The permuter would only rediscover the bug. They stay in assembly unless someone
finds a legitimate form.

**Stage 2, workers, one file at a time.** Per file: its drafts, lowest score first, then its undrafted 201-800
functions, smallest first. Files with the most to gain (`depth_queue.py --by-file`):

| File | Drafts | Undrafted 201-800 | Notes |
|---|---:|---:|---|
| `menu_overlay/menu_screens.c` | 0 | 12 | after its breadth second visit; successive workers |
| `main/display_list_builder.c` (2.7.2 `-O3`) | 4 | 5 | successive workers; do after step 1f |
| `main/effect_objects.c` | 0 | 9 | after its breadth second visit |
| `main/musyx_synth.c` (2.7.2) | 6 | 2 | all six drafts are register allocation |
| `cinematic_overlay/cutscene_player.c` | 5 | 2 | |
| `main/explosion_effects.c` | 1 | 4 | |
| `mission_overlay/npc_at_st.c` | 4 | 1 | |
| `main/textured_effect_npcs.c` | 4 | 0 | |
| `main/math_vec_trig.c` (2.7.2, `-ffast-math`) | 3 | 1 | two drafts match with a non-volatile `sqrt.s`; decide the helper question once (below) |
| `main/sky_and_walker_effects.c`, `mission_overlay/player_snow_speeder.c`, `player_awing.c`, `player_vwing.c` | 0 | 4 each | |
| `main/grid_cell_cache.c`, `main/terrain_sampling.c`, `mission_overlay/player_ywing.c`, `player_naboo_starfighter.c`, `npc_wingman.c`, `model_viewer.c` | 0-1 | 3 each | |

The other 40 files have one or two targets each; group three or four per worker.

At most four depth workers at once on this machine (each may run the permuter).

**One decision for the owner before stage 2:** three drafts (`normalize_vector`, `buildOrientedFaceGeometry`, and
earlier `transformLimbStrideAnchorsLocal`) match only with a non-volatile `sqrt.s` helper, which is not one of the
two approved helpers. Either approve a third form or record that these stay in assembly.

**Stage 3.** Seeded permuter pass over whatever drafts remain.

## Phase 4: second code audit

**Status 2026-12-06: done.** The owner booted `build/tyler.z64` in an emulator (step 7) and it ran without problems. The scripts are in `tools/audit/`, the findings
in `docs/code_audit/ISSUES.md` (P8 and the trick inventory in sections 5, 8 and 11) and the working reports in
`docs/code_audit/phase4/`. A second investigation (2026-12-06) removed three of the five kept tricks and fixed U8
and C19; the two tricks left (`mesh_objects.c`, `display_list_builder.c`, ISSUES section 11) await the owner's
accept-or-`INCLUDE_ASM` decision.

Run it after phase 3, when most mid-sized code is in C and before the giants add another 63,000 instructions of it.
The first audit says what it did not cover; this one closes those gaps and reviews everything matched since.

1. **Put the audit scripts in `tools/`** (the first audit's are not in the repo): the Clang warning pass, the
   analyzer pass and the declaration comparison, each writing outside the repo. Section 10 of `ISSUES.md` has the
   exact flags.
2. **Rerun all three on every active C file**, including the three the analyzer skipped (`asset_dma_manifest.c`, `game_settings_save.c`,
   `mission_flow.c`). Regenerate `declaration_mismatches.md` with the low class and the globals for the whole tree, not
   only the files the port touched.
3. **Add what the first audit lacked:** GCC `-Wmaybe-uninitialized` at `-O2`, and a host-compiled sanitizer run for
   the code that can run on a PC without the hardware (zlib inflate, the JFIF decoder, string and math helpers).
4. **P8, the message-struct sweep.** For every stack struct sent through `slotDispatcherIter` and
   `spawnNpcOfType`, read the receiving handler and list the fields it reads against the fields the sender sets.
   U1 and U2 came from this class. This is fan-out work: one read-only agent per handler family.
5. **Matching-trick inventory.** List every `__asm__` alias and data block still present, every comment that says
   "permuter", "matching trick" or "fake", every duplicated `case` body and every `volatile` on a global. Each one
   is either replaced by legitimate C or recorded with its reason.
6. **Review the drafts.** Check that each `NON_MATCHING` draft compiles and that its score in the comment is still
   right; a draft that corrects an original bug must say what behaviour it chose.
7. **Smoke test.** Boot `build/tyler.z64` in an emulator through the menus and one mission. The hash already proves
   the ROM is unchanged; this is for when a non-matching (bug-fixed) build is wanted later.
8. Write the findings into `ISSUES.md` with the same status words, then fix them in the phase 1 order.

Keep a light version as a standing gate: after each wave, run the warning pass and the declaration comparison on
the files that wave touched, and reject new high-class mismatches before committing.

## Phase 5: giants

**Status 2026-12-06: done.** 50 of the 51 giants match; `tickAudioChannel` stays a draft at score 58 (see the
last-four pass in `BRANCH_SUMMARY.md`). The order and notes below are kept as the record of how it was run.

51 functions over 800 instructions. One worker per function, never two in one file. A giant is only worth starting
when the rest of its file is in C, because the file's structs and helpers are what make it readable.

Suggested order:

1. **Those with a lead in the fork** (tier B or C of the port pass). Check each name against the fork first.
2. **The NPC update family**, smallest first, because they share one handler shape and the same structs:
   `npcDebrisFieldUpdate` (914), `npcGroundTroopUpdate` (1,044), `npcWaterCraftUpdate` (1,113),
   `npcWordDevastatorUpdate` (1,129), `npcAtStUpdate` (1,192), `npcTurretUpdate` (1,200), `npcAtPtUpdate` (1,257),
   `npcGroundTransportUpdate` (1,297), `npcShuttleUpdate` (1,491), `npcAtAtUpdate` (1,592), `npcTrainCarUpdate`
   (1,625). Write up the shared structure after the first two.
3. **Renderer** in `display_list_builder.c` (2.7.2 `-O3`, so earlier functions inline into later ones): `beginFrameDLChunk` (877),
   `emitFrameRdpInitDl` (906), `setupCameraMatrices` (947), `submitSceneNodeRender` (1,056), `drawSubtitleText`
   (1,208), `renderLitMeshFaceGroup` (1,930). In file order.
4. **Audio**: `decodeAndFillVoiceBlock` (946), `tickAudioChannel` (953), `tickAllAudioChannels` (1,005). These are
   MusyX; compare against any public MusyX source layout before starting.
5. **The rest under 1,300**, smallest first (about 20 functions).
6. **The largest**: `initVideoSubsystem` (1,486), `hangarInitialize` (1,703), `loadTextureTile` (1,776),
   `updatePlayerCraftPhysics` (1,787), `handleHUD` (1,806), `updateHangarBayScene` (2,472), `menuControllerInput`
   (3,641). Expect each to end as a draft first; most are big `switch` state machines, so split the work by case
   and keep the draft compiling.

The giants sections now exist (2026-11-30): `docs/depth_pass/WORKER_BRIEF.md` ("Giants") for workers and
`docs/depth_pass/HANDOFF.md` ("Giants: one worker per function") for the orchestrator.

## Phase 6: beyond functions

Not needed for "every function in C", but needed for a finished project:

- Names: nearly every function has a name (4 of the 293 left are still `func_*`), but most globals are `D_*`.
- Data and bss in C instead of splat's assembly. (The `__asm__` aliases this was meant to retire were removed in
  phase 4 by other means.)
- libultra: link the 115 identified files from `ultralib` sources instead of split assembly; settle the version.
- The four hand-written assembly blocks in `main` stay assembly; document them.
- Asset extraction for the data blob, using the format notes in `docs/`.
- The zlib version question in the README.

## Milestones

| After | Functions in asm | What it means |
|---|---:|---|
| Phase 1 | about 295-300 | Count may rise slightly; every known rule break is fixed or back in assembly |
| Phase 2 | about 215-240 | No small function without a draft or a report explaining why |
| Phase 3 | depends on yield | No measured depth yield exists yet; decide after the first wave of four workers |
| Phase 4 | unchanged | `ISSUES.md` covers the whole tree; audit scripts are in `tools/` |
| Phase 5 | under 60 | What remains is drafts with notes |

Reached on 2026-12-06: 3 functions left in assembly after phase 5, all drafts with notes.

The phase 2 range assumes the breadth pass's earlier yield of about 8 matches per worker; the remaining small
functions are the ones earlier workers skipped or failed, so treat it as an upper bound.
