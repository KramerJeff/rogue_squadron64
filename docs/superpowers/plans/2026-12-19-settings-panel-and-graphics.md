# Settings Panel and Graphics Options Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** An in-game settings panel in the native port with resolution, anti-aliasing, widescreen (16:9 and Fill), 60 fps,
draw distance, HD textures and frame times, saved between runs.

**Architecture:** A settings store (`port/src/settings.c`) owns the values and the file. A panel module
(`port/src/panel.c`, `panel_gl.c`) draws over the finished frame like the frame-time readout does. Select opens it
and pauses the game; while paused the present thread reads input and redraws the last frame with the panel. Each
feature reads its value from the store and polls the store's generation counter to notice changes.

**Tech Stack:** C (port code, `-O2`), OpenGL ES 3, SDL2, CMake/CTest, port patches (`tools/port/patches.py`),
Android NDK r30.

**Spec:** `docs/superpowers/specs/2026-12-19-settings-panel-and-graphics-design.md`

## Global Constraints

- **No test is run until Task 10.** Every "verify" step in Tasks 1-9 is a compile: `cmake --build build/native`
  (and the named target). A red check is a build that fails to link because the function under test does not
  exist yet. Hand runs of `build/native/rs64` (desktop) and of `rs64` on the Thor over adb are allowed; `ctest` is not.
- Every new test carries exactly one CTest label (`rs64_add_test` gives `unit`; a raw `add_test` needs its own).
- No code comments. Plain English in docs.
- All git work (branch, add, commit, merge) is done by a Sonnet agent. Never on `master`. Never push.
- Commit messages end with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Port work never edits `src/` or `include/`. Game changes go through `build/native/patched/<path>` and
  `python3 tools/port/patches.py save build/native/patched <path>` (run in WSL).
- Build commands run in WSL against the worktree path, per CLAUDE.md
  (`MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/.../<worktree> && ..." < /dev/null`).
- Defaults (no settings file, or `--no-settings`) draw exactly what the port draws today.
- Hand runs need `rogue_squadron.z64` at the worktree root: copy it from
  `C:\Users\jeffk\projects\rogue_squadron64\rogue_squadron.z64` and never `git add` it.

## Review Focus

- **Select pressed while the game already shows its own pause menu**: the panel opens over it; closing returns to
  the game's pause menu, not to flight. Test in Task 3 (`panel_close_keeps_game_paused_if_it_was`).
- **The button that closes the panel (B or Select) must not reach the game**: input stays swallowed until every
  button is released. Test in Task 3 (`input_swallowed_until_release_after_close`).
- **A damaged or hand-edited `settings.ini`** (blank lines, CRLF, unknown keys, out-of-range values, a missing
  newline at the end): load what is valid, default the rest, never crash. Test in Task 1 (`load_tolerates_junk`).
- **A save folder that cannot be written** (Thor storage full or read-only): the panel still closes and the values
  stay for this run. Test in Task 1 (`save_to_unwritable_folder_returns_0`).
- **Resizing the desktop window or the Thor surface being lost and restored while the panel is open**: the panel is
  redrawn at the new size. Test in Task 3 (`panel_place_follows_size`).

---

### Task 1: Settings store

**Files:**
- Create: `port/src/settings.h`, `port/src/settings.c`
- Test: `port/tests/test_settings.c`; register in `port/tests/CMakeLists.txt` with
  `rs64_add_test(test_settings test_settings.c ${RS64_ROOT}/port/src/settings.c)`
- Modify: `port/CMakeLists.txt` (add `settings.c` to the port sources next to `overlay.c`)

