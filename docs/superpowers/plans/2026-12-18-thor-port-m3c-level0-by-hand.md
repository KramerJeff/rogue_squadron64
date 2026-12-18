# Thor port milestone 3c: level 0 by hand — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** From a fresh save, the owner flies Ambush at Mos Eisley (level 0) by hand on the desktop to the results screen and back to the bridge, and headless CTests drive the same path: live flight, the pause menu and quit, death and game over, mission complete, the extro cutscene, the results screen and the bridge.

**Architecture:** 3a's input scripts already reach the hangar launch from a fresh save, and 3b's demo already flies level 0, so 3c joins them: a script launches level 0 and flies it live. A desktop-only `--complete-mission <frame>` flag calls the game's own `requestMissionComplete()` (the call level 0's script makes when its objectives are done) at a given mission frame, so a test reaches the extro, results and bridge without scripting a whole mission. Before playing, a sweep patches the big-endian views in code first met when flying by hand (live controls, weapons, wingmen, DAT triggers, the pause menu, results and save). Then each stop the runs meet is fixed with a test, and the owner flies it.

**Tech Stack:** C (clang), CMake/Ninja in WSL, SDL2/GLES 3, Python 3 tools, N64Recomp difftests.

**Spec:** `docs/superpowers/specs/2026-12-14-thor-port-m3-mission-design.md` (plan "3c"; its "Owner decisions" bind), which updates milestone 3 of `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`. Read with the 3b ledger `.superpowers/sdd/2026-12-17-thor-port-m3b-demo-mission/progress.md`.

**Why a hook and not a scripted flight to the end.** Live flight is not repeatable: the mission's `dt` comes from the host clock (`mission_flow.c:280-300`), the demo recorder stops after 0x348 steps (`input_and_demo_playback.c:101`), and a scripted flight through every objective would be minutes long and break on any physics change. Everything 3c adds after the objectives (mode 3, the exit fade, `endMissionCleanup`, the save write, the extro on the cinematic overlay, the results screen on a restored menu overlay, the bridge with level 1 unlocked) runs unchanged after `requestMissionComplete()`, so the hook hides no menu bug (spec anti-goal). The objectives themselves are checked by the owner's hand flight (Task 7), which closes the milestone.

**Order.** Tasks 1 and 3-8 write `port/patches/`; run them in order in one build dir. Task 2 touches only `port/src/hand_asm.c`, its difftest and the test CMake, and may run alongside.

## Global Constraints

- Port work never edits `src/` or `include/`; game changes are patches saved with `python3 tools/port/patches.py save build/native/patched <path>`. `git diff --stat master -- src include` stays empty.
- Nothing generated from the ROM (N64Recomp output, captures, screenshots, saves, extracted assets) is committed; it lives under ignored `build/`. Tests that need the ROM skip without it (exit 77 or `SKIP: no ROM`).
- No code comments. LF line endings. Git on Windows through a Sonnet subagent. Build tools in WSL.
- Test first for every change. Tests run by the rule in CLAUDE.md's "Native build" paragraph ("Which native tests to run"): `ctest --test-dir build/native -L unit -j4` plus the nearest boot or menu test after a small fix; the full `ctest --test-dir build/native -j4` and `cmake --build build/android` before every commit and at the end of every task. Every new test carries exactly one label (`unit`, `slow`, `boot`, `menus`). A failure seen only under `-j4` is a bug.
- Every ruling goes to `docs/port/decisions.md` as `3c Task N` and to the ledger; every guess no test confirms goes to `docs/port/open_guesses.md` under a new "## Mission by hand (milestone 3c)" heading (numbers from 78); every fix a run needed goes to `docs/port/boot_fixes.md` under a new "## Milestone 3c: level 0 by hand" section.
- Patch by field name, never by N64 offset; a struct that views another gets a test that compiles the patched file and checks the fields it reads (`port/tests/test_game_*.c`, `rs64_add_game_test`).
- Default controls (owner decision), already wired by 3a in `port/src/input/input.c` and pinned by `test_input_map`: gamepad left stick flies, A = A, B = B, left trigger = Z, right trigger = R, right stick = C buttons, Start = Start, Y not inverted; keyboard arrows fly, X = A, C = B, A = Z, S = R, I/J/K/L = C up/left/down/right, Enter = Start. 3c changes the mapping only if the owner asks (Task 7).
- `--input`, `--complete-mission` and `--fixed-step` exist in desktop builds only, never in the Android build (owner decision for test flags); `strings build/android/rs64 | grep -c -E -- '--(input|complete-mission|fixed-step)'` prints 0.
- No golden image is accepted without the owner's real N64 capture of the same screen; golden tests skip with `SKIP: no reference` until then.
- Rumble waits for milestone 5: `osMotorInit` keeps reporting no pak.

