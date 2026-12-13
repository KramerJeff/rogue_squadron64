# Orchestrator hand-off: running matching workers

This is for the orchestrating session that hands source files to worker agents, checks what comes back, commits it,
and does the work outside `src/` that workers may not do. Workers read only [WORKER_BRIEF.md](WORKER_BRIEF.md).
It merges the breadth and depth pass hand-offs (2026-11-28 to 2026-12-06) and the drain-pass brief. What each pass
and wave did is in [`docs/HISTORY.md`](../HISTORY.md); what is left to do is in [the roadmap](../ROADMAP.md).

Live numbers come from the tools, never from a document:

```
python3 tools/match_queue.py                  # every file with functions left, by size bucket and compiler
python3 tools/match_queue.py src/main/X.c     # one file's functions, smallest first
python3 tools/depth_queue.py                  # summary, drafts by score, undrafted 201-800 by size
python3 tools/depth_queue.py --by-file        # per file: its drafts and its undrafted functions
python3 tools/depth_queue.py --drafts         # drafts only, lowest score first, with each draft's note
```

In `match_queue.py`, "unknown" in the compiler column means no function in the file is in C yet, so the worker has
to establish the compiler first; "pinned" means the `Makefile` sets gcc 2.7.2 (and sometimes `-O3`) for the file.
No file is built with `-ffast-math`: when a compiler sweep says some functions of a file need a flag and others
need it absent, suspect the source of the larger group before the flag (`WORKER_BRIEF.md`, `mat3x3InverseInto`).

## Safety rules

- One writer per file, always. Never put two workers on one file, not even one breadth-style and one on its big
  functions. For a file with more work than one worker can do, run successive workers, never parallel ones.
- Never run `make`, `splat`, `check_func.py --snapshot`, `try_enable_drafts.py` or the permuter batch while a worker
  is editing. A half-edited file would be built into the ROM, or worse, snapshotted as the reference that every
  later check compares against.
- Workers edit only their own `.c` file and their report. Headers, `Makefile`, `roguesquadron.yaml`,
  `provisional.ld`, symbol files, `reloc_addrs.txt` and tools are the orchestrator's, changed only when no worker is
  running ("drained").
- Environment, setup and the build commands are in `CLAUDE.md`. Re-splitting rewrites `roguesquadron.ld` and
  `undefined_syms_auto.txt`; restore them straight after with `git checkout -- roguesquadron.ld
  undefined_syms_auto.txt`. `asm/` is generated: anyone pulling a yaml, symbol or reloc change must re-split before
  building.
- Push only when the owner asks; ask before each push unless they have said otherwise in the current session.

## Order of work

Ordered by cost per match, cheapest first. Stages 1 and 2 cost no agent tokens and always come first.

1. **Free wins.** Do any pending orchestrator fixes (below), then `python3 tools/try_enable_drafts.py --all`. It
   only keeps a draft when the whole file still gives `OBJECT MATCH`. Run it again after every header or symbol fix.
2. **Permuter batch over the drafts** (see "The permuter batch"). The machine must be idle.
3. **Workers, one per file** (see "Running workers"). Assign per file: its remaining drafts (lowest score first)
   plus its undrafted functions (smallest first); `depth_queue.py --by-file` prints exactly that list. Do not start
   work on large functions in a file whose small functions are still undone: the small ones are cheaper and teach
   the struct layouts the big ones need.
4. **Second, seeded permuter pass** over whatever drafts remain. Workers reshape drafts and lower scores, and a
   draft that is one register pair away is where the permuter does best.
5. **Giants** (over 800 instructions), one worker per function (see "Giants").

Then the gate (below), after every wave.

## Running workers

Start each worker with the prompt template below. Keep the list to what one worker can do: about six drafts, or
three or four undrafted mid-sized functions, or a mix; for a file of only small functions, the whole file. Small
files can go a few to one worker.

```
You are a worker on a matching decompilation of Star Wars: Rogue Squadron (N64, USA 1.0): turning
INCLUDE_ASM(...) functions into C that compiles to byte-identical machine code.

FIRST read docs/matching/WORKER_BRIEF.md in the repo at C:\Users\jeffk\projects\rogue_squadron64 and follow it
exactly.

YOUR FILE (edit nothing else): src/<segment>/<file>.c
Compiler: <"the Makefile default (gcc 2.8.1 -O2)" | "pinned in the Makefile to gcc 2.7.2 -O2/-O3" |
  "COMPILER UNKNOWN: no function is in C yet; see 'Choosing the compiler' in the brief">
YOUR FUNCTIONS, in this order (or: "every function in the file, smallest first"):
1. <name> - draft, score N - <the draft's note>
2. <name> - no draft, 312 instructions
Already through two permuter passes (do not permute again unless you restructure them): <names or "none">
Permuter: <allowed within the brief's limits | not allowed this wave>
Earlier report to read first: docs/matching/reports/<file>.md
Scratch directory: ~/rs64_work/<unique dir>/
You have a full budget. If you are interrupted and resumed, carry on; do not treat it as running out of time.

Finish with the final message in the exact format the brief gives.
```