**Interfaces:**
- Produces:
```c
typedef enum {
    RS64_SET_RESOLUTION, RS64_SET_ANTI_ALIASING, RS64_SET_WIDESCREEN, RS64_SET_FRAME_RATE,
    RS64_SET_DRAW_DISTANCE, RS64_SET_HD_TEXTURES, RS64_SET_FRAME_TIMES, RS64_SET_COUNT
} Rs64Setting;
enum { RS64_RES_FULL, RS64_RES_N64 };
enum { RS64_AA_OFF, RS64_AA_2X, RS64_AA_4X };
enum { RS64_WIDE_OFF, RS64_WIDE_16_9, RS64_WIDE_FILL };
enum { RS64_FPS_30, RS64_FPS_60 };
enum { RS64_DIST_N64, RS64_DIST_FAR, RS64_DIST_MAX };
int rs64_settings_get(Rs64Setting s);
void rs64_settings_set(Rs64Setting s, int value);
void rs64_settings_override(Rs64Setting s, int value);
int rs64_settings_startup(Rs64Setting s);
int rs64_settings_values(Rs64Setting s);
const char *rs64_settings_label(Rs64Setting s);
const char *rs64_settings_value_label(Rs64Setting s, int value);
unsigned rs64_settings_generation(void);
void rs64_settings_reset(void);
int rs64_settings_load(const char *path);
int rs64_settings_save(const char *path);
```
- Every option's default is value 0. `set` with a value outside `0..values-1` is ignored. `set` and `override`
  bump the generation when the value changes. `override` changes what `get` returns for this run but `save` writes
  the last `set` or loaded value. `startup` is the value `get` returned when `load` last finished (or the default).
- Labels (used by the panel, upper case): `RESOLUTION` FULL/N64, `ANTI-ALIASING` OFF/2X/4X, `WIDESCREEN` OFF/16:9/FILL,
  `FRAME RATE` 30/60, `DRAW DISTANCE` N64/FAR/MAX, `HD TEXTURES` OFF/ON, `FRAME TIMES` OFF/ON.
- File: `key=value` lines. Keys `resolution`, `anti_aliasing`, `widescreen`, `frame_rate`, `draw_distance`,
  `hd_textures`, `frame_times`; values are the value labels in lower case (`full`, `2x`, `16:9`, `60`, `far`, `on`).
  `save` writes all seven keys, to `<path>.tmp` then renames. `load` returns 1 if the file was read, 0 if missing.
- Reads are thread-safe (`__atomic` loads, as `overlay.c` does).

- [ ] **Step 1: Write the failing tests** in `test_settings.c` (style of `test_overlay_layout.c`):
  `defaults_are_zero` (every `get` is 0 after `reset`), `set_ignores_out_of_range` (`set(RS64_SET_ANTI_ALIASING, 3)`
  leaves 0), `set_bumps_generation_only_on_change`, `override_not_saved` (set AA 1, override AA 2, save, reset,
  load: `get` is 1), `round_trip` (set every option to its last value, save to a temp dir, reset, load, all match),
  `missing_file_returns_0`, `load_tolerates_junk` (file `"\r\nwidescreen=16:9\r\nbogus=1\nframe_rate=90\nanti_aliasing=4x"`
  with no final newline gives WIDESCREEN 1, FRAME_RATE 0, AA 2), `save_to_unwritable_folder_returns_0`
  (path inside a directory that does not exist), `startup_is_loaded_value` (load HD on, set HD off: `startup` is 1),
  `labels` (`rs64_settings_value_label(RS64_SET_WIDESCREEN, 1)` is `"16:9"`).
- [ ] **Step 2: Compile to see it fail:** `cmake --build build/native --target test_settings` — expected: link
  errors for `rs64_settings_*`.
- [ ] **Step 3: Implement** `settings.c` with a fixed table of keys, labels and value counts.
- [ ] **Step 4: Compile:** `cmake --build build/native --target test_settings` — expected: builds.
- [ ] **Step 5: Commit (Sonnet agent):** `Add the port settings store`.

### Task 2: Load settings at startup

**Files:**
- Modify: `port/src/main.c` (flags, load), `port/tests/*.cmake` that pass `--save-dir` (`boot_audio`, `boot_demo`,
  `boot_gfx_tasks`, `boot_pause`, `boot_run_log`, `boot_title`, `menus`, `title_rate`): add `--no-settings`
- Test: `port/tests/settings_startup.cmake` (raw `add_test`, label `boot`, skips with 77 without the ROM)

**Interfaces:**
- Consumes: Task 1.
- Produces: `const char *rs64_settings_path(void);` and `void rs64_settings_set_path(const char *path);` (in
  `settings.c`; the path is NULL without a save folder or with `--no-settings`; `set_path` copies the string).
  `main.c` sets it to `<save-dir>/settings.ini` and calls `rs64_settings_load` before the present thread starts.
  `--render-size` is left as today: Task 4 makes a fixed size win over the setting. `--no-settings` documented in
  the usage text.

