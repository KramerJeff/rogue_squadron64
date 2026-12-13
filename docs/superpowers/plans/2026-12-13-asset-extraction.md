# Asset Extraction Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Unpack the ROM's data blob into editable files under `assets/blob/` and build the ROM's blob from them, keeping the sha1.

**Architecture:** `tools/extract_assets.py` parses the blob into decompressed files plus `assets/blob/layout.json`; `tools/pack_assets.py` lays the blob out again from those files with the game's own layout rules, reusing saved original zlib streams for unchanged files modern zlib cannot reproduce. The Makefile builds `build/assets/the_data_blob.bin` with pack and links it where splat's blob was.

**Tech Stack:** Python 3 standard library (`zlib`, `json`, `hashlib`, `struct`, `unittest`), GNU make, `mips-linux-gnu-ld -r -b binary`.

**Spec:** `docs/superpowers/specs/2026-12-13-asset-extraction-design.md`

## Global Constraints

- The ROM sha1 must stay `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`.
- Nothing from the ROM goes into git; `assets/` is generated.
- No code comments (owner rule). Tests follow `tools/test_data_queue.py`: `unittest`, the module loaded with `importlib` from `tools/`.
- All Python runs in WSL (`MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/Users/jeffk/projects/rogue_squadron64 && <cmd>" < /dev/null`); git on Windows only, by a Sonnet agent. LF line endings.
- Blob range: ROM `0x144340` to `0x1000000` (size `0xEBBCC0`); bytes after the last segment are `0xFF`.

## Measured layout rules (2026-12-13, from the real ROM)

These are what pack reproduces; the real-ROM test proves them.

- Two 32-byte segment headers at the blob start: name (16 bytes), `unk10`, `unk14`, `unk18`, `data_offset` (big-endian u32s). `data_offset` is relative to blob start + `0x40`. Segment 0 (`data`) is at 0; segment 1 (`dbg_data`) starts right after segment 0's manifest.
- Each segment block: header `block_size` (u32, = manifest offset from the block start), `flags` (u16; `0x8000` for `data`, 0 for `dbg_data`), `manifest_size` (u16 = 32 x entries). Then files, then the manifest.
- Files appear in manifest order. The first file is at block offset 8. Each next file starts at the previous file's stored end rounded up to 8; the pad bytes are zero. The manifest starts at the last file's stored end rounded up to 8.
- A file's stored bytes are its zlib stream (true length) or its raw bytes. For zlib files `compressed_size` = true stream length + 10 and `unk0D` = 1; for raw files `compressed_size` = `0xFFFFFFFF` and `unk0D` = 0. `flags` = 0.
- A directory entry: `flags` `0x80`, `unk0D` 0, `directory_size` = 32 x (entries in it, itself included), `asset_offset` = its first entry's offset, `compressed_size` = (last descendant file's stored end rounded up to 8) - `asset_offset`, `decompressed_size` = sum of each descendant file's decompressed size rounded up to 8. The last rule holds for 61 of 62 directories; the layout keeps the original value for the exception.
- 534 of 665 zlib streams equal `zlib.compressobj(level, DEFLATED, 15)` output at some level 0-9; the other 131 need their original stream.

## layout.json (the interface between the two tools)

```json
{
  "version": 1,
  "blob_size": 15449280,
  "segments": [
    {
      "name_raw": "<hex of 16 bytes>", "unk10": 0, "unk14": 0, "unk18": 0, "block_flags": 32768,
      "entries": [
        {"kind": "file", "name_raw": "<hex>", "path": "data/box_HOB", "storage": "zlib",
         "sha1": "<sha1 of decompressed bytes>", "level": 9, "zz": null},
        {"kind": "file", "name_raw": "<hex>", "path": "data/sound/samp_SND", "storage": "zlib",
         "sha1": "<hex>", "level": null, "zz": "data/sound/samp_SND.zz"},
        {"kind": "file", "name_raw": "<hex>", "path": "data/start_CFG", "storage": "raw", "sha1": "<hex>"},
        {"kind": "dir", "name_raw": "<hex>", "path": "data/pl_crafts", "count": 53,
         "decompressed_size": 967080, "compressed_size": 481752}
      ]
    }
  ]
}
```

`path` is relative to `assets/blob/files/` and starts with the segment's `safe_name`. `zz` is relative to `assets/blob/zz/`. A file's decompressed bytes live at `assets/blob/files/<path>`. Directory sizes are the ROM's values, used only while every descendant's sha1 still matches.

## Review Focus

- **An edited file on disk** (bigger or smaller): everything after it shifts and the manifest follows; extracting the packed blob gives back the edited file. Tested in Task 2.
- **An edited file that came from a saved `.zz`**: its sha1 no longer matches, so pack must recompress it (level 9), not reuse the stale stream. Tested in Task 2.
- **Growth past the blob end**: pack exits non-zero with a message naming how many bytes over, and writes nothing. Tested in Task 2.
- **A missing file in `assets/blob/files/`**: pack exits non-zero naming the path. Tested in Task 2.
- **Wrong ROM**: extract refuses a ROM whose sha1 differs. Tested in Task 1.

