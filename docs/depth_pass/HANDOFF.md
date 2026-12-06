# Depth pass hand-off

Written 2026-11-28 on Machine B, branch `match-fanout`, after commit `708b2f5`. The depth pass is the stage after
the breadth pass: instead of sweeping every small function in a file once, it goes back for the functions that
resisted, and for the mid-sized ones the breadth workers skipped. This file is for the orchestrating session.
Workers read [WORKER_BRIEF.md](WORKER_BRIEF.md) (which in turn builds on `docs/breadth_pass/WORKER_BRIEF.md`).

Read [the breadth hand-off](../breadth_pass/HANDOFF.md) first. Its sections on the environment, the
launch / verify / commit loop, the safety rules and what happens at the usage limit apply here unchanged and are not
repeated.

## Scope

Counts at `57491e7` (2026-11-29):

| Target | Count | Notes |
|---|---|---|
| Near-miss drafts (`#if 0 // NON_MATCHING: score N`) | 52 | 21 have score 10 or less, 15 are 11-30, 10 are 31-80, 6 are above 80 or unscored |
| Functions of 201-800 instructions with no draft | 108 | 43,506 instructions |
| Functions over 800 instructions ("giants") | 51 | one worker per function; see "Giants" below (15 left after wave 12, 6 of them drafts, 2026-12-01) |
| Out of scope: smaller functions with no draft | 82 | breadth pass work |

The live lists come from a tool, not from this file:

```
python3 tools/depth_queue.py              # summary, drafts by score, undrafted 201-800 by size
python3 tools/depth_queue.py --by-file    # per file: its drafts and its undrafted functions
python3 tools/depth_queue.py --drafts     # drafts only, lowest score first, with each draft's note
```

**Do not start depth work on a file the breadth pass has not visited.** Its small functions are cheaper and teach
the struct layouts the big ones need. The files visited so far are the ones with a report in
`docs/breadth_pass/reports/` plus the six pilot files (musyx_synth, texture_loader, explosion_effects, cutscene_player, jfif_handling, npc_at_at). Never
put a depth worker and a breadth worker on the same file at the same time.

## Order of work

The stages are ordered by cost per match, cheapest first.

### Stage 0: free wins, no agents

Do the "Orchestrator fixes waiting for a drained pool" table in the breadth hand-off (check each row against the
current tree first), then run `python3 tools/try_enable_drafts.py --all`. One draft is known to have identical
instructions and to need only a symbol fix:

| Draft | File | What it waits for |
|---|---|---|
| func_mission_overlay_800FA250 (score 2) | src/mission_overlay/mission_flow.c | `D_8009EC44` is ignored in `symbol_files/ignored_symbols.txt` |

Run `try_enable_drafts.py` again after every header or symbol fix; it only keeps a draft when the whole file still
gives `OBJECT MATCH`.

### Stage 1: permuter over the drafts

The machine must be idle: no workers, because a batch uses all twelve cores.

```
python3 tools/permute_drafts.py --list                              # what it will run
python3 tools/permute_drafts.py --time 600 --parallel 6 -j 2        # about 3 hours for 100 drafts
python3 tools/permute_drafts.py --seed --time 2400 --parallel 6 -j 2 --only <names that improved>
```

- It writes nothing into the repo. The last lines of its output list `ZERO` / `better` / `same` per function with
  base and best score; candidates are in `~/permuter_runs/<func>/`.
- For each `ZERO`: `python3 tools/permuter_best.py <func>`, carry the change into the draft by hand, switch the
  draft on, `check_func.py`, commit. Minimise the change first: in `initCutsceneAudioChannels` the permuter's
  second-pass edit only matched after an edit from its first pass was taken out again. With `--seed`, the
  candidate's `diff.txt` is relative to the earlier candidate, not to the draft in the repo.
- A result that stops at one register pair (permuter score 5 or 10) is worth ten minutes by hand: try the candidate's
  edits one at a time against the repo draft.