## Review Focus

1. The player crashes into the ground or is shot down (a hand player will, often): the respawn sequence runs, a life is lost, and after the last life the game reaches the game-over results screen and the bridge with no crash. Test in Task 5 (`mission_game_over`).
2. A second mission after the first: from the results screen back to the bridge, launching again (level 0 or the newly unlocked level 1) reaches mission frames with no stale overlay, heap or mission state. Test in Task 6 (`mission_results` launches again).
3. Start pressed at an awkward moment: during the level's in-mission cutscene camera, during the respawn, during the mission-complete fade, or twice quickly; the game pauses or ignores it as on the N64 and never locks up. Test in Task 5 (`mission_roundtrip` presses Start in those windows).
4. Weapons held down for a long time: A held for 20 s of continuous fire, and B pressed more times than the craft has secondary shots; no pool overflows, the HUD count stops at zero. Test in Task 4 (the flight script).
5. A setting changed in the pause menu (the entries with flags 4 and 8, `hud_and_pause_menu.c:1285-1290`) survives quitting the mission: written to the save and read back the same. Test in Task 5 (save readback).

---

### Task 1: The live-mission harness and the owner's captures

**Files:**
- Create: `port/src/mission_hooks.c`, `port/src/mission_hooks.h`, `port/tests/test_mission_hooks.c`, `port/tests/mission.cmake`, `port/tests/scripts/to_mission.txt`
- Modify: `port/src/main.c` (flag `--complete-mission`, desktop only; `rs64_mission_result_note`), `port/include/rs64_native.h`, `port/CMakeLists.txt`, patches to `src/mission_overlay/mission_flow.c`, `src/mission_overlay/hud_and_pause_menu.c`, `src/main/main_game_loop.c`, `src/menu_overlay/medals_and_rank.c` (or the file that runs menu screen 3), `port/patches/...`

**Interfaces:**
- Produces `int rs64_complete_mission_parse(const char *arg);` (1 for a whole number 1..1000000, else 0 and no change) and `int rs64_complete_mission_due(int frame);` (1 exactly once, the first call with `frame >= N`; always 0 when unset) in `mission_hooks.c`, declared in `rs64_native.h`. The `mission_flow.c` patch calls `requestMissionComplete()` when it returns 1, right after `gMissionLoopFrameCount++`.
- Produces `void rs64_mission_result_note(int result);` printing `mission result N`.
- Produces milestones: `pause_menu` (pause menu fully shown, `dimState` reaches 3), `player_respawn` (respawn done, `gMissionMode` back to 0), `mission_end` (after `runMissionLoop` returns in `mainGameLoop`, after printing `mission result N`), `extro_cutscene` (`cinematicLoopBody(level, 1, 0)` starts), `results_screen` (menu screen 3 accepts input). `bridge`, `hangar_launch`, `level_cutscene`, `mission_start` and `mission_frame` exist.
- Produces `port/tests/mission.cmake`: `menus.cmake` plus `-DARGS=<extra rs64 args>`, `-DTIMEOUT` (default 900) and `-DEXPECT=<regex;...>` lines that must appear in stdout; same failure checks as `menus.cmake`. Registered through `rs64_add_mission_test(name script milestone ARGS ... EXPECT ...)`, label `menus`, desktop only.