---

### Task 1: Extract

**Files:**
- Create: `tools/extract_assets.py`
- Test: `tools/test_assets.py`

**Interfaces:**
- Produces:
  - `parse_blob(blob: bytes) -> tuple[dict, dict[str, bytes], dict[str, bytes]]`: returns `(layout, files, zz)`; `files` maps `path` to decompressed bytes, `zz` maps a `zz` path to the original true-length stream.
  - `write_tree(outdir: str, layout: dict, files: dict, zz: dict) -> None`: writes `layout.json` (sorted keys, indent 1), `files/<path>`, `zz/<zzpath>`.
  - `safe_name(raw: bytes) -> str`: copy from `tools/audit/host/extract_rom_inputs.py`.
  - CLI: `python3 tools/extract_assets.py <rom> <outdir>`; exit 1 with `ROM sha1 mismatch` if the ROM's sha1 differs; slices `rom[0x144340:0x1000000]`.
  - Constants `BLOB_START = 0x144340`, `ROM_SHA1`.

- [ ] **Step 1: Write the failing tests** in `tools/test_assets.py`

A helper `make_blob()` builds a tiny two-segment blob with `struct.pack` by hand (not with pack): segment `data` holding a directory `dir1` with a zlib file `a_HOB` (level 9 of `b"hello" * 50`) and a raw file `b_TXT` (`b"xyz"`, so the next offset needs 5 pad bytes), then a top-level raw file `c_CFG`; segment `dbg_data` with one raw file `f`; `0xFF` fill to a size of 0x400. Tests:

```python
def test_parse_paths_and_bytes(self):
    layout, files, zz = ea.parse_blob(make_blob())
    self.assertEqual(files["data/dir1/a_HOB"], b"hello" * 50)
    self.assertEqual(files["data/dir1/b_TXT"], b"xyz")
    self.assertEqual(files["dbg_data/f"], DBG_BYTES)
    self.assertEqual([e["kind"] for e in layout["segments"][0]["entries"]], ["dir", "file", "file", "file"])

def test_level_found_for_reproducible_stream(self):
    layout, _, zz = ea.parse_blob(make_blob())
    a = layout["segments"][0]["entries"][1]
    self.assertEqual((a["storage"], a["level"], a["zz"]), ("zlib", 9, None))
    self.assertEqual(zz, {})

def test_unreproducible_stream_is_saved(self):
    layout, _, zz = ea.parse_blob(make_blob(a_stream=odd_stream()))
    a = layout["segments"][0]["entries"][1]
    self.assertIsNone(a["level"])
    self.assertEqual(zz[a["zz"]], odd_stream())

def test_wrong_rom_refused(self):
    r = run_cli(["tools/extract_assets.py", bad_rom_path, tmpdir])
    self.assertEqual(r.returncode, 1)
    self.assertIn("ROM sha1 mismatch", r.stderr)
```

`odd_stream()` is a valid zlib stream no `compressobj(level, DEFLATED, 15)` reproduces, e.g. `compressobj(9, DEFLATED, 15, 9, Z_FILTERED)` output for data where that differs (assert it differs inside the helper).

- [ ] **Step 2: Run them to see them fail**

Run: `python3 tools/test_assets.py` — Expected: errors loading `extract_assets`.

- [ ] **Step 3: Implement `tools/extract_assets.py`** to the interfaces. The true stream length comes from `zlib.decompressobj()`'s `unused_data` over `compressed_size` bytes; check `compressed_size - true == 10` and the decompressed length against the manifest and raise on mismatch. Level search order: 9, 8, 7, then 6 to 0.

- [ ] **Step 4: Run the tests to see them pass**

Run: `python3 tools/test_assets.py` — Expected: `OK`.

- [ ] **Step 5: Commit** `tools/extract_assets.py tools/test_assets.py`: "Add data blob extractor"

### Task 2: Pack

**Files:**
- Create: `tools/pack_assets.py`
- Modify: `tools/test_assets.py`

**Interfaces:**
- Consumes: `parse_blob`, `write_tree` (Task 1).
- Produces:
  - `build_blob(layout: dict, files: dict[str, bytes], zz: dict[str, bytes]) -> bytes`: raises `PackError` on overflow or a missing file.
  - `read_tree(outdir: str) -> tuple[dict, dict, dict]`: the inverse of `write_tree`; a missing file raises `PackError("missing file: <path>")`.
  - CLI: `python3 tools/pack_assets.py <outdir> <out.bin>`; on `PackError` prints it to stderr, exits 1 and writes nothing.

