# Asset extraction: build the data blob from extracted files

Approved 2026-12-13.

## Why

Every function and every piece of code data is in C, but the 15 MB data blob (`0x144340` to the end of the ROM)
is still one opaque splat `bin`. A finished decompilation builds the ROM from files a person can open and edit.
This first step splits the blob into the game's own files and rebuilds it from them; converters to viewable
formats (PNG, glTF, WAV) come later, one format at a time.

## Goals

- `tools/extract_assets.py` unpacks the blob from the ROM into `assets/blob/`, one file per manifest entry, under
  the game's own folder names (`assets/blob/data/pl_crafts/xwing_HOB`), decompressed.
- `tools/pack_assets.py` rebuilds the blob from `assets/blob/` byte for byte.
- The build links the repacked blob instead of splat's `the_data_blob.bin`; the ROM sha1 still matches.
- An edited asset file repacks: the blob is rebuilt with its new size, offsets and manifest.

## Non-goals

- Format converters (PNG, glTF, WAV, text). Later, one per format.
- Shipping assets: nothing from the ROM goes into git. `assets/` stays generated and ignored.
- Rebuilding the two unreferenced splat bins (`1346C0`, `142D90`) or `ipl3_font`.

## Anti-goals

- A repack that matches only because it copies the blob whole. Each file must come from `assets/blob/`.
- Relying on modern zlib reproducing the original streams. It does for 534 of 665; the rest need their original
  bytes.

## What the blob holds (measured 2026-12-13)

- Two segment headers at `0x144340` (`data`, `dbg_data`), then each segment's block: an 8-byte header
  (`block_size`, `flags`, `manifest_size`), the asset bytes, then the manifest of 32-byte entries
  (`docs/data_blob/data_blob.md`). `data` ends at `0xFF6C08`, `dbg_data` at `0xFF7350`; the rest of the ROM is
  `0xFF` fill.
- 804 files. 665 are zlib streams; `compressed_size` runs 10 bytes past the stream, and those 10 bytes are kept.
- 28,004 bytes of gaps sit between assets, one of them non-zero. Manifest entries use flags `0x00` / `0x80`
  (directory) and `unk0D` `0` / `1`; the `data` block header has flags `0x8000`.
- `tools/audit/host/extract_rom_inputs.py` already walks the manifest (`walk`, `safe_name`).

## Approach

Approaches considered:

1. **Decompressed files plus a layout file, original streams kept for the files modern zlib does not reproduce.**
   Extract writes each file decompressed and a `assets/blob/layout.json` that records, in ROM order: segment
   headers, block headers, every manifest entry (name, flags, `unk0D`, directory sizes, offset, sizes), gap and
   tail bytes, and per compressed file either the zlib level that reproduces it or the original stream (saved as
   `assets/blob/.zz/<path>.zz`) with the sha1 of the decompressed data it belongs to. Pack recompresses a file
   at its level, or uses the saved stream when the file's sha1 is unchanged. When a file was edited, pack
   recompresses it at level 9 and lays out every later asset again, rewriting offsets and the manifest.
   **Chosen:** files are editable, the hash matches, and no file depends on the zlib version question.
2. **Keep every compressed stream as extracted.** Simplest and always matches, but an edit would mean editing a
   zlib stream; it fails the goal of editable files.
3. **Recompress everything and patch the build until it matches.** Fails on the 131 streams modern zlib does not
   reproduce until the zlib question is settled.

## Design

- **Extract** (`tools/extract_assets.py <rom> <outdir>`): checks the ROM sha1, walks both segments, writes the
  files, `layout.json` and the saved `.zz` streams. Run at setup, after splat, from the Makefile or by hand (the
  builder decides; documented in README and CLAUDE.md setup).
- **Pack** (`tools/pack_assets.py <outdir> <blob.bin>`): reads `layout.json` and the files and writes the blob from
  `0x144340` through the `0xFF` fill to the ROM's end. Unchanged files land at their recorded offsets with their
  recorded padding; a changed size shifts everything after it, and the manifest offsets and `block_size` follow.
- **Build:** the Makefile builds `build/assets/blob.bin` with pack, links it in place of splat's
  `the_data_blob` object in `provisional.ld`, and depends on `assets/blob/**` so an edited asset rebuilds the ROM.
- **Tests first** (`tools/test_extract_assets.py`, like the existing `tools/test_*.py`): unit tests on small
  synthetic blobs (a directory, a compressed and a raw file, a gap, the `0xFF` tail), a round trip on the real ROM
  when it is present, and an edit test (change one file, repack, extract again, read the changed file back).

## Left to the builder

- `layout.json`'s exact schema, and whether the round-trip check on the real ROM is a test or a `make` target.
- Where the 10 trailing bytes of each stream and the gap bytes go in the layout (inline hex is fine; they are small).
- Whether an edited file that grows past the blob's end is an error (it should be: the ROM is fixed at 16 MB).
