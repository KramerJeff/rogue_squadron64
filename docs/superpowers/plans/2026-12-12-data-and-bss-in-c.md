# Data and bss in C Implementation Plan

> **Done 2026-12-13** (`docs/HISTORY.md`, "Data and bss in C"). Kept as a record. `tools/data_owners.txt` and the list and
> `--propose` modes of `tools/data_queue.py` were removed on 2026-12-23.

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Move every game `.data` and `.bss` object that splat still emits as assembly into the C file that owns it, and keep the ROM byte-identical.

**Architecture:** First teach `check_func.py` to test a file's new data against the splat object it replaces, so each file gets a red/green check without a full build. Then convert in waves: overlays (one asm object per file, already named for its owner), then main's single-owner data, then main's bss blobs, which must first be split by owner. The orchestrator flips the yaml and `provisional.ld` for each wave and runs the hash.

**Tech Stack:** SN gcc 2.8.1 / 2.7.2 (`cc1n64` under wibo), `tools/modern-asn64.py`, splat 0.41.1, GNU ld with `provisional.ld`, Python 3 tools in WSL.

**Spec:** `docs/ROADMAP.md`, "What is left", item 3: "Data and bss in C instead of splat's assembly." The sizes below come from the 2026-12-12 inventory of `build/tyler.elf.map`.

## Global Constraints

- `sha1sum build/tyler.z64` must print `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d` after every wave.
- `bash tools/check_all.sh` must end in `0 failing` after every wave.
- Never change a file's compiler or flags to fix its data.
- No inline assembly. Never define symbols or data in an `__asm__` block.
- Do not rename functions or globals. Keep splat's names (`D_main_800377C0`, `junk_800A5122`) unless a name already exists in a header.
- Never write code comments, except the required `// original game bug, kept to match: ...` form.
- Keep LF line endings.
- Work on branch `claude/data-bss`, never on `master`. A Sonnet agent does all git work, on the Windows side only.
- Commit one C file at a time with its report: `git add src/<seg>/<file>.c docs/matching/reports/<file>.md`. Message style: `Move <what> data and bss into C in <segment>/<file>`.
- The orchestrator alone edits `roguesquadron.yaml`, `provisional.ld`, `symbol_files/`, `reloc_addrs.txt`, `include/`, `Makefile` and `tools/`, and only when no worker is running. While a worker is editing, never run `make`, `splat`, `--snapshot`, `try_enable_drafts.py` or the permuter.
- Headers declare globals with `extern` only. A definition without `extern` in a header becomes a `.comm` in every file that includes it.
- Leave alone: `gspF3DEXMainData` and `aspMainData` (`databin` microcode), the libultra data (built from `ultralib`), and the hand-written assembly segments.

## Scope (from the inventory)

| Group | Objects | Bytes |
|---|---|---|
| mission_overlay `.data`, named for owner | 32 | 0x2A70 |
| mission_overlay `.bss`, named for owner | 13 | 0x1210 |
| menu_overlay `.data` / `.bss`, named for owner | 5 / 6 | 0x10B0 / 0x2BF0 |
| cinematic_overlay `cutscene_player` `.data` / `.bss` | 1 / 1 | 0x1290 / 0x15B0 |
| main `.data`, one owner each | 17 | about 0x2C00 |
| main `.bss` blobs, several owners each | 11 | about 0x40000 |
| Orphans (no C user found) | 7 | see Task 9 |

## Review Focus

