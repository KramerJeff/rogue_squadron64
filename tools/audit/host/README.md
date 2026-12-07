# Host sanitizer harness (code audit phase 4, step 3)

This harness compiles the game's portable C for the PC, as 32-bit x86 with clang and
`-fsanitize=address,undefined`, and runs it on the ROM's own data and on unit inputs. Every memory error,
undefined operation and leak that AddressSanitizer, UndefinedBehaviorSanitizer or LeakSanitizer sees is reported,
and outputs are compared against independent references where one exists. It does not change any game file. Each
game file is compiled as it is, through a generated copy when it contains MIPS-only inline assembly (see "How the
game files are compiled").

## What it covers

| Suite (`--only`) | Game code | Inputs | Checked against |
|---|---|---|---|
| `zlib` | `src/zlib/*.c` (inflate) and `processAssetLoadStep` in `src/main/asset_dma_manifest.c` | every compressed asset in the ROM (665 streams), in 6 modes: whole-buffer inflate; inflate fed 1..61 bytes at a time in and out; the asset loader with 4 KiB and 0x300-byte DMA steps; the loader reading from the middle to the end; the loader reading a range that ends before the end | Python `zlib.decompress` of the same bytes, byte for byte |
| `fuzz` | the same inflate | 4 mutated copies of every stream (bit flips, random byte runs, truncation, header flips), whole-buffer and in 29-byte pieces | no reference: sanitizer reports and output bounds only |
| `lookup` | `find_manifest_entry`, `get_asset_size_simple`, `get_asset_size_extra`, `get_manifest_entry_type` | the ROM's two real manifests: every file, the texture-variant probes the game makes (`1`..`4` in place of the first character of the name), missing names, directory names, a 30-character component, a 300-character path | the manifest sizes and types read directly from the ROM |
| `jfif` | `src/menu_overlay/jfif_handling.c` (`loadJfifAsset`, `buildDebrisMeshFromCells`, `freeJfifDecodeState`) | the ROM's 61 JPEGs, each in the output modes and tile sizes the game uses (RGBA16, RGB, I8, I4; 64x16 and 32x32 tiles; the 0x80 scaled mode) and two point-sampled variants; then the game configurations again with the game's 16-byte heap rounding | `jpeg_compare.py`, a baseline JPEG decoder written from the specification (no third-party module), with a per-mode tolerance |
| `helpers` | `string_utils.c`, `cheat_codes_crc.c`, `random_numbers.c`, `math_vec_trig.c`, `vec3_matrix_utils.c` | unit and edge cases: 20 strings in every pair, every comparison length, exact-size buffers; the 29 cheat codes and 2048 non-codes; 6 RNG seeds x 100000 draws; asin/atan2 sweeps, 2000 random rotations, quaternion round trips, slerp corners, matrix inversion, zero vectors, out-of-range float-to-int conversions | the CRC table in the source and a bitwise CRC-32; the RNG recurrence; libm and closed forms |
| `downscale` | `downscaleImageHalfResBoxFilter` in `src/main/image_downscale.c` | every 24-bit RGB texture of every HMT file in the ROM (319), with its own pixels and format word, plus 21 synthetic sizes | bytes written against the block size; the new width and height |

## How to run

In WSL, from the repository root (it writes nothing in the repository):

```
bash tools/audit/host/run_host_sanitizers.sh                 # everything: about 1.5 minutes with 12 jobs
bash tools/audit/host/run_host_sanitizers.sh --quick         # every 20th stream, every 6th image
bash tools/audit/host/run_host_sanitizers.sh --only jfif,helpers
```

Options: `--out DIR` (default `~/rs64_audit/host`, or `$RS64_HOST_OUT`; a directory inside the repository is
refused), `--rom FILE` (default `rogue_squadron.z64` at the root), `--jobs N`, `--quick`, `--only SUITES`,
`--src DIR`. `--src` compiles `DIR/src` and `DIR/include` instead of the working tree, so that line numbers match a
commit while someone else is editing; make the export on the Windows side (`git archive HEAD src include`) and
unpack it in WSL. Environment: `RS64_HALT=1` stops each process at its first ASan report (the default logs and
continues); `RS64_FUZZ_PER_STREAM` (default 4); `RS64_HEAP_ROUND=1` and `RS64_HEAP_FILL` (see `shim/heap_shim.c`);
`CLANG` (default `clang`).

Outputs, under `--out`:

- `inputs/`: what `extract_rom_inputs.py` takes from the ROM (streams and references, JPEGs, the manifests, the HMT
  RGB textures, the generated `rodata.c`). **ROM-derived data: never copy it into the repository.**
- `logs/<suite>/<input>.out|.err`: one process per input; `.out` has the `RESULT` lines, `.err` the sanitizer
  reports.
- `summary.txt`: result counts per suite and every distinct sanitizer report, keyed by its kind and the first stack
  frame in `src/` (`summarize.py`).
- `jfif_out/`, `jfif_ref/`, `jfif_compare.txt`: decoded images, reference images and the comparison table.

## Requirements and the 32-bit build

Nothing is installed. The build needs clang 18 with its i386 sanitizer runtimes (`libclang_rt.asan-i386.a`,
`asan_static`, `builtins`, `crtbegin`/`crtend`, all in clang's resource directory) and the 32-bit glibc
**runtime** in `/usr/lib32` (`libc.so.6`, `ld-linux.so.2`). The 32-bit glibc development files are not installed,
so `gcc -m32` cannot link and neither can a plain `clang -m32`. `crt32/` stands in for them: `start.S` is a
minimal `_start` that calls `__libc_start_main`, `crt_shim.c` supplies the `atexit` and `pthread_atfork` that
normally come from `libc_nonshared.a`, and `include/gnu/stubs-32.h` is the one header the 64-bit headers want. The
link (`link32` in the driver) is `-no-pie -nostartfiles -nostdlib` with the ASan archive (which already holds
UBSan) and the `/usr/lib32` shared objects named explicitly.

32-bit matters: `ultratypes.h` makes `u32` an `unsigned long`, which is 64-bit on x86-64, and the game code uses
hard-coded structure offsets, `(s32)` pointer casts and 32-bit pointer arithmetic. With `-m32` every game structure
has its N64 layout (checked: `JfifState` is 0x7F0 bytes).

## How the game files are compiled

- Flags: `-std=gnu89 -DM2CTX` (makes `INCLUDE_ASM` and `INCLUDE_RODATA` expand to nothing), the MIPS o32 type sizes
  ultratypes keys on, `-fno-builtin`, `-fno-strict-aliasing`, and warnings for the implicit declarations and
  integer/pointer conversions clang rejects by default (see ISSUES.md section 7). `asset_dma_manifest.c` gets
  `-D_MEMORY_H` because its `memcpy(void *, const void *, u32)` conflicts with ultralib's `size_t` one;
  `random_numbers.c` gets `-Drand=game_rand` so the game's `rand` cannot replace libc's inside the sanitizer
  runtime.
- `hostify.py` runs on every game file first. It replaces the approved `sqrtfAsm`, `sqrtfAsmMovable` and `fabsfAsm`
  helpers with host versions that compute the same IEEE values, drops file-scope padding words, re-emits labelled
  `__asm__` data as host `.byte` directives in the game's big-endian byte order, and keeps `.set` lines. It writes
  the copy under `build/gen/` with a `#line` directive and the same line count, so reports name the original file
  and line. It stops on any inline assembly it does not recognise.
- `shim/host_math.h` is force-included into `math_vec_trig.c`, which calls `fabs` without a prototype.
- Functions that are still assembly or live in files that are not built come from:
  - `shim/heap_shim.c`: `rs_malloc` / `rs_free` with exact-size blocks (so a read one byte past the end is
    reported), filled with 0xA5 because the game heap does not clear memory; `RS64_HEAP_ROUND=1` rounds to 16
    bytes as the game does, to tell overruns into rounding slack apart; `zmemcpy` as a byte loop.
  - `shim/os_shim.c`: message queues, PI DMA as a byte copy, cache operations as no-ops.
  - `shim/math_shim.c`: `mat3x4Multiply`, `transformVec3ByMat34`, `rotateVec3ByMat3x3`, `vec3Cross` and
    `sqrtf_recomp`, written from `asm/main/192E0.s` and `8F970.s`.
  - `harness/*_glue.c`: compiled with the game flags; they set up the globals each function needs (the manifest
    table, DMA slots, the asset loader's event, a JFIF parameter block, a texture entry) and call the code.
  - `gen_stubs.py`: every other undefined symbol becomes a stub. A function stub stops the process with
    `RESULT stub <name>`, so a path the harness did not expect is visible rather than silently skipped; a data stub
    is a 4 KiB zero block.
- `extract_rom_inputs.py` also generates `rodata.c`: the tables the C files reach through `INCLUDE_RODATA` or
  `extern` (the JPEG zigzag and AAN scale tables, the quaternion index table and the visibility test constants),
  parsed from splat's `asm/` output. That needs a split tree.

## Endianness

The N64 is big-endian and the host is not. Where it matters:

- `harness/lookup_glue.c` byte-swaps the 32-bit and 16-bit fields of the raw manifest when it installs it, as the
  game sees them after loading. Names are bytes and are not swapped.
- Compressed streams, JPEGs and HMT pixels are byte streams; they need no swap.
- `hostify.py` writes `.word` data as big-endian bytes, so `D_main_80000470` reads as `"/"` as on the N64.
- `downscaleImageHalfResBoxFilter` takes the low byte of each 16-bit sum with `((u8 *)px)[1]`, a big-endian byte
  offset. On the host that is the high byte, so the downscaler's pixel values are not compared; only its memory
  behaviour and the sizes it writes are.

## Limits

- Only code that compiles from C runs. Functions still in `INCLUDE_ASM` are stubbed (a stub call is reported) or
  replaced by a shim written from the assembly; the shims are not checked against the assembly by execution.
- `sinf`, `cosf` and `sqrtf` are glibc's, not libultra's; the game's results differ in the last bits.
- AddressSanitizer does not see reads of unset memory (that needs MemorySanitizer, which has no i386 runtime), so
  the known unset-value bugs are only shown through their effects (for example the downscaler's sizes).
- UBSan's float-to-int check reports each source location once per process.
- The asset loader and DMA run in one thread with the OS calls shimmed, so timing and thread interleaving are not
  exercised.
- Only the ROM's data and the listed synthetic inputs were tried. The fuzzing is light (4 mutations per stream).
