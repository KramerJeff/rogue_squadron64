# Depth worker brief: hard functions in Star Wars: Rogue Squadron (N64, USA 1.0)

You are a worker in the depth pass of a matching decompilation. A breadth pass has already taken the easy
functions. You are given ONE source file and a short list of named functions in it: near-miss drafts that an
earlier worker could not finish, and mid-sized functions (201 to 800 instructions) nobody has drafted. Your job is
to get each one to compile to byte-identical machine code, spending real effort per function.

**First read `docs/breadth_pass/WORKER_BRIEF.md`.** Everything in it applies here: the environment and how to call
the tools through WSL, `check_func.py` / `m2c_func.py` / `match_queue.py`, the hard rules (edit only your `.c`
file, never `make` / `splat` / git, file must end at `OBJECT MATCH`, no sub-agents, scratch files outside the
repo), the draft format, the rodata bookkeeping and the list of matching tricks. This brief only says what is
different.

**Never run `python`, `python3`, `py` or `pip` on the Windows side**, not even `python - <<EOF` or `python3 --version` with its errors
hidden. Windows has only the Microsoft Store stub, and running it opens the Store's Python install page on the
user's screen. Run every Python command inside WSL.

## What is different from the breadth pass

- You work on the functions named in your message, in the order given, and nothing else in the file.
- Functions up to 800 instructions are in scope, and a giant when your message names one (see "Giants" below).
- There is no "dozen attempts" limit. Stay on a function while you are still learning something from each
  attempt; move on when three or four consecutive attempts that were each a different idea change nothing.
- You may run the permuter, within the limits below.
- Before anything else read the file's earlier report, `docs/breadth_pass/reports/<file>.md`, if there is one. It
  says what was already tried on each draft, which local structs exist and what is blocked on something outside
  the file. Do not repeat what it lists as tried.

## Working on a near-miss draft

A draft is the `#if 0 // NON_MATCHING: score N - why` block under an `INCLUDE_ASM` line.

1. Switch it on (remove the `INCLUDE_ASM` line and the `#if 0` / comment / `#endif` wrapper) and run
   `check_func.py <file> <func>`. Confirm you see the score and the difference the comment describes. If the draft
   needs an `INCLUDE_RODATA` line removed to be enabled, its comment or the report says so.
2. Decide which kind of difference it is, because each kind has its own moves:
   - **Only relocation names or a `.rodata` PROBLEM differ, instructions identical.** Usually not solvable inside
     the file (a symbol that splat named differently, an ignored symbol, an unpaired `%lo` in the target `.s`).
     Check the rodata bookkeeping section of the breadth brief first: an `extern` that should now be a literal IS
     yours to fix. Otherwise restore the draft, say exactly what the orchestrator must change, and move on.
   - **Same instructions, two registers swapped (regalloc).** See "Register allocation" below.
   - **Same instructions in a different order (scheduling).** See "Scheduling" below.
   - **An instruction more or fewer.** A real difference in the C: a missing or extra temporary, a load the target
     repeats where yours reuses a register (or the reverse), a different type width, a `move` because a value has
     two names in the target. Fix these before touching anything else; regalloc and scheduling often fall into
     place once the instruction count is right.
3. If it does not match, put the wrapper back with the BEST version you reached, and update the comment: new
   score, and one line that says what still differs and what you ruled out. Never leave a draft worse than you
   found it. Keep a copy of the best version in your scratch folder while you experiment.

## Working on a function nobody has drafted (201 to 800 instructions)

Size is what makes these hard; work in stages and keep the function compiling at every stage.

1. Read the whole `.s` once. Note the frame size, which `s` registers are saved, the calls it makes, and any block
   that looks like something you have seen in a neighbouring function (an inlined helper, a repeated macro).
2. Get the types right before the logic. Look at how matched callers pass the arguments, and at the structs the
   file and its report already declare. A wrong struct costs far more attempts than it takes to check.
3. Take the m2c draft and make it compile. Then make the frame match: frame size and saved registers are decided by
   the set of locals and by what lives across calls. A frame bigger than yours usually means an unused local, a
   local array or struct, or an inlined function with its own stack slots.
   A frame too big by a multiple of 8 when two branches each have their own vector locals: gcc 2.8.1 reuses only 12
   of the 16 bytes of a freed 12-byte `Vec3`-sized slot, so the second branch's locals do not fit into the first
   branch's slots. Moving those vectors into an `inline` helper (its locals form one chunk) fixed this in
   `tickCraftSplineOrientationDual` (mission_overlay/npc_train_car).
4. Then match top to bottom, one basic block at a time, using `check_func.py <file> <func>` after each change. Do
   not chase a register difference at the bottom while the top still has an extra instruction; early differences
   cascade.
5. If the function contains a block identical to a small function elsewhere in the file, call that function
   through an `inline` copy instead of writing the block out (see the inline notes in the breadth brief).
6. When only regalloc or scheduling differences are left, treat it as a near-miss draft (above).

If you run out of road, leave it as a draft in the standard format. A complete, compiling draft of a 500-instruction
function with a score under about 100 is a useful result; an abandoned half-translation is not, so do not leave one.

## Giants (over 800 instructions)

Since 2026-11-30, 36 giants have matched, each by one worker in 10 minutes to 4 hours, mostly with no permuter.
This section collects what decided them. The per-file reports have the details (best examples: `npc_debris_field`, `npc_ground_troops`,
`npc_at_at`, `npc_shuttle`, `npc_train_car`, `npc_cues_emitters`, `shield_ripple_npcs`, `guided_effect_npcs`); waves are logged in `docs/BRANCH_SUMMARY.md`.

**How to work.**
1. Read the `.s`, the m2c draft and, above all, a **matched sibling**. For NPC handlers (`npc*Update`, `*NpcHandler`)
   a matched handler of the same shape gives the idioms m2c cannot: slot-table selection, `ctx->tmpl` reloads for
   stack arguments, the rand/fabs debris loop, the destroy/return tails. Shared structs are in
   `include/npc_common.h`.
2. Collect every callee's prototype from `include/` before writing. Then write the **whole** draft in one go with
   typed structs. Typing up front avoids a struct rework later. A first draft that compiles at score 80-200 is
   normal.
3. Fix **structure** first: instruction-count deltas, switch decision trees, block order, branch-likely versus
   branch+jump, frame size. Register allocation in a handler this size usually falls into place once the structure
   is right.
4. Filter `check_func.py <file> <func>` output: drop the `... matching ...` and `warning:` lines and read only the
   `!`/`<`/`>` rows.
   For long runs of repeated code (table setup, dozens of similar calls) the whole-function diff mis-aligns;
   split both functions at each `jal` and diff the pieces separately (`hangar_scene`).
5. Answer allocation or stack questions with RTL dumps instead of check round trips. Compile a scratch `.c` with
   `cc1n64 -dS -dg -dl -dscl` under wibo and read the global-alloc order. The harness in
   `~/rs64_work/giant_shuttle/{cc.sh,dump.sh,alloc.sh}` does this.

**Starting from the `build-check` fork.** A read-only clone is at `~/rs64_work/build-check-fork` (commit `b470215`).
When it has C for your function, use it as a map only:
- Every `__asm__("name")` alias becomes the real function name, with this tree's declaration or a cast.
- `__asm__` rodata strings become literals, `u8 *` byte offsets become struct fields, and `__asm__("" :: "r"(x))`
  barriers become legal C or a scored draft.
- Register asm variables are never ported.
- Three of the four fork-led giants in wave 6 and all of them in waves 7 and 8 matched this way, several on the first
  compile once the fork's byte offsets were mapped onto this tree's types.
- The fork may have the function under another name (`spawnCutsceneDebrisField` is `dfImpl` there). Search by
  address or by a distinctive callee before deciding there is no lead.
- When the fork declares a callee through an alias with a different return or parameter type than this tree's
  header, keep the fork's type as a commented local prototype. Where a header declares the callee, rename the header
  one away with `#define name name_hdr` around the include. In `cutscene_player` that difference was the whole remaining
  score.
- Keep the fork's chained assignments (`cnt = s->field = 1;`). A seemingly dead `addu vN, sK, zero` right after a
  constant is set comes from one (`hud_and_pause_menu`: score 37 without it).

**Tricks that decided giant matches.**
- **Stack slots.** A block-local whose address is taken moves out one block level after every expression statement
  at its level, and is freed when the block at its current level ends. Inline bodies and `({ ... })` blocks free
  their slots, and so do braced blocks with no expression statement after the use. Block arrays never free theirs.
  `if (c) stmt;` without braces puts `stmt` at the enclosing level, so braces matter. Full rule:
  `reports/npc_at_at.md`.
- **Identical-arms branches.** cross-jumping and jump2 delete them, so they cost no code. Before that they keep a
  variable live and split blocks for cse and sched1. If the target needs a value live where no use shows, try one.
  The same goes for a dead store that ends up deleted (`name = NULL;` in `dat_npc_setup`).
- **A tail that some arms must skip** is a `goto` past it, not a duplicated tail: the duplicate doubles the
  register references before global allocation.
- **One variable per message** for values the target keeps in different registers. One function-level counter
  shared by several cases is one pseudo; block-local counters are separate saved registers.
- **Every `case` returning itself** (`destroyNpcSlotByIndex(self->unk16); return 1;` written out at each site) adds
  references that fix global-alloc priority, and jump2 merges the copies again.
- **Statement order sets the schedule.** The order of independent stores and overrides decides sched1/sched2 and
  which floats land in which registers. When a handful of orders are plausible, enumerate them with a script against
  a scratch copy (`shield_ripple_npcs` tried about 730), sequentially, not in parallel with other workers' compiles.
- **Inline helpers with constant float arguments.** A float literal call argument that shows up as `lui aN` /
  `sw zero` instead of `lwc1`/`mfc1` wants a `static inline` taking the constant (`npc_ground_troops`, `player_snow_speeder`).
- **String order in `.rodata` reveals inlines.** Strings are emitted where an inline's body is expanded, so an
  out-of-order string means a `static inline` defined just before the giant (`npc_ground_troops`: score 83 -> 18).