- **Split-blob boundaries.** Each input section in `provisional.ld` is `SUBALIGN(16)`, so a file boundary placed inside a bss blob off a 16-byte line shifts every later byte. The per-file check cannot see this; `data_queue.py --check` must reject a range whose start is not 16-aligned or that does not tile its object exactly (Task 2).
- **Stale linker-script addresses.** A converted symbol left in `undefined_syms_auto.txt` or `undefined_funcs_auto.txt` is a linker-script assignment that silently overrides the C definition, so a misplaced object still links to the right address. `data_queue.py --check` must fail when a C-defined data symbol is still assigned there (Task 2).
- **Bss order inside one file.** `modern-asn64.py` emits file-local `.lcomm` symbols first, then globals, in definition order, and 8-aligns any object over 4 bytes. A file whose original mixes statics after globals cannot use `static` there. The checker must compare symbol offsets, not only section size (Task 1 test `test_bss_symbol_offsets_compared`).
- **Strings reached through data.** A table that points at strings makes those strings this file's `.rodata`. Leaving the `INCLUDE_RODATA` line and writing the literal emits them twice. The checker must compare relocation targets in `.data` by section and offset (Task 1 test `test_data_relocation_to_rodata_compared`).
- **Cross-segment users.** Main data used by overlay files (`9EAE0`, `9F850`, `80130B10`, `80130BD0`) must stay global with an `extern` in a shared header; the overlay files must still pass `check_func.py` after the header change (`check_all.sh` each wave).

---

### Task 1: Data-aware reference in `check_func.py`

**Files:**
- Create: `tools/data_owners.txt`
- Modify: `tools/check_func.py`
- Test: `tools/test_check_func_data.py`

**Interfaces:**
- Produces: `tools/data_owners.txt`, one line per absorbed piece: `<asm object> <start> <end> <C file>`, for example `asm/data/main/38250.data.o 0x0 0x170 src/main/display_list_builder.c`. Hex offsets into the object's section; `end` exclusive. An overlay object named after its file needs no line: `asm/data/<seg>/<file>.{data,bss}.o` is absorbed by `src/<seg>/<file>.c` by default.
- Produces: in `check_func.py`, `absorbed_pieces(src: str) -> list[tuple[str, str, int, int]]` returning `(section, ref_object_path, start, end)` in link order, and `expected_section(ref, src, sec) -> (bytes, relocs, symbols)`: the ref C object's own section followed by each absorbed piece, each piece padded to 16 bytes first as the linker would.
- Produces: `--snapshot` also copies `build/asm/data/**/*.o` to `build/ref/asm/data/`.

- [ ] **Step 1: Write the failing tests** in `tools/test_check_func_data.py`, `unittest` style like `tools/test_modern_asn64.py`. Each test assembles tiny `.s` fixtures with `mips-linux-gnu-as -EB -mabi=32 -G0` into a temp `build/ref` tree and runs `check_func.py`'s comparison on them:
  - `test_absorbed_data_matches`: ref C object with empty `.data`, ref asm object with `.word 1, 2`, candidate with `.word 1, 2` in `.data` → no `.data` problem.
  - `test_absorbed_data_differs`: candidate `.word 1, 3` → problem text starts `.data: first difference at +0x4`.
  - `test_bss_symbol_offsets_compared`: asm `.bss` defines `a` at 0 and `b` at 8; candidate has `b` at 0 and `a` at 8 → a symbol-offset problem naming `a`.
  - `test_data_relocation_to_rodata_compared`: asm `.data` word relocated to `.rodata+0x10`; candidate to `.rodata+0x14` → a `.data` difference.
  - `test_owner_range_line`: a `data_owners.txt` line `x.bss.o 0x10 0x30 src/main/f.c` makes the expected `.bss` size 0x20.
  - `test_default_owner_by_name`: `asm/data/mission_overlay/tow_cable.bss.o` is absorbed by `src/mission_overlay/tow_cable.c` with no line.

- [ ] **Step 2: Run the tests and see them fail**

Run: `python3 tools/test_check_func_data.py`
Expected: FAIL (`absorbed_pieces` not defined).

- [ ] **Step 3: Implement `absorbed_pieces`, `expected_section` and the snapshot copy in `tools/check_func.py`**, and use `expected_section` in `compare_data_section` and `compare_symbols` for `.data` and `.bss`. When no piece is absorbed, behaviour is exactly as today.

- [ ] **Step 4: Run the tests and see them pass**

Run: `python3 tools/test_check_func_data.py`
Expected: OK.

- [ ] **Step 5: Confirm nothing else moved**

