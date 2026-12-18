# AYN Thor port: planned work and enhancement ideas

Written 2026-12-18. The planned list comes from `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`
and owner decisions this month. The ideas are a brainstorm: none is approved. The port design's non-goals rule out
enhancements beyond widescreen and 60 fps; ideas marked ⚑ need the owner to relax that rule.

## Planned

### Milestones

| Milestone | What | Status |
|---|---|---|
| 3 | Level 0 by hand: live flight, pause, quit, game over, mission complete, extro, results, bridge | In progress (plan 3c, Tasks 1-5 done) |
| 4 | Sound: audio microcode, MusyX synth, GSM speech, SDL output | Mostly done early (plan 2b) |
| 5 | The Thor app, one screen: APK, ROM picker with sha1 check, Thor controls, vibration as the Rumble Pak, saves in app storage | Designed and planned; the device check waits for the owner |
| 6 | Both screens: bottom screen with radar, objectives, shields and lives, secondary weapon and ammo, per the approved mockup; the top screen drops the radar | Designed in the port spec |
| 7 | Widescreen and 60 fps. 60 fps is the riskiest goal and may end as "the original frame rate, steady" | Designed in outline |
| 8 | Play-through: every mission, cutscene and menu checked; renderer gaps fixed | Not started |

### Added during milestone 3

| Item | When | Notes |
|---|---|---|
| Thread hand-off fix | Now | Switches between the game's threads slow sharply when every host core is busy (`title_rate` under load). |
| Fibers thread layer | After milestone 3, before milestone 4 | Run every game thread on one host thread, switched by the port. Removes the load problem and keeps the game deterministic. The old layer stays behind a switch until the new one is trusted. Owner decision 2026-12-18. |
| Parallel drawing and sound mixing | Only if the Thor proves too slow, and after milestone 5 | Run the renderer and mixer on their own host threads, as the N64's RSP and RDP ran beside the CPU. Higher risk: timing races between the game and the renderer. |

## Ideas

### Picture

- ⚑ **3D at the Thor's full resolution** instead of the N64's 320x240. Likely the biggest visible gain for the
  least work, since the renderer is OpenGL ES.
- ⚑ **Anti-aliasing** (MSAA). Cheap on the Thor's GPU.
- **Always use the game's high-resolution mode.** The game has a 640x480 mode for the Expansion Pak; it needs no
  new art.
- ⚑ **Push back the fog.** The fog hides distant terrain and pop-in. Risky: it changes how missions play.
- ⚑ **CRT or scanline filter**, as an option.

### Comfort

- ⚑ **Save states**: quick save and load anywhere. Much easier once fibers put the whole game in one place in
  memory.
- **Suspend and resume.** Close the lid or switch apps and come back mid-mission. Already in milestone 5
  (owner confirmed 2026-12-18).
- ⚑ **Button remapping, stick dead zone and response curve.** Milestone 5 has no settings screen by design.
- **Frame pacing for the Thor's 120 Hz panel**, so motion looks even.

### Bottom screen

- ⚑ **Live medal targets** during a mission: the results screen's "needed for gold" numbers as you fly.
- ⚑ **A whole-level map** beside the close-up radar.

### Sound

- **Cleaner resampling** at the Thor's native output rate.

### Development and safety

- **Crash log in app storage** on the Thor, readable later without the desktop. Added to milestone 5 (Task 7), 2026-12-18.
- **Input recorder**: record a hand-flown run and replay it as a test. The input-script player already exists.
- **Frame-time overlay**, to measure the Thor before deciding on parallel drawing or 60 fps. Added to milestone 5 (Task 7), 2026-12-18.
- **Automatic builds on GitHub** running the tests that need no ROM.

## Recommended first

- Suspend and resume, the crash log and the frame-time overlay: they help milestone 5 directly and change nothing
  about the game.
- Full-resolution 3D, if the owner relaxes the "no enhancements" rule.
