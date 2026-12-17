# Thor port milestone 3b: the demo mission draws — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Left idle on the title, the game runs its attract demo (level 0, Ambush at Mos Eisley, with recorded input) through the level cutscene into the mission and draws a stable mission frame, checked by a CTest and, once the owner supplies a real N64 capture, a golden image.

**Architecture:** A `boot_demo` test drives the run and names where it stops. Before playing, a sweep finds and patches the byte, halfword and offset views of big-endian data in mission code, the class of bug behind every 3a fix. DAT item bodies are converted per item type. The renderer gains Factor 5's triangle generator (0x05) and fog. Then each stop the demo meets is fixed with a test, until it reaches a mission frame.

**Tech Stack:** C (clang), CMake/Ninja in WSL, SDL2/GLES 3, Python 3 tools, N64Recomp difftests.

**Spec:** `docs/superpowers/specs/2026-12-14-thor-port-m3-mission-design.md` (plan "3b"; its "Owner decisions" bind), which updates milestone 3 of `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`.

## Global Constraints

- Port work never edits `src/` or `include/`; game changes are patches saved with `python3 tools/port/patches.py save build/native/patched <path>`.
- Nothing generated from the ROM (N64Recomp output, captures, screenshots, saves, extracted assets) is committed; it lives under ignored `build/`. Tests that need the ROM skip without it (exit 77 or `SKIP: no ROM`).
- No code comments. LF line endings. Git on Windows through a Sonnet subagent. Build tools in WSL.
- Test first for every change. Tests run by the rule in CLAUDE.md's "Native build" paragraph ("Which native tests to run"): `-L unit` plus the nearest boot or menu test after a small fix; the full `ctest --test-dir build/native -j4` and `cmake --build build/android` before every commit and at the end of every task. Every new test carries one tier label (`unit`, `slow`, `boot`, `menus`).
- Every ruling goes to `docs/port/decisions.md` (`3b Task N`) and the ledger; every guess no test confirms goes to `docs/port/open_guesses.md` under a new "## Mission (milestone 3b)" heading; every fix the run needed goes to `docs/port/boot_fixes.md` under a 3b section.
- Patch by field name, never by N64 offset; a struct that views another struct gets a test that compiles the patched file and checks the fields it reads (pattern: `port/tests/test_game_*.c`, `rs64_add_game_test`).
- No mission golden image is accepted without the owner's real N64 capture of the same frame (spec anti-goal).
- `git diff --stat master -- src include` stays empty.

## Review Focus

1. The demo's recorded input replays the same way every run: two `boot_demo` runs reach the same mission frame number with the same craft position (printed by the milestone). Test in Task 1.
2. A DAT item type the converter does not know: the load fails loudly naming the type, rather than handing the game a half-swapped body. Test in Task 3.
3. A 0x05 triangle-generator command with zero faces, or faces that reference the last vertex in the cache: no out-of-range read. Test in Task 4.
4. Fog with the fog multiplier at its extremes (fully fogged, no fog): shade alpha clamps to 0..255 and fog-disabled geometry is untouched. Test in Task 5.
5. A mission run long enough to cycle the heap (the demo plays for over a minute): no block kept across a screen change is reused (the 3a MusyX lesson). Test in Task 6 (the run lasts at least 60 s of mission time).

---

### Task 1: The `boot_demo` harness

**Files:** patches emitting milestones `demo_start` (the title hands over to the demo), `level_cutscene` (the level's cutscene starts), `mission_start` (`initMission` done) and `mission_frame` (every 60th mission frame, printing the frame number and the player craft's position); `port/tests/boot_demo.cmake`; CTest `boot_demo` (label `boot`, `--exit-at mission_frame` after N frames given by `-DFRAMES`, default 300; `--headless`, `--timeout 400`).

- [ ] **Step 1:** Write `boot_demo.cmake`: boot headless with no input, exit at the `mission_frame` milestone, fail on a crash, `unimplemented:`, the audio-mixer warning, or a missing milestone; print the last milestone reached. Register it.
- [ ] **Step 2:** Run it. Expected: FAIL (the 2026-12-17 probe crashed in `instantiateHobObjectByName` via `updateDestructionDebrisNpc`, `craft_npc_spawning.c:764`, from `updateActiveGridCellState` in the level cutscene).
- [ ] **Step 3:** Add the milestones (one-line patches; `mission_frame` also prints `frame N pos x y z`), and a second run comparison for Review Focus 1 (the test runs twice when `-DREPEAT=1`, comparing the last `mission_frame` line; plain runs once).
- [ ] **Step 4:** Run. Expected: still FAIL at the same crash, now reporting `last milestone: level_cutscene`.
- [ ] **Step 5:** Commit `Add the attract demo boot test` (the test is expected red until Task 6; mark it `WILL_FAIL` only if a red test would block the commit rule, and rule on it).

### Task 2: Sweep mission code for views of big-endian data

**Files:** patches for the files found; tests per struct.

- [ ] **Step 1:** List every byte, halfword and raw-offset view of a 32-bit or larger field, every pointer stored in `s32`/`u32`, and every struct padded to N64 offsets, in the files a mission runs (mission overlay, main code reached from `initMission`, `cinematic_overlay` level-cutscene paths). Start from the spec's list (`player_craft_physics.c:185,191,205,1171,2038,2044,1159,1437`, `npc_wingman.c:821,1014-1022`, `display_list_builder.c:2494`, `npc_static_structure.c:84`, the 14 `s32` pointers incl. `dat_event_triggers.c:143-148`, `npc_ground_transport.c:766`), `getScreenWidth`/`getScreenHeight` (`level_config.c:453-458`), `sndEmitterVoiceID`, `PauseLight`, `ShadowFace`, `(u32)gHangarBayDescriptorArrayPtr` (all in `docs/port/boot_fixes.md`). Write the list into `boot_fixes.md`'s 3b section.
- [ ] **Step 2:** For each, a failing test in a `test_game_*` file (by subsystem: craft, npc, scene, sound).
- [ ] **Step 3:** Patch each by name. Tests pass.
- [ ] **Step 4:** Full suite and Android. Commit `Patch the views of big-endian data in mission code`.

