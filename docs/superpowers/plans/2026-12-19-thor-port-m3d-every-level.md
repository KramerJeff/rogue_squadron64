# Thor port milestone 3d: every level loads — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Every mission level (0x00-0x12 and the AT-ST level 0x14) loads on the desktop to a running mission frame through a desktop-only `--mission` flag, the last two hand-written routines (`__udivdi3`, `decrypt_ns_hmt`) are C with difftests, the Naboo Starfighter's encrypted `koelsch` HMT loads, and the asset conversions the spec lists as open are closed; done when `undefined_symbols.md` lists no hand-written symbol.

**Architecture:** `--mission <level>` (with `--craft`, `--cutscene` and `--cheat`) is a test aid like `--complete-mission`: a `main_game_loop.c` patch runs, right after the save loads, the same calls the game's own level loop makes (`loadOverlay(0)`, `applyLevelScreenAndCameraSettings`, `applyVideoConfig`, `loadDataBlockManifest`, `initMission`, `runMissionLoop`), as the game's AT-ST cheat path already does for level 0x14 (`main_game_loop.c:146-161`). One CTest per level boots straight into its mission and exits at mission frame 30; each stop the sweep meets is fixed with a test. The hand-written routines follow `floatToInt`'s pattern in `port/src/hand_asm.c` with `rs64_add_difftest`. The Naboo key comes from the game's own cheat entry (`applyCheatCodeFromInput`), fed by `--cheat`.

**Tech Stack:** C (clang), CMake/Ninja in WSL, SDL2/GLES 3, Python 3 tools, N64Recomp difftests.

**Spec:** `docs/superpowers/specs/2026-12-14-thor-port-m3-mission-design.md` (plan "3d"; its "Owner decisions", "Hand-written routines", "Assets", "Risks" and "Goals" bind), which updates milestone 3 of `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`. Read with the 3c ledger `.superpowers/sdd/2026-12-18-thor-port-m3c-level0-by-hand/progress.md`.

**Levels.** `include/levels.h`: 0x00 Mos Eisley ... 0x0F Calamari, 0x10 Beggar's Canyon, 0x11 Trench Run, 0x12 Hoth, 0x13 is the logo cutscene (no mission), 0x14 the AT-ST level. Default crafts are `dDefaultCraftForLevel` (`asset_subchunk_loading.c:23`, 19 entries); level 0x14 uses craft 0 as its cheat path does. Each level has a script file `src/mission_overlay/level_objective_handling/lv_<x>.c` (`lv_0` ... `lv_k`); none is patched yet, and only `lv_0` has run natively.

**Order.** Task 1 touches only `port/src/hand_asm.c`, its difftests, the test CMake and `tools/port/undefined_symbols.py`, and may run alongside Task 2. Tasks 2-5 write `port/patches/` and `port/src/main.c`; run them in order in one build dir.

## Global Constraints

