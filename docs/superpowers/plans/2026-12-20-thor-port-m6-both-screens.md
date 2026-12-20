# Thor port milestone 6: both screens Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** during a mission, the Thor's bottom screen (and a second desktop window) shows the approved mockup, drawn live from the game, and the top screen no longer draws the radar, shields, lives or secondary weapon.

**Architecture:** a hook in the game's HUD draw (`handleHUD` message 4) copies the HUD's live state (radar map, blips and cone, objectives, health colours, lives, weapon) into a port-side snapshot each mission frame. Port code builds a second `Rs64GfxFrame` from that snapshot at 1240x1080, using the game's own textures and fonts, and the existing GLES renderer draws it into a second target, shown on a second surface: a `Presentation` on the Thor, a second SDL window on the desktop. One placement table decides, every frame, which items the top HUD skips.

**Tech Stack:** C (clang; NDK r30 arm64), SDL 2.30, GLES 3 / EGL, Java 17 (`android.app.Presentation`), CMake, Ninja, CTest.

**Spec:** `docs/superpowers/specs/2026-12-20-thor-port-m6-both-screens-design.md` (owner-approved 2026-12-20). Parent: `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`, "Second screen". Mockup: `docs/superpowers/specs/mockups/bottom-screen.png` and its source `bottom-screen.html` (exact positions and colours).

**Ruling made while planning (record in `docs/port/decisions.md` in Task 1):** the spec's "second display list built by calling the game's own drawing functions" is met as a second `Rs64GfxFrame` built by port code from the game's own HUD state, textures and fonts, not by running the game's UI and mesh renderers a second time. The game's radar is a mesh in the 3D overlay list and its HUD sprites assume one 320x240 screen; running them again at 1240x1080 would need deep patches, and the owner's "crisp, like the mockup" radar (2026-12-20) needs port geometry anyway. The radar map, blips and cone still come from the game's own radar routines, which keep running every frame. Cost if wrong: an item drawn by port code could drift from the game's look; the golden image and the owner's check catch it.

## Global Constraints

