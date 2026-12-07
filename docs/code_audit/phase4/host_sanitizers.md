# Host sanitizer run (audit phase 4, step 3)

Date: 2026-12-06. Sources: commit `c40c22d` (HEAD), exported with `git archive HEAD src include` and compiled with
`--src`, because another session has uncommitted edits in `src/`. Every line number below is a HEAD line number.
Harness: `tools/audit/host/` (README there). Outputs: `~/rs64_audit/host/` in WSL (`summary.txt`, `logs/`,
`jfif_compare.txt`).

Run command (WSL, repository root):

```
bash tools/audit/host/run_host_sanitizers.sh --src ~/rs64_audit/src_head
```

Build: clang 18, `-m32 -O1 -g -fsanitize=address,undefined -fsanitize-recover=address,undefined`, log-and-continue.
No package was installed: 32-bit glibc has only its runtime here, so the harness brings its own `_start`, `atexit` /
`pthread_atfork` shims and an empty `gnu/stubs-32.h`, and links the i386 ASan runtime and the `/usr/lib32` shared
objects explicitly. No game file was modified. `asset_dma_manifest.c` (a file-scope `__asm__` data word) and
`math_vec_trig.c` (the `sqrt.s` helpers and padding words) are compiled from copies that `hostify.py` generates
outside the repository; the copies keep every line number and a `#line` directive points the reports back at the
original file.

## What ran

5755 processes, about 77 s wall time with 12 jobs.

| Suite | Code | Inputs | Result |
|---|---|---|---|
| zlib | `src/zlib/*.c`, `processAssetLoadStep` | 665 compressed ROM streams x 6 modes = 3990 runs | direct, 1..61-byte pieces, loader (4 KiB DMA), loader (0x300 DMA), loader from the middle to the end: **3325 / 3325 byte-identical** to Python `zlib.decompress`. Loader for a range ending before the end: **0 / 665 finish** (finding Z1) |
| fuzz | inflate | 665 streams x 4 mutations x 2 feeding modes = 5320 planned, 5260 ran | 11 processes stopped at a SEGV (finding Z3) |
| lookup | `find_manifest_entry` and its 3 callers | both ROM manifests: 804 files, 3216 variant probes (`1`..`4` first character), 8 missing names, directory names, 23/30-character components, a 300-character path | all 804 sizes and types right; all 3216 probes right; missing names return 0 safely; findings L1-L2 for directory and over-long names |
| jfif | `jfif_handling.c` | 61 ROM JPEGs: 295 decodes in the game's configurations (flags 0x50 / 0xD0, modes 2, 3, 4, 5, tile widths that divide the image), 158 harness-only (point-sampled chroma, non-dividing tile widths); the 295 again with 16-byte heap rounding | game configurations: **295 / 295 match** the reference decoder (mean error 0.02-1.95 per channel, inside the dither tolerance); point-sampled: 93 / 93 of the dividing ones match (mean 0.1-0.3, max 3); findings J1-J3 |
| helpers | `string_utils.c`, `cheat_codes_crc.c`, `random_numbers.c`, `math_vec_trig.c`, `vec3_matrix_utils.c` | 6 suites, 30 checks (400 string pairs at every length, 29 codes + 2048 non-codes, 600000 RNG draws, 2000 random rotations, ...) | 27 ok, 3 expected FAILs (findings H2, H3); see below |
| downscale | `downscaleImageHalfResBoxFilter` | all 319 24-bit RGB textures of the ROM's HMT files, with their pixels, + 21 synthetic sizes | 295 ok; 43 `UNSETSIZE` (the known bug, D1); 2 overruns on synthetic 1x3 / 3x1 (D2) |

Checks that passed and are worth stating:

- rs_crc32 of the 29 cheat strings equals the table in `cheat_codes_crc.c` and an independent bitwise CRC-32
  (init 0xFAC5FAC5, no final xor); every code sets only its own bit; the ICHHELD..FLYDODGE group is exclusive;
  MAESTRO and DIRECTOR are the two "allowed" codes; HALIFAX? followed by a code hands that code's CRC to
  `load_naboo_starfighter`.
