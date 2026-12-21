# Draw distance spike: findings (2026-12-20)

Throwaway spike on branch `claude/polish-draw-distance`. Nothing was kept: all experiments were edits to
`build/native/patched/`, built by hand and linked to `~/rs64_work/drawdist/rs64_proto`. Line numbers below are
in `src/` unless a path starts with `port/`. The experiment scripts are in the session scratchpad
(`dd_apply.py`, `dd_build.sh`); logs and screenshots are in `~/rs64_work/drawdist/`.

How the prototype scales the distance: it multiplies `gTerrainViewDistance` by S at the end of
`updateTerrainViewDistance` (`terrain_grid_raster.c:1406-1429`). Everything that derives from it follows: the
frustum reach, the far plane `2*(0.75d+1)`, and the fog. It skips cinematics (`gCinematicActive`) and level 10.
It keeps the near/far terrain list split at the N64 value.

## 1. Why 2x crashes level 0

The terrain binning arrays are fixed at 64 x 64 cells:
`gTerrainViewMaxHeights`, `gTerrainViewMinHeights` and `gTerrainViewCellNodes` (`terrain_grid_raster.c:36-42`,
indexed `x + y*64`). The span tables `gTerrainSpanMinX/MaxX` hold 0x50 = 80 rows (`terrain_grid_raster.c:34-35`).
Nothing checks either bound.

At 2x on level 0 the camera frustum, in cells, covers a 74 x 75 box (the reach is 55.5 cells). The clear loop
in `binPolygonIntoTerrainGrid` (`:259`) and the span writes in `scanConvertTriangleToSpanTable` (`:224-253`)
then write past the 64 x 64 arrays. Natively that clobbers the globals after them: `gTerrainSpanMaxX`, `hmpFile`,
`gLevelLights`, `gTerrainViewDistUpper` and `gTerrainViewFrustum`. The instrumented build printed
`view box 54 x 68 cells exceeds the 64 x 64 grid arrays` and then died with SIGSEGV in
`scanConvertTriangleToSpanTable`. The cell cap (2048) was never hit, so the cap is not the cause.

The span table (80 rows) survives 2x (75 rows) but overflows from about 2.1-2.35x, depending on the level
(112 rows at 3x on level 0).

Measurements (prototype with 256 x 256 arrays and 0x110 spans; desktop, several runs in parallel, so the render
times are inflated):

| Level | S | d | Reach (cells) | Far | Box (cells) | Cells drawn avg / max | Max s16 pos | Build / mesh ms | Cap hits |
|---|---|---|---|---|---|---|---|---|---|
| 0 Tatooine | 1 | 22.9 | 27.8 | 36.3 | 38 x 38 | 359 / 410 | 13312 | 0.044 / 0.012 | 0 |
| 0 | 2 | 45.8 | 55.5 | 70.7 | 74 x 75 | 1344 / 1527 | 25600 | 0.21 / 0.04 | 0 |
| 0 | 3 | 68.7 | 83.3 | 105 | 111 x 112 | 2955 / 3349 | 38400 (overflows) | 0.57 / 0.09 | 0 |
| 18 Hoth (open, low) | 1 | 16-18.2 | 22 | 29.3 | 28 x 28 | 202 / 231 | 9728 | - | 0 |
| 18 | 2 | | | | 54 x 55 | 729 / 791 | 19456 | - | 0 |
| 18 | 3 | | | | 80 x 82 | 1557 / 1690 | 29184 | - | 0 |
| 15 Calamari (water, tall) | 1 | 16 | | 26 | 26 x 26 | 196 / 218 | | - | 0 |
| 15 | 2 | 32 | | 50 | 51 x 51 | 694 / 791 | 19968 | - | 0 |
| 15 | 3 | 48 | 58.2 | 74 | 77 x 75 | 1719 | | - | 0 |
| 10 Taloraan | - | 22 (fixed) | - | 35 | no grid | - | - | - | - |

Cap hits are against the scaled cap (2048 x S², clamped to 6500). Level 10 has no terrain grid
(`updateTerrainViewDistance` sets d = 22), so the prototype leaves it alone.