- [ ] **Step 1: Write the test** `settings_startup.cmake`: writes `frame_times=on` into a fresh save dir, runs
  `rs64 --rom ... --save-dir <dir> --exit-at title_screen --timeout 120` and expects stderr to contain
  `settings: loaded`; runs again with `--no-settings` and expects `settings: defaults`.
- [ ] **Step 2: Implement** the flag, the path, the load, and one stderr line `settings: loaded <path>` or
  `settings: defaults`.
- [ ] **Step 3: Compile:** `cmake --build build/native` — expected: builds.
- [ ] **Step 4: Commit (Sonnet agent):** `Load port settings from the save folder`.

### Task 3: The panel

**Files:**
- Create: `port/src/font.h`, `port/src/font.c` (the 5x7 glyph table from `overlay.c`, extended to A-Z, 0-9,
  space, `.`, `:`, `-`, `>`); `port/src/panel.h`, `port/src/panel.c` (state, input, layout, CPU rendering);
  `port/src/panel_gl.c` (upload and blit, like `overlay_gl.c`)
- Modify: `port/src/overlay.c` (`rs64_overlay_glyph` calls `rs64_font_glyph`; `rs64_overlay_on` returns
  `rs64_settings_get(RS64_SET_FRAME_TIMES)`; `rs64_overlay_toggle`/`set` set the setting), `port/src/input/input.c`
  (Select/F3 go to the panel; add `rs64_input_state`), `port/src/present.c` (draw the panel; idle ticks while open),
  `port/CMakeLists.txt`, `port/tests/CMakeLists.txt` (add `font.c`, `panel.c`, `settings.c` wherever
  `overlay.c` is listed)
- Test: `port/tests/test_panel.c` (unit); update `port/tests/test_input_map.c` (Select no longer toggles the readout)

**Interfaces:**
- Consumes: Task 1; `rs64_game_request_pause(int)` and `rs64_game_paused(void)` (`lifecycle.h`).
- Produces:
```c
int rs64_font_glyph(char c, unsigned char rows[7]);
#define RS64_PANEL_LINES (RS64_SET_COUNT + 3)
#define RS64_PANEL_COLUMNS 28
void rs64_panel_input(const RS64InputState *in);
int rs64_panel_open(void);
int rs64_panel_swallowing(void);
int rs64_panel_selected(void);
void rs64_panel_lines(char lines[RS64_PANEL_LINES][RS64_PANEL_COLUMNS + 1]);
void rs64_panel_render(unsigned char *rgba);
void rs64_panel_place(int w, int h, int *x, int *y, int *pw, int *ph);
void rs64_panel_draw(int w, int h);
void rs64_input_state(RS64InputState *s);
void rs64_panel_set_hidden(Rs64Setting s, int hidden);
```
- A hidden option is skipped by the selection and left out of the lines (the box shrinks by one row).
- `rs64_panel_input` takes the raw state, works on press edges, and is safe to call from the game thread (panel
  closed) and the present thread (panel open); it holds a mutex. Select or F3 press: open (remember whether
  `rs64_game_paused()` was already 1, then `rs64_game_request_pause(1)`) or close. B (key C) also closes. Close: `rs64_settings_save(rs64_settings_path())` if any value changed and the path is
  set; `rs64_game_request_pause(0)` only if the game was not paused before opening. D-pad up/down (keys Up/Down)
  move the selection with wrap; left/right (keys Left/Right) or A (key X) change the value, right and A going up
  with wrap, left going down with wrap.
- `rs64_panel_swallowing` is 1 while open and after closing until a state with no buttons, no keys and the sticks
  inside the dead zone is seen. `rs64_input_map` calls `rs64_panel_input` first and outputs an all-zero pad while
  swallowing.
- Lines: row 0 `SETTINGS`, rows 1..7 `"> " or "  "` + label left-aligned + value right-aligned to column 27, plus
  `" RESTART"` replacing the right edge for HD textures when `get != startup`; last row `SELECT OR B TO CLOSE`.
- Present thread: while `rs64_panel_open()`, every idle tick (the 16 ms timeout in `present_main`) calls
  `rs64_input_state` then `rs64_panel_input`, and redraws by calling `window_present()` (which re-blits the last
  frame). `window_present` calls `rs64_panel_draw(w, h)` after `overlay_draw`. On Android the same path runs
  (SDL is used there too); check `RS64_HAVE_SDL2` covers it.
