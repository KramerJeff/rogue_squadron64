# Thor port milestone 5: the Thor app

Updates milestone 5 of `2026-12-13-ayn-thor-native-port-design.md` ("Runs on the Thor (one screen). The Android app,
controls, rumble, saves.") and its "Android app" section. Designed on 2026-12-17, while milestone 3 was still being
built; it is built after milestones 3 and 4 close.

## Why

The owner wants to pick up the Thor, tap an icon and play Rogue Squadron like a native game: no emulator, no PC, no
command line. Today the arm64 build is a command-line program run over `adb`: it boots to the title screen headless
and writes screenshots, but on Android it has no window, no sound and no controller (SDL is linked only on the
desktop). Milestone 5 is the first time the game draws, plays sound and reads buttons on the device.

## What the owner sees (owner decisions, 2026-12-17)

- **First launch:** the system file picker opens. The owner picks the ROM. The app checks its sha1
  (`ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`) and keeps its own copy in app storage (*my call:* a copy keeps
  working if the original is moved or deleted). A wrong file gets a plain message naming what was expected, then the
  picker again. Cancelling the picker closes the app.
- **Every later launch:** straight into the game. No launcher, menu or settings screen.
- **Closing the lid** (or switching away with Home): the game freezes. Opening it resumes exactly where it was,
  mid-mission included. This is not free: see [Pause and resume](#pause-and-resume).
- **Closing the app** (Back, the recent-apps list, or Android ending it in the background): the next launch starts
  fresh, like switching an N64 off. Progress is whatever the game had saved.
- **Back button:** Android's default; it closes the app (owner decision).
- **Picture:** the game's 4:3 image at full height, centred, with black bars at the sides. Milestone 7 widens it; this
  is only the viewport, so nothing is thrown away.
- **Controls:** the desktop gamepad mapping (milestone 3 owner decisions), since the Thor's built-in controls are a
  standard Android gamepad: left stick flies; A = A; B = B; left trigger = Z; right trigger = R; right stick = C
  buttons; Start = Start; Y not inverted. *My call:* d-pad = N64 d-pad, left shoulder = L. X, Y and right shoulder do
  nothing in the game; Select shows or hides the frame-time display (owner addition, 2026-12-18).
- **Rumble:** on. The Thor's vibration motor stands in for the Rumble Pak.
- **Saves:** the EEPROM file lives in app storage and survives app updates (`adb install -r`). Uninstalling deletes
  it.
- **Crash log** (owner addition, 2026-12-18): every run's messages, and a crash report if it crashes, are kept in app
  storage and read later over `adb`. See [Crash log and frame-time display](#crash-log-and-frame-time-display).
- **Frame-time display** (owner addition, 2026-12-18): Select shows or hides frame rate and frame times in the black
  bar beside the picture.

## Goals, non-goals, anti-goals

- Goal: an APK built from source with one command, installed with `adb`, that does the above on the Thor.
- Non-goals: the bottom screen (milestone 6), widescreen and 60 fps (milestone 7), a settings screen, button
  remapping, touch controls, an app-store release, the Thor Lite (expected to work; not checked).
- Anti-goals: game data in the APK or in git (ROM bytes, assets, screenshots); losing a save to an update; the game
  running on, or sound playing, while the lid is closed; a resumed game that jumps forward by the time it was closed.

## Approaches

1. **SDL2 for Android, built with the SDK's command-line tools as milestone 0's probe was (chosen, 2026-12-17).**
   SDL gives the window, sound, gamepad, rumble and lifecycle events; the desktop already uses SDL2, so most of the
   platform code is shared. SDL's Java side (about ten files) is compiled by our own script. Cost: SDL2's source is
   fetched once (the owner approves the download); at milestone 6 the bottom screen's `Presentation` is added beside
   SDL's activity using the probe's working code.
2. **The same with Gradle and SDL's Android project template.** The documented route. Rejected: Gradle and its plugin
   download themselves, builds are slower, and it is a second build system next to CMake for an app that is nearly
   all C with no Java libraries. Moving later means adding a build file; no code changes.
3. **No SDL on Android: our own activity built on the probe.** Two screens already work there. Rejected: sound,
   input, vibration and lifecycle would be written a second time beside the desktop's SDL layer, against the port
   design's choice of SDL2.

## How it is built

- **SDL2:** the same 2.30 line the desktop uses (WSL has 2.30.0), from SDL's release source archive (zlib licence),
  unpacked into ignored `build/` and built for arm64-v8a with the NDK through its own CMake. Never committed. The
  version and the archive's sha256 are pinned in the build script.
- **Native code:** the game and port code build as `librs64.so` (SDL's `libmain.so` role) in `build/android`,
  exporting only `SDL_main` and the JNI functions the app calls, through a version script. `rs64` today exports no
  symbols because the Adreno shader compiler crashed when they were exported (`port/rs64.map`); the shared library
  keeps that rule for everything else. The command-line `rs64` and the test programs keep building as now.
- **Java side:** SDL's `SDLActivity` and helpers, plus one activity of ours, `rs64.app.GameActivity`, that extends it.
  Package name `rs64.app`, label "Rogue Squadron 64" (*my call*), landscape, full screen, `minSdk` and `targetSdk`
  33, `VIBRATE` permission, no internet permission.
- **Packaging:** a script beside the probe's, `port/android/app/build.ps1`, run on Windows: `aapt2`, `javac`, `d8`,
  adds `lib/arm64-v8a/librs64.so` and `libSDL2.so` (stored uncompressed and page-aligned, `zipalign -P 16`), signs
  with a debug key made in ignored `build/`, and with `-Install` runs `adb install -r` and starts the app. The native
  half builds in WSL first; the script calls it or checks it is current.
- **Icon:** a plain generated icon with no game art (*my call*). Game art in the APK would be distributing Factor 5's
  work.

## The game inside the app's process

Today `rs64` is its own process and leans on that in four places. As `librs64.so` the process belongs to the Android
runtime (ART), so each changes (*my calls*, from the builder check):

- **Fixed arena** (`port/src/rdram.c`: 32 MiB at `0x10000000`, 1 MiB at `0x0F000000`): kept. The first task of the
  plan is an on-device check, before anything else is built: a throwaway APK that loads a library which maps both
  blocks at their addresses inside a real app process and reports the result. ART puts its heap in the low 4 GiB
  (by default from `0x12C00000`, above the arena), so it is expected to fit, but that is a guess until seen. If it
  does not fit, the work stops and comes back to the owner: the fallback (moving the arena, or running the game in a
  separate native process) changes this design.
- **Low-memory guard** (`rs64_guard_low_memory`, which reserves every free range below 4 GiB): off on Android. ART
  needs room below 4 GiB after start-up. It stays on the desktop, where it catches truncated pointers in tests.
- **Image window** (`port/src/gfx/addr.c` uses `__executable_start` / `_end`): on Android it uses the library's own
  bounds, found with `dl_iterate_phdr` (or linker symbols placed in the library), not the runtime's executable.
- **Re-exec when the image aliases the arena** (`execv("/proc/self/exe")`): impossible inside ART. On Android the
  library reports the alias to `GameActivity`, which schedules its own relaunch and ends the process; the next start
  loads the library at a new address. Once only: a second alias in a row shows a plain error ("Couldn't set up the
  game's memory; open the app again") and closes. A mapping failure shows the same message. A unit test covers the
  alias decision on the desktop; the relaunch is checked on the device.

## Starting the game

- `GameActivity` checks for `files/rogue_squadron.z64`. Without it, it opens `ACTION_OPEN_DOCUMENT`, copies the
  chosen file into `files/` through a temporary name, checks the sha1 in Java (`MessageDigest`), and renames it into
  place only when it matches. Only then does SDL start the game.
- It passes `--rom <files>/rogue_squadron.z64 --save-dir <files>/save` through `SDLActivity.getArguments()`.
  `--mission`, `--input`, `--exit-at` and the other test flags stay desktop-only, as milestone 3 decided.
- The game still checks the ROM's sha1 at start (`port/src/os/rom.c`). If that fails (a file changed after the copy),
  the app deletes its copy and shows the picker on the next launch, with the message.

## Pause and resume

Android pauses the app and takes its surface away when the lid closes or the owner switches away. The game's threads,
clock, audio and render thread do not notice by themselves. The port adds one pause and one resume, driven by SDL's
`SDL_APP_WILLENTERBACKGROUND` and `SDL_APP_DIDENTERFOREGROUND`:

- **Pause:** stop the game's threads at a safe point (no thread mid-way through an OS call), wait for the render
  thread to finish its task (`rs64_sp_wait_idle`), pause the audio device, and freeze the game clock: `osGetTime` and
  the VI retrace timer read the monotonic clock minus the total time spent paused.
- **Resume:** recreate the drawing surface, rebuild GL objects if the context was lost, restart audio, unfreeze the
  clock, release the threads. The first frame after resume is a normal frame, not a catch-up.
- **Lost GL context:** Android may destroy the context while paused. The renderer then rebuilds its shaders and
  re-uploads textures from its caches on the next frame. Whether the Thor keeps the context is checked on the device
  and written up as a guess until seen.
- **The lid:** what closing it does to an app on the top screen is not known yet (owner, 2026-12-17: "check it on the
  device first"). The first on-device check therefore also logs, on a lid close and open: the lifecycle events SDL
  delivers (`WILLENTERBACKGROUND` and the others), the Activity's own `onPause` / `onStop` / surface callbacks, and
  the state of both displays (`DisplayManager`). If closing the lid sends the app to the background, that event is
  the pause trigger as above. If it does not (for example, only the top display switches off), the trigger becomes
  the top display turning off, from a `DisplayManager` listener in `GameActivity`, and the plan says so before the
  pause path is built. Either way the game freezes and goes silent while the lid is closed.
- Android may also end the paused app to free memory; that is "closing the app" and starts fresh.
- The desktop gets the same pause and resume, from window minimise and `--pause-at <milestone>+<seconds>` /
  `--resume-after <seconds>` test flags (desktop-only), so it is tested off the device.

## Input and rumble

- Input uses the desktop's SDL game controller path (`port/src/input/input.c`). The Thor's built-in controls need an
  SDL controller mapping if SDL does not already know them; the mapping is found on the device and kept in
  `port/` as SDL's mapping text.
- **Rumble:** `osMotorInit` reports a Rumble Pak in port 0 on Android (desktop keeps "no pak", milestone 3 decision);
  `osMotorStart` / `osMotorStop` turn the vibration on and off. SDL's controller rumble is tried first; if the Thor's
  built-in controller has no vibrator of its own, the app's Java side drives the device's `Vibrator` through a JNI
  call. Which one works is found on the device.
- The Controller Pak stays absent: the slot holds the Rumble Pak, as on a real N64 with one pak, and the game saves to
  the cartridge EEPROM. (*My call*; it changes nothing the owner sees.)

## The first on-device check

The plan's first task, before anything else is built, needs the owner's Thor. A throwaway APK covers the arena
mapping ([above](#the-game-inside-the-apps-process)) and the lid ([Pause and resume](#pause-and-resume)), and its
results go in `docs/port/thor_app.md`. The rest of the plan follows from what it finds.

## Display

- Landscape, full screen, behind no system bars. The 4:3 image is drawn into a centred viewport at full height;
  everything else is black.
- The top screen runs at 120 Hz; the game keeps its own frame timing and presents whole frames at the display's
  rate (*builder's call:* asking Android for 60 Hz through `Surface.setFrameRate` if 120 Hz shows uneven pacing).
- Sound goes through SDL's Android audio (AAudio) at the game's output rate, with the desktop sink's buffering.

## Crash log and frame-time display

Added by the owner on 2026-12-18 from the enhancement list (`docs/port/enhancements.md`). Neither changes the game.
Suspend and resume, the third item picked, was already in this design ([Pause and resume](#pause-and-resume)).

- **Crash log.** On Android, standard error goes nowhere, so the port's crash report (signal, address, pc and a
  backtrace, written by `rs64_install_crash_handler` in `port/src/rdram.c`) is lost today. At start-up on Android,
  before anything else, the port points standard error at `files/logs/last_run.log`, after renaming the previous one
  to `previous_run.log`, so the run that crashed is still there after the owner reopens the app. Every message the
  port already prints there (`unimplemented:`, rejected files, crash reports) is kept with no new code paths. The
  crash report also prints the load address of `librs64.so`, so its frames resolve with
  `addr2line -e build/android/librs64.so <pc - base>`. The owner reads the logs with
  `adb shell run-as rs64.app cat files/logs/previous_run.log` (the debug build is debuggable, so `run-as` works);
  `docs/port/thor_app.md` gives the command. No upload, no screen, no internet permission. *My call:* two files,
  never more, so storage stays bounded.
- **Frame-time display.** Select (unused in the owner's mapping) shows or hides it; on the desktop, F3 does the same
  and `RS64_FRAME_STATS=1` starts with it on. It shows, refreshed once a second: game frames per second, average and
  worst frame time in milliseconds, and how much of the frame the renderer took. It is drawn by the port with its own
  small built-in digit font (no game art), in the black bar to the right of the 4:3 picture, so it never covers the
  game; on a screen with no bar it sits in the top-right corner over the picture. While it is on, the same numbers go
  to the log once a second, so a run can be measured without screenshots. *My call:* it starts off and is not
  remembered between launches, since the app has no settings.

## Testing

The CLAUDE.md test rule applies ("Which native tests to run", owner decision 2026-12-17): every task runs
`ctest --test-dir build/native -L unit -j4` plus the nearest boot or menu test after a small fix, and the full
`ctest --test-dir build/native -j4` plus `cmake --build build/android` before every commit and at the end of every
task. Every plan and agent brief cites it.

- **Desktop tests (CTest):** the pause and resume path (a `boot` test that pauses on the title for several seconds,
  resumes, and checks the game's clock moved by only the time it ran and that audio and frames carry on); the
  rumble mapping (a `unit` test that `osMotorStart` / `osMotorStop` reach the rumble call); the ROM-start arguments
  (a `unit` test of the argument parsing the app relies on); the crash log (a `unit` test that crashes a child
  process and finds the report and the library base in the log, and that a second start keeps exactly the previous
  log); the frame-time display (`unit` tests of the numbers from known frame times and of where the panel sits for
  2400×1080, 1920×1080 and 1080×1080).
- **Build tests:** the APK builds from a clean `build/`; its `lib/arm64-v8a/` holds exactly `librs64.so` and
  `libSDL2.so`; `librs64.so` exports only the allowed symbols (a `unit` test reads its dynamic symbol table); the APK
  contains no ROM bytes (a test searches it for a few known ROM byte runs, skipping without the ROM).
- **On the Thor (the owner, with the steps written in `docs/port/thor_app.md`):** first launch with a wrong file,
  then the right one; title screen with sound; controls from the title to a mission; rumble when hit; close the lid
  mid-mission for a minute and resume; close the app and reopen it (fresh start, save kept); `adb install -r` an
  update (save kept); Select shows and hides the frame-time display; after a run, `previous_run.log` reads back over
  `adb`. Milestone 5 closes when the owner has done all of these.

## Left to the builder

- How the game's threads are stopped at a safe point for pausing (the OS layer's scheduler owns them).
- Whether the native half is built by `build.ps1` through WSL or checked as current.
- The exact SDL 2.30.x release, and its controller mapping for the Thor.
- The icon's look, within "no game art".
- The wording of the wrong-ROM message.