## 2. Everything sized from maxCells

In a mission, maxCells is `getLevelExpansionMemoryBudget()` = 0x800 = 2048 with the expansion pak
(`level_config.c:514`), which the port always has. The 650 in the decisions record is the cutscene value for
level 0 (`cutsceneLevelMaxGridCells`, used at `cutscene_player.c:780-830`). `loadLevelAssets`
(`terrain_grid_raster.c:1359-1403`) passes maxCells to:

| Buffer | Where | Size | Native bytes per cell |
|---|---|---|---|
| `gGridCells` (GridCellNode) | `grid_cell_cache.c:123-192` | count x 0xB8 on N64, 208 natively | 208 |
| `gGridCellNormals` | same | (count x 10 + 1) x 12 | 120 |
| `gGridNormalBlockStack` | same | count x 2 x 2 | 4 |
| lit colour buffers | same, used at `grid_cell_mesh.c:808` | count / 10 x 200 | 20 |
| `gTerrainGridNodePool` (GridNode) | `terrain_grid_raster.c` | count x 40 natively | 40 |
| `gDoublyLinkedNodePool12` | `load_level_hmp`, `terrain_grid_raster.c:993` | objects + count + 2000 | one node |

Measured: free heap after level load was 28.88 MB at the N64 cap and 25.77 MB at a 6500 cap, so about
0.7 KB per extra cell, 3.1 MB in all. The texture cache does not depend on maxCells
(`loadLevelTextureCache`, `grid_cell_cache.c:198`: (free texture arena - 0x1000) / 0x840 + 4); it was 267 slots
on level 0, 252 on Hoth, 274 on Calamari, and never ran out (at most 80 distinct textures a frame at 3x).

Heap: the "8 MB heap" premise is out of date. The native RDRAM arena is 32 MiB at 0x10000000
(`port/src/rdram.c`) and the game heap covers nearly all of it, with about 28 MB free on level 0. So the extra
3 MB squeezes nothing measurable. These buffers must stay inside the arena: game code stores their addresses
as u32 (`payload = (u32)cell`), and the gfx resolver (`port/src/gfx/addr.c`) only resolves arena and ROM
addresses. In-heap `rs_malloc` is the simplest correct choice (the prototype used it). Allocating truly outside
the heap would mean carving a region off the top of the arena by moving the heap bound set in `boot_threads.c`;
it is not needed.

Hard limits that are not memory:
- The normal block stack stores u16 indices `i*5+1` for `i < count*2`, so count must stay under about 6553.
  `gMaxVisibleTerrainCells` is also u16.
- Pool 12 indices are limited to 0x7FFF by the flag in bit 15 of `cellListHeads`.
- On a cap hit, `streamTerrainGridCellsByDistance` breaks out (`terrain_grid_raster.c:424`) and leaves the rest
  of that row of `gTerrainViewCellNodes` stale from the last frame. With the cap scaled by S² it was never hit.

## 3. Consumers of `gTerrainViewDistance` and the far plane

Drawing only (safe to lengthen):
- Terrain frustum and binning: `buildVisibleTerrainGridAroundCamera` (`terrain_grid_raster.c:701-755`).
- Far plane, `camera+0x28`, set from d; the projection `guPerspective(near*256, far*256)`
  (`display_list_builder.c:3714-3717`).
- Fog, from `far * gFogStartFraction` to far (`terrainRenderNpcHandler`, `terrain_grid_raster.c:1148-1150`;
  `setFogParams`, `display_list_builder.c:3883`).
- Sky depth `far - 0.2` (`sky.c:1017`).
- Mesh LOD selection divides by far (`selectMeshLodAndSubmitForRender`, `mesh_objects.c:916`).
- The widened `isSphereInViewFrustum` (`math_vec_trig.c:626-743`) used to cull meshes, particles and effects.
- Near/far terrain list split `(0.63d)²`: drawing, but it sets which cells get the near mesh flags; keep N64.

