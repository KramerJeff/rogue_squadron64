# Thor Port Milestone 2c: Renderer and Window Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The native build shows the game's title screen in a desktop window, drawn by our own C version of
Factor 5's graphics microcode and an OpenGL ES 3 backend, and renders the same frame off screen on the AYN Thor.

**Architecture:** `osSpTaskStartGo` hands each graphics task to a C command interpreter (`port/src/gfx/`). It walks
the 8-byte display list, keeps RSP and RDP state, and fills a backend-free frame: clip-space vertices, draw records
and decoded RGBA textures. A present thread owns the GL context, draws finished frames with GLES 3 (window through
SDL2, or an EGL pbuffer off screen), and writes PNG screenshots.

**Tech Stack:** C (gnu89 for game code, port code with host flags), CMake + Ninja, clang, SDL2 2.30 (desktop
window only), EGL + OpenGL ES 3.0 (Mesa on the desktop, the device driver on Android), Python 3 for tools, NDK r30
for arm64.

**Spec:** `docs/superpowers/specs/2026-12-13-thor-port-m2c-renderer-design.md`, which updates the Graphics section
of `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`.

## Global Constraints

- The ROM sha1 stays `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`; port work never edits `src/` or `include/`.
  Game changes are patches: edit `build/native/patched/<path>`, then `python3 tools/port/patches.py save
  build/native/patched <path>`.
- No ROM bytes, extracted assets, game screenshots or microcode-derived code in git or in build output that ships.
  Reference images live in `build/golden/` (ignored).
- GLideN64 (GPL-2) is read as a description of behaviour only. Never copy its code. Each Factor 5 command's
  format comes from the game's own code that builds it.
