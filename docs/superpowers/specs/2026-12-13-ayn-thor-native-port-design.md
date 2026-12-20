# AYN Thor native port: design

Written 2026-12-13.

## Why

The decomp is complete: every game function is C that matches the ROM. The owner wants to play Rogue Squadron
natively on an AYN Thor, built from this C rather than run in an emulator, and to give the Thor's second screen a
real job.

The AYN Thor is an Android 13 handheld with two touch OLED screens: a 6" 1080×1920 120 Hz top screen and a
3.92" 1080×1240 60 Hz bottom screen. It ships with a Snapdragon 8 Gen 2 (Adreno 740); the Thor Lite has a
Snapdragon 865 (Adreno 650). Both are 64-bit ARM.

## Goals

- The full game (menus, hangar, cutscenes, every mission) plays natively on the Thor.
- **Top screen:** the game, without the radar, in widescreen at 60 fps (widescreen and 60 fps are late milestones;
  4:3 at the game's own frame rate comes first).
- **Bottom screen:** the radar, the mission objectives, the player's shields and lives, and the secondary weapon
  and its ammo. It shows only what the game itself shows; it has no touch controls. The approved mockup is in
  [Second screen](#second-screen).
- The Thor's built-in controls work as the N64 controller; its vibration motor stands in for the Rumble Pak.
- Saves (EEPROM and Controller Pak) persist in app storage.
- The player supplies their own ROM on first launch. The app ships no game data.
- A desktop build (Linux and Windows) runs the same code, with the bottom screen as a second window. It is the
  development and test target.

## Non-goals

- Enhancements beyond widescreen and 60 fps: no high-resolution textures, mods, new content, online play.
- iOS, consoles, other Android handhelds. A single-screen Android device may work (radar drawn back on the top
  screen), but nobody tests it.
- A Vulkan renderer. OpenGL ES 3 covers both Thor models.
- Static recompilation (N64Recomp + RT64): it would not use the decomp, and RT64 does not run on Android.

## Anti-goals

- **Breaking the matching build.** `make` must still produce `build/tyler.z64` with sha1
  `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, and `tools/check_all.sh` must report 0 failing. Port work does not
  edit `src/` or `include/` at all.
- **Distributing Nintendo's or Factor 5's work.** Others will build and install the port (owner decision,
  2026-12-13). No ROM bytes, extracted assets or code translated from the ROM's microcode go in git, in a build's
  output or in the APK. The ROM is needed only at run time, never to compile. Whether prebuilt APKs are published
  is decided later; since they hold no game data, nothing in this design rules it out.
- **Copying code with an unclear licence.** Code taken from other projects must carry a licence that allows it.
- **Emulating the CPU or the RSP.** Game code and the audio engine run as native ARM64 C.

## Constraints

- Repo rules (`CLAUDE.md`): work on a branch, test-driven development, no code comments, git done by a Sonnet
  agent.
- Port-only code lives in a new `port/` tree. **The decomp's files are never edited for the port** (owner
  decision, 2026-12-13, revised the same day): `src/` and `include/` stay exactly as the matching decomp has them.
  The native build copies them into its build directory, applies the patch files in `port/patches/` (one per
  changed file, mirroring its path) and compiles the copy. Every native change to game code, from a pointer cast to
  a rewritten function, is a patch; byte swapping, the libultra replacement, the renderer and the second screen are
  new files under `port/`. A test fails when a patch no longer applies, so a decomp change that touches a patched
  file is noticed at once. Because the matching build never sees the patches, port work needs no ROM check.
- The repo has no `LICENSE` file. The owner should pick one before others build the port; `port/` code follows it.
- 49 game files define inline-assembly helpers (`sqrtfAsm`, `sqrtfAsmMovable`, `fabsfAsm`). Their patches replace
  each local definition with an include of a port header that uses compiler builtins.
- The game assumes 32-bit pointers and big-endian data; the Thor is 64-bit little-endian and runs only 64-bit apps
  (owner, 2026-12-13), so the port is a 64-bit build. Game code casts between pointers and 32-bit integers at about
  865 places in 95 files (371 integer to pointer, 494 pointer to integer, counted with clang on 2026-12-13), stores
  pointers in `u32`/`s32` fields, uses byte offsets and allocation sizes that assume 4-byte pointers, builds display
  lists with raw 32-bit address words, and tests or builds N64 addresses (`0x80xxxxxx`, physical addresses for the
  RDP). Asset loaders write 32-bit pointers into loaded files (`loadAndRelocateAsset`, `docs/hob_files`). All of
  this is fixed in patches, one subsystem at a time, as each milestone reaches it.
- The game uses a small part of libultra: threads and message queues, PI DMA, the VI, the RSP task calls, the
  controller, Rumble Pak, EEPROM and Controller Pak calls, timers, and `guPerspective` / `guScale` / `guMtxCatL`
  (about 55 functions in all).
- The three overlays share one address range on the N64. Natively they are all linked into one binary.

## Approaches

**A. libultraship.** The C++ library behind several community PC ports: a finished F3DEX renderer (Vulkan, GLES),
controller configuration, a settings menu, mod support. Its asset pipeline is built around its own archive format,
which this port does not want, since it reads the user's ROM, and it has no notion of a second screen, so its
window and renderer code would need patches.

**B. Our own thin layer plus a small standalone F3DEX renderer, on SDL2 and OpenGL ES (chosen).** A C platform
layer and libultra replacement written for this game, and a C display-list renderer of our own. Every line is ours, the second screen is a second surface the renderer draws into, and
the port stays plain C like the rest of the repo. The cost is writing the libultra replacements, input mapping and
settings ourselves, and finishing whatever F3DEX features the renderer lacks.

**C. Static recompilation (N64Recomp + RT64).** Dropped: it would not use the decomp, and RT64 does not run on
Android.

The owner picked **B** on 2026-12-13, because the second screen is the point of the port and B builds it in from
the start.

## Design

### Build

- A CMake build for the native target, separate from the `Makefile`. It copies `src/` and `include/` into its
  build directory, applies `port/patches/`, and compiles every game C file of that copy plus `port/` with clang
  and `-DTARGET_NATIVE`, for desktop and for the Android NDK (arm64-v8a).
- The matching build is untouched and never sees a patch. A decomp change to a patched file is checked by the
  patch test; the decomp's own checks (`make`, the sha1, `tools/check_all.sh`) are unchanged.

### Platform layer and libultra replacement (`port/`)

- **Threads and message queues.** N64 threads run one at a time, by priority, on one core, and the game depends on
  that. *Builder's call, suggested:* each game thread is a host thread, and one global lock lets only the
  highest-priority runnable thread run, handing over at `osRecvMesg` / `osYieldThread` and at interrupt-style
  events (VI retrace, RSP task done, timer), which the platform layer posts as messages at the right rate.
- **ROM and DMA.** The user's ROM is read into memory at startup and verified by sha1. `osPiStartDma` copies from
  it. The overlay loader's DMA becomes a no-op, since all overlays are linked in.
- **VI.** `osViSwapBuffer` presents the frame the renderer drew; VI mode calls set the output size.
- **Controller and Rumble Pak.** SDL game controller input mapped to the N64 controller; rumble through SDL
  (Android vibrator).
- **EEPROM and Controller Pak.** Backed by files in the app's storage.
- **Time.** `osGetTime` and timers from the host monotonic clock at the N64 count rate.

### Pointers and endianness

- **Byte order.** Big-endian asset data is swapped when loaded, per format, using the format notes in `docs/`.
  *Builder's call:* where the swap tables live and how they are tested.
- **Pointers in game code.** Patches change integer types that hold pointers to `uintptr_t`, pointer casts to
  `(uintptr_t)`, and byte offsets and sizes that assume 4-byte pointers to `offsetof` / `sizeof`. N64 addresses
  the game computes (`osMemSize | 0x80000000`, `(w & 0xFFFFFF) | 0x80000000`, KSEG0 tests) are patched to use a
  port-owned memory arena that stands in for the N64's RDRAM.
- **Pointers in assets.** Each asset format is unpacked by port code into native structs with full-width
  pointers, laid out as the patched game C expects them. The port's loaders replace the game's relocation step
  (`loadAndRelocateAsset` and the per-format fixups) in the native build.
- **Display lists.** The native build uses a wide `Gfx` with pointer-sized address words, as the Mario 64 PC port
  does, through a port `PR/gbi.h`. The places that write raw words or assume an 8-byte `Gfx` (the static combine
  mode table, inline data after a command, chunk links, the mesh patch list) are patched.

### Graphics

- The game builds F3DEX display lists (`gspF3DEXMainText`, `display_list_builder.c`) and hands them to the RSP
  through `osSpTaskStartGo` (`video_scheduler.c`). Natively, `osSpTaskStartGo` on a graphics task runs the
  renderer over the list.
- Renderer: our own C F3DEX renderer with an OpenGL ES 3 backend through SDL2. *My call:* libultraship's Fast3D
  renderer (MIT licence, C++) is the reference and may be ported into C with its licence notice kept. The Super
  Mario 64 PC port's renderer is not copied: its licence is unclear. It has to cover the combiner modes, texture formats and render modes this game
  uses; missing features are found by playing through the game.

### Audio

- The game's MusyX code builds command lists for Factor 5's own RSP audio microcode (`aspMain`, `main/8F970`).
- Because others will build the port, that microcode is **reimplemented by hand in C** (high-level emulation):
  a C function per audio command, producing the same samples. Nothing is translated from the ROM's microcode.
  The GameCube MusyX decompilation, which does this mixing on the CPU, is the main guide; reading the microcode's
  disassembly from the developer's own ROM is the other.
- **Testing:** *my call:* a local-only test runs the original microcode in an RSP emulator (for example
  N64Recomp's RSP recompiler or an open-source low-level RSP core) on recorded audio command lists, and compares
  its output buffers with the C version's. The test needs the developer's ROM, skips when it is absent, and its
  generated code and recordings never leave the developer's machine.
- Each audio task runs the C version; its output buffer goes to SDL audio, as `osAiSetNextBuffer` would send it to
  the N64's audio DAC.
- This is the largest research task in the port.

### The hand-written assembly

- About 100 functions in seven blocks have no C (`docs/hand_written_asm/hand_written_asm.md`): renderer vertex and
  matrix math (`192E0`), the MusyX synth core (`8F970`, `94A80`), the GSM speech decoder (`9E3D0`), the TMEM
  swizzle (`25480`), collider tests and HMT decryption (`6B8B0_hasm`), and `__udivdi3` / `floatToInt` (`080E0`).
- Each gets a non-matching C version, compiled only in the native build. The GameCube MusyX decompilation guides
  the synth.
- **Testing:** *my call:* differential tests on the desktop that run the original MIPS function in a CPU emulator
  library (Unicorn) and the new C function on the same inputs, and compare the outputs. This is the test-first
  harness for these rewrites. The original code comes from the developer's own build (`build/tyler.elf`) at test
  time; the tests skip without it, and Unicorn is a test-only dependency that never ships.

### Second screen

![Bottom screen mockup, 1240×1080](mockups/bottom-screen.png)

The mockup above (owner-approved, 2026-12-13) is pixel for pixel at the bottom screen's size, held sideways:
1240 wide by 1080 tall. [`mockups/bottom-screen.html`](mockups/bottom-screen.html) is its source. Its icons are
hand-drawn in the game's style; the objective text is a placeholder.

- **What it shows**, and only what the original game shows during a mission:
  - **Radar**, left, 800 px across: the game's map window (32 terrain tiles centred on the craft) in its 12-step
    grey palette at alpha 210 (`gRadarPaletteNormal`, `radar_display.c`), blips in the palette's pure red, green
    and blue, the view cone, the orange (`#FF8F20`) bezel, and the player arrow at the centre. No range readout
    and no colour key: the game has neither.
  - **Objectives**, top right: the current mission's objectives (`missionObjectiveTextIds`, `objective_tracking.c`)
    with done and open boxes, and counts such as "2 of 5" where the level script tracks one.
  - **Shields and lives**, lower right: the craft outline coloured by health, upper and lower halves blended
    through the game's table (`advancedShieldColors`: green `#4FD926`, yellow `#FFFF00`, orange `#FF8000`, red
    `#EA0000`; blue `#505AFE` with advanced shields), with the lives count beside it as the game draws it.
  - **Secondary weapon**, lower right: the weapon icon inside its ring (one to three rings by weapon level), the
    ring coloured from `secondaryWeaponRingColors`, and the ammo count.
- **Not shown:** wingmen (they appear in many missions but almost never affect objectives), pause or target
  buttons (the Thor has a Start button, and the game picks targets itself).
- **Type and colour:** text in heavy condensed capitals with italic headings, close to the game's `italic35` and
  `subtitle` fonts (the mockup uses Archivo; the port may use the game's own fonts instead). Menu gold `#E1AF00`,
  done items `#A07D00`, numbers in white, on true black for the OLED panel.
- **How it is drawn:** during a mission, port code builds a second display list for the bottom screen by calling
  the game's own drawing functions (the radar drawn into its own viewport, the objectives and status as text and
  sprites), and the top screen's HUD skips the radar. The renderer draws that list into a second surface. Any hook
  this needs in game code is a patch.
- **Outside missions** (menus, hangar, cutscenes) the bottom screen shows a simple static panel. *Builder's call.*
- **Android:** the Thor shows the bottom screen as a second display. A Java `Presentation` on that display holds a
  `SurfaceView`; native code gets its own EGL surface on it, sharing the GL context with the top screen. On the
  desktop the bottom screen is a second SDL window.

### Widescreen and 60 fps (late milestones)

- **Widescreen:** a wider projection aspect in the native build, with HUD elements anchored to the screen edges.
- **60 fps:** the game's simulation is tied to its frame timing. Whether 60 fps comes from running the game loop
  faster or from interpolating between frames is decided after measuring how the game uses its frame time. This is
  the riskiest goal and may end as "the original frame rate, steady".

### Android app

- A minimal SDL2 Android app (arm64-v8a, Android 13 target). On first launch it asks for the ROM through the
  system file picker, checks the sha1, and copies it to app storage.
- Built from source and installed with `adb`. No app-store release.

## Milestones

0. **Second-screen check on the Thor.** *My call:* before the rest of the second-screen design is built on it, a
   tiny test app confirms that Android shows the bottom screen as its own display a `Presentation` can target,
   that one GL context can draw to both surfaces, and how the 120 Hz and 60 Hz panels pace. If the firmware shows
   one combined surface instead, the bottom screen becomes a second viewport of one tall surface.
1. **It compiles natively.** CMake builds every game file plus stub `port/` code on the desktop. Inline-asm
   helpers have C versions. The matching build still matches.
2. **Boots to the title screen on the desktop.** libultra replacement, ROM DMA, renderer, byte swapping and
   pointer handling for the assets the title screen needs. No audio.
3. **Plays a mission on the desktop.** All hand-written assembly ported, with differential tests. Every asset
   format the missions use loads.
4. **Sound.** The audio microcode reimplemented in C, the MusyX synth in C, GSM speech, SDL audio output.
5. **Runs on the Thor (one screen).** The Android app, controls, rumble, saves.
6. **Both screens.** The bottom-screen display list and the second surface, matching the mockup.
7. **Widescreen and 60 fps.**
8. **Play-through.** Every mission, cutscene and menu checked; renderer gaps fixed.

## Testing

- Test-first throughout. Unit tests (desktop, run by CTest) for the libultra replacement (message-queue ordering,
  thread priority handoff, timers), byte swapping and asset loading per format, and the differential tests for
  the assembly rewrites.
- Renderer: golden-image tests of single display lists captured from the running game, compared within a
  tolerance.
- Patches: a test applies every patch to a fresh copy and fails when one does not apply cleanly.
- Which tests run when (owner decision, 2026-12-17): the rule in CLAUDE.md's "Native build" paragraph ("Which native tests to run"). Every milestone plan's Global Constraints cite it.
- The decomp's `src/` and `include/` are not changed by port work; a branch that changes them anyway runs the full
  matching build, the sha1 and `tools/check_all.sh`.

## Left to the builder

- The exact `port/` layout, CMake structure and how the native build selects its headers.
- How threads are scheduled (the lock-and-handoff approach is a suggestion).
- Byte-swap table format and the shape of each native asset loader.
- Overlay data that the N64 re-initialises by DMA on each overlay load, and code that reads the framebuffer on the
  CPU (`image_downscale.c`).
- What the bottom screen shows outside missions, and small layout adjustments the real data needs (long objective
  text, missions with no secondary weapon).
- The order of renderer features, found by playing.
