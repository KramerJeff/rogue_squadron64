# Worker brief: matching a function

This is for any agent that turns `INCLUDE_ASM(...)` functions of Star Wars: Rogue Squadron (N64, USA 1.0) into C
that compiles to byte-identical machine code. An orchestrating session (see [HANDOFF.md](HANDOFF.md)) gives you one
source file and either a list of functions in it or the whole file. Nobody else touches your file while you work,
and you must not touch anyone else's.

**Status (2026-12-23).** Every function is in C and no draft is left. The steps for `INCLUDE_ASM` functions and drafts
apply only if a function goes back to assembly. The rules, the compiler behaviour and the tricks apply to any edit that
must keep a file at `OBJECT MATCH`.

It merges the breadth and depth pass briefs (2026-11-28 to 2026-12-06). Read the sections up to "First things to
try" before you start. The sections after that are compiler behaviour and the tricks that decided matches, by
topic; search them when a diff is stuck. The per-file reports in [reports/](reports/) have the details behind each
example named here (best ones for giants: `npc_debris_field`, `npc_ground_troops`, `npc_at_at`, `npc_shuttle`,
`npc_train_car`, `npc_cues_emitters`, `shield_ripple_npcs`, `guided_effect_npcs`). Waves are logged in
[`docs/HISTORY.md`](../HISTORY.md).

## Environment

- Repo: `C:\Users\jeffk\projects\rogue_squadron64` (Windows). Read and edit files with the normal file tools.
- Every build tool runs in WSL. From the Bash tool run them exactly like this (the `< /dev/null` and
  `MSYS_NO_PATHCONV=1` matter):
  `MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/Users/jeffk/projects/rogue_squadron64 && python3 tools/check_func.py src/main/XXXXX.c" < /dev/null`
  A command line containing `$variables` or shell loops loses them inside `bash -c "..."`; keep commands literal,
  or put them in a script.
- **Never run `python`, `python3`, `py` or `pip` on the Windows side**, not even `python3 --version` with its errors
  hidden. Windows has only the Microsoft Store stub, and running it opens the Store's Python install page on the
  user's screen. In waves 7 to 10, one or two workers per wave still slipped.
- Scratch files and helper scripts go in your own `~/rs64_work/<dir>/` in WSL (the orchestrator names the
  directory; otherwise use your file's base name). Never in the repo. The session scratchpad is shared by all
  workers, and they have overwritten each other's `try.sh` and `chk.sh` there, so never run a script you did not
  write yourself in this session.
- Never name a scratch Python script after a stdlib module (`enum.py` broke `subprocess`); run them with
  `python3 -I`.
- Stop your own background jobs by PID or with an anchored pattern (`pkill -f '^python3 climb.py'`). An unanchored
  `pkill -f <pattern>` inside `wsl bash -c "..."` also matches that bash's own command line and kills your shell.
  When you finish, kill any background `until ...; sleep` loops or permuter runs you started (three were left
  running in wave 6).
- Writes to `/mnt/c` sometimes fail with a transient EINVAL; a search script should retry them.

## Tools

All take the C file path first. `check_func.py` is the one you always need; the others have no input while no function
is in assembly. The full table is in the [README](../../README.md#changing-code-and-keeping-the-match).

- `python3 tools/match_queue.py <file.c>`: the functions still in assembly in that file, smallest first, with
  instruction counts and `float` / `jump table` notes.
- `python3 tools/depth_queue.py [--drafts|--by-file]`: near-miss drafts by score, with each draft's note, and
  undrafted functions of 201-800 instructions.
- `python3 tools/m2c_func.py <file.c> <func>`: m2c first-draft C for one function, using your file's own types as
  context. A starting point only; it is rarely matching as-is.
- `python3 tools/check_func.py <file.c> [func ...]`: compiles the file in a private temp dir (under a second) with
  the compiler and flags the Makefile uses for it, and compares every function against a reference object from the
  known-matching build (`build/ref/`). Prints a status per function (`MATCH`, `asm` = still INCLUDE_ASM,
  `DIFF score=N`), a side-by-side target|yours diff for each function you name, any `PROBLEM:` lines (section
  sizes, .rodata/.data contents, symbol placement), and finally `OBJECT MATCH` or `OBJECT DIFFERS`. `-d` diffs
  every mismatching function. Overrides for experiments: `--cc 272|281`, `--opt O2|O3`, `--cflags=-ffast-math`;
  `<func> --try-compilers` scores one function across the compiler/flag matrix. It prints compiler warnings only
  when a file fails; `tools/audit/audit.py gcc <files>` shows them.
- `python3 tools/permute_func.py` and `tools/permuter_best.py`: see "The permuter".

The target assembly of each function is `asm/nonmatchings/<segment>/<file>/<func>.s` (the INCLUDE_ASM line gives
the folder). Headers are under `include/`; shared NPC structs are in `include/npc_common.h`. `docs/` has notes on
file formats and game systems. Callers of your function that are already in C (grep `src/`) are the best evidence
for argument and return types.

## Rules

- Edit ONLY your assigned `.c` file(s) and your report. Do not edit any header, the Makefile, the yaml, linker
  scripts, symbol files, tools, or any other source file: other workers may be editing other files.
- Declare nothing twice. A global or function has one declaration, in its owner's header: include that header. If the
  header lacks it, add one local line and list it under `NEEDS ORCHESTRATOR`; the orchestrator moves it to the header.
  Report a header line that is wrong the same way. Where the original caller clearly saw another type, cast at the use (a cast function pointer
  for a call) with a comment. Do not repeat a line the header already has, and do not rename a header's
  declaration away with `#define`. A struct that only your file uses stays in your file.
- `include/common.h` only gives you `INCLUDE_ASM`; add `#include "PR/ultratypes.h"` (and other headers) yourself if
  the file has no types yet.
- Do not rename functions or global symbols. Leave `fake_func_*` INCLUDE_ASM lines alone; they are padding.
- Never run `make`, `splat`, `check_func.py --snapshot`, or any git command that changes the tree (no checkout,
  stash, restore, reset, commit, add). Never write into `build/`.
- Each of your files must end in a state where `check_func.py <file>` prints `OBJECT MATCH`. Re-run it after every
  change you intend to keep, and before you finish.
- Do not spawn sub-agents. Searches over many compiles run sequentially, not in parallel with other workers'
  compiles. The permuter only within the limits in "The permuter".
- Do not claim a match that `check_func.py` did not print.
- Keep the order of functions in the file unchanged: the C replaces the `INCLUDE_ASM` line in place.

### Inline assembly

The only inline assembly allowed in code is three one-line helpers. They are defined once, in
`include/asm_helpers.h`; a file that needs one adds `#include "asm_helpers.h"` and never copies the definition:

```c
static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }
static inline f32 sqrtfAsmMovable(f32 x) { f32 r; __asm__("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }
static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }
```

- `sqrtf` only becomes `sqrt.s` without a NaN check under `-ffast-math`, and no file in this game is built with it
  (the math file was thought to be until 2026-12-12). A bare `sqrt.s` in the target matches with `sqrtfAsm` or
  `sqrtfAsmMovable`, probably an inline-asm sqrt in the original headers.
- When the target schedules other instructions across the `sqrt.s` (a volatile asm is a barrier), use
  `sqrtfAsmMovable`, approved by the owner on 2026-12-04. It matched `normalize_vector`, `quatFromAxisAngleSafe`,
  `convertMat3x4ToQuat` (main/math_vec_trig) and `buildOrientedFaceGeometry` (main/display_list_builder). Statement
  order can change once the barrier is gone: `normalize_vector` needed its divides back in v[0], v[1], v[2] order.
  A target with a loop init or `i++` right after the `sqrt.s` wants the volatile one, and then any address
  computation the target mixes in before the sqrt comes before the call in the source (`computeGridCellQuarterNormals`,
  main/grid_cell_mesh). Check which helper the file already uses before blaming the scheduler.
- `fabsfAsm` (approved 2026-11-28, first used in mission_overlay/player_craft_physics
  `steerCraftBackInsideFlightBounds`): when the target's `abs.s` stays where the source puts it (not moved into a
  branch delay slot, no other instruction such as a loop's `i++` scheduled across it), the original was probably an
  inline-asm abs. It is a full scheduling barrier for registers too: anything the target has above the `abs.s` must
  come before the call in the source (`spawnWorldDevastatorVacuumDebris`, main/world_devastator). A barrier
  around `fabsf` in an old match should be `fabsfAsm`.
- Never write other instructions in `__asm__` to force a match, never `__asm__("name")` aliases (removed tree-wide
  in the 2026-12-06 audit), and never define symbols or data in an `__asm__` block to dodge a relocation; that is a
  symbol-file or yaml fix for the orchestrator. The one data exception is the rodata padding block in "Rodata".
- Register asm variables (`register ... asm("$f0")`) are never allowed.

### Original-game bugs (owner decision 2026-12-01)

The original game has bugs the compiled code shows: a variable read before it is set, a check that is missing, a
read one entry past a table. A draft that "fixes" one never matches, so **write the C so it behaves like the
target**, and mark it with `// original game bug, kept to match: <what>`.

An unset local also gets `UB_INIT(0)` (`f32 total UB_INIT(0);`, from `include/common.h`): it is empty in the
matching build and becomes `= 0` when `AVOID_UB` is defined (the clang audit and any port define it), so the ROM is
unchanged and a port gets a defined value. Use `UB_INIT({0})` for a struct, and `#ifdef AVOID_UB` for anything that
is not an initialiser. A parameter or local the target needs but never reads gets `UNUSED` after its name.

- Only behaviour you can point to in the target assembly. Read the `.s` first and say which instructions show it.
- Remove the fix instead of adding code: an unset local stays unset (`f32 total;`, not `= 0.0f`), a missing check
  stays missing, a value the target never stores is not stored.
- Not allowed: reading an unset variable only because it moves registers (the permuter does this; reject it unless
  the target shows the same read), inline assembly, `__asm__` aliases.
- Check the target stores too. `spawnInheritedNpcVariantB` also left `msg.unk08` unset, which showed only as one
  instruction too many.
- Add the function to `docs/code_audit/ISSUES.md` section 4 as reproduced, with the comment's wording (in a
  multi-worker wave, put the line in your report and the orchestrator adds it).

### Dead code and no-op branches (owner decisions 2026-12-03 and 2026-12-04)

Several matches depend on code that compiles to nothing (the techniques are under "cse, combine and jump" and
"Register allocation"). What is allowed:

- **Approved** when it reads like code a programmer could have left behind: unused counters
  (`shield_ripple_npcs`), dead clamps into an unread variable (`npc_at_st`), identical-arms no-op branches with a
  real-looking test, compound ones included (`song_slots_cues`), an always-false NULL check guarding a dead store
  (`setNewAndPreviousButtonsPressed`, main/controller_input), and an identical-arms branch on a real field
  (`type == 2` in npc_slots, 2026-12-04). Integer address arithmetic is approved with a comment on the line. Comment
  what each one steers and put `// TODO(revisit): owner-approved dead-code trick (2026-12-03); ...` above it.
- **Rejected:** a test with no meaning, chosen only for its register effect (`(s32)self == 2` in `npc_slots`), and an
  accumulator nobody reads (`deadSum` in `main_game_loop`). Both functions went back to drafts; never commit a match
  that depends on either.
- Nesting `do { } while (0)` many levels deep to inflate flow's loop-depth weights is **not approved** (owner
  decision pending since 2026-12-03, `voiceAllocate` in main/musyx_synth; that function later matched without
  it). One or two levels as a block boundary are fine; do not stack them as a weight.
- Anything else of this kind goes to the owner through your report.

## Method

1. Read the file's earlier report, `docs/matching/reports/<file>.md`, if there is one. It says what was already
   tried on each draft, which local structs exist and what is blocked on something outside the file. Do not repeat
   what it lists as tried.
2. Work on the functions your message names, in the order given, and nothing else in the file. With no list, run
   `match_queue.py` on the file and work smallest first. A `NON_MATCHING` draft that is not on your list has been
   through hand work and permuter runs; leave it alone unless you see the answer quickly.
3. For each function: read its `.s`, get the m2c draft, replace that function's `INCLUDE_ASM(...)` line in place
   with your C, run `check_func.py <file> <func>`, and iterate on the diff until it says MATCH.
4. Stay on a function while each attempt still teaches you something; move on when three or four consecutive
   attempts that were each a different idea change nothing.
5. If it does not match, restore its `INCLUDE_ASM` line and leave your best draft directly beneath it:
   ```c
   INCLUDE_ASM("asm/nonmatchings/main/XXXXX", someFunction);

   #if 0
   // NON_MATCHING: score N - <one line on what differs, e.g. "regalloc: a1/a3 swapped in the loop">
   void someFunction(void) {
       ...
   }
   #endif
   ```
   Exactly this shape (INCLUDE_ASM line, blank line, `#if 0`, one `// NON_MATCHING:` comment line, the function,
   `#endif`, no nested `#if` inside, LF line endings). `tools/permute_drafts.py` and `try_enable_drafts.py` parse it.
   A draft must compile when enabled. A functionally correct near-miss is valuable; do not leave a draft with a
   score above about 300 unless the function is otherwise complete and correct. A complete, compiling draft of a
   500-instruction function with a score under about 100 is a useful result; an abandoned half-translation is not,
   so do not leave one.
6. Never leave a draft worse than you found it. Keep a copy of the best version in your scratch folder while you
   experiment.

### Choosing the compiler