- Port work never edits `src/` or `include/`; game changes are patches (`python3 -B tools/port/patches.py save build/native/patched <path>` before the next build). The ROM sha1 stays `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`.
- No ROM bytes, extracted assets, screenshots, game art, fonts or audio in git or the APK. Tests needing the ROM skip (exit 77). Never run `golden.py accept`; the owner accepts references.
- No code comments. LF line endings. Git runs on Windows, by a Sonnet agent, staged by path; never stash, never force-push; push only when asked.
- Tests (CLAUDE.md "Which native tests to run", owner decisions 2026-12-17 and 2026-12-19): an implementer ends each task with `ctest --test-dir build/native -L unit -j4`, the boot, menu or golden tests nearest every part it changed, and `cmake --build build/android`, and lists them in its report. The orchestrator runs the full `ctest --test-dir build/native -j4` and `cmake --build build/android` once before every commit. Every new test carries exactly one label (`unit`, `slow`, `boot`, `menus`). A failure seen only under `-j4` is a bug.
- Bottom screen: 1240x1080, held sideways; Android display "Screen-2" (id 4 on the owner's Thor; find it as the presentation display, never by id), 60 Hz, rotation 1.
- Colours (mockup and port design): bezel orange `#FF8F20`, menu gold `#E1AF00`, done items `#A07D00`, numbers white, background true black `#000000`; radar grey palette from `gRadarPaletteNormal` at alpha 210, blips pure red, green, blue; shields from `advancedShieldColors` (`#4FD926`, `#FFFF00`, `#FF8000`, `#EA0000`, advanced `#505AFE`); weapon ring from `secondaryWeaponRingColors`.
- Owner decisions 2026-12-20: radar, shields, lives and secondary weapon move to the bottom; objectives show text and a done or open box only (no counts); shields by colour only (no "DAMAGED"); radar crisp with a round window and notched bezel.
- `--one-screen`, `--screenshot-bottom` and the other test flags stay desktop-only; Android always uses the bottom screen when a presentation display exists.
- `librs64.so` exports only `SDL_main` and `Java_rs64_app_*` symbols.
- Rulings go in `docs/port/decisions.md` as `- **6 Task N:** <decision> — <why> — cost if wrong: <...>`; guesses in `docs/port/open_guesses.md` under a new "## Both screens (milestone 6)" heading, numbered from 123; device findings in a new `docs/port/thor_bottom_screen.md`.

## Review Focus

1. Missions where an item does not exist: level `0x14` (no radar), vehicle 4 or `gMissionState.secondaryWeapon == 0xFF` (no secondary weapon), the X-wing's secondary weapon 1 case the top HUD also skips. The bottom screen leaves that block empty instead of drawing stale or garbage data. Test in Task 3.
2. The bottom surface going away mid-mission (desktop window closed is a quit, but the Android display removed or the `Presentation` dismissed): the four items come back on the top screen the same frame. Test in Task 1 and Task 7.
3. Long objective text (the longest English objective in `missionObjectiveTextIds`): it wraps inside the 312 px column and never overlaps the shields block. Test in Task 4.
4. The pause menu, a mission's in-engine cutscene and the results screen: the bottom screen freezes on the last mission frame during pause, and shows the outside-missions panel once the mission overlay is gone, never a stale radar. Test in Task 3.
5. Lid close with both surfaces: both are released before Android destroys them and both come back; the top keeps 30 fps with the bottom drawing. Test in Task 7 and the owner check in Task 8.

---

### Task 1: The placement table

**Files:**
- Create: `port/src/bottom/placement.c`, `port/src/bottom/placement.h`
- Modify: `port/CMakeLists.txt`, `port/tests/CMakeLists.txt`, `docs/port/decisions.md` (the planning ruling above)
- Test: `port/tests/test_bottom_placement.c` (label `unit`)

**Interfaces:**
- Produces:
  ```c
  enum { RS64_HUD_RADAR, RS64_HUD_SHIELDS, RS64_HUD_LIVES, RS64_HUD_WEAPON, RS64_HUD_OBJECTIVES, RS64_HUD_ITEMS };
  enum { RS64_PLACE_TOP = 1, RS64_PLACE_BOTTOM = 2, RS64_PLACE_BOTH = 3 };
  void rs64_placement_set(int item, int place);
  void rs64_placement_bottom_available(int available);
  int rs64_hud_on_top(int item);
  int rs64_hud_on_bottom(int item);
  ```
  Defaults: radar, shields, lives, weapon `RS64_PLACE_BOTTOM`; objectives `RS64_PLACE_BOTTOM`. `rs64_hud_on_top` is true when the place includes top, or when the bottom is unavailable and the item is not objectives. `rs64_hud_on_bottom` is false whenever the bottom is unavailable. Atomic reads: the game thread reads, the present thread writes availability.

- [ ] **Step 1: Write the failing tests** `defaults_move_four_items_to_the_bottom`, `no_bottom_puts_them_back_on_top` (available 0: `rs64_hud_on_top(RS64_HUD_RADAR) == 1`, `rs64_hud_on_bottom(RS64_HUD_RADAR) == 0`, `rs64_hud_on_top(RS64_HUD_OBJECTIVES) == 0`), `both_draws_on_both`, `bottom_lost_mid_mission_returns_the_same_frame` (toggle availability between two reads).
- [ ] **Step 2: Run** `ctest --test-dir build/native -R test_bottom_placement` — expected: FAIL (does not build).
- [ ] **Step 3: Implement** in `placement.c` with C11 atomics; availability starts at 0 so a run with no bottom screen behaves as the N64.
- [ ] **Step 4: Run** the test — expected: PASS. Then the unit set and `cmake --build build/android`.
- [ ] **Step 5: Commit** (orchestrator runs the full suite first).

### Task 2: The top HUD skips items placed on the bottom

**Files:**
- Modify: `port/patches/src/mission_overlay/hud_and_pause_menu.c.patch` (create if absent), via `build/native/patched/src/mission_overlay/hud_and_pause_menu.c` and `patches.py save`
- Test: a new game view test `port/tests/test_game_hud_top.c` (label `unit`), built like the other `game_*_view` tests in `port/tests/CMakeLists.txt`

**Interfaces:**
- Consumes: Task 1's `rs64_hud_on_top`.
- Produces: in `handleHUD` case 4, the radar mesh is linked into `ctx->overlayList` only if `rs64_hud_on_top(RS64_HUD_RADAR)`; each `hud->elems[i]` is linked into `ctx->ui->uiHead` only if its item is on top. The builder maps element indices to items by reading `updateHudHealthIndicator`, `setHudSecondaryWeaponInfo` and case 3 of `handleHUD` (expected: 1 lives; 4, 5, 6 weapon digits, icon and ring; 2, 3, 7, 8 shields) and records the map in `decisions.md`. The cockpit view's radar panel (the `meshList` branch) and the cockpit's weapon digits stay as they are (spec: scenery).

- [ ] **Step 1: Write the failing tests** `radar_and_status_skip_when_on_bottom` (a stub `PauseRenderCtx`, bottom available: after case 4, `overlayList` is NULL and `uiHead` holds no element of the four items) and `one_screen_links_them_as_on_the_n64` (bottom unavailable: the same elements as unpatched code link).
- [ ] **Step 2: Run** them — expected: the first FAILS.
- [ ] **Step 3: Patch** `handleHUD` case 4 with the two checks; nothing else in the function changes.
- [ ] **Step 4: Run** the tests, the unit set, `ctest --test-dir build/native -R "port_patches_apply|boot_demo|golden_demo"` and the Android build. `golden_mission` and `golden_demo` are expected to keep passing here because availability is 0 until Task 6 opens a bottom window.
- [ ] **Step 5: Commit.**

### Task 3: The HUD snapshot

**Files:**
- Create: `port/src/bottom/snapshot.c`, `port/src/bottom/snapshot.h`
- Modify: the `hud_and_pause_menu.c` patch (one call in `handleHUD` case 4, after `renderRadarMinimap`), `port/src/overlay.c` or the mission-overlay unload path (clear `in_mission` when the mission overlay goes)
- Test: `port/tests/test_bottom_snapshot.c` (label `unit`; drives the capture with a fake HUD and radar)

**Interfaces:**
- Produces:
  ```c
  typedef struct {
      int in_mission, paused;
      int has_radar;
      u8 map[2048];
      u32 palette[16];
      float cone_dir_x, cone_dir_z, cone_alpha;
      int objective_count;
      struct { u8 text_id; u8 done; u8 hidden; } objectives[4];
      u32 shield_upper, shield_lower;
      int lives;
      int has_weapon, weapon_id, weapon_level, weapon_ammo;
      u32 weapon_ring;
      u32 sequence;
  } Rs64BottomState;
  void rs64_bottom_capture(void *hud, void *radar);
  void rs64_bottom_mission_ended(void);
  int rs64_bottom_latest(Rs64BottomState *out);
  ```
  `map` is `radar->colorIndexes` (blips already written in by `placeRadarDots`); `palette` is the radar palette decoded to RGBA at alpha 210. `lives` is `gMissionState.numLives`, shown always (spec). `weapon_ammo` is -1 for unlimited (`0xFF`). `paused` is set while the pause menu runs, and capture then keeps the last mission frame. `rs64_bottom_latest` copies the newest snapshot under a mutex and returns its `sequence`. Objective text and done flags come from the same fields `drawPauseMenu` reads.

- [ ] **Step 1: Write the failing tests** `capture_copies_map_palette_and_status`, `no_radar_on_level_0x14`, `no_weapon_for_vehicle_4_or_0xFF`, `unlimited_ammo_is_minus_one`, `pause_keeps_the_last_mission_frame`, `mission_end_clears_in_mission`, `latest_is_consistent_under_concurrent_capture` (a writer thread and a reader thread, 10 000 rounds, every read has a matching `sequence` and payload).
- [ ] **Step 2: Run** — expected: FAIL.
- [ ] **Step 3: Implement** the capture and the hook; the hook runs whether or not a bottom screen exists (it is cheap) so tests and the desktop window see the same data.
- [ ] **Step 4: Run** the tests, the unit set, `boot_demo`, `level_load_00` and the Android build.
- [ ] **Step 5: Commit.**

### Task 4: Game art for the bottom screen

**Files:**
- Create: `port/src/bottom/art.c`, `port/src/bottom/art.h`
- Test: `port/tests/test_bottom_art.c` (label `unit` for the decode cases; the ROM-backed case is label `boot` and skips with 77 without the ROM)

**Interfaces:**
- Produces:
  ```c
  typedef struct { u16 width, height; const u32 *rgba; } Rs64BottomImage;
  int rs64_bottom_game_image(u16 texture_id, Rs64BottomImage *out);
  int rs64_bottom_glyph(int font, unsigned char c, Rs64BottomImage *out, int *advance);
  int rs64_bottom_text_width(int font, const char *s, int scale);
  int rs64_bottom_wrap(int font, const char *s, int scale, int max_width, int *line_starts, int max_lines);
  enum { RS64_FONT_ITALIC35, RS64_FONT_SUBTITLE };
  ```
  Images are decoded from the game's own loaded textures (the same data the HUD's `texIds` and `fontTexIds` name, via the decoders in `port/src/gfx/texture.c`, made callable for a whole image) and cached by id; RGBA in PC byte order. Fonts are the game's `italic35` and `subtitle` (`font_and_player_anim.c`).