- `rand` is `seed *= 0xA8351D63; return (seed >> 6) & 0x7FFF` for 6 seeds x 100000 draws, spread evenly over 15
  bits. Seed 0 is a fixed point (always 0); `rngSeed` starts at 0, and `main_game_loop.c` seeds 1 at start-up.
- `rs_strcmp`, `rs_strcasecmp`, `rs_strncmp`, `rs_strncasecmp` agree with a reference on 400 string pairs at every
  length from -1 to len+2 with no read past any string; `rs_strcpy`, `rs_strcat`, `rs_strncpy` (strncpy contract),
  `rs_tolower` (all 256 bytes) and `rs_memset` are exact.
- `sinfApprox` is an arcsine approximation, max error 6.5e-5 on [-1, 1]; `atan2Approx(s, c)` returns the angle in
  [0, 2pi) with max error 6.5e-5. The rotation builders are orthonormal and `compose*` = build then multiply.
  Quaternion to matrix, matrix to quaternion (including the trace <= 0 path through `D_main_80037840`),
  `rotateVec3ByQuat`, `quatMultiply`, `composeQuatToMat3x4`, `invertOrientationMatrix` (scaled, translated) and
  the visibility test `transformVec3ToNpcLocalWithScale` all agree with closed forms.

## Findings

Classification: **real** = a defect in the original game code (the C matches the ROM, so the ROM has it),
reachable or not as stated; **original behaviour** = a limitation of the original that is not a defect for the
shipped data; **artefact** = caused by the harness, host or shims.

### J1. JFIF chroma smoothing reads one byte past the chroma plane (real; harmless on the N64)

- Reports: heap-buffer-overflow READ of size 1, "0 bytes after" a chroma plane allocated at
  `paserJfifSOSMarker` (`jfif_handling.c:567`):
  - `buildDebrisMeshFromCells`, `jfif_handling.c:1224` (mode 2 with flag 0x10, the RGBA16 path).
  - `jfif_handling.c:1274`, `:1279` and `:1285` (the RGB path, mode 3).
- Hits: every colour image, in every game configuration where the tile is narrower than the image. That is
  870 + 240 + 111 + 111 hits. It persists with `RS64_HEAP_ROUND=1`, so the read also goes past the 16-byte rounded
  block.
- Cause:
  - The smoothing picks a horizontal neighbour with `dx = (col & 1) ? 1 : -1`, except at the edges, which it tests
    as `col != 0 && col != s->widthAlign - 1`.
  - `col` is the absolute image column (`unk7E8 + ...`), but `widthAlign` is the tile width. So the last image
    column (odd) gets `dx = +1` and reads chroma sample `W/2`, one past the row.
  - Inside a band that sample is the next row's first one (a wrong value, but in bounds). On the band's last row it
    is one byte past the plane.
  - The test was presumably meant against the image width, or `col - unk7E8`.
- Effect on the N64:
  - The read lands in the next heap block's header. The rightmost pixel column gets 3/16 of a wrong chroma value.
  - It is a read only, so nothing crashes.
  - The rest of the decode matches the reference.

### J2. JFIF decoder leaks `range54` on every image (real)

- Report: LeakSanitizer, 1408 bytes (0x580), allocated in `cloneCellBufferWithAlloc` (`jfif_handling.c:1324`)
  from `resetJfifDecodeState:288`. 748 hits: every decode, with and without heap rounding.
- Cause: `freeJfifDecodeState` (`:316`) frees `range50` (after `-= 0x100`) but never `range54`, which
  `cloneCellBufferWithAlloc` allocates. `resetJfifDecodeState` frees it only on reuse (`:284-286`).