- [ ] **Step 1: Write the failing tests**

```python
def test_round_trip_synthetic(self):
    blob = make_blob(a_stream=odd_stream())
    self.assertEqual(pa.build_blob(*ea.parse_blob(blob)), blob)

def test_edit_grows_file_and_shifts_rest(self):
    layout, files, zz = ea.parse_blob(make_blob())
    files["data/dir1/b_TXT"] = b"xyz" * 40
    layout2, files2, _ = ea.parse_blob(pa.build_blob(layout, files, zz))
    self.assertEqual(files2, files)

def test_edited_saved_stream_is_recompressed(self):
    layout, files, zz = ea.parse_blob(make_blob(a_stream=odd_stream()))
    files["data/dir1/a_HOB"] = b"changed" * 30
    _, files2, _ = ea.parse_blob(pa.build_blob(layout, files, zz))
    self.assertEqual(files2["data/dir1/a_HOB"], b"changed" * 30)

def test_overflow_refused(self):
    layout, files, zz = ea.parse_blob(make_blob())
    files["data/c_CFG"] = bytes(0x1000)
    with self.assertRaisesRegex(pa.PackError, "bytes over"):
        pa.build_blob(layout, files, zz)

def test_missing_file_refused(self):
    # write_tree to a temp dir, delete files/data/c_CFG, run the CLI
    # expect returncode 1, "missing file: data/c_CFG" in stderr, no output file
```

- [ ] **Step 2: Run them to see them fail** — Expected: errors loading `pack_assets`.

- [ ] **Step 3: Implement `tools/pack_assets.py`** following "Measured layout rules". Per zlib file: sha1 matches and `zz` set → the saved stream; else level set and sha1 matches → `compressobj(level, DEFLATED, 15)`; else level 9. A directory keeps its recorded sizes when every descendant file's sha1 matches, else the rules. The segment 1 `data_offset` and every offset come from the layout pass, never from the recorded ROM.

- [ ] **Step 4: Run the tests to see them pass** — Expected: `OK`.

- [ ] **Step 5: Commit** `tools/pack_assets.py tools/test_assets.py`: "Add data blob packer"

### Task 3: Real ROM, build and docs

**Files:**
- Modify: `tools/test_assets.py`, `Makefile`, `README.md`, `CLAUDE.md`, `docs/data_blob/data_blob.md`

**Interfaces:**
- Consumes: both CLIs.

- [ ] **Step 1: Write the failing test** (skipped when `rogue_squadron.z64` is absent):

```python
def test_real_rom_round_trip(self):
    blob = open(ROM, "rb").read()[ea.BLOB_START:0x1000000]
    layout, files, zz = ea.parse_blob(blob)
    self.assertEqual(len(files), 804)
    self.assertEqual(pa.build_blob(layout, files, zz), blob)
```

- [ ] **Step 2: Run it** — Expected: PASS if Tasks 1-2 follow the measured rules; if it fails, find the first differing offset and fix the rule in pack (the measurements above are the reference), not the test.

- [ ] **Step 3: Makefile.** Exclude `assets/the_data_blob.bin` from `BIN_FILES`; add `build/assets/the_data_blob.o` to `O_FILES`; add rules:
  - `assets/blob/layout.json: | tools/extract_assets.py` → `python3 tools/extract_assets.py rogue_squadron.z64 assets/blob` (only when missing, so edits are never overwritten).
  - `build/assets/the_data_blob.bin: assets/blob/layout.json tools/pack_assets.py $(shell find assets/blob/files -type f 2>/dev/null)` → `python3 tools/pack_assets.py assets/blob $@`.
  - `build/assets/the_data_blob.o: build/assets/the_data_blob.bin` → `$(LD) -r -b binary -o $@ $<`.
  `provisional.ld` stays unchanged (it names `build/assets/the_data_blob.o(.data)`).

- [ ] **Step 4: Full build from clean** — `rm -rf build/assets assets/blob && make -j10 && sha1sum build/tyler.z64`. Expected: `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`, and `assets/blob/files/data/pl_crafts/xwing_HOB` exists.

- [ ] **Step 5: Edit check** — append a byte to `assets/blob/files/data/start_CFG`, `make`, confirm the build reruns pack and the sha1 changes; restore the file, `make`, sha1 matches again.

- [ ] **Step 6: Docs.** README setup and build pipeline: the blob is unpacked to `assets/blob/` on the first `make` and packed back; edit files there to mod. CLAUDE.md setup: same in one line, and that `python3 tools/test_assets.py` runs after changing either tool. `data_blob.md`: replace the "Extracting Assets" section with the two tools, and add the measured layout rules.

- [ ] **Step 7: Commit** `Makefile tools/test_assets.py README.md CLAUDE.md docs/data_blob/data_blob.md`: "Build the data blob from extracted asset files"
