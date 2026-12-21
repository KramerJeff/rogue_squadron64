# Draw Distance Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turn on the settings panel's Draw Distance row (N64 / FAR / MAX) so missions draw terrain 1.5x or 2x further than the N64, with no change to how missions play.

**Architecture:** One port module turns the setting into a scale (1, 1.5, 2) that applies only in mission flight on levels with a terrain grid. Port patches to the game grow the terrain grid's working tables to 128 x 128 (clamped, so no setting can overflow them), multiply the terrain view distance by the scale, size the visible-cell cap by the scale squared at mission load, keep the N64 far plane for every game-logic visibility test, and fade the grid's far edge into the fog. A separate first task fixes a port crash the investigation found.

**Tech Stack:** C11, CMake/CTest, port patches (`tools/port/patches.py`), SDL2/GLES3 native build, Android NDK.

**Spec:** the roadmap item "Draw distance" in `docs/superpowers/specs/2026-12-20-polish-roadmap-and-controls-design.md`, and the measured findings in `docs/superpowers/specs/2026-12-20-draw-distance-findings.md` (read both; the findings hold the file:line evidence for every patch below).

## Design in brief

- **What the player sees:** Settings panel → Graphics → `DRAW DISTANCE` with `N64`, `FAR` and `MAX`. N64 is the default and is exactly today's picture. FAR shows terrain 1.5x further, MAX 2x, with the fog pushed back to match and the grid's far edge fading out rather than ending in a hard line. A change shows `NEXT MISSION` beside the value and applies when the next mission or retry loads.
- **Values (decided from the findings):** FAR = 1.5 (far plane about 54 on level 0, just past the 48-unit object activation range), MAX = 2 (far plane about 71). 3x is ruled out: 16-bit cell positions and the s15.16 projection limit far to under 128, and phone GPU cost grows with the square.
- **Where it applies:** mission flight only. Cutscenes (`gCinematicActive`), in-mission cutscene cameras, menus, the hangar, demos and level 10 (no terrain grid) keep the N64 distance.
- **What never changes:** object activation (48 units, `isPointXzWithinRangeOfRef`), NPC behaviour, spawning, timers, the near/far terrain list split `(0.63d)²`, and every game-logic visibility test, which keeps the N64 far plane. Distant objects still appear at 48 units; a longer distance shows more terrain, not more enemies.
- **Approaches considered:**
  1. *Scale the one distance number and grow the tables (chosen).* Everything drawn follows `gTerrainViewDistance`; the spike ran 2x on three levels with identical mission stats.
  2. *Scale only the fog and far plane.* Shows the terrain's hard edge 8 units past the N64 far plane and gains almost nothing. Rejected.
  3. *A separate long-range terrain pass (low-detail far terrain).* Best look, but a renderer project of its own; belongs to the remaster plan. Rejected here.

## Global Constraints

- At `N64` the build is unchanged in behaviour and picture: display lists, goldens (`golden_title`, `golden_demo`, `golden_mission`, `golden_results`, `golden_bottom`), boot, menu and script tests are unchanged.
- Scale values: `N64` 1.0, `FAR` 1.5, `MAX` 2.0. Visible-cell cap in missions: `min(2048 * scale², 6500)` (2048 is `getLevelExpansionMemoryBudget()`; 6500 stays under the u16 normal-index limit of about 6553).
- Terrain grid tables: `gTerrainViewMaxHeights`, `gTerrainViewMinHeights`, `gTerrainViewCellNodes` 128 x 128 with row stride 128; `gTerrainSpanMinX/MaxX` 0x90 rows. The view box is clamped to those sizes.
- Game-logic visibility (`isSphereInViewFrustumN64` and its callers `isSphereVisibleInSceneView`, `isMeshSphereVisible`, `updateCraftShadow`) uses the N64 far plane for scene slot 0 at every setting.
- Port work never edits `src/` or `include/`. Game changes are port patches: edit `build/native/patched/<path>`, then `python3 tools/port/patches.py save build/native/patched <path>` before the next build.
- No code comments (owner rule). Tests first (TDD). All git work by a Sonnet agent, on branch `claude/polish-draw-distance`, committing by path; never stage `docs/port/enhancements.md`, `apk_icon.png`, `custom_icon.png`, `docs/model_eval/`.
- Test tiers per `CLAUDE.md`: each task runs `ctest --test-dir build/native -L unit -j4`, the tests it names, and `cmake --build build/android`. The full `ctest --test-dir build/native -j4` runs only when the owner allows it (owner instruction 2026-12-20). `test_game_hud_top` and `test_bottom_snapshot` segfault on master and are pre-existing.
- Measure on the Thor before release (owner check): if MAX cannot hold 30 fps on level 0 at full resolution, MAX becomes 1.75.