- Leave drafts whose permuter score improved but did not reach zero as they are in the repo. The candidates stay in
  `~/permuter_runs/` for a later seeded pass.
- What to expect, from the pilot's drafts: the first pass matched 9; a second, seeded 40-minute pass over the 20
  that were left gave 3 more at score 0, 1 finished by hand from a permuter result, and 1 by hand analysis.
- These have already been through both passes; skip them with `--skip` unless the draft has changed since:
  `despawnCutsceneNpcSlot`, `soundMacroOpKeyOffByNote`, `freeTextureDataSlot`, `evaluateVoiceModulatorRecord`,
  `initCutsceneScene` (no movement at all), and `cinematicSlotUpdate`, `initSceneForMission`,
  `spawnDistanceScaledDebrisBurst`, `extrapolateNpcPositionForCurrentMode`, `distanceAndDopplerNpcHelper`,
  `soundMacroOpGosubRandomLoop`, `isAudioFaderRampActive`, `soundMacroPlayRandomKeyNote`, `loadJfifAsset`,
  `spawnAtAtFootstepDustBurst` (improved, far from zero).
- A score-0 candidate that `check_func.py` still scores above 0 may only be missing rodata. Read the `PROBLEM:` lines:
  an `extern` constant whose word belongs to the function's own rodata has to become a literal
  (`findModelAnimKeyframeByPhase`: permuter 0, check 2, match with `4096.0f`).
- The 2026-12-01 batch (600 s each) did not move these at all; skip them too unless the draft has changed since:
  `convertMat3x4ToQuat`, `transformVec3ToNpcLocalWithScale`, `emitGridCellTileStripDiagonal`,
  `destroyEffectObjectAndAssets`, `dispatchOverlaySetupByParentAssetName`, `setupWalkerSpriteTileQuad`,
  `setNewAndPreviousButtonsPressed`, `spawnWorldDevastatorVacuumDebris`, `npcSpawnInitTimedEffect`,
  `hangarInitialize`, `composeEffectObjectTransformMatrix`, `playerFalconMainUpdate`, `tickCutsceneObject`,
  `playerAtStUpdate`, `initObjectAnimAndDetail`.
- After a `--seed` pass, compare the final candidate's function with the repo draft, not only `diff.txt`: the match can
  need an edit from each pass (`hangarVehicleDisplayNpcHandler`: 2 and 14 with one edit, 0 with both). The same
  comparison catches undefined behaviour carried over from the seed (`spawnScaledBootVec4Effect`, rejected).
- The 2026-12-01 seeded pass (2400 s each) did not move `normalize_vector`, `loadLevelTextureCache`, `mainGameLoop`,
  `allocateSynthVoice`, `sampleTerrainAtNpcPosition` or `updateMenuPerFrame`.