- [ ] **Step 1:** Through the orchestrator, ask the owner for real N64 captures: a frame of level 0 while flying by hand (chase view with the HUD, in level flight over the town, with the time after mission start), the results screen after completing level 0, and if possible the pause menu, the extro's first shot and a video of a hand-flown run with how many lives a fresh save starts with. Record the request in the ledger; Task 8 waits on the answer, no other task does.
- [ ] **Step 2:** Write `test_mission_hooks.c` (label `unit`): unset never fires; `parse("300")` then `due(299)` 0, `due(300)` 1, `due(301)` 0; a jump past N (`due(360)` after `due(240)`) fires once; `parse("0")`, `"-1"`, `"x"`, `""`, `"3x"`, `"1000001"` fail and change nothing.
- [ ] **Step 3:** Run it. Expected: FAIL (link error).
- [ ] **Step 4:** Implement the hooks, the flag, the milestones and `mission.cmake`. `to_mission.txt` is `to_launch.txt` followed by `wait mission_start`. Register `menus_mission_start` (`to_mission.txt`, exit at `mission_frame#1`, `EXPECT "milestone: level_cutscene"`); it is the first run from the hangar into a live mission, so it may stop; mark it `WILL_FAIL` until Task 4 if it does, and rule on it.
- [ ] **Step 5:** `-L unit`, `menus_launch`, `menus_mission_start`, full suite, Android, the `strings` check. Commit `Add the live mission harness and the mission-complete test flag`.

### Task 2: `floatToInt` in C, and the 3b test minors

**Files:**
- Modify: `port/src/hand_asm.c`, `port/tests/CMakeLists.txt`, `port/CMakeLists.txt` (`test_game_pool` label), `docs/port/undefined_symbols.md` (regenerated)
- Create: `port/tests/difftest_float_to_int.c`