- **Integer address arithmetic** (`(T *)(i * 4 + (s32)base)`) when the pointer form puts the base first in the
  `addu`. This is owner-approved, with a comment on the line.
  gcc puts the pointer operand first in a pointer `+` whatever form you write: `&base[i]`, `i + base`, a local index
  and byte arithmetic all failed on `menuOverlayInit` (menu_init_and_unlocks). The integer `+` keeps the order you write.
- **Hoist a table base into a local before the loop** (`base = D_table;`) when the target keeps it in a temporary
  register instead of reloading it. The base, index and entry registers then fell into place (`menuOverlayInit`:
  score 6 -> 1).
- **A field copied into a local ahead of unrelated stores** (`e = t->uE;` before two constant stores, used later) can
  bring back the missing instruction and its `bnel`. Check the instruction count first (`menuOverlayInit`: 318 -> 319,
  score 50 -> 46 on its own; it is required, since taking it out again gives 29).
- **Spill slots follow the order pseudos are created.** When two spill slots are swapped, declare the variables in
  the other order (`explosion_effects`: `idx` before `alive`).
- **Loop-invariant hoisting has a size threshold.** gcc's `loop.c` doubles the outer loop's `insn_count` after it
  sees a candidate that an inner loop already moved. One extra RTL insn in an inner loop can therefore stop or allow
  a constant being hoisted. Read the `-dL` dump. In `cutscene_player`, `(s16)rand()` made the inner loop 59 insns instead of
  58, which kept `75` in the loop as the target does. Loading bytes into `u8` locals before multiplying adds RTL
  insns without changing the code, which also moves the threshold (`jfif_handling`).
- **A constant or base pointer held in one register for the whole function** (an `li t1, 0x3FF` or
  `addiu aN, s8, off` in the entry block, used by every repeated block) is a named local set at the top
  (`voice_decode`: about 35 instructions each).
- **Global-alloc priorities can tie exactly**, and then the lower pseudo number wins. Swapping the operands of one
  expression (`(row >> vs) * w1 + (col >> hs)`) lengthens a live range by one insn and breaks the tie
  (`jfif_handling`: 122 -> 88; the final match replaced this swap, see the next point).
- **A loop.c-hoisted invariant that ties a user variable loses the tie**, because loop.c's pseudo has the higher
  number. Write it through a named function-level local declared before the rival, and assign it inside the loop so
  loop.c still hoists it: the local gets the lower pseudo number (`rowoff` in `buildDebrisMeshFromCells`,
  jfif_handling: 3 -> 0).
- An insn placed inside a local's live range can lengthen it so local-alloc priorities tie the target's way:
  `cr = v0 * 10 + v1 * 3; { u8 v2 = cbp[p]; cr += v2 * 3; }` (read the third sample in its own block after summing
  the first two) took `buildDebrisMeshFromCells` from 25 to 3 where about 60 other forms of the sum did not move.
- **`do { } while (0)` around a block** raises its references by one loop-depth weight before global allocation.
  Use it when two long-lived pseudos have each other's saved registers (`menu_screens` `menuSubtype02Handler`).
- **A jump table that starts at case 0** needs explicit `case 0: case 1: break;` even when those cases do nothing;
  otherwise gcc bases the table at the lowest case (`player_craft_physics`: 224 -> 116).
- **`sltu` instead of `slt` on a loop counter** that biv elimination turned into a pointer compare: declare the
  counter `u32` (`player_craft_physics`).
- **A set-before-branch that is one instruction short**: jump2 merged an if/else-if chain of constant assignments.
  Put the call in each arm instead of assigning a variable; cross-jumping merges the calls back (`menu_screens`
  `eliteRoguesMenuHandler`).
- **A scan starting on a byte known to be non-zero** is `for (i = start; buf[i]; i++)`: the first test is dropped
  and the loop keeps its own copy of the address. `do`/`while` gets the sharing wrong (`hud_and_pause_menu`).
- **`x + (c ? 0.0f : K)`** loads `x` before the branch with one add after it (`hud_and_pause_menu`).
- **A call argument set too late**: passing an equivalent expression (`mesh->mtx` instead of `m`) can move its
  `move` into the branch delay slot (`hud_and_pause_menu`, found by the permuter).
- **An outer retry loop that hoists nothing** in the target (it reloads `0.0f` every pass) is a `goto` loop; a
  `do { } while (++iter < 5)` lets loop.c hoist constants and stack addresses into saved registers
  (`object_orientation_steering`: 425 -> 136). In gcc 2.7.2, loop.c hoists a symbol address when about 61 x savings x life is at least
  the loop's insns. Loading the source into a local before a struct store shortens the address's life and stops a
  stray hoist (`musyx_synth`).
- **A value used in one block only**: write it out in each `case` (`dt * 180.0f`) rather than sharing one variable
  across cases, so local-alloc keeps it in the block (`object_orientation_steering`). Likewise `hits[best].field` written out each time
  can let CSE keep the address where a pointer local would not.
- **Unreferenced strings in `.rodata`** are dead stores of string literals (`name = "gnrc_stuff/r_logo";`), which
  gcc deletes but whose strings stay (`hud_and_pause_menu` `handleHUD`).
- **Non-static `inline` functions are emitted at the end of the file**, after any top-level `INCLUDE_ASM`, in
  first-declaration order. When the out-of-line originals must stay in place, inline a `static inline` copy instead
  (`hud_and_pause_menu`).
- **`lhu` + `andi 0xffff` straight after a store** is `if ((s->f = x) == k)` (`hud_and_pause_menu`).
- **A float constant kept in a register across an inline** wants an integer (`s16`) parameter, so the inliner keeps
  the converted `0.0` (`hud_and_pause_menu`). Conversely, a float constant passed in an argument register at two calls is
  CSE'd into one saved FPR; pass it through a `static inline` wrapper's parameters to get `lui aN` at each call
  (`player_craft_physics`).
- **jump2's cross-jump of an identical arm can be steered** with an explicit `goto` to a case label
  (`hud_and_pause_menu`: `idx = i; if (!drawn) break; goto noDraw;`).
- **In gcc 2.7.2, a `(u8)(p->word >> N)` compare** with the same word also read in full leaves an unused 8-byte frame
  slot, and inlining carries it into the caller. That is where `s32 pad[2]` frames come from (`musyx_synth`).
- **A pointer live across a whole loop body** (`sv = &pool[i]`) gets its own saved register (`move sN, fp`), while
  short-lived `&pool[i]` arguments stay `addu aN, s1, fp`. Use one long-lived local where the target has the saved
  register, and write `&pool[i]` at each short use (`musyx_synth` `tickAllAudioChannels`).
- **gcc 2.7.2 sched1 breaks priority ties by insn order.** When a loop's loads come before the index `xor` where the
  target has them after, move the pointer advance into the `for` increment after `x++`
  (`for (...; x++, src += 2)`; `texture_loader`: 28 -> 0).
- **`px | (px != k)` is folded into a branch**; a separate int flag variable keeps the `sltu`. `dst[i << 1]` puts the
  base first in the `addu`, `dst[i * 2]` the index (`texture_loader`).
- **In gcc 2.7.2, two in_struct accesses always conflict.** A load that sched1 sinks to the end of its block can be
  held above in_struct stores (display-list `Gfx` words) by reading it through a one-field struct view in a
  `static inline` (`display_list_builder` `emitFrameRdpInitDl`, where `do { } while (0)` could not).
- **A constant call argument after a long store-only block** (`li a0,16`) can be hoisted by sched1 to the top of the
  block, which takes `a0` out of allocation for the whole block and shifts every register by one. A
  `do { } while (0);` barrier near the end keeps it at the call (`hangar_scene`: 1290 -> 23).
- **Check float literals by their hex.** `57.295776f` (0x42652EE0) and `57.29578f` are different constants
  (`player_craft_physics`).
- **A block-local base pointer** (`struct T *base = gTable; p = &base[idx];`) loads the base before the index, where
  `&gTable[idx]` does the reverse (`hud_targeting`).
- **A replacement for an `__asm__` barrier**: an extra reference that raises a pseudo's allocation priority, such as
  `case 0x32: if (flag) subtype = 0xFFFF; break;` next to `default` (`dat_file_loading`). Find it with `-dg`/`-dl` dumps.
- **Halfword stores differ only by `li 0xffXX` versus `li -N`**: the field's signedness is wrong. Make the field
  `s16` and cast the reads the target does with `lhu` back to `(u16)`, rather than casting at the stores (`menu_screens`).