Run: `make -j10 && sha1sum build/tyler.z64 && python3 tools/check_func.py --snapshot && bash tools/check_all.sh`
Expected: the hash above, then `0 failing`.

- [ ] **Step 6: Commit** `tools/check_func.py tools/test_check_func_data.py tools/data_owners.txt` with message `Let check_func compare a file's data against the splat object it absorbs`.

### Task 2: `tools/data_queue.py`

**Files:**
- Create: `tools/data_queue.py`
- Test: `tools/test_data_queue.py`

**Interfaces:**
- Consumes: `tools/data_owners.txt` (Task 1), `build/tyler.elf.map`, `asm/data/**`.
- Produces: `python3 tools/data_queue.py` prints each remaining game data/bss object: section, segment, address, size, symbol count, owner (from the default rule or `data_owners.txt`, else `?`), and the C files that reference its symbols. `--check` exits 1 and names the problem when a range is not 16-aligned, ranges of one object overlap or leave a gap, an owner file does not exist, or a symbol defined in a C file's `.data`/`.bss` is still assigned in `undefined_syms_auto.txt` or `undefined_funcs_auto.txt`. `--propose <object>` prints candidate split offsets: 16-aligned offsets where no symbol spans, with the referencing files on each side.

- [ ] **Step 1: Write the failing tests** in `tools/test_data_queue.py`, with a fixture map snippet, a fixture `.s` and a fixture owners file:
  - `test_lists_object_with_default_owner`: `asm/data/mission_overlay/tow_cable.bss.o` of size 0x60 lists owner `src/mission_overlay/tow_cable.c`.
  - `test_check_rejects_unaligned_range`: a line `x.bss.o 0x0 0x18 ...` → exit 1, message contains `not 16-aligned`.
  - `test_check_rejects_gap`: ranges `0x0 0x10` and `0x20 0x40` of a 0x40 object → exit 1, message contains `gap at 0x10`.
  - `test_check_rejects_stale_assignment`: symbol `gFoo` defined in a C object's `.bss` and present as `gFoo = 0x8010D200;` in the fixture `undefined_syms_auto.txt` → exit 1, message contains `gFoo`.
  - `test_propose_skips_spanning_symbol`: symbols at 0x0 (size 0x18) and 0x20 → proposes 0x20, not 0x10.

- [ ] **Step 2: Run them and see them fail**

Run: `python3 tools/test_data_queue.py`
Expected: FAIL (script missing).

- [ ] **Step 3: Implement `tools/data_queue.py`.** Map input lines look like ` .data  0x800375c0  0x60 build/asm/data/main/381C0.data.o`; when the section name is long, the address, size and path wrap onto the next line. Skip `libultra`, `main_bss.bss` and zero-size entries. Symbols come from the `dlabel` lines of the matching `asm/data/**/*.s`. Search symbol users with one pass per C file over a combined regex, not one regex per symbol: the scratch version took over two minutes.

- [ ] **Step 4: Run them and see them pass**

Run: `python3 tools/test_data_queue.py && python3 tools/data_queue.py --check`
Expected: OK, then exit 0 on the current tree.

- [ ] **Step 5: Commit** `tools/data_queue.py tools/test_data_queue.py` with message `Add data_queue.py to list and check the data still in assembly`.

### Task 3: Pilot on `mission_overlay/tow_cable`, and write the procedure

**Files:**
- Modify: `src/mission_overlay/tow_cable.c`, `include/mission_overlay/tow_cable.h` if it declares these symbols
- Modify: `roguesquadron.yaml` (lines `[0x0010A270, data, "mission_overlay/tow_cable"]` and `{type: bss, vram: 0x8010B6E0, name: "mission_overlay/tow_cable"}` become `.data` / `.bss`)
- Modify: `provisional.ld` (replace `build/asm/data/mission_overlay/tow_cable.data.o(.data)` and `...tow_cable.bss.o(.bss)` with `build/src/mission_overlay/tow_cable.o(.data)` / `(.bss)`, unless the `src` line is already there, in which case delete the asm line)
- Modify: `docs/matching/WORKER_BRIEF.md` (new section "Data and bss"), `docs/matching/HANDOFF.md` (new section "A data wave")
- Create or modify: `docs/matching/reports/tow_cable.md`

