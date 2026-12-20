# 3D at the Thor's full resolution: implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Draw each frame at the output picture's size (1440x1080 on the Thor, the window's picture area on the
desktop) with 2D kept sharp and even, while offscreen screenshots and goldens stay 320x240.

**Architecture:** The GL target in `port/src/gles/egl.c` is already drawn in output pixels by `draw.c`; only its size
is fixed at 320x240 by `main.c`. A pure size rule picks the size, the present thread rebuilds the target when the
size changes, and `draw.c` gets three scale fixes: decal offset, scissor edges and even point-sampled 2D.

**Tech Stack:** C11, OpenGL ES 3.0, SDL2, CMake/CTest; builds and tests run in WSL.

**Spec:** `docs/superpowers/specs/2026-12-19-thor-full-res-3d-design.md`

## Global Constraints

- Port work never edits `src/` or `include/`. No code comments. LF line endings.
- With `--render-size 320x240`, or offscreen without the flag, the output is bit-identical to today's: every golden
  and `boot_title` passes unchanged. Never run `golden.py accept`.
- Build and test in WSL:
  `MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/Users/jeffk/projects/rogue_squadron64/.claude/worktrees/thor-full-res-3d-aa1d16 && <cmd>" < /dev/null`
- Test tiers (owner decision 2026-12-19): each task runs `ctest --test-dir build/native -L unit -j4` plus the nearest
  boot/golden test; the full `ctest --test-dir build/native -j4` and `cmake --build build/android` run once before the
  commit.
- Git on Windows only, through a Sonnet subagent: stage by path, `git commit -F <file>`, trailer
  `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`, never stash, never push.

## Review Focus

- A window resized very small or to an odd size (e.g. 333x251): the target never drops below 320x240 and stays 4:3. Test in Task 1.
- `--render-size` with junk (`0x0`, `x240`, `320x`, `99999x99999`, `abc`): rejected with the usage message, exit 1. Test in Task 1.
- A size change between two draws: no stale depth from the old size, the first frame after a change is complete. Test in Task 4.
- A screenshot taken after a size change has the new size, not the start size. Test in Task 4.
- Point-sampled 3D (not screen space) and bilinear 2D are left alone by the sharp path. Test in Task 3.

---

### Task 1: Render size rule and flag parser

**Files:**
- Modify: `port/src/viewport.c`, `port/src/present.h`
- Test: `port/tests/test_viewport.c`

**Interfaces:**
- Produces: `void rs64_render_size(int fixed_w, int fixed_h, int windowed, int drawable_w, int drawable_h, int *w, int *h);`
  `int rs64_render_size_parse(const char *s, int *w, int *h);` (1 on success)

- [ ] **Step 1: Write the failing tests** in `test_viewport.c`:
  - `rs64_render_size(0, 0, 1, 2400, 1080, ...)` gives 1440x1080; `(0, 0, 1, 960, 720)` gives 960x720;
    `(0, 0, 1, 333, 251)` gives 320x240; `(0, 0, 1, 1080, 1080)` gives 1080x810.
  - `(0, 0, 0, any, any)` gives 320x240; `(640, 480, 1, 2400, 1080)` and `(640, 480, 0, 0, 0)` give 640x480.
  - `rs64_render_size_parse`: `"1440x1080"` gives 1440, 1080; `"320x240"` accepted; `"0x0"`, `"x240"`, `"320x"`,
    `"319x240"`, `"8193x240"`, `"abc"`, `"320x240junk"` rejected (sizes 320..8192 each).
- [ ] **Step 2: Run** `cmake --build build/native && ctest --test-dir build/native -R test_viewport` — expect FAIL (undefined functions).
- [ ] **Step 3: Implement** both in `viewport.c`; the window case uses `rs64_viewport_4_3` then clamps to at least 320x240.
- [ ] **Step 4: Run** the same command — expect PASS.

### Task 2: Decal offset and scissor edges scale with the target

**Files:**
- Create: `port/src/gles/scale.c` (no GL calls), `port/tests/test_gles_scale.c`
- Modify: `port/src/gles/gles.h`, `port/src/gles/draw.c`, `port/CMakeLists.txt` (add `scale.c` to `rs64_gles`), `port/tests/CMakeLists.txt` (`rs64_add_test(test_gles_scale ...)`, label unit), `port/tests/test_gles_draw.c`

**Interfaces:**
- Produces: `float rs64_gles_decal_factor(int out_h);` returns `-out_h / 240.0f`.
  `void rs64_gles_span(float a, float b, float scale, int *start, int *length);` start `floor(a * scale)`, length
  `floor(b * scale) - start`, never negative.

- [ ] **Step 1: Write the failing tests** in `test_gles_scale.c`: decal factor -1 at 240, -4.5 at 1080; span(10, 20, 1)
  is 10, 10; span(10, 20, 4.5) is 45, 45; span(20, 30, 4.5) starts at 90, so adjoining spans meet; span(30, 10, 2)
  has length 0. In `test_gles_draw.c` add `fill_scales_to_target`: re-init the target at 256x256 with a 64x64 frame,
  draw a screen-space fill quad 16..32 by 16..32, and check pixel (64, 64) and (127, 127) are its colour and (63, 63)
  and (128, 128) are not; restore the 64x64 target afterwards.
- [ ] **Step 2: Run** `ctest --test-dir build/native -R "test_gles_scale|test_gles_draw"` — expect FAIL.
- [ ] **Step 3: Implement** `scale.c`; in `draw.c` `depth_state` uses `glPolygonOffset(rs64_gles_decal_factor(out_h), -1.0f)`
  (pass the target height in), and `clip_rows` takes its x start and width from `rs64_gles_span(x0, x1, pl->sx, ...)`.