**Interfaces:**
- Produces `s32 floatToInt(f32 x);` (prototype `include/main/080E0.h:6`), the `trunc.w.s` of `asm/main/080E0.s:30`: truncation toward zero; for NaN and values outside the s32 range, `0x7FFFFFFF` (the R4300's result with the invalid-operation trap off). Caller: `updateRumbleMotors` (`controller_si_polling.c:74`).

- [ ] **Step 1:** Write `difftest_float_to_int.c` via `rs64_add_difftest(... FUNCS floatToInt)`: random in-range values, ±0, ±0.5, ±0.999, ±1.5, the largest float below 2^31 and -2^31 compared with N64Recomp's output; a plain unit check for NaN, ±inf, 2^31 and -2^31 - 256 giving `0x7FFFFFFF` (out-of-range inputs are not difftested: N64Recomp's C cast is undefined there).
- [ ] **Step 2:** Run it. Expected: FAIL (`floatToInt` undefined in the test link).
- [ ] **Step 3:** Implement `floatToInt` in `hand_asm.c` (compiled with `-ffp-contract=off` like `spline.c`). Fold in the 3b deferred minors: compile `difftest_libm`'s copy of `n64_libm.c` with `-ffp-contract=off` (set it on the test target's sources, and check with `-v` or the compile command in `compile_commands.json`), and relabel `test_game_pool` `slow` (its 30 s timeout breaks the unit tier's 2 s budget). Rule on whether `floatToInt` should ever see NaN natively (rumble slots are inactive with no pak, `si.c`).
- [ ] **Step 4:** Difftest, `test_labels`, `-L unit`, `python3 tools/port/undefined_symbols.py build/native` (hand-written assembly 3 -> 2), full suite, Android. Commit `Write floatToInt in C and tidy two test settings`.

### Task 3: Sweep code first met when flying by hand

**Files:** patches for the files found; tests in the `test_game_*` file of each subsystem (craft, wingman, hud, npc, scene, sound, menu); new `test_game_results.c` for the results and save path if no existing file fits.

- [ ] **Step 1:** List every byte, halfword and raw-offset view of a 32-bit or wider field, every pointer stored in `s32`/`u32`, every struct padded to N64 offsets and every zero link stand-in in the code a hand flight reaches that the demo did not: live control reads (`controller_input.c:22-84`, `gControllerBindings`, `gPressOnlyButtonMask`), the player craft's throttle, brake, roll and camera views (`player_craft_physics.c`, `player_xwing.c`, the C-button paths), secondary weapons and lock-on (`hud_targeting.c`, the torpedo HOB), wingman orders (`npc_wingman.c`), death and respawn (`mission_flow.c:555-610,845-866`, `advanceRespawnSequence`), objective triggers and messages (`dat_event_triggers.c`, `objective_tracking.c`, `missionStats`), the pause menu tables (`hud_and_pause_menu.c:1140-1300`: `p[i].flags`, `cur->arg`, `savedPressOnlyMasks`, the settings toggles), `endMissionCleanup`, `calculateFriendliesSaved`, the save write (`syncMissionUnlockBitsToSettings`, `game_settings_save.c:614`), the medals view `(u8 *)&gMissionState + 0xC` (`main_game_loop.c:215`), the results screen (`medals_and_rank.c`, `menuOverlayInit` screen 3 in `menu_init_and_unlocks.c:127`), the extro (`cutscene_player.c` with type 1) and the bridge with a second level unlocked (`bridge_level_select.c`). Write the list into `boot_fixes.md`'s 3c section, each marked fixed, not a view, or deferred with why.
- [ ] **Step 2:** For each view, a failing test that compiles the patched file and checks the field by name (seen failing against the old code; the 3b Task 2 ruling forbids landing a view fix without one).
- [ ] **Step 3:** Patch each by name. Tests pass.
- [ ] **Step 4:** `-L unit`, `menus_launch`, `boot_demo_repeat` (the demo must still replay identically), full suite, Android. Commit `Patch the views of big-endian data met when flying by hand`.

### Task 4: Live flight to a stable mission frame

**Files:** whatever each stop needs (patches, converters, renderer), each with a test; `port/tests/scripts/fly_level0.txt`; CTest `mission_fly`.

**Interfaces:** Consumes Task 1's `rs64_add_mission_test`, `to_mission.txt` and milestones.

- [ ] **Step 1:** Write `fly_level0.txt`: `to_mission.txt`, then a flight using every control once and the Review Focus 4 abuse: `stick` turns left, right, climb and dive (40 polls each), `press A 600` (20 s of fire), `press B` eight times more than the X-wing's torpedo count (find it in `weapon_info`), `press Z 30`, `press R 30`, each C button once, then `idle 300`. Register `mission_fly` (exit at `mission_frame#60`, 3600 mission frames; `TIMEOUT 1800`; `EXPECT "milestone: mission_start"`).
- [ ] **Step 2:** Run it. Expected: FAIL at the first stop (or `WILL_FAIL` from Task 1 still holding).
- [ ] **Step 3:** For each stop: root cause (superpowers:systematic-debugging; `RS64_OS_TRACE`, `RS64_GFX_STATS`, `addr2line`), a failing test, the fix, rerun. Record each in `boot_fixes.md`. Remove `WILL_FAIL` from `menus_mission_start` when it passes.
- [ ] **Step 4:** Take `--screenshot` captures during the flight (`--exit-at mission_frame#10+0`, `#30`, `#60`) into `build/golden/m3c_fly_<n>.png`, look at each, and note what looks wrong in `open_guesses.md`.
- [ ] **Step 5:** `mission_fly`, `menus_mission_start`, `boot_demo_repeat`, full suite, Android. Commit `Fly level 0 live from a fresh save` (one commit per coherent group of fixes is fine).

### Task 5: The pause menu, quitting and game over

**Files:** patches as found, each with a test; `port/tests/scripts/pause_quit.txt`, `port/tests/scripts/game_over.txt`; CTests `mission_roundtrip`, `mission_game_over`, `test_game_pause_save` (label `unit`, fixture on `mission_roundtrip`'s save, as `test_game_save_readback` uses `menus_bridge`'s).

- [ ] **Step 1:** Write `pause_quit.txt`: `to_mission.txt`; `press START` while the level's opening cutscene camera runs (if level 0 has one; else right at `mission_start`) and again just after it (Review Focus 3), `wait pause_menu`, `press START` (resume), `idle 30`, `press START`, `wait pause_menu`, toggle one settings entry with flag 4 or 8 (name it and its save bit in the ruling, from the pause tables), then move to the entry with flag 0x80 (quit) and confirm; `wait mission_end`, `wait results_screen`, `press A`, `wait bridge`. Register `mission_roundtrip` (`EXPECT "mission result 0"`). Write `game_over.txt`: `to_mission.txt`, then dive into the ground (`stick 0 -80` until `wait player_respawn`), `press START` during one respawn (Review Focus 3), repeat until the lives run out, `wait mission_end`, `wait results_screen`, `press A`, `wait bridge`. Register `mission_game_over` (`EXPECT "mission result 3"`). `test_game_pause_save` reads the save back through the game's loader and checks the toggled setting bit (Review Focus 5).
- [ ] **Step 2:** Run them. Expected: FAIL.
- [ ] **Step 3:** Fix each stop with a test; record each in `boot_fixes.md`. Respawn and game over are Review Focus 1.
- [ ] **Step 4:** The three tests, `mission_fly`, full suite, Android. Commit `Pause, quit and lose a mission back to the bridge`.

### Task 6: Mission complete, the extro and the results screen

**Files:** patches as found, each with a test; `port/tests/scripts/complete_level0.txt`; CTests `mission_results` and `test_game_results_save` (label `unit`, fixture on `mission_results`' save).

**Interfaces:** Consumes Task 1's `--complete-mission` and milestones `extro_cutscene`, `results_screen`, `mission_end`.

- [ ] **Step 1:** Write `complete_level0.txt`: `to_mission.txt`, a short flight (turn, fire, `idle 60`), then `wait mission_end`, `wait extro_cutscene`, `wait results_screen`, `press A` until `wait bridge`, then launch again from the bridge (`press A`, `wait bridge_craft`, `press A`, `wait hangar`, `press A`, `wait mission_start`) (Review Focus 2). Register `mission_results` (`ARGS --complete-mission 600`, exit at `mission_start#2`, the second mission's start; `EXPECT "mission result 1;milestone: extro_cutscene;milestone: results_screen"`; `TIMEOUT 1800`). `test_game_results_save` reads the save back and checks level 1 unlocked (`maxUnlockedLevel` >= 1) and level 0's medal byte by field name.
- [ ] **Step 2:** Run them. Expected: FAIL.
- [ ] **Step 3:** Fix each stop with a test: the exit fade and `endMissionCleanup`, the cinematic overlay restored after the mission overlay (the first switch back the spec flags), the extro's assets, the menu overlay's initialised data reused for the results screen, the medals and statistics, the save write, the bridge showing two levels. Record each in `boot_fixes.md`.
- [ ] **Step 4:** Capture the results screen (`--exit-at results_screen+3 --screenshot build/golden/m3c_results.png`) and the extro's first second and look at both; note doubts in `open_guesses.md`.
- [ ] **Step 5:** Both tests, `mission_roundtrip`, `menus_back`, full suite, Android. Commit `Complete level 0 through the extro and results to the bridge`.

### Task 7: The owner flies level 0 by hand

**Files:** whatever the owner's run turns up, each with a test; `docs/port/decisions.md`.

- [ ] **Step 1:** Through the orchestrator, ask the owner to run `build/native/rs64 --rom rogue_squadron.z64 --save-dir build/owner_save --window` from a fresh `build/owner_save`, fly level 0 with the gamepad to the results screen and back to the bridge, then fly part of it with the keyboard, and report: crashes or hangs (with the terminal output), anything that looks or sounds wrong next to the N64, how the controls feel (stick range and dead zone, Y direction, trigger travel), and whether the objectives completed as on the N64.
- [ ] **Step 2:** For each report: reproduce with a script where possible (add it to `port/tests/scripts/` with a CTest if it adds coverage the others lack), a failing test, the fix. A control change the owner asks for updates `rs64_input_map`, `test_input_map` and the Global Constraints line in CLAUDE.md's port notes, with a ruling.
- [ ] **Step 3:** Repeat until the owner says level 0 plays to the results screen and back to the bridge. Record the verdict and its date in `decisions.md` (`3c Task 7`) and the ledger.
- [ ] **Step 4:** Full suite, Android. Commit `Fix what the owner's hand flight of level 0 found` (skip if nothing changed).

### Task 8: Golden images of a live mission frame and the results screen

**Files:** Modify `tools/port/golden.py` (targets `mission` and `results`), `tools/port/test_golden.py`, `port/src/mission_hooks.c`/`.h` and `port/src/main.c` (`--fixed-step`, desktop only), the `mission_flow.c` patch, `port/tests/test_mission_hooks.c`, `port/CMakeLists.txt` (CTests `golden_mission`, `golden_results`, `mission_fixed_repeat`, all label `boot`).

**Interfaces:**
- Produces `void rs64_fixed_step_set(int on);` and `int rs64_fixed_step(void);`; with it on, the `mission_flow.c` patch sets `dt = 1.0f / 30.0f` after the game's own clamp, unless the demo's recorded step applies.
- Produces golden targets `mission` (`--input port/tests/scripts/to_mission.txt --fixed-step --exit-at mission_frame#5`) and `results` (`--input port/tests/scripts/complete_level0.txt --fixed-step --complete-mission 300 --exit-at results_screen+3`).

- [ ] **Step 1:** Tests: `test_mission_hooks` checks `rs64_fixed_step` off by default and on after set; `test_golden.py` checks the two targets' arguments; `mission_fixed_repeat` runs `to_mission.txt --fixed-step` twice to `mission_frame#5` and compares the `frame N pos` lines (the 3b `REPEAT` pattern). Register `golden_mission` and `golden_results` with the skip expressions `golden_demo` uses.
- [ ] **Step 2:** Run. Expected: the unit tests FAIL; `mission_fixed_repeat` FAILs or differs.
- [ ] **Step 3:** Implement. If two fixed-step runs still differ, find what carries host timing or state into the mission (menu frames calling `rand()` a varying number of times, see guess 67), and rule: remove the cause in the test path, or mask it in the comparison; never reseed or poke game state outside `--fixed-step`.
- [ ] **Step 4:** With the owner's captures (Task 1): compare `build/golden/mission.new.png` and `results.new.png` with them by eye, fix what differs (each with a test), and `golden.py accept` each only after that comparison. The hand-flown capture will not show the same moment as the scripted frame; compare what can be compared (terrain, sky, HUD, craft) and record the rest as guesses. Until the captures arrive, both tests skip with `SKIP: no reference`.
- [ ] **Step 5:** Full suite, Android, the `strings` check. Commit `Check a live mission frame and the results screen against golden images`.

## Closing checks

- `git diff --stat master -- src include` prints nothing; no game screenshots, captures or saves are tracked.
- `ctest --test-dir build/native -j4` green with the ROM present; `mission_fly`, `mission_roundtrip`, `mission_game_over` and `mission_results` ran rather than skipped; Android builds; the `strings` check prints 0.
- The owner's verdict from Task 7 is recorded.
- Regenerate `docs/port/undefined_symbols.md` (`__udivdi3` and `decrypt_ns_hmt` remain, for 3d); record the milestone in `docs/HISTORY.md` and `docs/ROADMAP.md`, which closes milestone 3's "flies level 0 by hand" goal; 3d (every level loads) follows.
