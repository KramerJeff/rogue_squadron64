# Thor port: open guesses

Calls in `decisions.md` that no test or screen has confirmed yet. Each entry says what was guessed, how to confirm
it, and where it will show. The plan's closing checks go through this list: each entry ends confirmed (moved to the
bottom with how), fixed with a test, or carried to the next milestone as known open work. Add an entry whenever a
ruling rests on a guess.

## Renderer (milestone 2c)

Milestone 2c closed on 2026-12-14 with every entry below carried to the next milestones: the title screen cannot
show any of them. Guess 25 (the TM mark) is carried by owner decision.

| # | Guess (task) | How to confirm | Shows on |
|---|---|---|---|
| 1 | The 0xBD sprite's width and height are full sizes, scaled by the projection's x and y scale; the mode bits (face flags 0x400, 0x800, 0x1000) are ignored (Task 11) | Find a screen that draws sprites; compare their size and orientation with the N64; read what the mode bits select in the game or a reference renderer | Title only if it draws sprites; otherwise the first mission (explosions, lights) |
| 2 | Images the game builds on the CPU at run time are in N64 byte order, like loaded assets (Task 10). Task 15 disproved it on the title: the JPEG decoder (`jfifReadTile`), the 16-bit texel converter (`parseImageFile` case 2) and the palette packer (`packTlutEntriesRgba5551`) all write 16-bit values with plain stores, and patches now put them in N64 order. Other CPU-built textures (procedural textures, fonts, anything stored as u16 or u32) are unchecked | For each new screen, look for stray colours in palettes or 16-bit textures; find the code that built them and check its store width | Menus, hangar, missions |
| 3 | Triangle texture coordinates are the game's raw s16 values (uv times 4096) and must be scaled to texels by the G_TEXTURE scale and tile (Task 9); rectangles and sprites already give texels (Task 11). Task 14 found the scale: 0x0382 sets it to (size - 1) << 9, which maps uv 0..1 to texels 0..size-1 | Textured 3D models on screen line up with their textures | Title logo if it is a mesh; hangar and missions |
| 4 | Quads split as triangles 1-2-3 and 1-3-4 (Task 9) | A non-planar quad shows the same crease as the N64 | Terrain in missions |
| 5 | The display-list chunk layout: header slot first, 0xB5 continues, 0x07 branches (Task 9), derived from the game code because the reference microcode source could not be read | Every frame renders whole; no missing first command | Every screen; boot_title already fails on runaway lists |
| 6 | Lit geometry is reported once and drawn unlit (Task 9) | Lit models look as shaded as on the N64 | Hangar and missions; possibly the title |
| 7 | A tile with mask 0 clamps; format and size pairs outside the plan's list decode as intensity (Task 10) | No texture on screen shows wrong wrapping or grey where colour belongs | Any screen |
| 9 | A segment address is never itself a segment address (no chained segments) (Task 8) | No "segment" errors in RS64_GFX_STATS output across title, menus and a mission | Stats output |
| 16 | The combiner: noise is 0.5, both LOD fractions are the primitive LOD fraction, key and convert inputs are 0, and the second cycle's TEXEL0/TEXEL1 swap is not modelled (Task 12) | Compare surfaces that use 2-cycle combiners or noise (static, fades) with the N64 | Title fades; missions |
| 17 | The blender: only memory times 1-alpha (blend) and memory times 1 (additive) are told apart, from the second-cycle fields and FORCE_BL; fog mixes toward the fog colour by shade alpha (Task 12) | Translucent and additive effects and distance fog match the N64 | Title if it fades or glows; missions |
| 18 | Alpha compare: threshold discards alpha 0 and alpha below the blend alpha; dither discards below 0.5 (Task 12) | Cut-out textures (trees, text) have the N64's edges | Title text, missions |
| 19 | No face culling; screen-space draws never depth-test; decal depth uses a polygon offset of -1 (Task 12) | No back faces show through models; decals sit on surfaces | Hangar, missions |
| 20 | Every frame is drawn into the one screen target; no frame renders into an off-screen image the game later reads as a texture (Task 13) | Check whether any task's colour image is neither front nor back buffer (RS64_GFX_STATS could print it) | Title if it uses a render-to-texture effect; missions |
| 21 | Closing the window exits cleanly (Task 13); only opening it and running to the title was tried | Close the window by hand under WSLg | Desktop window |
| 22 | 0xBE ORs its new bits after the mask and does not mask them (Task 14) | Render modes of materials match the N64 (depth, translucency) | Title; missions |
| 24 | The screen keeps alpha 1 and draws never write alpha (Task 15), because the N64 screen shows no alpha and no blender mode seen so far reads memory alpha | A blender mode that reads memory alpha or coverage shows wrong edges | Missions |
| 25 | The title's TM mark shows only its left edge next to the right crest; the N64 shows the whole mark there (Task 15). Owner decision 2026-12-14: fix later, not in this milestone. Text width, the 0xBD sprite size (guess 1) or draw order may be off | Compare the trademark marks with a real N64 capture | Title |
| 26 | START is orange and OPTIONS yellow on the title; a real capture shows both yellow, taken as the selection highlight caught at another point of its pulse (Task 15) | Compare a few frames with a real capture, or read the menu highlight code | Title |
| 27 | Texture sampling at texel boundaries is left to the GPU; the RDP steps texture coordinates in fixed point, so stretched textures may pick the neighbouring texel in single columns on some GPUs (Task 16, seen as 1.2% streaks on the Thor) | Compare a stretched texture with a real N64 capture pixel by pixel | Title photo, any scaled image |
| 28 | The frame height is the last scissor's (Task 11). The game draws the title in 340 rows of a 640x480 buffer, other frames in 480 or 224 rows, and a camera scissor that ends the frame smaller would stretch the whole frame (final review). The real height is the VI mode's (`yScale`, `vStart` with the top and bottom borders) | Present from the VI mode the game sets and compare a mission frame and a cutscene with real captures | Missions, cutscenes |
| 23 | Commands that the title boot never reaches (0x05 triangle generator, 0xB3, any other Factor 5 opcode) are unhandled and will show as `handled no` | Boot to the hangar and a mission with RS64_GFX_STATS=1 | Hangar, missions |

