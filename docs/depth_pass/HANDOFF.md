# Depth pass hand-off

Written 2026-11-28 on Machine B, branch `match-fanout`, after commit `708b2f5`. The depth pass is the stage after
the breadth pass: instead of sweeping every small function in a file once, it goes back for the functions that
resisted, and for the mid-sized ones the breadth workers skipped. This file is for the orchestrating session.
Workers read [WORKER_BRIEF.md](WORKER_BRIEF.md) (which in turn builds on `docs/breadth_pass/WORKER_BRIEF.md`).

Read [the breadth hand-off](../breadth_pass/HANDOFF.md) first. Its sections on the environment, the
launch / verify / commit loop, the safety rules and what happens at the usage limit apply here unchanged and are not
repeated.

## Scope

| Target | Count now | Where it comes from |
|---|---|---|
| Near-miss drafts (`#if 0 // NON_MATCHING: score N`) | 102 | left by pilot and breadth workers; 34 have score 10 or less, 32 are 11-30, 32 are 31-80, 4 are above 80 |
| Functions of 201-800 instructions with no draft | 198 | 120 of 201-400, 53 of 401-600, 25 of 601-800; 36 of the 198 are in files reserved by Machine A |
| Out of scope: functions over 800 instructions ("giants") | 57 | a later phase, one worker per function |
| Out of scope: smaller functions with no draft | 280 | breadth pass work in files no worker has visited yet |

The live lists come from a tool, not from this file:

```
python3 tools/depth_queue.py              # summary, drafts by score, undrafted 201-800 by size
python3 tools/depth_queue.py --by-file    # per file: its drafts and its undrafted functions
python3 tools/depth_queue.py --drafts     # drafts only, lowest score first, with each draft's note
```

**Do not start depth work on a file the breadth pass has not visited.** Its small functions are cheaper and teach
the struct layouts the big ones need. The files visited so far are the ones with a report in
`docs/breadth_pass/reports/` plus the six pilot files (84830, 1EE30, 738F0, 1381D0, jfif_handling, 0CC9A0). Never
put a depth worker and a breadth worker on the same file at the same time.

## Order of work

The stages are ordered by cost per match, cheapest first.

### Stage 0: free wins, no agents

Do the "Orchestrator fixes waiting for a drained pool" table in the breadth hand-off, then run
`python3 tools/try_enable_drafts.py --all`. Five drafts already have identical instructions and need only this:

| Draft | File | What it waits for |
|---|---|---|
| integrateCraftVelocityAndCollide (score 1) | src/mission_overlay/0AEFF0.c | `%lo` pairing in the target `.s`, through `reloc_addrs.txt` |
| getCraftRecordByIdx (2) | src/main/6C310.c | symbol `D_main_bss_80137DBC` is `gPlayers + 4` |
| func_mission_overlay_800FA250 (2) | src/mission_overlay/0FAE50.c | `D_8009EC44` is ignored in `symbol_files/ignored_symbols.txt` |
| buildPlayerCraftAssetTemplate (2) | src/main/61FC0.c | its 1.0f must be a literal now that the file owns its rodata (a one-line edit in the draft) |
| serviceVoicePoolFrame (4) | src/main/9BB60.c | u32-to-f32 constants as literals, plus `D_main_80153420 + 0x1218` against `D_main_bss_80154638` |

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
- `permute_drafts.py` only recognises the standard draft shape (the `// NON_MATCHING` comment directly after
  `#if 0`, LF line endings). Older hand-made drafts in other shapes, such as `applyMeshdef1AnimColors` in 56F50.c
  and `computeGridTileEdgeAdjacencyMasks` in 42AF0.c, are not picked up.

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
For a file with more than that (08510, 738F0, 84830), run successive workers on the same file, never parallel ones.

Depth workers may run the permuter themselves (one run, two threads each). On this machine (12 cores, 7 GB in WSL)
that means at most four depth workers at a time.

Files that are ready now, with the most to gain first (drafts / undrafted 201-800):

| File | Drafts | Undrafted | Notes |
|---|---|---|---|
| src/main/08510.c (272 -O3) | 5 | 15 | ten of the undrafted are 203-449 and were never reached; at -O3 earlier functions are inlined into later ones |
| src/main/84830.c (272) | 6 | 7 | the breadth hand-off's second-pass item for this file (jump-table functions under 200) comes first |
| src/main/738F0.c | 4 | 9 | pilot file; `transformLimbStrideAnchorsLocal` needed a bare `sqrt.s`, which the `sqrtfAsm` helper should now give (not tried yet); `initWaterSprayParticles` is blocked until `npcWaterSprayUpdate` (same "wtrspray" string) is decompiled |
| src/cinematic_overlay/1381D0.c | 4 | 6 | pilot file; `load_cutscene` is blocked on rodata shared with a function still in assembly |
| src/mission_overlay/0F09E0.c | 7 | 1 | four drafts at score 8 or less |
| src/mission_overlay/0AEFF0.c | 6 | 0 | four drafts at score 10 or less |
| src/main/1A410.c (272) | 5 | 2 | the drafts probably all want the arbiter globals merged into one struct symbol each; see its report |
| src/main/56F50.c | 5 | 2 | three drafts share one inlined node-rebuild block: solve it once |
| src/main/42AF0.c | 5 | 2 | |
| src/mission_overlay/0CFB20.c | 5 | 2 | |
| src/mission_overlay/0F3E90.c | 5 | 1 | |
| src/main/94F50.c (272) | 4 | 4 | |
| src/main/7CEA0.c | 4 | 3 | two drafts at score 3 or less |
| src/main/4A300.c | 4 | 2 | |
| src/main/61FC0.c | 3 | 1 | |
| src/mission_overlay/0E0790.c | 3 | 1 | two drafts at score 4 or less |
| src/main/6C310.c | 3 | 0 | |
| src/main/9BB60.c (272) | 3 | 0 | |
| src/menu_overlay/115E00.c | 2 | 3 | |
| src/mission_overlay/0EDD50.c | 2 | 1 | |
| src/mission_overlay/0CC9A0.c | 1 | 2 | pilot file |
| 700B0, 832A0, 110410, 0C4DB0, 0E5080 | 2 each | 0 | group two or three of these per worker |
| 04080, 1EE30, 1197D0, jfif_handling, 0DDED0, 0FAE50 | 1 each | 0 | group several per worker, or leave to the permuter |

Files the breadth pass has not visited yet hold most of the other undrafted mid-sized functions (for example
5AD20, intro_crawl_handling, 0AB6E0, 0B64C0, 0B9600 with four or five each). They join this table as the breadth
pass reaches them; the breadth brief already lets its workers attempt functions up to 600 instructions.

### Stage 3: second permuter pass

Once the workers are done, run `permute_drafts.py --seed --time 2400` over whatever drafts remain. Workers reshape
drafts and lower scores, and a draft that is one register pair away is where the permuter does best.

## Verifying and committing

Exactly as in the breadth pass: check the worker's file yourself with `check_func.py` (must end in `OBJECT MATCH`),
commit only that file and its report, and run the full build, the ROM hash comparison and
`check_func.py --snapshot` only when no worker is running. Two extra checks for depth results:

- Read the diff of anything that matched after a long struggle. Reject inline assembly other than the `sqrtfAsm`
  and `fabsfAsm` helpers, and reject a "match" that works by defining symbols or data in an `__asm__` block to dodge a relocation
  or rodata problem; those are orchestrator fixes (symbol files, yaml), not C.
- A draft that got worse (higher score than before, or no longer compiles when switched on) should be reverted to
  the committed version. `git diff` on the file shows it; workers are told never to leave one worse.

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