- Port work never edits `src/` or `include/`; game changes are patches saved with `python3 tools/port/patches.py save build/native/patched <path>`. `git diff --stat master -- src include` stays empty.
- Nothing generated from the ROM (N64Recomp output, captures, screenshots, saves, extracted assets, decrypted HMT bytes) is committed; it lives under ignored `build/`. Tests that need the ROM skip without it (exit 77 or `SKIP: no ROM`).
- No code comments. LF line endings. Git on Windows through a Sonnet subagent. Build tools in WSL.
- Test first for every change. Tests run by the rule in CLAUDE.md's "Native build" paragraph ("Which native tests to run"): `ctest --test-dir build/native -L unit -j4` plus the nearest boot or menu test after a small fix; the full `ctest --test-dir build/native -j4` and `cmake --build build/android` before every commit and at the end of every task. Every new test carries exactly one label (`unit`, `slow`, `boot`, `menus`); `test_labels` enforces it. A failure seen only under `-j4` is a bug.
- Every ruling goes to `docs/port/decisions.md` as `3d Task N` and to the ledger `.superpowers/sdd/2026-12-19-thor-port-m3d-every-level/progress.md`; every guess no test confirms goes to `docs/port/open_guesses.md` under a new "## Every level (milestone 3d)" heading, numbered from 87; every fix a run needed goes to `docs/port/boot_fixes.md` under a new "## Milestone 3d: every level loads" section.
- Patch by field name, never by N64 offset; a struct that views another gets a test that compiles the patched file and checks the fields it reads (`port/tests/test_game_*.c`, `rs64_add_game_test`). Raw file bytes in N64 layout are read with the byte-order helpers and named constants beside their converter, never with native structs.
- Hand-written routines are C written from the target assembly's behaviour, never N64Recomp output; each has a difftest against N64Recomp's translation of the developer's own `build/tyler.elf` (skips without it).
- `--mission`, `--craft`, `--cutscene`, `--cheat`, `--input`, `--complete-mission` and `--fixed-step` exist in desktop builds only (`#ifndef __ANDROID__`, owner decision for test flags); `strings build/android/rs64 | grep -c -E -- '--(input|complete-mission|fixed-step|mission|craft|cutscene|cheat)'` prints 0.
- No golden image is accepted without the owner's real N64 capture of the same screen; level screenshots are for looking at, not golden references.
- Non-goal (spec): playing each level to its end, extros of levels other than 0, and the results of those levels are milestone 8.

## Review Focus

1. A level number the game has no mission for: `--mission 19` (the logo cutscene), `21`, `-1`, `x`, `""` and `0x14` (decimal only) are rejected with the usage text and exit 1, never a crash in `initMission`. Test in Task 2 (`test_mission_hooks`).
2. `--craft 8` (Naboo Starfighter) without the cheat, or with a wrong second code: the key is 0, so the HMT would decrypt to garbage; rs64 must exit 1 with `rs64: --craft 8 needs the Naboo Starfighter cheat` before loading, not crash in the HMT converter. Test in Task 3 (`level_load_naboo_nokey`).
3. `decrypt_ns_hmt` with size 0 or negative: the original's `bnez` loop would run 4 G bytes; natively it returns without touching memory. Test in Task 1 (difftest's plain unit checks).
4. After a `--mission` run ends (here by `--complete-mission`), the game carries on to the menu as after its AT-ST cheat mission, with no stale overlay or mission state. Test in Task 2 (`level_load_then_menu`).
5. `--mission` combined with `--demo`: two flags that both pick the first mission; rejected with the usage text and exit 1 before the ROM loads. `--mission` with `--input` stays allowed (a script can fly the level). Test in Task 2 (`rs64_rejects_mission_demo`).

---

### Task 1: `__udivdi3` and `decrypt_ns_hmt` in C

**Files:**
- Modify: `port/src/hand_asm.c`, `port/tests/CMakeLists.txt`, `port/CMakeLists.txt` (CTest `undefined_symbols_no_hand_asm`), `tools/port/undefined_symbols.py`, `tools/port/test_undefined_symbols.py`, `docs/port/undefined_symbols.md` (regenerated)
- Create: `port/tests/difftest_udivdi3.c`, `port/tests/difftest_decrypt_ns_hmt.c`

**Interfaces:**
- Produces `u64 __udivdi3(u64 a, u64 b);` (prototype `include/main/080E0.h:7`, target `asm/main/080E0.s:13`): `a / b`. For `b == 0` it returns what N64Recomp's DDIVU translation returns (read it in the generated C; name the value in the ruling) and never traps. Only caller: `computeElapsedMillis` (`vi_mode_timing.c:30`), which nothing calls.
- Produces `void decrypt_ns_hmt(u8 *buf, s32 size, u32 key);` (prototype `include/main/level_config.h:7`, target `asm/main/6B8B0_hasm.s:227`): for each byte `c`: `buf[i] = c ^ (key & 0xFF)`, then `key = ((key >> 8) | (key << 24)) + c`, where `c` is the byte before decryption. Returns at once when `size <= 0`. Callers: `mesh_objects.c:170` (before `rs64_hmt_load`), `craft_npc_spawning.c:608`.
- Produces `undefined_symbols.py --require-empty <class> <build_dir>`: exit 1 and print the symbols when that class is not empty.