The default is SN gcc 2.8.1 at -O2 (`-G0 -mips3`); some files are pinned in the Makefile to gcc 2.7.2 and/or -O3 or
-ffast-math, and `check_func.py` follows the Makefile automatically. If your file has NO function in C yet (the
message says "compiler unknown"), first run `--try-compilers` on a small function or two. If the file only matches
with different flags than `check_func.py` uses by default, do all your work with those override flags on every
`check_func.py` call, end with `OBJECT MATCH` under the override, and say so in your final message: the orchestrator
adds the Makefile pin. One file uses one compiler setting for all of its functions; never ask for a change to fix
one function. In `-O3` files (display_list_builder) earlier functions are inlined into later ones.

### Working on a near-miss draft

A draft is the `#if 0 // NON_MATCHING: score N - why` block under an `INCLUDE_ASM` line.

1. Before anything else, check the `build-check` fork for the function (see "Leads from the build-check fork"): its
   shape matched four stuck drafts on 2026-12-03 and two more in wave 16 on the first compile
   (`setupCraftEnvMapAndEngineNodes` 2 -> 0, `initAtPtObject` 3 -> 0).
2. Switch it on (remove the `INCLUDE_ASM` line and the `#if 0` / comment / `#endif` wrapper) and run
   `check_func.py <file> <func>`. Confirm you see the score and the difference the comment describes. If the draft
   needs an `INCLUDE_RODATA` line removed to be enabled, its comment or the report says so.
3. Decide which kind of difference it is, because each kind has its own moves:
   - **Only relocation names or a `.rodata` PROBLEM differ, instructions identical.** Check "Rodata" first: an
     `extern` that should now be a literal IS yours to fix. Otherwise see "Diffs that are not your code": restore
     the draft, say exactly what the orchestrator must change, and move on.
   - **An instruction more or fewer.** A real difference in the C: a missing or extra temporary, a load the target
     repeats where yours reuses a register (or the reverse), a different type width, a `move` because a value has
     two names in the target. Fix these before touching anything else; register allocation and scheduling often
     fall into place once the instruction count is right.
   - **Same instructions, two registers swapped.** See "Register allocation".
   - **Same instructions in a different order.** See "Scheduling".
4. A note saying "instructions identical, two registers swapped" can hide a block-structure difference that the
   aligned diff pairs up as matching: a re-test of `p[0]` after a scan loop instead of a test on the loop's last
   loaded byte. Diff the fork's version even when it does not match either, and take the loop shapes from whichever
   is right (`parseDatEventTriggers`, mission_overlay/dat_event_triggers: 54 -> 0).
5. If it does not match, put the wrapper back with the BEST version you reached and update the comment: new score,
   and one line that says what still differs and what you ruled out.

### Working on a function nobody has drafted (201 to 800 instructions)

Size is what makes these hard; work in stages and keep the function compiling at every stage.

1. Read the whole `.s` once. Note the frame size, which `s` registers are saved, the calls it makes, and any block
   that looks like something you have seen in a neighbouring function (an inlined helper, a repeated macro).
2. Get the types right before the logic. Look at how matched callers pass the arguments, and at the structs the
   file and its report already declare. A wrong struct costs far more attempts than it takes to check.
3. Take the m2c draft and make it compile. Then make the frame match (see "Frame and stack slots").
4. Then match top to bottom, one basic block at a time, using `check_func.py <file> <func>` after each change. Do
   not chase a register difference at the bottom while the top still has an extra instruction; early differences
   cascade.
5. If the function contains a block identical to a small function elsewhere in the file, call that function
   through an `inline` copy instead of writing the block out (see "Inline helpers").
6. When only register or scheduling differences are left, treat it as a near-miss draft.

### Giants (over 800 instructions)

From 2026-11-30 to 2026-12-06, 50 of the 51 giants matched, each by one worker in 10 minutes to 4 hours, mostly with
no permuter.

1. Read the `.s`, the m2c draft and, above all, a **matched sibling**. For NPC handlers (`npc*Update`,
   `*NpcHandler`) a matched handler of the same shape gives the idioms m2c cannot: slot-table selection, `ctx->tmpl`
   reloads for stack arguments, the rand/fabs debris loop, the destroy/return tails.
2. Collect every callee's prototype from `include/` before writing. Then write the **whole** draft in one go with
   typed structs. Typing up front avoids a struct rework later. A first draft that compiles at score 80-200 is
   normal.
3. Fix **structure** first: instruction-count deltas, switch decision trees, block order, branch-likely versus
   branch+jump, frame size. Register allocation in a handler this size usually falls into place once the structure
   is right.
4. Filter `check_func.py <file> <func>` output: drop the `... matching ...` and `warning:` lines and read only the
   `!`/`<`/`>` rows. For long runs of repeated code (table setup, dozens of similar calls) the whole-function diff
   mis-aligns; split both functions at each `jal` and diff the pieces separately (`hangar_scene`).
5. In a function with many switch cases, score each case's address range separately and search one case at a time
   from the combined best; a whole-function score hides which case a move helped.
6. Answer allocation or stack questions with RTL dumps instead of check round trips (see "Reading the compiler").

### Leads from the build-check fork

A read-only clone of the `build-check` branch of `https://github.com/MikeSemicolonD/rogue_squadron64` is at
`~/rs64_work/build-check-fork` (commit `b470215`). If it is gone:
`git clone -c core.autocrlf=false -b build-check <url> <dir>`, then `git checkout b470215`. When it has C for your
function, use it as a map only:

- Every `__asm__("name")` alias becomes the real function name, with this tree's declaration or a cast.
- `__asm__` rodata strings become literals, `u8 *` byte offsets become struct fields, and `__asm__("" :: "r"(x))`
  barriers become legal C (see "cse, combine and jump" for the legal forms) or a scored draft.
- Register asm variables are never ported. A fork `register asm` pin often hides "one C variable, several roles" or
  a load-delay filler (see "Register allocation" and "Scheduling").
- Three of the four fork-led giants in wave 6 and all of them in waves 7 and 8 matched this way, several on the first
  compile once the fork's byte offsets were mapped onto this tree's types.
- The fork may have the function under another name (`spawnCutsceneDebrisField` is `dfImpl` there). Search by
  address or by a distinctive callee before deciding there is no lead.
- When the fork declares a callee through an alias with a different return or parameter type than this tree's
  header, call it through a commented cast function pointer with the fork's type. In `cutscene_player` that difference was the whole
  remaining score. Check the callee prototypes before blaming registers: a float argument passed in an `a` register
  with `mfc1` means the parameter is `f32`, not `s32`. The fork's `placeOnSplineWithOrientation`
  (main/model_projection_helpers) matched on the first compile once its alias became the real callee with the right
  prototype and its abs macros became `fabsfAsm`.
- Keep the fork's chained assignments (`cnt = s->field = 1;`). A seemingly dead `addu vN, sK, zero` right after a
  constant is set comes from one (`hud_and_pause_menu`: score 37 without it).
- Dead counters (`x = 0; x++;`, never read) and unused block-scoped computations (`{ f32 x = G; if (x < m) x = m; }`)
  in a fork port can shape loop and block layout before gcc deletes them. Test removing them before cleaning them
  out; when they are needed, keep them with a comment (dead-store class). `updateBridgeHologram`
  (menu_overlay/bridge_level_select) is 2 with its block and 9 without.
- When a fork lead exists for a draft stuck on a schedule, port the fork's whole control shape (separate
  temporaries, explicit dead cases, chained gotos) before reading dumps: it removed an identical-arms trick and a
  hoisted constant from the old draft and matched at once (`loadJfifAsset`, menu_overlay/jfif_handling: 5 -> 0).
  `playerFalconAimTurrets` (mission_overlay/player_falcon) needed the fork's macro form reshaped, see "cse, combine
  and jump".

### Library code