- Panel image: `RS64_PANEL_W = RS64_PANEL_COLUMNS * 6 - 1 + 2 * 4`, `RS64_PANEL_H = RS64_PANEL_LINES * 9 - 2 + 2 * 4`;
  dark translucent box (RGBA 0,0,0,200), text white, selected row yellow. `rs64_panel_place` centres it at the
  largest integer scale that fits in 80% of the shorter side.

- [ ] **Step 1: Write the failing tests** in `test_panel.c` with a stub `rs64_game_request_pause` that records
  calls and a stub `rs64_game_paused`:
  `select_opens_and_pauses` (press then release Select: `rs64_panel_open()` is 1, one pause(1) call),
  `select_again_closes_and_resumes`, `b_closes`,
  `panel_close_keeps_game_paused_if_it_was` (stub paused=1 before opening: closing makes no pause(0) call),
  `held_select_does_not_reopen` (press, release, press-and-hold across two calls: opens, closes, nothing more),
  `down_wraps` (from row 6 down goes to row 0), `right_and_a_step_value_left_steps_back`
  (`RS64_SET_DRAW_DISTANCE`: right → 1, right → 2, right → 0, left → 2),
  `input_swallowed_until_release_after_close`, `lines_show_values` (line 3 contains `WIDESCREEN` and ends `16:9`
  after setting it), `restart_note_for_hd` (`startup` HD 0, set 1: line 6 contains `RESTART`),
  `close_saves_only_when_changed` (path in a temp dir: no file after open/close without change; file after a change),
  `panel_place_follows_size` (place at 2400x1080 and at 320x240: box inside the surface, centred, scale ≥ 1),
  `font_has_every_label_char` (every char of every label has a glyph).
  In `test_input_map.c`: replace the Select-toggles-readout case with `select_opens_panel_and_zeroes_pad`.
- [ ] **Step 2: Compile to see it fail:** `cmake --build build/native --target test_panel` — expected: link errors.
- [ ] **Step 3: Implement** `font.c`, `panel.c`, `panel_gl.c`, the input and present changes.
- [ ] **Step 4: Compile:** `cmake --build build/native` and the Android build — expected: both build.
- [ ] **Step 5: Hand run** on the desktop: `build/native/rs64 --rom rogue_squadron.z64 --save-dir <tmp> --window`,
  press F3 at the title, change Frame times, close: the readout appears and `<tmp>/settings.ini` has `frame_times=on`.
- [ ] **Step 6: Commit (Sonnet agent):** `Add the settings panel`.

### Task 4: Resolution setting

**Files:**
- Modify: `port/src/present.c` (`wanted_size`), `port/src/viewport.c`
- Test: `port/tests/test_viewport.c` (new, unit, sources `viewport.c` and `settings.c`)

**Interfaces:**
- Consumes: Task 1.
- Produces: `void rs64_render_size_for(int setting_res, int wide, int fixed_w, int fixed_h, int windowed,
  int drawable_w, int drawable_h, int *w, int *h);` in `viewport.c`. `rs64_render_size` stays as the call with
  `RS64_RES_FULL, RS64_WIDE_OFF`. Full gives the largest area of the drawable with the picture's shape: 4:3 off,
  16:9 at `RS64_WIDE_16_9`, the whole drawable at `RS64_WIDE_FILL`. N64 gives 320x240, 426x240 at 16:9, and at Fill
  240 high and `round(240 * drawable_w / drawable_h)` wide. A fixed `--render-size` wins over all of them.
  `follow_size()` re-reads when `rs64_settings_generation()` changes.

- [ ] **Step 1: Write the failing tests** `test_viewport.c`: `full_thor_is_1440x1080` (windowed, drawable
  2400x1080), `n64_is_320x240`, `n64_wide_is_426x240`, `full_16_9_thor_is_1920x1080`, `full_fill_thor_is_2400x1080`,
  `n64_fill_thor_is_533x240`, `fixed_size_wins` (fixed 640x480 with N64 gives 640x480).
