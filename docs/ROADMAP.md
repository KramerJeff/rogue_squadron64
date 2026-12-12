# Roadmap

What is left to do, in order. The current numbers come from `tools/match_queue.py` and `tools/depth_queue.py`;
what was done, and how, is in [`HISTORY.md`](HISTORY.md). How to match a function is in
[`matching/WORKER_BRIEF.md`](matching/WORKER_BRIEF.md), how to run workers in
[`matching/HANDOFF.md`](matching/HANDOFF.md), and the code-quality work list is
[`code_audit/ISSUES.md`](code_audit/ISSUES.md).

## Where it stands (2026-12-12)

- **1 of the 2,216 functions in the C files is left in assembly**: `mat3x3InverseInto` (`math_vec_trig.c`, 133
  instructions, draft at score 12). Its notes are in the per-file report under
  [`matching/reports/`](matching/reports/). `macHandleActive` (`musyx_synth.c`, 2026-12-07) and
  `destroyCutsceneEntryEmitter` (`cutscene_player.c`, 2026-12-12) matched with owner-approved tricks built on a
  union-constructor clobber (`HISTORY.md`, "macHandleActive" and "destroyCutsceneEntryEmitter").
- Every C file matches and the ROM hash matches. The README's progress table has the per-segment numbers.
- Both code audits are done; [`code_audit/ISSUES.md`](code_audit/ISSUES.md) lists what is still open.

## Phases

| Phase | What | Status |
|---|---|---|
| 0 | Baseline: fresh split, build, refs, `check_all.sh` | Done 2026-11-29 |
| 1 | Audit fixes from the first audit | Done 2026-11-29 to 11-30 (1f) |
| 2 | Breadth: every small function in C or drafted | Done 2026-11-29 (then folded into the depth waves) |
| 3 | Depth: drafts and 201-800 instruction functions | Done 2026-11-29 to 12-04 (waves 1-20, MusyX wave) |
| 4 | Second code audit (`tools/audit/`, P8, trick inventory, sanitizers, emulator boot) | Done 2026-12-06 |
| 5 | Giants (over 800 instructions) | Done 2026-11-30 to 12-06: 50 of 51 match |
| 6 | Beyond functions | Open (below) |

The phases overlapped (giants were taken from depth wave 4 on). Each wave, its results and lessons are logged in
[`HISTORY.md`](HISTORY.md).

## What is left

In rough order of value.