- **A constant shared by several products** in one branch: a literal at each use (CSE'd into one load) schedules
  after the first operand load, while a named local (`k = 0.35f`) loads first. That can decide whether two arms
  cross-jump as in the target (`hud_targeting`).
- **A clamp with a temporary and `mov.s` pairs** is a nested ternary: `s = (s < lo) ? lo : (s > hi) ? hi : s;`.
- **Float literals land in `.rodata` in final instruction order**, so constants hoisted out of a loop come first.
  The score does not compare the values behind a relocation, and the `.rodata` PROBLEM line shows only the first
  difference: a draft with two literals in swapped slots can look closer than it is. For drafts with many float
  literals, compare the `.rodata` bytes against `build/ref` (the cutscene_player score-58 draft had 0.8/8.0 and 3.0/0.02
  swapped unseen; a search that adds 20 points per wrong `.rodata` word found the right statement orders).
- **A hole in the frame before a local** can be an oversized local array (`f32 pts[3][3]` with two points used, in
  `hud_targeting`); comment it. A hole between an inline's slot and the address-taken scalars (which go last) is filled by a
  braced block holding an unused array after the inline call; a function-level array lands before the inline's slot
  (`player_craft_physics`).
- **Garbage words in rodata alignment padding** after the file's last literal go in a `.word` `__asm__` block at the
  end of the file, as in `grid_cell_mesh`, `font_and_player_anim` and `guided_effect_npcs`. This is the only `__asm__` data allowed, and never to dodge a
  relocation.

**Diffs that are not your code.**
- **Only relocation differences left** (code identical, `%hi`/`%lo` unpaired in the target `.s`): that is a splat
  problem. List the exact `reloc_addrs.txt` lines in your report, in the shape
  `rom:0x655D4 reloc:MIPS_HI16 symbol:strGnrcStuff`, and leave a draft. The orchestrator adds them, re-splits and
  enables the draft (`dat_npc_setup`: 39 lines, `cutscene_player`: 17 lines, then exact matches). The same goes for a target that
  names `sym+0x14` as its own label (`D_main_bss_801375EC` instead of `D_main_bss_801375D8 + 0x14`). A symbol size
  in `symbol_files` does not fold such a label; propose `addend:` reloc lines instead (`dat_file_loading`). `menu_screens`'s
  `menuSubtype02Handler` needed 9 `MIPS_LO16` lines.
- **A `D_*` label inside your function** (`alabel` in the target `.s`; `check_func.py` reports it MISSING and splits
  the function there): something elsewhere computes that address. Scan the ROM for `lui`/`addiu` or `lui`/`lw`
  pairs that produce it. In `scripted_actor_effects` it was padding words in another file's `fake_func`. Score your draft with a
  wrapper that merges the label back, and report the address. The orchestrator ignores it with
  `// ignore:true segment:<overlay>` in `ignored_symbols.txt`.
- **A caller masks a return value** (`andi 0xFF` after the call) that the definition returns as `s32`: the original
  caller saw a `u8` return. Use a commented `(u8)` cast at the call.
- **Caller and definition disagree on a parameter type** (the caller passes `-1` unmasked into a `u16` parameter):
  the original callers saw a different prototype. Use a commented local declaration in your file and report it.
  Do not change the definition; that broke `npc_cues_emitters`.

**Housekeeping.** Never run Python on the Windows side; in waves 7 to 10, one or two workers per wave still
slipped. Keep every scratch file in your own `~/rs64_work/<dir>/`: the session scratchpad is shared by all workers,
and they overwrite each other's `chk.sh` there. When you finish, kill any background `until ...; sleep` loops or
permuter runs you started. Three were left running in wave 6.

## Original-game bugs (owner decision 2026-12-01)

The original game has bugs the compiled code shows: a variable read before it is set, a check that is missing, a
read one entry past a table. A draft that "fixes" one never matches, so **write the C so it behaves like the
target**, and mark it with `// original game bug, kept to match: <what>`. Rules:

- Only behaviour you can point to in the target assembly. Read the `.s` first and say which instructions show it.
- Remove the fix instead of adding code: an unset local stays unset (`f32 total;`, not `= 0.0f`), a missing check
  stays missing, a value the target never stores is not stored.
- Not allowed: reading an unset variable only because it moves registers (the permuter does this; reject it unless
  the target shows the same read), inline assembly, `__asm__` aliases.
- Check the target stores too. `spawnInheritedNpcVariantB` also left `msg.unk08` unset, which showed only as one
  instruction too many.
- Add the function to `docs/code_audit/ISSUES.md` section 4 as reproduced, with the comment's wording.

## Register allocation

**When a high-priority pseudo takes the saved register the target gives a lower-priority one, change the conflicts,
not the order.** A value that lives only inside basic block 0 (a call does not end a block in gcc 2.8.1) but across a
call is allocated by local-alloc first, into a call-saved register, which then hard-conflicts with everything live
across that call. Copying a parameter into a working local straight after the first call (`str = arg3;` after
`x = invokeMenuOverlayHeaderCallback(0);`) is the natural C shape; a copy at the top of the function is just
coalesced (`measurePlayerSlotTextLayout`, main/font_and_player_anim, wave 17: 37 -> 0 after two passes tried to flip priorities).
Two more conflict levers (`processGridCellByDistance`, main/grid_cell_cache, wave 20, after about 450 priority-only compiles
in wave 17): a variable that plays two roles inherits the first role's hard-register preference (an offset `ofs`
later reused for an address put the address in a2), and a dead store behind a NULL check on a value keeps that value
live past another pseudo's birth without emitting code, so the other pseudo moves out of its register.
A constant register set exactly once gets a `REG_EQUIV` note in local-alloc's `update_equiv_regs`, which **doubles
its `REG_LIVE_LENGTH`** in `.lreg` (13 insns shows as 26), halving its priority. A second set removes the doubling,
but cse deletes a redundant set on any path it can see, and flow deletes a dead one before counting sets
(`despawnCutsceneNpcSlot`, cutscene_player, wave 20: still at score 8, see that report).

**A store in each arm of a nested if is free weight.** When a loop index has to outrank another pseudo (its
`i * size` offset, say), write a best-candidate update as nested ifs with one `best = i` per arm:
`if (best != -1) { if (a[i] != a[best]) { if (a[i] < a[best]) best = i; } else if (b[i] < b[best]) best = i; } else best = i;`.
jump2 merges the identical arms after register allocation, so the extra references cost no code. This is the shape
of the original library source, and it replaced 18 levels of `do { } while (0)` weights (`allocateSynthVoice`,
main/musyx_synth, MusyX phase 1, 2026-12-04). A related sign: `bne a,b,L` with `sltu` in its delay slot and `L: beqz` can
be two merged `if (x < y) best = i;` tails, not a value-returning compare inline. Before guessing weights, work out
`floor_log2(refs) * refs / length` from the `.lreg` "used N times across M insns" lines. Also, one struct-array view
over parallel per-field globals is a dead end: loop strength reduction turns the shared base into a pointer
(164 against 20).

**Check a reference source's fingerprints in the target before writing its shape.** Look at:
- where the jump table's out-of-range entries point;
- the bounds check's delay slot;
- which registers are saved;
- whether calls to ops that always return 0 still feed `v0` into the result.

For tickAudioChannel these settled both MusyX leads before any C was written (MusyX phase 2). A later version of a
library guides structure only: MusyX's `void` ops and its 32-step guard came after this game's version. In gcc
2.7.2, `find_cross_jump` skips every NOTE and CODE_LABEL as it walks back from the target label. So labels, loop
notes and an empty `do { } while (0)` cannot stop cross-jumping at a fall-through. Only a real USE or CLOBBER insn,
or an insn that differs, can.

**For library code, read the library first.** The MusyX audio code (main/musyx_synth, song_sequencer, 8F970) has a decompiled
GameCube counterpart at WSL `~/rs64_work/musyx_ref` (AxioDL/musyx, CC0). Read it for control flow and shapes; write
our own C; see `docs/depth_pass/MUSYX_PLAN.md`.

What decides which pseudo-register gets which hard register in these compilers (gcc 2.7.2 / 2.8.1 global
allocation): pseudos are allocated in priority order, and priority grows with the number of references and shrinks
with the length of the live range; ties go to the pseudo created first. So to swap two registers, change one of
those three things for one of the two values:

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

## Scheduling

The scheduler orders instructions inside a basic block by dependency depth, and breaks ties by original order. So:

- Reorder independent C statements (stores into a struct, argument evaluation, initialisers) to change the
  tie-break. Write stores in the order the target has them.
- A load that the target does early: read it into a local at the top of the block. A load the target does late:
  use the expression in place instead of a local.
- A block boundary stops movement. Wrapping a few statements in `do { ... } while (0);` has been the fix several
  times, as has moving a statement into or out of an `if`.
- A reload of a spilled **parameter** that the target schedules above a preceding store (where yours stays after
  it, often leaving a `nop` before a branch): declare the parameter `const` in the definition. Its stack home becomes
  `RTX_UNCHANGING_P` and sched2 drops the store->load dependences. Check the `.sched2` dump for `insn_list`
  dependences from the reload on the stores first (`load_level_hmp`, main/terrain_grid_raster: 5 -> 0). Only for a parameter the
  function never assigns.
- One local in several roles can give a whole s-register layout at once: in `load_level_hmp` merging three pairs of
  short-lived values into one variable each took the score from 153 to 9.
- **sched1 keeps the leading run of parameter copies in order only up to the first NOTE.** A parameter that combine
  merges into a cast local (`T *p = (T *)param;`) leaves a NOTE, and every later parameter copy is then scheduled.
  Type the parameter directly (`submitSceneNodeRender`, main/display_list_builder).
- A store followed by an independent load that the target keeps in source order (sched1 would hoist the load into
  a latency gap): one scratch variable, `t = G; p->a = t; t = p->b;`. The second set is anti-dependent on the store,
  and local-alloc gives both the same register, as in the target (display_list_builder).
- A loop note inside an inline body is a sched2 barrier as well as a sched1 one, but the loop weight doubles the refs
  of what is inside it, which can flip local-alloc's FP register choices (display_list_builder).
- **gcc 2.8.1 jump.c turns `if (c) x = a; else x = b;` into `x = b; if (c) x = a;`** whenever `b` is a REG, SUBREG
  or constant (`const_double` too). Reading `b` from memory blocks only the first jump pass; the pass after cse still
  converts it. **The fix: a dead store as a second set in the arm** (`r = 1.0f; t = 1.0f;` with `t = r;` after the
  if/else). With two sets jump.c leaves the if/else alone, and flow deletes the dead store afterwards
  (`runModelViewerLoop`, model_viewer, wave 17, after about 40 clamp forms failed).
- A target `move sN,zero` that is dead at the hard-register level comes from a zero pseudo kept live by a dead clamp
  (`i = 0;` then later `if (i > n) i = n;` on a variable reset before its next read): flow deletes the clamp's set but
  keeps its branch until jump2. Put the clamp after a call if the zero must land in a saved register
  (`buildModelViewerTextPage`, model_viewer, wave 17; mark both `TODO(revisit)`).
- A float that sched1 should place late (`mov.s $f20,$f0` after an argument move): if the variable is assigned many
  times in the function it never gets sched1's birthing boost. A block-local set once does
  (`updateHangarBayScene` case 4, menu_overlay/hangar_scene).
- When an early value ends up late, look at its register first: sched2 cannot lift a value in `v0`, so the
  difference is already in sched1's order and local-alloc.
- cse2 rewrites `R1 = expr; R2 = R1` into `R2 = expr` whenever R2 lives longer, which removes a target
  `addiu v1; move a0,v1` pair (`hangarInitialize`, hangar_scene: about 30 loop forms did not get past it).
