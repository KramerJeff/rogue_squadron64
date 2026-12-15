# AYN Thor port, milestones 0 and 1: display probe and native compile — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Prove the Thor's bottom screen is a separate Android display one GL context can draw to, and compile every game C file natively with clang, with the matching ROM build unchanged.

**Architecture:** A throwaway-sized Android probe app answers the second-screen question on the device. For the native build, a CMake project in `port/` compiles `src/**/*.c` into an object library with `-DTARGET_NATIVE`; four small guarded changes to shared files (the `INCLUDE_ASM` macro, the inline-assembly float helpers, the rodata padding blocks, and a native `PR/ultratypes.h` that shadows libultra's) let the game code compile on a 64-bit host. A script then lists every symbol the game objects still need, sorted by where it must come from, as the work list for milestone 2.

**Tech Stack:** clang 18, CMake, Ninja (all in WSL `Ubuntu-24.04`, already installed); Python 3 for tooling; Android SDK + NDK, Java, EGL/GLES 3 for the probe.

**Spec:** `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`

## Global Constraints

- `make -j10 && sha1sum build/tyler.z64` must print `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, and `bash tools/check_all.sh` must report `0 failing`, after every change to a shared `src/` or `include/` file.
- Changes to shared game files are few and small, and the SN build must see the exact tokens it sees today. Port-only code lives under `port/`.
- No ROM bytes, extracted assets, or code derived from the ROM's microcode in git or in any build output.
- Never write code comments (repo owner rule).
- Test-driven: write the failing test first, every task.
- Work on the current branch, never `master`. All git work is done by a Sonnet subagent; git runs on the Windows side, never in WSL.
- Build tools run in WSL: `MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/Users/jeffk/projects/rogue_squadron64 && <command>" < /dev/null` (use this worktree's path when working in a worktree).
- LF line endings in every new file.
- `-DTARGET_NATIVE` is the one macro that marks the native build.

## Review Focus

1. **A shared-file change shifts the matching ROM.** Every task that edits `src/` or `include/` ends with the full build, sha1 and `check_all.sh`; a changed object is reverted for that file and handled the fallback way the task names.
2. **A game C file silently missing from the native build** (a new folder such as `src/mission_overlay/level_objective_handling/`). Task 5's test compares the compiled object count with `find src -name '*.c' | wc -l`.
3. **Native type sizes differ between the x86-64 desktop and arm64 Android.** Task 3's static assertions are in a header every native file includes, so the NDK build in milestone 5 fails at compile time if a size is wrong.
4. **The undefined-symbol work list goes stale** as later work defines symbols. Task 6's `--check` mode fails when the committed list and the build disagree.
5. **The probe on a device with one display**, or with the second display refused. The probe must report `PROBE: displays=1` and the refusal reason on screen rather than crash, so a wrong answer is visible.

---

### Task 1: Thor display probe

The answer decides the second-screen design (spec, milestone 0). Device steps are manual: this task's test is the checklist in Step 1, run on the Thor.

**Files:**
- Create: `port/android/display_probe/` (a minimal Gradle project: `settings.gradle`, `build.gradle`, `app/build.gradle`, `app/src/main/AndroidManifest.xml`, `app/src/main/java/rs64/probe/ProbeActivity.java`, `app/src/main/java/rs64/probe/BottomPresentation.java`, `app/src/main/java/rs64/probe/SharedEgl.java`)
- Create: `docs/port/thor_display_probe.md` (results)

**Interfaces:**
- Produces: `docs/port/thor_display_probe.md` with the values in Step 1, which milestone 6's plan reads.

- [ ] **Step 1: Write the results checklist (the test)**

Create `docs/port/thor_display_probe.md` with one empty line per value the probe must report, each also logged as a `PROBE:` logcat line:
`displays` (count from `DisplayManager.getDisplays(DISPLAY_CATEGORY_PRESENTATION)` plus the default), per display `id`, `name`, `width×height`, `refreshRate`, `rotation`; `presentation_shown` (true/false and any exception text); `shared_context` (true when one `EGLContext` made current on both window surfaces drew a frame to each); `top_fps` and `bottom_fps` measured over 10 s with `Choreographer` on each display; `touch_bottom` (true when a touch on the bottom screen reaches the `Presentation`).

- [ ] **Step 2: Confirm the build machine can build an APK**

Run (Windows PowerShell): `where.exe adb; $env:ANDROID_HOME`
Expected: a path for both. If missing, stop and ask the owner to install Android Studio (SDK 34, NDK r26 or later). Do not install it yourself.

- [ ] **Step 3: Implement the probe**

`ProbeActivity` (top screen) owns a `SurfaceView`; `BottomPresentation extends Presentation` owns a second `SurfaceView` on the first presentation display. `SharedEgl` creates one EGL display, config and GLES 3 context and one `EGLSurface` per `SurfaceView`, and on each `Choreographer` frame makes the context current on a surface, clears it to a colour that changes each frame (top red-to-blue, bottom green-to-white), and swaps. Every value from Step 1 goes to the screen as text and to logcat as `PROBE: <key>=<value>`. With one display, or when `Presentation.show()` throws, print `PROBE: displays=1` or `PROBE: presentation_shown=false <exception>` and keep running.

- [ ] **Step 4: Run it on the Thor**

Run: `gradlew installDebug` in `port/android/display_probe`, start the app, wait 15 s, then `adb logcat -d -s ProbeActivity | findstr PROBE:`
Expected: every key from Step 1 appears once. Fill the values into `docs/port/thor_display_probe.md`, and add one line: "Second-screen design holds" when `displays=2`, `presentation_shown=true` and `shared_context=true`; otherwise "Fallback: one tall surface", with the reason.

- [ ] **Step 5: Commit** (Sonnet subagent)

`git add -- port/android/display_probe docs/port/thor_display_probe.md`, message `Add a Thor dual-display probe and its results`.

---

### Task 2: `INCLUDE_ASM` compiles to nothing natively

**Files:**
- Modify: `include/include_asm.h` (the guard `#if !defined(M2CTX) && !defined(PERMUTER)` becomes `#if !defined(M2CTX) && !defined(PERMUTER) && !defined(TARGET_NATIVE)`)
- Create: `port/CMakeLists.txt` (test scaffold only in this task: project `rs64_native`, C, `enable_testing()`, the shared compile options below, and an `add_subdirectory(tests)`)
- Create: `port/tests/CMakeLists.txt`
- Test: `port/tests/test_include_asm.c`

**Interfaces:**
- Produces: CMake variable `RS64_ROOT` = `${CMAKE_CURRENT_SOURCE_DIR}/..` (the repo root); every path below is relative to it.
- Produces: CMake variable `RS64_NATIVE_FLAGS` = `-std=gnu89 -DTARGET_NATIVE -D_LANGUAGE_C -DAVOID_UB -ffreestanding -fno-builtin -fno-strict-aliasing -fwrapv -fcommon -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-incompatible-function-pointer-types -Wno-implicit-function-declaration -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast`, and include order `port/include`, `include`, `ultralib/include`. Every later native target uses both.
- Produces: helper `rs64_add_test(<name> <sources...>)` in `port/tests/CMakeLists.txt` that builds an executable with those flags (but linking the host libc) and registers it with CTest.

- [ ] **Step 1: Write the failing test**

`port/tests/test_include_asm.c`: includes `"common.h"`, contains the line `INCLUDE_ASM("asm/nonmatchings/main/sky", fake_func_80000000);` at file scope and `INCLUDE_RODATA("asm/nonmatchings/main/sky", D_80000000);`, and a `main` returning 0.

- [ ] **Step 2: Run it to see it fail**

Run: `cmake -S port -B build/native -G Ninja && cmake --build build/native --target test_include_asm`
Expected: FAIL, the assembler rejects `.include "include/labels.inc"` or the `.set noat` lines.

- [ ] **Step 3: Change the guard in `include/include_asm.h`** as given under Files.

- [ ] **Step 4: Run the test**

Run: `cmake --build build/native && ctest --test-dir build/native -R test_include_asm --output-on-failure`
Expected: PASS.

- [ ] **Step 5: Verify the matching build**

Run: `make -j10 && sha1sum build/tyler.z64 && bash tools/check_all.sh`
Expected: `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d` and `0 failing`.

- [ ] **Step 6: Commit** (Sonnet subagent): the three new files and `include/include_asm.h`, message `Native build scaffold and INCLUDE_ASM off for TARGET_NATIVE`.

---

### Task 3: Native `PR/ultratypes.h`

libultra types `u32`/`s32` are `long`, 64 bits on the host. The native build puts its own header first in the include path; `ultralib` is not edited.

**Files:**
- Create: `port/include/PR/ultratypes.h`
- Test: `port/tests/test_ultratypes.c`

**Interfaces:**
- Produces: `u8 s8 u16 s16 u32 s32 u64 s64 vu8 vs8 vu16 vs16 vu32 vs32 vu64 vs64 f32 f64` from `<stdint.h>` fixed-width types, `TRUE`, `FALSE`, `NULL` and the include guard `_ULTRATYPES_H_` exactly as `ultralib/include/PR/ultratypes.h` names them, plus `_Static_assert`s that `sizeof(u32) == 4`, `sizeof(s64) == 8`, `sizeof(f32) == 4`, `sizeof(f64) == 8`. Every native file includes it through `PR/os.h` or directly.

- [ ] **Step 1: Write the failing test** — `test_ultratypes.c` includes `"PR/ultratypes.h"` and `"PR/os.h"` and returns nonzero from `main` unless `sizeof(u32) == 4 && sizeof(s32) == 4 && sizeof(u16) == 2 && sizeof(s64) == 8 && (s32)0xFFFFFFFF == -1`.
- [ ] **Step 2: Run it** — `cmake --build build/native && ctest --test-dir build/native -R test_ultratypes` — Expected: FAIL (`u32` is 8 bytes).
- [ ] **Step 3: Write `port/include/PR/ultratypes.h`** with the Interfaces contents.
- [ ] **Step 4: Run it** — Expected: PASS.
- [ ] **Step 5: Commit** (Sonnet subagent), message `Native fixed-width libultra types`.

---

### Task 4: One shared header for the float helpers; rodata padding off natively

49 game files define `fabsfAsm`, `sqrtfAsm` or `sqrtfAsmMovable` with identical one-line inline-assembly bodies, and 15 files emit rodata padding words through a top-level `__asm__(".section .rodata\n...")`.

**Files:**
- Create: `include/fp_asm_helpers.h`
- Modify: the 49 files from `grep -rl "fabsfAsm\|sqrtfAsm" src` (each local definition line replaced in place by `#include "fp_asm_helpers.h"`; a file defining two helpers gets one include line)
- Modify: the 15 files from `grep -rl '__asm__(".section .rodata' src` (each such block wrapped in `#ifndef TARGET_NATIVE` / `#endif`)
- Test: `port/tests/test_fp_helpers.c`

**Interfaces:**
- Produces: in `include/fp_asm_helpers.h`, guarded `FP_ASM_HELPERS_H`: under `TARGET_NATIVE`, `static inline f32 fabsfAsm(f32 x)`, `sqrtfAsm`, `sqrtfAsmMovable` returning `__builtin_fabsf(x)` / `__builtin_sqrtf(x)`; otherwise the three existing definitions, byte for byte as they are in the game files today (`volatile` on `fabsfAsm` and `sqrtfAsm`, none on `sqrtfAsmMovable`).

- [ ] **Step 1: Write the failing test** — `test_fp_helpers.c` includes `"PR/ultratypes.h"` and `"fp_asm_helpers.h"`; `main` returns nonzero unless `fabsfAsm(-2.5f) == 2.5f && sqrtfAsm(9.0f) == 3.0f && sqrtfAsmMovable(16.0f) == 4.0f`.
- [ ] **Step 2: Run it** — Expected: FAIL, `fp_asm_helpers.h` not found.
- [ ] **Step 3: Create `include/fp_asm_helpers.h`**; run the test — Expected: PASS.
- [ ] **Step 4: Replace the 49 local definitions and guard the 15 rodata blocks.** The two multi-line definitions (`grep -rn -A2 "static inline f32 \(fabsf\|sqrtf\)Asm" src | grep -v "__asm__ volatile(\"" `) are replaced the same way.
- [ ] **Step 5: Verify the matching build** — `make -j10 && sha1sum build/tyler.z64 && bash tools/check_all.sh` — Expected: the sha1 above and `0 failing`. For any file that now differs, restore its local definition wrapped in `#ifndef TARGET_NATIVE` / `#else` / `#include "fp_asm_helpers.h"` / `#endif`, and re-run until it matches.
- [ ] **Step 6: Commit** (Sonnet subagent), message `Share the float asm helpers in one header and guard rodata padding for native`.

---

### Task 5: Every game file compiles natively

**Files:**
- Modify: `port/CMakeLists.txt` (object library `rs64_game` from `file(GLOB_RECURSE ... ${RS64_ROOT}/src/*.c)`, with `RS64_NATIVE_FLAGS`)
- Create: `port/tests/check_object_count.cmake`
- Modify: shared game files and `port/include/` shims only as Step 4 allows

**Interfaces:**
- Consumes: `RS64_NATIVE_FLAGS`, the include order, and the headers from Tasks 2–4.
- Produces: CMake target `rs64_game` (OBJECT library) that milestone 2 links.

- [ ] **Step 1: Write the failing test** — `check_object_count.cmake` counts `.o` files under `rs64_game`'s object directory and compares with the number of `src/**/*.c` files; registered in CTest as `native_object_count`, depending on `rs64_game`.
- [ ] **Step 2: Run it** — `cmake --build build/native -k 0 2>&1 | tail -5; ctest --test-dir build/native -R native_object_count` — Expected: FAIL; save the failing file list to the scratchpad.
- [ ] **Step 3: Fix failures by category, most common first.** Allowed fixes, in order of preference: (a) a flag added to `RS64_NATIVE_FLAGS`; (b) a header in `port/include/` that shadows a libultra header; (c) a guarded change to a shared game file under `#ifdef TARGET_NATIVE`, smallest possible, with no change to the SN token stream. Not allowed: changing a game function's logic, or a `#ifdef` around a whole function body.
- [ ] **Step 4: Run the test** — Expected: PASS, and `cmake --build build/native` prints no errors.
- [ ] **Step 5: Verify the matching build** if Step 3 touched `src/` or `include/` — same command and expected output as Task 2 Step 5.
- [ ] **Step 6: Commit** (Sonnet subagent), message `Compile every game C file natively`; list each category of fix in the commit body.

---

### Task 6: The undefined-symbol work list

**Files:**
- Create: `tools/port/undefined_symbols.py`
- Create: `tools/port/test_undefined_symbols.py`
- Create: `docs/port/undefined_symbols.md` (generated)
- Modify: `port/CMakeLists.txt` (CTest `undefined_symbols_current` running `python3 tools/port/undefined_symbols.py --check build/native`)

**Interfaces:**
- Consumes: the `rs64_game` objects.
- Produces: `classify(symbol: str, tables: dict[str, set[str]]) -> str`, returning one of `libultra`, `hand_written_asm`, `asm_rodata`, `linker`, `libc`, `other`; and the command `undefined_symbols.py [--check] <build_dir>` that runs `llvm-nm -u` over the objects, removes symbols some object defines, classifies the rest and writes `docs/port/undefined_symbols.md` (one table per class, sorted, with counts), or with `--check` exits 1 when that file would change. The tables come from: `ultralib/src/**/*.c` and `*.s` function names (`libultra`); the function names in `docs/hand_written_asm/hand_written_asm.md` and those blocks' entries in `symbol_files/main_overlay.txt` (`hand_written_asm`); every `INCLUDE_RODATA` name in `src/` (`asm_rodata`); names ending `_ROM_START`, `_ROM_END`, `_VRAM`, `_BASEROM_START`, `_ROM_SIZE` or defined in `provisional.ld` (`linker`); `memcpy memset strlen strcpy sprintf bcopy bzero bcmp` (`libc`).

- [ ] **Step 1: Write the failing tests** — `test_undefined_symbols.py` (unittest): `classify("osRecvMesg", t) == "libultra"`, `classify("musyxSynthFrame", t) == "hand_written_asm"`, `classify("mission_overlay_ROM_START", t) == "linker"`, `classify("memcpy", t) == "libc"`, `classify("someUnknown", t) == "other"`, with `t` a small fixture dict; and a test that `--check` returns 1 when the generated text differs from a temp file's contents.
- [ ] **Step 2: Run them** — `python3 tools/port/test_undefined_symbols.py` — Expected: FAIL, module not found.
- [ ] **Step 3: Implement `tools/port/undefined_symbols.py`** to the Interfaces.
- [ ] **Step 4: Run the tests** — Expected: PASS.
- [ ] **Step 5: Generate the list** — `python3 tools/port/undefined_symbols.py build/native && ctest --test-dir build/native --output-on-failure` — Expected: the doc is written; every CTest passes. Review the `other` table: each entry there needs a line in the doc saying where it should come from.
- [ ] **Step 6: Record the milestone** — add the native build commands to `CLAUDE.md` (Build and verify) and `README.md` (build pipeline), and a dated entry to `docs/ROADMAP.md` and `docs/HISTORY.md` saying milestones 0 and 1 are done, with the probe's verdict and the undefined-symbol counts per class.
- [ ] **Step 7: Commit** (Sonnet subagent), message `List the symbols the native build still needs`.

---

## Later plans

Each is written when the one before it is done, from the spec and from what the earlier milestones found (the probe's verdict, the undefined-symbol list):

| Plan | Spec milestone | Starts from |
|---|---|---|
| Boot to title on the desktop | 2 | `docs/port/undefined_symbols.md`: the `libultra`, `linker` and `libc` classes become `port/` code; wide `Gfx`; F3DEX renderer; asset loaders for the title screen |
| Play a mission on the desktop | 3 | the `hand_written_asm` class, with Unicorn differential tests; the remaining asset formats |
| Sound | 4 | the hand-written C audio microcode, MusyX synth and GSM decoder, with the local-only RSP comparison test |
| Android, one screen | 5 | the NDK build of `rs64_game` (Task 3's static assertions on arm64), SDL2 app, ROM picker, controls, rumble, saves |
| Both screens | 6 | `docs/port/thor_display_probe.md` and the mockup in the spec |
| Widescreen and 60 fps | 7 | a frame-timing measurement first |
| Play-through | 8 | a checklist of every mission, cutscene and menu |