- Give every worker a unique scratch directory: workers sharing one folder have overwritten each other's scripts.
- Depth workers may run the permuter themselves (one run, two threads each). On this machine (12 cores, 7 GB in WSL)
  that means at most four such workers at a time.
- Notes that still apply to particular files: `src/main/display_list_builder.c` is built at `-O3`, so earlier
  functions are inlined into later ones; in `src/main/video_scheduler.c` drafts may want the arbiter globals merged
  into one struct symbol each (see its report).

### Giants

Waves of four Opus workers, one function each, were the best-yielding work of the project (50 of 51 giants matched,
2026-11-30 to 2026-12-06). What workers learned is in the brief's "Giants" section and the topic sections after it;
**add each wave's new lessons there** (worker-side) or here (orchestrator-side), not only in the per-file reports or
`HISTORY.md`.

**Picking targets.** List what is left with a scratch script over `src/**/*.c` that sizes each `INCLUDE_ASM` from
its `.s`. Prefer, in order:

1. Giants whose file is otherwise all C or nearly so. The file's structs and helpers make the giant readable.
2. Giants with C in the `build-check` fork (clone and port rules in the brief, "Leads from the build-check fork";
   the original port pass is logged in `HISTORY.md`, "Port pass from the build-check fork (2026-11-28)"). A scratch
   script that finds each name's definition there and counts the `__asm__` lines in its body sorts the leads
   quickly. A search by name misses renamed functions (`spawnCutsceneDebrisField` is `dfImpl` there), so never tell
   a worker the fork has no C; say "not found by name".
3. NPC handlers (`npc*Update`, `*NpcHandler`, the handlers registered in `main/dat_npc_setup.c`). Matched siblings
   make them the cheapest.

Never two workers in one file. Leave drafts that the report says were exhausted out of the assignment.

**Prompt additions** to the template:
- Name the giant first and the file's smaller functions after it, "only if time allows".
- Point the worker at the brief's "Giants" section and the reports of two matched siblings.
- Give the fork path and the port quality bar. Call out any barrier or register-asm variable seen in the fork's body.
- Give a unique scratch dir under `~/rs64_work/giant_<name>/`.
- Remind the worker: Python only in WSL; kill its background loops when it finishes.

**Pacing.** Workers take 4 to 75 minutes. When the owner says to keep going while one worker of the last wave is
still running, count it as a slot and launch the rest. Hold the next full wave until all of them are back, so the
re-split and gate get a quiet tree.

## Verifying and committing

A worker's message is a claim, not proof. For each file that comes back:

```
python3 tools/check_func.py src/main/XXXXX.c | tail -2     # must end with OBJECT MATCH
git add src/main/XXXXX.c docs/matching/reports/XXXXX.md
git commit -m "Match N <what they do> functions in main/XXXXX"
```

- Grep the check output for `^OBJECT`: a file that fails to compile prints no `OBJECT` line, and its last line may
  be a warning.
- `grep -n __asm__` the file. Only the `sqrtfAsm` / `sqrtfAsmMovable` / `fabsfAsm` helpers and a trailing rodata
  padding `.word` block are acceptable. Reject a "match" that works by defining symbols or data in an `__asm__` block
  to dodge a relocation or rodata problem; those are orchestrator fixes (symbol files, yaml), not C.
- Read the diff of anything that matched after a long struggle. The owner-approved trick classes are in the brief
  ("Dead code and no-op branches"): a no-op branch, integer address arithmetic and a dead store, each with a comment;
  dead code that reads like leftover code marked `// TODO(revisit):`; an always-false NULL check guarding a dead
  store; an identical-arms branch on a real field. Rejected: meaningless tests (`(s32)self == 2`) and unread
  accumulators. Anything else goes to the owner. An uninitialised read, a missing check or an out-of-table read is
  accepted only when the target assembly shows the original does the same, with a
  `// original game bug, kept to match` comment; add it to `docs/code_audit/ISSUES.md` section 4.
- A draft that got worse (higher score than before, or no longer compiles when switched on) is reverted to the
  committed version. `git diff` on the file shows it; workers are told never to leave one worse.
- A worker's background work can outlive its report. Before the gate, check `pgrep -af 'permuter|until'` in WSL and
  kill leftovers (by PID).
