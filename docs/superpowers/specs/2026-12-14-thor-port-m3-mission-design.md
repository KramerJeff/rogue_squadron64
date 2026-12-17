# Thor port milestone 3: a mission on the desktop

Updates milestone 3 of `2026-12-13-ayn-thor-native-port-design.md` ("Plays a mission on the desktop. All hand-written
assembly ported, with differential tests. Every asset format the missions use loads.") with what the 2026-12-14
research found. The owner's decisions (2026-12-14) are in the next section; the *owner* marks below are settled there.

## Owner decisions (2026-12-14)

- Done means the owner flies Ambush at Mos Eisley (level 0) by hand from a fresh save to the results screen and back
  to the menu. The attract demo and a scripted menu run are CTests on the way, not the finish line.
- Default controls, gamepad first: left stick flies, A fires lasers, B fires the secondary weapon, the triggers are
  Z and R, the right stick gives the C buttons, Start is Start, Y not inverted. Keyboard: arrows fly, X and C fire,
  A and S are Z and R, I/J/K/L the C buttons, Enter is Start. The owner may change them later.
- `--mission` and `--input` are in desktop builds only, never in the Android app.
- Tests may start from a save the test builds at run time in ignored `build/`, with levels unlocked, to skip the
  intro and cutscenes; one slower test still runs from a fresh save. No save data is committed.
- Tests run by the rule in CLAUDE.md's "Native build" paragraph ("Which native tests to run"): the quick check after a small fix, the full suite and Android build before every
  commit and at the end of every task.
- Rumble waits for milestone 5 (the Thor): `osMotorInit` keeps reporting no pak on the desktop (port's call).

## Intent

Get from the title screen to a running mission on the desktop: input from a keyboard or gamepad, the menus up to the
hangar, the mission overlay, every asset a mission loads and the renderer features a 3D level needs. Done means the
player can fly Ambush at Mos Eisley (level 0) from a fresh save to the results screen and back to the menu, and a
headless test can drive the same path.

## What the research found

- **Input.** All controller reads go through `siServiceThread` (`src/main/controller_si_polling.c:224-245`), which
  calls `osContStartReadData` / `osContGetReadData` once per SI wake, and `copyPolledControllerPads` (`:262`), which
  copies port 0-3 into `gPolledControllerPads`. `controller_input.c:22-40` turns them into edge presses, the stick
  past 0.53 into four extra bits (`:44-84`). `port/src/os/si.c:37-46` returns no buttons and says no Rumble Pak or
  Controller Pak. Buttons count only with `errno == 1`; `noControllerAtBoot` is latched after 8 idle frames
  (`game_settings_save.c:153`), so a scripted pad must look connected from boot (it does today).
- **The path to level 0** (fresh save; "A" is A or START, every press needs a released frame before it): legal screen
  (no input) and logo cutscene (unskippable until unlock bit 0, `cutscene_player.c:542`); title, A after its 1 s fade
  (`menu_screens.c:1020`); account select, A on the empty slot; name entry, A three times for "AAA" once the wheel is
  still (`:1577-1592`), then A on YES; bridge, A then A (`bridge_level_select.c:632-671`), level 0 is the only one
  unlocked (`game_settings_save.c:480`); hangar, A after a 3 s fly-in (`hangar_scene.c:1112`); the intro crawl and the
  level cutscene play through on a fresh save (`intro_crawl.c:366`, `cutscene_player.c:531`); the mission has no
  press-to-start (`mission_flow.c:264`). Presses during fades are lost.
- **The attract demo** needs no input at all: 23.3 s idle on the title (`menu_screens.c:1003-1009`) runs level 0 with
  recorded pad input from `demo/c1_l1_DEM` (8-byte entries, `include/demo.h`), injected after
  `copyPolledControllerPads` with the recorded frame time (`input_and_demo_playback.c:100-120`,
  `mission_flow.c:299-301`), so it is deterministic. It is the cheapest first mission.
- **Experiment** (throwaway: a copy of `si.c` in the scratchpad that presses A once a second from 40 s, linked from
  `build/native` objects; `port/` and `src/` untouched). The title came up at about 60 s; the first A after it
  crashed in `updateScreenWipeMesh` (`menu_screens.c:3651` via `startScreenWipe:6792`, `runMainMenu:1300`): the wipe
  object is a raw `0x137C`-byte blob with pointers stored at N64 offsets (`allocScreenWipeMesh`, `:3588`), already on
  the "not yet checked" list in `docs/port/boot_fixes.md`. The demo path goes through the same wipe. A second run
  with no presses sat on the title for 240 s without starting the demo: once the title is up the game sends about
  one graphics task every two seconds (30 a second during the intro), with `--headless` as well as off screen, so
  the cause is not the GLES backend. Nobody had watched the title past its first frame; this comes first.
- **Overlays.** All three are linked in. `loadOverlay` skips `processOverlayDmaStruct`
  (`port/patches/src/main/overlay_loading.c.patch`), `addOverlayGapToHeap` sets no gap heap
  (`scene_bss_clear.c.patch`), and the linker symbols are zero stand-ins (`port/src/data_symbols.tsv:16-43`). On the
  N64 every real switch reloads the overlay's data and clears its bss; natively each overlay keeps its last state.
  The first run loads menu, cinematic, menu, cinematic, mission (`main_game_loop.c:80-179`); after the mission it
  goes cinematic (extro) and menu (results, `:194-206`), so the menu's initialised data is reused stale for the
  first time there. Native `.data`: menu 5.6 KB, mission 10.3 KB, cinematic 4.8 KB (uninitialised globals are
  common symbols).
- **The five hand-written routines** (stubs from `tools/port/gen_stubs.py` exit with `unimplemented: <name>`):
  - `__udivdi3` (`asm/main/080E0.s:13`, 12 instructions): only `computeElapsedMillis` calls it
    (`vi_mode_timing.c:30`), and nothing calls that.
  - `floatToInt` (`080E0.s:30`, `trunc.w.s`): rumble patterns, `controller_si_polling.c:74`.
  - `decrypt_ns_hmt` (`asm/main/6B8B0_hasm.s:227`, 16 instructions, byte XOR with a rotating key): the Naboo
    Starfighter cheat craft (`mesh_objects.c:170`, `craft_npc_spawning.c:608`, whose `:609-612` then read
    big-endian words natively).
  - `evalCubicSplineAtTime` (`asm/main/192E0.s:650`, 139 instructions, toggles the FPU FR bit, compares floats as
    integers): the hangar camera (`hangar_scene.c:1062-1204`) and `model_projection_helpers.c:38,192`. Reached
    before any mission on the menu path.
  - `transformAndEmitFaceVertices` (`192E0.s:114`, 346 instructions plus three register-sharing helpers):
    CPU lighting of lit meshes into the 0x02 colour block, a 1024-entry cache at fixed addresses, light nodes read
    at N64 offsets, rounding by `cvt.w.s` (`display_list_builder.c:1494,1562`).
  N64Recomp's test runtime (`port/tests/recomp_runtime.c:25,96`) does not model the FR bit; the GSM interpreter
  (`port/tests/difftest_gsm.c:69-215`) is integer-only.
- **Assets.** A mission loads the weapons HOB, the level HMP and `_TEX`, the DAT, `ref_TM`, the opkg and item HOBs,
  troop animation frames, the craft HOB and HMT, the HUD images, speech, the level song and the sky HOBs
  (`mission_flow.c:123`, `terrain_grid_raster.c:1359`). Converters exist for HOB, HMT, HMP, `_TEX`, DAT, images,
  animations, cutscenes, sound and text (`port/src/assets/`). Two patterns: rebuild a file into native layout after
  load (HOB, HMT, images, animations, HMP header) or swap in place and keep N64 layout, patching read sites (DAT,
  cuts, text, sound, `_TEX`). Open: DAT item bodies are swapped as whole words, so their halfword and byte fields
  read the wrong part; HOB attach-point and collision tables are a raw copy; `weapon_info`, `part_pal`, `smkexp_PAL`
  and the shield palette are loaded with no swap; speech has no patch; `voice_pool.c:133,337,532` test
  `0x80000000`. All six full-header image readers of open guess 10 are already patched (the list is stale).
- **Renderer.** The title never sent 0x05, Factor 5's triangle generator, which `renderFlatMeshFaceGroup` emits
  (`display_list_builder.c:2438-2600`). Fog is set by move-word indices 8 and 0xA (`:3785-3786`), which
  `moveword` ignores (`port/src/gfx/interp.c:53-58`), so shade alpha never carries fog. The game sets and clears
  `G_CULL_BACK` (`:1419-1421`) where guess 19 draws both faces. Lighting is done on the CPU by
  `transformAndEmitFaceVertices`, so the microcode needs no lights. `applyMeshDLPatches` builds
  `(w & 0xFFFFFF) | 0x80000000` addresses (`:529`) and will fault. No `0xB3` is built anywhere in `src/`.
- **Views of big-endian words in mission code**, none patched: `((u8 *)&craft->playerIndex)[3]`
  (`player_craft_physics.c:185,191,205,1171,2038,2044`), DAT payload bytes (`npc_wingman.c:821,1014-1022`),
  `(*(u32 *)&m->b10 & 0xFFFFFF) == 0x20202` (`display_list_builder.c:2494`), N64 offsets into native structs
  (`player_craft_physics.c:1159,1437`, `npc_static_structure.c:84`). 14 real pointers go through `s32` in the 13
  unpatched mission files (`dat_event_triggers.c:143-148`, `npc_ground_transport.c:766`...).

## Approaches

**Driving a mission in tests.**
1. Scripted input only, from the title through the menus (`--input file`). Tests the real path, but each run is about
   four minutes (60 s boot, crawl, cutscene) and every menu bug blocks every mission bug.
2. The attract demo first, then scripted input. The demo needs no input code and is deterministic, so it can carry a
   golden image of a mission frame; scripted input then covers the menus.
3. A developer flag `--mission <level> --craft <id>` that patches `mainGameLoop` to go straight to `initMission`, as
   the game's own cheat path does for level 0x14 (`main_game_loop.c:146-161`). Fastest loop for all levels, but the
   menus and their hand-off state are skipped.
Recommendation: all three, in order 2, 1, 3; 3 is a test aid, gated so a player never sees it (*owner*: whether it
may ship in the release binary).

**Scripted input timing.**
1. Presses keyed to VI ticks. Simple, but menu load times differ between machines and the Thor.
2. Presses keyed to milestones (`wait hangar`, then `press A`), with VI-tick delays after each. Recommended: add
   patch milestones per screen like `title_screen` (account, name entry, bridge, hangar, mission start, mission
   frame N, results) and hold each press 3 polls and release 3.

**Overlay state.**
1. Leave it and audit each menu static the game changes. Cheap now, fails silently later.
2. Put each overlay's data and bss in its own sections (a forced-include `#pragma clang section` for overlay sources
   plus `-fno-common`), snapshot the data at start, and on each real `loadOverlay` switch restore it and zero the
   bss, as the N64 DMA does. Recommended: same behaviour as the N64 with no per-file work.
3. Per-file reset functions. Most work, easy to miss one.

**`transformAndEmitFaceVertices`.**
1. C written on native structs, difftested through an adapter that builds the same random scene in N64 layout for
   N64Recomp and in native layout for the C. Recommended.
2. Ship N64Recomp output. Rejected: code translated from the ROM.

## Design

- **Input** (`port/src/input/`): SDL gamepad and keyboard map to one `OSContPad`, read by `osContGetReadData`; the
  stick is scaled to the N64's range (about ±80) with a dead zone. `--input file` replaces the live pad with a
  script: lines of `wait <milestone>`, `idle <ticks>`, `press <buttons> [ticks]`, `stick <x> <y> <ticks>`. Rumble waits
  for milestone 5.
- **Menus:** patch the raw-blob views met on the way (screen wipe, account carousel, name wheel, bridge, hangar),
  each with a static-assert test like the earlier views; `evalCubicSplineAtTime` in C.
- **Overlays:** sections, snapshot and restore as above; a CTest boots to the bridge, enters a mission and back,
  and checks a menu static the menu changes is back at its initial value.
- **Hand-written routines:** `floatToInt`, `__udivdi3`, `decrypt_ns_hmt` and `evalCubicSplineAtTime` as C with
  N64Recomp difftests; the test runtime gains the FR bit (odd single registers). `transformAndEmitFaceVertices`
  and `normalizeVec3InPlace` as C on native structs with the adapter test. `undefined_symbols.md` reaches zero
  hand-written entries.
- **Assets:** convert what the research lists as open (DAT body fields by item type, HOB attach and collision
  tables, `weapon_info`, palettes, speech, the `koelsch` header), each with a synthetic-data test, following the
  rebuild pattern where a file holds offsets and the swap pattern otherwise.
- **Renderer:** 0x05 in `port/src/gfx/geometry.c` with unit tests built from `renderFlatMeshFaceGroup`'s encoder;
  fog from move-words 8 and 0xA into per-vertex shade alpha; back-face culling from the geometry mode;
  `applyMeshDLPatches` patched to arena addresses. Each change settles or adds an `open_guesses.md` entry.
- **Tests:** `boot_demo` (title idle to a demo mission frame, golden image), `boot_mission` (scripted input to
  mission start), `mission_roundtrip` (quit from the pause menu back to the bridge).

## Plans inside milestone 3

- **3a, input and menus:** the title frame rate, SDL input, `--input` scripts and screen milestones, the menu views
  up to the hangar, `evalCubicSplineAtTime`, overlay snapshots. Done: a script reaches the hangar's launch.
- **3b, the demo mission draws:** the attract demo to a stable mission frame: mission assets, 0x05, fog, culling,
  `transformAndEmitFaceVertices`, `applyMeshDLPatches`. Done: `boot_demo` golden image, checked against a capture.
- **3c, level 0 by hand:** live play to the results screen and back to the bridge; pause menu, `floatToInt`, the extro cutscene, mission views met while flying (craft, wingmen, DAT items).
- **3d, every level loads:** `--mission` sweep of all levels to their first frame, `decrypt_ns_hmt`, `__udivdi3`,
  the remaining asset conversions. Done: no hand-written symbol undefined.

## Risks

- Byte and halfword views of big-endian words fail silently (the audio milestone's last bug). Run the view test the
  2b fix used on every mission file before playing, not after.
- DAT item bodies swapped as whole words; every halfword or byte field read from them is wrong until converted.
- Pointers held in `s32` survive only while their target is in the arena; heap growth in missions may exceed the
  32 MiB arena or the 1 MiB low block (guess 15).
- Overlay restores can clobber state main code still points at; the N64 has the same rule, so it would show a real
  dependency, not a port bug.
- A run to a mission takes minutes; audio tasks slower than about 16 ms still deadlock the retrace wait.

## Goals, non-goals, anti-goals

- Goal: level 0 playable on the desktop from a fresh save and back to the menu; the demo and scripted paths as
  CTests; every hand-written routine C with a difftest; every level loads to its first frame with `--mission`.
- Non-goal: playing every mission to the end (milestone 8), the Thor app and its controls (milestone 5), the
  second screen, widescreen, 60 fps, Controller Pak saves.
- Anti-goal: a scripted path that hides menu bugs by poking game state; asset fixes without a test on synthetic
  data; judging a mission frame without a real N64 capture.

## Left to the builder

The script syntax details, the milestone names, the order of fixes (found by running the demo, then the menu path),
the stick scaling curve, and which open guesses each fix settles.