- Effect: about 1.4 KiB plus a heap header lost per backdrop loaded through `buildFormatMessageGlyphBuffer`, unless
  the menu heap is reset between screens. That reset was not checked.

### J3. Tile widths that do not divide the image width run the decoder off the end (original behaviour; not reachable)

- Reports: heap-buffer-overflow reads at `jfif_handling.c:1089`, `:1100` (I4/I8), `:1152`, `:1173` (scaled),
  `:1198` (mode 2), `:1250`, `:1252` and `:1253` (mode 3).
- Inputs: only the "extra" configurations, a 64-pixel tile on the 160-pixel `levelNalpha` images and a 32-pixel
  tile on an 80-pixel scaled output. All 65 of those decodes differ from the reference.
- Cause: `unk7E8 += outW` stops only at `unk7E8 == width`.
- Reach: `buildFormatMessageGlyphBuffer` decodes the alpha images with half the main tile width, 32 for 64, and 32
  divides 160. A non-dividing width would need a different tile size, and none was found in code.
- Status: recorded as a precondition, not a bug.

### L1. Looking up a directory name crashes `find_manifest_entry` (real; not reachable from known callers)

- Report: `rs_strncpy` (`string_utils.c:65`) via `find_manifest_entry` (`asset_dma_manifest.c:220`), first as a
  stack-buffer-overflow, then a SEGV.
- Cause: on a directory match the code takes `strchr(var_s5, '/')` of the remaining path. For a path that ends at
  the directory that remainder is empty, so `strchr` returns NULL. Then `rs_strncpy(sp110, var_s5, NULL - var_s5)`
  copies a huge count into the 0x18-byte `sp110`. The N64 would fault the same way.
- Reach: the game's lookups name files. The texture-variant probe replaces only the first character of the last
  component, and all 3216 probes are correct.

### L2. Over-long names overflow the lookup's stack buffers (real; not reachable)

- A path component of 24 or more characters overflows `sp110[0x18]`. That shows as the UBSan index and stack
  overflow at `asset_dma_manifest.c:191` and in `rs_strncpy`.
- A path over 254 characters overflows `sp10[0x100]` in `rs_strcat` (`string_utils.c:76`, `:81`, via `:180` and
  `:182`).
- Manifest names hold at most 16 characters, and callers build paths in 0x30-0x50-byte buffers. A 23-character
  component is handled.

### Z1. A ranged read of a compressed asset that ends before the stream's end never finishes (real; latent)

- Mode `loader-mid` (offset `dsize/4`, size `dsize/4`): 0 of 665 streams finish. Example `big_cor`: total_in 8699 of
  8713, total_out 8710 = offset + size.
- Cause:
  - Once the range is written, `processAssetLoadStep` sets `avail_out = outLeft = 0` and calls
    `inflate(z, 1)`.
  - inflate keeps returning 0 (Z_OK) with no progress, and the step finishes only on a non-zero return.
  - Input is still pending, so no DMA is issued, and the request stays "busy" for ever.
- Odd-sized streams have a second effect (UBSan pointer overflow at `asset_dma_manifest.c:518`, 90 hits):
  - When the input runs out, each later cycle issues a zero-length DMA.
  - The odd-size fix-up `chunk--` turns that into `chunk = 0xFFFFFFFF`, so `avail_in` becomes 4 GiB and `srcOff`
    steps back one byte per cycle until `src + srcOff` wraps.
  - If inflate then wanted input, it would read past the 0x1000-byte bounce buffer.
- Reads from an offset to the end (`loader-tail`) and whole reads work.
- Reach: the partial reads found in the code (`text_files.c`, `voice_pool.c`, `grid_cell_cache.c`) are of
  uncompressed assets. No caller was found that reads a range of a compressed asset ending before its end.

### Z2. inflate leaks on corrupt streams (original behaviour: zlib of about 0.95-0.99)

