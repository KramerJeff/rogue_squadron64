# Thor port milestone 5: the Thor app Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** an APK built from source with one command that, on the Thor, asks for the ROM once, then boots straight into the game with picture, sound, controls, rumble, saves, pause on lid close, a run log kept in app storage, and a frame-time display on Select.

**Architecture:** the game and port code build as `librs64.so`, loaded by SDL2's Android activity through a subclass of ours (`rs64.app.GameActivity`). Pause and resume is built and tested on the desktop first, then wired to Android's lifecycle. The APK is packed by a PowerShell script with the SDK's command-line tools, as milestone 0's probe was; no Gradle.

**Tech Stack:** C (clang, NDK r30, arm64-v8a, API 33), SDL 2.30.x for Android, Java 17 (`javac`, `d8`), `aapt2`, `zipalign`, `apksigner`, CMake and Ninja, CTest.

**Spec:** `docs/superpowers/specs/2026-12-17-thor-port-m5-app-design.md` (owner-approved 2026-12-17). Parent: `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`.

**Execution:** subagent-driven (owner, 2026-12-17): a fresh implementer per task and a reviewer before the next.

**When:** after milestones 3 and 4 close. Task 1 needs the owner's Thor and may run earlier if the owner asks.

## Global Constraints

- Port work never edits `src/` or `include/`; game changes are patches (`python3 -B tools/port/patches.py save build/native/patched <path>` before the next build). The ROM sha1 stays `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`.
- No ROM bytes, extracted assets, screenshots, game art or game audio in git or in the APK. Tests needing the ROM skip (exit 77).
- No code comments. LF line endings. Git runs on Windows, by a Sonnet agent, staged by path; never stash, never force-push; push only when asked.
- Tests (CLAUDE.md "Which native tests to run", owner decision 2026-12-17): after a small fix run `ctest --test-dir build/native -L unit -j4` plus the nearest boot or menu test; run the full `ctest --test-dir build/native -j4` and `cmake --build build/android` before every commit, at the end of every task, and after any change to the OS layer, the renderer, memory or heap code, the audio mixer, the boot path or how tests launch `rs64`. Every new test carries exactly one label (`unit`, `slow`, `boot`, `menus`). A failure seen only under `-j4` is a bug.
- Downloading SDL2's source needs the owner's yes first (file, source, size). It goes in ignored `build/`, with its sha256 pinned in the script.
- Package `rs64.app`, label "Rogue Squadron 64", `minSdkVersion` and `targetSdkVersion` 33, landscape, full screen, `VIBRATE` permission, no internet permission, arm64-v8a only.
- `--mission`, `--input`, `--exit-at`, `--pause-at`, `--resume-after`, `--log-dir` and the other test flags stay desktop-only.
- `librs64.so` exports only `SDL_main` and `Java_rs64_app_*` symbols (the Adreno shader compiler crashed with symbols exported).
- Rulings go in `docs/port/decisions.md` as `- **5 Task N:** <decision> — <why> — cost if wrong: <...>`; guesses in `docs/port/open_guesses.md` under "## Thor app (milestone 5)"; device findings in `docs/port/thor_app.md`.

## Review Focus

1. A ROM file that is truncated, too large, or picked from a cloud provider that streams slowly: the copy must not leave a half-written `rogue_squadron.z64` that a later launch trusts. Test in Task 5.
2. Pausing while a graphics or audio task is in flight, and resuming many times in a row: no deadlock, no lost frame, and the game clock advances only by running time. Test in Task 2.
3. A second controller or a Bluetooth pad connected alongside the Thor's built-in controls: port 0 must stay the built-in controls unless they are absent. Test in Task 4.
4. A game save in progress when the app is closed or killed: the EEPROM file must never be left half-written. Test in Task 2.
5. `adb install -r` over an older build: the save and the ROM copy survive, and a ROM copy from a changed sha1 rule is not trusted blindly. Test in Task 5 and the owner check in Task 8.

