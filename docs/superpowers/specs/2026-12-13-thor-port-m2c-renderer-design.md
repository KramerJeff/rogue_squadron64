# Thor port milestone 2c: renderer and window, design

Updates the Graphics section of `2026-12-13-ayn-thor-native-port-design.md`, which assumed the game draws with
Nintendo's F3DEX microcode.

## Intent

Show the game's title screen in a window on the desktop, drawn by a renderer of our own, and render the same
frames off screen on the Thor. This is the first milestone where the port shows a picture.

## What changed since the main design

- The game's graphics microcode is Factor 5's own. The ROM ships it under F3DEX's symbol names
  (`gspF3DEXTextStart`, 0x1FA0 bytes of code, 0x100 bytes of data), but its data block carries no F3DEX ID string
  and is a quarter of F3DEX's size.
- Emulators call it "F5Rogue". GLideN64 reads it as Nintendo's older F3D plus Factor 5 commands:
  - `0x02` vertex colour base, `0x03` move-mem (texture scale, viewport), `0x04` vertices;
  - `0x05` a triangle generator that expands packed 8-bit grids (5x5, 3x3, quads) and depth-sorts them;
  - `0x06`/`0x07` call and branch, `0xB5` jump to a saved address;
  - `0xB3`/`0xBE` other-mode with an inline AND mask;
  - `0xB4`/`0xBF` one or two triangles with inline colour and texture data;
  - `0xBC` move-word with fog scale and offset;
  - `0xBD` a textured rectangle generated from a vertex.
- The headless boot sends graphics tasks, but the task's `data_ptr` arrives null at `osSpTaskStartGo`. After the
  save-data load, the boot stops in `zmemcpy`, a missing zlib function.

## Approaches (owner picked 1)

1. **Rewrite the microcode's behaviour in C by hand (picked).** One C function per command, written from:
   - the game's own decompiled code that builds each command;
   - published descriptions of what each command does.
   GLideN64 is GPL-2; it is read as a description and never copied. Nothing is taken from the ROM's microcode.
   This keeps widescreen, 60 fps and the second screen open.
2. **Patch the game to skip the microcode** and call a renderer API directly. Fewer unknowns, many more patches in
   the hardest drawing code.
3. **Emulate the microcode and the RDP at run time** from the user's ROM. The most faithful, but heavy on the Thor,
   and it blocks widescreen and the second screen.

## Design

- **Display lists stay 8-byte with 32-bit addresses.** The commands carry inline data words after them, so a wide
  `Gfx` would mean patching every such site. The renderer resolves each 32-bit address itself, in this order:
  1. inside the arena (`0x10000000` up), as is;
  2. a segment address, through the segment table set by move-word;
  3. otherwise, an address in the game's own image (its globals): the high 32 bits are taken from the image's
     load address.
  `rs64` checks at start that its image does not cross a 4 GiB boundary. An address that resolves nowhere is
  reported with the command and its list offset, and that command is skipped.
- **Two layers:**
  - *The command interpreter* (`port/src/gfx/`): walks the list, keeps the RSP state (matrices, vertices, lights,
    fog, segments, geometry mode) and the RDP state (other modes, combiner, tiles, TMEM, colours). It emits
    backend-free draw records: triangles in screen space with per-vertex colour, texture coordinates and depth, plus
    the state they need.
  - *The backend:* OpenGL ES 3 turns those records into draws. The combiner and blender become generated shaders,
    cached by mode. TMEM loads become textures, decoded from every N64 texture format.
- **Window:** SDL2 opens the window and the GLES 3 context on the desktop (WSLg under WSL). `osViSwapBuffer`
  presents. `--headless` keeps today's behaviour; `--screenshot <frame> <file.png>` renders off screen through EGL
  (Mesa on the desktop, the GPU driver on the Thor) and exits. A new milestone, `title_screen`, fires when the title
  screen's first frame is presented.
- **Getting there:** fix the task hand-off, then add each missing function the boot hits until the title screen. A
  command counter (`RS64_GFX_STATS=1`) prints which commands each frame used. Commands are written in the order the
  title screen needs them.

## Testing

- **Unit tests, in git:** each command on a small synthetic list built in the test, checking the draw records and
  state it produces. Texture decoders are tested on synthetic texels for each format. Backend shaders are tested by
  rendering synthetic records off screen and checking pixel values.
- **Golden images, local only:** a test boots to `title_screen` from the developer's ROM, renders off screen and
  compares the frame with a reference PNG within a tolerance. It skips without the ROM. Reference images are game
  output, so they stay in an ignored folder (`build/golden/`) and never go in git. The first reference is accepted
  by eye.
- **On the Thor:** the arm64 build renders the title screen off screen on the device and its PNG is pulled back
  over `adb`. A window on the Thor needs an APK, which is milestone 3.

## Non-goals

- A window or input on the Thor, sound, widescreen, 60 fps, the second screen.
- Any screen past the title screen: menus and missions come later.
- Pixel-exact RDP emulation (coverage, dither, exact blender rounding).

## Left to the builder

- The draw record's fields, the shader cache key and how TMEM maps to textures.
- Which missing boot functions get real code and which get stubs that are safe to leave.
- The golden-image tolerance.