- [ ] **Step 1:** Write `difftest_udivdi3.c` via `rs64_add_difftest(... FUNCS __udivdi3)`: O32 passes each `u64` as a high/low register pair (`a` in r4:r5, `b` in r6:r7) and returns high in r2, low in r3. Compare 200000 random pairs (mixed magnitudes: 32-bit, 64-bit, `b` > `a`, `b` = 1, powers of two, `a` = `UINT64_MAX`) and the elapsed-millis shapes (`(u64)elapsed * 1000000000 / osClockRate` with `osClockRate` 62500000, then `/ 1000`). `b == 0` is a plain unit check of the ruled value, not difftested.
- [ ] **Step 2:** Write `difftest_decrypt_ns_hmt.c` (`FUNCS decrypt_ns_hmt`): random buffers of 1-4096 bytes placed in `rs64_recomp_rdram`, random keys plus 0 and `0xFFFFFFFF`, buffer compared byte for byte. Plain unit checks: size 0 and -1 leave a guard-filled buffer untouched; decrypting the output of a test-side `encrypt` (`c = p ^ (key & 0xFF)`, `key = ror8(key) + c`) gives the plaintext back.
- [ ] **Step 3:** Add `--require-empty` to `undefined_symbols.py` with cases in `test_undefined_symbols.py` (empty class exits 0; a class with entries exits 1 and names them; an unknown class exits 2). Register `undefined_symbols_no_hand_asm` (label `unit`): `undefined_symbols.py --require-empty hand_written_asm build/native`.
- [ ] **Step 4:** Run the two difftests and `undefined_symbols_no_hand_asm`. Expected: FAIL (both symbols undefined in the test links; the CTest names `__udivdi3` and `decrypt_ns_hmt`).
- [ ] **Step 5:** Implement both in `hand_asm.c`. Rule on whether defining `__udivdi3` can clash with compiler-rt on arm64 (`cmake --build build/android` links; `nm build/android/rs64` shows ours or none).
- [ ] **Step 6:** Difftests, `undefined_symbols_tool`, regenerate `docs/port/undefined_symbols.md` (hand-written assembly 2 -> 0), `undefined_symbols_current`, `undefined_symbols_no_hand_asm`, `-L unit`, full suite, Android. Commit `Write __udivdi3 and decrypt_ns_hmt in C`.

### Task 2: The `--mission` harness

**Files:**
- Modify: `port/src/mission_hooks.c`, `port/src/mission_hooks.h`, `port/tests/test_mission_hooks.c`, `port/src/main.c` (flags and usage), `port/include/rs64_native.h`, `port/tests/mission.cmake` (`SCRIPT` optional), `port/CMakeLists.txt` (`rs64_add_level_test`, CTests), patch to `src/main/main_game_loop.c`, `CLAUDE.md` (one sentence in the Native build paragraph naming the new flags)
- Create: `port/tests/run_flag_conflict.py` (or extend `run_bad_rom.py`)

**Interfaces:**
- Produces in `mission_hooks.c`, declared in `rs64_native.h`:
  - `int rs64_mission_parse(const char *arg);` decimal 0-18 or 20; else 0 and no change.
  - `int rs64_mission_level(void);` -1 when unset.
  - `int rs64_craft_parse(const char *arg);` decimal 0-8; else 0.
  - `int rs64_mission_craft(int default_craft);` the parsed craft, else `default_craft`.
  - `void rs64_cutscene_set(int on);` / `int rs64_cutscene(void);`
  - `int rs64_cheat_add(const char *code);` exactly 8 characters, at most 4 codes; else 0. `int rs64_cheat_count(void);` `const char *rs64_cheat_code(int i);`
