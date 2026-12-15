# HD Texture Pack (KTX2/ASTC) & Android Port Loader Plan

> **Goal:** Package the upscaled RGBA PNGs from `hd_src/` into a GPU-ready, mipmapped **KTX2 (`ASTC 4×4`)** archive (`rogue_hd_astc.zip`) with `tools/build_hd_pack.py`, and load it in the Android OpenGL ES 3 native port (`port/`) with zero per-frame CPU decode overhead.

**Tech Stack:**
- **Packer (PC / WSL):** Python 3 (`struct`, `json`, `zipfile`, `concurrent.futures`), `Pillow`, `numpy`, and `astcenc` (`v5.0.0` in `~/bin/astcenc`).
- **Port Loader (Android / GLES3):** C (`gnu89` / C99), OpenGL ES 3.0+ (`GL_KHR_texture_compression_astc_ldr`), minimal `ZIP_STORED` + KTX2 reader.

**Branch Topology:**
- `tools/build_hd_pack.py` and `tools/test_build_hd_pack.py` live on `claude/hd-pack-loader` (branched from `origin/master`).
- `port/` runtime changes target the native port branch (`claude/ayn-thor-native-port-d5f197`) once merged or cherry-picked together with `claude/hd-upscale`.

---

## Part 1: Offline Packer (`tools/build_hd_pack.py`)

### Why KTX2 + ASTC 4×4 in a `ZIP_STORED` Archive
- **8× smaller VRAM footprint:** `ASTC 4×4` uses 4 bpp vs. 32 bpp for `RGBA8`, with full 8-bit alpha and native hardware decoding on Adreno and Mali GPUs.
- **Zero CPU decode or mipmap generation at runtime:** Pre-generated mipmaps inside `.ktx2` upload directly via `glCompressedTexImage2D`.
- **Single-file deployment:** `ZIP_STORED` (uncompressed entries) lets the Android port index `pack.json` and read `.ktx2` slices directly by file offset without zlib decompression overhead.

### Tasks

- [x] **Task 1.1: Pure-Python KTX 2.0 writer & validator**
  - Emit the 12-byte KTX2 identifier + 68-byte header (`vkFormat = 157` for `ASTC_4x4_UNORM_BLOCK` or `37` for `R8G8B8A8_UNORM`, `typeSize`, `pixelWidth`, `pixelHeight`, `levelCount`, `supercompressionScheme = 0`), `24 * levelCount`-byte `levelIndex` (byteOffset, byteLength, uncompressedByteLength), and a valid Khronos Data Format Descriptor (DFD) for ASTC 4×4 / RGBA8.
  - Store mip levels smallest-to-largest after the DFD (8-byte aligned per KTX2 spec, `levelIndex[0]` pointing to base mip `W×H`).
  - Provide `read_ktx2_header(data)` / `verify_ktx2(data)` for `--verify` and unit tests.

- [x] **Task 1.2: Mipmap chain + alpha-bleed + `astcenc` compression**
  - Generate mip levels from `W×H` down to `1×1` using `Pillow` `LANCZOS` (bleeding RGB into `A=0` pixels per level so lower mips do not pull black fringes into cutout edges).
  - Compress each level with `astcenc -cl <in.png> <out.astc> 4x4 -medium` (configurable `-fastest`/`-fast`/`-medium`/`-thorough`), strip the 16-byte `.astc` header, and verify exact block byte length `ceil(w/4) * ceil(h/4) * 16`.
  - Support `--format rgba8` as a fast dependency-free fallback/test format.

- [x] **Task 1.3: Archive builder, `pack.json` index, incremental cache & `--verify`**
  - Read `hd_src/manifest.json` (plus `assets/png/manifest.json` if present) to record `n64_width`, `n64_height`, `gpu_width`, `gpu_height`, `scale`, `category`, `mode_s`, `mode_t`, and `levels` for every entry in `pack.json`.
  - Parallelize compression across CPU cores (`ProcessPoolExecutor` / `ThreadPoolExecutor`), cache `.ktx2` outputs in an intermediate cache dir keyed by source SHA-1 + quality/format so rebuilds are incremental, and write `ZIP_STORED` archive atomically.
  - Add `tools/test_build_hd_pack.py` covering KTX2 binary layout, DFD/levelIndex offsets, RGBA8 & ASTC round-trips, `pack.json` metadata, and `--verify` failure detection.

---

## Part 2: Android Port Loader (`port/`)

### Tasks

- [x] **Task 2.1: Decouple N64 logical size from GPU size (`port/src/gfx/gfx.h`, `port/src/gles/draw.c`)**
  - Add `u16 n64_width, n64_height;` alongside `width, height` in `Rs64GfxTexture`.
  - Populate `n64_width = side(t->uls, t->lrs)` and `n64_height = side(t->ult, t->lrt)` in `rs64_gfx_texture_for_tile()`.
  - Update `bind_textures()` in `port/src/gles/draw.c` to compute `p->tc[i]` using `n64_width` / `n64_height` so 4× HD textures map identically to the original N64 UVs.

- [x] **Task 2.2: Fix scoped TMEM hashing & skip redundant CPU decodes (`port/src/gfx/texture.c`)**
  - Replace `hash_bytes(key, tmem, 4096)` in `rs64_gfx_texture_for_tile()` with a scoped hash of only the active tile rows (`h` rows of `t->line * 8` bytes starting at `t->tmem * 8`) plus only the active `16` or `256` TLUT entries at `0x800` when `t->fmt == G_IM_FMT_CI`.
  - Check whether an HD pack entry matches the tile tag *before* allocating `tex->rgba` and running `fetch()`, avoiding per-frame CPU pixel decoding when an HD KTX2 texture is used.

- [x] **Task 2.3: Asset-path tagging from game loaders to TMEM (`texture_loader.c.patch`, `mesh_objects.c.patch`, `port/src/gfx/tmem.c`)**
  - Record `texture_data -> asset_key` (e.g. `data/.../03_...`) when `load_hmt_and_hob` / `loadTextureToMemory()` loads an HMT asset, and propagate the tag across `OP_SETTIMG` → `OP_LOADBLOCK`/`OP_LOADTILE` → `Rs64GfxTile`.
  - *Follow-up:* Add non-HMT tagging for `asset_subchunk_loading.c` / `grid_cell_cache.c` and full-frame JFIF menu backdrops in `format_text_elements.c` / `jfif_handling.c`.

- [x] **Task 2.4: `ZIP_STORED` + KTX2 reader & GLES3 compressed upload (`port/src/gfx/hd_pack.c`, `port/src/gles/draw.c`, `port/src/main.c`)**
  - Implement a self-contained C `ZIP_STORED` central-directory reader and KTX2 parser (`rs64_hd_pack_open()`, `rs64_hd_pack_load()`, `rs64_ktx2_parse()`, `rs64_ktx2_level()`), wired via `--hd-pack` / `RS64_HD_PACK`.
  - Check `GL_KHR_texture_compression_astc_ldr` and `GL_EXT_texture_filter_anisotropic` at GLES init; upload all KTX2 mip levels via `glCompressedTexImage2D` (`ASTC 4x4`) or `glTexImage2D` (`RGBA8`).
  - Enable `GL_LINEAR_MIPMAP_LINEAR` (when `filter == GL_LINEAR`) and `GL_TEXTURE_MAX_ANISOTROPY_EXT` in `bind_textures()`.
  - *Follow-up:* Add loose-PNG fallback if desired.