## Review Focus

- A widescreen Fill view at MAX on the widest level must not overflow the 128 x 128 tables: the clamp must hold even if a future setting raises the scale (Task 2 test `box_clamped_to_tables`).
- Changing the setting mid-mission must not resize live buffers: the cap is fixed at load, and the distance scale must not exceed what the loaded cap was sized for (Task 4 test `scale_capped_by_loaded_cap`).
- A retry or the next mission after a change picks up the new setting (Task 4 test `cap_follows_setting_at_load`).
- Cutscene cameras inside a mission (`gMissionFlags & 0x100` path) and demos stay at N64 distance (Task 3 test `cutscene_and_demo_stay_n64`).
- A mission at MAX plays the same as at N64: identical `mission stats` line with `--fixed-step` (Task 7 test `draw_distance_parity`).

---

### Task 1: Fix the vacuum debris matrix offset (crash at any distance)

The World Devastator's vacuum debris writes its mesh matrix at the N64 offset 0x28, which natively lands on the mesh instance's scene links and crashes when that debris is drawn (findings §4). It is reachable at the N64 distance near the World Devastator. It lands first and on its own.

**Files:**
- Modify (port patch): `port/patches/src/main/world_devastator.c.patch` (via `build/native/patched/src/main/world_devastator.c`, `struct VacuumDebrisMesh` near line 1262)
- Test: `port/tests/game_world_devastator_view.c` if a view test exists for the file; otherwise a new `port/tests/test_vacuum_debris_layout.c` (unit)

**Interfaces:**
- Produces: nothing new; `struct VacuumDebrisMesh`'s pad before the matrix equals `offsetof(struct MeshInstance, meshdef0[0].mtx)` natively (the pattern `cockpit_model.c` and `npc_phased_destruction.c` patches already use).

- [ ] **Step 1: Write the failing test** `vacuum_debris_matrix_matches_mesh_instance`: `offsetof(struct VacuumDebrisMesh, mtx) == offsetof(struct MeshInstance, meshdef0[0].mtx)` under `TARGET_NATIVE`.
- [ ] **Step 2: Run it.** `ctest --test-dir build/native -R vacuum --output-on-failure` → FAIL (0x28 vs 0x48).
- [ ] **Step 3: Patch the struct** in `build/native/patched/src/main/world_devastator.c` under `#ifdef TARGET_NATIVE`, then `python3 tools/port/patches.py save build/native/patched src/main/world_devastator.c`.
- [ ] **Step 4: Run.** The test, the unit tier, `port_patches_apply`, `level_load_15` (Calamari) pass; `cmake --build build/android` succeeds.
- [ ] **Step 5: Commit (Sonnet agent).** `Fix the vacuum debris matrix offset on the native build`. Add the fix to `docs/port/boot_fixes.md`.

### Task 2: Grow and clamp the terrain grid tables

**Files:**
- Modify (port patch): `port/patches/src/main/terrain_grid_raster.c.patch` (arrays at lines 34-42; `binPolygonIntoTerrainGrid` ~259; `scanConvertTriangleToSpanTable` ~165; `streamTerrainGridCellsByDistance` stride `col + row * 64` at ~410)
- Test: `port/tests/game_grid_raster_view.c` (existing view test of this file)