## Game data and boot (milestone 2c, Tasks 1-7)

| # | Guess (task) | How to confirm | Shows on |
|---|---|---|---|
| 10 | Six full-header image readers outside the title path keep the game's in-place relocation and will fault or read garbage natively: animation_phase_pools, craft_npc_spawning, explosion_effects, resource_tracking, bridge_level_select, hangar_scene (Task 4) | Load the hangar and a mission; convert each reader as it is reached | Hangar, missions |
| 11 | HOB tables nothing converts yet (named entry tables, attach points, collision) are read from a raw copy of the file, and halfword and byte views of faces in the renderer (LitFace.offset, matIdx) still need patches (Task 6) | Missions load and draw the right faces; collision works | Missions |
| 12 | Emitter templates keep the N64 layout with 32-bit addresses and function handles; only fields reached so far are converted (Task 7) | Missions spawn particles without faults | Missions |
| 13 | Audio stubs return "no sound" and the do-nothing helpers steer nothing (Task 2) | Boots still pass when sound lands | Sound milestone |
| 14 | Copy-mode HOB loads no longer share geometry with the original; nothing relies on writes to shared geometry (Task 6) | Copied objects (wingmen, debris) animate and break correctly | Missions |
| 15 | The 1 MiB low block (globals whose address the game keeps in 32 bits) is enough (Task 7) | No "low block full" abort across title, menus and a mission | Any long run |

## Audio (milestone 2b)