Game logic (must keep the N64 value):
- `isSphereInViewFrustumN64` callers: `isSphereVisibleInSceneView` (`npc_actor_helpers.c:1177`, DAT spawners),
  `isMeshSphereVisible` (`mesh_objects.c:1238`: AT-ST, AT-AT, AT-PT pose and look-at work, shield ripple) and the
  `updateCraftShadow` test (`craft_npc_spawning.c:379`, which calls `rand()`). This variant keeps the N64 cone
  but still reads `cam->farPlane`, so under a longer far plane it changes. The prototype gave it the N64 far
  (`rs64_dd_n64_far`) for scene slot 0.
- Object activation range is not tied to the far plane: `isPointXzWithinRangeOfRef` (`dat_file_loading.c:829-840`)
  keeps objects within 48 world units of the player in xz. It cannot change, so distant objects still pop in at
  48 units at any draw distance.

Cutscenes set their own range and scale (`cutscene_player.c:335, 780-830, 1661, 3125`; in-mission cutscene
camera `mission_flow.c:625, 675`). Menus use fixed far planes (hangar 93.75 at `hangar_scene.c:460`, menu
screens 93.75, bridge 97.66, intro crawl 78.13) and never read the terrain distance.

## 4. The 2x prototype

What it changes: arrays 256 x 256 with stride 256, spans 0x110, cap x S² (clamped to 6500), distance x S in
missions, N64 far for `isSphereInViewFrustumN64`, and optionally halved cell positions (see risks). It also has
to clamp the mesh LOD loop to lods 0-2: the original loop can pick lod 4 (`mesh_objects.c:840-934`), which is
only reached at the longer distances.

Results:
- Level 0 at 2x and 3x: no crash to mission frame 600. Hoth 2x and 3x and Calamari 2x: no crash to frame 600.
- Calamari 3x crashed at about frame 100 in `processSceneNode` (`display_list_builder.c:3302`) on a garbage node.
  Cause: `struct VacuumDebrisMesh` (`world_devastator.c:1262-1265`) places the mesh matrix at the N64 offset
  0x28. Natively `meshdef0[0].mtx` is at 0x48, so `vacuumDebrisParticleHandler` writes the matrix over the
  instance's scene links every frame. The N64 far plane (26) never submits that debris (74 units away), so the
  links were never walked. With the offset fixed (`offsetof(struct MeshInstance, meshdef0[0].mtx)`, as
  `cockpit_model.c` and `npc_phased_destruction.c` already do natively) Calamari 3x ran to frame 600.
  **This is a port bug at any distance**: flying near the World Devastator while it vacuums can crash today.
- Screenshots (960 x 720, level 0): 1x ends in heavy haze. 2x shows distant dunes and a mesa but has a hard,
  straight terrain edge on the horizon, because the fog band no longer hides it. 3x shows more mesas. No new
  distant objects appear (48-unit activation). No z-fighting seen.
- CPU: terrain build plus meshing went from 0.06 ms (1x) to 0.25 ms (2x) and 0.66 ms (3x) a frame on desktop.
- Render, serial run, desktop GPU, 1920 x 1080, level 0 to frame 600: 4.3 / 11.3 / 21.3 ms at 1x / 2x / 3x
  (frame average stays 33.3 ms at 30 fps up to 2x, 35.5 ms at 3x). Earlier parallel runs at 960 x 720 gave
  14.3 / 30.2 / 47.0 ms. Hoth stays near 4 ms at every scale. Cells drawn scale with S² (3.7x at 2x, 8.2x at
  3x on level 0), and that is what the GPU pays for. Not measured on the Thor.
- Widescreen 16:9 widens the frustum: level 0 box 47 x 48 at 1x (fits), 94 x 95 at 2x, 1782 cells drawn on
  average, max position 30208 of 32767.

## 5. Mission parity at 2x

Level 0, `--fixed-step --complete-mission 3600 --exit-at results_screen+3`, no input:

| Run | mission stats |
|---|---|
| N64 distance | `elapsed 43.350 time 0 shots 102 landed 7 kills 4 saved 0 bonus 0` |
| 2x | `elapsed 43.350 time 0 shots 102 landed 7 kills 4 saved 0 bonus 0` |