**Interfaces:**
- Consumes: Task 1's absorbed-piece check, Task 2's `--check`.
- Produces: the per-file procedure the waves follow, written into the two briefs.

- [ ] **Step 1: See the test fail.** Add the C definitions for the 2 data and 3 bss symbols as empty placeholders of the wrong size.

Run: `python3 tools/check_func.py src/mission_overlay/tow_cable.c`
Expected: `PROBLEM: .data: size ...` and `OBJECT DIFFERS`.

- [ ] **Step 2: Write the real definitions** from `asm/data/mission_overlay/tow_cable.data.s` and `.bss.s`, in address order: initialisers as real values (floats as `f` literals, pointers as `&symbol` or function names, strings as literals with their `INCLUDE_RODATA` line deleted), bss as plain tentative definitions.

- [ ] **Step 3: See it pass**

Run: `python3 tools/check_func.py src/mission_overlay/tow_cable.c`
Expected: `OBJECT MATCH`.

- [ ] **Step 4: Flip the yaml and linker script, re-split and build**

Run: `~/venvs/rogue_squadron64/bin/splat split roguesquadron.yaml`, then on Windows `git checkout -- roguesquadron.ld undefined_syms_auto.txt`, then `make -j10 && sha1sum build/tyler.z64 && python3 tools/data_queue.py --check`
Expected: the hash, and `--check` exits 0.

- [ ] **Step 5: Snapshot and check everything**

Run: `python3 tools/check_func.py --snapshot && bash tools/check_all.sh`
Expected: `0 failing`.

- [ ] **Step 6: Write the procedure** into `WORKER_BRIEF.md` ("Data and bss": Steps 1-3 above, the bss order rule from Review Focus, `extern` in headers, strings through data) and `HANDOFF.md` ("A data wave": Steps 4-5 run once per wave by the orchestrator, `--check` after re-split, the stale-assignment risk). Write `docs/matching/reports/tow_cable.md`.

- [ ] **Step 7: Commit** the file and its report, then, separately, the yaml, linker script and briefs (`Link tow_cable's data from C; write the data-wave procedure`).

### Task 4: Wave A, mission_overlay

**Files:** the 31 remaining `src/mission_overlay/*.c` files that own an object in the Scope table (the `data` and `bss` lines in the `mission_overlay` section of `roguesquadron.yaml`), their headers, reports, then `roguesquadron.yaml` and `provisional.ld`.

**Interfaces:**
- Consumes: the WORKER_BRIEF "Data and bss" procedure (Task 3).
- Produces: no `data`/`bss` (undotted) lines left in the `mission_overlay` section.

- [ ] **Step 1: Run workers** per `HANDOFF.md` "A data wave", one file per worker, Sonnet. Each runs WORKER_BRIEF Steps 1-3 and ends on `OBJECT MATCH`.
- [ ] **Step 2: Orchestrator flips** every converted object in the yaml and `provisional.ld`, re-splits, restores the two files.
- [ ] **Step 3: Verify**

Run: `make -j10 && sha1sum build/tyler.z64 && python3 tools/data_queue.py --check && python3 tools/check_func.py --snapshot && bash tools/check_all.sh && python3 tools/audit/audit.py decls --touching <the wave's files> --fail-on-high`
Expected: the hash, exit 0, `0 failing`, no new high findings.

- [ ] **Step 4: Commit** one file plus report per commit, then the yaml and linker script.

### Task 5: Wave B, menu and cinematic overlays

**Files:** `src/menu_overlay/{hangar_scene,menu_screens,menu_init_and_unlocks,intro_crawl,bridge_level_select,format_text_elements}.c`, `src/cinematic_overlay/cutscene_player.c`, their headers and reports. `menu_overlay/1346B0.data` (0x10, used by `menu_screens.c`): add a `data_owners.txt` line for `menu_screens.c` only if its link position follows `menu_screens`' data; otherwise it belongs to `intro_crawl.c`, the file before it.