- [ ] **Step 2: Compile to see it fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Compile** native and Android.
- [ ] **Step 5: Commit (Sonnet agent):** `Switch resolution from the settings panel`.

Tasks 1-4 run in order on `claude/settings-panel-graphics-49d67c`. Tasks 5-9 then run in parallel, each on its own
branch from that tip (`claude/settings-<feature>`), each in its own worktree, each building its own
`build/native` and `build/android` there. They do not edit `settings.c`, `panel.c` or each other's files except
where named; the orchestrator resolves overlaps in `present.c`, `gles/draw.c`, `gles/egl.c` and `main.c` at merge.

### Task 5: HD textures (branch `claude/settings-hd-textures`)

**Files:**
- Bring forward from `claude/hd-pack-loader` (commits `a5d3e58`, `cb2a85d`, `21dba28`, port parts only):
  `port/src/gfx/hd_pack.c/.h`, `port/tests/test_hd_pack.c`, and the changes to `port/src/gfx/texture.c`,
  `port/src/gfx/tmem.c`, `port/src/gfx/gfx.h`, `port/src/gfx/frame.c`, `port/src/gles/draw.c`,
  `port/src/gles/egl.c`, `port/src/main.c`, `port/include/rs64_native.h`,
  `port/patches/src/main/texture_loader.c.patch`, `port/patches/src/main/mesh_objects.c.patch`,
  `port/tests/test_gfx_texture.c`, `port/tests/test_gles_draw.c`. Re-apply them by hand onto today's code; do not
  merge the branch (it carries 50 unrelated old commits). `tools/build_hd_pack.py` and its test come along as-is.
- Modify: `port/android/app/src/rs64/app/GameActivity.java` only if needed to pass the save folder (it already does).
- Create: `port/src/gfx/hd_find.c` (finding the pack)
- Test: `port/tests/test_hd_find.c` (unit)

**Interfaces:**
- Consumes: Task 1 (`RS64_SET_HD_TEXTURES`, read once at startup with `rs64_settings_get`).
- Produces: `int rs64_hd_find(const char *cli, const char *env, const char *save_dir, char *out, size_t n);`
  returns 1 and the path: `cli` first, then `env`, then the first `*.zip` in `<save_dir>/texture_packs` in name
  order; 0 if none. `main.c` opens the pack only when HD textures is On, or when `--hd-pack` is given (which
  overrides the setting to On for the run).

- [ ] **Step 1: Write the failing tests** `test_hd_find.c`: `cli_wins`, `env_beats_folder`, `folder_first_zip_by_name`
  (create `b.zip`, `a.zip`: picks `a.zip`), `none_returns_0`, `ignores_non_zip`. Carry `test_hd_pack.c` forward.
- [ ] **Step 2: Compile to see it fail.**
- [ ] **Step 3: Port the loader forward and implement `hd_find.c`.** Defaults (HD off) must leave texture decoding
  and drawing unchanged byte for byte.
- [ ] **Step 4: Compile** native and Android.
- [ ] **Step 5: Hand run:** copy `C:\Users\jeffk\projects\rogue_squadron64\.claude\worktrees\hd-pack-loader\build\rogue_hd_astc.zip`
  into `<save>/texture_packs/`, set HD on, restart, `--mission 0 --exit-at ... --screenshot`: textures are the HD
  ones. Push to the Thor's `/data/local/tmp/rs64/save/texture_packs/` and repeat there.
- [ ] **Step 6: Commit (Sonnet agent):** `Load the HD texture pack from the settings panel`.

### Task 6: Anti-aliasing (branch `claude/settings-anti-aliasing`)

**Files:**
- Modify: `port/src/gles/draw.c` / `port/src/gles/egl.c` (where the render target is made: `rs64_gles_target_init`,
  `rs64_gles_offscreen_init`), `port/src/gles/gles.h`
- Create: `port/src/gles/msaa.c`
- Test: `port/tests/test_gles_msaa.c` (unit for the pure part; GL part skips with 77 without EGL, like
  `test_overlay_gl`)