- A `beq` with a fall-through instruction in its delay slot, where yours has `beql`, can mean that instruction
  (`k = 0`) was written before the `if`. Otherwise reorg sees a branch to a label followed by the loop's VTOP note
  and predicts it taken (`loadSkyHorizonHob`, main/sky_and_walker_effects).
- The order of the biv increments in a `for` (`j++, nquads++`) decides which giv inits come first, and can remove
  an `sllv` shift-by-register (sky_and_walker_effects).
- A `li t5,24; move v0,t5; sw; ori; sw` sequence is reload_cse rewriting a `flags |= 0x80` load, not a fold. When
  gcc 2.8.1's flow deletes a store because the same address is written again later, a store to another field in
  between keeps it (sky_and_walker_effects: a store-order sweep took the draft from 101 to 1).
- reload_cse forgets register values only at a CODE_LABEL, not at a jump. If the target has `move sN,zero` where yours
  has `move sN,sM` (a copy of another register holding 0), a label must sit between the two constant sets. A dead
  clamp on a variable that is reassigned before its next use puts one there: flow deletes the set, and jump2 deletes
  the empty branch only after reload_cse and sched2 have run. sched2 sees the clamp's compare, so the test matters:
  an `slti` compare (`< 10`) left the schedule alone, a sign test (`< 0`) moved a move one slot (`loadSkyHorizonHob`,
  wave 17; mark it `TODO(revisit)`).
- **An empty `do { } while (0);` is a sched1/sched2 barrier that weights nothing**: its loop notes attach to the next
  insn, so a constant load after it cannot move into an earlier load's latency slot, and with no body no refs are
  weighted (a body inside the loop doubles its refs and can swap registers). Comment it as a compiled-out debug macro
  (`submitSceneNodeRender`, main/display_list_builder, wave 17). In the SN gcc 2.7.2 build jump2 runs after sched2 (`-dJR` dumps), so
  a dead branch is also a sched2 barrier there, but it turns the values around it into global pseudos.
- loop.c `force_movables` hoists an unwanted insn when it is the last use of a moved register. Change which
  statement uses that register last and the hoist stops (`updateMultiNodeAudioListeners`, main/effect_objects).
- Giv reduction order follows the last occurrence of each giv group, in reverse body order. It decides the stack
  slots of spilled givs and the order of the loop-end increments. `move_movables` lowers its threshold by 3 after
  each insn it moves (effect_objects).
- To keep a `P = &D[i]; move a0,P` copy in a list-init loop, give the address a second use as a giv init
  (`cam->prev = &D[i - 1]`) and write the field stores in index form (`D[i].unkN = 0`), not through the pointer.
  Neither change alone does it (`hangarInitialize`, menu_overlay/hangar_scene, wave 17, after the sibling light-list loop
  in craft_select_menus).
- A dead store guarded by a branch on register P adds weighted refs to P without adding code: jump1 keeps the store
  if the variable is used elsewhere, flow deletes it (the variable is reassigned before any read), and jump2 deletes
  the empty branch after sched2. At the loop top, before the first call, it leaves the schedule alone. It is the legal
  shape of a fork `__asm__("" :: "r"(x))` use barrier, but the test must read like real code: an always-false NULL
  check is owner-approved (2026-12-03, `setNewAndPreviousButtonsPressed`, main/controller_input, wave 17); `(s32)self == 2` was
  rejected.
- In gcc 2.8.1 sched1, stores of equal priority keep source order and a mul into a set-once pseudo is placed as late
  as its latency allows. A target that keeps a stored value live past a later `mul.s` of it (a fresh FPR for the
  product) has the store statement late in the source, not early (cutscene_player, wave 17). Loads, negs, muls and `li`s are
  register births that drop in right before their first consumer, so the load still lands in the block head. Read the
  `-dS` ready-list trace (`ready list at T-n`) to see it (wave 18 took cases 2/4/5 of `spawnNpcBurstAlongSegment` from
  28 diff lines to 0 by statement order alone).
- Constant loads in a block of stores drift up past consecutive stores (each cycle they wait out the load latency
  while another store is placed) and stop at the next birth insn. That decides which literals land in the block
  head, their FPRs and their `.rodata` order. sched2 then lifts each float-constant load to the block top as far as
  its register allows, so float-literal and `.rodata` order come from register allocation, which comes from where
  sched1 dropped each load: put an integer statement (a `li` birth) between two stores to stop a constant there. A
  read-modify-write (`x |= k`) between two stores keeps v0/v1 busy and moves a constant into another register.
  Once field order pins most of a store block, enumerate the leftover statement orders (720 orders, then a
  best-first sweep, matched case 6 of `spawnNpcBurstAlongSegment`, cutscene_player, wave 19).
- In a function with many switch cases, score each case's address range separately and search one case at a time
  from the combined best; a whole-function score hides which case a move helped. A statement a search keeps at the
  wrong spot: try it at every position (about 30 compiles) before a longer search (`spawnNpcBurstAlongSegment`,
  cutscene_player, wave 17: case 1 went from 4 diff lines to 0 this way).
- When two register births tie in sched1, the one later in the source goes later. To move a global's `lui` after
  another birth, take the global's address in a pointer local at the top of the function and read through it later:
  plain C with no dead code (`spawnRandomBurstNpc`, main/npc_spawn_groups, wave 17).
- sched1 gives a pseudo that is set once the "birthing" priority 0x7f000001; split constants (`lui`) never get it.
  So a loaded value that must come after a `lui` needs a variable that is set twice (`tickAudioChannel`, main/musyx_synth).
- jump2 cross-jumps fall-through code down to a single insn, and USE/CLOBBER insns are invisible to it. A block the
  target keeps last and unmerged needs an insn jump2 cannot see; an asm barrier proves it but is not allowed, and no
  legal C form has been found yet (musyx_synth report).
- What goes into a branch delay slot is whatever the compiler could move from just above the branch (or from the
  target block). Changing which statement is last before the `if`, or the `if`/`else` orientation, changes it.
- Float constants: the order of literal loads follows the order in which the expressions are evaluated, and the
  literals appear in `.rodata` in that order too. A hoisted literal (loaded once before a loop or before several
  uses) usually means a named local such as `f32 half = 0.5f;` or, as one worker found, a `do {} while (0)` block.
- Target reloads a global after a store where yours keeps it in a register: the compiler thought the store might
  alias it. Make it so: access one of them through a pointer or struct of a different shape (in gcc 2.7.2 files a
  struct view cast at the use, `((struct { u8 v; } *)&D_x)->v`, sets MEM_IN_STRUCT exactly as the old
  `__asm__("D_x")` alias did; aliases are no longer allowed). If the target reloads it every time and the data really
  is shared with an interrupt or another thread, declare it `volatile` in its one declaration.
- Target keeps a value in a register where yours reloads: use a local.
- Target loads a field twice where yours reuses the first load: read the field at each use instead of caching it in
  a local; a store to a global in between makes gcc reload it (loadPlayerStartPosition,
  mission_overlay/player_craft_physics: no volatile needed). When the value was just stored, CSE forwards the store
  into the next load; write the store in each arm of an if/else instead, which flushes CSE at the join
  (updateSplineCraftTransform, same file).
- Target has `sw zero` where yours stores 0.0f through a hoisted register: inside an inline helper, write
  `if (c) return a; return -a;` instead of `a = -a; return a;` (mission_overlay/npc_train_car).
- A misplaced `abs.s` (moved into a delay slot, or with a loop's `i++` scheduled across it): use the `fabsfAsm`
  helper from the breadth brief.
- A computation after a `switch` join that is tied to the wrong register or misordered (a conversion or division
  that the target does once at the join): write it in **every** arm instead (`case 0: r = x / 100.0f; break;`). The
  variable then lives in several blocks, so local-alloc stops tying it, and cross-jumping merges the identical arm
  tails back into one copy at the join (`tickProgressChannel`, mission_overlay/npc_actor_helpers, after three permuter passes
  failed).
  The same works for a read-modify-write the target splits at a join (`w1 |= ...` after an if/else, with w1 loaded
  before the operand): write the update in both arms (`heapFreeListDequeue`, main/display_list_builder).
- The `struct`-typed `__asm__` alias for gcc 2.7.2 `MEM_IN_STRUCT` ordering is not allowed any more; a cast does the
  same job with no alias: `((struct { u8 v; } *)&G)->v += x;` (main/display_list_builder).
- The target reads a global field at its own constant address (`lui`/`%lo(sym+N)`) where yours goes through a
  register that CSE shares: move those accesses into a `static inline` helper. Inside the inline the address stays
  constant (`emitFaceDLCommands`, main/display_list_builder).
- gcc 2.7.2 does not CSE symbol addresses inside an inlined `static inline` body. If the target loads the same
  address with a fresh `lui` at two call sites, those calls were inside an inline helper (`initVideoSubsystem`,
  main/video_scheduler: 173 -> 67; `initHeapLock` in main/main_heap is the same case).
- `a = b = c ? x : 0;` stores into `b` in each arm, then reloads `b` and stores it to both (main/video_scheduler).
- Thread stack tops are `stack + sizeof(stack)` on their own stack symbol, not an offset from the thread struct.
- A struct field passed as an `f32` argument to a `static inline` helper is hoisted (`lwc1` early, then `mfc1`). If the
  target does `lw aN, off(sK)` right at the call, read the field inside the inline instead (`npcRadarDishUpdate`,
  mission_overlay/npc_radar_dish).
- A `u8` switch on a state that the target tests with `slti v,v,2` / `bnez` needs an explicit `case 0: break;`.
- A `u8` call result kept for later that takes an extra `move sN, v0`: declare the local `s32` if it is only stored
  back into a `u8` field.
- gcc 2.7.2 reload picks spill registers round-robin. Duplicated tails (`if (x) {...} break;` in each case) that jump2
  merges after reload still advance the rotation, so they can fix a t1/t2 swap that a shared `goto` tail causes
  (`loadTextureTile`, main/texture_loader).
- Extra casts that combine later removes (`(u8)x` arguments) can push one loop past loop.c's cost threshold, so an
  invariant stays unhoisted in that loop only. The `-dL` dump says "not desirable"; pad the loop with volatile reads to
  measure how far it is from the threshold (same function).
- A min-clamp whose constant the target reloads from its own rodata entry: write
  `if (!(ABSDIFF(a,b) > c)) step = ABSDIFF(a,b) * 0.5f; else step = c;` with no assignment in the condition. Fold then
  splits the compare into two jumps and CSE's follow-jumps cannot reuse the constant; any form that assigns inside the
  condition reuses it through `mov.s` and shifts the rodata (about 150 points per entry). Diagnose with
  `--cflags=-fno-cse-follow-jumps` (`updateHangarBayScene`, menu_overlay/hangar_scene).
- Entry spill order (gcc 2.7.2): sched1 leaves only the leading run of `pseudo <- hard reg` parameter copies in place.
  If combine merges one of them (`T *p = (T *)param;`), the deleted-insn note ends the run and later copies get
  scheduled. Taking the parameter as another pointer type and copying it to a cast local moves the entry stores
  (`submitSceneNodeRender`, main/display_list_builder).
- Address-taken `u8` out-params: scalars and a `u8 st[4]` array give the same frame, but array reads are in_struct
  and schedule differently.
- `do { } while (0)` around a small if/else raises the global-alloc priority of what it assigns (loop-depth weight),
  which can decide which pseudo is spilled. Giants often share one local across roles (clamp result and loop
  counter); read the target's register reuse before declaring separate variables.
- The permuter's base score can be far off for an `-O3` gcc 2.7.2 giant (53005 against check_func's 5); compare
  the two before trusting a run.