| # | Guess (task) | How to confirm | Shows on |
|---|---|---|---|
| 29 | The FPU stays in round-to-nearest while the synth runs, so `cvt.w.s` in the volume and pan maths rounds to nearest even (Task 4) | Search the game and libultra for writes to the FPU control register (`ctc1 $31`) | Voice volumes, one step at most |
| 30 | No caller passes a pan or span above 0x7FFFFF (other than 0x800000 for centre), a pitch-table index above 127 or a zero mix rate; the C clamps where the original would read outside its tables (Task 4) | Log the inputs while missions play | Panning, pitch slides |
| 31 | The song pattern table has one entry per pattern number the tracks use, and an ADSR curve is the only curve read as halfwords; neither is stated in the files (Task 5) | Play every song and every sound effect and compare with a real N64 | Music, sound effects |
| 32 | The echo settings the game passes to `setEchoConfig` hold only byte and halfword fields, so the native struct has the N64 offsets the setup reads (Task 6) | Play a level with echo and compare with a real N64 | Echo |
| 36 | The intro waits for its sounds, so a headless boot to the title of about 60 s matches the N64's timing (Task 7) | Time the boot to the title on a real N64 | Boot length, CTest run time |
| 37 | Real hardware keeps DMEM between tasks, but the replay and the C mixer start each task from zeros plus the 0x320-byte table; a voice whose read position runs past its data reads leftover DMEM on hardware and zeros (or this task's data) here (Task 9) | Play a sound at an extreme pitch with a short loop on a real N64 and compare | Only voices with broken loop data |
| 39 | Echo tap counts above 8 never happen (the setup caps them); the C mixer clamps to 8 and reports, where the original would take delays and levels from the DMEM after the 0x48-byte state (Task 9) | Log `setEchoConfig` tap counts while missions play | Echo |

## Menus (milestone 3a)

| # | Guess (task) | How to confirm | Shows on |
|---|---|---|---|
| 41 | SDL's game-controller calls are safe from the SI thread while the window thread pumps events, and `SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER)` on the main thread after the window thread started video is fine (3a Task 2) | Plug a pad in and out many times during a windowed run, on Linux and later the Thor | Crashes or a pad that stops reading |
| 43 | The title runs at 30 frames a second on the N64, as natively once `minRetraces` is 1 (the game takes two retraces a frame on its own); the menu table's `u18` byte is that `minRetraces` (3a Task 1) | Count title frames in a real N64 capture | Title animation speed, `title_rate` |
| 44 | The game leaves the FCSR in round-to-nearest with denormals not flushed while it lights faces, so `lrintf` and host IEEE arithmetic give the N64's colour bytes (3a Task 5b) | Compare a lit menu mesh (the name wheel, the medals) pixel by pixel with a real N64 capture | Colour bytes off by one on lit meshes |
| 45 | No one needs saves moved between a real cartridge and the port; the native EEPROM image keeps the game's words in host order (3a Task 5) | Ask the owner before adding save import or export | A cartridge save that will not load natively |
| 46 | The red channel of specular lit faces really is the blue specular term on the N64 (my reading of `192E0.s:114`, which N64Recomp agrees with) (3a Task 5b) | A real N64 capture of a specular lit mesh (the hangar craft or the bridge) | Red tint wrong on shiny faces |
| 47 | A point light whose distance equals its range exactly still lights the vertex (`<=`, as read from the assembly); the difftest never hits equality (3a Task 5b) | Read the branch again or add a difftest case with distance == range | One-pixel lighting edges |
| 48 | The name-entry letter ring sits above the account photo, the near letters lit blue and the far letters showing their black backs, as the native screenshot now draws it; whether the near letters read upright could not be told from the screenshot (3a Task 8) | A real N64 capture of name entry | Letter wheel |
| 49 | Culling on clip-space (x, y, w) without clipping first is safe for triangles that cross the camera plane (one or two vertices with w < 0); the microcode's own order of culling and clipping was not read (3a Task 8) | A real N64 capture of a scene where a culled mesh passes through the camera (the hangar fly-in, a cockpit view) | Triangles that vanish or appear near the camera |
| 50 | The hangar X-wing really is seen from below against the roof grid once the camera settles; natively it draws flat white with no texture, which is probably wrong (3a Task 8) | A real N64 capture of the hangar at the craft select | Hangar craft |
| 51 | No game thread writes the display lists, matrices, vertices or textures of a graphics task while the render thread is drawing it, because the game double-buffers them for the real RDP and waits for the DP event before reusing a buffer (3a Task 3c) | Run the menus and a mission under load and watch for flicker or torn geometry; a thread sanitizer run of `rs64` would name the racing stores | Flicker, torn or garbage geometry, rare crashes in `port/src/gfx/` |
| 52 | Everything the game changes in an overlay lives in that overlay's C files, so their data and bss sections are the whole overlay state; data still in `port/src/data_symbols.tsv` stand-ins (menu strings) and `const` data are never written, so they need no restore (3a Task 8) | A switch that misbehaves while its first run worked; scan the overlay's remaining `data_symbols.tsv` entries for writes | Results screen after the first mission (menu reused after the extro), and the next intro cutscene |
| 53 | No main code reads `gSceneViewSlots[0].camera` while the menu runs after a cutscene, so the stale pointer at `gCutsceneCamera` is harmless, as on the N64 where it pointed into the menu overlay (3a Task 8) | Watch the audio listener and `craft_npc_spawning.c:387` reads after a cutscene, before the hangar or mission sets the slot | Menu after the intro or extro |

## Confirmed

| # | Guess (task) | Confirmed by |
|---|---|---|
| 8 | A fill rectangle outside fill mode, and every texture rectangle, get white vertex colour and rely on the combiner for colour (Task 11) | Task 15: START (orange) and OPTIONS (yellow) on the title show their real colours through the combiner |
| 33 | The 0x298-byte render state the RSP side keeps between tasks is all halfwords, so the capture swaps it as 16-bit words (Task 7) | Task 9: the microcode reads the render state only as halfwords (channel products, and the DC offsets as separate high and low halves); the C mixer matches the replay byte for byte on all captures |
| 34 | A render record's word at 0x40 is a `u32` address exactly when its byte 0x3C is non-zero (ADPCM), and two `u16` lengths otherwise (PCM) (Task 7) | Task 9: the microcode itself picks `lw 0x40` when byte 0x3C is non-zero and `lhu 0x40` / `lhu 0x42` otherwise |
| 35 | The echo buffer holds 16-bit samples written by the RSP side (Task 7) | Task 9: the echo code reads and writes the ring with 16-bit sample loads and stores |
| 38 | The voices whose source A is at 0x0 (+0x50) or 0x1FFF8 (+0x58), sent every task during the intro, probably come from `fillSampleStreamRange` finding three pieces: its `frame` array keeps pointers, lengths and offsets two words apart, so a third piece overwrites the first piece's length. On the N64 those voices read low RDRAM (game code); the C mixer reports them and keeps them silent (Task 9) | Disproved in the Task 11 fix: those voices were never given a sample. Five voice views in `musyx_synth.c` read the voice slot as byte 0x67 of the big-endian `id` word, which natively is the top byte of the macro id (0 here), so every `mcmdStartSample` set up voice 0 while the attack started the right voice with no sample (address 0, length 0). With the views patched, a fresh boot sends no record from low memory and the mixer reports nothing; `fillSampleStreamRange` never needed a third piece |
| 42 | A press held 3 SI polls (3 VI retraces, about 50 ms) is long enough for every menu once the game runs at its normal rate, since the game reads the pad once per game frame (3a Task 3) | Replaced in 3a Task 3b: unloaded, the title read a 3-poll press in exactly one frame, so a slower frame could lose it; a press now lasts until the game has read it N times (`test_input_script`). The `menus_account` timeout under load turned out to be a different stall (decisions.md, 3a Task 3b) |
| 40 | The title music sounds as on the N64 (Task 11) | The owner compared the native boot-to-title recording, after the voice-slot fix, with a real N64 recording by ear on 2026-12-14: it sounds right |