- [ ] **Step 1-4:** as Task 4. Opus workers for `cutscene_player.c` (0x1290 data, 55 bss symbols) and `menu_screens.c` (0xA40 data, 73 bss symbols); Sonnet for the rest.

### Task 6: Wave C, main `.data` with one owner

**Files:** `tools/data_owners.txt`, then the owner C files below, `roguesquadron.yaml`, `provisional.ld`.

Owner lines to add (each `0x0 <size>`), taken from the inventory and link order:

| Object | Size | Owner |
|---|---|---|
| `38240.data` | 0x10 | `src/main/display_list_builder.c` |
| `38250.data` | 0x170 | `src/main/display_list_builder.c` |
| `383C0.data` | 0x80 | `src/main/video_scheduler.c` |
| `38440.data` | 0x20 | `src/main/math_vec_trig.c` |
| `38460.data` | 0x1080 | `src/main/texture_loader.c` |
| `9E9D0.data` | 0xF0 | `src/main/terrain_grid_raster.c` |
| `9EAC0.data` | 0x10 | `src/main/grid_layer.c` |
| `9EAD0.data` | 0x10 | `src/main/grid_cell_cache.c` |
| `9EAE0.data` | 0xD30 | `src/main/effect_objects.c` |
| `9F810.data` | 0x40 | `src/main/effect_objects.c` |
| `9F850.data` | 0x50 | `src/main/main_game_loop.c` |
| `9F960.data` | 0x10 | `src/main/guided_effect_npcs.c` |
| `9F970.data` | 0xEE0 | `src/main/font_and_player_anim.c` |
| `A0850.data` | 0x80 | `src/main/model_projection_helpers.c` |
| `A15C0.data` | 0xA0 | `src/main/craft_npc_spawning.c` |
| `A1690.data` | 0x2E0 | `src/main/debris_npcs.c` |
| `A1970.data` | 0x10 | `src/main/explosion_effects.c` |
| `A1980.data` | 0x10 | `src/main/shield_ripple_npcs.c` |
| `A5D20.data` | 0x10 | `src/main/voice_pool.c` |