- A constant set (`a = 0.4f;`) scheduled before a call's argument loads when the target has it after: move the
  assignment below the call statement. Next to the call it ties with the `$f12`/`$f14` loads, and the insn with the
  higher luid (later in the source) wins. In `.sched` the loser shows `insn N has a greater potential hazard`
  (`tickCutsceneObject`, mission_overlay/player_craft_physics, matched from the dump after the permuter and a list of edits
  failed).
- A load into a pseudo that is set exactly once gets sched1's "register birth" priority (`7f000001` in the `-dS`
  ready list) and wins ties it should lose, such as against a `lui aN` argument constant. Give the load a destination
  set twice: reuse an int local that held an earlier value in the same hard register, and pass it into the inline as a
  parameter. The second set must survive combine (`x = a; x *= k;` in one expression does not count)
  (`composeEffectObjectTransformMatrix`, mission_overlay/player_snow_speeder).
- **Read the `.sched` dump first for a one-pair scheduling diff.** On 2026-12-03 two giant drafts that the permuter
  and long edit lists had not moved (`tickCutsceneObject` 4, `composeEffectObjectTransformMatrix` 2) each matched in
  about four minutes from the dump.
- An unused block-scoped computation in a fork port (`{ f32 x = G; if (x < m) x = m; }`) can decide the match through
  its block boundary even though gcc deletes it. Test removing it before cleaning it out; if it has to stay, keep it
  with a comment (`runScriptedCraftCinematicEvent`, menu_overlay/craft_select_menus: 2 with it, 9 without).
- gcc 2.7 CSE forgets every varying-address load (`p->field`) at **any** memory store, even to an unrelated
  global. So when the target reloads the same field several times, count the reloads: each one marks a statement
  boundary with a store in between. sched1 still hoists those loads above scalar stores (`setupCameraMatrices`,
  main/display_list_builder).
- gcc 2.7 `preexpand_calls` evaluates inline calls in an expression before the rest of it. A `static inline`
  in_struct view therefore loads earlier than a plain global in the same statement; use the view where the load
  must stay after a store, and a plain read where it is late only because of expression order (same function).
- Missing frame bytes after address-taken scalars: an unused array local inside an inner block. A function-level
  array is allocated before the scalars and shifts their offsets (same function).
- **An if/else with identical arms** is a block boundary that leaves no code (jump2 cross-jumps it after reload),
  while cse, flow and local-alloc still see the split. Uses: keep a copy that cse would merge (the target loads into
  an argument register and copies to a saved register before a call), or make a pseudo span blocks so global-alloc
  rather than local-alloc assigns it. Test with `>`/`<` on a register that is live anyway, not `==`/`!=`: cse
  substitutes the constant in one arm and the arms stop being identical. Comment it as a no-op branch
  (`npcSpawnInitTimedEffect`, main/textured_effect_npcs).
- `fabsfAsm` is a full scheduling barrier for registers too. Anything the target has above the `abs.s` must come
  before the call in the source (`spawnWorldDevastatorVacuumDebris`, same file).
- When only store order is left, a script that compiles every plausible order settles it fast (120 orders in about
  1.5 minutes, same function).
- sched1 tie-break order (2.8.1 `sched.c`): priority, then dependence on the last scheduled insn (independent beats
  anti/output beats true), then the later luid. A `do { } while (0)` **inside** a `static inline` keeps its loop notes
  after inlining and makes the first insn of its body a full barrier; the same wrapper in the caller does not
  (mission_overlay/npc_at_st report, depth pass 3).
- Combine folds a parameter's copy from its incoming register into its only use unless the value is used twice,
  crosses a block, or the incoming register is set in between. Stack arguments are stored before register arguments
  are loaded. The `.sched` dumps have CRLF line endings.
- The target reloads a loop-invariant `u16` spill with `lhu` at every use inside a loop: make the sum's destination
  `s16`, which stops loop.c hoisting the `zero_extend` (`drawSubtitleText`, main/display_list_builder; the `-dL` dump prints
  "moved to" lines for hoisted insns).
- An unsigned float-to-int conversion copied into a saved register (`mfc1`/`or`, then `move sN` in both arms): a
  `static inline` that returns the converted value. In `drawSubtitleText` this also fixed the whole s-register map.
- Spill slots follow pseudo creation order: declare locals in the order of the target's slots.
- `d = c ? a : 0;` and `d = 0; if (c) d = a;` give local-alloc different v0/v1 choices; try both when two
  temporaries are swapped. A clamp with a temporary (`li v1,31` in the delay slot, then moves) is
  `n = (n > 0x1F) ? 0x1F : n;`; the `(n < 0x20) ? n : 0x1F` form gives `beqzl` with no temporary.
- The permuter is unusable on the display_list_builder giants (base scores 32140 and 53005 against check_func's 6 and 5).
- An inline `copy(dst, src)` helper evaluates the destination address before the source index; a plain
  `*a = *b` whose index came from an earlier statement loads the index first (`updateHangarBayScene`,
  menu_overlay/hangar_scene: 28 -> 13).
- A store order found by moving one statement at a time can stall at a small score, because each single move also
  changes register allocation (sched1 runs before local-alloc). Restart from the struct's natural field order, or a
  matched sibling's order (`distanceAndDopplerNpcHelper`, main/explosion_effects: stuck at 2 through two permuter passes,
  matched on the first compile in field order).
- gcc 2.8.1 measures live lengths after sched1, so reordering independent stores can flip a near-tie in
  global-alloc priority with no other change in the code. When two pseudos' priorities are within about 1%,
  enumerate the store orders in the block (`setupWalkerSpriteTileQuad`, main/sky_and_walker_effects).
- `idx = f + off; ... use(idx)` gets folded by combine; reassigning `f` in between keeps `idx` alive in its own
  saved register. A spill slot or saved register shared in the target means one C variable with several roles:
  merging variables took `loadSkyHorizonHob` from 343 to 132.
- Limits of the identical-arms trick (mission_overlay/npc_at_pt report, 2026-12-03): cse treats the fall-through arm
  and the labelled arm differently; reload_cse can drop a reload in one arm only; a constant used after the join is
  emitted to `.rodata` again unless held in a variable; an arm of a single copy is hoisted by jump1. A "load into v0,
  `move s0,v0`" target needs the source still live after the copy at allocation time, or local-alloc ties the two
  (`combine_regs`) and global-alloc's copy preference gives them one register. Global priority is
  `floor_log2(refs) * refs / live_length` with flow's ref counts. cse2 ignores loop notes, so `do { } while (0)`
  splits blocks for cse1 only.
- The target strength-reduces an address with a pointer decrement, and `.loop` says the giv is "not worth while,
  0 vs 4": write the loop counting **up**. loop.c reverses it, and the givs of a reversed biv are always reduced
  (`loadLevelTextureCache`, main/grid_cell_cache, after two permuter passes).
- A missing `move t1,a1` around an early-return check: compute the value into one variable before the branch and
  copy it into another after it; combine cannot merge across the block (`processGridCellByDistance`, same file).
  When the target keeps one C value in different registers in different regions, use one variable per region.
- **Work out global-alloc order by hand from `.lreg`**: it prints "Register N used R times across L insns";
  priority is `floor_log2(R) * R / L` with refs weighted by loop depth. Merging two variables whose lives never
  overlap adds their refs, splitting a shared one drops it, and plain copies add nothing (they are deleted first).
  A small scripted sweep over split/merge choices found steps that hand edits missed (`renderLitMeshFaceGroup`,
  main/display_list_builder: 279 -> 4).
- Target `move sN,vX` then `ori sN,vX,2`, yours an in-place `ori sN,sN,2`: jump.c turns `if (c) m = lo|2; else m =
  lo;` into `m = lo; if (c) m = lo|2;` and CSE makes `m` canonical when it outlives `lo`. Give `lo` a reference after
  `m`'s last use (same function).
- gcc 2.7.2 sets v0 directly for `return 0;`/`return 1;` but sends a returned expression through a pseudo. To keep
  v0 = 0 live from the first test, write `if (a && b && c) return 1; return 0;` (`isAudioFaderRampActive`,
  main/musyx_synth).
- Nesting `do { } while (0)` many levels deep to inflate flow's loop-depth weights is **not an approved trick** (owner
  decision pending since 2026-12-03, `allocateSynthVoice` in main/musyx_synth). One or two levels as a block boundary are
  fine; do not stack them as a weight.