- [ ] **Step 1: Write the failing tests** `decodes_ci4_with_palette`, `decodes_ia8_and_rgba16` (hand-made tiny images), `wrap_keeps_lines_inside_the_column` (a 60-character string at the objectives scale wraps to lines no wider than 312 px), and the ROM case `longest_objective_fits_three_lines` (every `missionObjectiveTextIds` text wraps to at most 3 lines at the objectives scale).
- [ ] **Step 2: Run** — expected: FAIL.
- [ ] **Step 3: Implement.** Expose a whole-image decode from `texture.c` rather than copying its decoders.
- [ ] **Step 4: Run** the tests, the unit set, `golden_title` (texture code is shared) and the Android build.
- [ ] **Step 5: Commit.**

### Task 5: The bottom frame builder and the second render target

**Files:**
- Create: `port/src/bottom/layout.c`, `port/src/bottom/layout.h`, `port/src/bottom/build.c`, `port/src/bottom/build.h`
- Modify: `port/src/gfx/gfx.h` (`Rs64GfxTexture` gains `u8 nearest`), `port/src/gles/draw.c`, `port/src/gles/gles.h` (draw a frame into a named target), `port/src/gles/egl.c` if the offscreen path needs a second target
- Test: `port/tests/test_bottom_layout.c` (`unit`), `port/tests/test_bottom_build.c` (`unit`), `port/tests/test_gles_targets.c` (`unit`, skips 77 without EGL)