- [ ] **Step 1: Confirm each owner against link order.** The object's position among the `(.data)` lines of `provisional.ld` must sit where the owner's `.text` sits among the `c` lines of the yaml. Where it does not (`9F850`'s users include menu files; `9E9D0` is also used by `input_and_demo_playback.c`), pick the main file at that position and record why in its report.
- [ ] **Step 2: Add the lines; run** `python3 tools/data_queue.py --check`. Expected: exit 0.
- [ ] **Step 3-6:** as Task 4 Steps 1-4. Add the owner's `(.data)` line to `provisional.ld` where the asm line was.

### Task 7: Split map for main's bss blobs

**Files:** `tools/data_owners.txt`, `roguesquadron.yaml` (`main_bss` subsegments), `provisional.ld` (`.main_bss_bss`), `docs/matching/reports/main_bss_split.md`.

Objects: `8010D200` (0x2CE0), `80111260` (0x1670), `801128E0` (0x16610), `80130B10` (0xA0), `80130BD0` (0x8290), `80130C10`, `80136FD0`, `80139020` (0x730), `80139870` (0xF0), `80139990` (0x19A90), `80153420` (0x1270).

- [ ] **Step 1: Fix the yaml's two wrong vrams.** `main/80130C10` and `main/80136FD0` both say `vram: 0x80138E60`; set them to `0x80130C10` and `0x80136FD0`, re-split, restore the two files, build. Expected: the hash, and both objects now have a size in the map.
- [ ] **Step 2: Propose splits.** Run `python3 tools/data_queue.py --propose <object>` for each. Choose boundaries so each owner's range is contiguous, owners follow the `.text` order of the files between the neighbouring `src` lines in `provisional.ld` (for `801128E0`: `periodic_callback`, `string_utils`, `display_list_builder`, `video_scheduler`, `math_vec_trig`), and a symbol used only by a later segment goes to the main file at its position.
- [ ] **Step 3: Write the ranges** into `data_owners.txt`, and the reasoning per object into `main_bss_split.md`.
- [ ] **Step 4: Verify the map**

Run: `python3 tools/data_queue.py --check`
Expected: exit 0.

- [ ] **Step 5: Commit** `tools/data_owners.txt docs/matching/reports/main_bss_split.md` and the yaml fix, as `Map main's bss blobs to their owner files`.

### Task 8: Wave D, main `.bss`

**Files:** every owner named in Task 7's ranges; `include/main/bss_{8010D200,801128E0,80130B10,80130BD0,80136FD0,80139020,80139990}.h`; the owners' headers; `roguesquadron.yaml`; `provisional.ld`.

- [ ] **Step 1: Orchestrator moves declarations** from each `include/main/bss_*.h` into its owner's header (`extern` only), keeps the old header as a list of `#include`s of the new owners so no user changes yet, and runs `bash tools/check_all.sh`. Expected: `0 failing`.
- [ ] **Step 2: Run workers** per owner file. Opus for `musyx_synth.c` (139 symbols of `80139990`) and `display_list_builder.c` (131 of `801128E0`); Sonnet for the rest.
- [ ] **Step 3: Orchestrator flips** the `main_bss` subsegments, inserts each owner's `(.bss)` line in order in `.main_bss_bss`, re-splits, builds.
- [ ] **Step 4: Verify** as Task 4 Step 3.
- [ ] **Step 5: Replace** each `#include "main/bss_*.h"` in `src/` with the owner headers it needs, delete the emptied `bss_*.h` files, run `check_all.sh`. Expected: `0 failing`.
- [ ] **Step 6: Commit** per file, then headers, yaml and linker script.

### Task 9: Orphans

**Files:** as each item needs; `docs/hand_written_asm/hand_written_asm.md`; `docs/ROADMAP.md` ("Left on purpose").

| Object | Size | What to do |
|---|---|---|
| `main/A2360.data`, `main/A2380.data` | 0x20, 0x10 | Used only by `asm/main/8F970.s`: stay assembly. Document in `hand_written_asm.md`. |
| `main/A2390.data` | 0x3670 | No user found. Find a computed reference (search `asm/main/8F970.s` and `musyx_synth.c` for `0x800A1790`-`0x800A4E00` built from `%hi`/`%lo` pairs). With a C user, Task 6 rules; without, stay assembly and document. |
| `main/381C0.data` | 0x60 | No user. Owner is the C file at its link position (after `overlay_loading.c`'s data); convert if one is clear, else document. |
| `main/3B4C0.rodata` (`strCableCam`) | 0x10 | Unreferenced string; owner is the file whose `.rodata` precedes it (`grid_cell_mesh.c`). Convert. |
| `menu_overlay/10EDA0.rodata` (`creditsString`) | 0x1670 | Unreferenced text; convert into the file at its link position, or document. |

- [ ] **Step 1-4:** per row, as Task 4 for a converted item; for a kept item, the document change only. Verify as Task 4 Step 3.

### Task 10: Close out

**Files:** `docs/ROADMAP.md`, `docs/HISTORY.md`, `README.md`, `CLAUDE.md` (Layout: `asm/data` now only holds libultra, microcode and kept orphans).

- [ ] **Step 1: Clean build**

Run: `make clean && rm -rf build/ultralib && make -j10 && sha1sum build/tyler.z64 && python3 tools/check_func.py --snapshot && bash tools/check_all.sh && python3 tools/data_queue.py --check && python3 tools/audit/audit.py all`
Expected: the hash, `0 failing`, exit 0, no new high findings.

- [ ] **Step 2: Confirm nothing is left**

Run: `python3 tools/data_queue.py`
Expected: only the Task 9 rows kept on purpose.

- [ ] **Step 3: Update the docs**: strike the roadmap item, add a `HISTORY.md` section "Data and bss in C" with the lessons, update the README.
- [ ] **Step 4: Commit and push** `claude/data-bss` (push, no PR; the owner opens it).
