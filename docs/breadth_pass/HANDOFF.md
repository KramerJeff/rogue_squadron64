# Breadth pass hand-off

Written 2026-11-28 on Machine B, branch `match-fanout`, at commit `3886cdb`. This is for whoever runs the rest of
the breadth pass: an orchestrating session that hands one source file at a time to Opus worker agents, checks what
comes back and commits it. Workers read only [WORKER_BRIEF.md](WORKER_BRIEF.md); the orchestrator reads this file.

## Where things stand

- 637 functions are still `INCLUDE_ASM` (padding `fake_func_*` not counted), in 118 files. The pass started at 879.
- 28 files have been through one worker each: 229 functions matched by workers, plus 13 drafts that matched once
  their files owned their rodata (see "Rodata" below). 103 unmatched drafts are in the tree as
  `#if 0 // NON_MATCHING: score N - ...` blocks under their `INCLUDE_ASM` line.
- The tree is clean and the full build matches: `build/tyler.z64` has sha1
  `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, and `build/ref` was snapshotted from that build.
- Nothing on this branch has been pushed. Pushing is the repo owner's call; do not push unless asked.
- No worker is running. Two launches (84830 second pass, 94A80) were cancelled before they started.
- Each finished worker left notes in [reports/](reports/): what it tried, local structs it declared, header
  declarations that are wrong, and tricks that worked in that file.

## How to run it

One worker per source file (small files a few per worker), never two writers on one file. The loop:

1. Pick the next file(s) from the queue below. Check `IN_PROGRESS.md` first: files in its table belong to another
   machine and are off limits.
2. Start an Opus agent with the prompt template below. Run a few at a time (see "Cost").
3. When a worker reports, verify its file yourself, then commit only that file and its report:
   ```
   python3 tools/check_func.py src/main/XXXXX.c | tail -2     # must end with OBJECT MATCH
   git add src/main/XXXXX.c docs/breadth_pass/reports/XXXXX.md
   git commit -m "Match N ... functions in main/XXXXX"
   ```
   A worker's message is a claim, not proof. Do not commit a file that does not give `OBJECT MATCH`.
4. Refill the free slot and repeat.
5. When no worker is running ("drained"), and only then: run the full build, compare the ROM hash, and refresh the
   reference objects. Do the orchestrator fixes listed below at these points.
   ```
   make -j10 && sha1sum build/tyler.z64        # ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d
   python3 tools/check_func.py --snapshot      # only after the hash matched
   bash tools/check_all.sh                     # expect "checked 159 files, 0 failing"
   ```

Rules that keep this safe:

- Never run `make`, `splat`, or `check_func.py --snapshot` while a worker is editing. A half-edited file would be
  built into the ROM, or worse, snapshotted as the reference that every later check compares against.
- Workers edit only their own `.c` file and their report. Headers, `Makefile`, `roguesquadron.yaml`,
  `provisional.ld`, symbol files and tools are the orchestrator's, changed only when drained.
- The only inline assembly allowed inside a C function is the two one-line helpers described in the worker brief,
  `sqrtfAsm` and `fabsfAsm`. The repo owner approved `fabsfAsm` on 2026-11-28 (first used in
  `src/mission_overlay/0AEFF0.c`).

### Environment on Machine B

Windows checkout at `C:\Users\jeffk\projects\rogue_squadron64`; every build tool runs in WSL `Ubuntu-24.04` at
`/mnt/c/Users/jeffk/projects/rogue_squadron64`. From Git Bash:

```
MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/Users/jeffk/projects/rogue_squadron64 && <command>" < /dev/null
```

- `$variables` and loops are swallowed inside that `bash -c "..."`; put anything non-trivial in a script file.
- Windows has no python. `git` only works on the Windows side (WSL reports dubious ownership).
- Re-splitting: `~/venvs/rogue_squadron64/bin/splat split roguesquadron.yaml` (splat is pinned below 0.50). It
  rewrites two tracked files that must be restored afterwards:
  `git checkout -- roguesquadron.ld undefined_syms_auto.txt`. The build links with `provisional.ld`.
- `asm/` is generated and not in git. Anyone pulling commit `f7f84f2` or later must re-run splat before building.

### Worker prompt template

```
You are a worker on a matching decompilation of Star Wars: Rogue Squadron (N64, USA 1.0): turning
INCLUDE_ASM(...) functions in one C file into C that compiles to byte-identical machine code.