**Interfaces:**
- Consumes: Tasks 3 and 4.
- Produces:
  ```c
  enum { RS64_BOTTOM_W = 1240, RS64_BOTTOM_H = 1080 };
  typedef struct { int x, y, w, h; } Rs64Box;
  Rs64Box rs64_bottom_box(int item);
  void rs64_bottom_build(const Rs64BottomState *s, Rs64GfxFrame *f);
  typedef struct Rs64GlesTarget Rs64GlesTarget;
  Rs64GlesTarget *rs64_gles_target_create(int width, int height);
  void rs64_gles_target_destroy(Rs64GlesTarget *t);
  void rs64_gles_draw_frame_to(Rs64GlesTarget *t, const Rs64GfxFrame *f);
  void rs64_gles_target_read_rgba(Rs64GlesTarget *t, u8 *out);
  unsigned int rs64_gles_target_framebuffer(const Rs64GlesTarget *t);
  ```
  Layout from the mockup at 1240x1080: radar circle centre (440, 540), outer bezel diameter 800, map window diameter 720, four notches at 0°, 90°, 180°, 270°; objectives column x 888 to 1200, heading baseline y 180, rules between entries; shields block at (895, 700); weapon ring centre (943, 884), radius 55, one to three rings by `weapon_level`. Exact sizes come from `bottom-screen.html`. The map is a 32x64 or 64x32 indexed image (the builder confirms from `radar_display.c`) drawn as a nearest-filtered texture on a triangle fan clipping it to the circle; the cone is a translucent triangle from the centre; the player arrow is fixed at the centre pointing up. Headings ("OBJECTIVES", "SHIELDS", "LIVES") are fixed English; the weapon's name comes from the game's text tables where it is there, otherwise fixed English (spec). Outside a mission (`in_mission == 0`) the frame is black with the game's logo art centred (builder picks the image; spec). `rs64_gles_draw_frame` keeps drawing to the existing target; the bottom target has its own GL objects and its own copy of any cached state.

