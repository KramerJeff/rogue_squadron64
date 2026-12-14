# Image Converter Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Convert the game's HMT textures, full-header image files and JFIF files from `assets/blob/files/` into PNG/JPEG under `assets/png/`.

**Architecture:** One tool, `tools/convert_images.py`: a decoder that follows `src/main/texture_loader.c`, two container parsers, a stdlib PNG writer and a tree walker that writes a report.

**Tech Stack:** Python 3 standard library (`struct`, `zlib`, `unittest`).

**Spec:** `docs/superpowers/specs/2026-12-13-image-converter-design.md`

## Global Constraints

- No code comments (owner rule). Python and tests run in WSL; git on Windows by a Sonnet agent.
- Not part of the build; nothing under `assets/` goes into git.
- Tests follow `tools/test_assets.py`: `unittest`, module loaded with `importlib`.

## Review Focus

- **An offset or size past the end of the file:** that image is skipped and listed in the report; the run continues. Tested in Task 2.
- **Duplicate image names in one file** (`wrld_vsanim`): the index prefix keeps every output file. Tested in Task 2.
- **Names with `/` or non-ASCII bytes:** sanitised to a safe file name. Tested in Task 2.
- **Odd widths in 4 bpp types:** a row is `(w + 1) >> 1` bytes. Tested in Task 1.
- **`koelsch_HMT`** (not a valid HMT): skipped with a report line. Tested in Task 2 (real data).

---

### Task 1: Decoder and PNG writer

**Files:**
- Create: `tools/convert_images.py`
- Test: `tools/test_convert_images.py`

**Interfaces:**
- Produces:
  - `Image` = dict with keys `name` (str), `width`, `height`, `ft`, `levels`, `lod` (ints), `trans` (4 bytes), `pixels` (list of 8 absolute offsets), `palette` (absolute offset or 0).
  - `decode_image(data: bytes, img: dict, layer: bool = False) -> bytes`: RGBA8888 rows, `width * height * 4` bytes. `layer=True` decodes the extra greyscale layer (`0x0800` → type 4 plain, `0x0400` → type 5 plain, at `pixels[1]`, size `width >> lod` x `height >> lod`). Raises `ImageError` on an out-of-range read or a type above 5.
  - `write_png(path: str, width: int, height: int, rgba: bytes) -> None`: 8-bit RGBA, filter 0 per row.
  - `read_png(path: str) -> tuple[int, int, bytes]`: test helper decoding only what `write_png` writes.

- [ ] **Step 1: Write the failing tests**, one per row and column of the spec's decoding table, each on a 2 x 2 (or 3 x 2 for 4 bpp odd width) image built with `struct`, asserting exact RGBA bytes. Examples:

```python
def test_ci4_key_clears_matching_palette_entry(self):
    data, img = build(ft=0x4000 | 0, w=2, h=1, pixels=b"\x01", palette=bytes([0,0,0, 10,20,30]) + bytes(42), trans=b"\x0a\x14\x1e\x00")
    self.assertEqual(ci.decode_image(data, img), bytes([0,0,0,255, 10,20,30,0]))

def test_rgba5551_embedded_alpha(self):
    data, img = build(ft=0x8000 | 2, w=1, h=1, pixels=struct.pack(">H", 0x8000 | (31 << 10)))
    self.assertEqual(ci.decode_image(data, img), bytes([255,0,0,255]))

def test_i4_odd_width_rows(self):
    data, img = build(ft=4, w=3, h=2, pixels=bytes([0xF0, 0x80, 0x12, 0x30]))
    self.assertEqual(ci.decode_image(data, img)[0::4], bytes([255, 0, 136, 17, 34, 51]))

def test_out_of_range_raises(self):
    data, img = build(ft=3 | 0x8000, w=4, h=4, pixels=b"\x00" * 8)
    with self.assertRaises(ci.ImageError):
        ci.decode_image(data, img)

def test_png_round_trip(self):
    write_png then read_png returns the same width, height and bytes.
```

Plus `test_extra_layer_i4` for `layer=True` with `0x0800`.

- [ ] **Step 2: Run them to see them fail.** Run: `python3 tools/test_convert_images.py` — Expected: error loading `convert_images`.
- [ ] **Step 3: Implement** to the spec's table and the interfaces.
- [ ] **Step 4: Run them to see them pass.** Expected: `OK`.
- [ ] **Step 5: Commit** `tools/convert_images.py tools/test_convert_images.py`: "Add image decoder and PNG writer"

### Task 2: Containers, tree conversion, docs

**Files:**
- Modify: `tools/convert_images.py`, `tools/test_convert_images.py`, `docs/image_files/image_files.md`, `docs/hmt_files/hmt_files.md`, `docs/data_blob/data_blob.md`, `README.md`

**Interfaces:**
- Consumes: Task 1.
- Produces:
  - `parse_hmt(data: bytes) -> list[dict]` (Images, offsets already absolute); raises `ImageError` if the texture table runs past the file.
  - `parse_full_chain(data: bytes) -> list[dict] | None`: `None` when the file is not a valid chain (each size word followed by an entry with `0 < width, height <= 1024`, type <= 5, ending exactly at the file end).
  - `safe_name(raw: bytes) -> str`: up to the first NUL, bytes outside `[A-Za-z0-9_.-]` become `_`, empty becomes `unnamed`.
  - `convert_tree(src: str, dst: str) -> dict`: counts `hmt_textures`, `full_images`, `layers`, `jfif`, and `skipped` (list of `path: reason`); writes `dst/<asset path>/<NN>_<name>.png` (two-digit index; `_layer` suffix for an extra layer), `dst/<asset path>.jpg` for JFIF, and `dst/report.txt`.
  - CLI: `python3 tools/convert_images.py [src] [dst]`, defaults `assets/blob/files` and `assets/png`; prints the counts.

- [ ] **Step 1: Write the failing tests:** a synthetic HMT with two textures (one CI8, one I4) parsed and converted to two PNGs; a two-image full chain with duplicate names gives `00_x.png` and `01_x.png`; a name `b"a/b\xff"` gives `a_b_`; a chain image whose pixel offset is past the end is in `skipped` and the other image still converts; and, skipped when `assets/blob/files` is absent, the real tree: `hmt_textures == 1777`, `full_images == 127`, `jfif == 61`, and `koelsch_HMT` in `skipped`.
- [ ] **Step 2: Run them to see them fail.**
- [ ] **Step 3: Implement.** A file ending `_HMT` goes to `parse_hmt`; otherwise JFIF magic, else `parse_full_chain`; anything else is not counted.
- [ ] **Step 4: Run them to see them pass.**
- [ ] **Step 5: Look at the output.** Run the CLI on the real tree and open a sample of PNGs (an X-wing HMT texture, a blueprint, a `ref_TM`, a sprite sheet with key transparency): they must look like the game's art, not noise.
- [ ] **Step 6: Docs.** `hmt_files.md`: texture count is u16; the two header bytes are `levels` and `lod`; add "Converting to PNG". `image_files.md`: replace the flag and type guesses with the spec's table and the source functions. `data_blob.md` and README: one line each pointing at the tool.
- [ ] **Step 7: Commit** the five files: "Convert HMT textures and image files to PNG"
