# CLAUDE.md

Matching decompilation of **Star Wars: Rogue Squadron (N64, USA 1.0)**. The goal is C that compiles to a ROM
byte-identical to the original: sha1 `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`. The full build matches today, so
every change must keep it matching.

`README.md` is the overview for human developers: progress, setup, the build pipeline, the game's code architecture,
a docs index, the zlib version question and the acknowledgements. This file has the agent-specific rules; where
the two differ on environment details, this file is the one for this machine. Update the README's progress tables
from `match_queue.py` / `depth_queue.py` when they drift far.

## Environment (Windows checkout, tools in WSL)

The checkout is `C:\Users\jeffk\projects\rogue_squadron64`. Read and edit files with the normal file tools. Every
build tool (make, python3, mips binutils, splat, m2c, the permuter) runs in WSL `Ubuntu-24.04` against
`/mnt/c/Users/jeffk/projects/rogue_squadron64`. From the Bash tool:

```
MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/Users/jeffk/projects/rogue_squadron64 && <command>" < /dev/null
```

- Without `MSYS_NO_PATHCONV=1`, Git Bash rewrites `/mnt/c/...` into `C:/Program Files/Git/mnt/c/...`. Without
  `< /dev/null`, wsl can hang waiting on stdin.
- `$variables` and shell loops inside `bash -c "..."` get expanded or dropped. Keep the command literal, or put
  anything non-trivial in a script in the scratchpad and run that.
- Windows has no Python (only the Store stub). Run every `python3` in WSL.
- Run git **on the Windows side only**. Inside WSL, git fails with "dubious ownership" because `/mnt/c` is mounted
  as uid 0. Scripts that revert with `git checkout` inside WSL silently do nothing.
- `chmod`/`utime` fail on `/mnt/c`. `sed -i` prints "preserving permissions" warnings but still writes.
- The repo and its submodules use `core.autocrlf=false`. Keep LF line endings: `permute_drafts.py` does not
  recognise drafts with CRLF.

## Setup on a fresh checkout

1. Put the original ROM at the root as `rogue_squadron.z64`. Never commit it. `.gitignore` does not cover it
   (this checkout ignores it through `.git/info/exclude`), so on a new clone, check `git status` before `git add`.
2. `git submodule update --init` (`ultralib`, `tools/asm-processor`). The `.gitmodules` URLs are SSH. On a machine
   without a GitHub SSH key, set HTTPS URLs locally rather than editing `.gitmodules`.
3. Split, in WSL: `~/venvs/rogue_squadron64/bin/splat split roguesquadron.yaml`. splat is pinned to `<0.50`
   (0.41.1); 0.50's overlay vram-overlap check rejects this yaml. Install it in a venv in the WSL home: pip fails
   inside `/mnt/c`. Install m2c in the same venv: `m2c_func.py` runs `~/venvs/rogue_squadron64/bin/m2c`.
   `asm/` and `assets/` are generated and not in git, so re-split after pulling any change to the
   yaml, symbol files or `reloc_addrs.txt`.
4. splat rewrites two tracked files. Restore them straight after every split:
   `git checkout -- roguesquadron.ld undefined_syms_auto.txt`
5. Build, check the hash, then create the reference objects that `check_func.py` compares against (next section).
6. The first `make` unpacks the data blob into `assets/blob/` (`tools/extract_assets.py`: decompressed files,
   `layout.json`, and the original zlib streams modern zlib cannot reproduce in `zz/`); every build packs it back
   with `tools/pack_assets.py`. After changing either tool, run `python3 tools/test_assets.py` (it includes a
   round trip of the real blob).

## Build and verify

```
make -j10 && sha1sum build/tyler.z64       # must print ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d
python3 tools/check_func.py --snapshot     # refresh build/ref/, ONLY right after the hash matched
bash tools/check_all.sh                    # every src/**/*.c against build/ref; expect "0 failing"
```

- The ROM is `build/tyler.z64`; `build/tyler.elf.map` is its map. The first `make` downloads the compilers
  (`tools/compilers/`, including IDO 5.3 for libultra) and `tools/wibo-x86_64` (it runs the Windows `cc1n64.exe`).
