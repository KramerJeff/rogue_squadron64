# Roadmap

What is left to do, in order. What was done, and how, is in [`HISTORY.md`](HISTORY.md). How to match a function is in
[`matching/WORKER_BRIEF.md`](matching/WORKER_BRIEF.md), how to run workers in
[`matching/HANDOFF.md`](matching/HANDOFF.md), and the code-quality work list is
[`code_audit/ISSUES.md`](code_audit/ISSUES.md).

## Where it stands (2026-12-23)

- **All 2,216 functions in the C files are in C and match**, and so do the game's data and bss. The ROM hash matches.
- libultra is built from source. The hand-written assembly in `main` stays assembly
  ([`hand_written_asm`](hand_written_asm/hand_written_asm.md)).
- The build unpacks the data blob to files and packs it back. `tools/convert_images.py` writes the images as PNG.
- Both code audits, the naming waves (0 to 9) and the simplification pass are done.

## What is left

In rough order of value.

1. **The open items in `ISSUES.md`.**
   - Section 5: six open questions. Most need an emulator measurement (whether the 192-context NPC pool ever fills,
     World Devastator children outliving it, the menu format worker's reply race, heap exhaustion in the object pool).
     Each row says what to measure.
   - Section 5, "Left from the data and bss wave" and "Left from naming wave 9": small tidy-ups.
   - Section 7 (portability to current compilers): the clang warnings.
   - Section 11: the 23 `TODO(revisit)` matching tricks.
2. **Other format converters**: HOB/HMT models to glTF, sound to WAV, text. One format at a time, from the format notes
   in `docs/`. The section 5 parsers for cutscene, HOB and DAT files, in `~/rs64_work/s5*/` in WSL, are a start.
3. **The zlib version question** in the [README](../README.md#notes-on-zlib).

The native port is not part of this repository. It lives in
[rogue_squadron64_port](https://github.com/KramerJeff/rogue_squadron64_port).

## Naming and documentation plan

The waves are done ([`HISTORY.md`](HISTORY.md#naming-waves-2026-12-06); how to run one:
[`matching/HANDOFF.md`](matching/HANDOFF.md#a-naming-wave)). The rules below still apply to every new name.
`python3 tools/naming_progress.py` counts the generated names that are left. Most of them stay on purpose: padding
words, instruction words split as data, write-only globals, constants that only hand-written assembly reads, the two
names in the hand-written entry segment, and `unkXX` fields that nothing reads.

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

## The gate

Run at the end of every wave and before every commit that touches more than one source file:

```
make -j10 && sha1sum build/tyler.z64       # ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d
python3 tools/check_func.py --snapshot     # only after the hash matched
bash tools/check_all.sh                    # 0 failing
python3 tools/data_queue.py --check        # exit 0
python3 tools/audit/audit.py decls --touching <touched files> --fail-on-high
```