**Interfaces:**
- Produces: `#define RS64_TERRAIN_GRID_DIM 128` and `#define RS64_TERRAIN_SPAN_ROWS 0x90` in the patch (natively only); every `0x40` dimension and the `64` stride in this file use `RS64_TERRAIN_GRID_DIM`.

Rules: clamp `gTerrainViewCellCountX/Z` to `RS64_TERRAIN_GRID_DIM` after `binPolygonIntoTerrainGrid` computes them, and stop span rows at `RS64_TERRAIN_SPAN_ROWS`; clamping drops the farthest cells, never writes past the tables. At N64 distance the box is at most 47 x 48 (16:9), so nothing is clamped and output is unchanged.

- [ ] **Step 1: Write the failing tests** in `game_grid_raster_view.c`:
  - `box_clamped_to_tables`: bin a frustum polygon 200 cells across; `gTerrainViewCellCountX <= 128`, `gTerrainViewCellCountZ <= 128`, and guard bytes placed after the tables (or the next globals) are unchanged.
  - `n64_box_unchanged`: a level-0-sized frustum (reach 27.8 cells) gives the same counts and the same `gTerrainViewMaxHeights` contents as the original 64-stride code for the overlapping cells (compare against values captured from the current build before the change).
- [ ] **Step 2: Run** → `box_clamped_to_tables` FAILS (writes past the tables).
- [ ] **Step 3: Patch** the arrays, stride and clamps; save the patch.
- [ ] **Step 4: Run.** Both tests, the unit tier, `port_patches_apply`, `level_load_00`, `golden_mission` (unchanged), `cmake --build build/android`.
- [ ] **Step 5: Commit.** `Grow and clamp the terrain grid tables on the native build`.

### Task 3: The draw distance scale

**Files:**
- Create: `port/src/draw_distance.h`, `port/src/draw_distance.c`
- Modify (port patch): `terrain_grid_raster.c.patch` (`updateTerrainViewDistance`, lines ~1406-1429), `math_vec_trig.c.patch` (`isSphereInViewFrustumN64`, ~626-743)
- Modify: `port/CMakeLists.txt` (add `draw_distance.c` to the port sources the game links), `port/tests/CMakeLists.txt`
- Test: `port/tests/test_draw_distance.c` (unit); `port/tests/game_grid_raster_view.c`

**Interfaces:**
- Produces:
  ```c
  float rs64_draw_distance_scale(void);
  void rs64_draw_distance_set_context(int in_mission_flight, int level_has_grid);
  void rs64_draw_distance_set_loaded_cap_scale(float scale);
  void rs64_draw_distance_save_n64_far(float far_plane);
  float rs64_draw_distance_n64_far(void);
  ```
- `rs64_draw_distance_scale()` returns 1.0 unless `in_mission_flight && level_has_grid`; otherwise the setting's value (1, 1.5, 2) capped at the scale the loaded cell cap was sized for (`set_loaded_cap_scale`, 1.0 until a mission loads).
- In-flight means the same test `frame_rate.c` uses for 60 fps (mission mode 0, not paused, no cutscene camera `gMissionFlags & 0x101`, not a demo) and `gCinematicActive == 0`. Reuse that test rather than writing a second one.
- `updateTerrainViewDistance` patch: compute the N64 distance as today, call `rs64_draw_distance_save_n64_far(2 * (0.75 d + 1))`, keep `gTerrainNearListDistSq` from the N64 `d`, then multiply `gTerrainViewDistance` by the scale before the far plane is written to the camera.
- `isSphereInViewFrustumN64` patch: for scene slot 0 use `rs64_draw_distance_n64_far()` instead of `cam->farPlane`.

