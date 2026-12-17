# Thor port milestone 3a: input and menus — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** From a fresh save, a desktop player with a gamepad or keyboard, and a headless test with an input script, get from the title through account select, name entry, the bridge and the hangar to the launch of level 0.

**Architecture:** The title's frame rate is fixed first, since everything after it runs on the title's loop. `port/src/input/` maps SDL gamepad and keyboard state to an `OSContPad` that `osContGetReadData` returns; on the desktop an `--input` script can replace the live pad, its presses keyed to screen milestones the patches emit. Each menu screen is then driven until it works, its raw-blob views patched and tested; `evalCubicSplineAtTime` becomes C for the hangar camera; overlays get their data restored and bss cleared on each switch, as the N64's DMA does.

**Tech Stack:** C (clang), CMake/Ninja in WSL, SDL2, Python 3 tools, N64Recomp (difftests, at `~/ppl-tools/N64Recomp-build`).

**Spec:** `docs/superpowers/specs/2026-12-14-thor-port-m3-mission-design.md` (its "Owner decisions" section binds this plan), which updates milestone 3 of `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`.

## Global Constraints

- Port work never edits `src/` or `include/`; game changes are patches saved with `python3 tools/port/patches.py save build/native/patched <path>`.
- Nothing generated from the ROM (N64Recomp output, captures, screenshots, saves holding game data) is committed; it lives under ignored `build/`. Tests that need the ROM skip (exit 77 or the `SKIP: no ROM` message) without it.
- No code comments. LF line endings. Git on Windows through a Sonnet subagent. Build tools in WSL.
- Test first for every change; tests run by the rule in CLAUDE.md's "Native build" paragraph ("Which native tests to run"): `-L unit` plus the nearest boot or menu test after a small fix; each task ends, and each commit follows, `ctest --test-dir build/native -j4` green and `cmake --build build/android` succeeding.
- Every ruling goes to `docs/port/decisions.md` and the ledger; every guess no test confirms goes to `docs/port/open_guesses.md` under a new "Menus (milestone 3a)" heading; every fix the boot needed goes to `docs/port/boot_fixes.md`.
- The matching ROM build is untouched (`git diff --stat master -- src include` stays empty).
- Default controls (owner decision): gamepad left stick flies, A = A, B = B, left trigger = Z, right trigger = R, right stick = C buttons, Start = Start, Y not inverted; keyboard arrows fly, X = A, C = B, A = Z, S = R, I/J/K/L = C up/left/down/right, Enter = Start.
- `--input` and `--mission` exist in desktop builds only, never in the Android build (owner decision).
- Rumble waits for milestone 5: `osMotorInit` keeps reporting no pak.

## Review Focus

1. A gamepad plugged in or pulled out while the game runs: the pad stays "connected" to the game (errno 0) and reads neutral while no device is present, so the game never latches "no controller". Test in Task 2.
2. A stick held at a diagonal or at full deflection on a real gamepad: the N64 values stay within ±80 on each axis and the dead zone returns exact 0 near centre. Test in Task 2.
3. An input script with a typo, an unknown milestone or a press for a screen that never comes: the run fails with a clear message naming the line, rather than hanging until the timeout. Test in Task 3.
4. A press that lands during a fade, when the game ignores input: the script's `wait` on the next screen's milestone keeps later presses from running ahead. Test in Task 7 (the boot script uses milestone waits only, no fixed delays between screens).
5. Returning to the menu from the hangar or bridge (B back out) after an overlay switch: the menu's statics start from their initial values. Test in Task 8.

---

### Task 1: The title keeps its frame rate

**Files:** Modify `port/src/main.c` (`--exit-at <milestone>+<seconds>`), `port/src/present.c` if needed; whatever the root cause needs (likely a patch or `port/src/os/`); test `port/tests/title_rate.cmake`, registered in `port/CMakeLists.txt` like `boot_title`.

**Interfaces:** Produces `--exit-at <milestone>+<seconds>`: exit once `<seconds>` have passed after the milestone (wall clock), printing `frames: <n>` (presented frames since the milestone) before exiting. Later tasks use it.