The MusyX audio code (main/musyx_synth, song_sequencer, 8F970) has a decompiled GameCube counterpart at WSL
`~/rs64_work/musyx_ref` (AxioDL/musyx, CC0). Read it for control flow and shapes; write our own C (the MusyX wave
is logged in [`docs/HISTORY.md`](../HISTORY.md#musyx-wave-2026-12-04)). A later version of a library guides structure only: MusyX's `void` ops and its
32-step guard came after this game's version. **Check a reference source's fingerprints in the target before
writing its shape:**

- where the jump table's out-of-range entries point;
- the bounds check's delay slot;
- which registers are saved;
- whether calls to ops that always return 0 still feed `v0` into the result.

For `macHandleActive` these settled both MusyX leads before any C was written.

## Rodata

Every file owns its rodata. A function still in assembly carries its own strings, floats and jump table inside its
`.s` file, so when you turn it into C the compiler must emit the same bytes at the same place: write real literals
(`"fonts/%s"`, `0.5f`) and a real `switch`, not `extern` references to `D_...` rodata symbols (in gcc 2.8.1 files an
`extern` float load also uses a different register than a literal). Delete the `INCLUDE_RODATA(...)` line the
compiler now emits for you. If `check_func.py` then reports `PROBLEM: .rodata: size ...`:

- **Too big:** a literal is emitted twice. Delete the `INCLUDE_RODATA(...)` line for the symbol your C now emits,
  and replace any `extern` use of it with the literal.
- **Too small by 4-12 bytes at the end of the file:** the target has garbage words in the alignment padding after
  the last literal (look at the end of the function's `.s`, after `enddlabel`). Emit them at the very end of the
  file: `__asm__(".section .rodata\n" ".word 0x2E020010\n" ".section .text\n");` (as in `grid_cell_mesh`,
  `font_and_player_anim` and `guided_effect_npcs`), or as a `const u32 rodata_padding_<file>[] = { ... };`. This is
  the only `__asm__` data allowed. Padding words among a file's own data become a `static const u32 pad[] = {...}`
  (`level_config.c`, `input_and_demo_playback.c`); halfword junk after a char array is a `u16` plus a `u32[]`, because
  char arrays are word-aligned (`const u8[10]` lands 2 bytes off in `craft_npc_spawning.c`).
- **A symbol also used by a function that is still assembly** keeps its `INCLUDE_RODATA` line and symbol name (the
  asm refers to it by name); use `extern` in your C (for a float: `extern f32 D_main_800XXXXX;`, or
  `extern const f32 D_...;`, which matched for a hoisted constant), or leave your function as a draft and say why.
- **Re-check a "blocked on rodata" note before believing it** (`load_cutscene`, cinematic_overlay/cutscene_player,
  2026-12-06). The draft's text had matched for months. The functions that shared its strings had since been
  matched, but still named the strings through `extern`s. Switching those to plain literals let gcc merge the
  strings and matched the draft with no change to its body. `grep` the `asm/nonmatchings` tree for the rodata
  symbol: if no `.s` file still uses it, the blocker is gone.
- A C `switch` emits its jump table into this file's `.rodata`. If the original table lives in a different
  segment's rodata, leave the function as a draft and note it.
- No rodata is standalone assembly any more: the last piece, `main/3B4C0` (`strCableCam`), is effect_objects's
  literal `"__cable_cam"` since 2026-12-13.
- **Float literals land in `.rodata` in final instruction order**, so constants hoisted out of a loop come first,
  and the literal order in rodata tells you the evaluation order. The score does not compare the values behind a
  relocation, and the `.rodata` PROBLEM line shows only the first difference: a draft with two literals in swapped
  slots can look closer than it is. For drafts with many float literals, compare the `.rodata` bytes against
  `build/ref` (the `cutscene_player` score-58 draft had 0.8/8.0 and 3.0/0.02 swapped unseen; a search that adds 20
  points per wrong `.rodata` word found the right statement orders).
- **Check float literals by their hex.** `57.295776f` (0x42652EE0) and `57.29578f` are different constants
  (`player_craft_physics`).
- **String order in `.rodata` reveals inlines.** Strings are emitted where an inline's body is expanded, so an
  out-of-order string means a `static inline` defined just before the function (`npc_ground_troops`: score 83 -> 18).
- **Unreferenced strings in `.rodata`** are dead stores of string literals (`name = "gnrc_stuff/r_logo";`), which
  gcc deletes but whose strings stay (`hud_and_pause_menu` `handleHUD`).

## Data and bss

**The data waves finished on 2026-12-13**, and all game data and bss is in C. The numbered steps below are kept as the
record. The rules that decide the layout still apply whenever you touch a file's globals.

A data wave moved a file's `.data` and `.bss` from splat's assembly (`asm/data/<seg>/<file>.data.s`, `.bss.s`, or a
range of a shared blob) into its C file. Every function was already C; the worker only added definitions. The pilot was `mission_overlay/tow_cable` (2026-12-12, see its report). You edit only your `.c` file and
its report. The yaml, `provisional.ld`, `undefined_syms_auto.txt`, headers, symbol files and tools belong to the
orchestrator: if a header has to change (a struct size, a declaration), say so in your report and stop there.

1. **See it fail.** Put a first definition of each symbol in, even one of the wrong size, and delete the `extern`
   lines for those symbols from the `.c` file. Run `check_func.py <file>`: expect `PROBLEM: .data: size ...` or a
   `symbol X: at .bss+0x.., target ...` line, and `OBJECT DIFFERS`. `check_func.py` compares the section against
   the splat object only once your section is non-empty.
2. **Write the real definitions** in address order, at the top of the file after the includes:
   - initialisers as real values: floats as `f` literals (check the hex), pointers as `&symbol` or a function name,
     strings as literals;
   - bss as plain tentative definitions (`struct TowCableState gTowCableState;`), no initialiser, no `static`
     unless the order rule below allows it;
   - keep splat's names (`D_mission_overlay_8010967C`) unless a header already names the symbol. Every global in the
     splat object must still exist at the same offset (`check_func.py` checks symbol offsets), except field aliases
     (below).
   - **Padding.** gas pads the object's `.data` and `.bss` to 16 bytes with zeros, so trailing zero padding needs
     nothing. A non-zero "unreferenced pad" word that splat labels (`0x0C00A467` after `gTowCableUpAxis`) is a
     global `u32 D_<seg>_<addr> = 0x...;` under splat's name.
3. **See it pass:** no `PROBLEM:` lines and `OBJECT MATCH`. Once a global is defined in the file, gas reaches it
   by section offset (`.bss+0x8`) where the target reached it by name. `check_func.py` maps a `.data`/`.bss` offset
   back to the global that holds it (`gTowCableState+0x4C`) on both sides, so this does not show as a difference;
   a `DIFF` that remains is real. The hash after the orchestrator's flip is the final test.

Rules that decide the layout:

- **Bss order.** `tools/modern-asn64.py` emits file-local (`static`, `.lcomm`) bss symbols first, then globals
  (`.comm`), each group in definition order, and aligns each object by its size alone: over 4 bytes on 8, 3 or 4
  bytes on 4, 2 bytes on 2, 1 byte not at all. ROM evidence confirms sizes 1, 2 and 4 (2026-12-12); sizes 3
  and 5 to 7 are assumed, since no object of those sizes has tested them. So a file whose original has a static after a global cannot use `static` there; make it a global
  with splat's name. A pointer at +0 and a 0x54-byte struct give the struct +8. Alignment is by size, not type: a
  `u8[4]` is 4-aligned and a `u8[3]` too. Never add a filler only to align a following object of 4 bytes or less;
  the tool already does it (an earlier tool did not, and the fillers it needed were removed).
- **Common order follows the first declaration.** gcc orders the `.comm` (global bss) symbols of a file by the
  first time each name is declared in the translation unit, and an `extern` in an included header counts. If a
  header declares your bss globals in another order than the target, put the definitions (or `extern` lines in
  target order) above that `#include`. scripted_actor_effects defines two of its three bss objects before
  `#include "level_objectives.h"`; mission_flow declares its own with `extern` before its includes. Such `extern` lines
  look redundant but must stay.
- **Gaps are filler globals.** A gap the target leaves with no splat label (a struct of 0x24 spaced 0x30, a pad before
  the next object) is a global `D_<seg>_<addr>` of the gap's size under the address it starts at, zero-filled or with
  its bytes. List every filler you invent in your report (song_slots_cues, player_craft_physics, radar_display).
- **Field aliases (owner ruling, 2026-12-12).** splat labels every address the code reaches with its own
  `%hi`/`%lo`, so a field of a struct or an element of an array can show up as its own symbol. In tow_cable,
  `gTowCableAttachId` was `gTowCableState.attachId` at +0x50. A splat label that falls inside a struct or array
  that your C defines is a field alias, not a global. Define the full struct or array, write every access as the
  field (`st.attachId`, `table[i]`), and do not define the alias. List each alias in your report under
  `## Aliases` (name and `struct.field`). The orchestrator deletes those names from `symbol_files/` at the flip.
  `check_func.py` resolves a reference relocation to an alias as `struct+offset`, and it does not ask for the
  alias symbol. Never shrink the struct to make room for an alias, and never use a byte-offset cast for that.
- **Header order you cannot fix by reordering.** Reordering the externs inside a header does not help when other
  symbols of your range sit between them: every symbol in between would have to be declared before the later one.
  And definitions cannot go above a header whose typedefs they need. The Task 8 fixes (orchestrator side): move the
  types into a types-only header (`main/video_types.h` from display_list_builder.h and video_scheduler.h,
  `main/scene_slot_types.h` from scene_slots.h) and include only that before the definitions; or move a lone
  out-of-order `extern` to another header (`gBootConfigPtr` to `game_config.h`) and include the rest after the
  definitions. Never rename a symbol with `#define` around an include to hide its declaration.
- **Fillers are genuine.** An object over 4 bytes on a 16-byte line with an unlabelled 8-byte gap before it needs a
  filler: a 2026-12-12 survey of every file found 59 such gaps and 46 same-sized objects at 8 mod 16 with no gap,
  in the same files and under both compilers, so no alignment rule produces both. Name the filler `D_<seg>_<addr>`
  and list it in the report.
- **A sub-object the code reads as its own symbol** (Ruling 18). Sometimes the original reaches part of an object
  through a separate symbol: the low byte of a word (`curSeqIdByte` = `curSeqId+3`), the low halfword
  (`gTerrainTexCacheSizeLow` = `gTerrainTexCacheSize+2`), or an interior array (`gPlayerCraftMatrices` =
  `gPlayers+0x254`, stride 0x2A0). The field form then changes the code: `curSeqId.bytes[3]` hoists an `addiu`,
  a union reloads the word after stores, `&gPlayers[i].inner.craftMatrix` adds an `addiu`. Try the field first; if
  every field form differs, keep `extern T name;` (in the file, or the owner header if other files use it), leave
  the name in the symbol file, and ask the orchestrator for a `provisional.ld` assignment (`curSeqIdByte = curSeqId
  + 3;`). `check_func.py` matches a candidate's undefined name to the splat label of that name inside your piece.
  It cannot check the assignment's offset; only the hash does.
- **`extern` only in headers.** A header declares a global with `extern`. A definition without `extern` in a header
  becomes a `.comm` in every file that includes it. Delete your file's own `extern` lines for symbols it now defines.
- **Strings reached through data.** A table that points at strings makes those strings this file's `.rodata`:
  write them as literals in the initialiser and delete their `INCLUDE_RODATA` lines, or they are emitted twice
  (`PROBLEM: .rodata: size` too big). Keep an `INCLUDE_RODATA` line with an `extern` only if a function still in
  assembly uses the string; there are none left in this project. `check_func.py` compares each `.data` relocation's
  target by section and offset, and reads your `.rodata+off` as the `strX` the reference object defines at that
  offset (a pointer to a function of your own file likewise matches the target's named reference). gcc emits the
  literals of a table in reverse order of their first use, which is how splat's `INCLUDE_RODATA` lines are usually
  ordered; put the data block where those lines were, so the strings keep their place among the file's rodata.
- **Data alignment.** In `.data`, an object whose type needs 8-byte alignment (a `double`, an `s64`, or a struct
  that contains one) is put on an 8-byte boundary. That moves every later offset. `.bss` objects over 4 bytes are
  8-aligned anyway (above). `check_func.py` reports the shift as a size or symbol-offset `PROBLEM`; then look for a
  type with the original's alignment.
- Never change the file's compiler or flags for its data, and never put data in an `__asm__` block.

## First things to try

- Register allocation follows declaration order, first-use order of locals and the exact expression shape. Try
  reordering declarations, introducing or removing temporaries, reusing one variable for two values (or splitting
  one into two), and changing `for` / `while` / `do-while` and `if` nesting to mirror the target's branch layout.
- Types matter: `u8`/`s8`/`u16`/`s16` pick `lbu`/`lb`/`lhu`/`lh` and the `andi` / `sll;sra` extensions; signed vs
  unsigned comparisons pick `slt` vs `sltu`; struct field access vs pointer arithmetic changes addressing.
- Look at how already-matched functions in the same file (and in neighbouring files of the same segment) express
  the same idioms, and reuse their struct types and inline helpers before inventing new ones.
- Small helpers were often `inline` in the original (see "Inline helpers").
- Macro-style `do { ... } while (0);` around a short statement group (list insert, a pair of stores, a run of calls)
  changes scheduling and has been the missing piece several times.
- Storing a comparison first, `r = a == b; if (r) {...}`, or reusing an existing local for it, can flip a register
  pair. Going through a `void *` temporary for one call result can do the same.
- Duplicate return blocks being merged: use a `ret` variable for the outer returns and keep a direct `return 1` in
  the inner path. `goto` to a shared error label when the target has its error blocks after the main path. An early
  `return X` after an `if` sometimes gives the target layout where `if/else` does not.
- Stores into a stack array or struct: write them in the target's store order.
- Big-endian byte pairs: `(u16)((p[0] << 8) | p[1])`. Ceiling division: `(a + (d - 1)) / d`.
- **Retest an old barrier before you keep it.** Several `do {} while (0)` and volatile devices did nothing any more
  in the 2026-12-06 audit: the code around them had changed. Delete it and run `check_func.py` before looking for a
  replacement.

## Diffs that are not your code

- **Only relocation differences left** (code identical, `%hi`/`%lo` unpaired in the target `.s`): a splat problem.
  List the exact `reloc_addrs.txt` lines in your report, in the shape
  `rom:0x655D4 reloc:MIPS_HI16 symbol:strGnrcStuff`, and leave a draft. The orchestrator adds them, re-splits and
  enables the draft (`dat_npc_setup`: 39 lines, `cutscene_player`: 17 lines, then exact matches; `menu_screens`
  `runConcertHallScreen` needed 9 `MIPS_LO16` lines). The `rom:` value is the ROM offset printed first in each asm
  line comment `/* ROM VRAM INSN */`; if a site is a bare offset with no `%lo`, the HI may need a line too.
- **A target that names `sym+0x14` as its own label** (`D_main_bss_801375EC` instead of `gLevelDat +
  0x14`): a symbol size in `symbol_files` does not fold such a label; propose `addend:` reloc lines instead
  (`dat_file_loading`), e.g. `rom:0xB9620 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4`.
- **A `D_*` label inside your function** (`alabel` in the target `.s`; `check_func.py` reports it MISSING and
  splits the function there): something elsewhere computes that address. Scan the ROM for `lui`/`addiu` or
  `lui`/`lw` pairs that produce it. In `scripted_actor_effects` it was padding words in another file's `fake_func`.
  Score your draft with a wrapper that merges the label back, and report the address. The orchestrator ignores it
  in `ignored_symbols.txt`.
- **A caller masks a return value** (`andi 0xFF` after the call) that the definition returns as `s32`: the original
  caller saw a `u8` return. Use a commented `(u8)` cast at the call.
- **The target uses a callee's `u16`/`u8` result without masking it after the call:** call through a commented cast
  to an `s32`-returning function pointer rather than changing the shared prototype (`updateActorTargetSelection`,
  mission_overlay/npc_power_up).
- **Caller and definition disagree on a parameter type** (the caller passes `-1` unmasked into a `u16` parameter):
  the original callers saw a different prototype. Call through a commented cast function pointer and report it. Do not
  change the definition yourself; that broke `npc_cues_emitters`.
- Check each `rand()` call's sign extension against the target before treating a diff as scheduling: the header
  declares `u16 rand` (it returns `(seed >> 6) & 0x7FFF`), but some callers use it as `s16`
  (`(s16)((s16)rand() % 3)`).
- **A missing `nop` between two `mul.s` around a branch:** check the dumps. If cc1n64 put the second `mul.s` in a
  noreorder delay slot, the cause is `tools/modern-asn64.py`, not the C. Scan the linked ROM's disassembly for the
  pattern before fitting the C to the tool, and report the tool bug to the orchestrator
  (`isSphereInViewFrustum`, main/math_vec_trig).
- **Testing a declaration change without touching headers:** compile a scratch copy and compare it with build/ref
  through check_func's `compile_file` + `check` (`~/rs64_work/depth_08510/xcheck.py <copy.c> func`).
- **Splat-split struct symbols** (one declaration per original object, B12-B15, 2026-12-06): when splat cut a struct
  into per-address symbols, declare the struct over the first address and use members. Field symbols only exist
  because splat saw separate `%lo`s; one base symbol gives the same relocations. `check_func.py` then shows `DIFF`
  against `build/ref` only because relocations now read `base+0x45` instead of the old interior symbol: compare each
  changed line's final address, and let the orchestrator confirm with a build, the ROM hash and `--snapshot`. A new
  name for an address that no code references gets no label from splat (bss labels exist only where code points);
  the orchestrator defines it in `provisional.ld`, as `preNmiThreadStack` is. Relocations are compared by symbol
  name, so where the asm still reaches the
  fields of one global table through separate symbols (`D_xxx_80130000`, `..04`, `..08`) that no fix has merged,
  declare one extern per symbol (with a small "view" struct of the right stride if it is indexed).
- **An absolute symbol used as a number** (`.set dataBlockHeaderSize, 0x40`) belongs in `provisional.ld`, not in C.
- Thread stack tops are `stack + sizeof(stack)` on their own stack symbol, not an offset from the thread struct.

## Reading the compiler: dumps and scripted searches

- Compile a scratch `.c` with `cc1n64 -dS -dg -dl -dscl` (add `-dL` for loop.c, `-dp` for insn patterns, `-dJR` for
  jump2 and reorg) under wibo and read the dumps. The harness in `~/rs64_work/giant_shuttle/{cc.sh,dump.sh,alloc.sh}`
  does this. The `.sched` dumps have CRLF line endings.
- Fast loop for a small function: a minimal scratch `.c` (the function plus its local structs), cpp plus cc1n64
  with the dump flags, diffed against the target with `$L` labels normalised; 50 variants take seconds.
- **Read the `.sched` dump first for a one-pair scheduling diff.** On 2026-12-03 two giant drafts that the permuter
  and long edit lists had not moved (`updateCraftGroundEffectsAndAltitudeLimits` 4, `playerSnowSpeederUpdateFlight` 2) each matched in
  about four minutes from the dump. The `-dS` ready-list trace (`ready list at T-n`) shows why sched1 placed each
  insn; wave 18 took cases 2/4/5 of `spawnCutsceneParticleEmitter` from 28 diff lines to 0 by statement order alone.
- **Work out global-alloc order by hand from `.lreg`**: it prints "Register N used R times across L insns";
  priority is `floor_log2(R) * R / L` with flow's ref counts weighted by loop depth. Merging two variables whose
  lives never overlap adds their refs, splitting a shared one drops it, and plain copies add nothing (they are
  deleted first). A small scripted sweep over split/merge choices found steps that hand edits missed
  (`renderLitMeshFaceGroup`, main/display_list_builder: 279 -> 4). Script the priority computation from
  `.lreg`/`.greg` for near-ties.
- Local-alloc can be simulated exactly: quantity priority `floor_log2(refs) * refs / (death - birth)` in half-insn
  indices, operands tied only when they die directly (not through MEM), registers taken in `REG_ALLOC_ORDER`.
  Simulator and hill-climbing scripts: `~/rs64_work/depth_jfif/` (`lsim2.py`, `climb.py`, `try.py`).
- Reload spill registers: use `-dp` dumps and list every set of a spill register in compiler order to count reloads
  between two points (script in `~/rs64_work/depth16_11B970/`; see "Register allocation").
- **Statement-order searches.** When a handful of orders are plausible, enumerate them with a script against a
  scratch copy, sequentially:
  - `shield_ripple_npcs` tried about 730 orders; `spawnWorldDevastatorVacuumDebris` (main/world_devastator) 120
    orders in about 1.5 minutes; `applyModelAnimSlotToNodes` (main/model_animation, 99 -> 0) 90 orders of a block of
    5-7 independent assignments.
  - Once field order pins most of a store block, enumerate the leftover orders (720 orders, then a best-first sweep,
    matched case 6 of `spawnCutsceneParticleEmitter`, cinematic_overlay/cutscene_player, wave 19).
  - A statement a search keeps at the wrong spot: try it at every position (about 30 compiles) before a longer
    search (`spawnCutsceneParticleEmitter` case 1, wave 17: 4 diff lines to 0).
  - When the target cross-jumps a shared tail across several switch cases, search their statement orders as one
    group (same order with the constants masked, each move applied to every case): no single case gains until they
    all line up. With a compile under 2 s, scripted hill-climbing plus pairwise-swap sweeps over statement order
    works even on a 460-insn function (`spawnCutsceneParticleEmitter`: 193 -> 58).
  - A store order found by moving one statement at a time can stall at a small score, because each single move also
    changes register allocation (sched1 runs before local-alloc). Restart from the struct's natural field order, or
    a matched sibling's order (`spawnCameraConeSparkBurst`, main/explosion_effects: stuck at 2 through two permuter
    passes, matched on the first compile in field order).

## Frame and stack slots

- Frame size and saved registers are decided by the set of locals and by what lives across calls. A frame bigger
  than yours usually means an unused local, a local array or struct, or an inlined function with its own stack
  slots. A spare frame local of unknown origin may be an inlined helper's local; an unused array in a `static inline`
  gives the same frame bytes as one in the caller.
- A frame too big by a multiple of 8 when two branches each have their own vector locals: gcc 2.8.1 reuses only 12
  of the 16 bytes of a freed 12-byte `Vec3`-sized slot, so the second branch's locals do not fit into the first
  branch's slots. Moving those vectors into an `inline` helper (its locals form one chunk) fixed this in
  `aimTrainCarGuns` (mission_overlay/npc_train_car).
- **Stack slots of block locals.** A block-local whose address is taken moves out one block level after every
  expression statement at its level, and is freed when the block at its current level ends. Inline bodies and
  `({ ... })` blocks free their slots, and so do braced blocks with no expression statement after the use. Block
  arrays never free theirs. `if (c) stmt;` without braces puts `stmt` at the enclosing level, so braces matter. Full
  rule: `reports/npc_at_at.md`.
- **Spill slots follow the order pseudos are created**: declare locals in the order of the target's slots. When two
  spill slots are swapped, declare the variables in the other order (`explosion_effects`: `idx` before `alive`).
  Spill-slot offsets follow declaration order; QImode pseudos used wider take 8-byte slots (`runMainMenu`).
- **A hole in the frame before a local** can be an oversized local array (`f32 pts[3][3]` with two points used, in
  `hud_targeting`); comment it. A hole between an inline's slot and the address-taken scalars (which go last) is
  filled by a braced block holding an unused array after the inline call; a function-level array lands before the
  inline's slot (`player_craft_physics`). Missing frame bytes after address-taken scalars: an unused array local
  inside an inner block, since a function-level array is allocated before the scalars and shifts their offsets
  (`setupCameraMatrices`, main/display_list_builder).
- **In gcc 2.7.2, a `(u8)(p->word >> N)` compare** with the same word also read in full leaves an unused 8-byte
  frame slot, and inlining carries it into the caller. That is where `s32 pad[2]` frames come from (`musyx_synth`).
- Address-taken `u8` out-params: scalars and a `u8 st[4]` array give the same frame, but array reads are in_struct
  and schedule differently.

## Register allocation

What decides which pseudo-register gets which hard register in these compilers (gcc 2.7.2 / 2.8.1): local-alloc
first assigns pseudos that live within one basic block; global-alloc then allocates the rest in priority order.
Priority grows with the number of references and shrinks with the length of the live range
(`floor_log2(refs) * refs / live_length`, refs weighted by loop depth); ties go to the pseudo created first. So to
swap two registers, change one of those three things for one of the two values:

- **Creation order:** the order of declarations, and the order in which temporaries first appear in the function.
- **Reference count:** reuse an existing variable for a second purpose (more references), or split one variable into
  two (fewer). `r = a == b; if (r)` with an already-existing `r` has flipped a pair this way.
- **Live range:** assign a value later or earlier, or stop using a variable sooner by copying it to a new one.
- **A copy through another type:** `void *t = call(); p = t;` creates a second pseudo that is tied to the first; that
  alone has fixed register choices.
- Arguments arrive in `a0`-`a3`; whether the compiler copies one into a saved register, and which, depends on
  whether it is still used after the first call. Using the parameter itself versus a local copy changes this.
- If a value sits in `v0`/`v1` in the target but in an `a` or `t` register in yours (or the reverse), look at
  whether it crosses a call or is the result of one; a temporary that holds a call result starts life in `v0`.

Conflicts, not only priorities:

- **When a high-priority pseudo takes the saved register the target gives a lower-priority one, change the
  conflicts, not the order.** A value that lives only inside basic block 0 (a call does not end a block in gcc 2.8.1)
  but across a call is allocated by local-alloc first, into a call-saved register, which then hard-conflicts with
  everything live across that call. Copying a parameter into a working local straight after the first call
  (`str = arg3;` after `x = getTextLineStartX(0);`) is the natural C shape; a copy at the top of the
  function is just coalesced (`layoutFontText`, main/font_and_player_anim, wave 17: 37 -> 0 after two
  passes tried to flip priorities).
- Two more conflict levers (`touchGridCell`, main/grid_cell_cache, wave 20, after about 450
  priority-only compiles in wave 17): a variable that plays two roles inherits the first role's hard-register
  preference (an offset `ofs` later reused for an address put the address in a2), and a dead store behind a NULL
  check on a value keeps that value live past another pseudo's birth without emitting code, so the other pseudo
  moves out of its register.
- An argument copied out of a0 with everything shifted by one register: a block-local temp took a0 in local-alloc.
  Make that temp global (a variable that spans blocks) so `prune_preferences` keeps it off a0
  (`claimSongSlotForCurrentHandle`, mission_overlay/song_slots_cues, after three seeded permuter passes).
- An address landing in the wrong register because local-alloc ties it to an `sll` result: look for a matched small
  function with the same body and call a `static inline` copy of it.
- A "load into v0, `move s0,v0`" target needs the source still live after the copy at allocation time, or
  local-alloc ties the two (`combine_regs`) and global-alloc's copy preference gives them one register.

Priorities:

- A constant register set exactly once gets a `REG_EQUIV` note in local-alloc's `update_equiv_regs`, which **doubles
  its `REG_LIVE_LENGTH`** in `.lreg` (13 insns shows as 26), halving its priority. A second set removes the doubling,
  but cse deletes a redundant set on any path it can see, and flow deletes a dead one before counting sets
  (`destroyCutsceneEntryEmitter`, cutscene_player, wave 20). What does work, with the owner's approval: hold the
  constant in a one-member union and assign it a constructor after its last use (`none = (U){ 0 };`). The
  `(clobber (reg))` that stays is a set and a ref with no code: one removes the doubling, each further one adds a
  ref (that function needed two).
- **A local temporary tied to a dying operand** (`addu v1,s2,v1` where the target has `addu v0,s2,v1`): local-alloc
  ties the result to an operand that dies in the insn, if both are local to the block. A pseudo used in more than
  one block is not tied, and global-alloc then gives the result the lowest free register. An always-false NULL
  check on the pointer in the next block does that without code (an approved kind of trick). A second set or a
  clobber would too, but then the pointer's load is no longer a sched "register birth" and moves up; and a variable
  assigned from the pointer puts its load ahead of later expressions, so the statement order may need an index
  copy first (same function).
- **Global-alloc priorities can tie exactly**, and then the lower pseudo number wins. Swapping the operands of one
  expression (`(row >> vs) * w1 + (col >> hs)`) lengthens a live range by one insn and breaks the tie
  (`jfif_handling`: 122 -> 88; the final match replaced this swap, see the next point).
- **A loop.c-hoisted invariant that ties a user variable loses the tie**, because loop.c's pseudo has the higher
  number. Write it through a named function-level local declared before the rival, and assign it inside the loop so
  loop.c still hoists it: the local gets the lower pseudo number (`rowoff` in `jfifReadTile`,
  jfif_handling: 3 -> 0).
- An insn placed inside a local's live range can lengthen it so local-alloc priorities tie the target's way:
  `cr = v0 * 10 + v1 * 3; { u8 v2 = cbp[p]; cr += v2 * 3; }` (read the third sample in its own block after summing
  the first two) took `jfifReadTile` from 25 to 3 where about 60 other forms of the sum did not move.
- **A store in each arm of a nested if is free weight.** When a loop index has to outrank another pseudo (its
  `i * size` offset, say), write a best-candidate update as nested ifs with one `best = i` per arm:
  `if (best != -1) { if (a[i] != a[best]) { if (a[i] < a[best]) best = i; } else if (b[i] < b[best]) best = i; } else best = i;`.
  jump2 merges the identical arms after register allocation, so the extra references cost no code. This is the
  shape of the original library source, and it replaced 18 levels of `do { } while (0)` weights
  (`voiceAllocate`, main/musyx_synth, MusyX phase 1, 2026-12-04). A related sign: `bne a,b,L` with `sltu` in its
  delay slot and `L: beqz` can be two merged `if (x < y) best = i;` tails, not a value-returning compare inline.
  Before guessing weights, work out the priorities from the `.lreg` "used N times across M insns" lines.
- **Every `case` returning itself** (`destroyNpcSlotByIndex(self->unk16); return 1;` written out at each site) adds
  references that fix global-alloc priority, and jump2 merges the copies again.
- **A replacement for an `__asm__` barrier**: an extra reference that raises a pseudo's allocation priority, such as
  `case 0x32: if (flag) subtype = 0xFFFF; break;` next to `default` (`dat_file_loading`). Find it with `-dg`/`-dl`
  dumps.
- **`do { } while (0)` around a block** raises its references by one loop-depth weight before global allocation.
  Use it when two long-lived pseudos have each other's saved registers (`menu_screens` `runConcertHallScreen`), or
  around a small if/else to decide which pseudo is spilled. A body inside the loop doubles its refs and can swap
  registers, including local-alloc's FP choices.
- Two saved-register pseudos swapped by a near-tie (1704 vs 1696): spell one use through another variable that holds
  the same value (`p->inner.x` for `pl->x`) to drop one ref (`handleCameraViewButtons`, main/effect_objects).
- gcc 2.8.1 measures live lengths after sched1, so reordering independent stores can flip a near-tie in global-alloc
  priority with no other change in the code. When two pseudos' priorities are within about 1%, enumerate the store
  orders in the block (`addSkyHorizonScreenRects`, main/sky).
- A `void *` parameter copied into a typed local is a pseudo with an ordinary live length; the typed parameter itself
  has about twice the live length in `.lreg` and half the priority, which can decide a t4/t5 swap. Re-test the typed
  parameter once the other differences are fixed (`transformMeshVerticesForNpc`, main/shield_ripple_npcs: 77 -> 0).
  Likewise a `u8` parameter instead of `s32` halves its live length in the priority (`runMainMenu`).
- When two values tie for global-alloc priority, declaration order picks which one is spilled.

One C variable or several:

- **One C variable, several roles.** A spill slot or saved register shared in the target means one C variable with
  several roles: a loop index reused as a later snapshot, centroid sums reused as accumulators, dx/dy/dz reused as a
  factor took `updateEmitterParticles` (main/npc_spawn_groups) from 157 to 5; merging variables took
  `loadSkyHorizonHob` from 343 to 132; in `load_level_hmp` merging three pairs of short-lived values into one
  variable each took the score from 153 to 9 and gave the whole s-register layout at once. Giants often share one
  local across roles (clamp result and loop counter); read the target's register reuse before declaring separate
  variables. A `u16` the target re-masks with `andi 0xffff` although it already fits is probably shared with a loop
  counter.
- A fork `register asm` pin on a call result and on a value derived from it is often this case: store the derived
  value back into the variable passed as the call's argument (`c = s - base;` after `s = strchr(t, c)`) before trying
  anything else (`flushDebugTextOverlay`, main/debug_text: 11 -> 0).
- **One variable per message** for values the target keeps in different registers. One function-level counter
  shared by several cases is one pseudo; block-local counters are separate saved registers. When the target keeps
  one C value in different registers in different regions, use one variable per region.
- `idx = f + off; ... use(idx)` gets folded by combine; reassigning `f` in between keeps `idx` alive in its own saved
  register.
- **A value used in one block only**: write it out in each `case` (`dt * 180.0f`) rather than sharing one variable
  across cases, so local-alloc keeps it in the block (`object_orientation_steering`). Likewise `hits[best].field`
  written out each time can let CSE keep the address where a pointer local would not.
- **A constant or base pointer held in one register for the whole function** (an `li t1, 0x3FF` or
  `addiu aN, s8, off` in the entry block, used by every repeated block) is a named local set at the top
  (`voice_decode`: about 35 instructions each).
- **A pointer live across a whole loop body** (`sv = &pool[i]`) gets its own saved register (`move sN, fp`), while
  short-lived `&pool[i]` arguments stay `addu aN, s1, fp`. Use one long-lived local where the target has the saved
  register, and write `&pool[i]` at each short use (`musyx_synth` `synthHandleVoices`).
- When the target keeps the **second** of two loads of one field in a saved register (`move s0,v0` in a delay slot),
  the named variable is probably the first, early load: set it before the stores and use the field directly
  elsewhere, so cse reloads it for the later use (`initAtPtObject`, mission_overlay/npc_at_pt: 3 -> 0).
- A `u8` call result kept for later that takes an extra `move sN, v0`: declare the local `s32` if it is only stored
  back into a `u8` field.
- A flag computed in v1 and copied to an s register in a later call's delay slot: `skip = f(); res = 0; if (skip)
  res = ...; skip = res;`. Prologue `li` order follows the order of plain constant inits after the first call
  (`runIntroCrawl`, menu_overlay/intro_crawl).
- `d = c ? a : 0;` and `d = 0; if (c) d = a;` give local-alloc different v0/v1 choices; try both when two
  temporaries are swapped.
- `j` + `move v0,sN` at the end, where an early `return x;` would load v0 directly: use if/else and one shared
  `return result;`. `*p -= d; result = *p;` gives `subu v0` + `move sN,v0`; `result = *p - d; *p = result;` puts the
  `subu` straight into sN.
- gcc 2.7.2 sets v0 directly for `return 0;`/`return 1;` but sends a returned expression through a pseudo. To keep
  v0 = 0 live from the first test, write `if (a && b && c) return 1; return 0;` (`synthIsFadeOutActive`,
  main/musyx_synth).

Reload and spill registers:

- **Reload spill registers rotate** (t1..t4, f4/f6) on one counter shared by integer and float reloads, in insn
  order across blocks; gcc 2.7.2 picks them round-robin. A wrong register from some point on means a reload is
  missing or extra before it. A `goto` into a shared tail where the original had its own copy is invisible in the
  output (jump2 merges the copies after reload) except through this rotation. Count reloads with `-dp` dumps
  (`runMainMenu`, menu_overlay/menu_screens: 127 -> 0 by hand). From the target's alternation of two spill
  registers, work out its pre-sched2 order, then read `.sched` for why sched1 differs.
- Duplicated tails (`if (x) {...} break;` in each case) that jump2 merges after reload still advance the rotation, so
  they can fix a t1/t2 swap that a shared `goto` tail causes (`loadTextureTile`, main/texture_loader).
- A constant address held in the wrong t-register (breaking the rotation): read it through a local pointer assigned
  just before its use (`yellow = (struct rgba *)sym; g->color = *yellow;`); reload rematerializes the `lui` where the
  target has it (`buildIntroCrawlTextMesh`, menu_overlay/intro_crawl: 44 -> 7, with the next point).
- Reload's spill stores are a dependence barrier for every later load in sched2.
- Target stores a spilled value and reloads it at once for a compare (`swc1 f0,X(sp); lwc1 f6,X(sp); c.eq.s f6`)
  where yours compares the register: at reload time the store and the use were in different blocks (reload
  inheritance stops at a CODE_LABEL). Compute the value in each arm of the if/else, not into a shared temporary
  assigned once after it; jump2 merges the tails later (`raycastTerrain`, main/terrain_sampling: 55 -> 0,
  no permuter).
- reload_cse forgets register values only at a CODE_LABEL, not at a jump. If the target has `move sN,zero` where
  yours has `move sN,sM` (a copy of another register holding 0), a label must sit between the two constant sets. A
  dead clamp on a variable that is reassigned before its next use puts one there: flow deletes the set, and jump2
  deletes the empty branch only after reload_cse and sched2 have run. sched2 sees the clamp's compare, so the test
  matters: an `slti` compare (`< 10`) left the schedule alone, a sign test (`< 0`) moved a move one slot
  (`loadSkyHorizonHob`, main/sky, wave 17; mark it `TODO(revisit)`).
- A target `move sN,zero` that is dead at the hard-register level comes from a zero pseudo kept live by a dead clamp
  (`i = 0;` then later `if (i > n) i = n;` on a variable reset before its next read): flow deletes the clamp's set but
  keeps its branch until jump2. Put the clamp after a call if the zero must land in a saved register
  (`buildIntroCrawlTextMesh`, intro_crawl, wave 17; mark both `TODO(revisit)`).
- A `li t5,24; move v0,t5; sw; ori; sw` sequence is reload_cse rewriting a `flags |= 0x80` load, not a fold.
- When gcc 2.8.1's flow deletes a store because the same address is written again later, a store to another field
  in between keeps it (`loadSkyHorizonHob`, sky: a store-order sweep took the draft from 101 to 1).

## Scheduling

The scheduler orders instructions inside a basic block by dependency depth. sched1 runs before register allocation,
sched2 after.

- **sched1 tie-break order** (2.8.1 `sched.c`): priority, then dependence on the last scheduled insn (independent
  beats anti/output beats true), then the later luid. gcc 2.7.2 sched1 breaks priority ties by insn order: when a
  loop's loads come before the index `xor` where the target has them after, move the pointer advance into the `for`
  increment after `x++` (`for (...; x++, src += 2)`; `texture_loader`: 28 -> 0).
- **Statement order sets the schedule.** Reorder independent C statements (stores into a struct, argument
  evaluation, initialisers) to change the tie-break. Write stores in the order the target has them. The order of
  independent stores and overrides decides sched1/sched2 and which floats land in which registers.
- **Before chasing an FPR or float-constant difference in a block that fills a struct, put every store in field
  order.** One integer store out of order early in the block changed the order of all the float constant loads,
  their registers and their `.rodata` order (`spawnAtAtFootstepDustBurst`, mission_overlay/npc_at_at: two permuter
  passes and ten hand variants had moved only the constants).
- A load that the target does early: read it into a local at the top of the block. A load the target does late: use
  the expression in place instead of a local.
- A block boundary stops movement. Wrapping a few statements in `do { ... } while (0);` has been the fix several
  times, as has moving a statement into or out of an `if`.
- What goes into a branch delay slot is whatever the compiler could move from just above the branch (or from the
  target block). Changing which statement is last before the `if`, or the `if`/`else` orientation, changes it. A
  `beq` with a fall-through instruction in its delay slot, where yours has `beql`, can mean that instruction
  (`k = 0`) was written before the `if`; otherwise reorg sees a branch to a label followed by the loop's VTOP note
  and predicts it taken (`loadSkyHorizonHob`).
- When an early value ends up late, look at its register first: sched2 cannot lift a value in `v0`, so the difference
  is already in sched1's order and local-alloc.

Register births:

- sched1 gives a pseudo that is set exactly once the "birthing" priority `0x7f000001` (in the `-dS` ready list); it
  wins ties it should lose, such as against a `lui aN` argument constant, and split constants (`lui`) never get it.
  So a loaded value that must come after a `lui` needs a variable that is set twice (`macHandleActive`,
  main/musyx_synth): reuse an int local that held an earlier value in the same hard register, and pass it into the
  inline as a parameter. The second set must survive combine (`x = a; x *= k;` in one expression does not count)
  (`playerSnowSpeederUpdateFlight`, mission_overlay/player_snow_speeder).
- A float that sched1 should place late (`mov.s $f20,$f0` after an argument move): if the variable is assigned many
  times in the function it never gets the birthing boost. A block-local set once does (`updateHangarBayScene` case 4,
  menu_overlay/hangar_scene). A variable set in two branches is set twice and loses birth priority; one variable per
  branch restores it.
- An accumulator written `x = a*10; x += ...` makes the first set a register birth, which changes the pre-schedule
  order and so local-alloc. Writing the first set as the full expression (`((v << 2) + v) << 1`) makes it
  non-birthing (`jfifReadTile`, menu_overlay/jfif_handling: 88 -> 25 with no other change).
- When two register births tie in sched1, the one later in the source goes later. To move a global's `lui` after
  another birth, take the global's address in a pointer local at the top of the function and read through it later:
  plain C with no dead code (`spawnRandomBurstNpc`, main/npc_spawn_groups, wave 17).
- Two address insns that sched1 keeps together (birth boost): assign the base in two statements,
  `v = base + x; v = (T)((u8 *)v + 16);` (`buildIntroCrawlTextMesh`).
- In gcc 2.8.1 sched1, stores of equal priority keep source order and a mul into a set-once pseudo is placed as late
  as its latency allows. A target that keeps a stored value live past a later `mul.s` of it (a fresh FPR for the
  product) has the store statement late in the source, not early (cutscene_player, wave 17). Loads, negs, muls and
  `li`s are register births that drop in right before their first consumer, so the load still lands in the block
  head.
- Constant loads in a block of stores drift up past consecutive stores (each cycle they wait out the load latency
  while another store is placed) and stop at the next birth insn. That decides which literals land in the block
  head, their FPRs and their `.rodata` order. sched2 then lifts each float-constant load to the block top as far as
  its register allows, so float-literal and `.rodata` order come from register allocation, which comes from where
  sched1 dropped each load: put an integer statement (a `li` birth) between two stores to stop a constant there. A
  read-modify-write (`x |= k`) between two stores keeps v0/v1 busy and moves a constant into another register.
- A value placed late can be a load-delay filler: sched1 puts an insn into a load stall when nothing else is ready
  (check the `.sched` ready list at that cycle), which shortens its life and changes the register local-alloc gives
  it. Reorder independent statements so the other load chain fills the stall. A fork's `register asm` pin hides this
  cause.

Specific placements:

- A constant set (`a = 0.4f;`) scheduled before a call's argument loads when the target has it after: move the
  assignment below the call statement. Next to the call it ties with the `$f12`/`$f14` loads, and the insn with the
  higher luid (later in the source) wins. In `.sched` the loser shows `insn N has a greater potential hazard`
  (`updateCraftGroundEffectsAndAltitudeLimits`, mission_overlay/player_craft_physics, matched from the dump after the permuter and a list of
  edits failed).
- **A constant call argument after a long store-only block** (`li a0,16`) can be hoisted by sched1 to the top of the
  block, which takes `a0` out of allocation for the whole block and shifts every register by one. A
  `do { } while (0);` barrier near the end keeps it at the call (`hangar_scene`: 1290 -> 23).
- **A call argument set too late**: passing an equivalent expression (`mesh->mtx` instead of `m`) can move its `move`
  into the branch delay slot (`hud_and_pause_menu`, found by the permuter).
- A store to a spilled variable that lands too early belongs after the next call (sched1 moves it back)
  (`runMainMenu`).
- A store followed by an independent load that the target keeps in source order (sched1 would hoist the load into a
  latency gap): one scratch variable, `t = G; p->a = t; t = p->b;`. The second set is anti-dependent on the store, and
  local-alloc gives both the same register, as in the target (display_list_builder).
- **Entry parameter copies.** sched1 keeps the leading run of `pseudo <- hard reg` parameter copies in order only up
  to the first NOTE. A parameter that combine merges into a cast local (`T *p = (T *)param;`) leaves a deleted-insn
  note, and every later parameter copy is then scheduled. Type the parameter directly; or, to move the entry stores
  on purpose, take the parameter as another pointer type and copy it to a cast local (`submitSceneNodeRender`,
  main/display_list_builder). Combine folds a parameter's copy from its incoming register into its only use unless
  the value is used twice, crosses a block, or the incoming register is set in between. Stack arguments are stored
  before register arguments are loaded.
- A reload of a spilled **parameter** that the target schedules above a preceding store (where yours stays after it,
  often leaving a `nop` before a branch): declare the parameter `const` in the definition. Its stack home becomes
  `RTX_UNCHANGING_P` and sched2 drops the store->load dependences. Check the `.sched2` dump for `insn_list`
  dependences from the reload on the stores first (`load_level_hmp`, main/terrain_grid_raster: 5 -> 0). Only for a
  parameter the function never assigns.
- **A barrier the scheduler needs cannot always be reworded.** In gcc 2.7.2 sched, a constant load with no
  dependency gets priority 1, so it always fills a reload's latency slot. Statement order, temporaries and named
  constants cannot change that. Only a note or label between the two instructions does (`display_list_builder.c`
  `submitSceneNodeRender` keeps its `do {} while (0)`).

`do { } while (0)` as a barrier:

- **An empty `do { } while (0);` is a sched1/sched2 barrier that weights nothing**: its loop notes attach to the next
  insn, so a constant load after it cannot move into an earlier load's latency slot, and with no body no refs are
  weighted. Comment it as a compiled-out debug macro (`submitSceneNodeRender`, wave 17).
- A `do { } while (0)` **inside** a `static inline` keeps its loop notes after inlining and makes the first insn of
  its body a full barrier; the same wrapper in the caller does not (mission_overlay/npc_at_st report). A loop note
  inside an inline body is a sched2 barrier as well as a sched1 one, but the loop weight doubles the refs of what is
  inside it, which can flip local-alloc's FP register choices (display_list_builder).
- In the SN gcc 2.7.2 build jump2 runs after sched2 (`-dJR` dumps), so a dead branch is also a sched2 barrier there,
  but it turns the values around it into global pseudos.
- cse2 ignores loop notes, so `do { } while (0)` splits blocks for cse1 only.
- If a `do { } while (0);` barrier brings a form close, try the same form without it: the permuter's winning step on
  `updateHangarBayScene` was deleting the barrier.

## Memory, aliasing and volatile

- **gcc 2.7.2 `MEM_IN_STRUCT`.** Whether a global is reloaded after a store depends on its MEM_IN_STRUCT flag. If the
  target reloads where yours does not (or the reverse), access the same symbol through a struct view cast at the use
  (`((struct { u8 v; } *)&D_x)->v`, also as `+=`), or through a plain scalar pointer. This sets MEM_IN_STRUCT exactly
  as the old `__asm__("D_x")` alias did; aliases are not allowed. A cast to the same type is a no-op, so if the cast
  changes nothing, fix the declared type instead.
- Target reloads a global after a store where yours keeps it in a register: the compiler thought the store might
  alias it. Make it so: access one of them through a pointer or struct of a different shape. If the target reloads
  it every time and the data really is shared with an interrupt or another thread, declare it `volatile` in its one
  declaration (a volatile alias of a shared field becomes the field itself `volatile` in the struct). Target keeps a
  value in a register where yours reloads: use a local.
- **In gcc 2.7.2, two in_struct accesses always conflict.** A load that sched1 sinks to the end of its block can be
  held above in_struct stores (display-list `Gfx` words) by reading it through a one-field struct view in a
  `static inline` (`display_list_builder` `emitFrameClearDl`, where `do { } while (0)` could not).
- A global read through a struct-view cast (`((struct { u16 v; } *)&G)->v`) is in_struct, so sched2 keeps it after the
  struct stores before it. That moved an `lhu` back below the last stores (`spawnRandomBurstNpc`: 6 -> 2).
- gcc 2.8.1's sched1 can move a load of a plain scalar global above stores made through struct pointers. If the
  target keeps the load after them, read the global as an array element (`extern u16 g[]; g[0]`): the access is
  in_struct. This replaces a fork's `__asm__` array alias.
- gcc 2.7 CSE forgets every varying-address load (`p->field`) at **any** memory store, even to an unrelated global.
  So when the target reloads the same field several times, count the reloads: each one marks a statement boundary
  with a store in between. sched1 still hoists those loads above scalar stores (`setupCameraMatrices`,
  main/display_list_builder).
- gcc 2.7 `preexpand_calls` evaluates inline calls in an expression before the rest of it. A `static inline`
  in_struct view therefore loads earlier than a plain global in the same statement; use the view where the load must
  stay after a store, and a plain read where it is late only because of expression order (same function).
- gcc 2.7.2 never emits a direct volatile access at a bare symbol address (field 0, `*(volatile T *)&g`, a volatile
  struct view, inside an inline): it gives `lui/addiu` plus `0(reg)`. Nonzero field offsets stay direct. A direct
  volatile store at sym+0 in the target means the declaration is wrong: the variable itself is volatile, or the
  struct starts earlier. Stores to different constant symbols are independent in sched; their order comes from
  priority, which the volatile chain sets (`initRenderSubsystem`, main/display_list_builder).
- **Two address forms in gcc 2.7.2:** `&global` used directly folds into `%lo(sym)(reg)`; a local `T *p = &global`
  keeps the address in a register. Pick the form the target has instead of aliasing the symbol twice.
- The target reads a global field at its own constant address (`lui`/`%lo(sym+N)`) where yours goes through a
  register that CSE shares: move those accesses into a `static inline` helper. Inside the inline the address stays
  constant (`emitFaceDLCommands`, main/display_list_builder).
- **The low word of a `u64` global:** `((u32 *)&g)[1]`.
- **A volatile cast to force a reload before a test:** store the call's result in a local, then test the local.
- Target loads a field twice where yours reuses the first load: read the field at each use instead of caching it in
  a local; a store to a global in between makes gcc reload it (`loadPlayerStartPosition`,
  mission_overlay/player_craft_physics: no volatile needed). When the value was just stored, CSE forwards the store
  into the next load; write the store in each arm of an if/else instead, which flushes CSE at the join
  (`updateCraftDeathSpiral`, same file).
- A field loaded twice before any store in the target: the source has a store between the reads
  (`p->a += p->b * dt; p->b += k * dt;` reloads `b`; a temporary for the first sum loads it once).

## cse, combine and jump

Copies and cse:

- cse makes the register with the later last use canonical (`make_regs_eqv`), so a conversion written right after
  `copy = x;` reads the copy. It makes the variable used last the source of a copy chain (`a = 0; b = a; g = a;`). To
  choose which one gets the constant and the top priority, give it the latest use (`a = c;` then `(s32)a` in place of
  `(s32)c`). This is the legal replacement for a fork's `register asm` pin.
- cse2 rewrites `R1 = expr; R2 = R1` into `R2 = expr` whenever R2 lives longer, which removes a target
  `addiu v1; move a0,v1` pair (`hangarInitialize`, hangar_scene: about 30 loop forms did not get past it).
- **Keeping a register copy `a = arg2` alive through both cse passes:** `do { } while (0)` around the copy splits the
  block for the first pass only (the second ignores loop notes), and a plain if-then is transparent to both
  (`-fcse-skip-blocks`). Only an if/else join or a real label keeps it. A late reference to the copy (a dead store)
  instead makes the copy cse's canonical register, and the source's later uses are rewritten to it
  (`spawnChildNpcWithTransform`, main/npc_slots; a draft, see the identical-arms test rule below).
- A missing `move t1,a1` around an early-return check: compute the value into one variable before the branch and copy
  it into another after it; combine cannot merge across the block (`touchGridCell`, main/grid_cell_cache).
- **A field copied into a local ahead of unrelated stores** (`e = t->uE;` before two constant stores, used later) can
  bring back a missing instruction and its `bnel`. Check the instruction count first (`menuOverlayInit`,
  menu_init_and_unlocks: 318 -> 319, score 50 -> 46 on its own; it is required, since taking it out again gives 29).
- **A macro or duplicate arm that stops cse from sharing an address across an if/else:** a store in each arm breaks
  cse's skip-blocks path. A store common to both arms, written once after the join, makes the address be computed
  again (`controller_si_polling.c`, 2026-12-06).
- **CSE reusing a value across a call:** move the read into a small inline called after the call. An alias that only
  separated a second `SYMBOL_REF` (so CSE would not share the address) is a small `static inline` that reads the
  global.
- A min-clamp whose constant the target reloads from its own rodata entry: write
  `if (!(ABSDIFF(a,b) > c)) step = ABSDIFF(a,b) * 0.5f; else step = c;` with no assignment in the condition. Fold then
  splits the compare into two jumps and CSE's follow-jumps cannot reuse the constant; any form that assigns inside the
  condition reuses it through `mov.s` and shifts the rodata (about 150 points per entry). Diagnose with
  `--cflags=-fno-cse-follow-jumps` (`updateHangarBayScene`, menu_overlay/hangar_scene).
- A raw `lbu` register and an `andi` copy used side by side: reuse a u8 variable already loaded (`c = tbl[c];`) and
  copy it into an `s32` used twice, so combine cannot fold the compare's `andi`.

jump.c and if/else:

- **gcc 2.8.1 jump.c turns `if (c) x = a; else x = b;` into `x = b; if (c) x = a;`** whenever `b` is a REG, SUBREG or
  constant (`const_double` too). Reading `b` from memory blocks only the first jump pass; the pass after cse still
  converts it. **The fix: a dead store as a second set in the arm** (`r = 1.0f; t = 1.0f;` with `t = r;` after the
  if/else). With two sets jump.c leaves the if/else alone, and flow deletes the dead store afterwards
  (`runIntroCrawl`, intro_crawl, wave 17, after about 40 clamp forms failed).
- Target `move sN,vX` then `ori sN,vX,2`, yours an in-place `ori sN,sN,2`: jump.c turns `if (c) m = lo|2; else m =
  lo;` into `m = lo; if (c) m = lo|2;` and CSE makes `m` canonical when it outlives `lo`. Give `lo` a reference after
  `m`'s last use (`renderLitMeshFaceGroup`, main/display_list_builder).
- **A set-before-branch that is one instruction short**: jump2 merged an if/else-if chain of constant assignments.
  Put the call in each arm instead of assigning a variable; cross-jumping merges the calls back (`menu_screens`
  `eliteRoguesMenuHandler`).

Cross-jumping (jump2):

- jump2 cross-jumps fall-through code down to a single insn, and USE/CLOBBER insns are invisible to it. It first
  compares the insns before each `j L` with the code that falls into L, and one matching insn is enough. So arms that
  all end in the same insn (`x += k * c;` in each arm) merge only that last insn. Write a temporary per arm and one
  shared update after the join (`s = k * c;` ... `x += s;`); the arms then pair up through the jump-to-jump check
  (`playerFalconAimTurrets`, mission_overlay/player_falcon, from the fork's macro form after two permuter runs
  failed).
- In gcc 2.7.2, `find_cross_jump` skips every NOTE and CODE_LABEL as it walks back from the target label. So labels,
  loop notes and an empty `do { } while (0)` cannot stop cross-jumping at a fall-through. Only a real USE or CLOBBER
  insn, or an insn that differs, can. A block the target keeps last and unmerged needs an insn jump2 cannot see; an
  asm barrier proves it but is not allowed, and no legal C form has been found yet (musyx_synth report).
- **jump2's cross-jump of an identical arm can be steered** with an explicit `goto` to a case label
  (`hud_and_pause_menu`: `idx = i; if (!drawn) break; goto noDraw;`).
- **A tail that some arms must skip** is a `goto` past it, not a duplicated tail: the duplicate doubles the register
  references before global allocation.
- A computation after a `switch` join that is tied to the wrong register or misordered (a conversion or division
  that the target does once at the join): write it in **every** arm instead (`case 0: r = x / 100.0f; break;`). The
  variable then lives in several blocks, so local-alloc stops tying it, and cross-jumping merges the identical arm
  tails back into one copy at the join (`checkGunLineOfFire`, mission_overlay/npc_actor_helpers, after three
  permuter passes failed). The same works for a read-modify-write the target splits at a join (`w1 |= ...` after an
  if/else, with w1 loaded before the operand): write the update in both arms (`emitTexturedFaceDl`,
  main/display_list_builder).

Identical-arms branches and dead stores (see "Dead code and no-op branches" for what is approved):

- **An if/else with identical arms** is a block boundary that leaves no code (cross-jumping and jump2 delete it after
  reload), while cse, flow, sched1 and local-alloc still see the split. Uses: keep a variable live where no use
  shows; keep a copy that cse would merge (the target loads into an argument register and copies to a saved register
  before a call); make a pseudo span blocks so global-alloc rather than local-alloc assigns it. The same goes for a
  dead store that ends up deleted (`name = NULL;` in `dat_npc_setup`). Comment it as a no-op branch
  (`initWorldDevastatorActor`, main/world_devastator).
- Test with `>`/`<` on a register that is live anyway, not `==`/`!=`: cse substitutes the constant in one arm and the
  arms stop being identical. The test adds references too: `> x` only to the variables in the arms, but `== K` also to
  the constant-K pseudo cse reuses for the compare, which can flip a near-tie in global allocation. An identical-arms
  branch adds refs to the variable it tests **and** to everything in its arms; a compound test of the same variable
  against something cse cannot fold (`v > 0 && v != i`) adds tests without adding arm copies
  (`claimSongSlotForCurrentHandle`). If one arm can be made a real NULL check (`if (p != NULL)`), it is legitimate C
  with the same code; `(s32)p > 0` on a pointer is the same code as `p != NULL` here.
- Limits (mission_overlay/npc_at_pt report, 2026-12-03): cse treats the fall-through arm and the labelled arm
  differently; reload_cse can drop a reload in one arm only; a constant used after the join is emitted to `.rodata`
  again unless held in a variable; an arm of a single copy is hoisted by jump1.
- Two conversions of one value that cse merged (the target truncates twice): put the copy in a no-op if/else with
  identical arms (`if (n > 0) frac = x; else frac = x;`) and the conversion after the join. A `do { } while (0)` does
  not stop cse1 here. This is the legal form of the fork's `register ... asm("$f0")` + `asm("" : "+f"(y))` barrier
  (`renderRadarSweep`, mission_overlay/radar_display, after three seeded permuter passes).
- A pointer copy `rec = item;` that cse keeps deleting (the target has a separate `move a3,s0`): put it in both arms of
  a no-op if/else with at least **two** sets per arm, since jump1 hoists single-set arms. This is the legal form of
  the fork's `__asm__("" : "+r"(x))` barrier (`dealDamagetoDatItem`, mission_overlay/objective_tracking, after three
  seeded permuter passes).
- A dead store guarded by a branch on register P adds weighted refs to P without adding code: jump1 keeps the store if
  the variable is used elsewhere, flow deletes it (the variable is reassigned before any read), and jump2 deletes the
  empty branch after sched2. At the loop top, before the first call, it leaves the schedule alone. It is the legal
  shape of a fork `__asm__("" :: "r"(x))` use barrier, but the test must read like real code: an always-false NULL
  check is owner-approved (`setNewAndPreviousButtonsPressed`, main/controller_input, wave 17); `(s32)self == 2` was
  rejected, so `spawnChildNpcWithTransform` (main/npc_slots) is a draft (score 54).
- A parameter or loaded value the target keeps in its own FPR through a call setup (`mtc1 aN` at entry where you have
  `sw aN`, or a load scheduled first): check the fork for a dead compare/clamp before blaming sched1 or combine.
  `{ f32 x = g; if (x < d) x = d; }` keeps `d` live across a block so global-alloc assigns it; flow and jump2 later
  delete the clamp. Its operands hold registers during allocation too: a `double` compare pushes the kept value to
  $f4, an `f32` one to $f2. Comment it as a dead store (`playerAtStUpdate`, `updatePlayerAtStCameraFollow`,
  mission_overlay/npc_at_st).
- A dead-looking `npc = NULL` plus a constant field store in a caller's tail can be an inlined call to a matched
  helper (`attachEmitterToNpc(..., NULL, 0.0f)` in `spawnRandomBurstNpc`). Look for one first.
- **`do {} while (0)` before a `goto end`:** often just `return`.
- **An insn that cross-jumping cannot see (gcc 2.7.2, owner approval needed per use).** jump2 merges a block into
  identical tails that jump to it; a `(clobber (reg))` after the block's last real insn stops that and emits no
  code. A constructor assigned to a union held in a register makes one: `typedef union { u32 w; } U; U v; ...
  v = (U){ 0 };` (a struct with every field initialised makes none). Two things decide whether it is free:
  - Clobber a variable that is used in real insns elsewhere and is dead at that point. A union declared only for
    the clobber appears in no recognised insn, so regclass gives it "ST_REGS or none", it gets no hard register
    and reload gives it a stack slot (the frame grows by 8). Check the `.lreg` line `Register N used ...; <class>`.
  - The clobber counts in `REG_N_SETS`, so it also turns a set-once variable into a set-twice one: its other set is
    no longer a sched1 "register birth" (see "Scheduling"). In `macHandleActive` that let the loop top use a
    block-local while the init tail's load kept its place.
  sched1 may move the clobber, so write it after the statement it must follow and check the `.lreg` order.

## Loops

Invariant hoisting (loop.c):

- loop.c hoists a movable only if `threshold * savings * lifetime >= insn_count`. The threshold starts at 120 and
  `move_movables` lowers it by 3 after each insn it moves, and loop.c doubles the outer loop's `insn_count` after it
  sees a candidate that an inner loop already moved. For a constant-1 movable that is about 600 "real insns" (printed
  in `.loop`); in gcc 2.7.2 a symbol address is hoisted when about 61 x savings x life is at least the loop's insns.
  The `-dL` dump says "not desirable" for a candidate it rejects and prints "moved to" lines for hoisted insns.
- So one extra RTL insn in a loop can stop or allow a constant being hoisted. In `cutscene_player`, `(s16)rand()` made
  the inner loop 59 insns instead of 58, which kept `75` in the loop as the target does. Loading bytes into `u8`
  locals before multiplying, an extra `{ u8 t = load; y = t; }`, or extra casts that combine later removes (`(u8)x`
  arguments) add RTL insns without changing the code, and move the threshold for that loop only (`jfif_handling`,
  `loadTextureTile` in texture_loader). Pad the loop with volatile reads in a scratch copy to measure how far it is
  from the threshold.
- When the target rematerializes a constant (`li tN,1`) instead of hoisting it, the loop must be over the threshold;
  switching single uses between a local and the full expression is a fine knob, best enumerated by script
  (`handleCameraViewButtons`, main/effect_objects: 555 -> 18).
- **A padding trick that keeps loop.c from hoisting an invariant** (identical arms that make the loop longer): count
  the invariants. Real invariant work moved ahead of the one that must stay in the loop does the padding's job. In
  `musyx_synth.c`, the MusyX 14-bit controller setter (`value << 7`, then `>> 7` and `& 0x7F`) replaced two
  always-true duplicate arms (2026-12-06).
- loop.c `force_movables` hoists an unwanted insn when it is the last use of a moved register. Change which statement
  uses that register last and the hoist stops (`handleCameraViewButtons`).
- loop.c puts hoisted invariants at the end of the preheader: a user-written init there comes before them, a giv
  init after them. If the target's walker init follows the hoisted `lui`/`li`, the walker was a giv (an indexed
  array), not a user pointer (`setupCraftEnvMapAndEngineNodes`, main/resource_tracking).
- The target hoists a user-visible address **after** loop.c's own invariants (after the jump-table address): a user
  init before the loop cannot do that. Set the value inside the loop, use it only in that block, and use two
  consecutive sets of one block-local variable: `u8 *p = (u8 *)&G; p += off; f(p);`. Loop's substitution of a
  set-once, used-once pseudo into its use does not apply, the pair is hoisted as one movable after the jump table,
  and flow deletes the dead first set (`mainGameLoop`, main/main_game_loop: 9 -> 2, the rest a relocation name;
  wave 16). Comment it as integer address arithmetic. The earlier form, an initialised two-variable cycle
  (`next = sum + v; sum = next;`) that survives cse and loop and is deleted by flow, matched (fork shape 35 -> 4,
  this 4 -> 0) but is an unread accumulator, **rejected by the owner** (2026-12-03). A single `acc += v` does not keep
  `v` alive (cse does not count a use in its own set).
- **Hoist a table base into a local before the loop** (`base = D_table;`) when the target keeps it in a temporary
  register instead of reloading it. The base, index and entry registers then fell into place (`menuOverlayInit`:
  score 6 -> 1).
- **An outer retry loop that hoists nothing** in the target (it reloads `0.0f` every pass) is a `goto` loop; a
  `do { } while (++iter < 5)` lets loop.c hoist constants and stack addresses into saved registers
  (`object_orientation_steering`: 425 -> 136). Loading the source into a local before a struct store shortens the
  address's life and stops a stray hoist (`musyx_synth`).
- To stop loop.c hoisting a field load in a small loop, put the store that follows the loop inside it, in the exit
  branch (`if (c == ' ') { *p = '\n'; break; }`); a `goto` loop loses the loop's other hoisting and weights.
- The target reloads a loop-invariant `u16` spill with `lhu` at every use inside a loop: make the sum's destination
  `s16`, which stops loop.c hoisting the `zero_extend` (`drawGlyphGrid`, main/display_list_builder).

Induction variables:

- loop.c strength-reduces a biv's givs starting with the one that comes **last** in the body (the list is built by
  prepending); the first one reduced gets the lower pseudo and its init first in the preheader. Giv reduction order
  thus follows the last occurrence of each giv group, in reverse body order; it decides the stack slots of spilled
  givs and the order of the loop-end increments (effect_objects). A second counter for one array
  (`for (i = 0, j = 0; ...; i++, j++)`) moves that array's givs to another biv and flips the order; the extra biv is
  eliminated (`setNewAndPreviousButtonsPressed`, main/controller_input: 13 -> 6).
- The order of the biv increments in a `for` (`j++, nquads++`) decides which giv inits come first, and can remove an
  `sllv` shift-by-register (sky).
- The target strength-reduces an address with a pointer decrement, and `.loop` says the giv is "not worth while,
  0 vs 4": write the loop counting **up**. loop.c reverses it, and the givs of a reversed biv are always reduced
  (`loadLevelTextureCache`, main/grid_cell_cache, after two permuter passes). Likewise for a count-up `for` that the
  target counts down: write the plain count-up loop and check before reaching for a barrier.
- **`sltu` instead of `slt` on a loop counter** that biv elimination turned into a pointer compare: declare the
  counter `u32` (`player_craft_physics`).
- To keep a `P = &D[i]; move a0,P` copy in a list-init loop, give the address a second use as a giv init
  (`cam->prev = &D[i - 1]`) and write the field stores in index form (`D[i].unkN = 0`), not through the pointer.
  Neither change alone does it (`hangarInitialize`, menu_overlay/hangar_scene, wave 17, after the sibling light-list
  loop in bridge_level_select).
- One struct-array view over parallel per-field globals is a dead end in a loop: loop strength reduction turns the
  shared base into a pointer (164 against 20, `voiceAllocate`).

Loop shapes:

- **A scan starting on a byte known to be non-zero** is `for (i = start; buf[i]; i++)`: the first test is dropped and
  the loop keeps its own copy of the address. `do`/`while` gets the sharing wrong (`hud_and_pause_menu`).
- `if (p != NULL) for (i = 0; p[i] != NULL; i++)` with no separate `p[0]` test puts `i = 0` in the `beqz` delay slot.

## Types, addressing and expressions

- **Shared structs over per-file views.** When several files view one global through their own structs, the views
  are usually renamings of the same offsets: map each view field onto one struct and the code is unchanged. Keep a
  block as a sub-struct when any code takes its address (a pointer to slot+8 needed `struct SceneViewCamera cam`;
  flat fields gave DIFF 51).
- **A global's declared type steers its uses.** Signedness decides `cvt.s.w` alone against the unsigned fix-up
  sequence when converting to float (write `(f32)(u32)x` for an `s32` global the target converts unsigned), and an
  array declaration (`extern s32 x[];`) is scheduled differently from a scalar of the same address (DIFF 9 in
  `attached3DSoundEmitterNpcHandler`).
- **A narrow parameter in a prototype changes the caller**: the caller sign- or zero-extends the argument (`li a3,-1`
  stays `li`, but `0x8000` becomes `li -0x8000`, and a `u16` local gets an `andi`). When the target caller passes a
  value unextended, the prototype it saw had an `int` there. If the definition only uses the value narrowed, make
  its parameter `s32` and narrow into a local (`u16 excl = arg3;`): that kept
  `findNpcHitAlongVelocityExcluding` matching. For `initVideoBootWrapper` and `advanceVideoFrame` it took every
  narrow parameter at once (typed as the caller passes it, narrowed into a local of the old type); changing only
  the signature gave DIFF 22. A `u16` message parameter that the target never masks was an `s32`
  (`npcWingmanUpdate`).
- **An enum global in a `switch`** compiles as an unsigned range check (`sltiu`); when the target has `slti`, write
  `switch ((s32)gCurrentLevel)`.
- **Declare an array global with the shape the code indexes.** `u8 D[16][4]` gave natural `D[i][k]` code; the same
  global declared `u8[]` needed pointer-to-row locals to match (DIFF 29 to 78 for the plain casts).
- A `u8` local assigned once gets an in-place `andi 0xFF`; reusing one `u8` variable for several reads makes it a
  longer-lived pseudo and changes registers.
- **Halfword stores differ only by `li 0xffXX` versus `li -N`**: the field's signedness is wrong. Make the field
  `s16` and cast the reads the target does with `lhu` back to `(u16)`, rather than casting at the stores
  (`menu_screens`).
- A `(u8)` cast on an `s8` global is still `lb`; `*(u8 *)&g` is `lbu` (`runMainMenu`).
- **A constant like -56 or -1 that has to be loaded as a sign-extended byte:** pass it to a small inline whose
  parameter is `s8` (`setUiElementAlpha`, `menu_screens.c`), rather than relying on an unset or aliased variable.
- **A `u8` switch on a state** that the target tests with `slti v,v,2` / `bnez` needs an explicit `case 0: break;`.
  **A jump table that starts at case 0** needs explicit `case 0: case 1: break;` even when those cases do nothing;
  otherwise gcc bases the table at the lowest case (`player_craft_physics`: 224 -> 116).
- `x + (y != 0)` gets folded into a branch; putting the comparison in its own statement keeps the `sltu`. Likewise
  `px | (px != k)` is folded into a branch; a separate int flag variable keeps the `sltu` (`texture_loader`).
- **`lhu` + `andi 0xffff` straight after a store** is `if ((s->f = x) == k)` (`hud_and_pause_menu`).
  `if ((*p = g) != 0)` keeps one load of g (`runMainMenu`).
- `a = b = c ? x : 0;` stores into `b` in each arm, then reloads `b` and stores it to both (main/video_scheduler).
- The target loads a compare's second operand first, and a local does not change it: compare the fields directly
  with that field first (`if (t->scale[1] > t->scale[0])`), and give the fall-through its own `else big = ...;`
  instead of setting the local before the `if` (`npcPowerUpUpdate`, mission_overlay/npc_power_up).

Addressing:

- Index-first pointer arithmetic: `(i + (s32 *)base)[N]` gives `addu (idx, base)` where `base->arr[i]` gives
  `(base, idx)`. `dst[i << 1]` puts the base first in the `addu`, `dst[i * 2]` the index (`texture_loader`).
- **Integer address arithmetic** (`(T *)(i * 4 + (s32)base)`) when the pointer form puts the base first in the
  `addu`. This is owner-approved, with a comment on the line. gcc puts the pointer operand first in a pointer `+`
  whatever form you write: `&base[i]`, `i + base`, a local index and byte arithmetic all failed on `menuOverlayInit`
  (menu_init_and_unlocks). The integer `+` keeps the order you write.
- **A block-local base pointer** (`struct T *base = gTable; p = &base[idx];`) loads the base before the index, where
  `&gTable[idx]` does the reverse (`hud_targeting`).
- `addu off,base` (offset first) for `&gArr[i]` comes from a memory address cse reuses: test `gArr[i].field` and take
  `T *p = &gArr[i];` in a block-local inside the `if`; pass `&gArr[i]` straight to an inline helper rather than a local
  copy, since inline arguments expand with EXPAND_SUM (`updateTowCable`,
  mission_overlay/tow_cable: 60 -> 0 by hand).

Retyping:

- **Retyping members is cheap.** Turning `f32 x, y, z;` into `f32 v[3];`, or several scalars into a union of `Vec3f`
  rows and a `Mat4x3` (`union PlayerFrame`, `include/player.h`), left the code unchanged in 42 files (ISSUES B9/B11,
  2026-12-06). Two things moved: a chained zero-init (`a = b = c = 0.0f`) split in two must keep its original store
  order, and byte arithmetic on `gPlayers[0]` (`(u8 *)&gPlayers[0].inner.frame + idx * size`) does not become
  `&gPlayers[idx]`. Drive a header retype (an orchestrator job) from the compiler: change the type, compile every file
  with `check_func.py`, and fix the lines it names.

## Floats and constants

- SN gcc folds constant float expressions, so an unfolded `mul.s` in the target means the operands were variables.
- The order of literal loads follows the order in which the expressions are evaluated (see "Rodata" for what that
  means for `.rodata`). A hoisted literal (loaded once before a loop or before several uses) usually means a named
  local such as `f32 half = 0.5f;`, or a `do {} while (0)` block. When a target loads a run of float constants up
  front into saved FPRs and stores them later in another order, the original used named locals: `x = K;`
  assignments, then the stores (`playerAwingInit`, mission_overlay/player_awing). For a constant, try the literal at
  each use against a named local (`runIntroCrawl`: 50 -> 7).
- **A constant shared by several products** in one branch: a literal at each use (CSE'd into one load) schedules after
  the first operand load, while a named local (`k = 0.35f`) loads first. That can decide whether two arms cross-jump
  as in the target (`hud_targeting`).
- **`x + (c ? 0.0f : K)`** loads `x` before the branch with one add after it (`hud_and_pause_menu`).
- **A clamp with a temporary and `mov.s` pairs** is a nested ternary: `s = (s < lo) ? lo : (s > hi) ? hi : s;`. An
  integer clamp with a temporary (`li v1,31` in the delay slot, then moves) is `n = (n > 0x1F) ? 0x1F : n;`; the
  `(n < 0x20) ? n : 0x1F` form gives `beqzl` with no temporary. `t = (x < c) ? c : x` gives `lwc1 f0; mov.s fs0,f0`
  where the if-form loads straight into fs0 (`runMainMenu`). For a float clamp, try the write-back inline, the
  early-return and the ternary (`runIntroCrawl`).
- Target has `sw zero` where yours stores 0.0f through a hoisted register: inside an inline helper, write
  `if (c) return a; return -a;` instead of `a = -a; return a;` (mission_overlay/npc_train_car).
- An unsigned float-to-int conversion copied into a saved register (`mfc1`/`or`, then `move sN` in both arms): a
  `static inline` that returns the converted value. In `drawGlyphGrid` this also fixed the whole s-register map.
- **A function that matches only under another flag set means the file's flags are wrong** (`mat3x3InverseInto`,
  main/math_vec_trig, 2026-12-12). The file was pinned to `-ffast-math` because `sqrtf` and `x / 2.0f` in ten
  functions needed it, and this one function matched only without it (`-ffast-math` folds `-(a - b)` into `b - a`).
  One file has one flag set, so one side had to be a source difference. It was the ten: with `sqrtfAsmMovable` for
  the three bare `sqrtf` calls and `degrees * (M_DTOR_F / 2.0f)` for `DEGREE_TO_RADIAN_F(degrees) / 2.0f`, the whole
  file matches without the flag. Before splitting a file by flags, check the padding: here neither `.text` nor
  `.rodata` had 16-byte padding at the would-be boundaries, and a jump table's `.align 3` only worked out as one
  section. And look for the routine in open source: the MusyX decomp's `salInvertMatrix` is this function, written
  as a plain `-(a - b)`.

## Inline helpers

- Small helpers were often `inline` in the original. A hoisted `addiu aN,sp,M` at the start of a block, or the same
  instruction sequence appearing in several functions, usually means an inlined function with a local struct. Mark
  the helper non-static `inline` (gcc still emits the out-of-line copy and inlines it into later callers), or
  `static inline` if no out-of-line copy exists.
- **Non-static `inline` functions are emitted at the end of the file**, after any top-level `INCLUDE_ASM`, in
  first-declaration order. When the out-of-line originals must stay in place, inline a `static inline` copy instead
  (`hud_and_pause_menu`).
- Whether the inline is called with a literal or with a variable changes the code inside it (a constant argument
  stays addressed off the inline's frame pointer register).
- **Inline helpers with constant float arguments.** A float literal call argument that shows up as `lui aN` /
  `sw zero` instead of `lwc1`/`mfc1` wants a `static inline` taking the constant (`npc_ground_troops`,
  `player_snow_speeder`). A float constant passed in an argument register at two calls is CSE'd into one saved FPR;
  pass it through a `static inline` wrapper's parameters to get `lui aN` at each call (`player_craft_physics`).
- **A float constant kept in a register across an inline** wants an integer (`s16`) parameter, so the inliner keeps
  the converted `0.0` (`hud_and_pause_menu`).
- A struct field passed as an `f32` argument to a `static inline` helper is hoisted (`lwc1` early, then `mfc1`). If the
  target does `lw aN, off(sK)` right at the call, read the field inside the inline instead (`npcRadarDishUpdate`,
  mission_overlay/npc_radar_dish).
- gcc 2.7.2 does not CSE symbol addresses inside an inlined `static inline` body. If the target loads the same address
  with a fresh `lui` at two call sites, those calls were inside an inline helper (`initVideoSubsystem`,
  main/video_scheduler: 173 -> 67; `initHeapLock` in main/main_heap is the same case).
- An inline `copy(dst, src)` helper evaluates the destination address before the source index; a plain `*a = *b`
  whose index came from an earlier statement loads the index first (`updateHangarBayScene`: 28 -> 13).
- `return x + (cond ? a : b)` in an inline puts the add in both arms and leaves a `move` at the join; compute the
  ternary into a local and return `x + w`.
- Two hoisted `lui`s with near-equal priority in swapped saved registers: move the second global's use into its own
  statement before the first; that reverses the hoist order (`layoutFontText`, main/font_and_player_anim:
  64 -> 37).

## Replacing matching tricks (phase 4 audit, 2026-12-06)

The second code audit removed every `__asm__` alias and symbol-defining asm block and most deep `do {} while (0)`
nests and volatile devices, with every file still `OBJECT MATCH` ([`docs/code_audit/phase4/trick_fixes.md`](../code_audit/phase4/trick_fixes.md)).
What replaced them is what a new match should reach for first. Most entries are filed above under their topic; in
short:

| Old device | Replacement | Where above |
|---|---|---|
| Any barrier or volatile device | Delete it and retest first | First things to try |
| Rodata or padding in an asm block | The literal in the function; padding as `const u32[]` | Rodata |
| `.set sym, value` absolute symbol | `provisional.ld` | Diffs that are not your code |
| `__asm__("sym")` alias for MEM_IN_STRUCT | Struct view cast at the use | Memory, aliasing and volatile |
| Per-field splat symbols of one struct | One struct over the base symbol | Diffs that are not your code |
| A second alias of one symbol | `&global` direct or `T *p = &global` | Memory, aliasing and volatile |
| Alias that separated a `SYMBOL_REF`, CSE across a call | Small `static inline` read | cse, combine and jump |
| Low word of a `u64` | `((u32 *)&g)[1]` | Memory, aliasing and volatile |
| Volatile cast to force a reload | Test a local holding the call result | Memory, aliasing and volatile |
| Volatile alias of a shared field | The field itself `volatile` | Memory, aliasing and volatile |
| `do {} while (0)` before `goto end` | `return` | cse, combine and jump |
| Deep nest to set a store order | Each field store through the struct directly (no intermediate `ev` pointer); use `-dL` to see which notes the nest was moving | only here |
| Barrier for a count-down loop | Plain count-up loop | Loops |
| Identical-arms `if` as a barrier | A real NULL check where possible | cse, combine and jump |
| Barrier around `fabsf` | `fabsfAsm` | Inline assembly |
| Identical arms padding a loop | Real invariant work | Loops |
| Duplicate arm stopping cse address sharing | A store in each arm | cse, combine and jump |
| Unset or aliased variable for a byte constant | Inline with an `s8` parameter | Types, addressing and expressions |

**Permuting a matched -O3 function:** see "The permuter".

**Portability fixes on matched code (2026-12-06, ISSUES section 7):** a callback whose parameters are typed
differently from the function pointer it is registered through (an NPC handler as `npc_update`, an init callback for
`createAndInitObject`) gets the pointer's signature, with the private type in a first local
(`DebrisMsg *arg = argp;`). This matched in 9 of 11 functions. In two large handlers the extra local changed register
allocation (DIFF 3 and 21); for those, keep the definition and cast at the registration (`(npc_update)fn`). A missing
prototype is fixed by including the owning header; where the header's `u8`/`u16` parameters add masking that the
original implicit call did not have, call through an `s32 (*)(s32, s32)` cast, which is what an implicit call passes.
A pointer held in an `s32` (a struct field, a global, a parameter, `*(s32 *)(npc + 0x38)`) can be retyped to the
pointer it holds without changing code; in tranche 2 (about 60 files) every such retype matched. Mind arithmetic on
the retyped value: `ctx + 0x10` on an `s32` becomes `(u8 *)ctx + 0x10` on a pointer. When counting clang errors,
pass `-ferror-limit=0` (the audit does): by default clang stops after 20 errors in a file.

## Known dead ends

So that nobody pays for them twice:

- Reasoning about register allocation and scheduling from first principles by hand, without dumps, was tried at
  length on `destroyCutsceneEntryEmitter`, `spawnDistanceScaledDebrisBurst` and `drawCutsceneFrame` and produced
  no match; the last one fell to the permuter in minutes with two `do { } while (0)` wrappers. Try the cheap
  structural edits and the permuter first; when you do analyse, read the dumps ("Reading the compiler").
- Running the permuter on a draft that still has a missing or extra instruction. Its score barely moves.
- Longer permuter runs on a draft that did not move at all in 40 minutes.
- Changing a file's compiler or flags to fix one function.
- The default-case cross-jump in `macHandleActive` (a separate `done = 0` block that jump2 always merges) survived
  every plain C form. It matched with the owner-approved union-constructor clobber ("cse, combine and jump"); that
  trick needs the owner's approval each time.
- A symbol size in `symbol_files` to fold a `sym+N` label, or a smaller size to make splat split a bss block: use
  `addend:` reloc lines.
- One struct-array view over parallel per-field globals in a loop (see "Loops").

## The permuter

`decomp-permuter` randomly rewrites the C and keeps candidates that score better. It is good at register swaps and
sometimes finds a statement reorder; it does not fix a wrong type, a missing instruction or rodata.

- Use it only when the function is complete, compiles, and what is left is regalloc or scheduling (a `check_func.py`
  score of roughly 30 or less).
- The function must be compiled as C in your file when you start it (draft switched on):
  `python3 tools/permute_func.py <file.c> <func> --run 900 -j 2 --stop-on-zero`
  It works in `~/permuter_runs/<func>/` in WSL and changes nothing in the repo. Run it in the background and keep
  working on your next function meanwhile.
- Limits, because other workers share this machine: one run at a time, `-j 2`, at most 15 minutes per run and four
  runs per function.
- **On a giant, wrap only the block that differs in `PERM_RANDOMIZE( ... )`** in the run's `base.c`
  (`updateHangarBayScene`, 2374 insns: score 10 to 0 in 847 iterations, about 15 minutes at `-j 2`, wave 17).
- pycparser misreads `x * sizeof(struct T) + y` in `base.c` as the cast `(struct T)(+y)` and every candidate fails to
  compile; write `(sizeof(struct T))`, or the numeric stride.
- The permuter's base score can be far off for an `-O3` gcc 2.7.2 function (53005 against check_func's 5); compare
  the two before trusting a run. It is unusable on the display_list_builder giants as is (base scores 32140 and 53005
  against check_func's 6 and 5): its C printer turns the file's other functions into prototypes, which stops
  inlining. Have `compile.sh` splice the candidate function back into the full file, and build `target.o` from the
  current matching C the same way (`docs/matching/reports/display_list_builder.md`).
- Look at the result with `python3 tools/permuter_best.py <func>` (prints the function from the best candidate;
  `--diff` prints its diff against the run's base). The permuter's score is on a different scale from
  `check_func.py`: 5 per register difference, about 100 per inserted or deleted instruction.
- A score-0 candidate is not a match until `check_func.py` says so (the permuter only compares `.text`). Carry the
  change into your file by hand. Then minimise it: candidates usually carry several edits and only one or two matter,
  and an edit from an earlier candidate can even be what keeps the next one from matching. Try the edits one at a time,
  keep only what is needed, and add a short comment on any line that looks odd but is required
  (`// needed to match: ...`). Do not paste the permuter's reformatted function over yours. Reject a candidate that
  reads an unset variable unless the target shows the same read.
- If a draft's note or the report says it has already been through two permuter passes, do not run it again unless
  you have changed the function's structure.

## What to hand back

1. Write detailed notes to `docs/matching/reports/<your first file's base name>.md` (the one file besides your `.c`
   that you may write). If a report is already there, read it first and append a new section with a heading that
   names the pass and date (`## Depth pass`, `## Second pass 2026-12-07`) instead of overwriting it. Put there: for
   each function what you tried, what moved the score and what did not; local structs/externs/prototypes you added;
   header declarations that are wrong; reloc, symbol, yaml or Makefile changes that would unblock more functions (in
   exact `reloc_addrs.txt` line form); original-game bugs you reproduced; and reusable tricks.
2. Your final message is all the orchestrator sees. Keep it under 30 lines, exact, in this form (one block per file,
   one line per function, leave out lines with nothing in them):
   ```
   FILE: src/...
   MATCHED: name (insns), ...
   IMPROVED: name score A -> B - what still differs
   UNCHANGED: name score A - what was tried in one phrase
   NEW DRAFT: name (insns) score B - what still differs
   NOT ATTEMPTED: name (insns) - reason
   BLOCKED: name - what must change outside this file
   COMPILER: default as built | needs override: <exact check_func flags>
   NEEDS ORCHESTRATOR: none | <Makefile pin, reloc lines, header fix, tool bug; one line each>
   FINAL CHECK: <the last two lines of check_func.py output for the whole file>
   ```
   Do not claim a match that `check_func.py` did not print.