- The same report may arrive twice (once at hand-back, again when the worker's background job ends). Check
  `git status` before acting on the second copy.
- When a worker proposes a struct redeclaration (a global becoming a field of a struct that starts earlier), choose
  the start that changes the fewest other accesses. In gcc 2.7.2 a field at a nonzero offset is not codegen-neutral:
  a read-modify-write of it (`s.x ^= 1`) keeps the address in a register, and in_struct changes reloads. Test the
  rename by a clean build and a ROM byte compare (`cmp -l build/tyler.z64 rogue_squadron.z64`, then `nm -n` on the
  elf to find the function): check_func reports every renamed relocation as a diff until the refs are re-snapshotted,
  so it cannot tell a pure rename from a real change. Example: SpSchedFlags at 0x8011A89A, not 0x8011A898
  (display_list_builder report, "Orchestrator follow-up").

## The gate (drained only)

After every wave, with no worker running:

```
make -j10 && sha1sum build/tyler.z64        # ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d
python3 tools/check_func.py --snapshot      # only after the hash matched
bash tools/check_all.sh                     # expect "0 failing"
python3 tools/audit/audit.py decls --touching <files of the wave> --fail-on-high
```

Then log the wave in `docs/HISTORY.md` and move its reusable lessons into the brief or this file.

## A declaration wave

How the high-class mismatches of ISSUES section 6 were fixed (2026-12-06), for the medium and low classes next.

1. The orchestrator writes one prototype per symbol into its owning header (new header if none), retypes a
   definition only where the triage shows the definition is the weak side, makes every defining file include its own
   header, and checks those files. No worker runs during this.
2. `check_all.sh` now lists the callers that break (local copies conflict with the header). Add the files the
   generated list names that do not break (they do not include the header yet). Split them into disjoint sets of
   about 11 files; one Sonnet worker per set deletes the local copies, includes the header, casts at the call where
   a file-local view struct is used, and keeps a copy with an `AUDIT` comment only when removing it changes code.
   54 files took five workers about seven minutes.
3. Review the kept copies: some are better fixed in the definition (narrow into a local). Then the gate, and
   regenerate `docs/code_audit/declaration_mismatches.md` with `audit.py decls --markdown`.

For a wave with many symbols (the low class: 112), step 1 goes to workers too: **phase A**, three workers on
disjoint sets of defining files and their headers, writing each declaration from the definition (local structs
forward-declared, or moved when users need the fields) and listing the user files that now break; **phase B**,
the step 2 workers. Give all shared headers to one phase A worker. Review phase A's
global types against the table's "Reference" column before phase B ends: a worker that picks a weaker type (`u8 *`
for a struct pointer, `u8[]` for a 2-D array) makes every user cast. After the gate, regenerate the list: files no
worker owned (users the old list did not name) show up there.

What closed the last kept copies (2026-12-07):

- **Callers that need a wider parameter than the definition**: widen the definition's parameter and narrow it
  into a local of the old type (`getGlyphTextureIdA(u16, s32 charCode)` with `u8 c = charCode`), or just widen it
  when the callee only passes it on (`pushSndGroup(s32 gid)`). Check every caller: one that relies on the narrow
  type's conversion breaks (a `u16` or `s32` `load_hmt_and_hob` broke `mission_flow.c` and `cutscene_player.c`,
  which pass `-0x7FFF` as an `s16`). When callers really disagree, keep one prototype and cast the function pointer
  at the odd call, with a comment.
- **A global that is an alias of a struct member**: read the member (`gGameSettings.cheatCodeFlags[0]` for
  `gGameSettingsCheatCodeFlags`). gcc treats a member like an array element (in-struct memory), so it gets the
  schedule the array copy had and the scalar alias did not.
- **Only relocation names differ**: code reached through the real base (`gHangarView.mtx` for `gHangarViewMatrix`,
  `table[i - 1]` for a symbol at `table - 0xC`) leaves `check_func.py` at a small DIFF whose lines differ only in
  the relocation (`sym` against `base+0x18`). Bytes are equal after linking. Leave the symbol files alone (code still
  in assembly may use the old name), run the full build and hash, then snapshot: the file is `OBJECT MATCH` against
  the new reference.
- **An object passed whole as its frame or position** (B11): give it a frame member at offset 0 (`union PlayerFrame`,
  or a file-local union with `{ f32 v[3]; }` rows where a row is copied as a struct) and pass `frame.v.pos` /
  `frame.m`; cast only a member, to the callee's view type of the same bytes. Five workers (Opus for the large
  handlers and the hangar, Sonnet for the rest) fixed 11 files in about five minutes each without a fallback.

## A naming wave

How waves 1-8 of the naming plan (`docs/ROADMAP.md`) were run (2026-12-06/07); the worker side is
[`NAMING_BRIEF.md`](NAMING_BRIEF.md).

1. **Phase 1, read-only, five to ten workers.** One subsystem's files each; each writes an `old = new | evidence`
   table to the scratchpad. The next wave's phase 1 can run while the current wave is in phase 2, since it edits
   nothing; only applies and gates need a quiet tree.
2. **Review.** Merge the tables, flag duplicate old or new names, then harmonize. Parallel workers on similar files
   invent parallel schemes (three per-craft schemes in wave 4, three per-level schemes in wave 7); pick one and
   rewrite the others' lines before applying. Symbols that alias a field of a named struct get `g<Struct><Field>`
   (`gGameSettingsMusicVolume`, `gMissionStateResult`); element aliases of a table follow its existing precedent
   (`gNpcCategoryHead<Name>`). Drop names whose only evidence is a caller of an empty function.
3. **Apply** with `tools/rename_symbols.py --file` (dry-run first; `--allow-used` for names that only appear in
   comments), re-split, restore `roguesquadron.ld` and `undefined_syms_auto.txt`, clean build, hash, `--snapshot`,
   `check_all.sh`. What the tool refuses is renamed by hand: names not in the linker map (C statics, C-defined padding,
   bytes inside a sized data symbol that `undefined_syms_auto.txt` defines). **Stage `undefined_syms_auto.txt` with
   `git add` before the post-split `git checkout --`**, or the restore throws the hand edit away.