- Display lists stay 8-byte `Gfx` with 32-bit words.
- No code comments. Plain English in docs. LF line endings.
- Every build tool runs in WSL Ubuntu-24.04; git runs on Windows only, through a Sonnet agent; commit trailer
  `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Nothing is pushed.
- Test-first: every behaviour gets a test that is watched failing before the code exists.
- Desktop test command for every task: `cmake --build build/native && ctest --test-dir build/native`
  (configure once with `CC=clang cmake -S port -B build/native -G Ninja`). After a port symbol change, regenerate
  `docs/port/undefined_symbols.md` with `python3 tools/port/undefined_symbols.py build/native`.
- Tests that need the ROM skip with `SKIP: no ROM`. Tests that need EGL skip with `SKIP: no EGL` (exit code 77,
  `SKIP_RETURN_CODE 77`).

## Review Focus

1. A display list that points outside the arena, segments and the game image (stale pointer, garbage word): the
   interpreter reports it once per frame with the opcode and list offset, skips that command and keeps the frame.
   Test in Task 3.
2. A list with no end, or one that calls itself: the walker stops after 1,000,000 commands or a call depth of 32,
   reports it, and the frame still presents. Test in Task 3.
3. A texture load larger than TMEM (4 KiB), or a tile whose size runs past TMEM: the load is clamped to TMEM and the
   decoder reads no byte outside it. Test in Task 5.
4. A combiner or blender mode never seen before: the shader cache builds it on demand and never fails a frame; a
   GLSL compile failure prints the mode and falls back to vertex colour. Test in Task 7.
5. The window closed, or no display (no `DISPLAY`/`WAYLAND_DISPLAY`): closing exits `rs64` with 0; without a display,
   `rs64` says so and runs headless instead of crashing. Test in Task 8.

---

### Task 1: The graphics task reaches the renderer with its display list

Today the hook in `osSpTaskStartGo` sees `data_ptr == NULL` and `data_size` holding an arena address.

**Files:**
- Create: `port/src/gfx/gfx.h`, `port/src/gfx/task.c`
- Modify: `port/src/os/sp.c`, `port/CMakeLists.txt` (new `rs64_gfx` object library, linked into `rs64`)
- Modify (as the root cause needs): the patch of whichever game file builds or forwards the task
- Test: `port/tests/boot_gfx_tasks.cmake`, `port/tests/CMakeLists.txt`

**Interfaces:**
- Produces: `void rs64_gfx_run_task(OSTask *task);` called by `osSpTaskStartGo` for `M_GFXTASK`, replacing
  `rs64_gfx_task_hook`. With `RS64_GFX_STATS=1` it prints one line per task to stderr:
  `gfx: task <n> list 0x<8 hex digits> commands <count>`. The command count comes from Task 3; until then it is 0.

- [ ] **Step 1: Write the failing boot test.** `boot_gfx_tasks.cmake`, ROM-gated like `boot_headless.cmake`, runs
  `rs64 --rom <rom> --save-dir <tmp> --exit-at save_loaded --timeout 60` with `RS64_GFX_STATS=1`. It fails unless
  at least one `gfx: task` line exists and every list address is in `0x10000000`-`0x107FFFFF`. Register it as CTest
  `boot_gfx_tasks` with `SKIP_REGULAR_EXPRESSION "SKIP: no ROM"`.
- [ ] **Step 2: Run it.** Expected: FAIL, no `gfx: task` lines.
- [ ] **Step 3: Find the cause with superpowers:systematic-debugging.** Trace `gspTask` from `postSwapRdpReset` and
  the frame submit in `display_list_builder.c` through the scheduler message (`gFrameGfxTaskMsg`,
  `gRdpResetTaskMsg`, `video_scheduler.c` lines 200-250) to `osSpTaskStartGo`. Expect a structure the game views at
  N64 offsets. Fix it in the patch with the native layout, and add a row to `docs/port/boot_fixes.md`.
- [ ] **Step 4: Add `rs64_gfx_run_task`** with the stats line, and call it from `sp.c`.
- [ ] **Step 5: Run the suite.** Expected: `boot_gfx_tasks` passes and all other tests still pass.
- [ ] **Step 6: Commit** `port/src/gfx`, `port/src/os/sp.c`, `port/CMakeLists.txt`, the tests, the patch,
  `docs/port/boot_fixes.md` and `docs/port/undefined_symbols.md`: "Hand the graphics task and its display list to
  the renderer".

### Task 2: The headless boot reaches the title screen

**Files:**
- Modify: `port/src/hand_asm.c` (C versions of the hand-written functions the boot hits), patches as needed
- Modify: `menu_overlay/menu_screens.c` patch: `drawTitleTrademarks` calls `rs64_milestone("title_screen")` on its
  first call
- Test: `port/tests/test_hand_asm.c`, `port/tests/boot_title.cmake`

**Interfaces:**
- Produces: milestone `title_screen`. Today the generated stub list has 49 functions, among them `zmemcpy`,
  `convertMat3x4ToN64Mtx`, `mat3x4Multiply`, `transformVec3ByMat34`, `rotateVec3ByMat3x3`, `vec3Cross`,
  `transformAndEmitFaceVertices` and `evalCubicSplineAtTime`. Each one the boot reaches gets a C version with its
  N64 signature from the game headers.

- [ ] **Step 1: Write the failing boot test.** `boot_title.cmake` runs
  `rs64 --rom <rom> --save-dir <tmp> --exit-at title_screen --timeout 120`. It fails on a non-zero exit, on any
  `unimplemented:` line, or if `milestone: title_screen` is missing. CTest `boot_title`, ROM-gated, `TIMEOUT 180`.
- [ ] **Step 2: Run it.** Expected: FAIL with `unimplemented: zmemcpy`.
- [ ] **Step 3: Loop until the test passes:** run the boot, take the function it stops in, then:
  - Write the hand-assembly function's expected results into `test_hand_asm.c` from a reading of its target
    assembly (`asm/nonmatchings/main/192E0/<func>.s`). Use at least one case that exercises each branch, then watch
    it fail.
  - Write the C, then watch the test pass.
  - Fix a crash or a game-side layout problem with a patch and a `boot_fixes.md` row, as in milestone 2a.
- [ ] **Step 4: Run the suite.** Expected: all tests pass, including `boot_title`.
- [ ] **Step 5: Commit** `port/src/hand_asm.c`, the tests, the patches, `boot_fixes.md` and `undefined_symbols.md`:
  "Boot the native port headless to the title screen".

### Task 3: Display-list walker, address resolution and F3D state commands

**Files:**
- Create: `port/src/gfx/interp.c`, `port/src/gfx/addr.c`, `port/src/gfx/frame.c`
- Modify: `port/src/gfx/gfx.h`, `port/src/gfx/task.c`, `port/src/rdram.c` (image-window check at start)
- Test: `port/tests/test_gfx_walk.c`

**Interfaces:**
- Produces in `gfx.h`:
  ```c
  typedef struct { float x, y, z, w; float s, t; u8 r, g, b, a; } Rs64GfxVertex;
  typedef struct Rs64GfxDraw Rs64GfxDraw;
  typedef struct Rs64GfxFrame Rs64GfxFrame;
  void rs64_gfx_frame_reset(Rs64GfxFrame *f);
  void rs64_gfx_interpret(u32 list, Rs64GfxFrame *f);
  void *rs64_gfx_resolve(u32 addr);
  int rs64_gfx_image_window_ok(void);
  ```
  - `Rs64GfxFrame` holds growable arrays of vertices, draws and textures, the colour-image address, the frame
    size, and `u32 errors`.
  - `Rs64GfxDraw` holds the full RDP and RSP state a draw needs: other-mode high/low, combine words, geometry mode,
    prim/env/fog/blend/fill colours, prim depth, scissor, viewport, up to 2 texture indices with their tile
    parameters, `screen_space`, first vertex and vertex count. The builder picks the field names.
  - `rs64_gfx_resolve` order: arena, then segment (`(addr >> 24) & 15` through the segment table), then image window.
- Commands in this task (encodings from the port's `PR/gbi.h` with `F3DEX_GBI`, built in tests with its own
  macros):
  - `G_DL` call and branch; `G_ENDDL`; `G_SPNOOP`;
  - `G_MOVEWORD` segment;
  - `G_SETGEOMETRYMODE` and `G_CLEARGEOMETRYMODE`; `G_SETOTHERMODE_H` and `_L`; `G_TEXTURE`;
  - `G_SETCOMBINE`; `G_SETPRIMCOLOR`, `G_SETENVCOLOR`, `G_SETFOGCOLOR`, `G_SETBLENDCOLOR`, `G_SETFILLCOLOR`;
    `G_SETPRIMDEPTH`; `G_SETSCISSOR`;
  - `G_SETCIMG`, `G_SETZIMG`;
  - the RDP syncs as no-ops.
  An unknown opcode is counted in the stats and skipped.

- [ ] **Step 1: Write `test_gfx_walk.c`:**
  - `walk_follows_call_and_branch`: a list built in an arena buffer (`rs64_rdram_base()`) that calls a sub-list
    which sets prim colour, then branches to a third list that sets env colour and ends with `G_ENDDL`. Afterwards
    `rs64_gfx_debug_state()` shows both colours set.
  - `segment_addresses_resolve`: segment 6 is set to an arena buffer; a call to `0x06000010` runs the list at buffer
    + 0x10.
  - `bad_address_is_reported_and_skipped`: a call to `0x00F00000` with segment 0 unset bumps `errors` to 1 and
    the next command still runs.
  - `endless_list_stops`: a list that branches to itself stops; `errors` is 1.
  - `image_window_address_resolves`: a static `Gfx` array in the test binary, cut to 32 bits, runs through
    `rs64_gfx_interpret`.
- [ ] **Step 2: Run it.** Expected: build fails (`rs64_gfx_interpret` undefined).
- [ ] **Step 3: Write the walker, resolver and state commands.**
  - Add `rs64_gfx_debug_state()`, a read-only view of the current state for tests.
  - Limits: 1,000,000 commands and call depth 32.
  - `rs64_gfx_image_window_ok()` compares the image's first and last address (`__executable_start`, `_end`) in the
    high 32 bits; `main` prints an error and exits 2 when it is false.
- [ ] **Step 4: Run it.** Expected: PASS; suite green.
- [ ] **Step 5: Commit:** "Walk display lists and keep RSP and RDP state in the native renderer".

### Task 4: Matrices, vertices, triangles and the viewport (F3D plus Factor 5 vertex and triangle formats)

**Files:**
- Create: `port/src/gfx/geometry.c`, `docs/port/f5_microcode.md`
- Test: `port/tests/test_gfx_geometry.c`

**Interfaces:**
- Consumes: Task 3's frame and state.
- Produces:
  - Clip-space `Rs64GfxVertex` entries and one `Rs64GfxDraw` per run of triangles that share state.
  - Commands: `G_MTX` (load/mul, push, projection/modelview, 64-byte `Mtx` in s15.16 split halves), `G_POPMTX`,
    `G_MOVEMEM` viewport, `0x04` vertices, `0xBF` one triangle, `0xB4` two triangles, `0x02` vertex colour base.
  - Lighting is not done in this task. Vertex colour passes through, as with `G_LIGHTING` off. Lit geometry
    reports an error once and draws in vertex colour.

- [ ] **Step 1: Write the format notes.** Read the code that builds each command and record its exact word layout
  in `docs/port/f5_microcode.md` (one section per opcode: words, bit fields, inline data that follows, the game
  function that builds it, behaviour):
  - game code: `display_list_builder.c` (`emitFaceDLCommands`, its draft and the mesh paths);
  - the C of `transformAndEmitFaceVertices` from Task 2 or its assembly;
  - GLideN64's description of `F3DSWRS_VTX`, `TRI1`, `TRI2`, `VTXCOLOR`.
  Where the game's code and the description disagree, the game's code wins; note it.
- [ ] **Step 2: Write `test_gfx_geometry.c`** from those notes:
  - `identity_triangle_passes_through`: identity projection and modelview, three vertices, one `0xBF`; three
    vertices out with the input positions, `w = 1` and their colours.
  - `matrix_push_mul_pop`: push a translate-by-(10,0,0) modelview, draw, pop, draw. The first triangle is shifted,
    the second is not.
  - `tri2_inline_data`: a `0xB4` with the inline colour and texture words the notes describe gives two triangles
    with those colours and coordinates.
  - `viewport_recorded`: a viewport movemem sets the draw's viewport.
  - `state_change_splits_draws`: a prim-colour change between two triangles gives two draws.
- [ ] **Step 3: Run it.** Expected: FAIL.
- [ ] **Step 4: Write `geometry.c`.**
- [ ] **Step 5: Run it.** Expected: PASS; suite green.
- [ ] **Step 6: Commit** with `docs/port/f5_microcode.md`: "Transform vertices and emit triangles for the
  Factor 5 vertex and triangle commands".

### Task 5: TMEM, tiles and texture decoding

**Files:**
- Create: `port/src/gfx/tmem.c`, `port/src/gfx/texture.c`
- Test: `port/tests/test_gfx_texture.c`

**Interfaces:**
- Produces:
  - Commands: `G_SETTIMG`, `G_SETTILE`, `G_SETTILESIZE`, `G_LOADBLOCK`, `G_LOADTILE`, `G_LOADTLUT`. These fill a
    4 KiB TMEM model with the N64's odd-row word swap.
  - `int rs64_gfx_texture_for_tile(Rs64GfxFrame *f, int tile)`: decodes the tile's texels from TMEM into RGBA8 and
    returns a texture index into the frame. Each frame caches by the TMEM bytes' hash plus the tile parameters.
  - `Rs64GfxTexture { u16 width, height; u8 clamp_s, clamp_t, mirror_s, mirror_t; u32 *rgba; }`
  - Formats: RGBA16, RGBA32, CI4, CI8 (TLUT RGBA16 and IA16), IA4, IA8, IA16, I4, I8.

- [ ] **Step 1: Write `test_gfx_texture.c`:**
  - One `decode_<format>` test per format: a 4x2 texture of known texels in an arena buffer is loaded through the
    real commands, and the RGBA8 values are checked, for example RGBA16 `0xF801` → `(255,0,0,255)`, and I4
    nibble `0x8` → `(136,136,136,136)`.
  - `loadtile_odd_row_swap`: an 8-byte-wide RGBA16 texture with 2 rows decodes row 1 correctly.
  - `oversized_load_clamped`: a load block of 8 KiB writes only 4 KiB and decoding a tile that runs past TMEM
    reads no byte outside the model (the model has 64 guard bytes checked to stay untouched).
  - `cache_hits_on_same_bytes`: two draws with the same load give one texture.
- [ ] **Step 2: Run it.** Expected: FAIL.
- [ ] **Step 3: Write `tmem.c` and `texture.c`.**
- [ ] **Step 4: Run it.** Expected: PASS; suite green.
- [ ] **Step 5: Commit:** "Model TMEM and decode every N64 texture format in the native renderer".

### Task 6: Rectangles and fills

**Files:**
- Create: `port/src/gfx/rect.c`
- Test: `port/tests/test_gfx_rect.c`

**Interfaces:**
- Produces commands `G_FILLRECT`, `G_TEXRECT`, `G_TEXRECTFLIP` (with their `RDPHALF` words as the port's
  `gbi.h` encodes them for F3DEX), and Factor 5 `0xBD` textured rectangle from a vertex (format into
  `f5_microcode.md`).
- Each rectangle becomes a `screen_space` draw: two triangles in framebuffer pixels, `w = 1`.
- A fill in `G_CYC_FILL` converts the 16-bit fill colour (5551) to RGBA8.
- Copy mode steps texture coordinates 4 texels per pixel as the RDP does: `dsdx` is divided by 4.

- [ ] **Step 1: Write `test_gfx_rect.c`:**
  - `fill_rect_in_fill_mode`: fill colour `0xF801F801`, rect (10,20)-(30,40) gives a screen-space draw covering
    exactly x 10..31, y 20..41 (fill mode is inclusive), colour (255,0,0,255).
  - `texrect_coordinates`: a 1-cycle texrect with `s=0, t=0, dsdx=1<<10, dtdy=1<<10` maps texel 0 to the
    top-left corner and texel `width` to the right edge.
  - `copy_mode_dsdx`: a copy-mode texrect with `dsdx=4<<10` steps one texel per pixel.
  - `f5_texrect_from_vertex`: per the notes, a `0xBD` after a vertex load gives a rectangle centred on that
    vertex's screen position.
- [ ] **Step 2: Run it.** Expected: FAIL.
- [ ] **Step 3: Write `rect.c`.**
- [ ] **Step 4: Run it.** Expected: PASS; suite green.
- [ ] **Step 5: Commit** with the notes: "Turn fills and textured rectangles into draws".

### Task 7: The GLES 3 backend, off screen, and PNG files

**Files:**
- Create: `port/src/gles/egl.c`, `port/src/gles/draw.c`, `port/src/gles/shader.c`, `port/src/gles/gles.h`,
  `port/src/png.c`, `port/src/png.h`, `tools/port/compare_png.py`, `tools/port/test_compare_png.py`
- Modify: `port/CMakeLists.txt` (`rs64_gles` object library, links `EGL` and `GLESv2`; on Android `EGL` and
  `GLESv3`)
- Test: `port/tests/test_gles_draw.c`, `port/tests/test_png.c`

**Interfaces:**
- Produces:
  ```c
  int rs64_gles_offscreen_init(int width, int height);
  int rs64_gles_window_bind(void);
  void rs64_gles_draw_frame(const Rs64GfxFrame *f);
  void rs64_gles_read_rgba(u8 *out);
  int rs64_png_write(const char *path, const u8 *rgba, int width, int height);
  int rs64_png_read(const char *path, u8 **rgba, int *width, int *height);
  ```
  - `rs64_gles_offscreen_init` returns 77 when no EGL display can be made. It tries
    `EGL_PLATFORM_SURFACELESS_MESA` first, then `EGL_DEFAULT_DISPLAY` with a pbuffer.
  - `rs64_gles_read_rgba` returns top-down rows.
  - PNG: 8-bit RGBA, filter 0, zlib stored blocks with a real CRC-32 and Adler-32. `rs64_png_read` reads only that
    form.
  - `compare_png.py a.png b.png --max-mean 2.0 --max-bad 0.01`: exits 0 when the mean absolute channel difference
    is at most 2.0 and the fraction of pixels with any channel off by more than 16 is at most 1%. Its reader handles
    any 8-bit RGBA PNG with filters 0-4.
- Shaders: one program per (combine words, cycle type, alpha compare, texture count, fog on). The cache is a hash
  map. The N64 two-cycle combiner `(A-B)*C+D` becomes GLSL with inputs combined, texel0/1, prim, shade, env, 1, 0
  and their alphas. The blender is mapped onto GL blend states for the modes `G_RM_*` used here: opaque,
  translucent `XLU`, additive. Z compare and update come from other-mode low.

- [ ] **Step 1: Write `test_png.c`** (write a 3x2 image, read it back equal; a file with a bad CRC is rejected)
  **and `test_compare_png.py`** (identical images pass; one pixel off by 200 in a 10x10 image fails `--max-bad
  0.005`; a mean of 3 fails).
- [ ] **Step 2: Write `test_gles_draw.c`.** It skips with 77 when there is no EGL. Each case renders one synthetic
  frame at 64x64 and checks pixels:
  - `clear_and_shade`: one full-screen triangle pair with shade colour (0,255,0) gives green at the centre.
  - `texture_modulate`: a 2x2 checker texture, combine `TEXEL0 * SHADE` with white shade, gives the checker.
  - `prim_combine`: combine `PRIMITIVE` with prim (0,0,255) gives blue.
  - `alpha_blend`: a 50% alpha red quad over green in `XLU` mode gives about (128,128,0), within 3.
  - `depth_test`: a nearer quad drawn second wins with Z compare on, and a farther one does not.
  - `unknown_combine_falls_back`: a combine that makes invalid GLSL (forced through a test hook) still draws,
    in vertex colour.
- [ ] **Step 3: Run them.** Expected: FAIL (undefined functions); on a machine without EGL, `test_gles_draw` is
  skipped.
- [ ] **Step 4: Write the backend, `png.c` and `compare_png.py`.**
- [ ] **Step 5: Run them.** Expected: PASS on the WSL desktop (Mesa); suite green.
- [ ] **Step 6: Commit:** "Draw renderer frames with OpenGL ES 3 off screen and write PNG screenshots".

### Task 8: The present thread, the window and screenshots

**Files:**
- Create: `port/src/present.c`, `port/src/present.h`
- Modify: `port/src/main.c`, `port/src/gfx/task.c`, `port/src/os/vi.c`, `port/CMakeLists.txt` (SDL2 found with
  `find_package(SDL2 CONFIG)` when not Android; without it the window code is not built),
  `port/tests/boot_headless.cmake`, `port/tests/boot_title.cmake`, `port/tests/boot_gfx_tasks.cmake`
- Test: `port/tests/test_present.c`, `port/tests/boot_screenshot.cmake`

**Interfaces:**
- Produces:
  ```c
  enum { RS64_PRESENT_HEADLESS, RS64_PRESENT_OFFSCREEN, RS64_PRESENT_WINDOW };
  int rs64_present_start(int mode, int width, int height);
  void rs64_present_submit(Rs64GfxFrame *f);
  void rs64_present_screenshot_at_exit(const char *path);
  ```
  - The present thread owns the GL context. `rs64_gfx_run_task` interprets on the game thread and submits the frame
    on its `G_FULLSYNC`/end. The frame is shown at `osViSwapBuffer` of its colour image.
  - Two frames are in flight. A submit blocks only while both are queued, and the game's DP event posts after the
    submit.
  - Flags: `--headless` (no GL at all, today's behaviour), `--screenshot <file.png>` (off screen unless
    `--window`), `--window`. The default is a window when SDL2 is built in and `DISPLAY` or `WAYLAND_DISPLAY` is
    set; otherwise headless, with the line `rs64: no display, running headless`.
  - With `--screenshot`, an `--exit-at` milestone waits for 3 more presented frames, writes the last one with
    `rs64_png_write`, then exits 0.
  - Closing the window exits 0. The window is 960x720, scaled from the game's 320x240 frame with nearest filtering.

- [ ] **Step 1: Write `test_present.c`:**
  - `submit_then_read`: headless-off-screen mode, submit a synthetic green frame and swap; the screenshot file is
    green. Skips with 77 without EGL.
  - `no_display_falls_back`: with `DISPLAY` and `WAYLAND_DISPLAY` unset, `rs64_present_start(RS64_PRESENT_WINDOW,
    ...)` returns `RS64_PRESENT_HEADLESS`.
- [ ] **Step 2: Write `boot_screenshot.cmake`.** ROM-gated and EGL-gated: it runs
  `rs64 --rom <rom> --save-dir <tmp> --exit-at title_screen --screenshot <work>/title.png --timeout 120` and fails
  unless it exits 0 and the PNG exists at 320x240 and is not a single colour.
- [ ] **Step 3: Run them.** Expected: FAIL.
- [ ] **Step 4: Write `present.c` and the wiring.** Add `--headless` to the three existing boot tests.
- [ ] **Step 5: Run them.** Expected: PASS; suite green. Then open the window by hand
  (`build/native/rs64 --rom rogue_squadron.z64 --save-dir /tmp/rs64save`) under WSLg and confirm that it opens and
  closes cleanly.
- [ ] **Step 6: Commit:** "Present renderer frames in a window or off screen and take screenshots".

### Task 9: Every command the title screen uses

**Files:**
- Modify: `port/src/gfx/*.c`, `docs/port/f5_microcode.md`
- Test: `port/tests/test_gfx_f5.c`

**Interfaces:**
- Consumes: `RS64_GFX_STATS=1` now also prints, on exit, one line per opcode the run used:
  `gfx: op 0x<2 hex> count <n> handled <yes|no>`.
- Produces: every opcode the boot to `title_screen` reports gets `handled yes`. That means at least those of
  `0x05` (triangle generator), `0x07` (branch with saved address), `0xB5` (jump to saved address),
  `0xB3`/`0xBE` (other mode with inline mask) and `0xBC` fog scale/offset that the run reports.

- [ ] **Step 1: Run the boot** with `RS64_GFX_STATS=1 --headless --exit-at title_screen` and list the
  `handled no` opcodes.
- [ ] **Step 2: For each one, in turn:**
  - write its format and behaviour into `f5_microcode.md` from the game code that builds it;
  - write a test in `test_gfx_f5.c` and watch it fail. For example, `trigen_5x5_grid`: a `0x05` mode 0/0 over a
    packed grid built in the test gives the grid's triangles, depth-sorted far to near.
  - write the code and watch the test pass.
- [ ] **Step 3: Extend `boot_title.cmake`:** with `RS64_GFX_STATS=1` it fails on any `handled no` line.
- [ ] **Step 4: Run the suite.** Expected: green.
- [ ] **Step 5: Commit:** "Handle every Factor 5 command the title screen uses".

### Task 10: The title screen golden image

**Files:**
- Create: `port/tests/golden_title.cmake`, `tools/port/golden.py`
- Modify: `.gitignore` (`build/` is already ignored; confirm `build/golden/` is covered), `port/tests/CMakeLists.txt`
- Test: `tools/port/test_golden.py`

**Interfaces:**
- Produces:
  - `python3 tools/port/golden.py check <rs64> <rom> <name>` runs the screenshot boot to milestone `<name>`, writes
    `build/golden/<name>.new.png` and compares it with `build/golden/<name>.png` through `compare_png.py`'s
    defaults. It prints `SKIP: no reference` and exits 0 when there is no reference.
  - `golden.py accept <name>` renames the `.new.png` over the reference.
  - CTest `golden_title` runs `check` for `title_screen`.

- [ ] **Step 1: Write `test_golden.py`:** with a fake `rs64` script that writes a fixed PNG, `check` without a
  reference prints the skip line; after `accept`, `check` passes; when the fake writes a different PNG, `check`
  fails.
- [ ] **Step 2: Run it.** Expected: FAIL.
- [ ] **Step 3: Write `golden.py` and `golden_title.cmake`.**
- [ ] **Step 4: Run `golden.py check`, open `build/golden/title_screen.new.png`, and compare it by eye with the title
  screen as the N64 shows it (logo, trademark lines, "press start").** Fix renderer faults that show as test-first
  changes in Tasks 3-9's tests. When it looks right, send the PNG to the user with SendUserFile and ask them to
  confirm it. On their yes, run `golden.py accept title_screen`.
- [ ] **Step 5: Run the suite.** Expected: green, with `golden_title` passing.
- [ ] **Step 6: Commit** the tools and tests (no PNG): "Compare the title screen with a local golden image".

### Task 11: The title screen on the Thor

**Files:**
- Modify: `port/CMakeLists.txt` (Android: `rs64_gles` with NDK `EGL` and `GLESv3`; no SDL)
- Modify: `CLAUDE.md`, `docs/port/boot_fixes.md` (any device fix)

- [ ] **Step 1: Build for Android:** `cmake -S port -B build/android ... && cmake --build build/android`.
  Expected: `build/android/rs64` and `build/android/tests/test_gles_draw` link.
- [ ] **Step 2: Push and run on the Thor** (wireless `adb`, `MSYS_NO_PATHCONV=1`, under `/data/local/tmp/rs64`):
  - `test_gles_draw`. Expected: exit 0 (or 77, which means the shell user cannot reach the GPU; then report it).
  - `rs64 --rom rogue_squadron.z64 --save-dir save --exit-at title_screen --screenshot title.png --timeout 120`.
    Expected: exit 0.
- [ ] **Step 3: Pull the PNG** to `build/golden/thor_title_screen.png` and compare it with the desktop reference:
  `compare_png.py build/golden/title_screen.png build/golden/thor_title_screen.png`. Expected: exit 0. A difference
  is a finding to fix test-first, or a ruling if it comes from a driver's rounding.
- [ ] **Step 4: Document** in `CLAUDE.md`'s native build paragraph: the `--headless`, `--window` and `--screenshot`
  flags, `RS64_GFX_STATS`, `golden.py` and the Thor screenshot run.
- [ ] **Step 5: Commit:** "Render the title screen off screen on the AYN Thor".

## Closing checks

- `git diff --stat master -- src include` prints nothing.
- Desktop: `ctest --test-dir build/native` is fully green with the ROM present, and `boot_headless`, `boot_title`,
  `boot_screenshot` and `golden_title` all ran rather than skipped.
- `python3 tools/port/patches.py check` reports every patch applies.
- `git ls-files | grep -i -E '\.png$|golden'` lists no game image.
- Record the milestone in `docs/HISTORY.md` and `docs/ROADMAP.md` (counts of patches and undefined symbols), and
  regenerate `docs/port/undefined_symbols.md`.
