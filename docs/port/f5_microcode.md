# Thor port: Factor 5 microcode commands

The game drives the RSP with Factor 5's own microcode. Most RDP commands and the simple RSP commands are F3D's
(`PR/gbi.h` without `F3DEX_GBI_2`), but the vertex, triangle, colour and viewport commands are Factor 5's. This file
records each Factor 5 command as the game's own code builds it, because that code is the only authority. Every
layout below was read from `src/main/display_list_builder.c`; function names are given so each one can be checked.

Words are the two 32-bit words of an 8-byte `Gfx` (`w0`, `w1`). "Inline" means the 8-byte slots right after the
command, which hold data, not commands. Bit ranges are inclusive, high to low.

Natively, every word below holds the same value it holds on the N64. The game builds most of them with shifts, so
that is automatic. The one place it built words byte by byte, `emitTexturedFaceDl`, is patched to build them with
shifts (see "Byte order").

## Lists start with a header slot

Every display-list address the game hands the microcode (the task's data pointer, `G_DL`, `0x07`) names an 8-byte
header slot, and the commands start in the slot after it. The header's `w0` is the address of the next chunk of the
same list, or 0. The game builds lists in `DisplayListBuffer` chunks of 32 slots and passes `displayList - 1` (or
`dl - 8`); its one static list, `gFrameInitDisplayList`, starts with a zero slot for the same reason. Natively the
chunk struct is patched to `prev, next, displayList` so that `next` is that header slot; its low 32 bits are `w0`.

## 0x06 `G_DL` and 0x07: call, branch and link

`G_DL` is F3D's: bits 23-16 = 0 calls (returns at `G_ENDDL`), 1 branches; `w1` is a header address. `0x07` has the same
`w1` and always branches; `beginFrameDLChunk` uses it to link the frame's lists (`gFrameDLChunkLink`).

## 0xB5: chunk end

`w0` is `0xB5000000`, `w1` is 0 (built as `gSPLine3D(p, 0, 0, 0)` just before `allocateDisplayListBuffer`). It is
not a line: it means "this chunk is full, go on in the next one". The walker reads the next chunk's address from
the current list's header and continues after that chunk's header. The game writes it as soon as the next command
would not fit, so it can sit before the chunk's last slot.

## 0x01 `G_MTX`: matrix

F3D's command. `w0` bits 23-16 are the flags (`G_MTX_PROJECTION` 1, `G_MTX_LOAD` 2, `G_MTX_PUSH` 4), bits 15-0 the
length (0x40). `w1` is the address of a 64-byte `Mtx`: 16 words, the first 8 holding the integer halves and the last
8 the fraction halves of the 16 elements in row order, two elements per word (the even element in the high half).
Built by `gSPMatrix` in `setupCameraMatrices` (projection, load) and the ordered-draw loop (modelview, load). The
game never pushes or multiplies, but the interpreter does both as F3D defines them: load replaces, multiply puts the
new matrix first (`new = M x current`, vectors as rows), push saves the modelview before the change.

## 0x02: vertex colour base

`w0` bits 15-0 are the colour block's length in bytes, rounded up to 16, minus 1. `w1` is the block's address. The
block holds one 4-byte colour per entry, bytes in memory order red, green, blue, alpha. Built by `closeFaceColLoad`
(`gColLoadCmd`) and `reserveColLoadSlots`; the colours come from the face's colour words or from the CPU lighting in
`transformAndEmitFaceVertices` (hand assembly, `asm/main/192E0.s`), which stores the four bytes one at a time.
Triangles name colours by byte offset into this block.

## 0x03 with bits 23-16 = 0x80: inline viewport

`w0` is `0x03800000`, `w1` is 0. Two inline slots follow with the viewport as eight 16-bit values, two per word, the
first in the high half: scale x, scale y, scale z, 0, then translate x, translate y, translate z, 0. x and y are in
quarter pixels (`width * 4 / 2`, `centerX * 4`); z is `0x1FF` for both. Built in `setupCameraMatrices`. This replaces
F3D's `G_MOVEMEM` with a pointer.

## 0x04: vertices

`w0` bits 15-10 are the vertex count (at most 32), bits 9-0 the byte length rounded up to 16, minus 1. `w1` is the
address of `count` 8-byte vertices (`struct FaceVtx`: signed 16-bit x, y, z, then a 16-bit word the microcode does
not need). The vertices are loaded into slots 0 to count - 1 and transformed by the current modelview and projection.
Positions are model units times 256 (`* 256.0f` in `emitTexturedFaceDl`); the matrices carry the matching scale.
Built by `closeFaceVtxLoad` and `flushOrientedFaceVerts`.

## 0xBF: one triangle; 0xB4: two triangles (a quad)

`w0` is `0xBF000000` or `0xB4000004`, with bit 1 set when the face is textured. `w1` holds four vertex references,
each a slot number times 5: bits 23-16 the first vertex, 15-8 the second, 7-0 the third, 31-24 the fourth (for 0xBF
it repeats the first). The quad is drawn as triangles 1-2-3 and 1-3-4.

Inline slot 1: `w0` holds four colour offsets into the 0x02 block, in the same positions as the vertex references
(bits 23-16 for the first vertex, 31-24 for the fourth). A flat face gives all four the same offset. `w1` is unused.

Inline slots 2 and 3, only when bit 1 is set: one word per vertex (3 or 4 words), the texture coordinate s in the high
half and t in the low half, signed 16-bit, `uv * 4096`. So a command takes 2 slots untextured and 4 textured.

Built by `emitTexturedFaceDl` (both forms) and `buildOrientedFaceGeometry` (an untextured-colour quad with s and t
of 0 and 0x1000 at its corners).

## 0xBD: sprite

A camera-facing rectangle centred on a loaded vertex. `w0` bits 15-8 are a vertex slot times 5, bits 7-0 a mode
(bit 0 from face flag 0x400, bit 1 from 0x800, bit 2 from 0x1000). `w1` is the rectangle's colour, red in the top
byte. Two inline slots follow: the first holds red, green, blue of the fog colour in bits 31-8 of `w0`, and in `w1`
the width (high half) and height (low half) times 256, the same units as vertex positions. The second slot's `w0`
holds the texture size as texture-rectangle coordinates: width times 32 in the high half, height times 32 in the
low half (`getTextureSlotWidth << 21`, `getTextureSlotHeight << 5`); its `w1` is 0. Built by `SPRITE_PACKET` in
`renderLitMeshFaceGroup`. This is not F3D's `G_POPMTX`, which has the same number.

The renderer draws it as a quad in clip space around the vertex, so depth and perspective work as for triangles:
half the width times the projection's x scale each side, half the height times its y scale above and below. The
top-left corner gets texel (0, 0) and the bottom-right the texture size. Whether width and height are full sizes or
half sizes, and what the mode bits do, is not settled by the game code; the title screen golden image will show it.

## 0xE4 and 0xE5: texture rectangles

The RDP's own commands, in the two-slot form of `gDPTextureRectangle` (the game never uses the three-slot form with
separate `RDPHALF` commands). The first slot holds the lower-right corner in `w0` and the tile and upper-left corner
in `w1`, all in quarter pixels; the second holds s and t (S10.5) in `w0` and dsdx and dtdy (S5.10) in `w1`. Built
by `drawTextGlyphRect` and the debug text. In copy and fill modes the lower-right corner is inclusive, in one- and
two-cycle modes exclusive; copy mode moves four texels per dsdx step, so dsdx is divided by 4. 0xE5 swaps the axes:
s follows y and t follows x.