- Produces the `main_game_loop.c` patch, right after `runIdleFramesAndLoadSaveData()` (after the save, which sets `nabooStarfighterCheatHash`, `game_settings_save.c:718`): each `--cheat` code through `applyCheatCodeFromInput(code, 0, &saveable)` in order; then, when `rs64_mission_level() >= 0`: `gMissionFirstAttempt = 1`, `initializeNumLives()`, `currentLevel`, `vehicleId = rs64_mission_craft(level < NUM_LEVELS ? dDefaultCraftForLevel[level] : 0)`, the level cutscene (`loadOverlay(2)`, `cinematicLoopBody(level, 0, 0)`) only with `--cutscene`, then the level loop's body from `loadOverlay(0)` to `freeManifestSegmentAssets` (with the 3c `mission_result` note and `mission_end` milestone), then the game continues into its own loop. Prints `rs64: mission level L craft C` before `initMission`.
- Produces `rs64_add_level_test(name level [CRAFT id] [ARGS ...] [TIMEOUT s])`: `mission.cmake` with no script, `--mission <level>`, exit at `mission_frame#30`, `--screenshot build/golden/m3d_<name>.png`, `EXPECT "milestone: mission_start" "rs64: mission level <level>"`; fails on `unimplemented:`, a crash, a timeout, `low block full`, or (with `RS64_GFX_STATS=1`) any opcode line ending `handled no`. Label `boot`, desktop only, `TIMEOUT` default 300.

