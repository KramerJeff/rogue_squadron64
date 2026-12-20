# AYN Thor port, milestone 2a: port patches and a headless boot — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Move every native change to game code out of `src/` and `include/` into patch files, replace libultra with port code, and boot the game headless on the desktop from the user's ROM through its first 32 frames and the save-data load.

**Architecture:** The native build copies `src/` and `include/` into `build/native/patched/`, applies `port/patches/`, and compiles that copy. New port code under `port/src/os/` replaces libultra: game threads are host threads scheduled cooperatively by priority, with a single running thread at a time; a VI thread posts retrace events at 60 Hz; PI DMA copies from the ROM held in memory; graphics and audio tasks complete at once (no renderer yet). A `rs64` executable links the game objects, the port code and generated stubs that name any function still missing. Game memory that the N64 build placed at fixed addresses comes from a port arena, and on Linux the low 4 GiB of address space is reserved so a pointer cut to 32 bits faults at once.

**Tech Stack:** clang 18, CMake, Ninja, GNU patch 2.7, Python 3, pthreads (WSL `Ubuntu-24.04`). SDL2 2.30 is installed but not used until milestone 2c.

**Spec:** `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md` (revised 2026-12-13: 64-bit build; the decomp's files are never edited for the port; native changes are patches).

## Global Constraints

- Port work never edits `src/` or `include/`. Every native change to game code is a patch in `port/patches/<path>.patch`, mirroring the file's path, produced with `tools/port/patches.py save`. Task 2 restores both trees to `master` and then runs `make -j10 && sha1sum build/tyler.z64` (expect `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`) and `bash tools/check_all.sh` (expect `0 failing`) once.
- No ROM bytes, extracted assets or code derived from the ROM's microcode in git or in any build output. The ROM is read at run time only; tests that need it skip without it.
- Never write code comments (repo owner rule).
- Test-driven: write the failing test first, every task.
- Work on the current branch, never `master`. All git work is done by a Sonnet subagent; git runs on the Windows side, never in WSL.
- Build tools run in WSL: `MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/Users/jeffk/projects/rogue_squadron64/.claude/worktrees/ayn-thor-native-port-d5f197 && <command>" < /dev/null`. Put multi-line Python or shell in a scratchpad script; quoting through `bash -c` breaks escapes.
- LF line endings in every new file.
- `-DTARGET_NATIVE` marks the native build. Integer types that hold pointers become `uintptr_t` in patches.
- A new header in `port/include/` that shadows one further down the include path needs `cmake --build build/native --clean-first` (ninja does not see the shadowing).

## Review Focus

1. **A game thread that busy-waits without an OS call** freezes the cooperative scheduler. The watchdog (Task 3) must print every thread's name, priority and state and abort within 5 s, so the boot test fails with a readable cause instead of hanging.
2. **A decomp change that breaks a patch.** `port_patches_apply` (Task 1) fails and names the patch; the build must not silently compile an unpatched file.
3. **A pointer cut to 32 bits that aliases real memory** instead of faulting. Task 6's low-memory guard and its test make every truncated pointer fault on Linux.
4. **A wrong ROM** (byte-swapped `.v64`/`.n64`, another region or revision, a truncated file) must be refused with a message that says which, never run (Task 4).
5. **Big-endian reads of host memory** (a field read as bytes or half-words of a wider value) give wrong values without crashing. Each one found on the boot path is patched and listed in the task's report; `osClockRate` and the asset size byte are known (Task 6).

---

### Task 1: The patch pipeline

**Files:**
- Create: `tools/port/patches.py`, `tools/port/test_patches.py`
- Modify: `port/CMakeLists.txt`, `port/tests/CMakeLists.txt`

**Interfaces:**
- Produces, in `tools/port/patches.py`:
  - `apply_patches(repo: Path, patch_dir: Path, out: Path) -> list[str]` copies `repo/src` and `repo/include` into a staging directory, applies every `patch_dir/**/*.patch` in sorted path order with `patch --batch --forward --silent -p1 -d <staging> -i <file>`, then syncs staging into `out/src` and `out/include`, writing a file only when its bytes differ and deleting files that no longer exist in `repo`. Returns the relative paths of patches that failed (empty on success); on failure `out` is left untouched.
  - `save_patch(repo: Path, patch_dir: Path, edited_root: Path, rel: str) -> Path | None` writes `patch_dir/<rel>.patch` as `diff -u` of `repo/<rel>` against `edited_root/<rel>`, with labels `a/<rel>` and `b/<rel>`; deletes the patch and returns `None` when the files are equal.
  - `split_diff(text: str) -> dict[str, str]` splits a multi-file unified diff (`git diff` output) into one patch text per changed path; a file the diff creates or deletes is returned under the key `"!new:<path>"` / `"!deleted:<path>"` so the caller can refuse it.
  - Command line: `patches.py apply <out_dir>`, `patches.py check` (applies into a temporary directory; exit 1 and print each failing patch), `patches.py save <edited_root> <rel>...`, `patches.py import <diff_file>` (writes one patch per modified file, prints and skips created or deleted files, exit 1 if any were skipped).
- Produces, in CMake: `RS64_PATCHED` = `${CMAKE_BINARY_DIR}/patched`; `RS64_NATIVE_INCLUDES` becomes `port/include`, `${RS64_PATCHED}/include`, `ultralib/include`; custom target `rs64_patched` (in `ALL`) runs `patches.py apply ${RS64_PATCHED}`; `rs64_game` compiles `${RS64_PATCHED}/src/**/*.c` (the list is the repo's `src/**/*.c` glob with `CONFIGURE_DEPENDS`, mapped to the patched tree and marked `GENERATED`) and depends on `rs64_patched`; configure runs the same apply once with `execute_process` so the files exist. `native_object_count` passes `-DRS64_ROOT=${RS64_PATCHED}`.

- [ ] **Step 1: Write the failing tests** in `tools/port/test_patches.py` (unittest, each in a temporary fixture repo with `src/a.c`, `src/b.c`, `include/h.h`):
  - `test_apply_changes_patched_file`: a patch for `src/a.c` changes its text in `out`; `src/b.c` is copied unchanged.
  - `test_apply_keeps_mtime_of_unchanged_files`: a second `apply_patches` run leaves every `out` file's `st_mtime_ns` as it was.
  - `test_apply_removes_deleted_source`: delete `src/b.c` from the fixture repo, apply again: `out/src/b.c` is gone.
  - `test_failing_patch_is_reported_and_out_untouched`: a patch whose context does not match returns `["src/a.c.patch"]` and `out` keeps its previous contents.
  - `test_save_then_apply_round_trips`: edit a copy of `src/a.c`, `save_patch`, apply to a fresh `out`: identical to the edited copy.
  - `test_save_without_difference_removes_patch`.
  - `test_split_diff`: a two-file `git diff` text with one new file gives one patch keyed `src/a.c` and one key `!new:include/new.h`.
  - `test_check_cli_exit_code`: `patches.py check` with a bad patch exits 1 and prints the patch path (run through `subprocess` with `PATCH_REPO`/`PATCH_DIR` environment overrides, which `patches.py` reads in place of the repo root and `port/patches`).
- [ ] **Step 2: Run** `python3 tools/port/test_patches.py` — Expected: FAIL, module not found.
- [ ] **Step 3: Implement `tools/port/patches.py`** to the Interfaces.
- [ ] **Step 4: Run the tests** — Expected: PASS.
- [ ] **Step 5: Wire CMake** as the Interfaces say, and add CTests `port_patches_apply` (`python3 tools/port/patches.py check`) and `port_patches_tool` (`python3 tools/port/test_patches.py`). With an empty `port/patches/` the patched tree equals the repo, so the existing tests still pass.
- [ ] **Step 6: Run** `cmake -S port -B build/native -G Ninja && cmake --build build/native --clean-first && ctest --test-dir build/native` — Expected: every test passes; `build/native/patched/src` holds 157 `.c` files.
- [ ] **Step 7: Commit** (Sonnet subagent): `Build the native port from a patched copy of src and include`.

---

### Task 2: Move the milestone 1 changes into patches

**Files:**
- Create: `port/patches/**` (one patch per modified file), `port/include/fp_asm_helpers.h`
- Modify (back to `master`): every file in `git diff --name-only master -- src include`; delete `include/fp_asm_helpers.h`
- Modify: `CLAUDE.md`, `README.md` (native build paragraphs), `docs/HISTORY.md`

**Interfaces:**
- Consumes: `patches.py import`, `apply`, `check` (Task 1).
- Produces: `port/include/fp_asm_helpers.h` with guard `FP_ASM_HELPERS_H` and, unconditionally, `fabsfAsm` → `__builtin_fabsf`, `sqrtfAsm` and `sqrtfAsmMovable` → `__builtin_sqrtf` (the patched tree is native only, so no `#ifdef`).

- [ ] **Step 1: Export the diff** (Sonnet subagent, Windows git, read-only): `git diff master -- src include > build/native/m1.diff`. Expected: 54 files, one of them the new `include/fp_asm_helpers.h`.
- [ ] **Step 2: Restore the decomp files** in WSL: `patch -R -p1 -d . -i build/native/m1.diff`. Expected: no rejects; `include/fp_asm_helpers.h` removed.
- [ ] **Step 3: Watch the native build fail** — `cmake --build build/native --clean-first 2>&1 | grep -c error` — Expected: errors (the `INCLUDE_ASM` `.include` failures and the inline assembly in the float helpers).
- [ ] **Step 4: Import** — `python3 tools/port/patches.py import build/native/m1.diff` — Expected: 53 patches written; it reports `!new:include/fp_asm_helpers.h` as skipped and exits 1. Create `port/include/fp_asm_helpers.h` as the Interfaces say.
- [ ] **Step 5: Run** `cmake --build build/native --clean-first && ctest --test-dir build/native` — Expected: no errors; every test passes, `native objects 157 of 157`.
- [ ] **Step 6: Matching build** — `make -j10 && sha1sum build/tyler.z64 && bash tools/check_all.sh` — Expected: `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, `0 failing`.
- [ ] **Step 7: Update the docs.** `CLAUDE.md` native section: port work never edits `src/` or `include/`; to change game code natively, edit `build/native/patched/<path>` and run `python3 tools/port/patches.py save build/native/patched <path>` before the next build (the next `apply` overwrites unsaved edits); `ctest` includes `port_patches_apply`. Drop the line about guarded shared changes. `README.md`: the same in its native paragraph. `docs/HISTORY.md`: a dated entry "Thor port: patches instead of shared edits" giving the owner decision and that `src/` and `include/` match `master` again.
- [ ] **Step 8: Commit** (Sonnet subagent): stage `port/`, `src/`, `include/`, `CLAUDE.md`, `README.md`, `docs/HISTORY.md`; before committing it confirms `git diff master -- src include` is empty. Message `Move the native changes to game code into port patches`.

---

### Task 3: Threads and message queues

**Files:**
- Create: `port/src/os/os_internal.h`, `port/src/os/thread.c`, `port/src/os/mesg.c`, `port/tests/test_os_thread.c`
- Modify: `port/CMakeLists.txt` (static library `rs64_os` from `port/src/os/*.c`, linked with `Threads::Threads`), `port/tests/CMakeLists.txt` (`rs64_add_test` takes an optional `LIBS` list; the OS tests pass `rs64_os`)

**Interfaces:**
- Produces the libultra calls with ultralib's prototypes (`PR/os_thread.h`, `PR/os_message.h`): `osCreateThread`, `osStartThread`, `osStopThread`, `osDestroyThread`, `osYieldThread`, `osSetThreadPri`, `osGetThreadPri`, `osGetThreadId`, `osCreateMesgQueue`, `osSendMesg`, `osJamMesg`, `osRecvMesg`, `osSetEventMesg`. Messages live in the game's `OSMesgQueue` fields and buffer (`msgCount`, `validCount`, `first`, `msg`), so game code that reads them sees libultra's values; `OSThread.priority` and `OSThread.id` are kept current. The game's stack pointer argument is ignored.
- Produces the port API in `port/src/os/os_internal.h`:
  - `void rs64_os_run(void (*entry)(void))` runs `entry` as the first game thread at priority `OS_PRIORITY_APPMAX` (127) and never returns.
  - `void rs64_os_post_mesg(OSMesgQueue *mq, OSMesg msg, int jam)` and `void rs64_os_post_event(OSEvent e)` send without blocking from any host thread that is not a game thread (VI, PI, task completion); a full queue drops the message, as libultra's interrupt handler does.
  - `void rs64_os_idle(void)` blocks the calling game thread until another game thread is ready to run, then yields to it; it stands in for the game's `while (1);` spins.
- Scheduling rules: exactly one game thread runs at a time. Ready threads wait in FIFO order per priority. At every OS call that can block or wake another thread, the highest-priority ready thread runs; the caller keeps running when no ready thread has a higher priority, except in `osYieldThread`, which puts it behind ready threads of its own priority. A post from a host thread readies the receiver; the switch takes place when the running game thread next enters the OS, or at once when no game thread is running. Each game thread is one pthread, created at its first `osStartThread`, waiting on its own condition variable under one global mutex until it is the running thread.
- Watchdog: when no game thread has entered the OS for 5 s while another is ready, or none is ready and no host thread posted anything for 5 s, it prints one line per thread (`id`, entry symbol from `dladdr`, priority, state) to stderr and calls `abort()`. `RS64_OS_TRACE=1` logs every switch.

- [ ] **Step 1: Write the failing tests** in `port/tests/test_os_thread.c` (no game code; each case in a forked child so a hang or abort fails only that case, with a 5 s alarm). Every case records an event order in an array and checks it:
  - `start_higher_runs_first`: priority-10 thread starts a priority-20 thread, which records before `osStartThread` returns.
  - `start_lower_waits`: a priority-5 thread records only after the starter blocks in `osRecvMesg`.
  - `send_switches_to_waiting_higher`: the higher-priority receiver records before `osSendMesg` returns.
  - `noblock_empty_and_full`: `osRecvMesg(NOBLOCK)` on empty and `osSendMesg(NOBLOCK)` on full return -1 and leave the queue unchanged.
  - `jam_goes_first`: after sends of 1 and 2 and a jam of 3, receives give 3, 1, 2.
  - `yield_rotates_equal_priority`: three priority-10 threads that record and yield in a loop give A B C A B C.
  - `event_from_host_thread`: `osSetEventMesg(OS_EVENT_VI, q, (OSMesg)7)`, a pthread calls `rs64_os_post_event(OS_EVENT_VI)`, the blocked receiver gets 7.
  - `stop_then_start`: a stopped ready thread records nothing until `osStartThread`.
  - `raise_priority_switches`: `osSetThreadPri` raising a ready thread above the caller makes it record before the call returns.
  - `idle_wakes_on_post`: a thread in `rs64_os_idle` lets a higher thread run after a host post readies it.
  - `watchdog_reports_spin`: a priority-20 thread spins with no OS call while a priority-10 thread is ready; the child aborts within 7 s and its stderr names both threads.
- [ ] **Step 2: Run** `cmake --build build/native && ctest --test-dir build/native -R test_os_thread --output-on-failure` — Expected: FAIL to link (`osCreateThread` undefined).
- [ ] **Step 3: Implement** `thread.c`, `mesg.c` and `os_internal.h` to the Interfaces.
- [ ] **Step 4: Run the tests** — Expected: PASS, and ten consecutive runs pass (`ctest --repeat until-fail:10 -R test_os_thread`).
- [ ] **Step 5: Commit** (Sonnet subagent): `Add the port's thread and message queue scheduler`.

---

### Task 4: Platform services: time, ROM, PI, VI, RSP, controller, EEPROM

**Files:**
- Create: `port/src/os/time.c`, `rom.c`, `sha1.c`, `pi.c`, `vi.c`, `sp.c`, `si.c`, `eeprom.c`, `misc.c`, `unimplemented.c`; `port/tests/test_os_services.c`, `port/tests/test_rom.c`
- Modify: `port/tests/CMakeLists.txt`

**Interfaces:**
- Consumes: `rs64_os_post_mesg`, `rs64_os_post_event` (Task 3).
- Produces, with ultralib prototypes:
  - Time: `osGetTime` = host monotonic time at 46,875,000 counts per second; `OSTime osClockRate = 46875000`. `osSetTimer` calls `rs64_unimplemented("osSetTimer")` (the game never starts its timer).
  - ROM: `int rs64_rom_load(const char *path, char *err, size_t errlen)` reads the file, requires the `.z64` magic `80 37 12 40` (rejecting `37 80 40 12` as "byte-swapped .v64 dump" and `40 12 37 80` as "little-endian .n64 dump"), and the sha1 of the whole file to be `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d` (else "not Star Wars: Rogue Squadron (USA) 1.0"); returns 0 or -1 with the message. `void rs64_rom_set_for_test(const u8 *data, size_t len)`. `void rs64_sha1(const void *data, size_t len, u8 out[20])`, our own implementation of FIPS 180-1.
  - PI: `osCreatePiManager` records its arguments. `osPiStartDma(mb, pri, dir, devAddr, vAddr, nbytes, mq)` copies `nbytes` from ROM offset `devAddr & 0x0FFFFFFF` to `vAddr` (reads past the ROM end abort with the offset), fills `mb->hdr.retQueue`, `devAddr`, `dramAddr`, `size`, then `rs64_os_post_mesg(mq, mb, pri == OS_MESG_PRI_HIGH)`; returns 0.
  - VI: `osCreateViManager`, `osViSetMode` (records the mode, clears black), `osViBlack`, `osViSetSpecialFeatures`, `osViSetEvent(mq, msg, retraceCount)`, `osViSwapBuffer(fb)` (records `fb`, counts swaps), `osViGetCurrentField` (0), `OSViMode osViModeTable[56]`, `s32 osTvType = OS_TV_NTSC`. A VI host thread, started by `osCreateViManager`, posts the `osViSetEvent` message every `retraceCount` retraces at 60 Hz. `u32 rs64_vi_swap_count(void)` and `void *rs64_vi_current_fb(void)` for tests and the renderer.
  - RSP/RDP: `osSpTaskLoad` records the task; `osSpTaskStartGo(task)` calls `rs64_gfx_task_hook` (a function pointer, NULL for now) for `M_GFXTASK`, then posts `OS_EVENT_SP` and, for `M_GFXTASK`, `OS_EVENT_DP`; `osSpTaskYield` does nothing, `osSpTaskYielded` returns 0; `osDpGetCounters` zeroes its array; `osDpSetStatus` does nothing.
  - Controller: `osContInit(mq, bitpattern, status)` sets `*bitpattern = 1`, `status[0] = {CONT_TYPE_NORMAL, 0, 0}` and `errno = CONT_NO_RESPONSE_ERROR` for the other three, returns 0; `osContStartQuery` and `osContStartReadData` post `OS_EVENT_SI`; `osContGetQuery` fills the same statuses; `osContGetReadData` gives controller 0 all zero and errno 0, the others `CONT_NO_RESPONSE_ERROR`. `osMotorInit`, `osPfsInitPak` and the other `osPfs*` calls return `PFS_ERR_NOPACK`; `osMotorStart`/`osMotorStop` return it too.
  - EEPROM: `osEepromProbe` returns `EEPROM_TYPE_4K`; `osEepromLongRead/Write(mq, address, buffer, nbytes)` move bytes to and from a 512-byte store at `address * 8`, initially zero, saved to `<save dir>/eeprom.bin` when `rs64_eeprom_set_path(path)` was called; out of range returns -1.
  - `void rs64_unimplemented(const char *name)` (in `unimplemented.c`) prints `unimplemented: <name>` and exits 3.
  - Misc: `osInitialize`, `osInvalDCache`, `osInvalICache`, `osWritebackDCache`, `osWritebackDCacheAll` do nothing; `u32 osResetType = 0`; `u8 osAppNMIBuffer[64]`.
- [ ] **Step 1: Write the failing tests.** `test_rom.c`: sha1 of `"abc"` is `a9993e364706816aba3e25717850c26c9cd0d89d` and of 1,000,000 × `'a'` is `34aa973cd4c4daa4f61eeb2bdbad27316534016f`; a `.v64`-magic file, a `.n64`-magic file, an empty file and a `.z64`-magic file with the wrong sha1 each give -1 and their message. `test_os_services.c` (forked cases as in Task 3): `osGetTime` advances 46,875,000 ± 2% counts over 200 ms of `nanosleep`; a VI event with `retraceCount` 1 arrives 30 ± 3 times in 0.5 s, with 2 arrives 15 ± 2 times; `osPiStartDma` of 16 bytes at `0xB0000010` from a test ROM copies bytes 16-31 and the receiver gets `mb`; a high-priority DMA message is received before a normal one already queued; an M_GFXTASK start delivers the registered SP and DP messages, an M_AUDTASK only SP; EEPROM write then read of block 3 round-trips and address 64 returns -1; `osContGetReadData` gives zero buttons for controller 0.
- [ ] **Step 2: Run** them — Expected: FAIL to link.
- [ ] **Step 3: Implement** the files to the Interfaces.
- [ ] **Step 4: Run** `ctest --test-dir build/native --output-on-failure` — Expected: every test passes.
- [ ] **Step 5: Commit** (Sonnet subagent): `Add the port's time, ROM, DMA, VI, RSP, controller and EEPROM services`.

---

### Task 5: A linked `rs64` executable

**Files:**
- Create: `port/src/main.c`, `port/src/linker_symbols.c`, `tools/port/gen_stubs.py`, `tools/port/test_gen_stubs.py`
- Create: patches for `src/main/boot_threads.c`
- Modify: `port/CMakeLists.txt`, `tools/port/undefined_symbols.py`

**Interfaces:**
- Consumes: `rs64_os_run`, `rs64_rom_load`, `rs64_os_idle`, `rs64_unimplemented`, the `rs64_game` object list.
- Produces:
  - `rs64 --rom <path> [--save-dir <dir>] [--exit-at <milestone>] [--timeout <seconds>]`: loads the ROM (exit 2 with its message on failure), arms a timeout (default none; exit 4 when it fires), calls `rs64_os_run(rs_main)`. `rs64 --help` prints usage and exits 0.
  - `void rs64_milestone(const char *name)` prints `milestone: <name>` and exits 0 when `name` equals `--exit-at`.
  - `tools/port/gen_stubs.py <build_dir> <out.c>`: the symbols the game objects use and neither they nor the port objects define (`rs64_port_objects.txt`, written like `rs64_game_objects.txt`). A symbol whose every relocation in the game objects is a call (`R_X86_64_PLT32`, `R_AARCH64_CALL26`, `R_AARCH64_JUMP26`, read with `llvm-readelf -r`) gets `void <name>(void) { rs64_unimplemented("<name>"); }`; any other symbol is data, and the script exits 1 listing each data symbol the port does not define. Functions `classify_relocations(relocs: dict[str, set[str]]) -> tuple[set[str], set[str]]` (functions, data) and `render_stubs(functions: set[str]) -> str` are unit-tested.
  - `port/src/linker_symbols.c`: definitions for the data symbols the game reads that the N64 link supplied, each with the N64 value where the game uses it as a number (`dataBlockHeaderSize = 0x40`, and so on). Symbols only used by code that a patch removes need no definition.
  - Executable target `rs64`: `rs64_game` objects, `rs64_os`, the port sources, and the generated `build/native/generated/stubs.c` (custom command after both object libraries).
  - Patches to `src/main/boot_threads.c`: `rs_main` without `clearBootBss()` and `clearMainBss()` (the host zeroes bss); `mainBootstrapWorker` without the boot DMA to `D_80100400` and its `osInvalICache`; `idle_thread_handle`'s and `thread3_video_handle`'s final `while (1)` spins become `for (;;) rs64_os_idle();`.
  - `undefined_symbols.py` subtracts symbols the port objects define when `rs64_port_objects.txt` exists, so `docs/port/undefined_symbols.md` lists only what is still missing.
- [ ] **Step 1: Write the failing tests.** `test_gen_stubs.py`: `classify_relocations({"f": {"R_X86_64_PLT32"}, "g": {"R_X86_64_PLT32", "R_X86_64_PC32"}, "h": {"R_AARCH64_CALL26"}})` gives functions `{f, h}` and data `{g}`; `render_stubs({"b", "a"})` emits `a` before `b`, each calling `rs64_unimplemented` with its own name. CTests `rs64_help` (`rs64 --help`, exit 0) and `rs64_rejects_bad_rom` (`rs64 --rom <a 4-byte .v64 file written by the test>`, expects exit 2 and `byte-swapped`).
- [ ] **Step 2: Run** — Expected: FAIL (no script, no target).
- [ ] **Step 3: Implement** to the Interfaces; add the boot patches through `patches.py save`. Fix duplicate global definitions between the three overlays, if the link reports any, with a patch that makes the later one `static` when only its own file uses it, else renames it in the overlay that is not loaded first, each listed in the task report.
- [ ] **Step 4: Run** `cmake --build build/native && ctest --test-dir build/native` — Expected: `rs64` links; every test passes; `gen_stubs.py` reports no undefined data symbol.
- [ ] **Step 5: Regenerate** `python3 tools/port/undefined_symbols.py build/native` — Expected: the libultra class lists only the calls Task 4 did not cover (`guMtxCatL`, `guPerspective`, `guScale` and anything else the report names).
- [ ] **Step 6: Commit** (Sonnet subagent): `Link a native rs64 executable with stubs for what is still missing`.

---

### Task 6: Boot headless through the save-data load

**Files:**
- Create: `port/src/rdram.c`, `port/src/audio_stub.c`, `port/tests/test_rdram.c`, `port/tests/boot_headless.cmake`
- Create: patches for the game files the boot path needs (the list below plus what the run finds)
- Modify: `port/CMakeLists.txt`, `port/tests/CMakeLists.txt`

**Interfaces:**
- Produces:
  - `u8 *rs64_rdram_base(void)` / `u8 *rs64_rdram_end(void)`: an 8 MiB arena (`mmap`, 64-byte aligned) that stands in for the N64's RDRAM where the game computes addresses from `osMemSize` and the end of its bss.
  - `void rs64_guard_low_memory(void)`: on Linux, reserves every free page in `[0x10000, 0x100000000)` with `PROT_NONE` before any game memory is allocated, so a pointer cut to 32 bits faults; called first in `main`.
  - `port/src/audio_stub.c`: `initAudioSubsystem` and the other audio entry points the boot path reaches return success and do nothing (milestone 4 replaces them).
  - Milestone patches: `rs64_milestone("main_loop")` at the start of `mainGameLoop` (`src/main/main_game_loop.c`), `rs64_milestone("first_frame")` after the first `submitGfxFrame` of `runIdleFramesAndLoadSaveData`, and `rs64_milestone("save_loaded")` after its `rs_free(asset);` (`src/main/game_settings_save.c`).
  - CTest `boot_headless`: skips (exit code mapped to "skipped" with `SKIP_RETURN_CODE`) unless `RS64_ROM` or `rogue_squadron.z64` at the repo root exists; runs `rs64 --rom <rom> --exit-at save_loaded --timeout 60` with a fresh `--save-dir` in the build tree; passes when it exits 0 and its output has `milestone: main_loop`, `milestone: first_frame`, `milestone: save_loaded` in that order and no `unimplemented:`.
- Known fixes, each a patch (file references from the 2026-12-13 survey):
  - `partitionFramebufferMemory` (`boot_threads.c:125`): `ramTop` from `rs64_rdram_end()`; `gVideoBufferAddresses` (`display_list_builder.c:90`) and the casts that read it become `uintptr_t`.
  - `initMainHeap` (`boot_threads.c:283`) and `main_heap.c`: heap bounds inside the arena; `(u32)` pointer arithmetic becomes `(uintptr_t)`.
  - `service_workers.c:34-48`: stack alignment arithmetic in `uintptr_t`.
  - `display_list_builder.c:1046`: `OS_CLOCK_RATE_LO` reads `(u32)osClockRate`.
  - `asset_dma_manifest.c`: the data-block header table and each manifest swapped to host order after their DMA (`initDmaSlots` :609-648, `loadDataBlockManifest` :656-689) through a port function `rs64_swap_words32(void *p, size_t nwords)` and a per-entry swap for `ManifestEntry` (`include/common_types.h:50-69`: three `u32`, two `u8`, one `u16`, `char[16]`); `ev->odd` (:397) reads the size field instead of byte `0xB`; the `asset_req`/`asset_load` overlays (:313-341) and `gAssetHandles[(s32)...]` (:577) use pointer-sized fields; `ManifestSegment.data` stays a cart address held in a pointer.
  - `debug_text.c:144-180`: `(u32)font + 0x3C` and `+ 0xC` become `uintptr_t`; the font header's `flags_type` read after swapping its `u16` fields.
  - `overlay_loading.c:54` `loadOverlay`: marks the overlay loaded without DMA; `scene_bss_clear.c:24` `addOverlayGapToHeap` does nothing natively.
  - `game_settings_save.c` / `save_eeprom_pak.c`: any big-endian reads of the `gamesave` asset or the EEPROM image the run exposes.
- [ ] **Step 1: Write the failing tests.** `test_rdram.c`: the arena is 8 MiB, 64-byte aligned, writable end to end; after `rs64_guard_low_memory`, the arena and a fresh `malloc` block are above 4 GiB, and in a forked child, writing through `(u8 *)(uintptr_t)(u32)(uintptr_t)arena` dies of `SIGSEGV`. `boot_headless.cmake` as in the Interfaces.
- [ ] **Step 2: Run** `ctest --test-dir build/native -R 'test_rdram|boot_headless' --output-on-failure` with the ROM present — Expected: FAIL (`test_rdram` does not link; `boot_headless` stops at an `unimplemented:` line or a crash).
- [ ] **Step 3: Implement `rdram.c`, `audio_stub.c`** and the milestone patches; make the known fixes above.
- [ ] **Step 4: Run the boot until it passes.** Each run stops at the first `unimplemented:` line, crash (run it under `gdb -batch -ex run -ex bt`) or watchdog report. A missing libultra call is implemented in `port/src/os/` with a unit test first; a game-code problem is fixed by the smallest patch that makes the native behaviour match the N64's (pointer type, byte order, N64 address), never by changing what the game does. Record each fix in `docs/port/boot_fixes.md` (file, line, what, why). Expected at the end: `boot_headless` passes, and ten consecutive runs pass.
- [ ] **Step 5: Run everything** — `ctest --test-dir build/native` — Expected: all pass; `python3 tools/port/patches.py check` passes.
- [ ] **Step 6: Commit** (Sonnet subagent): `Boot the native port headless through the save-data load`.

---

### Task 7: Record the milestone

**Files:**
- Modify: `docs/port/undefined_symbols.md` (regenerated), `CLAUDE.md`, `README.md`, `docs/ROADMAP.md`, `docs/HISTORY.md`

- [ ] **Step 1: Regenerate** the work list and run `ctest --test-dir build/native` — Expected: all pass, including `undefined_symbols_current`.
- [ ] **Step 2: Document.** `CLAUDE.md` and `README.md`: how to run `rs64` headless (`build/native/rs64 --rom rogue_squadron.z64 --exit-at save_loaded`), `RS64_OS_TRACE`, and that `boot_headless` needs the ROM. `docs/ROADMAP.md`: milestone 2a done, 2b and 2c next. `docs/HISTORY.md`: a dated entry with the patch count, the boot fixes count (from `docs/port/boot_fixes.md`), the remaining undefined symbols per class, and the lessons.
- [ ] **Step 3: Commit** (Sonnet subagent): `Record milestone 2a of the Thor port`.

---

## Later plans

| Plan | Starts from |
|---|---|
| 2b: title-screen assets | `docs/port/boot_fixes.md`; the asset survey of 2026-12-13 (images full and partial header, fonts, HMT/HOB, text, JFIF backdrops, cutscene and animation files on the legal-screen, logo and title path); a native loader per format replacing `loadAndRelocateAsset` and the per-format fixups, with byte-order tests per format; boot target `legal_screen` then `main_menu` |
| 2c: renderer and window | a port `PR/gbi.h` with a wide `Gfx`; patches for the raw-word display-list sites (`texture_loader.c` combine table and inline data, `display_list_builder.c` chunk links and mesh patches, `render_mode_profiler.c`); a C F3D interpreter with an OpenGL ES 3 backend through SDL2, golden-image tests through EGL offscreen; `guPerspective`/`guScale`/`guMtxCatL`; the title screen in a window |
| 3 onward | as in the milestone 0-1 plan's table |