FIRST read docs/breadth_pass/WORKER_BRIEF.md in the repo at C:\Users\jeffk\projects\rogue_squadron64 and follow it
exactly (environment, tools, method, hard rules, matching hints, hand-back format).

YOUR FILE (edit nothing else): src/<segment>/<file>.c
- <N> functions still in assembly: <a> of up to 100 instructions, <b> of 101-200, <c> of 201-400, <d> over 400.
- <"K functions are already in C in this file, so it is its own best reference" | "COMPILER UNKNOWN: no function
  is in C yet; follow step 6 of the brief">
- Compiler: <"the Makefile default (gcc 2.8.1 -O2)" | "pinned in the Makefile to gcc 2.7.2 -O2/-O3">;
  check_func.py follows the Makefile automatically.
- <for a second pass: name the functions to do, and say which drafts to leave alone>
- You have a full budget. If you are interrupted and resumed, carry on; do not treat it as running out of time.

Report file: docs/breadth_pass/reports/<file>.md
Finish with the short final message in the exact format the brief gives.
```

Get the numbers for a file from `python3 tools/match_queue.py` (whole table) or
`python3 tools/match_queue.py src/main/XXXXX.c` (its functions, smallest first).

### Cost, and what happens at the usage limit

- A worker takes 10 to 30 minutes and the harness reported 200k to 460k tokens for each. The yield so far is about
  8 matches and 3 to 4 drafts per worker; files with many functions under 200 instructions do best.
- Twelve workers in parallel used up the 5-hour usage limit in about an hour. When that happens every running
  worker dies mid-edit, leaving its file in whatever state the last edit left it. After the limit resets, resume
  each one by sending it a message (do not start a new agent on the same file) and tell it explicitly that it has a
  full budget: two resumed workers assumed they were out of time and stopped early.
- A smaller pool (four to six) loses less work to each interruption and costs the same in total.

## Queue

Counts are from `tools/match_queue.py` at `3886cdb`: functions left, then how many are up to 100, 101-200, 201-400
and over 400 instructions. "272" means the file is pinned to gcc 2.7.2 in the Makefile; "unknown" means no function
in the file is in C yet, so the worker has to establish the compiler first.

### 1. Files no worker has touched, best expected yield first

| File | Left | <=100 | <=200 | <=400 | >400 | Compiler | Notes |
|---|---|---|---|---|---|---|---|
| src/main/94A80.c | 9 | 8 | 1 | 0 | 0 | unknown | next to 84830/94F50, which are 272: try `--cc 272` |
| src/main/6E500.c | 9 | 4 | 5 | 0 | 0 | default | |
| src/main/3F160.c | 9 | 4 | 4 | 1 | 0 | default | rodata moved into the file today |
| src/main/1D000.c | 9 | 4 | 4 | 1 | 0 | 272, -ffast-math | half floating point |
| src/main/55250.c | 6 | 5 | 1 | 0 | 0 | default | rodata moved into the file today |
| src/main/06560.c | 8 | 2 | 4 | 2 | 0 | default | |
| src/main/48A50.c | 8 | 2 | 3 | 2 | 1 | default | |
| src/mission_overlay/0EA6E0.c | 7 | 5 | 0 | 1 | 1 | default | |
| src/mission_overlay/100A00.c | 8 | 4 | 1 | 2 | 1 | default | |
| src/mission_overlay/0BAFF0.c | 8 | 2 | 3 | 2 | 1 | unknown | |
| src/mission_overlay/0C89C0.c | 8 | 3 | 1 | 3 | 1 | unknown | |
| src/main/463D0.c | 6 | 2 | 2 | 2 | 0 | unknown | rodata moved into the file today |
| src/main/544B0.c | 6 | 3 | 1 | 2 | 0 | default | |
| src/main/65540.c | 6 | 1 | 3 | 1 | 1 | default | |
| src/mission_overlay/0D38A0.c | 6 | 0 | 4 | 1 | 1 | unknown | |
| src/mission_overlay/0ADF80.c | 5 | 2 | 2 | 0 | 1 | default | |
| src/mission_overlay/0C70B0.c | 5 | 3 | 1 | 0 | 1 | default | |
| src/main/40F10.c | 6 | 2 | 1 | 1 | 2 | default | rodata moved into the file today |
| src/main/7B470.c | 6 | 2 | 1 | 1 | 2 | unknown | |
| src/menu_overlay/intro_crawl_handling.c | 7 | 1 | 2 | 2 | 2 | default | |
| src/mission_overlay/0AA780.c | 5 | 3 | 0 | 2 | 0 | default | half floating point |
| src/mission_overlay/0B81D0.c | 6 | 1 | 2 | 2 | 1 | unknown | |
| src/mission_overlay/0BC930.c | 5 | 0 | 3 | 2 | 0 | unknown | |
| src/mission_overlay/0BD840.c | 5 | 1 | 2 | 2 | 0 | unknown | |
| src/mission_overlay/0BE650.c | 5 | 0 | 2 | 3 | 0 | unknown | |
| src/mission_overlay/0CAE70.c | 5 | 1 | 2 | 1 | 1 | unknown | |
| src/mission_overlay/0E7DD0.c | 5 | 2 | 1 | 1 | 1 | unknown | |
| src/mission_overlay/0FCA20.c | 6 | 0 | 3 | 0 | 3 | default | |
| src/mission_overlay/0B4EC0.c | 5 | 0 | 2 | 2 | 1 | default | |
| src/mission_overlay/0B64C0.c | 6 | 0 | 2 | 2 | 2 | default | |
| src/mission_overlay/0B9600.c | 5 | 0 | 1 | 3 | 1 | unknown | |
| src/mission_overlay/0AB6E0.c | 5 | 0 | 0 | 4 | 1 | default | |
| src/main/68990.c | 5 | 0 | 2 | 1 | 2 | unknown | 43% floating point |
| src/main/5AD20.c | 6 | 1 | 0 | 1 | 4 | default | |

Small files, a few per worker (each group is one worker; all files in a group are edited by that worker only):

| Group | Files (functions left) |
|---|---|
| A | src/main/01850.c (5), src/main/02420.c (5) - both 272 |
| B | src/main/97D20.c (4, 272), src/main/6B8B0.c (4) |
| C | src/main/9CED0.c (4, unknown), src/main/98960.c (4, 272, rodata moved into the file today) |
| D | src/main/61290.c (4), src/main/5FA70.c (4) |
| E | src/mission_overlay/0D6BE0.c (4), src/mission_overlay/0C0390.c (4) |
| F | src/mission_overlay/0ECD10.c (3), src/mission_overlay/0D5AD0.c (3, unknown) |
| G | src/main/6A6F0.c (3), src/main/24570.c (3, 272), src/main/06170.c (3) |
| H | src/mission_overlay/0ED2F0.c (2), 0E9640.c (2), 0DCF00.c (2), 0AB2D0.c (2, unknown) |
| I | src/menu_overlay/12CA40.c (2), src/menu_overlay/132FA0.c (1), src/main/7ACF0.c (2, unknown), src/main/79E80.c (2) |
| J | src/main/66FB0.c (2), src/main/66660.c (2), src/main/56630.c (2), src/main/55AF0.c (2) |
| K | src/main/080E0.c (2, unknown), src/main/07800.c (2), src/main/07F80.c (1, 272), src/main/08120.c (1) |
| L | src/mission_overlay/level_objective_handling/lv_0.c (1), 0EDA10.c (1), 0EC590.c (1), 0E4C70.c (1) - last three unknown |
| M | src/mission_overlay/0C84A0.c (1), 0C7EB0.c (1), 0C00A0.c (1, unknown), 0BF800.c (1) |
| N | src/main/7A8E0.c (1), 5A750.c (1), 562A0.c (1), 3EBA0.c (1, unknown) |
| O | src/main/24D30.c (1, 272 -O3), src/main/033C0.c (1, see rodata exception), src/main/031B0.c (1, 272 -O3) |

### 2. Second pass on files a worker already visited

Give the worker the function names; tell it to read the existing report first and to leave the other drafts alone.

| File | What is worth a second worker |
|---|---|
| src/main/84830.c (272) | Unblocked today: `seqCmdHandler40`..`46` (about 60 each), `soundMacroPushEffectEvent` (46), `dispatchAudioCommand` (212) are jump-table functions and the tables are now in this file. Never reached: `allocateSynthVoice` (224), `findActiveVoiceByKeyPair` (237), `startNoteOnVoice` (260), `dispatchSequencerNoteEvent` (304), `applyNoteEventToGroup` (319), `resetChannelStateRecord` (373). Highest-value item in the whole queue. |
| src/main/08510.c (272 -O3) | Never reached: `emitTexturedFaceGeometry` (203), `resetVertexCacheSlot` (206), `emitFaceDLCommands` (229), `renderUnlitMeshFaces` (272), `transformSceneLights` (287), `processSceneNode` (373), `buildAndRegisterDefaultMaterial` (388), `submitGfxFrame` (413), `emitMaterialTexturedDL` (447), `emitMaterialTexturedDLAlt` (449) |
| src/main/94F50.c (272) | Never reached: `advanceSongRegion` (219), `stepActiveSongTracks` (279), `processSongByHandle` (377), `startSongSequence` (386) |
| src/main/7CEA0.c | Never reached: `npcVortexUpdate` (415), `spawnWorldDevastatorVacuumDebris` (493), `npcShieldGeneratorUpdate` (501) |
| src/main/1A410.c (272) | Never reached: `viRetraceHandlerThread` (215), `spTaskSchedulerThread` (265). Its five drafts want the arbiter globals merged into one struct symbol each (see report). |
| src/main/6C310.c | Drafts that were rodata-blocked and still do not match as written: `allocateAndInitCraftNpcContext` (one `addiu` scheduled early), `attachDebrisModelVariant` (needs a real `switch`; the table is now in its `.s`) |
| src/main/61FC0.c | `buildPlayerCraftAssetTemplate` draft (score 2) probably only needs literals in place of `extern` rodata, like `loadCharTextureSet` did. `startPlayerSlotAnimationChannelLooping` (533) was never tried. |
| src/main/4A300.c | Four drafts with small register differences now that the literals are right; `mapCellGeometryToGridSpace` (468) never tried |
| src/menu_overlay/115E00.c | `initCraftSelectScreen` (472) never tried |
| src/mission_overlay/0F09E0.c | `func_mission_overlay_800EFDE0` (581, jump-table state machine) never tried |
| src/main/56F50.c | `load_hmt_and_hob` (594) never tried. Three drafts share one inlined node-rebuild block; fixing it once probably matches all three. |
| src/main/738F0.c, src/cinematic_overlay/1381D0.c | Pilot files: what is left is mostly over 400 instructions, plus drafts that two permuter passes did not solve |

### 3. Not in the queue

- Reserved by Machine A in `IN_PROGRESS.md` (110 functions): `src/menu_overlay/11B970.c`, `src/main/4D900.c`,
  `src/mission_overlay/0D8450.c`, `src/main/47220.c`. Its permuter window ended on 2026-11-28 around 12:40 AM EST,
  but its results are not in this checkout. Leave them until its rows are removed.
- Only very large functions or exhausted drafts left: `src/main/1EE30.c`, `src/menu_overlay/jfif_handling.c`,
  `src/mission_overlay/0CC9A0.c`, `src/mission_overlay/0FFB10.c`, and the files in the table of
  `tools/match_queue.py` whose remaining functions are all over 400 instructions.
- `IN_PROGRESS.md` carries a paragraph saying Machine B has taken every other file. Machine A only sees it once this
  branch is pushed. Remove the paragraph when the pass ends.

## Orchestrator fixes waiting for a drained pool

Each of these should turn an existing draft into a match, or cleans up something a worker had to work around.
After a fix, `python3 tools/try_enable_drafts.py <file.c>` switches on every draft that now matches.

| What | Where | Detail |
|---|---|---|
| Unpaired `%lo` in generated asm | `integrateCraftVelocityAndCollide` in src/mission_overlay/0AEFF0.c | Its `.s` has `lw $v0, 0xB50($v0)`; it should be `%lo(D_main_bss_80130B50)($v0)`. Fix through `reloc_addrs.txt` so splat regenerates it correctly, not by editing `asm/`. The draft is otherwise byte-identical. |
| Ignored symbol | `func_mission_overlay_800FA250` in src/mission_overlay/0FAE50.c | `D_8009EC44` is `ignore:true` in `symbol_files/ignored_symbols.txt`, so the reloc name cannot match. |
| Symbol name inside a struct | `getCraftRecordByIdx` in src/main/6C310.c | Target reloc is `D_main_bss_80137DBC`, which is `gPlayers + 4`. |
| Same, bss sub-symbol | `serviceVoicePoolFrame` in src/main/9BB60.c | `D_main_80153420 + 0x1218` against `D_main_bss_80154638`; it also needs its u32-to-f32 constants as literals now. |
| Two constants in one rodata symbol | `applyPlayerSlotAnimChannelKeyframe` in src/menu_overlay/115E00.c | `INCLUDE_RODATA D_menu_overlay_800A5C18` holds two words and has to be split. |
| Fourteen `TODO` asm blocks | src/main/04080.c, 61FC0.c, 6C310.c, 832A0.c, 98960.c | Rodata that only already-decompiled C uses through an `extern` is emitted from a small `__asm__` `.word` block. Replace each with the literal in the C code (strings used twice in one function, and floats in 2.8.1 files, need care) and delete the block. |
| Absolute symbol defined in a C file | `initDmaSlots` in src/main/04080.c | Matches through `asm(".set dataBlockHeaderSize, 0x40")`; it belongs in the linker script or a symbol file. |
| Rodata still assembly | `main/01060` (one symbol of src/main/033C0.c; the yaml comment says tying it failed before) and `main/3B4C0` (`strCableCam`, probably the start of 4D900's rodata, which is reserved) | Same change as commit `f7f84f2` made for eleven other segments. |
| Header declarations that are wrong | see the reports | `include/main/1EE30.h`: `findMatchingTextureRecursive` returns `u16`, and the include guard is `MAIN_1D000_H` (it silently suppresses `main/1D000.h`). `include/main/1D000.h`: `normalize_vector` and `vec3NormalizeInto` return `f32`. `include/main/61FC0.h`: `resolvePlayerAnimChannelKeyValue` returns `s16`; `findCharEntryAltValueByKey` second parameter is not `u8`. `include/main/08510.h`: `enqueueMeshForDeferredRelease` returns `s32`. `include/main/42AF0.h`: `load_level_hmp` takes three arguments. `0FCA20.h`: `isHudSecondaryWeaponActive` returns `u8`. `dispatchAudioCommand` fifth parameter is `s32`. `initActorMotionParams` arg 2 and `mat34CrossRowsAndCopyPos` arg 3 are `f32`. Found in the 2026-11-28 depth waves (the definitions are matched C, so changing their parameters needs a re-check of that function too): `printLevelSelectWeaponText` and `setupPlayerCraftDisplayAnim` (menu_overlay/115E00) are called with one argument more than they declare (115E00 calls them through a cast function pointer); `initPlayerSlotAnimationChannelFull` (main/61FC0) args 4-6 are signed, which 115E00 declares locally as `(u16, s8, u16, s16, s16, s16, f32)`. `extractTextBeforeFmtChar` was fixed in `include/menu_overlay/110410.h` (returns `char *`). Workers worked around all of these locally with casts or `#define` around the include; fixing a header means removing those workarounds in the same commit and re-checking every file that includes it. |
| Makefile pin | any "unknown" file whose worker reports `needs override` | Add `build/src/<seg>/<file>.s: N64CC = $(GCC272SN0001)` (and `OPTFLAGS = -O3` or `CFLAGS += -ffast-math` if reported) next to the existing pins, then full build. So far every unknown file has turned out to be the default. |