### Task 3: DAT item bodies by item type

**Files:** `port/src/assets/dat.c` (and its header), `port/tests/test_asset_dat.c`; `docs/dat_files.md` for the layouts.

- [ ] **Step 1:** Tests on synthetic DAT data: for each item type the demo level uses (find them by loading level 0's DAT in a probe; list the types in the ruling), a body built in N64 byte order converts so that every halfword and byte field the game reads by name has its N64 value; an unknown item type fails the load with `dat: unknown item type 0x..` (Review Focus 2).
- [ ] **Step 2:** Run. Expected: FAIL (bodies are swapped as whole words today).
- [ ] **Step 3:** Convert bodies per type (swap each field at its width); keep the whole-word swap only where the layout is all words.
- [ ] **Step 4:** Run the tests, `boot_demo` (expect it to move past `updateDestructionDebrisNpc` or show the next stop), full suite, Android. Commit `Convert DAT item bodies field by field`.

### Task 4: Factor 5's triangle generator (0x05)

**Files:** `port/src/gfx/geometry.c` (or a new `port/src/gfx/trigen.c`), `docs/port/f5_microcode.md`, tests in `port/tests/test_gfx_geometry.c`.

- [ ] **Step 1:** Work out the command's format from its encoder, `renderFlatMeshFaceGroup` (`display_list_builder.c:2438-2600`), and write it into `f5_microcode.md`. Tests: command words built by a C copy of the encoder's packing for a known face list produce the expected triangles (vertex indices, order, flat/smooth); zero faces draws nothing; a face naming the last cache vertex reads no further (Review Focus 3).
- [ ] **Step 2:** Run. Expected: FAIL (0x05 unhandled).
- [ ] **Step 3:** Implement; `RS64_GFX_STATS` lists 0x05 as handled.
- [ ] **Step 4:** Tests, full suite, Android. Commit `Draw Factor 5's triangle generator command`.

### Task 5: Fog

**Files:** `port/src/gfx/interp.c` (move-words 8 and 0xA), `port/src/gfx/geometry.c` (per-vertex shade alpha), the GLES blend path if it needs the fog colour; tests in `port/tests/test_gfx_geometry.c`.

- [ ] **Step 1:** Tests: after move-word 8 (fog multiplier and offset, as the game builds them at `display_list_builder.c:3785-3786`) and 0xA, a vertex at a known depth gets the shade alpha the formula gives; extremes clamp to 0 and 255; with fog off in the geometry mode the alpha is untouched (Review Focus 4). Record the formula and its source in `f5_microcode.md`; where it rests on a guess, add it to `open_guesses.md`.
- [ ] **Step 2:** Run. Expected: FAIL.
- [ ] **Step 3:** Implement, and blend the fog colour in the combiner path where the game's combiner asks for it.
- [ ] **Step 4:** Tests, full suite, Android. Commit `Fog geometry by depth`.

### Task 6: The demo reaches a stable mission frame

**Files:** whatever each stop needs (patches, asset converters: HOB attach-point and collision tables, `weapon_info`, `part_pal`, `smkexp_PAL`, the shield palette, speech, `voice_pool.c:133,337,532`'s `0x80000000` test — each with a test on synthetic data); `boot_demo` raised to `-DFRAMES=3600` (60 s of mission).

- [ ] **Step 1:** Run `boot_demo`. Expected: FAIL at the next stop.
- [ ] **Step 2:** For each stop: find the root cause (superpowers:systematic-debugging), write a failing test, fix, rerun `boot_demo`. Record each in `boot_fixes.md`.
- [ ] **Step 3:** When `boot_demo` passes at 300 frames, raise it to 3600 and repeat (Review Focus 5), and run it with `-DREPEAT=1` (Review Focus 1).
- [ ] **Step 4:** Take `--screenshot` captures at mission frames 300, 1800 and 3600 into `build/golden/m3b_demo_<frame>.png` and look at each; note what looks wrong in `open_guesses.md`.
- [ ] **Step 5:** Full suite, Android. Commit `Run the attract demo to a stable mission frame` (one commit per coherent group of fixes is fine).

### Task 7: The `boot_demo` golden image

**Files:** `port/tests/boot_demo.cmake` or `tools/port/golden.py` (a `demo` target), CTest `golden_demo` (label `boot`).

- [ ] **Step 1:** Ask the owner for a real N64 capture of the demo at a frame the test can reach repeatably (describe the moment: the frame number's time after the mission starts). Until it arrives, `golden_demo` skips with `SKIP: no reference` when `build/golden/demo.png` is missing.
- [ ] **Step 2:** With the capture: compare, fix what differs (each fix with a test), and `golden.py accept demo` only after comparing by eye with the capture.
- [ ] **Step 3:** Full suite, Android. Commit `Check the demo mission frame against a golden image`.

## Closing checks

- `git diff --stat master -- src include` prints nothing; no game screenshots, captures or saves are tracked.
- `ctest --test-dir build/native -j4` green with the ROM present; `boot_demo` ran rather than skipped; Android builds.
- Regenerate `docs/port/undefined_symbols.md`; record the milestone in `docs/HISTORY.md` and `docs/ROADMAP.md`.
- Ask the owner for the 3c captures (a mission frame while flying by hand, the results screen) before 3c's golden images.