- [ ] **Step 4: Run** the same tests plus `ctest --test-dir build/native -R "golden_title|boot_title"` — expect PASS.

### Task 3: Even, sharp point-sampled 2D

**Files:**
- Modify: `port/src/gles/shader.c`, `port/src/gles/draw.c`, `port/src/gles/gles.h`
- Test: `port/tests/test_gles_draw.c`

**Interfaces:**
- Consumes: nothing new.
- Produces: shader key bit `sharp` (part of `Key`); `rs64_gles_program` reads it from a new draw-time flag, so
  `const Rs64GlesProgram *rs64_gles_program(const Rs64GfxDraw *d, int sharp);`

- [ ] **Step 1: Write the failing tests** in `test_gles_draw.c`:
  - `sharp_texrect_even`: 256x256 target, 64x64 frame, a copy-mode screen quad x 0..2 (s 0..2) over a 2x1 texture
    red|blue, point filter, scaled by 4 with a non-integer offset (quad x 0.5..2.5, so edges fall mid-pixel): the red
    run and the blue run differ in width by at most 1 pixel and at most 1 pixel between them is neither colour.
  - `sharp_off_at_1x`: the existing 64x64 tests still pass untouched (they are the 1:1 check).
  - `sharp_skips_3d_and_bilinear`: a 3D textured triangle with point filter at 4x shows hard texel edges (no blended
    pixels), and a bilinear screen quad matches its output before this task (store the expected pixel values by
    running it first at Task 2's state and pasting them in).
- [ ] **Step 2: Run** `ctest --test-dir build/native -R test_gles_draw` — expect FAIL on `sharp_texrect_even`.
- [ ] **Step 3: Implement.** `draw.c` sets `sharp` when `d->screen_space`, the tile filter is point, and the target is
  wider than the frame (`pl.sx > 1.0f`); for those draws `bind_textures` sets `GL_LINEAR`. The fragment shader, when
  `sharp`, replaces each `texture(u_texN, v_uvN)` with a sample at:
  ```glsl
  vec2 size = vec2(textureSize(u_texN, 0));
  vec2 p = v_uvN * size;
  vec2 q = floor(p) + 0.5 + clamp((fract(p) - 0.5) / fwidth(p), -0.5, 0.5);
  texture(u_texN, q / size)
  ```
- [ ] **Step 4: Run** `ctest --test-dir build/native -R "test_gles_draw|golden_title|golden_demo"` — expect PASS.

### Task 4: The target follows the window or `--render-size`

**Files:**
- Modify: `port/src/present.c`, `port/src/present.h`, `port/src/main.c`
- Test: `port/tests/test_present.c`, `port/tests/run_flag_conflict.py` if it lists flags

**Interfaces:**
- Consumes: `rs64_render_size`, `rs64_render_size_parse` (Task 1).
- Produces: `int rs64_present_start(int mode, int width, int height);` where 0x0 means automatic;
  `void rs64_present_set_render_size(int width, int height);` (0x0 automatic; thread-safe; takes effect at the next draw).

- [ ] **Step 1: Write the failing tests** in `test_present.c`:
  - `screenshot_follows_size`: start offscreen with 0x0, submit and screenshot: the PNG is 320x240 (read width and
    height from the IHDR bytes 16..23). Then `rs64_present_set_render_size(640, 480)`, submit the green frame,
    screenshot: 640x480 and every pixel green (no stale depth or colour from the old size).
- [ ] **Step 2: Run** `ctest --test-dir build/native -R test_present` — expect FAIL.
- [ ] **Step 3: Implement.** `present.c` keeps the requested fixed size under the lock; before each `ITEM_DRAW` the
  present thread reads the drawable size (window mode, `SDL_GL_GetDrawableSize`; otherwise 0x0), calls
  `rs64_render_size`, and calls `rs64_gles_target_init` when the result differs from `rs64_gles_size`.
  `window_present` blits the target 1:1 into the 4:3 area; `write_screenshot` uses `rs64_gles_size`. `main.c` parses
  `--render-size <w>x<h>` (all builds, Thor command line included), adds it to `usage`, and passes it (or 0x0) to
  `rs64_present_start`.
- [ ] **Step 4: Run** `ctest --test-dir build/native -L unit -j4` and `ctest --test-dir build/native -R "boot_title|golden_"` — expect PASS.
- [ ] **Step 5: Look at it.** `build/native/rs64 --rom rogue_squadron.z64 --mission 0 --fixed-step --render-size 1440x1080 --exit-at <mission frame 300 milestone as golden_mission uses> --screenshot build/golden/fullres_level0.png`; compare by eye with the same run at 320x240. Check HUD text, radar, decals, sky edge.

### Task 5: Docs, full run, commit

**Files:**
- Modify: `CLAUDE.md` (Thor check gains `--render-size 320x240`), `docs/port/thor_app.md` (same, plus a line on full
  resolution), `docs/port/decisions.md` (entries for the size rule, decal factor, span rule, sharp sampling),
  `docs/port/enhancements.md` (mark built), `docs/port/open_guesses.md` (the sharp sampling look until the owner sees it)

- [ ] **Step 1:** Write the doc changes.
- [ ] **Step 2:** `ctest --test-dir build/native -j4` — expect all pass (name the known save-watchdog stop if seen).
- [ ] **Step 3:** `cmake --build build/android` — expect success.
- [ ] **Step 4:** Commit through a Sonnet subagent, staging only the files this plan touched plus the spec and plan:
  message `Draw the game at the output resolution on the Thor and desktop`.
