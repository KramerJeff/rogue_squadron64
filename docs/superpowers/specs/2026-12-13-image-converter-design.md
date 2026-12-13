# Image converter: the game's images as PNG

Approved 2026-12-13 (the user's "yes, start on it" to the proposed design).

## Why

The unpacked assets in `assets/blob/files/` are in the game's own formats, so no viewer opens them. A converter to
PNG lets a person see the game's textures, menus and sprites, and is the first step toward texture mods.

## Goals

- `tools/convert_images.py` writes PNGs for every image in the formats the game's own decoder defines, decoded the
  way the game decodes them (`parseImageFile`, `packTlutEntriesRgba5551`, `loadTextureToMemory`,
  `parseHmtMaterials` in `src/main/texture_loader.c`).
- Covered in this first version (measured 2026-12-13): the 1,777 textures in the HMT files, the 127 images in the 92
  "full header" image files (blueprints, `ref_TM`, sprite and explosion sheets), and the 61 JFIF files (copied as
  `.jpg`).
- Output goes to `assets/png/` (generated, not in git), with a `report.txt` listing what was converted and skipped.

## Non-goals

- Not part of the build; it cannot change the ROM.
- PNG back to game formats (a later step).
- Correction after review: `explo2*`, `ionex2`, `part_spr`, the ANM and `_anm_run` files and two more `_TM` files
  are full-header chains too, missed by a parser that ignored the game's 4-byte image alignment. The final count is
  251 images in 105 files. Still left: partial-header fonts and medals, raw backdrops, the encrypted `koelsch_HMT` and terrain
  `tex`: later, one format at a time.

## Approach

1. **Pure Python decoder following the game's code, tested per format and flag.** Chosen: no dependencies (PNG via
   `zlib`), and the rules come from the matching C, not guesses.
2. Fix the old C extractors in `docs/` (need libspng; documented as not fully working).
3. Use ReRogue's PC-version tools (a different version of the formats, outside the repo).

## Decoding rules (from the C)

`ft` is the header's 16-bit flags/type word: type `ft & 0xF`, "alpha embedded" `0x8000`, "colour key" `0x4000`,
extra greyscale layer `0x0800` (I4) / `0x0400` (I8) at `pixel_offsets[1]`, sized `width >> lod`.
`levels` is the header byte at 0x30 (the docs' `always_1`), `lod` the byte at 0x31 (the docs' `bit_depth`).
Only level 0 is converted. Source rows have no padding.

| Type | Source pixel | 0x8000 | 0x4000 (key = transparency colour) | neither |
|---|---|---|---|---|
| 0 CI4 | 4-bit index, high nibble first | palette RGBA8, opaque if A != 0 | palette RGB8, clear if RGB == key | palette RGB8, opaque |
| 1 CI8 | 8-bit index | as CI4 (256 entries) | as CI4 | as CI4 |
| 2 | 16-bit big-endian | A1R5G5B5 (alpha = top bit) | X1R5G5B5, clear if its RGB555 == key's | X1R5G5B5, opaque |
| 3 | | RGBA8888 | RGB888, clear if RGB == key | RGB888, opaque |
| 4 | | I4A4 per byte | I4 (4 bpp), clear if `i << 4 == key[0] & 0xF0` | I4 (4 bpp), opaque |
| 5 | | I8A8 | I8, clear if i == key[0] | I8, opaque |

5-bit and 4-bit channels widen to 8 bits by bit replication. Palettes keep their full 8-bit colours (the game
truncates them to RGBA5551 when it loads them; the PNG keeps the source detail).

## Containers

- **HMT:** u16 material count, u16 pad, u32 texture offset; at that offset a **u16** texture count (the docs say u32;
  the low half is padding) then 0x34-byte texture entries; offsets are from the file start.
- **Full-header image file:** a chain of images, each a u32 size (bytes after the size word) then the 0x34-byte entry;
  offsets are from just after the size word.
- **JFIF:** starts `FF D8 FF E0`.

## Left to the builder

Output naming (`<asset path>/<index>_<name>.png`), how the report is laid out, and the CLI defaults.