- [ ] **Step 1:** Write `title_rate.cmake`: boot `--exit-at title_screen+10 --headless`, parse `frames: N`, fail unless N >= 200 (20 a second; the game runs at 30 during the intro).
- [ ] **Step 2:** Run it. Expected: FAIL (the research measured about one graphics task every 2 s once the title is up), or fail to parse because the flag is new; implement the flag first, then see the rate failure.
- [ ] **Step 3:** Find the root cause with superpowers:systematic-debugging (`RS64_OS_TRACE=1`, `RS64_GFX_STATS=1`; compare the intro loop with the title loop: a retrace wait, a message queue that never fills, a busy-wait without `osYieldThread`, a timer). Fix the cause, not the symptom, and record it in `boot_fixes.md`.
- [ ] **Step 4:** Run `title_rate`, `boot_title`, `boot_audio`. Expected: all pass.
- [ ] **Step 5:** Commit `Keep the title running at full rate`.

### Task 2: Gamepad and keyboard input

**Files:** Create `port/src/input/input.c`, `port/src/input/input.h`; modify `port/src/os/si.c`, `port/src/main.c` (SDL event pump if not already there), `port/CMakeLists.txt` (new object library or add to `rs64_os`); test `port/tests/test_input_map.c`.

**Interfaces:**
- Produces `typedef struct RS64InputState { s16 lx, ly, rx, ry; u16 lt, rt; u32 buttons; u32 keys; } RS64InputState;` with `RS64_PAD_*` bits for gamepad buttons (A, B, X, Y, START, BACK, LB, RB, DPAD_*) and `RS64_KEY_*` bits for the mapped keys (UP, DOWN, LEFT, RIGHT, X, C, A, S, I, J, K, L, ENTER).
- Produces `void rs64_input_map(const RS64InputState *in, OSContPad *out);` pure, the owner's default mapping from Global Constraints; triggers count as pressed above 50% travel; the right stick gives a C button past half deflection; the D-pad maps to the N64 D-pad.
- Produces `void rs64_input_poll(OSContPad *out);` reading SDL (gamepad first, keyboard OR'd in), or neutral with `errno` 0 when SDL or a device is missing.

- [ ] **Step 1:** Write `test_input_map.c`: neutral state gives button 0, stick 0, 0; each mapped gamepad button and key sets exactly its N64 bit (A_BUTTON, B_BUTTON, Z_TRIG, R_TRIG, START_BUTTON, U/L/D/R_CBUTTONS, U/L/D/R_JPAD); left stick full right gives stick_x 80, full up gives stick_y 80 (SDL up is negative), full diagonal gives both within ±80; a stick inside the dead zone (8000 of 32767) gives exact 0; arrows give ±80; Y is not inverted.
- [ ] **Step 2:** Run it. Expected: FAIL (link error, no `rs64_input_map`).
- [ ] **Step 3:** Implement `rs64_input_map` and `rs64_input_poll`; `osContGetReadData` fills port 0 from `rs64_input_poll`, ports 1-3 stay `CONT_NO_RESPONSE_ERROR`. Opening and closing SDL game controllers on device events keeps port 0 connected (Review Focus 1).
- [ ] **Step 4:** Run `test_input_map` and the full suite. Expected: PASS.
- [ ] **Step 5:** Commit `Read the gamepad and keyboard as the N64 controller`.

### Task 3: Input scripts (desktop only)

**Files:** Create `port/src/input/script.c`, `port/src/input/script.h`; modify `port/src/main.c` (`--input <file>`, compiled out on Android), `port/src/input/input.c`; test `port/tests/test_input_script.c`.

**Interfaces:**
- Consumes `rs64_milestone(const char *name)` (port/src/main.c) to learn the screen.
- Produces `int rs64_script_load(const char *text, char *err, int errlen);` (0 or -1 with `line N: <reason>` in `err`), `void rs64_script_milestone(const char *name);`, `int rs64_script_poll(OSContPad *out);` (1 while a script is active), `int rs64_script_done(void);`.
- Script lines: `wait <milestone>`, `idle <polls>`, `press <buttons> [polls]` (default 3 polls held, then 3 released), `stick <x> <y> <polls>`, `#` comments, blank lines. Button names: `A B Z R L START CU CD CL CR DU DD DL DR`.

- [ ] **Step 1:** Write `test_input_script.c`: a script `wait title_screen / press A / press START 5` gives neutral polls until `rs64_script_milestone("title_screen")`, then A held 3 polls and released 3, then START held 5; `stick 80 -80 4` gives those values for 4 polls; an unknown button, a bad number and an unknown command each fail to load with `line N:` naming the line (Review Focus 3); `rs64_script_done()` turns 1 after the last line; a `wait` on a milestone that never comes keeps the pad neutral.
- [ ] **Step 2:** Run it. Expected: FAIL (link error).
- [ ] **Step 3:** Implement. In `main.c`, `--input` reads the file, fails at start with the loader's message, and while the script is active `osContGetReadData` uses it instead of the live pad. A script still waiting when the run times out prints `input: still waiting for <milestone> (line N)`. Under `__ANDROID__` the flag and `script.c` are left out of the build.
- [ ] **Step 4:** Run `test_input_script`, the full suite and the Android build. Expected: PASS; `strings build/android/rs64 | grep -c -- --input` prints 0.
- [ ] **Step 5:** Commit `Drive the controller from an input script on the desktop`.

### Task 4: The title to account select

**Files:** Patches as found (start with `src/menu_overlay/menu_screens.c`: `allocScreenWipeMesh` around line 3588 and `updateScreenWipeMesh` around 3651, a raw 0x137C-byte blob with pointers at N64 offsets); test `port/tests/test_game_screen_wipe.c` (compiles the patched file, as `test_game_musyx_views.c` does); `port/tests/scripts/to_account.txt`; CTest `menus_account` in `port/tests/menus.cmake`.

**Interfaces:**
- Produces milestones `account_select` and, where screens begin, a milestone per screen this and later tasks need: `name_entry`, `bridge`, `hangar`, `hangar_launch` (each a one-line patch calling `rs64_milestone`, emitted once per entry to the screen).
- Produces `port/tests/menus.cmake`: runs `rs64 --headless --input <script> --exit-at <milestone> --timeout 300` with a fresh save in `build/`, fails on a crash, a non-zero exit or an `input: still waiting` line. Later tasks add one CTest each with their own script.

- [ ] **Step 1:** Write `test_game_screen_wipe.c` (the wipe mesh built by the patched `allocScreenWipeMesh` has every pointer field pointing inside the allocation and `updateScreenWipeMesh` runs one step without touching memory past it) and `to_account.txt` (`wait title_screen`, `idle 60`, `press A`), and register `menus_account` (`--exit-at account_select`).
- [ ] **Step 2:** Run both. Expected: FAIL (the research saw the crash in `updateScreenWipeMesh` on the first A).
- [ ] **Step 3:** Patch the wipe blob to native layout (a struct for the 0x137C-byte block, or 64-bit pointer slots), add the milestones, and fix whatever else the run meets before `account_select`, each fix with a test (Global Constraints).
- [ ] **Step 4:** Run both and the full suite. Expected: PASS.
- [ ] **Step 5:** Commit `Get from the title to account select`.

### Task 5: Account select and name entry to the bridge

**Files:** Patches as found (account carousel and name wheel in `src/menu_overlay/menu_screens.c` around lines 1577-1592; `game_settings_save.c` for the new account); tests per fix; `port/tests/scripts/to_bridge.txt`; CTest `menus_bridge`.

- [ ] **Step 1:** Write `to_bridge.txt`: `wait title_screen`, `idle 60`, `press A`, `wait account_select`, `press A`, `wait name_entry`, `idle 30`, three `press A` lines, `press A` on YES, then `--exit-at bridge`; register `menus_bridge`.
- [ ] **Step 2:** Run it. Expected: FAIL (a crash, a hang or `input: still waiting`).
- [ ] **Step 3:** Fix what the run meets, each raw-blob view patched with a test that compiles the patched file; the saved account named "AAA" appears in the save file under `build/` (check the save data with a test that reads it back through the game's loader).
- [ ] **Step 4:** Run `menus_account`, `menus_bridge` and the full suite. Expected: PASS.
- [ ] **Step 5:** Commit `Create an account and reach the bridge`.

### Task 6: `evalCubicSplineAtTime` in C

**Files:** Modify `port/src/hand_asm.c` (or a new `port/src/spline.c`); `port/tests/recomp_runtime.c` / `.h` (model the FPU FR bit: odd single-precision registers when FR=0 alias the high half of the even double, as on the R4300); test `port/tests/difftest_spline.c` via `rs64_add_difftest`; regenerate `docs/port/undefined_symbols.md`.

**Interfaces:** Produces `evalCubicSplineAtTime` with the prototype the game declares (find it in `include/` and the callers `hangar_scene.c:1062-1204`, `model_projection_helpers.c:38,192`).

- [ ] **Step 1:** Write `difftest_spline.c`: random spline tables and times (including times before the first key, after the last, exactly on keys, and negative), compared field by field with the N64Recomp output of `asm/main/192E0.s:650`; extend `test_recomp_funcs` or add a runtime test proving the FR bit model (a `mtc1` to an odd register with FR=0 reads back through the even double).
- [ ] **Step 2:** Run it. Expected: FAIL (the stub prints `unimplemented: evalCubicSplineAtTime`, or the runtime test fails).
- [ ] **Step 3:** Implement the FR bit in the runtime and the C function; where the assembly compares floats as integers, the C does the same on the bit patterns.
- [ ] **Step 4:** Run the difftest, the full suite, `python3 tools/port/undefined_symbols.py build/native`. Expected: PASS, one fewer hand-written symbol.
- [ ] **Step 5:** Commit `Write the hangar camera spline in C`.

### Task 7: The bridge and hangar to the launch

**Files:** Patches as found (`src/menu_overlay/bridge_level_select.c` around 632-671, `hangar_scene.c` around 1062-1204); tests per fix; `port/tests/scripts/to_launch.txt`; CTest `menus_launch`.

**Interfaces:** Consumes Task 6's `evalCubicSplineAtTime`; the `hangar_launch` milestone is emitted where the hangar hands over to the mission flow (the A after the fly-in, `hangar_scene.c:1112`).

- [ ] **Step 1:** Write `to_launch.txt` (the bridge script, then `wait bridge`, `press A`, `press A`, `wait hangar`, `press A` once the fly-in has finished: a milestone `hangar_ready` if the 3 s fly-in drops early presses, else `idle 100`; `--exit-at hangar_launch`); register `menus_launch`. Waits between screens are milestones only (Review Focus 4).
- [ ] **Step 2:** Run it. Expected: FAIL.
- [ ] **Step 3:** Fix what the run meets, each with a test.
- [ ] **Step 4:** Run the three `menus_*` tests and the full suite. Expected: PASS.
- [ ] **Step 5:** Commit `Reach the launch of level 0 from a fresh save`.

### Task 8: Overlays restart from their initial data

**Files:** Modify `port/CMakeLists.txt` (overlay sources compiled with a forced include that puts their data and bss in named sections, and `-fno-common`), create `port/src/overlay_state.c` / `.h`, patch `src/main/overlay_loading.c` (`loadOverlay` calls the restore); tests `port/tests/test_overlay_state.c` and CTest `menus_back` with `port/tests/scripts/back_to_menu.txt`.

**Interfaces:** Produces `void rs64_overlay_snapshot(void);` (at start, before game code runs) and `void rs64_overlay_restore(int overlay);` (copies the saved data back and zeroes the bss of the overlay being loaded; overlay ids as `loadOverlay` takes them).

- [ ] **Step 1:** Write `test_overlay_state.c` (a variable in a test section changed after the snapshot is back to its initial value after `rs64_overlay_restore`, and a bss variable is zero; another overlay's variables are untouched) and `back_to_menu.txt` (reach the bridge, `press B` back to the title or account screen, return to the bridge; then exit), with `menus_back` also checking that a chosen menu static (pick one the menu changes and reads at entry, named in the test) is back at its initial value on re-entry (Review Focus 5).
- [ ] **Step 2:** Run both. Expected: FAIL.
- [ ] **Step 3:** Implement the sections, snapshot and restore; `loadOverlay` restores only on a real switch, as the N64 reloads only then.
- [ ] **Step 4:** Run all `menus_*` tests, the full suite and the Android build. Expected: PASS.
- [ ] **Step 5:** Commit `Restore overlay data on each switch, as the N64 does`.

## Closing checks

- `git diff --stat master -- src include` prints nothing; `git ls-files | grep -i -E '\.(wav|png|eep|sav)$'` lists only `docs/superpowers/specs/mockups/bottom-screen.png`.
- `ctest --test-dir build/native -j4` is green with the ROM present, the `menus_*` tests ran rather than skipped, and the Android build succeeds.
- The owner tries the desktop build with a gamepad or keyboard from the title to the hangar launch and says whether the controls feel right; ask for real N64 captures of account select, name entry, the bridge and the hangar before 3b's golden images.
- Record the milestone in `docs/HISTORY.md` and `docs/ROADMAP.md`; regenerate `docs/port/undefined_symbols.md`.