- **Dead code that compiles to nothing** (owner decision, 2026-12-03). Approved when it reads like code a programmer
  could have left behind: unused counters (`shield_ripple_npcs`), dead clamps into an unread variable (`npc_at_st`), and identical-arms
  no-op branches with a real-looking test, compound ones included (`song_slots_cues`). Comment what it steers and put
  `// TODO(revisit): owner-approved dead-code trick (2026-12-03); ...` above it. **Rejected** (owner, 2026-12-03): a
  test with no meaning, chosen only for its register effect (`(s32)self == 2` in `npc_slots`), and an accumulator nobody
  reads (`deadSum` in `main_game_loop`). Both functions went back to drafts; never commit a match that depends on either.
- The default-case cross-jump in `tickAudioChannel` (a separate `done = 0` block that jump2 always merges) survived
  every C form tried; treat it as a dead end.
- loop.c puts hoisted invariants at the end of the preheader: a user-written init there comes before them, a giv init
  after them. If the target's walker init follows the hoisted `lui`/`li`, the walker was a giv (an indexed array),
  not a user pointer (`dispatchOverlaySetupByParentAssetName`, main/resource_tracking).
- loop.c hoists a movable only if `threshold * savings * lifetime >= insn_count`; for a constant-1 movable that is
  about 600 "real insns" (printed in `.loop`). When the target rematerializes a constant (`li tN,1`) instead of
  hoisting it, the loop must be over that size; switching single uses between a local and the full expression is a
  fine knob, best enumerated by script (`updateMultiNodeAudioListeners`, main/effect_objects: 555 -> 18).
- Two saved-register pseudos swapped by a near-tie (1704 vs 1696): spell one use through another variable that
  holds the same value (`p->inner.x` for `pl->x`) to drop one ref (same file). Script the priority computation
  from `.lreg`/`.greg`.
- Never `pkill -f <pattern>` inside `wsl bash -c "..."`: the pattern matches that bash itself. Kill by PID.
- **One C variable, several roles**, again: a loop index reused as a later snapshot, centroid sums reused as
  accumulators, dx/dy/dz reused as a factor. This took `computeNpcGroupCentroidAndCull` (main/npc_spawn_groups) from 157 to 5.
  A `u16` the target re-masks with `andi 0xffff` although it already fits is probably shared with a loop counter.
- A dead-looking `npc = NULL` plus a constant field store in a caller's tail can be an inlined call to a matched
  helper (`assignNpcTargetAndPosition(..., NULL, 0.0f)` in `spawnRandomBurstNpc`). Look for one first.
- `if (p != NULL) for (i = 0; p[i] != NULL; i++)` with no separate `p[0]` test puts `i = 0` in the `beqz` delay slot.
- Reload's spill stores are a dependence barrier for every later load in sched2; when two values tie for
  global-alloc priority, declaration order picks which one is spilled.
- An accumulator written `x = a*10; x += ...` makes the first set a register birth in sched1, which changes the
  pre-schedule order and so local-alloc. Writing the first set as the full expression (`((v << 2) + v) << 1`) makes
  it non-birthing (`buildDebrisMeshFromCells`, menu_overlay/jfif_handling: 88 -> 25 with no other change).
- Local-alloc can be simulated exactly: quantity priority `floor_log2(refs) * refs / (death - birth)` in half-insn
  indices, operands tied only when they die directly (not through MEM), registers taken in `REG_ALLOC_ORDER`.
  Simulator and hill-climbing scripts: `~/rs64_work/depth_jfif/` (`lsim2.py`, `climb.py`, `try.py`).
- A loop just under loop.c's hoisting threshold: an extra `{ u8 t = load; y = t; }` adds RTL without changing the
  output and stops an unwanted hoist (same file).
- jump2 cross-jumping first compares the insns before each `j L` with the code that falls into L, and one matching
  insn is enough. So arms that all end in the same insn (`x += k * c;` in each arm) merge only that last insn. Write a
  temporary per arm and one shared update after the join (`s = k * c;` ... `x += s;`); the arms then pair up through
  the jump-to-jump check (`playerFalconMainUpdate`, mission_overlay/player_falcon, from the fork's macro form after two
  permuter runs failed).
- Check that the file's sqrt/abs helper is the standard volatile `sqrtfAsm`/`fabsfAsm` before blaming the scheduler.
  The non-volatile `sqrtfAsmMovable` (approved 2026-12-04, see the breadth brief) is no barrier; a target with a loop init or `i++` right after the `sqrt.s`
  wants the volatile one, and then any address computation the target mixes in before the sqrt comes before the call
  in the source (`emitGridCellTileStripDiagonal`, main/grid_cell_mesh).
- loop.c strength-reduces a biv's givs starting with the one that comes **last** in the body (the list is built by
  prepending); the first one reduced gets the lower pseudo and its init first in the preheader. A second counter
  for one array (`for (i = 0, j = 0; ...; i++, j++)`) moves that array's givs to another biv and flips the order;
  the extra biv is eliminated (`setNewAndPreviousButtonsPressed`, main/controller_input: 13 -> 6).
- A spare frame local of unknown origin may be an inlined helper's local; an unused array in a `static inline` gives
  the same frame bytes as one in the caller.
- Two conversions of one value that cse merged (the target truncates twice): put the copy in a no-op if/else with
  identical arms (`if (n > 0) frac = x; else frac = x;`) and the conversion after the join. A `do { } while (0)` does
  not stop cse1 here. This is the legal form of the fork's `register ... asm("$f0")` + `asm("" : "+f"(y))` barrier
  (`renderRadarSweep`, mission_overlay/radar_display, after three seeded permuter passes).
- cse makes the register with the later last use canonical (`make_regs_eqv`), so a conversion written right after
  `copy = x;` reads the copy.
- A pointer copy `rec = item;` that cse keeps deleting (the target has a separate `move a3,s0`): put it in both arms
  of a no-op if/else with at least **two** sets per arm, since jump1 hoists single-set arms. This is the legal form of
  the fork's `__asm__("" : "+r"(x))` barrier (`dealDamagetoDatItem`, mission_overlay/objective_tracking, after three seeded
  permuter passes).
- `j` + `move v0,sN` at the end, where an early `return x;` would load v0 directly: use if/else and one shared
  `return result;`. `*p -= d; result = *p;` gives `subu v0` + `move sN,v0`; `result = *p - d; *p = result;` puts the
  `subu` straight into sN.
- **Before chasing an FPR or float-constant difference in a block that fills a struct, put every store in field
  order.** One integer store out of order early in the block changed the order of all the float constant loads,
  their registers and their `.rodata` order (`spawnAtAtFootstepDustBurst`, mission_overlay/npc_at_at: two permuter
  passes and ten hand variants had moved only the constants). **And check the build-check fork before working an old
  draft**: its shape matched four stuck drafts on 2026-12-03 on the first compile.
- An argument copied out of a0 with everything shifted by one register: a block-local temp took a0 in local-alloc.
  Make that temp global (a variable that spans blocks) so `prune_preferences` keeps it off a0. An identical-arms
  branch adds refs to the variable it tests **and** to everything in its arms; a compound test of the same variable
  against something cse cannot fold (`v > 0 && v != i`) adds tests without adding arm copies
  (`claimSongSlotForCurrentHandle`, mission_overlay/song_slots_cues, after three seeded permuter passes).
- Fast loop for a small function: a minimal scratch `.c` (the function plus its local structs), cpp plus cc1n64
  with the dump flags, diffed against the target with `$L` labels normalised; 50 variants take seconds.
- The target hoists a user-visible address **after** loop.c's own invariants (after the jump-table address): a user
  init before the loop cannot do that. Set the value inside the loop, use it only in that block, and give it a second
  use that cse keeps. A single `acc += v` does not keep `v` alive (cse does not count a use in its own set); an
  initialised two-variable cycle (`next = sum + v; sum = next;`) survives cse and loop and is deleted by flow
  (`mainGameLoop`, main/main_game_loop: fork shape 35 -> 4, this 4 -> 0). **The owner rejected this accumulator (2026-12-03)**:
  it is not allowed in a committed match, and `mainGameLoop` is a draft (score 9 without it).
  **The legal form (wave 16):** two consecutive sets of one block-local variable, `u8 *p = (u8 *)&G; p += off;
  f(p);`. Loop's substitution of a set-once, used-once pseudo into its use does not apply, the pair is hoisted as
  one movable after the jump table, and flow deletes the dead first set (`mainGameLoop`: 9 -> 2, the rest a
  relocation name). Comment it as integer address arithmetic.
- **Reload spill registers rotate** (t1..t4, f4/f6) on one counter shared by integer and float reloads. A wrong
  register from some point on means a reload is missing or extra before it. A `goto` into a shared tail where the
  original had its own copy is invisible in the output (jump2 merges the copies after reload) except through this
  rotation. Use `-dp` dumps and list every set of a spill register in compiler order to count reloads between two
  points (`menuControllerInput`, menu_overlay/menu_screens: 127 -> 0 by hand, script in `~/rs64_work/depth16_11B970/`).
- When the target keeps the **second** of two loads of one field in a saved register (`move s0,v0` in a delay slot),
  the named variable is probably the first, early load: set it before the stores and use the field directly
  elsewhere, so cse reloads it for the later use (`initObjectAnimAndDetail`, mission_overlay/npc_at_pt: 3 -> 0).
- **Keeping a register copy `a = arg2` alive through both cse passes:** `do { } while (0)` around the copy splits the
  block for the first pass only (the second ignores loop notes), and a plain if-then is transparent to both
  (`-fcse-skip-blocks`). Only an if/else join or a real label keeps it. A late reference to the copy (a dead store)
  instead makes the copy cse's canonical register, and the source's later uses are rewritten to it
  (`spawnChildNpcWithTransform`, main/npc_slots; the identical-arms match is waiting for the owner).
- A global read through a struct-view cast (`((struct { u16 v; } *)&G)->v`) is in_struct, so sched2 keeps it after
  the struct stores before it. That moved an `lhu` back below the last stores (`spawnRandomBurstNpc`, main/npc_spawn_groups:
  6 -> 2).
- Port the build-check fork's body first even for a stuck small draft: it matched on the first compile twice in
  wave 16 (`dispatchOverlaySetupByParentAssetName` 2 -> 0, `initObjectAnimAndDetail` 3 -> 0).
