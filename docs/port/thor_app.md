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

| Step | `CHECK:` lines |
|---|---|
| start | |
| lid closed 10 s | |
| lid open | |
| close app | |

## SDL2 source check

`SDL2-2.30.12.tar.gz` (sha256 `ac356ea55e8b9dd0b2d1fa27da40ef7e238267ccf9324704850d5d47375b48ea`) carries a good signature from SDL maintainer Sam Lantinga's key `1528 635D 8053 A57F 77D1 E086 30A5 9377 A776 3BE6` (checked 2026-12-17 with `gpg --verify`, key fetched from keyserver.ubuntu.com into a throwaway keyring).
