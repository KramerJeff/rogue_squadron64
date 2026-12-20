# 3D at the Thor's full resolution: design

Approved enhancement (owner, 2026-12-19; `docs/port/enhancements.md`). Approach A picked by the owner the same day.

## Intent

Draw the game at the output resolution instead of the N64's 320x240: the Thor's 4:3 picture area (1440x1080 inside
2400x1080), or the desktop window's picture area. Target: the owner's upscaled emulator recording of level 0, "look
like that or better". 2D (menus, HUD, text, fill rectangles, copy-mode blits, the Select overlay) stays correct and
sharp. Screenshots and golden tests keep working against N64-resolution references.

## Goals, non-goals, anti-goals

- Goals: 3D drawn at full resolution on the Thor and the desktop window; 2D crisp with even pixels; window resizes
  follow; a fixed 320x240 path stays available.
- Non-goals: anti-aliasing, the game's 640x480 mode, a longer draw distance, texture filtering changes for 3D, the
  in-game settings panel itself (next task).
- Anti-goals: any golden moving by default; uneven 4/5-pixel-wide text; decals flickering at distance; any edit to
  `src/` or `include/`.

## Approaches

- **A (picked): one render target at the picture's exact size.** 3D and 2D are drawn into it in the game's own
  order, as now; `draw.c` already maps the game's 320x240 coordinates to target pixels. The window shows it 1:1.
- B: 3D at full size, 2D at 320x240, combined. Rejected: the game interleaves 2D and 3D in one frame (radar,
  cockpit), and the 2D would stay blocky.
- C: the largest whole multiple of 320x240 (1280x960 on the Thor), smoothed up to the screen. Rejected: the whole
  picture comes out slightly soft.

## Design

1. **Render size.** A pure function picks the target size: with `--render-size <w>x<h>` that size; otherwise in a
   window the 4:3 picture area of the drawable (`rs64_viewport_4_3`), never below 320x240; offscreen (screenshots
   without `--window`, so every golden) 320x240.
2. **Target follows the window.** The present thread checks the size before each draw and rebuilds the colour and
   depth buffers when it changes (`rs64_gles_target_init`). `window_present` blits 1:1 into the picture area.
   Screenshots read the target at its current size (`rs64_gles_size`), not the start size.
3. **`--render-size <w>x<h>`** on the desktop and the Thor command line. The Thor screenshot check in `CLAUDE.md` and
   `docs/port/thor_app.md` gains `--render-size 320x240`; a desktop offscreen run can use `--render-size 1440x1080`
   to see the Thor's picture without a window. The Thor app passes nothing, so it always draws at full size.
   The choice can also change while the game runs (`rs64_present_set_render_size`, with 0x0 meaning "follow the
   window"), so a later in-game settings panel (owner request, 2026-12-19; its own task after this one) only has to
   call it.
4. **Decals.** The polygon offset's slope factor is scaled by target height / 240, so a decal keeps the N64-size
   margin over its surface at any resolution. At 320x240 it is -1 as now.
5. **Even, sharp 2D.** For screen-space draws with point filtering, when the target is larger than the game's frame,
   the fragment shader samples the texture bilinearly at a coordinate snapped to the texel centre except within one
   output pixel of a texel edge (`floor(p) + 0.5 + clamp((fract(p) - 0.5) / fwidth(p), -0.5, 0.5)`, with
   `textureSize` for the size). Texels at 4.5x then look equally wide, edges stay one pixel soft at most. At 1:1 the
   shader path is off, so the 320x240 output is unchanged bit for bit.
6. **Scissor.** Both edges are rounded the same way after scaling, so neighbouring scissored areas meet with no gap
   or overlap at any scale; at 320x240 the result equals today's.

## Tests (TDD)

- Unit: the render-size rule (Thor drawable, desktop window, odd sizes, the flag, offscreen); the decal factor; the
  scissor edges at 1x and 4.5x.
- GL (skip 77 without EGL), in `test_gles_draw`: a fill rectangle and a 3D triangle drawn at 1440x1080 cover the
  scaled area of their 320x240 draw; a point-sampled 2-texel texrect at 4.5x has two equal halves with at most a
  one-pixel blend; the 320x240 output of the existing draws is unchanged.
- `test_present`: the target is rebuilt when the requested size changes, and a screenshot has the target's size.
- Boot: `boot_title` and every golden pass unchanged (they run offscreen at 320x240). A desktop screenshot of level 0
  at `--render-size 1440x1080` is checked by eye; the owner then compares a Thor recording with their emulator
  video.

## Left to the builder

File layout for the size rule (likely `viewport.c`), the uniform names, and how the present thread learns the
drawable size on Android.