## Rodata (what changed today, and why workers care)

Until commit `f7f84f2`, fourteen rodata ranges in the main segment were standalone assembly. Any function in the
affected files that used a float literal, a string or a `switch` could not match from C, because the compiler's own
copy of the constant landed in a different place from the named `D_main_...` symbol. Eleven ranges now belong to
their C files (04080, 1A410, 3F160, 40F10, 463D0, 4A300, 55250, 61FC0, 6C310, 832A0, 84830, 98960, 9BB60). A
function still in assembly now carries its rodata in its own `.s`; rodata that no assembly function owns is pulled
in with `INCLUDE_RODATA` lines in address order. The worker brief explains what to do when `check_func.py` reports a
`.rodata` size problem. One thing splat does not do: it writes a standalone file only for symbols named in an
`INCLUDE_RODATA` line, and never for a symbol whose single user is a function that is already C. That is where the
fourteen `TODO` blocks above came from.

## After the breadth pass

- Permuter over the drafts: `python3 tools/permute_drafts.py --time 2400 --parallel 6 -j 2` (add `--seed` to
  continue from an earlier run's best candidates in `~/permuter_runs/`). Two passes over the pilot's drafts gave 14
  matches. Needs the machine to itself: no workers at the same time.
- Functions over 600 instructions were out of scope for workers. 82 of the 637 remaining functions are that large.