- [ ] **Step 1: Write the failing tests:**
  - `test_draw_distance.c`: `n64_is_one`; `far_and_max_values` (1.5, 2.0 when in flight with a grid and the loaded cap scale is 2); `cutscene_and_demo_stay_n64` (context not in flight → 1.0); `no_grid_stays_n64` (level 10); `scale_capped_by_loaded_cap` (setting MAX, loaded cap scale 1.5 → 1.5).
  - `game_grid_raster_view.c`: `distance_scaled_near_split_kept` (scale 2: `gTerrainViewDistance` doubles, camera far plane is `2 * (0.75 * 2d + 1)`, `gTerrainNearListDistSq` equals the N64 value, saved N64 far equals `2 * (0.75 d + 1)`).
- [ ] **Step 2: Run** → build fails (no module), then assertion failures.
- [ ] **Step 3: Implement** the module and both patches; save the patches.
- [ ] **Step 4: Run.** New tests, the unit tier, `port_patches_apply`, `golden_mission`, `golden_demo` (unchanged at N64), `cmake --build build/android`.
- [ ] **Step 5: Commit.** `Scale the mission draw distance from the settings`.

### Task 4: Size the cell cap at mission load

**Files:**
- Modify (port patch): `port/patches/src/mission_overlay/mission_flow.c.patch` (the `loadLevelAssets(getLevelExpansionMemoryBudget())` call, line ~205)
- Modify: `port/src/draw_distance.[ch]`
- Test: `port/tests/test_draw_distance.c`

**Interfaces:**
- Produces: `int rs64_draw_distance_mission_cap(int n64_cap);` returns `min(n64_cap * s², 6500)` for the setting's scale `s` read at the call, and records `s` through `rs64_draw_distance_set_loaded_cap_scale`. Level 10 and cutscenes pass their own cap and do not call it.
- The mission patch calls `loadLevelAssets(rs64_draw_distance_mission_cap(getLevelExpansionMemoryBudget()))`. Allocation stays `rs_malloc` in the game heap (findings §2: about 0.7 KB per extra cell, 3.1 MB at 6500, against about 28 MB free; game code stores these addresses as u32 so they must stay in the RDRAM arena).

- [ ] **Step 1: Write the failing tests:** `cap_follows_setting_at_load` (N64 → 2048, FAR → 4608, MAX → 6500), `cap_clamped` (n64 cap 4000 at MAX → 6500), `loaded_scale_recorded` (after a MAX load, `rs64_draw_distance_scale()` in flight is 2.0; after switching the setting to MAX with an N64 load, it stays 1.0).
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** and patch; save.
- [ ] **Step 4: Run.** Tests, unit tier, `level_load_00`, `level_load_15`, `level_load_18`, `mission_results` (retry path), `cmake --build build/android`.
- [ ] **Step 5: Commit.** `Size the terrain cell cap from the draw distance at mission load`.

### Task 5: Hold up at longer range: LOD clamp and cell positions

**Files:**
- Modify (port patch): `mesh_objects.c.patch` (`selectMeshLodAndSubmitForRender` LOD loop, ~840-934), `grid_cell_cache.c.patch` (cell positions and `unk42` 0x80 → 0x40) and the terrain matrix x/z scale (where the findings §Recommended design item 7 places it)
- Test: `port/tests/game_grid_mesh_view.c` / `game_camera_mesh_view.c` (existing view tests nearest each change)

**Interfaces:**
- LOD: the loop stops at the mesh's last real LOD (the original can index LOD 4, reached only past the N64 far plane).
- Positions: natively, terrain cell positions are stored at half scale and the terrain matrix scales x and z by 2, so `face->posX/posZ` stay under half the s16 range at MAX in 16:9 (they reach 30208 of 32767 at 2x otherwise).

- [ ] **Step 1: Write the failing tests:** `lod_never_past_last` (a mesh with 3 LODs at distance 2x the N64 far plane selects LOD index ≤ 2); `cell_position_fits_at_max` (a cell 60 cells from the origin gives `|posX| <= 16384`); `n64_picture_unchanged` is covered by `golden_mission`.
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Patch** both; save.
- [ ] **Step 4: Run.** Tests, unit tier, `golden_mission`, `golden_demo`, `golden_title` (all unchanged), `cmake --build build/android`.
- [ ] **Step 5: Commit.** `Clamp mesh LOD and halve terrain cell positions for long draw distances`.

