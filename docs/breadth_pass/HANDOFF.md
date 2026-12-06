# Breadth pass hand-off

Written 2026-11-28 on Machine B, branch `match-fanout`, at commit `3886cdb`. This is for whoever runs the rest of
the breadth pass: an orchestrating session that hands one source file at a time to Opus worker agents, checks what
comes back and commits it. Workers read only [WORKER_BRIEF.md](WORKER_BRIEF.md); the orchestrator reads this file.

## Where things stand

Updated 2026-11-29 at `57491e7` (`origin/master`). This section used to hold counts from the first day of the pass;
they went stale, so only what cannot be read from a tool is kept here.

- Live counts: `python3 tools/match_queue.py` (293 functions in 88 files at this commit; the pass started at 879).
- The full build matches: `build/tyler.z64` has sha1 `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, `build/ref` was
  snapshotted from that build, and `tools/check_all.sh` gave "checked 159 files, 0 failing".
- A file has been visited when it has a report in [reports/](reports/): what was tried, local structs, header
  declarations that are wrong, and tricks that worked in that file. 16 files with functions left have no report.
- What to run next, and in what order, is in [the roadmap](../ROADMAP.md) (phase 2 is the breadth pass).

## How to run it

One worker per source file (small files a few per worker), never two writers on one file. The loop:

1. Pick the next file(s) from the queue below.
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
  `src/mission_overlay/player_craft_physics.c`).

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

The file-by-file queue that was here was written at `3886cdb` and is out of date. Build the queue from the tools:

```
python3 tools/match_queue.py                      # every file with functions left, by size bucket and compiler
python3 tools/match_queue.py src/main/XXXXX.c     # one file's functions, smallest first
```

- **First visits:** files in that table with no report in `reports/`. The grouping into workers is in
  [the roadmap](../ROADMAP.md), phase 2, wave 1.
- **Second visits:** files with a report that still have functions of 200 instructions or less. Give the worker the
  function names, tell it to read the report first and to leave the other drafts alone.
- "unknown" in the compiler column means no function in the file is in C yet, so the worker has to establish the
  compiler first. "pinned" means the `Makefile` sets gcc 2.7.2 (and sometimes `-O3` or `-ffast-math`) for the file.
- Files whose remaining functions are all over 400 instructions are depth or giants work, not breadth.

## Orchestrator fixes waiting for a drained pool

Each of these should turn an existing draft into a match, or cleans up something a worker had to work around.
**This table was written on 2026-11-28, before the port pass and the audit fixes, and has not been rechecked
since.** Confirm each row against the current tree before acting on it, and delete the rows that are done.
After a fix, `python3 tools/try_enable_drafts.py <file.c>` switches on every draft that now matches.

| What | Where | Detail |
|---|---|---|
| Unpaired `%lo` in generated asm | `integrateCraftVelocityAndCollide` in src/mission_overlay/player_craft_physics.c | Its `.s` has `lw $v0, 0xB50($v0)`; it should be `%lo(D_main_bss_80130B50)($v0)`. Fix through `reloc_addrs.txt` so splat regenerates it correctly, not by editing `asm/`. The draft is otherwise byte-identical. |
| Ignored symbol | `func_mission_overlay_800FA250` in src/mission_overlay/mission_flow.c | `D_8009EC44` is `ignore:true` in `symbol_files/ignored_symbols.txt`, so the reloc name cannot match. |
| Symbol name inside a struct | `getCraftRecordByIdx` in src/main/craft_npc_spawning.c | Target reloc is `D_main_bss_80137DBC`, which is `gPlayers + 4`. |
| Same, bss sub-symbol | `serviceVoicePoolFrame` in src/main/voice_pool.c | `D_main_80153420 + 0x1218` against `D_main_bss_80154638`; it also needs its u32-to-f32 constants as literals now. |
| Two constants in one rodata symbol | `applyPlayerSlotAnimChannelKeyframe` in src/menu_overlay/craft_select_menus.c | `INCLUDE_RODATA D_menu_overlay_800A5C18` holds two words and has to be split. |
| Fourteen `TODO` asm blocks | src/main/asset_dma_manifest.c, font_and_player_anim.c, craft_npc_spawning.c, model_animation.c, streamed_voices_3d_audio.c | Rodata that only already-decompiled C uses through an `extern` is emitted from a small `__asm__` `.word` block. Replace each with the literal in the C code (strings used twice in one function, and floats in 2.8.1 files, need care) and delete the block. |
| Absolute symbol defined in a C file | `initDmaSlots` in src/main/asset_dma_manifest.c | Matches through `asm(".set dataBlockHeaderSize, 0x40")`; it belongs in the linker script or a symbol file. |
| Rodata still assembly | `main/01060` (one symbol of src/main/controller_si_polling.c; the yaml comment says tying it failed before) and `main/3B4C0` (`strCableCam`, probably the start of effect_objects's rodata, which is reserved) | Same change as commit `f7f84f2` made for eleven other segments. |
| Header declarations that are wrong | see the reports | `include/main/texture_loader.h`: `findMatchingTextureRecursive` returns `u16`, and the include guard is `MAIN_1D000_H` (it silently suppresses `main/math_vec_trig.h`). `include/main/math_vec_trig.h`: `normalize_vector` returns `f32`. `include/main/font_and_player_anim.h`: `resolvePlayerAnimChannelKeyValue` returns `s16`; `findCharEntryAltValueByKey` second parameter is not `u8`. `include/main/display_list_builder.h`: `enqueueMeshForDeferredRelease` returns `s32`. `include/main/terrain_grid_raster.h`: `load_level_hmp` takes three arguments. `hud_targeting.h`: `isHudSecondaryWeaponActive` returns `u8`. `dispatchAudioCommand` fifth parameter is `s32`. `initActorMotionParams` arg 2 and `mat34CrossRowsAndCopyPos` arg 3 are `f32`. Found in the 2026-11-28 depth waves (the definitions are matched C, so changing their parameters needs a re-check of that function too): `printLevelSelectWeaponText` and `setupPlayerCraftDisplayAnim` (menu_overlay/craft_select_menus) are called with one argument more than they declare (craft_select_menus calls them through a cast function pointer); `initPlayerSlotAnimationChannelFull` (main/font_and_player_anim) args 4-6 are signed, which craft_select_menus declares locally as `(u16, s8, u16, s16, s16, s16, f32)`. `extractTextBeforeFmtChar` was fixed in `include/menu_overlay/hangar_scene.h` (returns `char *`). Workers worked around all of these locally with casts or `#define` around the include; fixing a header means removing those workarounds in the same commit and re-checking every file that includes it. |
| Makefile pin | any "unknown" file whose worker reports `needs override` | Add `build/src/<seg>/<file>.s: N64CC = $(GCC272SN0001)` (and `OPTFLAGS = -O3` or `CFLAGS += -ffast-math` if reported) next to the existing pins, then full build. So far every unknown file has turned out to be the default. |

## Rodata (what changed today, and why workers care)

Until commit `f7f84f2`, fourteen rodata ranges in the main segment were standalone assembly. Any function in the
affected files that used a float literal, a string or a `switch` could not match from C, because the compiler's own
copy of the constant landed in a different place from the named `D_main_...` symbol. Eleven ranges now belong to
their C files (asset_dma_manifest, video_scheduler, npc_slots, npc_spawn_groups, grid_layer, grid_cell_mesh, animation_phase_pools, font_and_player_anim, craft_npc_spawning, model_animation, musyx_synth, streamed_voices_3d_audio, voice_pool). A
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