- Target stores a spilled value and reloads it at once for a compare (`swc1 f0,X(sp); lwc1 f6,X(sp); c.eq.s f6`)
  where yours compares the register: at reload time the store and the use were in different blocks (reload
  inheritance stops at a CODE_LABEL). Compute the value in each arm of the if/else, not into a shared temporary
  assigned once after it; jump2 merges the tails later (`sampleTerrainAtNpcPosition`, main/terrain_sampling: 55 -> 0, no
  permuter).
- Reload registers rotate in insn order across blocks: from the target's alternation of two spill registers, work
  out its pre-sched2 order, then read `.sched` for why sched1 differs. A variable set in two branches is set twice
  and loses birth priority; one variable per branch restores it.
- A field loaded twice before any store in the target: the source has a store between the reads
  (`p->a += p->b * dt; p->b += k * dt;` reloads `b`; a temporary for the first sum loads it once).
- `addu off,base` (offset first) for `&gArr[i]` comes from a memory address cse reuses: test `gArr[i].field` and take
  `T *p = &gArr[i];` in a block-local inside the `if`; pass `&gArr[i]` straight to an inline helper rather than a
  local copy, since inline arguments expand with EXPAND_SUM (`updateCinematicCameraStateMachine`, mission_overlay/
  cinematic_camera: 60 -> 0 by hand).
- From `menuControllerInput` (menu_overlay/menu_screens, 3641 insns, draft 131): a `u8` parameter instead of `s32` halves
  its live length in the priority; spill-slot offsets follow declaration order (QImode pseudos used wider take 8-byte
  slots); a store to a spilled variable that lands too early belongs after the next call (sched1 moves it back);
  `t = (x < c) ? c : x` gives `lwc1 f0; mov.s fs0,f0` where the if-form loads straight into fs0;
  `if ((*p = g) != 0)` keeps one load of g; a `(u8)` cast on an `s8` global is still `lb`, `*(u8 *)&g` is `lbu`.
- A constant address held in the wrong t-register (breaking the reload rotation): read it through a local pointer
  assigned just before its use (`yellow = (struct rgba *)sym; g->color = *yellow;`); reload rematerializes the `lui`
  where the target has it. Two address insns that sched1 keeps together (birth boost): assign the base in two
  statements, `v = base + x; v = (T)((u8 *)v + 16);` (`buildModelViewerTextPage`, menu_overlay/model_viewer:
  44 -> 7).
