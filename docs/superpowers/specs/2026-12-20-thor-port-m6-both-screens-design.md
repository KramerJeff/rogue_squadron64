# Thor port milestone 6: both screens

Updates milestone 6 of `2026-12-13-ayn-thor-native-port-design.md` ("Both screens. The bottom-screen display list
and the second surface, matching the mockup.") and its "Second screen" section. Designed on 2026-12-20, after
milestones 3, 4 and 5 (but for milestone 5 Task 8's tabled owner checks).

## Why

The second screen is the point of the port (the port design's approach B, picked 2026-12-13). The AYN Thor has a
3.92" 1240x1080 bottom screen; the N64 game crowds its radar and status into the corners of a 320x240 picture.
Moving them to the bottom screen clears the top screen for flying and makes the radar large enough to read.

## What the owner sees

- **During a mission, the bottom screen** shows the approved mockup
  (`docs/superpowers/specs/mockups/bottom-screen.png`, 1240x1080, held sideways): the radar on the left, the
  objectives top right, the shields outline with lives and the secondary weapon with its ammo lower right. The port
  design's "Second screen" section fixes what each shows and its colours; this design does not repeat it, except
  where the owner changed it on 2026-12-20:
  - **No objective counts and no status words** (owner): objectives show their text and a done or open box only, as
    the game's pause menu does; the mockup's "2 OF 5" and "3 OF 4 LEFT" are dropped, because nothing in the game
    links a counter to an objective line. Shields show by colour only; the mockup's "DAMAGED" is dropped, because the
    game has no health bands. Per-level counts are a possible later enhancement.
  - **The radar looks like the mockup** (owner): the game's own map, blips and view cone drawn with sharp square
    tiles, inside a round window with the orange notched bezel, not the N64's soft octagon and small ring sprite.
- **The top screen** loses the radar, the shields indicator, the lives count and the secondary weapon's icon and
  ammo (owner decision, 2026-12-20: all four move to the bottom). It keeps the crosshairs, targeting and lock
  markers, messages, subtitles and anything else the game draws.
- **Outside missions** (title, menus, hangar, briefing, cutscenes, results, pause screen excepted): the bottom screen
  shows a dark panel with the game's own logo art (*my call*, proposed 2026-12-20, not objected to). During the
  pause menu in a mission the bottom screen keeps showing the mission panel, frozen.
- **Text** uses the game's own fonts (`italic35`, `subtitle`) scaled up, not Archivo (*my call*, proposed
  2026-12-20, not objected to): nothing is added to the app, and it matches the game's look.
- **Sleep:** both screens sleep and wake together (owner, 2026-12-17: "Both screens sleep"). Closing the lid pauses
  as milestone 5 Task 6 does, and both surfaces come back on resume.
- **Desktop:** the bottom screen opens as a second window, 620x540 by default (half size, resizable, keeping
  1240:1080). `--one-screen` keeps today's behaviour (*my call*: the old layout stays testable and usable).

## Goals, non-goals, anti-goals

- Goal: the mockup, drawn live from the running game, on the Thor's bottom screen and in a desktop window, with the
  four items gone from the top screen.
- Non-goals: a setting to choose which screen each item is on (an enhancement, owner request 2026-12-20, listed in
  `docs/port/enhancements.md`; this design must not make it hard: see [Placement](#placement)); touch input on the
  bottom screen; wingmen, pause or target buttons (port design); widescreen and 60 fps (milestone 7); the 120 Hz
  panel modes.
- Anti-goals: anything shown that the game does not track (no invented range readout, colour key or counts); an item
  that disappears from the top before the bottom screen can show it (on a device or window without a bottom screen
  the top HUD stays as on the N64); a bottom screen that slows the top below 30 fps; game data in git or the APK.

## Constraints

- Port work never edits `src/` or `include/`; game hooks are patches (`port/patches/`). The matching build is
  untouched.
- The milestone 0 probe (`docs/port/thor_display_probe.md`): the bottom screen is display 4, "Screen-2",
  1240x1080 at 60 Hz, rotation 1; a `Presentation` shows on it; one GLES 3 context drew to both screens; touches
  reach it.
- The app is SDL2-based (milestone 5); SDL owns the top window and its EGL surface and context.
- The test rule in CLAUDE.md ("Which native tests to run"): agents run the unit tests, the tests nearest their change
  and the Android build; the orchestrator runs the full suite once per commit.
- Guesses go in `docs/port/open_guesses.md`, rulings in `docs/port/decisions.md`.

## Approaches

1. **The game draws the bottom screen through its own drawing code into a second display list (chosen; the port
   design's "How it is drawn", 2026-12-13).** A patch hook, called where the HUD draws each mission frame, builds a
   second list: the radar drawn by `radar_display.c`'s own functions into a viewport the size of the bottom screen,
   and the objectives, shields, lives and weapon as the game's own text and sprites. The renderer (`port/src/gfx/`)
   runs that list into a second target. The radar, colours, fonts and blips are the game's own by construction.
   Cost: the game's HUD code assumes one 320x240 screen; the hook must give it a second frame buffer, viewport and
   scissor, and the renderer must keep the two lists' state apart.
2. **Port code draws the bottom screen in GL from game state.** Read the radar texture, blip list, objectives and
   health from game memory and draw them with port-side GL. Rejected: a second drawing of the radar and fonts that
   must be kept matching the game's by hand, which is what approach B was picked to avoid.
3. **Draw the HUD once, cut it out of the top picture and paste it on the bottom.** Rejected: a 320x240 radar
   stretched to 800 px is blurry, and the objectives are not on the top screen to cut out.

## Design

### Placement

Each of the five items (radar, objectives, shields with lives, secondary weapon with ammo, and the outside-missions
panel) has a placement: top (as on the N64), bottom, or both. This milestone hard-codes radar, shields, lives and
weapon to bottom whenever a bottom screen exists, and to top otherwise; objectives exist only on the bottom. The
placement is one table in port code read by both the top HUD patch and the bottom list builder, so the settings
enhancement only has to fill that table. The table follows the bottom surface live (*my call*, builder check
2026-12-20): every frame, an item placed bottom falls back to top while no bottom surface can be drawn (display
removed, `Presentation` dismissed), so nothing vanishes from both screens. During a lid close both surfaces are gone
and nothing is drawn, so the fallback does not apply there.

### The bottom display list

- **When:** once per mission frame, at the point the game builds its HUD, so the bottom screen updates at the
  game's frame rate (30 fps) and shows the same frame as the top.
- **Radar:** the game's own radar routines (`renderRadarMinimap`, `renderRadarSweep`, `placeRadarDots`,
  `updateRadarMapTexCoords`) drawn into an 800x800 viewport centred at (440, 540). The renderer samples the radar's
  map texture with nearest filtering on the bottom list (the game's draws are otherwise bilinear, decision 3b Task
  6e), the map is clipped to a circle, and port code draws the orange notched bezel and replaces the game's
  `ov/ov_rdir` ring, as in the mockup (owner, 2026-12-20). Where a routine hard-codes a screen position or size, a patch makes it read the viewport. In the cockpit
  view the cockpit model's own radar panel (`hasCockpitRadarPanel`) is part of the cockpit and stays on the top
  screen (*my call*: it is scenery, not HUD).
- **Objectives:** `missionObjectiveTextIds[gCurrentLevel]` text through `getGameOrFrontText`, with the hidden and
  done state as the pause menu's objective page uses them (`drawPauseMenu`, `hud_and_pause_menu.c`); no counts
  (owner, 2026-12-20).
- **Shields and lives:** the craft outline coloured as `updateHudHealthIndicator` colours the top HUD's indicator,
  through `advancedShieldColors`. The lives count shows all the time, from `gMissionState.numLives` (*my call*,
  builder check 2026-12-20: the approved mockup shows it always; on the N64 it fades in for a few seconds after the
  mission starts or a life is lost, and hides in the cockpit view).
- **Secondary weapon:** the icon, rings and ammo from the HUD state `setHudSecondaryWeaponInfo` fills
  (`secondaryWeapon`, `secondaryWeaponCount`, `secondaryWeaponIsAdvanced`; 0xFF ammo means unlimited and shows no
  number).
- The mockup's lines, boxes and headings are drawn by the list builder as fill rectangles and text; the radar's
  round window and bezel are port geometry. Headings
  ("OBJECTIVES", "SHIELDS", "LIVES") are fixed English text, as the game is English only; the secondary weapon's
  name comes from the game's own text tables where it is there, and is otherwise fixed English (*my call*).

### The top screen

A patch on each of the four top HUD items skips its drawing when its placement is bottom. Nothing else on the top
changes; the frame-time panel stays in the right-hand bar.

### Renderer

The renderer runs the bottom list into its own render target at 1240x1080 (scaled for the desktop window), with its
own copy of the render state the RSP keeps between tasks, so the two lists never see each other's state. The top
picture's size rules (full resolution, `--render-size`) do not apply to it.

### Android

A `Presentation` on the bottom display holds a `SurfaceView`, as the milestone 0 probe did. Native code gets an EGL
window surface on it and draws with SDL's GL context (shared display, same context, made current on each surface in
turn by the present thread). The Presentation is created after SDL's window and torn down with the activity. It
follows milestone 5 Task 6's handshake: losing either surface stops drawing to it; the bottom surface coming back
re-creates its EGL surface. If no second display exists (the Thor Lite, an external monitor setup), there is no
bottom screen and the top HUD stays as on the N64.

### Desktop

A second SDL window shares the top window's GL context. Closing either window quits, as closing the top does today.
`--headless` opens neither; `--screenshot-bottom out.png` writes the last bottom frame off screen, as `--screenshot`
does the top, so tests can check it.

## Testing

- Unit tests for the placement table, the bottom list builder's layout (positions of every item from a fixed game
  state), and the renderer keeping two lists' state apart.
- A golden image of the bottom screen at level 0's mission frame 300 with `--fixed-step` (`golden_bottom`), checked
  by eye against the mockup before acceptance (the owner accepts; never `golden.py accept` without them).
- `golden_mission` gets a new reference without the four items once the owner has looked at it; until then it is
  expected to differ, and the test notes why.
- Boot and menu tests keep passing; a desktop test runs `--one-screen` to keep the N64 HUD path alive.
- The owner checks both screens on the Thor: level 0 flown with the radar, objectives, shields and weapon read
  from the bottom screen, the lid closed and opened, and a mission's pause menu.

## Left to the builder

- How the second frame buffer, viewport and scissor reach the game's HUD routines, and which patches that needs.
- Exact positions and sizes not fixed by the mockup, and long objective text (wrap within the column).
- The logo art for the outside-missions panel: whichever of the game's own title or menu images reads best on the
  OLED panel.
- How the present thread interleaves the two surfaces' swaps, as long as the top keeps 30 fps.
- Whether the radar's 12-step grey palette is drawn from the game's palette at alpha 210 over black, as in the
  mockup.