---

### Task 1: SDL2 for Android and the first on-device check

**Files:**
- Create: `tools/port/fetch_sdl2.sh` (downloads the pinned SDL 2.30.x release archive into `build/sdl2/`, checks sha256, unpacks)
- Create: `port/android/check/` (throwaway: `AndroidManifest.xml`, `src/rs64/check/CheckActivity.java` extending `org.libsdl.app.SDLActivity`, `jni/check.c`, `build.ps1`)
- Create: `docs/port/thor_app.md`
- Modify: `port/CMakeLists.txt` (an `RS64_SDL2_ANDROID_DIR` option that adds SDL's CMake project for Android builds)

**Interfaces:**
- Produces: `build/android/sdl2/libSDL2.so`; `RS64_SDL2_ANDROID_DIR` CMake option; SDL's Java sources at `build/sdl2/SDL2-2.30.x/android-project/app/src/main/java/org/libsdl/app/`.

- [ ] **Step 1:** Ask the owner to approve the download (file name, URL on libsdl.org or GitHub releases, size). Stop until they say yes.
- [ ] **Step 2:** Write `fetch_sdl2.sh`; run it in WSL. Expected: `build/sdl2/SDL2-2.30.x/` exists and the script prints `sha256 ok`.
- [ ] **Step 3:** Build `libSDL2.so` with the NDK through `RS64_SDL2_ANDROID_DIR`. Expected: `cmake --build build/android` succeeds and `build/android/sdl2/libSDL2.so` is arm64 (`file` says `ARM aarch64`).
- [ ] **Step 4:** Write the check app. `check.c`'s `SDL_main` maps 32 MiB at `0x10000000` and 1 MiB at `0x0F000000` with `MAP_FIXED_NOREPLACE`, logs `CHECK: arena ok|fail <errno>` and `CHECK: lib at <addr> aliases arena yes|no`, then loops on `SDL_PollEvent` logging every event as `CHECK: event <name>`. `CheckActivity` logs `CHECK: onPause|onStop|onResume|surfaceDestroyed|surfaceCreated` and, from a `DisplayManager.DisplayListener`, `CHECK: display <id> state <state>`.
- [ ] **Step 5:** Build and install with `port/android/check/build.ps1 -Install`. Expected: `built ...check.apk`, install `Success`.
- [ ] **Step 6:** Owner runs it on the Thor: start, close the lid for 10 s, open, close the app. Collect `adb logcat -d -s CHECK` and write the results table in `docs/port/thor_app.md`.
- [ ] **Step 7:** Rule on two things in `decisions.md`: the pause trigger (SDL's `SDL_APP_WILLENTERBACKGROUND` if it arrived on lid close, else the top display leaving `STATE_ON`), and the arena (if `arena fail`, stop the plan and report to the owner; the spec's fallback changes the design).
- [ ] **Step 8:** Full suite and Android build per Global Constraints; commit `tools/port/fetch_sdl2.sh`, `port/android/check/`, `port/CMakeLists.txt`, `docs/port/thor_app.md`, `docs/port/decisions.md`.

### Task 2: Pause and resume on the desktop

**Files:**
- Create: `port/src/lifecycle.c`, `port/src/lifecycle.h`
- Modify: `port/src/os/time.c`, `port/src/os/vi.c`, `port/src/os/thread.c`, `port/src/os/eeprom.c`, `port/src/audio/sink.c`, `port/src/audio/sink.h`, `port/src/present.c`, `port/src/present.h`, `port/src/main.c`
- Test: `port/tests/test_lifecycle.c` (unit), `port/tests/test_eeprom_atomic.c` (unit), `port/tests/boot_pause.cmake` (boot)

**Interfaces:**
- Produces (`lifecycle.h`): `void rs64_game_pause(void);` `void rs64_game_resume(void);` `int rs64_game_paused(void);`
- Produces (`os_internal.h`): `void rs64_clock_pause(void);` `void rs64_clock_resume(void);` `long long rs64_clock_paused_ns(void);`
- Produces (`sink.h`): `void rs64_audio_sink_pause(int paused);`
- Produces (`present.h`): `void rs64_present_surface_lost(void);` `void rs64_present_surface_restored(void);`

- [ ] **Step 1:** Write `test_lifecycle.c`: `test_clock_frozen_while_paused` (pause, sleep 200 ms, resume: `osGetTime()` advanced by less than 20 ms worth of counts, 20 ms = 937500 counts); `test_pause_resume_100_times` (100 pause/resume cycles with a game thread blocked in `osRecvMesg` and the VI thread posting retraces: no deadlock within 5 s, retrace count keeps rising after the last resume); `test_pause_waits_for_sp` (a graphics task in flight when `rs64_game_pause` is called: pause returns only after the task's done event).
- [ ] **Step 2:** Run; expected FAIL (undefined `rs64_game_pause`).
- [ ] **Step 3:** Implement. `time.c` subtracts `rs64_clock_paused_ns()` from `now_ns()`; `vi.c`'s retrace loop waits while paused; `thread.c` gives the scheduler a gate that holds every game thread at its next scheduling point; `rs64_game_pause` closes the gate, calls `rs64_sp_wait_idle`, `rs64_audio_sink_pause(1)`, `rs64_clock_pause`; `rs64_game_resume` reverses them in the opposite order.
- [ ] **Step 4:** Run; expected PASS.
- [ ] **Step 5:** Write `test_eeprom_atomic.c`: `test_eeprom_write_is_atomic` (the save file is written to `<path>.tmp` and renamed; a crash simulated between write and rename leaves the old file intact and readable). Run; FAIL; make `eeprom.c` write through a temporary file and `rename`; PASS.
- [ ] **Step 6:** Add desktop flags `--pause-at <milestone>+<seconds>` and `--resume-after <seconds>` to `main.c` (desktop only), and window minimise/restore driving pause/resume. Write `boot_pause.cmake`: boot to `title_screen`, pause 5 s after it, resume after 5 s, exit 10 s later; assert the run's `frames:` count is within 15% of a 10 s unpaused run, and that `osGetTime` printed at exit (add `time: <seconds>` to the exit line) is under 11 s. Run; FAIL first (flags unknown); implement; PASS.
- [ ] **Step 7:** Full suite and Android build; commit; ledger.

### Task 3: The game as `librs64.so`

**Files:**
- Create: `port/src/main_exe.c` (`int main(int argc, char **argv) { return rs64_main(argc, argv); }`), `port/src/android/sdl_main.c`, `port/src/android/jni_bridge.c`, `port/src/android/jni_bridge.h`, `port/librs64.map`
- Modify: `port/src/main.c` (`main` becomes `int rs64_main(int argc, char **argv);`), `port/src/gfx/addr.c`, `port/src/rdram.c`, `port/CMakeLists.txt`
- Test: `port/tests/test_image_bounds.c` (unit), `port/tests/check_lib_exports.cmake` (unit, Android build only, reads `llvm-readelf --dyn-syms`)

**Interfaces:**
- Consumes: `rs64_game_pause`/`rs64_game_resume` (Task 2).
- Produces: `int rs64_main(int argc, char **argv);` `int rs64_image_bounds(uintptr_t *first, uintptr_t *last);` (`addr.c`, the loaded object that contains `rs64_image_bounds` itself, found with `dl_iterate_phdr`); `void rs64_android_request_relaunch(void);` and `void rs64_android_fatal(const char *message);` (`jni_bridge.h`, call `GameActivity.relaunch()` / `GameActivity.fatal(String)`); `int SDL_main(int argc, char **argv);`.

- [ ] **Step 1:** Write `test_image_bounds.c`: `test_bounds_contain_own_code` (the address of `rs64_image_bounds` and of a static variable lie within the bounds); `test_bounds_on_desktop_match_executable` (equal to `__executable_start` / `_end - 1` when built into the executable). Run; FAIL; implement with `dl_iterate_phdr` and switch `addr.c` to it; PASS.
- [ ] **Step 2:** Split `main` into `rs64_main` and `main_exe.c`. Every existing test still passes unchanged (full suite).
- [ ] **Step 3:** On Android: skip `rs64_guard_low_memory`; replace the `execv` re-exec with `rs64_android_request_relaunch()` then return 3; on arena mapping failure call `rs64_android_fatal("Couldn't set up the game's memory; open the app again")`; when `rs64_rom_load` fails call `rs64_android_rom_rejected(err)` (`jni_bridge.h`, calls `GameActivity.romRejected(String)`, which deletes the ROM copy, shows the message and finishes, so the next launch shows the picker). Ruling in `decisions.md` for each.
  Note (3d final review): the `execv("/proc/self/exe")` re-exec (`rs64_gfx_reexec_if_aliased`, `addr.c`) is compiled into the Android build today and would re-run app_process inside the APK. Its try cap lives in `RS64_IMAGE_TRIES`, which a relaunch does not carry, so the Android path needs its own count (app storage or an intent extra) or the relaunch can loop.
- [ ] **Step 4:** Write `check_lib_exports.cmake`: every dynamic symbol `librs64.so` defines is `SDL_main` or starts with `Java_rs64_app_`. Run against a `librs64.so` built without `librs64.map`; expected FAIL. Add `add_library(rs64_lib SHARED ...)` with `OUTPUT_NAME rs64`, `-Wl,--version-script=port/librs64.map`, linked to `libSDL2.so`; PASS.
- [ ] **Step 5:** Full suite and Android build; commit; ledger.

### Task 4: Picture, sound, controls and rumble on Android

**Files:**
- Modify: `port/src/present.c` (SDL window on Android, 4:3 viewport), `port/src/audio/sink.c` (SDL audio on Android), `port/src/input/input.c`, `port/src/input/input.h`, `port/src/os/si.c`, `port/CMakeLists.txt`
- Create: `port/src/input/rumble.c`, `port/src/input/rumble.h`, `port/android/app/gamecontrollerdb.txt` (the Thor's SDL mapping line, only if SDL does not recognise the built-in controls)
- Test: `port/tests/test_input_map.c` (extend), `port/tests/test_viewport.c` (unit), `port/tests/test_rumble.c` (unit), `port/tests/test_input_ports.c` (unit)

**Interfaces:**
- Consumes: `rs64_present_surface_lost/restored`, `rs64_audio_sink_pause` (Task 2).
- Produces: `void rs64_viewport_4_3(int w, int h, int *x, int *y, int *vw, int *vh);` (`present.h`); `void rs64_rumble_set(int on);` and `void (*rs64_rumble_sink)(int on);` (`rumble.h`); `int rs64_input_pick_port0(const int *is_builtin, int count);` (`input.h`).

- [ ] **Step 1:** Extend `test_input_map.c`: `test_dpad_maps_to_n64_dpad` (`RS64_PAD_DPAD_UP` sets `U_JPAD`, likewise down, left, right); `test_lb_maps_to_l` (`RS64_PAD_LB` sets `L_TRIG`); `test_unmapped_buttons_do_nothing` (`RS64_PAD_X | RS64_PAD_Y | RS64_PAD_RB | RS64_PAD_BACK` gives `button == 0`). Run; FAIL; extend `rs64_input_map`; PASS.
- [ ] **Step 2:** Write `test_viewport.c`: 2400×1080 gives x 300, y 0, 1440×1080; 1920×1080 gives x 240, 1440×1080; 1080×1080 gives x 0, y 135, 1080×810. Run; FAIL; implement `rs64_viewport_4_3`; use it in `present.c`; clear the rest to black; PASS.
- [ ] **Step 3:** Write `test_rumble.c`: `test_motor_start_stop_reach_sink` (on a build with `RS64_HAVE_RUMBLE`, `osMotorInit` returns 0, `osMotorStart` calls the sink with 1, `osMotorStop` with 0); `test_desktop_reports_no_pak` (without it, `osMotorInit` returns `PFS_ERR_NOPACK`, the milestone 3 decision). Run; FAIL; implement `rumble.c` and the `si.c` change; PASS. The Android sink tries `SDL_GameControllerRumble` on the port-0 controller and, when that returns -1, calls `GameActivity.vibrate(boolean)` through JNI.
- [ ] **Step 4:** Write `test_input_ports.c`: `test_builtin_controls_win_port0` (built-in at index 1, Bluetooth pad at 0: returns 1); `test_first_pad_when_no_builtin` (returns 0). Run; FAIL; implement, with "built-in" meaning SDL reports the device as not external (`SDL_JoystickGetDeviceInstanceID` plus the Android device's `isExternal()`, passed in through JNI); PASS.
- [ ] **Step 5:** Full suite and Android build; commit; ledger.

### Task 5: The app and its APK

**Files:**
- Create: `port/android/app/AndroidManifest.xml`, `port/android/app/src/rs64/app/GameActivity.java`, `port/android/app/src/rs64/app/RomStore.java`, `port/android/app/res/mipmap-*/ic_launcher.png` (generated by `tools/port/make_icon.py`: a plain shape and the letters "RS", no game art), `port/android/app/build.ps1`, `tools/port/make_icon.py`, `tools/port/test_apk.py`
- Test: `port/android/app/test/RomStoreTest.java` (runs on the desktop JVM with `javac` and `java`; label `unit` through a CTest wrapper `port/tests/rom_store_java.cmake` that skips without a JDK), `tools/port/test_apk.py` (CTest `apk_contents`, label `unit`, skips without a built APK)

**Interfaces:**
- Consumes: `librs64.so` and its JNI names (Task 3), `libSDL2.so` (Task 1), the rumble JNI call (Task 4).
- Produces: `RomStore.State check(File dir)` returning `READY` or `MISSING`; `RomStore.Result install(InputStream in, File dir)` returning `OK` or `WRONG_ROM` with the expected and actual sha1; `GameActivity` methods `relaunch()`, `fatal(String)`, `vibrate(boolean)`, and `getArguments()` returning `{"--rom", <filesDir>/rogue_squadron.z64, "--save-dir", <filesDir>/save}`.

- [ ] **Step 1:** Write `RomStoreTest.java`: `installRightRom` (bytes whose sha1 is replaced by a test hook: file renamed into place, `READY`); `installWrongRom` (`WRONG_ROM`, no `rogue_squadron.z64` and no temporary file left); `installTruncatedStream` (stream throws half-way: nothing left behind, `MISSING`); `checkIgnoresLeftoverTemp` (a stale `rogue_squadron.z64.part` alone gives `MISSING`). Run; FAIL; implement `RomStore` (copy to `.part`, sha1 with `MessageDigest`, `rename` only on match); PASS.
- [ ] **Step 2:** Write `GameActivity`: on create, `RomStore.check`; if `MISSING`, `ACTION_OPEN_DOCUMENT` (`*/*`), `install`, and on `WRONG_ROM` a dialog "That isn't the Rogue Squadron (USA 1.0) ROM. Pick the .z64 file whose SHA-1 is ed42eed1…" then the picker again; cancelling finishes the activity. `relaunch()` schedules a start of itself with `AlarmManager` 500 ms ahead and kills the process; a second relaunch within 10 s calls `fatal` instead. `fatal(String)` shows the message and finishes.
- [ ] **Step 3:** Write `build.ps1`: builds the native half in WSL (`cmake --build build/android`), then `aapt2` (manifest, icon), `javac` (SDL's Java plus ours), `d8`, adds `lib/arm64-v8a/librs64.so` and `libSDL2.so` stored, `zipalign -P 16`, signs with a debug key in `build/rs64_app/`, writes `build/rs64_app/rs64.apk`; `-Install` runs `adb install -r` and starts `rs64.app/.GameActivity`.
- [ ] **Step 4:** Write `test_apk.py`: the APK's `lib/arm64-v8a/` holds exactly `librs64.so` and `libSDL2.so`, both stored uncompressed and 16 KiB-aligned; the manifest has package `rs64.app`, `VIBRATE`, no `INTERNET`; no file in the APK contains any of 8 byte runs of 64 bytes taken from the ROM at fixed offsets (skips without the ROM). Run before `build.ps1` exists; FAIL; then PASS.
- [ ] **Step 5:** Full suite and Android build; commit; ledger.

### Task 6: Lifecycle on Android

**Files:**
- Modify: `port/src/android/sdl_main.c`, `port/src/present.c`, `port/src/gles/*.c` (context rebuild), `port/android/app/src/rs64/app/GameActivity.java` (display listener, only if Task 1 ruled it the trigger)
- Test: `port/tests/test_gles_rebuild.c` (unit, desktop EGL, skips 77 without EGL)

**Interfaces:**
- Consumes: Task 1's ruling on the trigger; `rs64_game_pause/resume`, `rs64_present_surface_lost/restored` (Task 2).
- Produces: `void rs64_gles_context_lost(void);` (`port/src/gles/`), after which the next frame rebuilds shaders and re-uploads every cached texture.

- [ ] **Step 1:** Write `test_gles_rebuild.c`: draw a textured triangle, read back a pixel; call `rs64_gles_context_lost`, destroy and recreate the EGL context, draw again: same pixel. Run; FAIL; implement; PASS.
- [ ] **Step 2:** In `sdl_main.c`, on the Task 1 trigger call `rs64_game_pause` and `rs64_present_surface_lost`; on the return trigger call `rs64_present_surface_restored` (which calls `rs64_gles_context_lost` when `eglGetCurrentContext` no longer matches) then `rs64_game_resume`. Set `SDL_HINT_ANDROID_BLOCK_ON_PAUSE` to "1" and `SDL_HINT_ANDROID_BLOCK_ON_PAUSE_PAUSEAUDIO` to "1".
- [ ] **Step 3:** Full suite and Android build; build the APK; commit; ledger.

### Task 7: Crash log and frame-time display

Added 2026-12-18 by the owner (spec section "Crash log and frame-time display").

**Files:**
- Create: `port/src/run_log.c`, `port/src/run_log.h`, `port/src/frame_stats.c`, `port/src/frame_stats.h`, `port/src/gles/overlay.c`, `port/src/gles/overlay.h` (the built-in digit font as a small bitmap table)
- Modify: `port/src/rdram.c` (the crash report prints the image base from `rs64_image_bounds`), `port/src/main.c`, `port/src/android/sdl_main.c`, `port/src/present.c`, `port/src/input/input.c`, `port/src/input/input.h`
- Test: `port/tests/test_run_log.c` (unit), `port/tests/test_frame_stats.c` (unit), `port/tests/test_overlay_layout.c` (unit), `port/tests/test_input_map.c` (extend)

**Interfaces:**
- Consumes: `rs64_image_bounds` (Task 3), `rs64_viewport_4_3` (Task 4), the input map (Task 4).
- Produces (`run_log.h`): `int rs64_run_log_open(const char *dir);` (renames `last_run.log` to `previous_run.log`, opens a new `last_run.log`, points fd 2 at it; 0 on success). Called first in `SDL_main` with `<filesDir>/logs`; never on the desktop unless `--log-dir <dir>` is given (desktop-only flag, for the tests).
- Produces (`frame_stats.h`): `typedef struct { int fps; double avg_ms; double worst_ms; double render_ms; } Rs64FrameStats;` `void rs64_frame_stats_add(long long frame_ns, long long render_ns);` `int rs64_frame_stats_take(long long now_ns, Rs64FrameStats *out);` (1 once a second with the last second's numbers, else 0).
- Produces (`overlay.h`): `void rs64_overlay_place(int w, int h, int *x, int *y, int *pw, int *ph);` `void rs64_overlay_draw(const Rs64FrameStats *s);` `void rs64_overlay_toggle(void);` `int rs64_overlay_on(void);`
- Produces (`input.h`): `RS64_PAD_BACK` (Select) sets no N64 button and calls `rs64_overlay_toggle` on its press edge.

- [ ] **Step 1:** Write `test_run_log.c`: `test_second_open_keeps_previous` (open twice in a temp dir, writing "one" then "two" to fd 2: `previous_run.log` holds "one", `last_run.log` holds "two", no third file); `test_crash_report_lands_in_log` (fork; the child opens the log, installs the crash handler and raises `SIGSEGV`; the parent finds `crash: signal 11`, a `base 0x` line and at least one backtrace line in `last_run.log`). Run; FAIL; implement `run_log.c` and the base line in `rdram.c`'s handler (async-signal-safe, like the rest of it); PASS.
- [ ] **Step 2:** Write `test_frame_stats.c`: 60 frames of 16.7 ms with render 5 ms in one second give `fps` 60, `avg_ms` 16.7 ±0.1, `worst_ms` 16.7, `render_ms` 5.0; one 50 ms frame among them makes `worst_ms` 50; `take` returns 0 before a second has passed and 1 after. Run; FAIL; implement; PASS.
- [ ] **Step 3:** Write `test_overlay_layout.c`: 2400×1080 puts the panel inside the right bar (x ≥ 1860); 1920×1080 inside the right bar (x ≥ 1680); 1080×1080 (no side bar) in the top-right corner inside the screen. Run; FAIL; implement `rs64_overlay_place`; PASS.
- [ ] **Step 4:** Extend `test_input_map.c`: `test_select_toggles_overlay` (a press edge of `RS64_PAD_BACK` flips `rs64_overlay_on()`, holding it does not flip again, and `button` stays 0). Run; FAIL; implement; PASS. Desktop: F3 toggles, `RS64_FRAME_STATS=1` starts it on.
- [ ] **Step 5:** Wire it: `present.c` feeds `rs64_frame_stats_add` each presented frame, draws `rs64_overlay_draw` after the game image when on, and while on prints `frames: <fps> fps avg <a> ms worst <w> ms render <r> ms` to stderr once a second. Take a desktop `--screenshot` with `RS64_FRAME_STATS=1` on the title, look at it, and check the panel sits beside the picture.
- [ ] **Step 6:** Full suite and Android build; commit; ledger.

### Task 8: The owner's checks on the Thor, and records

**Files:**
- Modify: `docs/port/thor_app.md` (the owner's steps and results), `docs/HISTORY.md`, `docs/ROADMAP.md`, `docs/port/undefined_symbols.md`, `CLAUDE.md` (the "Native build" paragraph gains how to build and install the APK)

- [ ] **Step 1:** Write the owner's steps in `thor_app.md`: install with `port/android/app/build.ps1 -Install`; first launch with a wrong file, then the right ROM; title screen with sound; controls from the title through a mission start, every mapped button once; rumble when hit; lid closed mid-mission for 60 s, opened (same moment, no jump, sound back); Back closes the app, relaunch starts fresh with the save kept; `build.ps1 -Install` again (`adb install -r`), save and ROM kept; Select shows and hides the frame-time display in the right-hand bar, and its numbers are noted; after closing the app, `adb shell run-as rs64.app cat files/logs/previous_run.log` prints that run's log.
- [ ] **Step 2:** The owner runs them; record each result. A failure becomes a fix with a test, as in earlier tasks.
- [ ] **Step 3:** Records: HISTORY section with lessons, ROADMAP line, regenerate `undefined_symbols.md`, the CLAUDE.md paragraph.
- [ ] **Step 4:** Full suite and Android build; commit.