- **libultra is built from `ultralib/src`** (2.0I, `libultra_rom`, IDO 5.3) into `build/ultralib/`; the linker
  script names those objects. splat still writes `asm/libultra` and `asm/data/libultra`, but the build does not
  assemble them, so editing them changes nothing. A `clean` build must also delete `build/ultralib`.
- The build links with **`provisional.ld`**, which is maintained by hand. `roguesquadron.ld` is splat's output and
  lacks the hand-added `*_BASEROM_START` / `*_ROM_SIZE` overlay symbols.
- Pipeline per C file: `mips-linux-gnu-cpp`, then SN `cc1n64` under wibo, then `tools/modern-asn64.py` (emulates
  the asn64 assembler's reordering) and `mips-linux-gnu-as`.
- After changing `tools/modern-asn64.py`, run `python3 tools/test_modern_asn64.py`, then the full build and hash.
- Compiler: SN gcc 2.8.1 at `-O2` by default. Some files are pinned in the `Makefile` to gcc 2.7.2 (`GCC272SN0001`),
  some also to `-O3`, `-fno-delayed-branch` or `-fno-builtin` (`asset_dma_manifest.c` and
  `save_eeprom_pak.c`, whose `memcpy` is a real call). One file uses one setting for all of its functions; never
  change a file's compiler to fix a single function.
- **Native build (the AYN Thor port, `port/`).** It copies `src/` and `include/` into `build/native/patched/`,
  applies `port/patches/`, and compiles every patched `src/**/*.c` with clang and `-DTARGET_NATIVE` into the
  `rs64_game` object library; it does not replace the matching build:
  ```
  CC=clang cmake -S port -B build/native -G Ninja && cmake --build build/native
  ctest --test-dir build/native               # patches apply, object count, undefined-symbol list, port tests
  python3 tools/port/undefined_symbols.py build/native   # regenerate docs/port/undefined_symbols.md
  ```
  The port and the game code build at `-O2` with `-ffp-contract=off -fno-delete-null-pointer-checks`; configure with
  `-DRS64_OPTIMIZE=OFF` for an `-O0` build to debug.
  Which native tests to run (owner decision, 2026-12-17). Every test carries one CTest label: `unit` (under about
  2 s; the set runs in about 16 s), `slow` (long difftests and audio replays), `boot` (boot, title, audio, golden)
  or `menus` (scripted menu runs); `test_labels` fails on a test without exactly one. The test helpers label `unit`
  by default; a raw `add_test` needs its own label.
  After a small fix (one game file's view patch, or one port module with its own unit tests), run
  `ctest --test-dir build/native -L unit -j4` plus the boot or menu test nearest the change (`-R menus_bridge`).
  An agent ending a task or a fix runs the unit tests, the boot, menu or golden tests nearest every part it changed,
  and `cmake --build build/android`, and lists them in its report. The orchestrating session runs the full
  `ctest --test-dir build/native -j4` and `cmake --build build/android` once, before every commit (owner decision,
  2026-12-19: one full run per commit, not two). A failure seen only under `-j4` is a bug, not a flaky test. To
  confirm a fix for an intermittent failure, repeat only the failing tests several rounds under load, then the one
  full run. Every port plan and agent brief cites this rule.
  Port work never edits `src/` or `include/` (owner decision, 2026-12-13). Port-only code goes in `port/`. To
  change game code natively, edit `build/native/patched/<path>` and run
  `python3 tools/port/patches.py save build/native/patched <path>` before the next build: the next apply
  overwrites unsaved edits. A matching change that breaks a patch fails `port_patches_apply`; refresh the patch
  the same way. A new header in `port/include/` that shadows one further down the include path needs
  `cmake --build build/native --clean-first`: ninja does not notice the shadowing.
  The build links `build/native/rs64`, which boots the game from the ROM:
  `build/native/rs64 --rom rogue_squadron.z64 --exit-at save_loaded` (milestones `main_loop`, `first_frame`,
  `save_loaded`, `title_screen` once the title has faded in; `--timeout N` dumps the threads and exits 4). It opens
  an SDL window when there is a display (`--window` insists, `--headless` never opens one) and draws each frame with
  OpenGL ES 3. `--screenshot out.png` writes the last frame off screen through EGL when the run exits (exit 77 if
  there is no EGL). Desktop builds only: `--mission <level>` (decimal 0-18 or 20, with `--craft <0-8>`, `--cutscene`
  and up to four `--cheat <code>`) boots straight into a level after the save loads, and CTest `level_load_<nn>` runs
  one to mission frame 60. With a display, desktop builds also open a second window for the Thor's bottom screen
  (radar, objectives, shields, lives, weapon); `--one-screen` keeps one window and the N64 HUD, and
  `--screenshot-bottom out.png` writes the 1240x1080 bottom screen at exit, also with `--headless` (CTest
  `golden_bottom`: level 0, mission frame 300). `RS64_GFX_STATS=1` prints per-task command counts and, at exit, every opcode with
  `handled yes|no`. The renderer is `port/src/gfx/` (the Factor 5 microcode in C; command formats are in
  `docs/port/f5_microcode.md`) and `port/src/gles/`. Guesses no screen has confirmed yet are in
  `docs/port/open_guesses.md`; add one whenever a ruling rests on a guess.
  Golden images: `python3 tools/port/golden.py check build/native/rs64 rogue_squadron.z64 title_screen` writes
  `build/golden/title_screen.new.png` and compares it with `build/golden/title_screen.png`;
  `golden.py accept title_screen` makes the new image the reference. Accept only after comparing it by eye with a
  real N64 capture. `build/golden/` is ignored: never commit game screenshots. CTest `golden_title` runs the check; `golden_demo` does the same for demo 0's mission frame 300 (`golden.py check ... demo`), `golden_mission` for level 0's frame 300 after the scripted launch and `golden_results` for its results screen, both with `--fixed-step` (mission frames take 1/30 s each, desktop only). A missing reference exits 77 and skips.
  Game code that writes 16- or 32-bit texture or palette data on the CPU writes PC byte order natively; the renderer
  reads N64 order, so each such store needs a patch (`jfif_handling.c`, `texture_loader.c` so far). `RS64_OS_TRACE=1` prints every thread switch. A crash
  prints the signal, address, pc and a backtrace; resolve frames with `addr2line -f -i -e build/native/rs64`. CTests
  that boot the game need `rogue_squadron.z64` at the root and skip without it. Each fix the boot needed is listed in
  `docs/port/boot_fixes.md`; add new ones there.
  An arm64 Android build uses the Linux NDK in WSL (`~/android/android-ndk-r30`):
  `cmake -S port -B build/android -G Ninja -DCMAKE_TOOLCHAIN_FILE=$HOME/android/android-ndk-r30/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-33 && cmake --build build/android`.
  Its `rs64` and test programs run on the device from `/data/local/tmp` through the Windows `adb`
  (`%LOCALAPPDATA%\Android\Sdk\platform-tools\adb.exe`). Port code is built without `-ffreestanding`; game code keeps it.
  On the Thor, push `rs64` and the ROM to `/data/local/tmp/rs64`, run
  `./rs64 --rom rogue_squadron.z64 --save-dir save --exit-at title_screen --render-size 320x240 --screenshot title.png --timeout 120`,
  pull `title.png` to `build/golden/thor_title_screen.png` and compare it with
  `python3 tools/port/compare_png.py build/golden/title_screen.png build/golden/thor_title_screen.png --max-bad 0.02`
  (2%: the Thor's driver rounds texel ties in the stretched photo the other way from Mesa). `rs64` exports no
  symbols (`port/rs64.map`); with them exported, the Adreno shader compiler crashed. Wireless
  `adb` needs the device's current pairing port each session (`adb connect <ip>:<port>`).
- `build/ref/` is the yardstick for every per-file check. Snapshotting from a build that does not match, or while
  someone is mid-edit, makes every later check meaningless.

## Layout

- `src/<segment>/<name>.c`: segments are `main`, `zlib`, `menu_overlay`, `mission_overlay` and
  `cinematic_overlay`. The three overlays share one vram region (`800A5130_overlay`). Files are named for what they
  mostly contain (`musyx_synth.c`, `npc_at_at.c`); the "File renames" section of `docs/HISTORY.md` maps each name back to the
  ROM offset it was named by until 2026-12-06. Hand-written assembly segments keep their offsets (`main/192E0`, `main/8F970`).
  A new name is `snake_case`, unique in its segment, and must not match a game-wide header in `include/*.h`:
  `include/<segment>/radar.h` would shadow `include/radar.h` for every nested `#include "radar.h"`.
- `include/<segment>/<file>.h`: per-file prototypes. Game-wide types and globals are in `include/*.h`.
  `include/common.h` only provides `INCLUDE_ASM` / `INCLUDE_RODATA`; add `#include "PR/ultratypes.h"` etc. yourself.
- `asm/nonmatchings/<segment>/<file>/<func>.s`: the target assembly of every function not yet in C. It is named by
  the `INCLUDE_ASM("asm/nonmatchings/<segment>/<file>", func)` line.
- `roguesquadron.yaml`: the splat config. `symbol_files/*.txt` holds names and addresses (one file per segment,
  plus `ignored_symbols.txt`), and `reloc_addrs.txt` holds relocation overrides. Fix a wrong symbol or an unpaired
  `%lo` here, then re-split; never edit `asm/` by hand.
- Data and bss live in the owner C file, declared `extern` in its header. `asm/data` now holds only libultra's
  (unused by the build), the hand-written segments' data (`8F970` bss, `A2360`, `A2380`, `A2390`) and `main/381C0`.
  `tools/data_owners.txt` maps each former splat bss blob to the files that own its ranges. Types that several
  headers need sit in types-only headers (`video_types.h`, `scene_slot_types.h`).
- `docs/`: notes on file formats (`hob_files`, `hmp_files`, `dat_files`, `snd_files`...) and game systems
  (`npc_stuff`, `hud_stuff`, `dma_slots`...). Check here before guessing a struct layout.
- `docs/ROADMAP.md`: what is left to do. `docs/HISTORY.md`: what was done, wave by wave, with its lessons.
- `docs/matching/`: `WORKER_BRIEF.md` (how to match), `HANDOFF.md` (how to run workers), `reports/` (one per file).
- `docs/code_audit/`: `ISSUES.md` (open code issues) and the audit reports in `phase4/`.

## Matching a function

Tools (run in WSL; each takes the C file path first):

| Command | What it does |
|---|---|
| `python3 tools/match_queue.py [file.c]` | files with functions left, or one file's functions smallest first |
| `python3 tools/m2c_func.py <file.c> <func>` | m2c first draft, using the file's own types as context |
| `python3 tools/check_func.py <file.c> [func ...]` | compiles in a temp dir (never touches `build/`), prints `MATCH` / `asm` / `DIFF score=N` per function, a diff for each function named, `PROBLEM:` lines, then `OBJECT MATCH` or `OBJECT DIFFERS`. `-d` diffs every mismatch; `--cc 272\|281`, `--opt O2\|O3`, `--cflags=...` and `<func> --try-compilers` are for experiments |
| `python3 tools/data_queue.py [--check\|--propose <object>]` | data, rodata and bss still in splat's assembly with owner and users; `--check` (exit 1) rejects a bad owner range in `tools/data_owners.txt` or a C-defined symbol still assigned in the linker symbol files |
| `python3 tools/depth_queue.py [--drafts\|--by-file]` | near-miss drafts by score, and undrafted functions of 201-800 instructions |
| `python3 tools/try_enable_drafts.py <file.c>\|--all` | switches on every draft that now matches; keeps it only if the file stays `OBJECT MATCH` |
| `python3 tools/permute_func.py <file.c> <func> --run 900 -j 2 --stop-on-zero` | decomp-permuter on one function (needs `~/decomp-permuter`); works in `~/permuter_runs/<func>/` |
| `python3 tools/permute_drafts.py [file.c ...] --time 600 --parallel 6` | the permuter batch: permutes every `NON_MATCHING` draft (`--only`, `--seed`, `--list`). Changes nothing in the repo; carry a score-0 candidate back by hand and confirm with `check_func.py` |
| `python3 tools/permuter_best.py <func> [--diff]` | best permuter candidate for a function |
| `python3 tools/audit/audit.py decls --touching <file.c ...> --fail-on-high` | after a wave: new declaration mismatches the touched files introduced (all passes: `audit.py all`; `ISSUES.md` section 10) |

The loop is: replace the function's `INCLUDE_ASM` line in place with C (keep the function order), run
`check_func.py <file> <func>`, iterate. A file is done for the session only when `check_func.py <file>` ends in
`OBJECT MATCH`. Never claim a match that the tool did not print.

Rules:

- **A near-miss that will not match** goes back to `INCLUDE_ASM`, with the draft beneath it in exactly this shape.
  The tools parse it, so use one comment line and no nested `#if`:
  ```c
  INCLUDE_ASM("asm/nonmatchings/main/XXXXX", someFunction);

  #if 0
  // NON_MATCHING: score N - <what still differs>
  void someFunction(void) { ... }
  #endif
  ```
- **Rodata:** every file owns its rodata. Write real literals (`0.5f`, `"fonts/%s"`) and a real `switch`, and
  delete the `INCLUDE_RODATA` line the compiler now emits for you. Keep the line and use `extern` only when a
  function still in assembly also references that symbol. `check_func.py` reports a `.rodata` size problem when
  this is wrong.
- **No inline assembly in code**, except the three helpers described in the worker brief: `sqrtfAsm`
  (`sqrt.s` without a NaN check), `sqrtfAsmMovable` (the same `sqrt.s`, not volatile, approved 2026-12-04) and
  `fabsfAsm` (an `abs.s` the compiler will not schedule across). Never define symbols or data in an `__asm__` block to dodge a relocation; that is a
  symbol-file or yaml fix.
- **Original-game bugs are reproduced, with a comment** (owner decision, 2026-12-01). When the target assembly shows
  that the original reads an unset value, skips a check or reads past a table, write C that does the same and say so:
  `// original game bug, kept to match: <what>`. This covers only behaviour you can point to in the target assembly.
  It does not allow reading an unset variable to steer register allocation, and it never allows inline assembly or
  `__asm__` aliases. List each one in `docs/code_audit/ISSUES.md` section 4.
- Do not rename functions or globals in a matching change. Leave `fake_func_*` `INCLUDE_ASM` lines alone: they are
  alignment padding.
- If a shared header declaration is wrong, prefer fixing the header and re-checking every file that includes it
  (`bash tools/check_all.sh`). Several are known wrong; they are listed in `docs/code_audit/ISSUES.md`
  section 6 and `docs/matching/HANDOFF.md`, and those workarounds are noted in the per-file reports.
- Before working on a file, read `docs/matching/reports/<file>.md` if it exists. It lists what was tried, the
  local structs, and what is blocked outside the file.

The matching tricks that have worked here (register allocation, scheduling, inlines, `do { } while (0)`, gcc 2.7.2
`MEM_IN_STRUCT` aliasing, rodata padding words) are in `docs/matching/WORKER_BRIEF.md`. Read it before a long matching session. The hand-off,
`docs/matching/HANDOFF.md`, also lists what is known *not* to work. For functions over 800 instructions, read the
"Giants" sections of both (how to work, fork leads, the tricks that decided each match; picking targets, verifying,
the relocation and prototype fixes after a wave).

**Where lessons go.** When a wave or a session teaches something reusable, write it into `docs/matching/WORKER_BRIEF.md`
(worker-side) or `docs/matching/HANDOFF.md` (orchestrator-side), not only into a per-file report, `HISTORY.md` or a
worker prompt. Those two files are what the next session reads.

## Coordination: agent workers

- Large matching passes are run by an orchestrating session that hands one file to each worker agent. The
  procedure, prompt templates and costs are in `docs/matching/HANDOFF.md`. Get live counts from `match_queue.py` /
  `depth_queue.py`.
- While any worker is editing: never run `make`, `splat`, `check_func.py --snapshot`, `try_enable_drafts.py` or the
  permuter batch. Headers, `Makefile`, yaml, linker scripts, symbol files and tools belong to the orchestrator, and
  change only when no worker is running.
- Scratch files and helper scripts go in the session scratchpad (or `~/rs64_work/` in WSL), never in the repo.

## Git

- Default branch is `master`. Work on a branch; push or open a PR only when asked.
- Before committing a source file, `check_func.py <file>` must end in `OBJECT MATCH`. After changes outside `src/`
  (headers, yaml, symbols, linker script, Makefile), run the full build and hash check as well.
- Commit one file's matching work at a time, together with its report:
  `git add src/main/XXXXX.c docs/matching/reports/XXXXX.md`.
- Message style (see `git log`): `Match N <what they do> functions in <segment>/<file>`, e.g.
  `Match 9 NPC query and cue dispatch functions in main/npc_cues_emitters`.