- Three seeded passes (2400 s, then 5400 s) left `tickProgressChannel`, `claimSongSlotForCurrentHandle`,
  `spawnRandomBurstNpc`, `emitFaceDLCommands`, `dealDamagetoDatItem`, `renderRadarSweep`, `initializeRadar` and
  `parseDatEventTriggers` short of 0 (best 115 to 395 on the permuter's scale). Skip them in the permuter and give
  them to a worker.
- `permute_drafts.py` only recognises the standard draft shape (the `// NON_MATCHING` comment directly after
  `#if 0`, LF line endings). Older hand-made drafts in other shapes, such as `applyMeshdef1AnimColors` in mesh_objects.c
  and `computeGridTileEdgeAdjacencyMasks` in terrain_grid_raster.c, are not picked up.

### Stage 2: depth workers, one per file

After stage 1 the remaining drafts are the ones a random search does not solve, so they need a worker who reads
the assembly. Assign per file: all of the file's remaining drafts (lowest score first) plus its undrafted functions
of 201-800 instructions (smallest first). `python3 tools/depth_queue.py --by-file` prints exactly that list.

Prompt template:

```
You are a depth-pass worker on a matching decompilation of Star Wars: Rogue Squadron (N64, USA 1.0).

FIRST read docs/depth_pass/WORKER_BRIEF.md in the repo at C:\Users\jeffk\projects\rogue_squadron64, and the breadth
brief it points to, and follow them exactly.

YOUR FILE (edit nothing else): src/<segment>/<file>.c  (compiler: <default gcc 2.8.1 -O2 | pinned 272 ...>)
YOUR FUNCTIONS, in this order:
1. <name> - draft, score N - <the draft's note>
2. <name> - draft, score N - ...
3. <name> - no draft, 312 instructions
Already through two permuter passes (do not permute again unless you restructure them): <names or "none">
Earlier report to read first: docs/breadth_pass/reports/<file>.md
You have a full budget. If you are interrupted and resumed, carry on; do not treat it as running out of time.

Finish with the final message in the exact format the depth brief gives.
```

Keep the list to what one worker can do: about six drafts, or three or four undrafted mid-sized functions, or a mix.
For a file with more than that (display_list_builder, explosion_effects, musyx_synth), run successive workers on the same file, never parallel ones.

Depth workers may run the permuter themselves (one run, two threads each). On this machine (12 cores, 7 GB in WSL)
that means at most four depth workers at a time.

The list of files, with each file's drafts and undrafted functions, comes from
`python3 tools/depth_queue.py --by-file`. The table that was here dated from 2026-11-28 and is out of date; the
current order of files is in [the roadmap](../ROADMAP.md), phase 3. Two notes from the old table still apply:

- `src/main/display_list_builder.c` is built at `-O3`, so earlier functions are inlined into later ones.
- In `src/main/video_scheduler.c` the drafts probably want the arbiter globals merged into one struct symbol each (see its
  report).

### Stage 3: second permuter pass

Once the workers are done, run `permute_drafts.py --seed --time 2400` over whatever drafts remain. Workers reshape
drafts and lower scores, and a draft that is one register pair away is where the permuter does best.

### Giants: one worker per function (since 2026-11-30)

Waves of four Opus workers on functions over 800 instructions have been the best-yielding depth work. In waves 4 to
12, 36 giants matched; 6 are drafts (scores 2, 2, 4, 11, 60, 88). Each wave is logged in `docs/BRANCH_SUMMARY.md`. What workers
learned is in the worker brief's "Giants" section; **add each wave's new lessons there** (worker-side) or here
(orchestrator-side), not only in the per-file reports.

**Picking targets.** List what is left with a scratch script over `src/**/*.c` that sizes each `INCLUDE_ASM` from its
`.s`. Prefer, in order:
1. Giants whose file is otherwise all C or nearly so. The file's structs and helpers make the giant readable.
2. Giants with C in the `build-check` fork. The clone is at `~/rs64_work/build-check-fork`; re-clone per
   `docs/port_pass/HANDOFF.md` if it is gone. A scratch script that finds each name's definition there and counts the
   `__asm__` lines in its body sorts the leads quickly. A search by name misses renamed functions
   (`spawnCutsceneDebrisField` is `dfImpl` there), so never tell a worker the fork has no C; say "not found by name".
3. NPC handlers (`npc*Update`, `*NpcHandler`, the handlers registered in `main/dat_npc_setup.c`). Matched siblings make
   them the cheapest.

Never two workers in one file. Leave drafts that the report says were exhausted out of the assignment.

**Prompt.** Use the stage 2 template, with these additions:
- Name the giant first and the file's smaller functions after it, "only if time allows".
- Point the worker at the brief's "Giants" section and the reports of two matched siblings.
- Give the fork path and the port quality bar. Call out any barrier or register-asm variable seen in the fork's body.
- Give a unique scratch dir under `~/rs64_work/giant_<name>/`.
- Remind the worker: Python only in WSL; kill its background loops when it finishes.

**Verifying.**
- `check_func.py <file>` must end in `OBJECT MATCH`.
- `grep -n __asm__` the file. Only the `sqrtfAsm`/`sqrtfAsmMovable`/`fabsfAsm` helpers and a trailing rodata padding `.word`
  block are acceptable.
- The owner-approved trick classes are a no-op branch, integer address arithmetic and a dead store, each with a
  comment; dead code that reads like leftover code (unused counters, dead clamps) marked `// TODO(revisit):`
  (2026-12-03); an always-false NULL check guarding a dead store (2026-12-03, controller_input); an identical-arms branch on a real field
  (`type == 2` in npc_slots, 2026-12-04), marked `// TODO(revisit):`. Rejected: other meaningless
  tests (`(s32)self == 2`) and unread accumulators. Anything else goes to the owner. An uninitialised read, a missing check or an out-of-table read is accepted only when the target assembly shows the original does the same, with a `// original game bug, kept to match` comment (owner decision 2026-12-01).
- A worker's background work can outlive its report. Before the gate, check `pgrep -af 'permuter|until'` in WSL and
  kill leftovers.
- The same report may arrive twice (once at hand-back, again when the worker's background job ends). Check
  `git status` before acting on the second copy.

**Orchestrator fixes after the wave** (only with no worker running):
- *Relocation-only drafts.* **Re-split while the draft is still `INCLUDE_ASM`**: splat only writes `.s` files for
  functions that still have an `INCLUDE_ASM` line, so switching the draft on first leaves the old `.s` (and the old
  `build/ref`) in place. Append the worker's lines to `reloc_addrs.txt`, re-split with
  `~/venvs/rogue_squadron64/bin/splat split roguesquadron.yaml`, then
  `git checkout -- roguesquadron.ld undefined_syms_auto.txt`. Run `make`, check the hash, run
  `check_func.py --snapshot`, then switch the draft on (delete its `INCLUDE_RODATA` if the worker says so) and check.
  A target label at `sym+N` (`D_main_bss_801375EC`) is folded by `addend:+0xN` reloc lines, not by a symbol size.
  A stray `D_*` label inside a function, made by words elsewhere that read as a `lui`/`addiu` pair, goes away with
  `D_<seg>_<addr> = 0x<addr>; // ignore:true segment:<seg>` in `symbol_files/ignored_symbols.txt`. Scope it to the
  segment, because the three overlays share vram. Check the `.s` afterwards: only the address comment should be
  left.
- *A new symbol inside a bss block.* splat only emits a `dlabel` for a bss address that something references
  directly. A new symbol that is only reached through addend relocs (a thread stack's top) gets no label, and the
  link fails with an undefined reference. Use the enclosing symbol plus an addend instead (`D_main_bss_8011A920
  addend:+0x2008` for `initVideoSubsystem`), with commented integer address arithmetic in the C. Giving the
  enclosing symbol a smaller size in the symbol file does not make splat split there either (tried for
  `thread3_video_handle`, wave 16): go straight to the addend form.
- *A function split by an `alabel`.* When the target `.s` has an `alabel func_...` inside a function (spimdisasm
  guessed a second entry), `build/ref` keeps that split and `check_func.py` reports `MISSING` for a correct draft.
  Enable it by hand, build, check the hash, then re-snapshot; the file then prints `OBJECT MATCH`
  (`initObjectAnimAndDetail`, wave 16).
- *Several drafts at once.* Batch every reloc and symbol fix of the wave into one re-split. Switching a standard
  draft on means deleting its `INCLUDE_ASM` line, the blank line, `#if 0`, the comment and the matching `#endif`. A
  ten-line Python script that does this (and asserts the shape) avoids hand edits on files of several thousand
  lines.
- *Prototype requests.* Try them, then check every file that includes the header. When the definition and a caller
  need different parameter types (`checkAndReturnByteFlagAsU8`, `findNpcInScaledBoxRegionExcludingPair`), leave no
  header prototype and keep commented local declarations. When moving a prototype into a header, find **every**
  local declaration form (`grep -rn -E '^[a-z].*name\(.*\);' src`, since callers declare it with different parameter
  lists) and add the header's `#include` where a caller lacks it. A caller left with no declaration still compiles
  and matches through an implicit declaration, so `check_func.py` will not catch it. Grep the check output for
  `^OBJECT`: a file that fails to compile prints no `OBJECT` line, and its last line may be a warning.
- *Gate.* Full `make`, then the hash, `--snapshot` and `check_all.sh`. Log the wave in `BRANCH_SUMMARY.md`.
- *Pacing.* Workers take 4 to 75 minutes. When the owner says to keep going while one worker of the last wave is
  still running, count it as a slot and launch the rest. Hold the next full wave until all of them are back, so the
  re-split and gate get a quiet tree.
- *Usage limits.* A worker caught by a usage limit shows as running and resumes when usage resets. Leave it, and
  check `git status` on its file before assuming anything.
- *Push.* Ask the owner before each push unless they have said otherwise in the current session.

## Verifying and committing

Exactly as in the breadth pass: check the worker's file yourself with `check_func.py` (must end in `OBJECT MATCH`),
commit only that file and its report, and run the full build, the ROM hash comparison and
`check_func.py --snapshot` only when no worker is running. Two extra checks for depth results:

- Read the diff of anything that matched after a long struggle. Reject inline assembly other than the `sqrtfAsm`,
  `sqrtfAsmMovable` and `fabsfAsm` helpers, and reject a "match" that works by defining symbols or data in an `__asm__` block to dodge a relocation
  or rodata problem; those are orchestrator fixes (symbol files, yaml), not C.
- A draft that got worse (higher score than before, or no longer compiles when switched on) should be reverted to
  the committed version. `git diff` on the file shows it; workers are told never to leave one worse.
- When a worker proposes a struct redeclaration (a global becoming a field of a struct that starts earlier), choose
  the start that changes the fewest other accesses. In gcc 2.7.2 a field at a nonzero offset is not codegen-neutral:
  a read-modify-write of it (`s.x ^= 1`) keeps the address in a register, and in_struct changes reloads. Test the
  rename by a clean build and a ROM byte compare (`cmp -l build/tyler.z64 rogue_squadron.z64`, then `nm -n` on
  the elf to find the function): check_func reports every renamed relocation as a diff until the refs are
  re-snapshotted, so it cannot tell a pure rename from a real change. Example: SpSchedFlags at 0x8011A89A, not
  0x8011A898 (display_list_builder report, "Orchestrator follow-up").

## What is known not to work

So that nobody pays for it twice:

- Reasoning about register allocation and scheduling from first principles by hand (allocation priority, scheduler
  tie-breaks) was tried at length on `despawnCutsceneNpcSlot`, `spawnDistanceScaledDebrisBurst` and
  `slotEffectHandlerDispatch` and produced no match; the last one fell to the permuter in minutes with two
  `do { } while (0)` wrappers. Try the cheap structural edits and the permuter before deep analysis.
- Running the permuter on a draft that still has a missing or extra instruction. Its score barely moves.
- Longer permuter runs on a draft that did not move at all in 40 minutes.
- Changing a file's compiler or flags to fix one function. Every file is built with one setting; `--try-compilers`
  on a single function is only useful for files with no C in them yet.

## Cost

There is no measured yield for depth work yet. For calibration only: a breadth worker cost 200k to 460k tokens (as
the harness reported it) and produced about 8 matches; depth targets are the functions those workers failed on or
skipped, so expect far fewer matches per worker, with most of the output being lower scores and better notes. A
sensible way to start is one stage-2 wave of four workers on the files at the top of the table, then decide from
what comes back. Stage 0 and stage 1 cost no agent tokens at all and should always come first.