### Task 6: Fade the grid edge into the fog

**Files:**
- Modify (port patch): `terrain_grid_raster.c.patch` (`terrainRenderNpcHandler` fog parameters, ~1148-1150)
- Modify: `port/src/draw_distance.[ch]`
- Test: `port/tests/test_draw_distance.c`

**Interfaces:**
- Produces: `float rs64_draw_distance_fog_start(float far_plane, float n64_fraction);` At scale 1 it returns `far_plane * n64_fraction` (unchanged). Above 1 the fog starts at `far_plane * n64_fraction` but ends at `far_plane - 0.12 * far_plane * (scale - 1)`, so the last stretch before the grid edge is fully fogged and the edge never shows. The patch passes the start and end to `setFogParams`.

- [ ] **Step 1: Write the failing tests:** `fog_unchanged_at_n64`; `fog_ends_before_edge_at_max` (scale 2, far 71: end ≤ 62.5 and start < end); `fog_start_never_past_end`.
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** and patch; save.
- [ ] **Step 4: Run.** Tests, unit tier, `golden_mission` unchanged; by-eye or headless screenshots of level 0 frame 300 at N64, FAR and MAX (`--mission 0 --fixed-step --screenshot`, settings file with `draw_distance=far|max`) saved under `build/golden/` (ignored): the horizon fades with no straight edge. Describe each picture in the report.
- [ ] **Step 5: Commit.** `Fade the terrain edge into the fog at long draw distances`.

### Task 7: Show the setting and prove parity

**Files:**
- Modify: `port/src/main.c` (lines 399-400: remove the hide and the N64 override), `port/src/panel.c` (`NEXT MISSION` marker while the stored value differs from the value the current mission loaded with; reuse the `RESTART` marker pattern used for HD textures)
- Create: `port/tests/draw_distance_parity.cmake` (label `slow`), modelled on `frame_rate_parity.cmake`
- Test: `port/tests/test_panel.c`

**Interfaces:**
- Consumes: `rs64_draw_distance_*` from Tasks 3-4; a getter for the loaded scale if the panel needs it (`float rs64_draw_distance_loaded_cap_scale(void)`).

- [ ] **Step 1: Write the failing tests:**
  - `test_panel.c`: `draw_distance_row_visible` (the row shows `N64` by default); `next_mission_marker` (changing it shows `NEXT MISSION`; matching the loaded value clears it).
  - `draw_distance_parity`: level 0, `--fixed-step --complete-mission 3600`, no input, once at `draw_distance=n64` and once at `max`; the `mission stats` lines are identical and the `frame N pos` lines match.
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run.** `test_panel`, `draw_distance_parity`, `frame_rate_parity`, `settings_startup`, the unit tier, `cmake --build build/android`.
- [ ] **Step 5: Commit.** `Turn on the Draw distance setting`.

### Task 8: Docs and device check

**Files:**
- Modify: `docs/port/decisions.md` (a "Draw distance" section: the values and why, where it applies, the N64 far plane for logic, the cap formula and memory, the clamp, the fog fade, the vacuum debris fix), `docs/port/thor_app.md` (the setting), `docs/port/open_guesses.md` (the fog-end factor 0.12 and the 30 fps budget are guesses until seen on the Thor)
- Do not touch `docs/port/enhancements.md` (owner's uncommitted edit); report that its "Push back the fog" item can be marked done.

- [ ] **Step 1:** Write the docs.
- [ ] **Step 2:** Unit tier, `golden_*`, `draw_distance_parity`, `cmake --build build/android`. Full suite only if the owner allows it.
- [ ] **Step 3: Commit.** `Document the draw distance setting`.
- [ ] **Step 4 (owner, on the Thor):** level 0 at full resolution with frame times on: N64, FAR, MAX each hold 30 fps (and note 60 fps). If MAX does not, set MAX to 1.75 (Global Constraints) and re-run Task 7's parity test.