1. **The open items in `ISSUES.md`.**
   - Section 5: five questions that need an emulator measurement (whether the 192-context NPC pool ever fills,
     World Devastator children outliving it, the menu format worker's reply race, heap exhaustion in the object
     pool). Each row says what to measure.
   - Section 6 (declaration mismatches), C15, C20 and the B11 leftovers are done (2026-12-07): the generated
     [`code_audit/declaration_mismatches.md`](code_audit/declaration_mismatches.md) is empty. One call keeps a cast
     function pointer because the original files disagreed (`load_hmt_and_hob`'s `0x8000` in `hangar_scene.c`, C20).
     Call sites that still pass a differently typed pointer without a cast warn under `-W`; that belongs with section 7.
   - Section 7 (portability to current compilers): the clang warnings.
   - The 23 `TODO(revisit)` matching tricks (ISSUES section 11): the two kept with an owner decision and the
     identical-arms branches.
2. **The last draft, `mat3x3InverseInto`.** Only a new idea is worth a session. Tried without success: a
   whole-file compiler and flag sweep (96 settings), a 4,044-variant search over shared temporaries (best 24 with the
   `neg.s` kept), and 512 clobber variants (gcc 2.7.2 gives a one-float union or struct an integer mode, so the
   clobber lands on an integer copy and costs an `mfc1`). Untested: building the 13 matrix functions from
   `mat3x3InverseInto` to `buildRotationMatrixZ` as their own file without `-ffast-math` (they all match that way,
   but it needs unpadded placement in the linker script and an owner decision).
3. **Phase 6, beyond functions.** Not needed for "every function in C", but needed for a finished project:
   - Names and documentation: see [the plan below](#naming-and-documentation-plan).
   - Data and bss in C instead of splat's assembly.
   - ~~libultra~~: done 2026-12-07. The build compiles libultra 2.0I (`libultra_rom`, IDO 5.3) from `ultralib`
     sources, all 121 files (`HISTORY.md`, "libultra from source").
   - The four hand-written assembly blocks in `main` stay assembly; document them.
   - Asset extraction for the data blob, using the format notes in `docs/` (the section 5 investigators' parsers
     for cutscene, HOB and DAT files, in `~/rs64_work/s5*/` in WSL, are a start).
   - The zlib version question in the README.

## Naming and documentation plan

Written 2026-12-06. The code matches; the goal now is code a person can read. This is phase 6's first item and can
run beside the ISSUES work, but not at the same time as anything else that edits `src/`.

### Where it stands

Measured with `python3 tools/naming_progress.py` (it counts the `D_*` names in the linker map, so its numbers
differ from the first estimate written with this plan):

| What | Before wave 0 | After wave 8 |
|---|---:|---:|
| Data symbols still named `D_*` (linker map) | 2,168 | 506 |
| ... of those referenced from `src/` or `include/` | 1,766 | 106 |
| Functions still named `func_*` (referenced from C) | 237 | 6 |
| `unkXX` struct fields (headers) | 616 | 115 |
| `unkXX` struct fields (`.c` files) | 20,207 | 2,940 |
| `argN` parameters in `.c` files | 12,034 | 87 |

`naming_progress.py --top 40` lists the most-referenced `D_*` globals left, and `--files <c files>` the `D_*` and
`func_*` names those files own (the file that defines a function, else the file that uses a global most). Wave 0
named 29 of the 30 most-referenced globals (`gLevelTerrain`, `gNpcCategoryHeads`, `gDisplayListHead`,
`gFrameRenderState`, `gMissionDifficulty`...); `D_main_bss_80138058`, a dummy argument nothing reads, stays.

All nine waves were done on 2026-12-06/07 (`HISTORY.md`, "Naming waves"; how to run one: `matching/HANDOFF.md`, "A
naming wave"). What is left is mostly what names cannot fix:

- **Not names but code or types.** Fields that need a type change (packed medals in `account_data` 0x06-0x0A,
  `SeqInstance.unk110[6]`, `hud_struct.unknown_words208`, `CutsceneEntry.unk0BC`, the `CraftShadow` mesh blocks as real
  embedded structs); symbols that are aliases into arrays (`D_menu_overlay_800CD774` is `gHangarCamWatchPositions -
  0xC`, `D_cinematic_overlay_800B09C4` is `&gCutsceneRenderLists[1]`, the overlapping preset-mode tables at
  `0x8003775C`/`0x8003776C`); `GameSettings.languageSelect` at the wrong offset (the code uses 0xA8) and
  `inner_player_struct.cockpitNpcSlot` really at 0x28E; the unused stale `D_main_bss_801375D8_type` in `dat.h`.
- **File names** older than what the files turned out to be (README, "Code architecture"): `cinematic_camera`
  (tow cable), `unidentified_0E4C70` (static structures), `hangar_display_npc` (cockpit model),
  `npc_mounted_animation` (music zones), `textured_effect_npcs` (World Devastator), `craft_select_menus` (bridge
  level select), `model_viewer` (intro crawl), `player_hud_tracking` (controller input and demo playback).
- **Left on purpose:** rodata constants of functions still in assembly, padding words, write-only globals, the
  hand-written entry segment's two names, and the `unkXX` that nothing reads.

### Conventions

- **Globals:** `gCamelCase` (as `gGameSettings`, `gMusyXActiveFlag`). Tables may drop the `g` when the existing
  names already do (`playerCraftHobObjectNames`).
- **Functions:** `lowerCamelCase`, starting with a verb (the existing style). **Struct tags:** `PascalCase`.
  **Fields, parameters, locals:** `lowerCamelCase`. **Enum values and macros:** `UPPER_SNAKE_CASE`.
- **SDK names win.** Where a symbol is a known libultra, zlib or MusyX one, use that name (`osMemSize`, the
  GameCube MusyX field names in [`HISTORY.md`](HISTORY.md#musyx-wave-2026-12-04)).
- **Name what the code shows.** A name must follow from what the code does with the value (who writes it, who
  reads it, its units). When only part is known, name that part (`sceneViewSlots`, not `cameraManager`). When
  nothing is known, keep `D_*` / `unkXX`. A wrong name costs more than an unnamed one.
- **No mapping table.** An old name is derivable: `D_<segment>_<address>` is the address in the symbol file. Commit
  messages list each batch's renames.
- Names are unique across the game (no static duplicates), never a C keyword or libc name, and never equal to a
  header file name (see CLAUDE.md on file names).

### How a rename is applied

Only the orchestrating session applies renames, one batch at a time, with no worker editing:

1. **Symbol file:** add or change the entry `newName = 0xADDRESS; // was D_...` in `symbol_files/<segment>.txt`.
2. **Source:** replace the old name with the new one, whole words only, in `src/`, `include/`,
   `provisional.ld`, `reloc_addrs.txt` and `docs/` (except `HISTORY.md`, which keeps the names of its time).
   `tools/rename_symbols.py old=new ...` (or `--file`) does steps 1 and 2 and refuses a name that
   already exists.
3. **Re-split** (`splat split roguesquadron.yaml`; restore `roguesquadron.ld` and `undefined_syms_auto.txt`), then
   delete `build/src` and `build/asm` so no stale objects survive.
4. **Gate:** `make`, sha1 (a pure rename never changes a byte), `check_func.py --snapshot`, `check_all.sh` with 0
   failing, `audit.py decls`. Relocation names change, so the snapshot must follow the hash check.

Struct fields, parameters and locals need no symbol file: they are plain C edits, checked with `check_func.py` per
file (`OBJECT MATCH`; names never change code).

### Who does what

- **Workers propose, the orchestrator applies** ([`matching/NAMING_BRIEF.md`](matching/NAMING_BRIEF.md) is the worker brief). A worker gets one subsystem (a list of files) and works read-only:
  for each `D_*` global and `func_*` function the subsystem owns, it reads every use and returns a table
  `old | new | one line of evidence`, plus names for the struct fields of that subsystem's types. The orchestrator
  reviews the tables (collisions, conventions, weak evidence), applies the globals in one batch per wave, then lets
  the workers rename fields, parameters and locals in their own files.
- **Documentation goes with the names.** In the same wave, each worker writes a top-of-file comment for each of its
  files (what the file does, its main structs and entry points, two to six lines), and corrects the subsystem's note
  in `docs/` (`npc_stuff`, `hud_stuff`, `menus`...) where the names make it clearer. The README's "Code architecture"
  section is updated at the end.

### Waves

Each wave is one subsystem (or a group of small ones), sized for five to eight workers.

| Wave | Scope |
|---|---|
| 0 | Conventions agreed; `tools/rename_symbols.py`; this plan's numbers re-measured; the 30 most-referenced globals named by the orchestrator (they cross every subsystem) |
| 1 | Rendering: display lists, frame state, materials, textures, mesh objects, camera and scene slots |
| 2 | Terrain and level data: HMP grid, DAT files, level config, sky |
| 3 | NPC system: slots, contexts, update handlers, spawning, cues |
| 4 | Player crafts and physics, HUD, targeting |
| 5 | Audio: MusyX synth, song sequencer, voices, speech |
| 6 | Menus, hangar, save data, controller |
| 7 | Cinematics, mission flow and objectives |
| 8 | Leftovers: whatever `D_*`, `func_*` and `unkXX` remain; field names in headers last used as `unkXX` |

A wave is done when its subsystem has no `D_*` or `func_*` name left that the code makes clear, every file has its
top comment, and the gate passes. Progress is measured with the counts above (a short script in wave 0).

## The gate

Run at the end of every wave and before every commit that touches more than one source file:

```
make -j10 && sha1sum build/tyler.z64       # ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d
python3 tools/check_func.py --snapshot     # only after the hash matched
bash tools/check_all.sh                    # 0 failing
python3 tools/audit/audit.py decls --touching <touched files> --fail-on-high
```