- A flag computed in v1 and copied to an s register in a later call's delay slot: `skip = f(); res = 0; if (skip)
  res = ...; skip = res;`. Prologue `li` order follows the order of plain constant inits after the first call. For a
  float clamp, try the write-back inline, the early-return and the ternary; for a constant, try the literal at each
  use against a named local (`runModelViewerLoop`, same file: 50 -> 7).
- A draft note saying "instructions identical, two registers swapped" can hide a block-structure difference that the
  aligned diff pairs up as matching: a re-test of `p[0]` after a scan loop instead of a test on the loop's last
  loaded byte. Diff the fork's version even when it does not match either; take the loop shapes from whichever is
  right (`parseDatEventTriggers`, mission_overlay/dat_event_triggers: 54 -> 0).
- Before blaming registers, check the callee prototypes in the file: a float argument passed in an `a` register
  with `mfc1` means the parameter is `f32`, not `s32`. The fork's version of `buildPositionAndCallTransformHelper`
  (main/model_projection_helpers) matched on the first compile once its `__asm__` alias became the real callee with the right prototype
  and its abs macros became `fabsfAsm`.
- cse makes the variable used last the source of a copy chain (`a = 0; b = a; g = a;`). To choose which one gets
  the constant and the top priority, give it the latest use (`a = c;` then `(s32)a` in place of `(s32)c`). This is
  the legal replacement for a fork's `register asm` pin.
- A `void *` parameter copied into a typed local is a pseudo with an ordinary live length; the typed parameter
  itself has about twice the live length in `.lreg` and half the priority, which can decide a t4/t5 swap. Re-test the
  typed parameter once the other differences are fixed (`transformMeshVerticesForNpc`, main/shield_ripple_npcs: 77 -> 0).
- Dead counters in a fork (`x = 0; x++;`, never read) can shape loop and block layout before flow deletes them.
  Test removing them before cleaning them out; when they are needed, keep them with a comment (dead-store class).
- A value placed late can be a load-delay filler: sched1 puts an insn into a load stall when nothing else is ready
  (check the `.sched` ready list at that cycle), which shortens its life and changes the register local-alloc gives
  it. Reorder independent statements so the other load chain fills the stall. When one placement plus a register
  pair is left in a block of 5-7 independent assignments, script a sweep of the statement orders first: 90 orders
  took minutes and found the one match (`parseModelAnimType2Entry`, main/model_animation: 99 -> 0). A fork's `register asm`
  pin hides this cause.
- gcc 2.8.1's sched1 can move a load of a plain scalar global above stores made through struct pointers. If the
  target keeps the load after them, read the global as an array element (`extern u16 g[]; g[0]`): the access is
  in_struct. This replaces a fork's `__asm__` array alias.
- In the identical-arms copy trick, the test adds references too: `> x` only to the variables in the arms, but
  `== K` also to the constant-K pseudo cse reuses for the compare, which can flip a near-tie in global allocation.
  A plain copy `a = arg2;` is merged by cse unless something keeps both alive (`spawnChildNpcWithTransform`,
  main/npc_slots). The owner rejected the `(s32)self == 2` test used there (2026-12-03): the test must read like real
  code, so that function is a draft (score 54).
- An address landing in the wrong register because local-alloc ties it to an `sll` result: look for a matched
  small function with the same body and call a `static inline` copy of it.
- A fork `register asm` pin on a call result and on a value derived from it is often "one C variable, several
  roles": store the derived value back into the variable passed as the call's argument (`c = s - base;` after
  `s = strchr(t, c)`) before trying anything else (`flushDebugTextOverlay`, main/debug_text: 11 -> 0).
- When a target loads a run of float constants up front into saved FPRs and stores them later in another order,
  the original used named locals: `x = K;` assignments, then the stores (`playerAwingInit`, mission_overlay/player_awing).
- When the only diff is a missing `nop` between two `mul.s` around a branch, check the dumps: if cc1n64 put the
  second `mul.s` in a noreorder delay slot, the cause is `tools/modern-asn64.py`, not the C. Scan the linked ROM's
  disassembly for the pattern before fitting the C to the tool, and report the tool bug to the orchestrator
  (`transformVec3ToNpcLocalWithScale`, main/math_vec_trig).
- A parameter or loaded value the target keeps in its own FPR through a call setup (`mtc1 aN` at entry where you
  have `sw aN`, or a load scheduled first): check the fork for a dead compare/clamp before blaming sched1 or combine.
  `{ f32 x = g; if (x < d) x = d; }` keeps `d` live across a block so global-alloc assigns it; flow and jump2 later
  delete the clamp. Its operands hold registers during allocation too: a `double` compare pushes the kept value to
  $f4, an `f32` one to $f2. Comment it as a dead store (`playerAtStUpdate`, `spawnScaledBootVec4Effect`,
  mission_overlay/npc_at_st).
- When a fork lead exists for a draft stuck on a schedule, port the fork's whole control shape (separate
  temporaries, explicit dead cases, chained gotos) before reading dumps: it removed an identical-arms trick and a
  hoisted constant from the old draft and matched at once (`loadJfifAsset`, menu_overlay/jfif_handling: 5 -> 0).
- A raw `lbu` register and an `andi` copy used side by side: reuse a u8 variable already loaded (`c = tbl[c];`) and
  copy it into an `s32` used twice, so combine cannot fold the compare's `andi`.
- To stop loop.c hoisting a field load in a small loop, put the store that follows the loop inside it, in the exit
  branch (`if (c == ' ') { *p = '\n'; break; }`); a `goto` loop loses the loop's other hoisting and weights.
- `return x + (cond ? a : b)` in an inline puts the add in both arms and leaves a `move` at the join; compute the
  ternary into a local and return `x + w`.
- Two hoisted `lui`s with near-equal priority in swapped saved registers: move the second global's use into its own
  statement before the first; that reverses the hoist order (`measurePlayerSlotTextLayout`, main/font_and_player_anim: 64 -> 37).
- gcc 2.7.2 never emits a direct volatile access at a bare symbol address (field 0, `*(volatile T *)&g`, a
  volatile struct view, inside an inline): it gives `lui/addiu` plus `0(reg)`. Nonzero field offsets stay direct.
  A direct volatile store at sym+0 in the target means the declaration is wrong: the variable itself is volatile, or
  the struct starts earlier. Stores to different constant symbols are independent in sched; their order comes from
  priority, which the volatile chain sets (`buildAndRegisterDefaultMaterial`, main/display_list_builder).
- To test a declaration change without touching headers, compile a scratch copy and compare it with build/ref
  through check_func's `compile_file` + `check` (`~/rs64_work/depth_08510/xcheck.py <copy.c> func`).
- When the target cross-jumps a shared tail across several switch cases, search their statement orders as one
  group (same order with the constants masked, each move applied to every case): no single case gains until they
  all line up. With a compile under 2 s, scripted hill-climbing plus pairwise-swap sweeps over statement order works
  even on a 460-insn function (`spawnNpcBurstAlongSegment`, cinematic_overlay/cutscene_player: 193 -> 58). Retry writes to
  /mnt/c (transient EINVAL).
- Check each `rand()` call's sign extension against the target before treating a diff as scheduling: the header
  declares `u16 rand`, but some callers use it as `s16` (`(s16)((s16)rand() % 3)`).
- Stop your own searches by PID or with an anchored pattern (`pkill -f '^python3 climb.py'`): an unanchored one
  also matches the `wsl bash -c` command line and kills your shell.
- Never name a scratch Python script after a stdlib module (`enum.py` broke `subprocess`); run them with `python3 -I`.
- The permuter's parser rejects `sizeof` in index arithmetic; use the numeric stride in its source.
- The target loads a compare's second operand first, and a local does not change it: compare the fields directly
  with that field first (`if (t->scale[1] > t->scale[0])`), and give the fall-through its own `else big = ...;`
  instead of setting the local before the `if` (`npcPowerUpUpdate`, mission_overlay/npc_power_up).
- The target uses a callee's `u16`/`u8` result without masking it after the call: call through a commented cast to
  an `s32`-returning function pointer rather than changing the shared prototype (`func_mission_overlay_800EFDE0`,
  same file).
- **A `neg.s` fed by a `sub.s` in a `-ffast-math` file** (mat3x3InverseInto, main/math_vec_trig, 2026-12-06). `-ffast-math`
  turns `-(a - b)` into `b - a`: at tree level for one expression, and in `combine` for `t = a - b; t = -t;`. The
  target is one `neg.s` short of yours. Run `--try-compilers` first: if the function matches only without
  `-ffast-math`, the fold is the whole problem. `combine` keeps the `neg` only if an input of the subtraction is
  written again between the two statements (`use_crosses_set_p`). In plain C that means a variable set twice. Its
  first set then stops counting as a "birthing" insn for gcc 2.7.2 sched1 (`birthing_insn_p` needs
  `reg_n_sets == 1`), so it moves to the top of the block. No legal shape has been found that avoids both.
- **Re-check a "blocked on rodata" note before believing it** (load_cutscene, cinematic_overlay/cutscene_player, 2026-12-06).
  The draft's text had matched for months. The functions that shared its strings had since been matched, but they
  still named the strings through `extern`s. Switching those to plain literals let gcc merge the strings and matched
  the draft with no change to its body. `grep` the `asm/nonmatchings` tree for the rodata symbol: if no `.s` file
  still uses it, the blocker is gone.

## Replacing matching tricks (phase 4 audit, 2026-12-06)

The second code audit removed every `__asm__` alias and symbol-defining asm block and most deep `do {} while (0)`
nests and volatile devices, with every file still `OBJECT MATCH` (`docs/code_audit/phase4/fix_A.md` to `fix_E.md`).
What replaced them is what a new match should reach for first:

- **Retest an old barrier before you keep it.** Several `do {} while (0)` and volatile devices did nothing any more:
  the code around them had changed since. Delete it and run `check_func.py` before looking for a replacement.
- **Rodata in asm blocks:** write the literal in the function (`0.5f`, `"/"`) and delete the block; the compiler emits
  the same `.rodata` once every user is C. Padding words become a `static const u32 pad[] = {...};` or, for halfword
  junk after a char array, a `u16` plus a `u32[]`: char arrays are word-aligned.
- **An absolute symbol used as a number** (`.set dataBlockHeaderSize, 0x40`) belongs in `provisional.ld`, not in C.
- **`__asm__("sym")` aliases for MEM_IN_STRUCT** (gcc 2.7.2): cast at the use, `((struct { T v; } *)&sym)->v`. A
  cast to the same type is a no-op, so if the cast changes nothing, fix the declared type instead.
- **Per-field splat symbols of one struct array:** declare one struct over the base symbol and index it. Field
  symbols only exist because splat saw separate `%lo`s; one base symbol gives the same relocations.
- **Two address forms in gcc 2.7.2:** `&global` used directly folds into `%lo(sym)(reg)`; a local `T *p = &global`
  keeps the address in a register. Pick the form the target has instead of aliasing the symbol twice.
- **An alias that only separated a second `SYMBOL_REF`** (so CSE would not share the address): a small `static inline`
  that reads the global does the same.
- **CSE reusing a value across a call:** move the read into a small inline called after the call.
- **The low word of a `u64` global:** `((u32 *)&g)[1]`.
- **A volatile cast to force a reload before a test:** store the call's result in a local, then test the local.
- **A volatile alias of a shared field:** make the field itself `volatile` in the struct, when it is really shared.
- **`do {} while (0)` before a `goto end`:** often just `return`.
- **A deep nest used to set a store order:** write each field store through the struct directly (no intermediate
  `ev` pointer). Use the `-dL` (loop.c) dump to see which notes the nest was moving.
- **A count-up `for` that the target counts down:** gcc reverses some loops itself; write the plain count-up loop and
  check before reaching for a barrier.
- **Identical-arms `if` used as a barrier:** if one arm can be made a real NULL check (`if (p != NULL)`), it is
  legitimate C with the same code. `(s32)p > 0` on a pointer is the same code as `p != NULL` here.
- **A barrier around `fabsf`:** use `fabsfAsm`.
- **Retyping members is cheap.** Turning `f32 x, y, z;` into `f32 v[3];`, or several scalars into a union of
  `Vec3f` rows and a `Mat4x3` (`union PlayerFrame`, `include/player.h`), left the code unchanged in 42 files
  (ISSUES B9/B11, 2026-12-06). Two things moved: a chained zero-init (`a = b = c = 0.0f`) split in two must keep its
  original store order, and byte arithmetic on `gPlayers[0]` (`(u8 *)&gPlayers[0].inner.frame + idx * size`) does
  not become `&gPlayers[idx]`. Drive a header retype from the compiler: change the type, compile every file with
  `check_func.py`, and fix the lines it names. `check_func.py` only prints compiler warnings when a file fails;
  `tools/audit/audit.py gcc <files>` shows them.
- **A padding trick that keeps loop.c from hoisting an invariant** (identical arms that make the loop longer): count
  the invariants. `move_movables` hoists while `threshold * savings * lifetime >= insn_count`, and the threshold
  starts at 120 and drops by 3 for each invariant already moved. Real invariant work moved ahead of the one that must
  stay in the loop does the padding's job. In `musyx_synth.c`, the MusyX 14-bit controller setter (`value << 7`,
  then `>> 7` and `& 0x7F`) replaced two always-true duplicate arms (2026-12-06).
- **A macro or duplicate arm that stops cse from sharing an address across an if/else:** a store in each arm breaks
  cse's skip-blocks path. A store common to both arms, written once after the join, makes the address be computed
  again (`controller_si_polling.c`, 2026-12-06).
- **A constant like -56 or -1 that has to be loaded as a sign-extended byte:** pass it to a small inline whose
  parameter is `s8` (`setUiElementAlpha`, `menu_screens.c`), rather than relying on an unset or aliased variable.
- **A barrier the scheduler needs cannot always be reworded.** In gcc 2.7.2 sched, a constant load with no
  dependency gets priority 1, so it always fills a reload's latency slot. Statement order, temporaries and named
  constants cannot change that. Only a note or label between the two instructions does
  (`display_list_builder.c` submitSceneNodeRender keeps its `do {} while (0)`).
- **One declaration per original object (B12-B15, 2026-12-06).** When splat cut a struct into per-address symbols,
  declare the struct over the first address and use members. `check_func.py` then shows `DIFF` against `build/ref`
  only because relocations now read `base+0x45` instead of the old interior symbol: compare each changed line's
  final address, then let the orchestrator confirm with a build, the ROM hash and `--snapshot`. A new name for an
  address that no code references gets no label from splat (bss labels exist only where code points); define it in
  `provisional.ld`, as `preNmiThreadStack` is.
- **Permuting a matched -O3 function:** the permuter's C printer turns the file's other functions into prototypes,
  which stops inlining and gives a huge base score. Have `compile.sh` splice the candidate function back into the
  full file, and build `target.o` from the current matching C the same way (`docs/breadth_pass/reports/
  display_list_builder.md`).

## The permuter

`decomp-permuter` randomly rewrites the C and keeps candidates that score better. It is good at register swaps and
sometimes finds a statement reorder; it does not fix a wrong type, a missing instruction or rodata.

- Use it only when the function is complete, compiles, and what is left is regalloc or scheduling (a
  `check_func.py` score of roughly 30 or less).
- The function must be compiled as C in your file when you start it (draft switched on):
  `python3 tools/permute_func.py <file.c> <func> --run 900 -j 2 --stop-on-zero`
  It works in `~/permuter_runs/<func>/` in WSL and changes nothing in the repo. Run it in the background and keep
  working on your next function meanwhile.
- **On a giant, wrap only the block that differs in `PERM_RANDOMIZE( ... )`** in the run's `base.c`
  (`updateHangarBayScene`, 2374 insns: score 10 to 0 in 847 iterations, about 15 minutes at `-j 2`, wave 17).
- pycparser misreads `x * sizeof(struct T) + y` in `base.c` as the cast `(struct T)(+y)` and every candidate fails to
  compile; write `(sizeof(struct T))`.
- If a `do { } while (0);` barrier brings a form close, try the same form without it: the permuter's winning step on
  `updateHangarBayScene` was deleting the barrier.
- Limits, because other workers share this machine: one run at a time, `-j 2`, at most 15 minutes per run and four
  runs per function.
- Look at the result with `python3 tools/permuter_best.py <func>` (prints the function from the best candidate;
  `--diff` prints its diff against the run's base). The permuter's score is on a different scale from
  `check_func.py`: 5 per register difference, about 100 per inserted or deleted instruction.
- A score-0 candidate is not a match until `check_func.py` says so (the permuter only compares `.text`). Carry the
  change into your file by hand. Then minimise it: candidates usually carry several edits and only one or two
  matter, and an edit from an earlier candidate can even be what keeps the next one from matching. Try the edits one
  at a time, keep only what is needed, and add a short comment on any line that looks odd but is required
  (`// needed to match: ...`). Do not paste the permuter's reformatted function over yours.
- If a draft's note or the report says it has already been through two permuter passes, do not run it again
  unless you have changed the function's structure.

## What to hand back

1. Append a `## Depth pass` section to `docs/breadth_pass/reports/<file>.md` (create the file if there is none):
   for each function what you tried, what moved the score and what did not, and anything the orchestrator has to
   change outside the file.
2. Final message, under 30 lines, exact, one line per assigned function:
   ```
   FILE: src/...
   MATCHED: name (insns)
   IMPROVED: name score A -> B - what still differs
   UNCHANGED: name score A - what was tried in one phrase
   NEW DRAFT: name (insns) score B - what still differs
   BLOCKED: name - what must change outside this file
   NEEDS ORCHESTRATOR: none | one line each
   FINAL CHECK: <the last two lines of check_func.py output for the whole file>
   ```
   Do not claim a match that `check_func.py` did not print.
