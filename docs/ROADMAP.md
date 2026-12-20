# Roadmap

What is left to do, in order. The current numbers come from `tools/match_queue.py` and `tools/depth_queue.py`;
what was done, and how, is in [`HISTORY.md`](HISTORY.md). How to match a function is in
[`matching/WORKER_BRIEF.md`](matching/WORKER_BRIEF.md), how to run workers in
[`matching/HANDOFF.md`](matching/HANDOFF.md), and the code-quality work list is
[`code_audit/ISSUES.md`](code_audit/ISSUES.md).

## Where it stands (2026-12-12)

- **All 2,216 functions in the C files are in C.** The last, `mat3x3InverseInto` (`math_vec_trig.c`), matched on
  2026-12-12 with no trick, once the file was built without `-ffast-math` (`HISTORY.md`, "mat3x3InverseInto").
  `macHandleActive` (`musyx_synth.c`, 2026-12-07) and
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
| 6 | Beyond functions | Open (below); data and bss in C done 2026-12-13 |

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
2. ~~The last drafts~~: done 2026-12-12. No `INCLUDE_ASM` of a real function is left.
3. **Phase 6, beyond functions.** Not needed for "every function in C", but needed for a finished project:
   - Names and documentation: see [the plan below](#naming-and-documentation-plan).
   - ~~Data and bss in C instead of splat's assembly~~: done 2026-12-13 (`HISTORY.md`, "Data and bss in C"). All
     game data, rodata and bss in `main`, the three overlays and `zlib` is defined in C and linked from the C
     objects. Left in splat's assembly on purpose: libultra's (built from `ultralib`), the data of the hand-written
     blocks (`8F970`'s bss, `main/A2360`, `A2380`, `A2390`) and `main/381C0`, an unreferenced 0x60-byte table whose
     owner the link order cannot decide (`matching/HANDOFF.md`, "Orphans left in assembly"). A small tidy-up followed
     (a stricter `data_queue.py --check`, shared declarations, duplicate includes); its leftovers are in
     `code_audit/ISSUES.md`, "Left from the data and bss wave".
   - ~~libultra~~: done 2026-12-07. The build compiles libultra 2.0I (`libultra_rom`, IDO 5.3) from `ultralib`
     sources, all 121 files (`HISTORY.md`, "libultra from source").
   - ~~The hand-written assembly blocks in `main`~~: documented 2026-12-12 in
     [`hand_written_asm`](hand_written_asm/hand_written_asm.md). They stay assembly.
   - ~~Unpacking the data blob~~: done 2026-12-13 (`HISTORY.md`, "Asset extraction"). The build unpacks the blob into
     `assets/blob/` (804 files) and packs it back; edited files repack. Left from its review: a missing `zz/` file
     gives a traceback, `make` does not notice a deleted asset file, the docs do not give the ~36 KB of free space,
     and no test has nested directories.
   - ~~Images to PNG~~: done 2026-12-13 (`HISTORY.md`, "Image converter"). `tools/convert_images.py` converts the HMT
     textures (with the Naboo Starfighter's, decrypted 2026-12-13) and the full-header image files. Left: partial-header fonts and medals, raw backdrops, terrain `tex`,
     and the review's small items
     (odd-width keyed I4 skew, NULL offsets, stale outputs; listed in its HISTORY entry).
   - Other format converters (HOB/HMT models to glTF, sound to WAV, text), one format at a time, using the format
     notes in `docs/` (the section 5 investigators' parsers for cutscene, HOB and DAT files, in `~/rs64_work/s5*/` in
     WSL, are a start).
   - The zlib version question in the README.
4. **A native port for the AYN Thor** (design: `superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`,
   milestones 0 to 8). Milestone 1 is done (2026-12-13, `HISTORY.md`, "Thor port milestone 1"): all 157 game C
   files compile with clang into `rs64_game`, and [`port/undefined_symbols.md`](port/undefined_symbols.md) lists
   the 222 symbols still needed (62 libultra, 49 hand-written assembly, 69 rodata still in assembly, 29 linker, 9
   libc, 4 other). Milestone 0 is done (2026-12-14, `port/thor_display_probe.md`): the bottom screen is its own display, a `Presentation` shows on it, one GL context draws to both, and both run at 60 Hz.
   Milestone 2a is done (2026-12-13, `HISTORY.md`, "Thor port milestone 2a"): port code replaces libultra and
   `build/native/rs64` boots headless from the ROM through the save-data load; 86 symbols remain (4 libultra, 47
   hand-written assembly, 4 rodata in assembly, 20 linker, 9 libc, 2 other). Next: 2b, audio (the MusyX
   hand-written assembly, the 47 above), and 2c, the renderer and a window up to the title screen. The headless boot
   also runs on the Thor itself (arm64 NDK build over `adb`).
   Milestone 2c is done (2026-12-14, `HISTORY.md`, "Thor port milestone 2c"): the Factor 5 microcode runs in C and
   draws through OpenGL ES 3; the title screen matches a real N64 capture on the desktop and renders on the Thor.
   95 patches; 53 symbols remain (4 libultra, 21 hand-written assembly, 0 rodata in assembly, 19 linker, 7 libc,
   2 other). The guesses still open are in `port/open_guesses.md`.
   Milestone 2b is done (2026-12-14, `HISTORY.md`, "Thor port milestone 2b"): MusyX, its audio microcode and the GSM
   speech decoder run in C; the intro and title music play and the owner judged them by ear against a real N64.
   99 patches; 37 symbols remain (4 libultra, 5 hand-written assembly, 0 rodata in assembly, 19 linker, 7 libc,
   2 other).
   Milestone 3a is done (2026-12-17, `HISTORY.md`, "Thor port milestone 3a"): gamepad, keyboard and scripted
   input; the menus from the title to the hangar launch; the lighting, spline and display-list routines in C; a
   render thread; overlay restores. 100 patches; 35 symbols remain (4 libultra, 3 hand-written assembly, 0 rodata in
   assembly, 19 linker, 7 libc, 2 other). Next: 3b, the attract demo's mission draws.
   Milestone 3b is done (2026-12-18, `HISTORY.md`, "Thor port milestone 3b"): the attract demos play through the
   level cutscene into the mission and draw terrain, sky, models, fog, the radar and the HUD; the recorded input
   replays the same way each run. 123 patches; 29 symbols remain (2 libultra, 3 hand-written assembly, 0 rodata in
   assembly, 15 linker, 7 libc, 2 other). The demo golden image waits for the owner's N64 capture. Next: 3c, a
   mission flown by hand (ask the owner for a hand-flown mission frame and the results screen before its goldens).
   Milestone 3 is done (2026-12-19, `HISTORY.md`, "Thor port milestone 3"). 3c: level 0 is played by hand from a
   fresh save through pause, quit, game over, mission complete, the extro and the results screen back to the bridge.
   The owner flew it on the Thor app (build 678bab4) and found nothing to fix. 3d: every level loads to its first
   mission frames, and the Naboo Starfighter unlocks. 130 patches; 10 symbols remain (2 libultra, 0 hand-written
   assembly, 0 rodata in assembly, 0 linker, 6 libc, 2 other). The `mission`, `results` and `demo` golden images
   wait for the owner's N64 captures.
   Milestone 4 is done (2026-12-20, `HISTORY.md`, "Thor port milestone 4"): the audio microcode, MusyX, GSM speech
   and SDL output were all in C by 2b and the cutscene fix; the last gap, 3D sound's float conversions, now behaves as
   on the N64. The owner heard music, effects and voices on the Thor with no stutter. Milestone 5 is done but for
   Task 8's tabled owner checks (`port/thor_app.md`, "Task 8 checks still to run"); Task 6 (lid, Home, resume)
   passed on the Thor.
   Milestone 6 is done (2026-12-20, `HISTORY.md`, "Thor port milestone 6"): the bottom screen shows the radar,
   objectives, shields, lives and weapon, and the top screen drops them. The owner checked it on the Thor, including
   lid close and Home, and re-checked it after the fixes ("worked great"; `port/thor_app.md`, "Milestone 6").
   Next: to be decided with the owner.

## Naming and documentation plan

Written 2026-12-06. The code matches; the goal now is code a person can read. This is phase 6's first item and can
run beside the ISSUES work, but not at the same time as anything else that edits `src/`.

### Where it stands

Measured with `python3 tools/naming_progress.py` (it counts the `D_*` names in the linker map, so its numbers
differ from the first estimate written with this plan):

| What | Before wave 0 | After wave 8 | After the data wave | After wave 9 |
|---|---:|---:|---:|---:|
| Data symbols still named `D_*` (linker map) | 2,168 | 506 | 379 | 331 |
| ... of those referenced from `src/` or `include/` | 1,766 | 106 | 297 | 249 |
| Functions still named `func_*` (referenced from C) | 237 | 6 | 6 | 5 |
| `unkXX` struct fields (headers) | 616 | 115 | 118 | 109 |
| `unkXX` struct fields (`.c` files) | 20,207 | 2,940 | 2,788 | 648 |
| `argN` parameters in `.c` files | 12,034 | 87 | 96 | 82 |

The data wave raised the "referenced" count: its `D_*` definitions moved into C. Wave 9 found almost all of them
are padding, instruction words split as data, write-only bss, or compiler constants that only `8F970.s` reads.

`naming_progress.py --top 40` lists the most-referenced `D_*` globals left, and `--files <c files>` the `D_*` and
`func_*` names those files own (the file that defines a function, else the file that uses a global most). Wave 0
named 29 of the 30 most-referenced globals (`gLevelTerrain`, `gNpcCategoryHeads`, `gDisplayListHead`,
`gFrameRenderState`, `gMissionDifficulty`...); `D_main_bss_80138058`, a dummy argument nothing reads, stays.

All nine waves were done on 2026-12-06/07, and a tenth (wave 9, leftovers after the data wave) on 2026-12-13
(`HISTORY.md`, "Naming waves"; how to run one: `matching/HANDOFF.md`, "A naming wave"). What is left is mostly what
names cannot fix (what wave 9 left is in `code_audit/ISSUES.md`, "Left from naming wave 9"):

- ~~**Not names but code or types**~~: done 2026-12-12 (`HISTORY.md`, "Housekeeping batch"). `account_data.packedMedals`,
  `CutsceneEntry` (emitter, volume, glow), the `CraftShadow` blocks (`hob.h` structs), `SaveDataBody.unlockBits` (byte 5 is the language).
  The alias symbols, `SeqInstance.unk110[6]` and `cockpitNpcSlot` had been settled earlier; `GameSettings.languageSelect`
  at 0x06 was right all along, and `hud_struct.unknown_words208` is an `unkXX` nothing reads.
- ~~**File names** older than what the files turned out to be~~: done 2026-12-12 (`HISTORY.md`, "Housekeeping
  batch").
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
