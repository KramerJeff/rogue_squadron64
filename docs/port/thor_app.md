# Thor app

Milestone 5 of the port (`superpowers/specs/2026-12-17-thor-port-m5-app-design.md`). This file holds what the device
showed.

## The first on-device check

A throwaway app in `port/android/check/` (package `rs64.check`) answers two questions before anything else is built:
does the game's fixed arena (32 MiB at `0x10000000`, 1 MiB at `0x0F000000`) map inside a real app process, and what
does closing the Thor's lid do to an app on the top screen.

`SDL_main` (`jni/check.c`) maps both blocks with `MAP_FIXED_NOREPLACE` and logs `CHECK: arena ok` or
`CHECK: arena fail <errno> block <address>`, then `CHECK: lib at <address> aliases arena yes|no` (the desktop's rule:
the library's address range, cut to 32 bits, overlaps the arena), then every SDL event as `CHECK: event <name>`
until it quits. `CheckActivity` (a subclass of SDL's `SDLActivity`) logs `CHECK: onCreate|onStart|onResume|onPause|
onStop|onDestroy`, `CHECK: surfaceCreated|surfaceDestroyed`, and every display's state as
`CHECK: display <id> state <ON|OFF|DOZE|...>` at start and on each change.

### Build

SDL 2.30.12's source comes from `tools/port/fetch_sdl2.sh` (in WSL; pinned sha256, unpacks into `build/sdl2/`).
Then, from PowerShell:

```
port/android/check/build.ps1
```

It runs `port/android/check/build_native.sh` in WSL (SDL2 with its own CMake into `build/android-sdl2/`, and
`libmain.so`), compiles SDL's Java sources with `CheckActivity`, and packs and signs `build/android-check/check.apk`.
It prints `built ...check.apk`.

### Run (owner)

With the Thor awake, unlocked and connected over `adb`:

```
port/android/check/build.ps1 -Install
```

It installs the APK, clears the log and starts the app. Then:

1. Wait 5 s on the running app.
2. Close the lid; wait 10 s.
3. Open the lid; wait 5 s.
4. Close the app (back, or swipe it away from recents).
5. `adb logcat -d -s CHECK > check.txt`

### Results

Run by the owner on 2026-12-19 over wireless `adb` (the Thor was listed twice, so `ANDROID_SERIAL` picked it).

| Step | `CHECK:` lines |
|---|---|
| start | `onCreate`, displays 0 and 4 `ON`, `onStart`, `onResume`, `surfaceCreated`, `arena ok`, `lib at 0x6d0c409000 aliases arena no`, `SDL_JOYDEVICEADDED`, `SDL_CONTROLLERDEVICEADDED`, window `enter`, `focus_gained`, `resized` |
| lid closed 10 s | `onPause` 0.45 s after the close, `surfaceDestroyed`, window `minimized`, `SDL_APP_WILLENTERBACKGROUND`, `SDL_APP_DIDENTERBACKGROUND`, `onStop`, then displays 4 and 0 `OFF` |
| lid open | displays 0 and 4 back `ON`; the activity stays stopped until the owner had typed the device password on the lock screen, about 7 s later: `onStart`, `onResume`, `surfaceCreated`, `SDL_APP_WILLENTERFOREGROUND`, `SDL_APP_DIDENTERFOREGROUND`, window `restored`, `focus_gained` |
| close app | window `focus_lost`, `onPause`, `surfaceDestroyed`; the log was saved before `onStop` or `onDestroy` arrived |

What it settles:

- The arena maps at its fixed addresses inside an app process, and the library does not alias it: the design stands.
- Closing the lid sends `SDL_APP_WILLENTERBACKGROUND` (with `onPause`, `onStop` and the surface destroyed) before the
  displays report `OFF`, so the pause trigger is SDL's background event; the display listener is not needed.
- Opening the lid does not resume the app on its own: the lock screen comes first, and `SDL_APP_DIDENTERFOREGROUND`
  arrives after unlocking. The surface is destroyed and recreated across the pause.
- The built-in controls arrive as one joystick that SDL also opens as a game controller.

## The game as `librs64.so` (Task 3)

`cmake --build build/android` now also builds `build/android/librs64.so` (the game and the port, exporting only
`SDL_main`) and `build/android/sdl2/libSDL2.so` from `build/sdl2/SDL2-2.30.12`. Nothing runs on the Thor yet: the
library needs Task 5's `GameActivity` and APK. Three device checks wait for it:

- the game starts from the library inside the app (Task 5's first install);
- when the library's image lands on the arena, the app relaunches itself once, and a second time in a row shows
  "Couldn't set up the game's memory; open the app again" (about 1 load in 100; Task 8, guess 96);
- a ROM copy that the game rejects is deleted and the picker comes back on the next launch (Task 5).

## SDL2 source check

`SDL2-2.30.12.tar.gz` (sha256 `ac356ea55e8b9dd0b2d1fa27da40ef7e238267ccf9324704850d5d47375b48ea`) carries a good signature from SDL maintainer Sam Lantinga's key `1528 635D 8053 A57F 77D1 E086 30A5 9377 A776 3BE6` (checked 2026-12-17 with `gpg --verify`, key fetched from keyserver.ubuntu.com into a throwaway keyring).