- Reports: LeakSanitizer in fuzz runs only.
  - `inflate_blocks` (`infblock.c:139`), 842 hits: the `blens` code-length array. When the dynamic header is bad,
    the mode becomes BAD, and `inflate_blocks_reset` / `_free` free `blens` only in modes BTREE and DTREE.
  - `huft_build` (`inftrees.c:167`), 142 hits: the table is not freed when `inflate_trees_bits` fails.
- Reach: the ROM's streams are valid (665 / 665 decode), so this needs corrupt cartridge data.

### Z3. inflate writes past its 32 KiB window on some corrupt streams (original behaviour: zlib of about 0.95-0.99)

- Report: heap-buffer-overflow READ and WRITE, "0 bytes after" the 32768-byte window, in `inflate_fast`
  (`inffast.c:94`, the match copy loop), via `inflate_codes` and `inflate_blocks`. 22 hits, then 11 processes ended
  in a SEGV there.
- Cause: the inflate of this era does not validate the length and distance a corrupted Huffman table produces. The
  exact path, likely a count below the copy's minimum of 3 that underflows `c`, was not traced.
- Reach: the shipped data is valid. This only matters to anyone who feeds the game's inflate other data (mods,
  ports).

### H1. `applyCheatCodeFromInput` leaks the CRC table on the Naboo path (real)

- Report: LeakSanitizer, 1024 bytes, `make_crc32_lut` (`cheat_codes_crc.c:165`) via `applyCheatCodeFromInput:79`.
- Cause: when HALIFAX? is pending, the function returns at `:84` without the `rs_free(crc32LUT)` that the normal
  path does at the end.
- Effect: 1 KiB plus a header lost each time the second Naboo code is entered. Minor.

### H2. slerp of opposite quaternions is wrong (original behaviour)

- Input: `slerpQuaternions(q, -q, t)` (dot <= -1 + 1e-5).
- Cause: this takes the perpendicular-quaternion branch, which interpolates x, y, z (`arg3[1..3]`) but leaves w
  (`arg3[0]`) at the perpendicular's `q[3]`.
- Effect: the result is not unit length (0.12 at t = 0, 1.0 at t = 1) and is the wrong rotation even at t = 0.
  For a 10 degree z rotation, the result normalises to about 90 degrees.
- Origin: the structure matches a widely copied public slerp whose antipodal branch also loops over three
  components.
- Reach: only when two keys are exact negatives. `quatToRotationMatrix` normalises, so the effect would be one wrong
  orientation, not a crash. Callers: `model_animation.c:489`, `textured_effect_npcs.c:960/985`,
  `scripted_actor_effects.c:401`. Whether any animation data has negated neighbouring keys was not checked.

### H3. `rs_strncat` ignores its size (real; no callers)

- Report: heap-buffer-overflow WRITE at `string_utils.c:95`.
- Cause: `size` is never decremented, so the function copies the whole source. With `size <= 0` it copies one byte
  and no terminator.
- The comment in the file already calls it broken. No game code calls it.

### D1. `downscaleImageHalfResBoxFilter` stores unset sizes for 0x8000 textures (real, already in ISSUES.md section 4; not reachable)

- Inputs: 43 ROM textures with format word 0x8303 (box, moons and others). The function returns 1 and stores the
  never-set `w2` / `h2` as the new size (256x256 on the host).
- Reach:
  - The only caller with the downscale flag (2) is the sky loader (`sky_and_walker_effects.c:931`, `level/sky_*`).
  - All 277 RGB textures in the sky HMTs are 0x0303: 268 at 32x32 and 9 at 2x2.
  - So with the shipped data the bug is not reached. This answers the "asset data not checked" note in ISSUES.md
    section 4.

### D2. The downscaler overruns 1x3 and 3x1 images and divides by zero for h/2 == 2 (real; not reachable)

- The size test is `w >= 3 || h >= 3`. The output loops always write at least 2x2 pixels. So a 1x3 or 3x1 image
  (9 bytes) gets 12 bytes written: heap-buffer-overflow at `image_downscale.c:118-120`.