4. **Phase 2**: resume each worker (SendMessage keeps its context) with what changed from its table. Workers rename
   statics, file-local fields, parameters and locals, add top comments and fix docs, and hand back wrong function
   names (`## Functions`) and shared-header fields (`## Fields`). Apply the functions in one more batch and gate.
5. **Shared-header fields** go to one agent per disjoint set of headers, run one at a time (the `.c` files overlap).
   It renames the header line, then compiles each user with `check_func.py` and renames only on the lines where the
   compiler says "has no member named": the same `unkXX` belongs to many structs, so a text replace is wrong. One
   struct per pass; lines that use two structs' same old name and macro bodies are fixed by hand.
6. **Gate** (build, hash, `check_all.sh`, `audit.py decls --touching <changed src>`; findings on unchanged lines are
   old), `naming_progress.py` counts into the roadmap, a `HISTORY.md` bullet, one commit per wave with every rename
   listed in the message. Check `git status` for files the gate rewrote (`reloc_addrs.txt`, `provisional.ld`) before
   committing.

From wave 9 (2026-12-13):

- After the data wave, most `D_*` names left are padding, instruction words split as data, write-only bss or
  constants only hand-written asm reads. Phase 1 of a leftovers wave is cheap; the work is phase 2 (file-local
  `unkXX` and struct tags). Give the files with hundreds of `unkXX` to Opus workers, one or two files each, and tell
  them in phase 1 to map the layouts for phase 2.
- Allow phase 2 workers to rename struct tags used only in their own files (offset tags like `*_7CEA0`, `Unk*`).
  Tags shared across files come back in the hand-back and are applied by the orchestrator with a whole-word replace.
- Forward one worker's finds about another's files (a misnamed message field seen from the sender's side) in that
  worker's phase 2 message. When two disagree, check the receiving handler: message 0xA is `GuidedSetMsg` for cues
  0xA/0xB and `CueSetMsg` for cues 4/5, so both were right for their own files.
- Replacing an `undefined_syms_auto.txt` alias with the real name: keep the reader's declared type equal to the
  definition, and never add the `extern` to a header the defining file includes. gcc emits a bss global declared
  before its definition first in the file's `.bss`, which moves it (`gControllerBindings` moved 0x178 bytes; the hash
  caught it). The `Makefile` does not track headers, so build from clean after a header edit.
- Run the touched-file `audit.py decls` from a script file: a `$(...)` list inside `bash -c "..."` misquotes and
  runs the C files as shell scripts.

Things that broke the link: an overlay symbol-file entry without `segment:<overlay>` (splat ignores it in the shared
overlay vram and keeps the auto name; `rename_symbols.py` now adds the attribute), and names in the hand-written
`entry` segment (splat never applies them, so `func_entry_80000400`/`8000040C` stay). A worker typing doc text with
backticks inside `bash -c "..."` runs those words as commands; tell workers to write text with the file tools.

## A data wave

Moving `.data` / `.bss` from splat's assembly into C (`docs/ROADMAP.md`, "What is left", item 3). Workers follow
"Data and bss" in [WORKER_BRIEF.md](WORKER_BRIEF.md) and end with `check_func.py` at `OBJECT MATCH`. The pilot was
`mission_overlay/tow_cable` (2026-12-12). Once per wave, with no worker running:

1. **Header changes** the workers asked for (struct sizes, declarations), then re-check those files. Main data
   that overlay files use (`9EAE0`, `9F850`, `80130B10`, `80130BD0`) stays global, with an `extern` in a shared
   header. Those overlay files must still pass `check_all.sh` in the same wave.
2. **Flip** each converted file: in `roguesquadron.yaml` the segment type `data` becomes `.data` and `bss` becomes
   `.bss`; in `provisional.ld` the line `build/asm/data/<seg>/<file>.data.o(.data);` becomes
   `build/src/<seg>/<file>.o(.data);` (same for `.bss`), or is deleted if the `src` line is already there. For a
   range of a shared blob, the blob is split first (`data_queue.py --propose`, `tools/data_owners.txt`); main's
   bss blobs are already mapped, with a worked `--propose` example, the evidence per boundary and each owner's
   symbols, in [reports/main_bss_split.md](reports/main_bss_split.md). Delete
   from `symbol_files/` every field alias listed under `## Aliases` in the workers' reports (a splat label inside a
   struct or array the C now defines, such as `gTowCableAttachId` = `gTowCableState.attachId`), so the symbol
   files name only what the C defines. Grep `reloc_addrs.txt` and the yaml for the name as well. Delete the
   `strX` labels whose `INCLUDE_RODATA` lines the workers removed too (now anonymous literals): list them with
   `git diff -U0 src | grep '^-INCLUDE_RODATA'` and confirm nothing else references them. Keep the label of a
   string that directly follows an `INCLUDE_RODATA` label the file still has: without it splat grows the kept
   label over the string, the C emits the string a second time, and the file's `.rodata` grows (2026-12-12:
   `strMenuEDread` after `D_menu_overlay_800A5130` in hangar_scene, `strCutsceneTypeSpecial` after
   `D_cinematic_overlay_800A5130` in cutscene_player; a `size:` attribute on the kept label did not stop splat).