## 0x0382: texture size

Three slots: the header `0x03820000 0`, then the texture's extent as a texture scale, split like a matrix: the
second slot holds the high halves (s in bits 31-16, t in 15-0, written twice), the third the low halves (also
twice). The values are `(width - 1) << 9` and `(height - 1) << 9`, so a triangle's raw s or t (uv times 4096) times
the scale, over 65536, gives S10.5 texels from 0 to width - 1. Built by the material setup in `texture_loader.c`
right after `gSPTexture` with a zero scale; the renderer stores it as the G_TEXTURE scale. Before this was handled
the third slot was read as a command, which showed up as opcodes 0x0e to 0x7e.

## 0xBE: other mode low through a mask

Two slots: `0xBE000000 <bits>`, then `<mask> 0`. The renderer keeps the other-mode-low bits the mask has set and
ORs in the new bits: `othermode_l = (othermode_l & mask) | bits`. The game sends mask `0xFFF7CF0F` with the
material's render-mode bits. Built by the material setup in `display_list_builder.c`.

## Byte order

`emitTexturedFaceDl` filled the colour-offset word as four bytes in an array and stored that array as the word, and
in its float path stored s and t as two 16-bit halves. On the N64 that gives the layouts above; on a little-endian
host it reverses them. The patch builds both with shifts, so the interpreter decodes every inline word the same way.