- For h = 4 or 5, `ystep = (f32)(h - 2) / (h2 - 2)` divides by 0. Converting that infinity to `s32` is UBSan
  float-cast-overflow at `:71`.
- The sky textures are 32x32 (and 2x2, which the size test rejects).

### M1. Out-of-range float-to-int conversions (original behaviour; not reachable as far as checked)

- `floatModulo(x, 0)` and `floatModulo(1e10, 1)`: `(s32)` of inf or 1e10, `math_vec_trig.c:741`. The game's
  divisors are constants (1, 4, 30, 180, 360). Two callers pass `timeSnapshotFiller`'s `unk1C`, not traced. World
  values / 4 stay far below 2^31.
- `floatMatrixToFixed` with a translation of 128 or more: `(s32)(t * 2^24)`, `:161`. It has no callers in C or asm.
- Both are undefined in C. On the VR4300 an out-of-range `cvt`/`trunc` to word raises an FPU exception rather than
  wrapping. That is my reading of the manual and was not tested on hardware. The host values printed in the log
  (for example -32768) mean nothing for the N64.
- Also seen, not flagged by UBSan:
  - `normalize_vector`, `vec3NormalizeInto` and `normalizeVec3` of (0,0,0) give NaN (0/0).
  - `invertOrientationMatrix` of a singular matrix gives inf / NaN.
  - `atan2Approx` returns pi/2 instead of pi/4 for (1e20, 1e20), because the squares overflow.
  - These are numeric limits of the originals.

### Harness artefacts (not game bugs)

- Endianness, handled:
  - The manifest is byte-swapped in `lookup_glue.c`.
  - `hostify.py` re-emits `.word` data as big-endian bytes, so `D_main_80000470` is `"/"`.
  - The downscaler's `((u8 *)px)[1]` picks the high byte on the host, so its pixel values are not compared.
- Earlier quick runs reported over-reads from tile widths that do not divide the image. The configuration list now
  marks those "extra" (see J3).
- The JFIF reference comparison uses a tolerance because the game smooths chroma and dithers RGBA16 (`m2`) output.
  The point-sampled variants (flag 8) are the strict check: max error 3.
- `sinf`, `cosf` and `sqrtf` are glibc's. The matrix helpers from `192E0.s` are C shims written from the assembly.

## What could not be covered, and why

- **Unset reads** (for example the downscaler's `w2` / `h2`, and the unset values in ISSUES.md sections 1 and 4).
  MemorySanitizer has no i386 runtime, and a 64-bit build is not possible because `u32` is `unsigned long`. Unset
  values show up only through their effects.
- **Code still in assembly.**
  - The matrix and vector helpers are shimmed from the assembly, not executed.
  - `zmemcpy` (192E0.s), the PI DMA and message queues are host shims.
  - Every other undefined symbol is a stub that stops the run if called. No run stopped on a stub.
- **Threads and timing.** The asset worker, PI DMA worker and message passing run single-threaded with shims, so
  races (ISSUES.md P2a) are out of reach.
- **Callers.** For each finding, reachability was judged by reading the call sites named above, not by running the
  game. In particular:
  - J2's impact depends on whether the menu heap is reset.
  - H2 depends on the animation data.
  - Z1 depends on no compressed asset being read with a range that ends early.
- **Fuzzing depth.** There were 4 mutations per stream. The 11 processes that ended at a SEGV skipped their
  remaining mutations. The JFIF decoder and the manifest parser were not fuzzed, only fed the ROM's data and the
  listed edge cases.
- **Files.**
  - Only the files named in the task were built.
  - `asset_dma_manifest.c` was built for the loader and lookup functions. Its event worker, DMA slot code and
    `mainEventQueueWorker` were not driven beyond what `processAssetLoadStep` calls.
- **libultra's `sinf` / `cosf`.** These were not built, so trig results differ in the last bits from the N64's.