- [ ] **Step 1:** Extend `test_mission_hooks.c`: `mission_parse` accepts `"0"`, `"18"`, `"20"` and rejects `"19"`, `"21"`, `"-1"`, `"x"`, `""`, `"3x"`, `"0x14"` with no change (Review Focus 1); `craft_parse` accepts 0-8 and rejects 9; `rs64_mission_craft(4)` is 4 unset and 2 after `craft_parse("2")`; `cheat_add` takes `"HALIFAX?"`, rejects 7 and 9 characters and a fifth code; cutscene off by default. Add `mission_cmake_cases` for a run with no `SCRIPT`.
- [ ] **Step 2:** Register `level_load_00` (`rs64_add_level_test(level_load_00 0)`), `level_load_then_menu` (`--mission 1 --complete-mission 30`, exit at `title_screen`, `EXPECT "mission result 1"`; Review Focus 4; if the game goes to its extro or results first, rule on the exit milestone) and `rs64_rejects_mission_demo` (label `unit`, no ROM needed: `--mission 0 --demo 0` exits 1 with the usage text; Review Focus 5).
- [ ] **Step 3:** Run them. Expected: FAIL (link error; rs64 rejects `--mission`).
- [ ] **Step 4:** Implement the hooks, flags, usage lines and patch. Rule on: the 30-frame exit standing for "first frame" (the spec's wording), `difficulty` left as the save has it, and lives from `initializeNumLives()` rather than the cheat path's 1.
- [ ] **Step 5:** `test_mission_hooks`, `mission_cmake_cases`, `level_load_00`, `level_load_then_menu`, `rs64_rejects_mission_demo`, `-L unit`, full suite, Android, the `strings` check. Commit `Add a desktop-only flag that boots straight into a level`.

### Task 3: The Naboo Starfighter's `koelsch` HMT

**Files:**
- Modify: `port/src/assets/hmt.c`, `port/src/assets/hmt.h`, `port/tests/test_asset_hmt.c`, patch to `src/main/craft_npc_spawning.c` (`load_naboo_starfighter`), `port/CMakeLists.txt`
- Test: `test_asset_hmt`, CTests `level_load_naboo`, `level_load_naboo_nokey`, `menus_hangar_naboo`

**Interfaces:**
- Consumes Task 1's `decrypt_ns_hmt`, Task 2's `--cheat`, `--craft` and `rs64_add_level_test`.
- Produces `int rs64_hmt_naboo_check(const u8 *file, u32 size);` in `hmt.c`: 1 when the decrypted file passes the checks `load_naboo_starfighter` makes (`craft_npc_spawning.c:609-628`), reading the N64 layout big-endian: the texture-section offset word at 4 is `<= size` and 4-aligned; its `u16` count is `<= 40`; for each 0x34-byte entry until `off >= size`, the entry's first pixel offset and its name offset are non-zero, 4-aligned and `<= size`; else 0. The field offsets inside the 0x34-byte N64 entry are named constants beside `N64_TEXTURE`.
- The patch replaces the native reads of `buf` in `load_naboo_starfighter` with `ret = rs64_hmt_naboo_check(buf, size) ? key : 0`.
- Produces the `--craft 8` guard in the Task 2 patch: when the craft is 8 and `gGameSettings.nabooStarfighterCheatHash == 0`, print `rs64: --craft 8 needs the Naboo Starfighter cheat` and exit 1.

- [ ] **Step 1:** Add `test_asset_hmt` cases: a synthetic one-texture HMT header passes; encrypted with key `0x12345678` by the test's `encrypt` and decrypted with `decrypt_ns_hmt` it passes; decrypted with key `0x12345679` it fails; count 41 fails; a misaligned or past-the-end offset word fails; a zero name offset fails; a count whose entries run past `size` stops as the game does (passes only if `i == count`).
- [ ] **Step 2:** Register `level_load_naboo` (`rs64_add_level_test(level_load_naboo 0 CRAFT 8 ARGS --cheat HALIFAX? --cheat !YNGWIE!)`), `level_load_naboo_nokey` (`--mission 0 --craft 8`, no cheat; passes when rs64 exits 1 with the message; Review Focus 2) and `menus_hangar_naboo` (`rs64_add_mission_test` with `to_mission.txt`, `ARGS` the two cheats, exit at `hangar_launch`: the hangar loads `pl_crafts/koelsch` with the key, `hangar_scene.c:445,565`). The second code's text is the published cheat, not ROM data; record that in the ruling.
- [ ] **Step 3:** Run them. Expected: `test_asset_hmt` FAILs (link); the CTests fail (key 0, so `--craft 8` stops; the hangar never loads the Naboo).
- [ ] **Step 4:** Implement the check, the patch and the guard. Check that `rs64_hmt_load` accepts the decrypted `koelsch` file (the sweep's screenshot shows the Naboo in chase view).
- [ ] **Step 5:** The tests, `level_load_00`, `menus_mission_start`, full suite, Android. Commit `Load the Naboo Starfighter from its cheat`.

### Task 4: Views and assets first met on other levels

**Files:** patches for the files found; tests in the matching `test_game_*` file (actor, craft, npc, hud, scene, sound, camera) or a new `test_game_levels.c` for the `lv_<x>.c` scripts; converters in `port/src/assets/` with `test_asset_*` cases.

- [ ] **Step 1:** List, before any sweep run (spec Risk 1), every byte, halfword and raw-offset view of a 32-bit or wider field, every pointer stored in `s32`/`u32`, every struct padded to N64 offsets and every zero link stand-in in code no level-0 run reached: the twenty level scripts `lv_1.c` ... `lv_k.c` (none patched), `player_t16.c` and `npc_dat_item_actor.c` (the two unpatched mission-overlay files), `heavy_mech_effects.c`, the player crafts other than the X-wing (`player_ywing.c`, `player_awing.c`, `player_vwing.c`, `player_snow_speeder.c`, `player_falcon.c`, `player_tie_interceptor.c`, `player_naboo_starfighter.c`: compare with their existing `game_player_*_view.c` tests), level-specific NPCs (AT-AT tow cable, AT-ST, probe droids, trains, water craft, shuttles, the Trench Run and Hoth code), and the 3b leftovers still marked "found and not fixed" in `boot_fixes.md` (`npc_wingman.c` `wm->type`, the 8-byte pointer views of DAT words in `scripted_actor_effects.c`, `radar_display.c`, `npc_train_car.c`, `music_zones.c` `refOff + 0xA6`, `dat_npc_setup.c` `**(u16 **)(item + 0xC)`; strike each one 3c already fixed). Write the list into `boot_fixes.md`'s 3d section, each marked fixed, not a view, or deferred with why.
- [ ] **Step 2:** Close the spec's open asset list, each with a ruling: `part_pal`, `smkexp_PAL`, `shield_PAL` and `lights_PAL` (find every CPU read; byte reads need nothing, wider reads get a swap after `load_asset` like `rs64_weapon_info_swap`; palettes only sent to the RDP stay N64 order), speech and the `voice_pool.c` `0x80000000` tests (confirm the 2b patches cover `voice_pool.c:133,337,532`), the HOB tables kept as a raw copy (table 0, attach points, collision: confirm every reader takes the fields at the width they are swapped, or convert; guess 11), and the DAT item types of all 24 DATs (the 3b table came from them; confirm `rs64_dat_swap` meets no unknown type). Stale entries in guess 10 and `boot_fixes.md` "Known gaps" are updated.
- [ ] **Step 3:** For each view or conversion, a failing test that compiles the patched file (or runs the converter on synthetic data) and checks the field by name, seen failing against the old code.
- [ ] **Step 4:** Patch or convert each. Tests pass.
- [ ] **Step 5:** `-L unit`, `level_load_00`, `boot_demo_repeat` (the demo must still replay identically), `mission_fly`, full suite, Android. Commit `Patch the views of big-endian data in the other levels` (one commit per subsystem is fine).

### Task 5: Every level to its first frame

**Files:** whatever each stop needs (patches, converters, renderer), each with a test; `port/CMakeLists.txt` (the sweep CTests).

**Interfaces:** Consumes Task 2's `rs64_add_level_test` and Task 3's Naboo tests.

- [ ] **Step 1:** Register `level_load_01` ... `level_load_12` (hex level in the name, `01`-`12` for 0x01-0x12) and `level_load_14`, each at its default craft and with `--cutscene` (the level's intro cutscene, then the mission), plus `level_load_falcon` (level 0, craft 5) and `level_load_tie` (level 0, craft 6). Measure the full suite's added time and rule on it; if it passes 20 minutes at `-j4`, ask the owner (through the orchestrator) whether the sweep moves to label `slow`.
- [ ] **Step 2:** Run them. Expected: some FAIL; list each stop in the ledger by level.
- [ ] **Step 3:** For each stop: root cause (superpowers:systematic-debugging; `RS64_OS_TRACE`, `RS64_GFX_STATS`, `RS64_ASSET_TRACE`, `addr2line`), a failing test, the fix, rerun every level test. Record each in `boot_fixes.md`. A renderer change settles or adds an `open_guesses.md` entry.
- [ ] **Step 4:** Look at every `build/golden/m3d_level_<nn>.png` and the Falcon, TIE and Naboo shots; note what looks wrong as guesses (from 87). Through the orchestrator, ask the owner for N64 captures of the first seconds of a few levels that test different renderer paths (Hoth snow, the Trench Run, Taloraan's sky, Kessel's interior or night lighting); record the request in the ledger; nothing waits on the answer.
- [ ] **Step 5:** Every `level_load_*` test, `boot_demo_repeat`, `mission_results`, full suite, Android, the `strings` check. Commit `Load every level to its first frame` (one commit per coherent group of fixes is fine).

## Closing checks

- `git diff --stat master -- src include` prints nothing; no game screenshots, captures, saves or decrypted assets are tracked.
- `ctest --test-dir build/native -j4` green with the ROM present and `build/tyler.elf` built; every `level_load_*`, `menus_hangar_naboo` and both new difftests ran rather than skipped; Android builds; the `strings` check prints 0.
- `docs/port/undefined_symbols.md` regenerated: `hand_written_asm (0)`; `undefined_symbols_no_hand_asm` passes. That is the 3d done line.
- Record the milestone in `docs/HISTORY.md`, `docs/ROADMAP.md` and `docs/port/enhancements.md` (milestone 3 row): with 3c Task 7's owner verdict, milestone 3 is done.