**Interfaces:**
- Consumes: Task 1 (`RS64_SET_ANTI_ALIASING`, generation).
- Produces: `int rs64_msaa_samples(int setting, int gl_max_samples);` (OFF→0, 2X→2, 4X→4, clamped down to
  `gl_max_samples`, 1 counts as 0). The 3D is drawn into a multisampled colour+depth renderbuffer and resolved with
  `glBlitFramebuffer` into today's target before anything reads it (`rs64_gles_framebuffer()` keeps returning the
  resolved one, so screenshots, the overlay and the panel are unchanged). Samples 0 means no extra framebuffer at all.
  The target is rebuilt when the generation changes and the sample count differs.

- [ ] **Step 1: Write the failing tests:** `off_is_0`, `4x_clamped_to_max_2`, `max_1_means_off`, and a GL case
  `resolve_keeps_read_pixels` (draw a cleared frame with 4x, `rs64_gles_read_rgba` returns the clear colour).
- [ ] **Step 2: Compile to see it fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Compile** native and Android. Hand run level 0 on the desktop and the Thor at 4x: edges smooth,
  frame time from the Frame times readout still under 33 ms on the Thor. Record the Thor's numbers in
  `docs/port/thor_app.md`.
- [ ] **Step 5: Commit (Sonnet agent):** `Add anti-aliasing to the settings panel`.

### Task 7: Draw distance (branch `claude/settings-draw-distance`)

**Files:**
- Modify: the game code that sets fog and far clipping and the per-object draw cut-off, as port patches (find
  them first; fog reaches the renderer in `port/src/gfx/geometry.c` / `interp.c`); `port/src/gfx/gfx.h` if the
  renderer applies the scale
- Create: `port/src/draw_distance.c`, `port/src/draw_distance.h`
- Test: `port/tests/test_draw_distance.c` (unit)

**Interfaces:**
- Consumes: Task 1 (`RS64_SET_DRAW_DISTANCE`).
- Produces: `float rs64_draw_distance_scale(void);` returns 1.0 (N64), 2.0 (Far), 3.0 (Max); patched game code
  multiplies its fog near/far and draw cut-off distances by it. Starting values; tune Max down if the Thor drops
  below 30 fps, and record the measured fps per level in `docs/port/thor_app.md`.

- [ ] **Step 1: Find and record** in `docs/port/decisions.md` every distance the game uses for fog, far plane and
  culling, and which also steer game logic (activation, targeting, triggers). Only draw-only ones get scaled.
- [ ] **Step 2: Write the failing tests:** `n64_is_1`, `far_is_2`, `max_is_3`, and one test per patched helper
  that is pure (for example a cull check given a distance and the scale).
- [ ] **Step 3: Compile to see it fail.**
- [ ] **Step 4: Implement** the module and the patches; save each with `patches.py save`.
- [ ] **Step 5: Compile** native and Android; hand run levels 0 and one snow level at Max on desktop and Thor.
- [ ] **Step 6: Commit (Sonnet agent):** `Push back the draw distance from the settings panel`.

### Task 8: Widescreen 16:9 and Fill (branch `claude/settings-widescreen`)