3. **Delete the stale assembly**: `asm/data/<seg>/<file>.data.s` / `.bss.s` and `build/asm/data/<seg>/<file>.*.o`.
   splat does not remove them and the `Makefile` still assembles every `.s` under `asm/data` (`--snapshot` copies
   only objects named in `provisional.ld`, so they do no harm there). `data_queue.py --check` reports each one as
   `stale asm source`. One that comes back after every split means its yaml line was not flipped: the
   `level_config` data has been linked from C for a while, but its yaml line is still `data`.
4. **Re-split**: `~/venvs/rogue_squadron64/bin/splat split roguesquadron.yaml`, then on Windows
   `git checkout -- roguesquadron.ld undefined_syms_auto.txt`.
5. **Delete stale assignments.** After the restore, delete the line of every converted symbol from
   `undefined_syms_auto.txt` (and `undefined_funcs_auto.txt`). A symbol assigned there is a linker-script
   assignment that silently overrides the C definition, so a misplaced object still links to the right address and
   the hash cannot catch it. (tow_cable had none: splat-defined objects are not in these files, but sized symbols
   inside a blob can be.) A name assigned there that the C still uses under that name (`gAccountErased` =
   0x800CCC55, defined by menu_screens as splat's `D_menu_overlay_800CCC55`) means the C should define the object
   under the assigned name: rename the definition, drop the file's `extern` lines, delete the assignment.
6. **Build and check**: `rm -rf build/src build/asm && make -j10 && sha1sum build/tyler.z64 && python3
   tools/data_queue.py --check`. The `Makefile` does not track the `asm/nonmatchings` files an object includes, so
   after a re-split a plain `make` can link stale objects (a change to `tools/modern-asn64.py` does rebuild every C
   object). The hash must
   match and `--check` must exit 0 (16-aligned ranges, no gaps or overlaps, owners exist, no stale assignment, no
   stale asm source). Also look up each converted symbol in `build/tyler.elf.map`.
7. **Only after the hash matched**: `python3 tools/check_func.py --snapshot && bash tools/check_all.sh`, expecting
   `0 failing`.
8. **Commit** each C file with its report (`Move <what> data and bss into C in <segment>/<file>`), then the yaml,
   `provisional.ld`, `undefined_syms_auto.txt` and header changes of the wave in one commit.

If the hash does not match: do not snapshot. Compare the converted symbols' addresses in the map with the symbol
files, and the section sizes with the old objects (`mips-linux-gnu-objdump -h`). The usual causes are bss order
(statics are emitted before globals), an object over 4 bytes realigned to 8, or a missing non-zero padding word.

**A data word pointing into the middle of a string** (2026-12-12, `font_and_player_anim`: `"normal11"` at 0x8003B4D0
sat inside the `strNormal10Chars` label) is a plain number in splat's object, so `check_func.py` reports `target
00000000 {abs} vs yours {.rodata+off}` and cannot reach `OBJECT MATCH` before the flip. Adding a label there and
re-splitting only changes the message to `{strNormal11} vs {.rodata+0xC0}`, because the old ref C object does not
define it. Check by hand that the file's rodata start plus the offset equals the target address, then flip: the hash
decides, and after the snapshot the file checks against itself. Do not keep such a label once the string is a literal.
Main's first-half data owners (`display_list_builder` ... `texture_loader`) also appear in the second `(.data)` list
of `provisional.ld`; the first occurrence places the section and the later line is a no-op.

**Flipping a shared bss blob** (Task 8, main's 12 blobs into 36 owners, 2026-12-12). What decided it:

- Rewrite every alias user before the flip, not after. Users in non-owner files cannot be checked against
  `build/ref` (the reference names the alias, the candidate the struct). Compare them resolved instead: map each
  relocation in both objects to an address through the old `tyler.elf` and diff the text; equal means the rewrite is
  exact. A rewrite that needs the field as its own symbol shows up as an extra `addiu` (gPlayerCraftMatrices: +4
  bytes in 14 files); revert those and keep the name under Ruling 18.
- Ruling 18 names (`curSeqIdByte`, `gTerrainTexCacheSizeLow`, `gGridNormalBlockCountLow`, `gPlayerCraftMatrices`)
  are `provisional.ld` assignments after `osMemSize`, and stay in the symbol files so splat keeps writing them.
- Asm that reaches into the middle of a struct by an offset that splat labels on its own (`synthInfoPbInfo+5`,
  `+0x106`): a `size:` attribute in the symbol file does not stop spimdisasm's bss auto-labels. Add `reloc_addrs.txt`
  entries (rom, HI16/LO16, `sym`, `addend`) instead. Re-point every existing override whose symbol leaves the files
  (`gVtxLoad+4` became `gVtxLoadCmd+8`).
- When a header declares a range out of order and also holds the typedefs the definitions need, split the types into
  a types-only header; moving externs around inside the header does not fix the order.
- After the flip: delete the blobs' `asm/data/main/*.bss.s` and `build/asm` objects, re-split, restore
  `roguesquadron.ld` and `undefined_syms_auto.txt`, clean build, hash, then snapshot (it drops the old blob refs).
  The ad-hoc `include/main/bss_*.h` headers were replaced by the headers they included and deleted.

**Orphans left in assembly** (Task 9, 2026-12-13). `data_queue.py` lists them in `EXCLUDED`, so it shows nothing left.

- `main/A2360.data`, `main/A2380.data`: read only by `asm/main/8F970.s` by `%hi`/`%lo` name.
- `main/A2390.data` (0x3670, MusyX pitch, ADPCM and volume/pan tables): read only by the hand-written `8F970` and
  `94A80` blocks, which build each address with `lui`/`ori` (`0x800A1790`, `0x800A2FD0`, `0x800A4DE8`...).
- `main/381C0.data` (0x60): a memory-map table (`{end address, attribute}` pairs: RDRAM, SP memory, cartridge
  domains) and two junk padding words. Nothing reads it. Data links in text order, so its owner is one of
  `boot_threads`, `main_heap` or `fatal_error_halt` (text between `overlay_loading` and `vi_mode_timing`). None of
  them has other data, so all three link the same and the evidence cannot pick one.

**Unreferenced strings converted by link order** (Task 9). Check the alignment of the next file's first constant:
`strCableCam` (12 bytes, then 4 zero bytes) sits before effect_objects's first rodata, a `double`, so it is
effect_objects's own literal (`gCableCamItemName = "__cable_cam"`), and the double's 8-alignment makes the gap.
The credits text follows medals_and_rank's junk pad word `0x8FC200C0`. The compiler emits a string after the file's
other rodata, so the text has to come last in the C file: `gCreditsTextPtr` and its pad are defined at the end,
below `datajunk`, with the 3 junk words after the string as `rodata_padding_medals_and_rank`. Before the flip, `check_func.py` reports a rodata size and a
`.data` relocation difference; compare the candidate's `.rodata` with the reference plus the orphan's bytes by hand.

## Orchestrator fixes after a wave

Only with no worker running. Batch every reloc and symbol fix of the wave into one re-split.

- **Relocation-only drafts.** **Re-split while the draft is still `INCLUDE_ASM`**: splat only writes `.s` files for
  functions that still have an `INCLUDE_ASM` line, so switching the draft on first leaves the old `.s` (and the old
  `build/ref`) in place. Append the worker's lines to `reloc_addrs.txt`, re-split with
  `~/venvs/rogue_squadron64/bin/splat split roguesquadron.yaml`, then
  `git checkout -- roguesquadron.ld undefined_syms_auto.txt`. Delete `build/src` and `build/asm` (see the next
  point), run `make`, check the hash, run `check_func.py --snapshot`, then switch the draft on (delete its
  `INCLUDE_RODATA` if the worker says so) and check.
- **Stale objects after a re-split.** splat never deletes stale `asm/nonmatchings/*.s` files for functions already
  in C, and changing an `INCLUDE_ASM` `.s` does not rebuild the object that includes it. After a reloc re-split,
  delete `build/src` and `build/asm` before building and snapshotting.
- **Line format.** `rom:0xB9620 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4` (copy existing lines). The `rom:` value
  is the ROM offset printed first in each asm line comment `/* ROM VRAM INSN */`. If a site is a bare offset with no
  `%lo`, the HI may need a line too. For a symbol merge, generate lines for every hi/lo site in `asm/` with a small
  scratch script.
- **A target label at `sym+N`** (`D_main_bss_801375EC`) is folded by `addend:+0xN` reloc lines, not by a symbol size.
- **A stray `D_*` label inside a function**, made by words elsewhere that read as a `lui`/`addiu` pair, goes away with
  `D_<seg>_<addr> = 0x<addr>; // ignore:true segment:<seg>` in `symbol_files/ignored_symbols.txt`. Scope it to the
  segment, because the three overlays share vram. Check the `.s` afterwards: only the address comment should be
  left.
- **A new symbol inside a bss block.** splat only emits a `dlabel` for a bss address that something references
  directly. A new symbol that is only reached through addend relocs (a thread stack's top) gets no label, and the
  link fails with an undefined reference. Use the enclosing symbol plus an addend instead (`gDpBufBusyTime
  addend:+0x2008` for `initVideoSubsystem`), with commented integer address arithmetic in the C, or define the name
  in `provisional.ld` (as `preNmiThreadStack` is). Giving the enclosing symbol a smaller size in the symbol file does
  not make splat split there either (tried for `thread3_video_handle`, wave 16).
- **A function split by an `alabel`.** When the target `.s` has an `alabel func_...` inside a function (spimdisasm
  guessed a second entry), `build/ref` keeps that split and `check_func.py` reports `MISSING` for a correct draft.
  Enable it by hand, build, check the hash, then re-snapshot; the file then prints `OBJECT MATCH`
  (`initAtPtObject`, wave 16).
- **Switching drafts on.** Switching a standard draft on means deleting its `INCLUDE_ASM` line, the blank line,
  `#if 0`, the comment and the matching `#endif`. A ten-line Python script that does this (and asserts the shape)
  avoids hand edits on files of several thousand lines. `try_enable_drafts.py <file.c>` does it for every draft that
  now matches.
- **Prototype requests.** Try them, then check every file that includes the header (`bash tools/check_all.sh`).
  When the definition and a caller need different parameter types (`isMeshSphereVisible`,
  `findNpcHitAlongVelocityExcluding`), leave no header prototype and keep commented local declarations. When
  moving a prototype into a header, find **every** local declaration form
  (`grep -rn -E '^[a-z].*name\(.*\);' src`, since callers declare it with different parameter lists) and add the
  header's `#include` where a caller lacks it. A caller left with no declaration still compiles and matches through
  an implicit declaration, so `check_func.py` will not catch it. Fixing a header means removing the workarounds
  (casts, `#define name name_hdr`) in the same commit.
- **Makefile pin.** For an "unknown" file whose worker reports `needs override`, add
  `build/src/<seg>/<file>.s: N64CC = $(GCC272SN0001)` (and `OPTFLAGS = -O3` or `CFLAGS += -ffast-math` if reported)
  next to the existing pins, then a full build. So far every unknown file has turned out to be the default.
- **Rodata of functions already in C.** splat writes a standalone rodata file only for symbols named in an
  `INCLUDE_RODATA` line, never for a symbol whose single user is a function that is already C. When rodata was still
  standalone assembly (until commit `f7f84f2`, fourteen ranges in main), a function using a float literal, a string
  or a `switch` could not match from C, because the compiler's own copy of the constant landed in a different place
  from the named `D_main_...` symbol. The fix is to give the range to its C file in the yaml. The last one, `main/3B4C0`
  (`strCableCam`), became effect_objects's literal in Task 9 (2026-12-13).
- **A header retype.** Change the type, compile every file with `check_func.py`, and fix the lines it names (brief,
  "Types, addressing and expressions", "Retyping members is cheap").

### A drain pass (template)

When fixes pile up (relocations, symbol merges, header prototypes), one sole-writer agent can apply them while no
worker runs. Done twice on 2026-11-29 (logged in `HISTORY.md`). The brief for it:

- **Permissions, wider than a worker's:** `include/`, any `src/` file, `reloc_addrs.txt`, `symbol_files/*.txt`.
  It may run splat, make and `check_func.py --snapshot`, in this order only: splat split, then at once
  `git checkout -- roguesquadron.ld undefined_syms_auto.txt` (Windows side; the only state-changing git command it
  may run), delete `build/src` and `build/asm`, then `make -j10 && sha1sum build/tyler.z64`, and snapshot ONLY after
  the hash printed `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`. Never commit; never edit the Makefile, yaml, linker
  scripts, `tools/` or `ISSUES.md`. `< /dev/null` on every wsl call; scripts under `~/rs64_work/drain/`.
- **Method:** batch the work. After each batch `bash tools/check_all.sh` must say `0 failing`. For reloc and symbol
  batches: re-split, restore the two files, make, hash, snapshot if the hash matches, then `check_all.sh`. If a
  change breaks a file and cannot be fixed legitimately, revert that change by hand.
- **The list,** one item per fix, each with exact data: symbol merges (`X is Y + 0x14`, plus the C sites that still
  use the old names and the goal, e.g. "no `__asm__` alias left; `grep -rn 80139574 src include` ends empty or only
  in comments"); reloc lines for named drafts with their ROM offsets, then `try_enable_drafts.py` on those files;
  header fixes (one prototype in the owning header, local copies and `#define X X_hdr` workarounds deleted); items to
  check and leave if right (`rand` stayed `u16`: it returns `(seed >> 6) & 0x7FFF`).
- **Final report:** per item DONE / SKIPPED (why) / FAILED (what broke); the final hash line; the last line of
  `check_all.sh`; every file changed; every draft that `try_enable_drafts` switched on.

## Header declarations that are wrong

Checked against the tree on 2026-12-06. The full, generated list of declarations that disagree with their
definitions is `docs/code_audit/declaration_mismatches.md` (regenerate with `python3 tools/audit/audit.py decls
--markdown docs/code_audit/declaration_mismatches.md`); `docs/code_audit/ISSUES.md` section 6 and item C20 track
them. These are worked around in the C with `#define name name_hdr` around the `#include`, or with casts:

| Declaration | Where worked around | What differs |
|---|---|---|
| `findActiveNpcInSlotChain`, `revalidateNpcSlotIterator` (`include/main/npc_slots.h`, return `u16`) | `cinematic_overlay/cutscene_player.c` | `spawnCutsceneDebrisField`'s target masks the index at every use, not after the call: it saw an `s32` return |
| `hangarInitialize(s32, u8, s32, u8)` (`include/menu_overlay/hangar_scene.h`) | `menu_overlay/hangar_scene.c` | the definition takes a `u8` first parameter |
| `load_hmt_and_hob` | `menu_overlay/hangar_scene.c` (one call through a cast function pointer) | the header's `s16` turns `0x8000` into `-32768` (DIFF 1), while `mission_flow.c` and `cutscene_player.c` need the `s16`; ISSUES C20 |
| `updateActorTargetSelection(s32, s32, s32, f32)` (`include/mission_overlay/npc_actor_helpers.h`) | `mission_overlay/npc_actor_helpers.c` | callers pass the object as `s32`; the definition uses its real type. Another caller calls it through an `s32`-returning cast |
| `printLevelSelectUpgradeText(u8)`, `initLevelArrowsAndMedals(void)` (`include/menu_overlay/bridge_level_select.h`) | `menu_overlay/bridge_level_select.c` | called with one argument more than they declare, through a cast function pointer |
| `enqueueMeshForDeferredRelease` | `main/display_list_builder.c` | the header now returns `s32` like the definition; the `_hdr` rename around its include is left over and can go |

The other entries of the 2026-11-28 list (`reloadMaterialSlot`, the `MAIN_1D000_H` guard,
`normalize_vector`, `getGlyphWidthByTextureId`, `load_level_hmp`, `isBombSightActive`,
`synthVolume`, `initActorTargeting`, `buildMat34FromFrame`, `createTypewriterText`,
`extractTextBeforeFmtChar`) are fixed in the headers.

## The permuter batch

The machine must be idle: no workers, because a batch uses all twelve cores.

```
python3 tools/permute_drafts.py --list                              # what it will run
python3 tools/permute_drafts.py --time 600 --parallel 6 -j 2        # about 3 hours for 100 drafts
python3 tools/permute_drafts.py --seed --time 2400 --parallel 6 -j 2 --only <names that improved>
```

- It writes nothing into the repo. The last lines of its output list `ZERO` / `better` / `same` per function with
  base and best score; candidates are in `~/permuter_runs/<func>/`. Use `--skip` for drafts already through two
  passes unless the draft has changed since (`destroyCutsceneEntryEmitter` has; it never moved).
- For each `ZERO`: `python3 tools/permuter_best.py <func>`, carry the change into the draft by hand, switch the draft
  on, `check_func.py`, commit. Minimise the change first: in `initCutsceneAudioChannels` the permuter's second-pass
  edit only matched after an edit from its first pass was taken out again. With `--seed`, the candidate's `diff.txt`
  is relative to the earlier candidate, not to the draft in the repo.
- After a `--seed` pass, compare the final candidate's function with the repo draft, not only `diff.txt`: the match
  can need an edit from each pass (`cockpitModelNpcHandler`: 2 and 14 with one edit, 0 with both). The same
  comparison catches undefined behaviour carried over from the seed (`updatePlayerAtStCameraFollow`, rejected).
- A score-0 candidate that `check_func.py` still scores above 0 may only be missing rodata. Read the `PROBLEM:`
  lines: an `extern` constant whose word belongs to the function's own rodata has to become a literal
  (`findModelAnimKeyframeByPhase`: permuter 0, check 2, match with `4096.0f`).
- A result that stops at one register pair (permuter score 5 or 10) is worth ten minutes by hand: try the candidate's
  edits one at a time against the repo draft.
- Leave drafts whose permuter score improved but did not reach zero as they are in the repo. The candidates stay in
  `~/permuter_runs/` for a later seeded pass.
- What to expect: on the pilot's drafts the first pass matched 9; a second, seeded 40-minute pass over the 20 that
  were left gave 3 more at score 0, 1 finished by hand from a permuter result, and 1 by hand analysis. Later batches
  (600 s, then seeded 2400 s and 5400 s) left many drafts unmoved; a draft three seeded passes leave short of 0
  (best 115 to 395 on the permuter's scale) goes to a worker instead.
- `permute_drafts.py` only recognises the standard draft shape (the `// NON_MATCHING` comment directly after
  `#if 0`, LF line endings). Hand-made drafts in other shapes are not picked up.

## What is known not to work

The worker-side list is in the brief ("Known dead ends"). For the orchestrator:

- Changing a file's compiler or flags to fix one function. Every file is built with one setting; `--try-compilers`
  on a single function is only useful for files with no C in them yet.
- Longer permuter runs on a draft that did not move at all in 40 minutes, or on one with a missing or extra
  instruction.
- A symbol size in `symbol_files` to fold a `sym+N` label or to split a bss block: use `addend:` reloc lines.

## Cost and usage limits

- A breadth-style worker (a file of small functions) took 10 to 30 minutes and 200k to 460k tokens as the harness
  reported it, for about 8 matches and 3 to 4 drafts; files with many functions under 200 instructions did best.
  Workers on drafts and large functions produce far fewer matches each, with most of the output being lower scores
  and better notes; giants were the exception (one match per worker in most waves).
- Twelve workers in parallel used up the 5-hour usage limit in about an hour. When that happens every running worker
  dies mid-edit, leaving its file in whatever state the last edit left it. A smaller pool (four to six) loses less
  work to each interruption and costs the same in total.
- A worker caught by a usage limit shows as running and resumes when usage resets. Leave it, and check `git status`
  on its file before assuming anything. To resume one, send it a message (do not start a new agent on the same file)
  and tell it explicitly that it has a full budget: two resumed workers assumed they were out of time and stopped
  early.
- Naming waves: a phase 1 naming worker took 3 to 6 minutes and 120k to 270k tokens; phase 2 about the same. Five to
  ten per wave stayed under the limit except once (wave 4/6 overlapping); the six caught were resumed with a message
  and finished.
