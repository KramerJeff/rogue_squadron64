# Thor port: open guesses

Calls in `decisions.md` that no test or screen has confirmed yet. Each entry says what was guessed, how to confirm
it, and where it will show. The plan's closing checks go through this list: each entry ends confirmed (moved to the
bottom with how), fixed with a test, or carried to the next milestone as known open work. Add an entry whenever a
ruling rests on a guess.

## Renderer (milestone 2c)

| # | Guess (task) | How to confirm | Shows on |
|---|---|---|---|
| 1 | The 0xBD sprite's width and height are full sizes, scaled by the projection's x and y scale; the mode bits (face flags 0x400, 0x800, 0x1000) are ignored (Task 11) | Find a screen that draws sprites; compare their size and orientation with the N64; read what the mode bits select in the game or a reference renderer | Title only if it draws sprites; otherwise the first mission (explosions, lights) |
| 2 | Images the game builds on the CPU at run time (JPEG decoder output, any procedural texture) are in N64 byte order, like loaded assets (Task 10) | Render a decoded JPEG background and check its colours; or check the decoder's store width | The first screen with a JPEG background |
| 3 | Triangle texture coordinates are the game's raw s16 values (uv times 4096) and must be scaled to texels by the G_TEXTURE scale and tile (Task 9); rectangles and sprites already give texels (Task 11) | Textured 3D models on screen line up with their textures | Title logo if it is a mesh; hangar and missions |
| 4 | Quads split as triangles 1-2-3 and 1-3-4 (Task 9) | A non-planar quad shows the same crease as the N64 | Terrain in missions |
| 5 | The display-list chunk layout: header slot first, 0xB5 continues, 0x07 branches (Task 9), derived from the game code because the reference microcode source could not be read | Every frame renders whole; no missing first command | Every screen; boot_title already fails on runaway lists |
| 6 | Lit geometry is reported once and drawn unlit (Task 9) | Lit models look as shaded as on the N64 | Hangar and missions; possibly the title |
| 7 | A tile with mask 0 clamps; format and size pairs outside the plan's list decode as intensity (Task 10) | No texture on screen shows wrong wrapping or grey where colour belongs | Any screen |
| 8 | A fill rectangle outside fill mode, and every texture rectangle, get white vertex colour and rely on the combiner for colour (Task 11) | Text and filled boxes show their real colours once the combiner runs (Task 12) | Title text, menus |
| 9 | A segment address is never itself a segment address (no chained segments) (Task 8) | No "segment" errors in RS64_GFX_STATS output across title, menus and a mission | Stats output |

## Game data and boot (milestone 2c, Tasks 1-7)

| # | Guess (task) | How to confirm | Shows on |
|---|---|---|---|
| 10 | Six full-header image readers outside the title path keep the game's in-place relocation and will fault or read garbage natively: animation_phase_pools, craft_npc_spawning, explosion_effects, resource_tracking, bridge_level_select, hangar_scene (Task 4) | Load the hangar and a mission; convert each reader as it is reached | Hangar, missions |
| 11 | HOB tables nothing converts yet (named entry tables, attach points, collision) are read from a raw copy of the file, and halfword and byte views of faces in the renderer (LitFace.offset, matIdx) still need patches (Task 6) | Missions load and draw the right faces; collision works | Missions |
| 12 | Emitter templates keep the N64 layout with 32-bit addresses and function handles; only fields reached so far are converted (Task 7) | Missions spawn particles without faults | Missions |
| 13 | Audio stubs return "no sound" and the do-nothing helpers steer nothing (Task 2) | Boots still pass when sound lands | Sound milestone |
| 14 | Copy-mode HOB loads no longer share geometry with the original; nothing relies on writes to shared geometry (Task 6) | Copied objects (wingmen, debris) animate and break correctly | Missions |
| 15 | The 1 MiB low block (globals whose address the game keeps in 32 bits) is enough (Task 7) | No "low block full" abort across title, menus and a mission | Any long run |

## Confirmed

None yet.