The player position logged every 60 frames was identical in all 88 samples. A second N64 run and a 2x run where `isSphereInViewFrustumN64` also used the long far plane were stopped early; both matched up to frame 780, so this run does not exercise the logic visibility test enough to prove the N64 far override is needed. Keep it anyway: it is cheap and it is what the N64 did.

## 6. Recommended multipliers

- **FAR = 1.5x.** Far plane about 54 on level 0, just above the 48-unit object range, so objects fade in near
  the fog's end instead of popping in clear air. Box about 56 x 57 on level 0 in 4:3, but about 71 x 72 in
  16:9, so the arrays must grow even for FAR.
- **MAX = 2x.** Far plane about 71. The s16 cell positions reach 25600 of 32767 on level 0 in 4:3 and 30208 in
  16:9 (92%), and overflow above about 2.3x. Land the half-position change with MAX for margin.
  The phone GPU pays about 3.7x the terrain cells at 2x.
- Hard ceiling about 3x: the frustum test clamps view space to ±125 (`math_vec_trig.c:662-667, 720-725`), and
  the s15.16 projection needs far x 256 < 32768, so far < 128.

## 7. Cutscenes and menus

Keep the N64 distance in both. Cutscenes are framed for their own range, scale and fog
(`cutscene_player.c:780-830`) and load with the smaller cutscene cap. Menus never use the terrain distance.

## Recommended design

1. `terrain_grid_raster.c` patch: grow `gTerrainViewMax/MinHeights` and `gTerrainViewCellNodes` to 128 x 128
   (stride 128) and `gTerrainSpanMinX/MaxX` to 0x90; clamp the frustum box to the array size so no setting can
   overflow it. Multiply `gTerrainViewDistance` by the setting (1, 1.5, 2) at the end of
   `updateTerrainViewDistance` only when `gCinematicActive == 0` and the level has a grid; keep the
   `(0.63d)²` near split and save the N64 far plane in a port global.
2. `terrain_grid_raster.c` / `loadLevelAssets`: multiply maxCells by S² in missions, clamped to 6500; allocate
   with `rs_malloc` as now. Re-load the level when the setting changes (or apply it at mission start only).
3. `math_vec_trig.c` patch: `isSphereInViewFrustumN64` uses the saved N64 far plane for scene slot 0.
4. `mesh_objects.c` patch: clamp the LOD loop to the last real LOD.
5. `world_devastator.c` patch: `VacuumDebrisMesh` pad = `offsetof(struct MeshInstance, meshdef0[0].mtx)`.
   Land this first, on its own; it is a crash fix at the N64 distance too.
6. Horizon edge: push the fog start back a little less than the far plane grows (for example keep the fog band
   width at the N64 fraction of the new far plane, and test a slightly lower `gFogStartFraction`), so the grid
   edge fades out.
7. With MAX (recommended; required above about 2.3x): halve cell positions and `unk42` (0x80 to 0x40)
   in `grid_cell_cache.c` and scale the terrain matrix x/z by 2. Tested at 3x on level 0 with no visible change.
8. `port/src/main.c:399-400`: show the Draw distance row again and map N64 / FAR / MAX to 1 / 1.5 / 2.

## Risks

1. GPU cost on the Thor: cells drawn rise with S² (3.7x at 2x on level 0). Desktop render time doubled at
   960 x 720. MAX may need the 30 fps mode; measure on the device before choosing the values.
2. Hidden native layout bugs: more objects reach the draw path at longer distances. The vacuum debris crash
   was one; other hand-written N64 offsets into `MeshInstance` or other pointer structs may still exist.
3. Logic parity: anything that reads the far plane or the widened frustum test for a decision would desync
   missions. Level 0 matched exactly at 2x, but only one level and one input-free run were tested.
4. The hard horizon edge and the 48-unit object pop-in are visible at 2x and cannot be fixed by the distance
   alone.
5. s16 cell positions overflow above about 2.3x and reach 92% at 2x in 16:9 unless the half-position change lands.