**Files:**
- Modify: `port/src/viewport.c` (`rs64_viewport_4_3` gets a 16:9 sibling), `port/src/present.c`
  (`window_present` uses it), `port/src/gfx/geometry.c` (projection), the game's view-cone culling and HUD edge
  items as port patches (start from `port/tests/game_hud_targeting_view.c`'s source file and `hud_stuff` in `docs/`)
- Test: `port/tests/test_viewport.c` (cases added), `port/tests/test_widescreen.c` (unit)

**Interfaces:**
- Consumes: Task 1 (`RS64_SET_WIDESCREEN`), Task 4 (`rs64_render_size_for` already takes `wide`).
- Produces: `float rs64_widescreen_aspect(int wide, int drawable_w, int drawable_h);` (4/3, 16/9, or
  `drawable_w / drawable_h` at Fill); `void rs64_viewport_aspect(int w, int h, int wide, int *x, int *y, int *vw,
  int *vh);` (the largest centred area of that aspect; at Fill the whole surface);
  `float rs64_widescreen_x_scale(float aspect);` `(4/3) / aspect`, applied to the projection's x so the vertical
  view stays the same; `int rs64_widescreen_hud_x(int n64_x, float aspect);` moves an x within 0..319 that is in the
  left third left by `round((240 * aspect - 320) / 2)` N64 pixels and in the right third right by the same, unchanged
  at 4/3. The game reads the current aspect each frame from the setting and the present size.
  Full-screen 2D (menus, backdrops, cutscene text) stays at 4:3, centred.

- [ ] **Step 1: Write the failing tests:** `viewport_16_9_on_thor` (2400x1080 → x 240, vw 1920, vh 1080),
  `viewport_fill_on_thor` (2400x1080 → x 0, vw 2400, vh 1080), `viewport_off_matches_4_3`,
  `aspect_values` (off 4/3, 16:9 16/9, Fill at 2400x1080 is 2400/1080), `x_scale_values` (4/3 → 1.0, 16/9 → 0.75),
  `hud_left_item_moves_left` (16/9: x 10 → -43), `hud_right_item_moves_right` (16/9: x 300 → 353),
  `hud_fill_thor_shift` (aspect 2400/1080: x 10 → -97), `hud_centre_item_stays` (x 160 → 160),
  `off_changes_nothing`.
- [ ] **Step 2: Compile to see it fail.**
- [ ] **Step 3: Implement**; widen culling so objects at the 16:9 and Fill edges stay drawn, without changing what is active.
- [ ] **Step 4: Compile** native and Android; hand run level 0 on the desktop and the Thor; ask the owner for N64
  captures of the in-flight HUD to compare against.
- [ ] **Step 5: Commit (Sonnet agent):** `Add 16:9 and full-screen widescreen to the settings panel`.

### Task 9: 60 fps (branch `claude/settings-60fps`)

**Files:**
- Modify: port patches where `minRetraces` is set or used (`src/main/boot_threads.c`,
  `src/main/display_list_builder.c`, `src/cinematic_overlay/cutscene_player.c` via `build/native/patched/`), the
  VI/retrace code in `port/src/os/` if the port gates frames there
- Create: `port/src/frame_rate.c`, `port/src/frame_rate.h`
- Test: `port/tests/test_frame_rate.c` (unit), `port/tests/frame_rate_parity.cmake` (label `slow`, scripted
  level 0 run at 30 and at 60 with `--fixed-step` off, compares the results-screen numbers; skips 77 without ROM)

**Interfaces:**
- Consumes: Task 1 (`RS64_SET_FRAME_RATE`).
- Produces: `int rs64_frame_rate_min_retraces(int game_value, int in_flight);` returns `game_value` when the
  setting is 30 or `in_flight` is 0, else 1. `void rs64_frame_rate_set_in_flight(int on);` called from the mission
  hooks when live flight starts and stops (`port/src/mission_hooks.c`).

- [ ] **Step 1: Measure** on the desktop how the game uses elapsed time: per-frame counters, timers, AI and fire
  rates, particle lifetimes, speech. Record in `docs/port/decisions.md` what is time-based and what is per-frame.
  If anything in flight is per-frame and would double at 60, stop here and report to the orchestrator: the Frame rate
  row is then hidden (`main.c` calls `rs64_panel_set_hidden(RS64_SET_FRAME_RATE, 1)` and the setting is forced to
  30 with `rs64_settings_override`) and this branch carries only that and the record.
- [ ] **Step 2: Write the failing tests:** `setting_30_keeps_game_value`, `60_in_flight_is_1`,
  `60_out_of_flight_keeps_game_value` (game value 2 → 2), and the parity cmake test.
- [ ] **Step 3: Compile to see it fail.**
- [ ] **Step 4: Implement** the module and patches.
- [ ] **Step 5: Compile** native and Android; hand run level 0 at 60 on the desktop and the Thor; compare the
  results screen with a run at 30.
- [ ] **Step 6: Commit (Sonnet agent):** `Fly at 60 fps from the settings panel`.

### Task 10: Merge and the one full test run

- [ ] **Step 1: Merge (Sonnet agent)** each feature branch into `claude/settings-panel-graphics-49d67c` in the order
  HD textures, anti-aliasing, draw distance, widescreen, 60 fps; the orchestrator resolves conflicts; compile
  `cmake --build build/native` after each merge.
- [ ] **Step 2: Run once:** `ctest --test-dir build/native -j4` and `cmake --build build/android`.
- [ ] **Step 3: Report** every failure to the owner with its output. Do not fix anything in this task.
- [ ] **Step 4: Update** `docs/port/enhancements.md` (the options are built) and commit (Sonnet agent).