- [ ] **Step 1: Write the failing tests:** layout `boxes_never_overlap` and `radar_box_is_800_square_at_440_540`; build `every_item_present_draws` (a full state gives draws inside each box), `missing_items_leave_their_box_empty` (no radar, no weapon), `objectives_show_text_and_box_only` (no count text in the frame), `outside_mission_is_the_panel`; GL `nearest_texture_stays_crisp` (a 2x2 texture scaled to 200x200 reads exactly 4 colours), `two_targets_keep_their_own_state` (drawing the bottom frame between two top frames leaves the second top frame's pixels unchanged).
- [ ] **Step 2: Run** — expected: FAIL.
- [ ] **Step 3: Implement** the layout table, the builder (draws as `screen_space` `Rs64GfxDraw`s with their own vertices and textures) and the GL target.
- [ ] **Step 4: Run** the tests, the unit set, `golden_title`, `golden_demo`, `test_gles_rebuild` and the Android build.
- [ ] **Step 5: Commit.**

### Task 6: The desktop window and screenshot

**Files:**
- Modify: `port/src/present.c`, `port/src/present.h`, `port/src/main.c` (flags), `port/CMakeLists.txt` and `port/tests/CMakeLists.txt` (new tests), `CLAUDE.md` ("Native build": the new flags)
- Test: `port/tests/test_present_bottom.c` (`unit`), `port/tests/boot_bottom.cmake` with CTest `golden_bottom` (`boot`)

**Interfaces:**
- Consumes: Tasks 1, 3 and 5.
- Produces:
  ```c
  void rs64_present_bottom_enable(int on);
  int rs64_present_bottom_screenshot_at_exit(const char *path);
  void rs64_present_bottom_surface_lost(void);
  void rs64_present_bottom_surface_restored(void);
  ```
  Desktop: with a display and without `--one-screen`, a second SDL window "Rogue Squadron 64 (bottom)", 620x540, resizable, letterboxed at 1240:1080, sharing the GL context. Closing either window quits. The present thread, after drawing and swapping the top, builds the bottom frame from `rs64_bottom_latest` only when its `sequence` changed, draws it to the bottom target and blits it to the second window. `rs64_placement_bottom_available(1)` while the bottom can be drawn. `--screenshot-bottom out.png` draws the bottom target off screen at exit (exit 77 without EGL) and counts as a bottom screen for placement, so `--headless --screenshot-bottom` tests the full path. `golden.py` learns a `bottom` case: level 0, `--fixed-step`, mission frame 300, `--screenshot-bottom`.

- [ ] **Step 1: Write the failing tests:** `bottom_draws_only_when_the_snapshot_changes`, `one_screen_keeps_placement_unavailable`, `screenshot_bottom_writes_a_1240x1080_png`; and `golden_bottom` (exits 77 until the owner accepts a reference; writes `build/golden/bottom.new.png`).
- [ ] **Step 2: Run** — expected: FAIL.
- [ ] **Step 3: Implement.** Keep the top's frame pacing: the bottom draw never blocks the top swap.
- [ ] **Step 4: Run** the tests, the unit set, `boot_title`, `boot_pause`, `golden_title`, `golden_mission`, `golden_demo`, `golden_bottom` and the Android build. `golden_mission` and `golden_demo` now run with placement unavailable (they pass `--headless` without `--screenshot-bottom`) and keep their N64-HUD references; record that in `decisions.md` as a ruling (the spec expected a new `golden_mission` reference without the four items; a one-screen reference keeps the N64 path tested and `golden_bottom` covers the moved items). Look at `build/golden/bottom.new.png` beside the mockup and describe the differences in the report.
- [ ] **Step 5: Commit.**

### Task 7: The bottom screen on Android

**Files:**
- Create: `port/android/app/src/rs64/app/BottomPresentation.java` (from `port/android/display_probe/src/rs64/probe/BottomPresentation.java`), `port/src/android/bottom_surface.c`
- Modify: `port/android/app/src/rs64/app/GameActivity.java`, `port/android/app/build.ps1` if a new Java file needs listing, `port/src/present.c`
- Test: `port/tests/test_bottom_surface.c` (`unit`: the surface state machine on desktop with a fake window), the Android build, and Task 8's owner check

**Interfaces:**
- Consumes: Task 6's `rs64_present_bottom_surface_lost` / `_restored`.
- Produces: JNI `Java_rs64_app_GameActivity_nativeBottomSurface(JNIEnv *, jclass, jobject surface)` (null surface means lost). `GameActivity` finds the presentation display with `DisplayManager.getDisplays(DISPLAY_CATEGORY_PRESENTATION)`, shows `BottomPresentation` after SDL's window exists, and dismisses it in `onDestroy`. `SurfaceHolder.Callback`: `surfaceCreated`/`surfaceChanged` pass the surface, `surfaceDestroyed` passes null and returns only after the present thread let go of it (the Task 6 handshake: at most 250 ms, as for the top). Native code makes an EGL window surface with SDL's display and config and makes SDL's context current on it in turn. No presentation display: no bottom screen, placement stays unavailable.

- [ ] **Step 1: Write the failing tests** on the desktop state machine: `lost_bottom_falls_back_to_top_the_same_frame`, `restored_bottom_takes_the_items_back`, `lost_during_draw_waits_for_the_draw`, `top_lost_and_bottom_lost_both_stop_drawing`.
- [ ] **Step 2: Run** — expected: FAIL.
- [ ] **Step 3: Implement** the native state machine, the JNI entry, the Java presentation and the EGL surface.
- [ ] **Step 4: Run** the tests, the unit set, `test_present_lifecycle`, `librs64_exports_only_entry_points`, the Android build, and `port\android\app\build.ps1` without `-Install` (the APK builds).
- [ ] **Step 5: Commit.**

### Task 8: The owner's check on the Thor, and records

**Files:**
- Create: `docs/port/thor_bottom_screen.md` (install steps, the owner's check, results)
- Modify: `docs/HISTORY.md`, `docs/ROADMAP.md`, `docs/port/enhancements.md`, `docs/port/undefined_symbols.md` (regenerate), `CLAUDE.md` if Task 6 did not cover the flags

- [ ] **Step 1: Write the owner's check:** install with `build.ps1 -Install`; the title shows the outside-missions panel on the bottom; start level 0: the bottom shows the radar (crisp tiles, round window, notched orange bezel, blips moving, cone turning), the objectives (text and boxes, a box fills when one is done), shields by colour changing when hit, lives, the secondary weapon and its ammo dropping when fired; the top shows none of the four; the pause menu freezes the bottom; the lid closed 10 s and opened brings both screens back; the top stays at 30 fps with the frame-time display on; a photo of both screens. Ask for a photo of anything that looks wrong.
- [ ] **Step 2:** The owner runs it; record each result. A failure becomes a fix with a test, as in earlier tasks.
- [ ] **Step 3:** Records: a HISTORY section with lessons, the ROADMAP line (milestone 6 done; next milestone 7), `enhancements.md` milestone row, `undefined_symbols.md` regenerated.
- [ ] **Step 4:** Full suite and Android build (orchestrator); commit.
