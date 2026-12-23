# Star Wars: Rogue Squadron (N64) decompilation

A matching decompilation of **Star Wars: Rogue Squadron** for the Nintendo 64 (USA, version 1.0). The goal is C
source that compiles, with the original compilers, to a ROM byte-identical to the retail one:

```
sha1  ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d  rogue_squadron.z64
```

**The full build matches today.** Every function of the game's C files is in C. The ROM comes out identical at every
commit, and every change to the code has to keep it that way.

This repository contains no game code or assets from the ROM. You need your own legally obtained copy of the game.

---

## Contents

- [Progress](#progress)
- [Getting started](#getting-started)
- [How the build works](#how-the-build-works)
- [Repository layout](#repository-layout)
- [Code architecture of the game](#code-architecture-of-the-game)
- [Changing code and keeping the match](#changing-code-and-keeping-the-match)
- [Coordinating work](#coordinating-work)
- [Documentation index](#documentation-index)
- [Notes on zlib](#notes-on-zlib)
- [History and acknowledgements](#history-and-acknowledgements)

---

## Progress

Counts from the built objects, without the padding `fake_func_*` stubs. The last function, `mat3x3InverseInto`, matched
on 2026-12-12 (see [`docs/HISTORY.md`](docs/HISTORY.md)). The code's data and bss moved into C on 2026-12-13.

| Segment | C files | Functions in C | Functions in asm |
|---|---:|---:|---:|
| `main` | 70 | 1,139 | 0 |
| `zlib` (inflate only) | 8 | 27 | 0 |
| `mission_overlay` | 69 | 782 | 0 |
| `menu_overlay` | 9 | 210 | 0 |
| `cinematic_overlay` | 1 | 58 | 0 |
| **Total** | **157** | **2,216** | **0** |

The C files still pull in two kinds of generated assembly: 124 `INCLUDE_ASM` lines, all `fake_func_*` alignment
padding, and 124 `INCLUDE_RODATA` lines for read-only constants.

Not counted above, because they are not game C:

- **libultra**: Nintendo's SDK, version 2.0I, final-ROM build (`libultra_rom`), compiled with IDO 5.3 from the
  [ultralib](https://github.com/decompals/ultralib) sources: 115 files of code plus six data-only files
  (`kdebugserver`, `libm_vals`, `vitbl` and three `vimodes`), about 55 KB. It is built from source, not split
  assembly (see "How the build works").
- **Hand-written assembly** in `main`: matrix and vector math (`main/192E0`), a block with 64-bit `sd` instructions
  (`main/25480`), part of the MusyX audio engine (`main/8F970`, and its note-rate and volume/pan math in
  `main/94A80`), a block that uses branches to load the program counter (`main/9E3D0`), `__udivdi3` and `floatToInt`
  (`main/080E0`), and three collision and decryption helpers at the start of `main/level_config` (`main/6B8B0_hasm`).
- **Assets**: the data blob from ROM `0x144340` to the end of the 16 MB ROM. The build unpacks it to files and packs it
  back.

What is left to do is in [`docs/ROADMAP.md`](docs/ROADMAP.md).

### How the work has gone

- **Nov 2024 - Aug 2025**: the original author ([Taggerung](#history-and-acknowledgements)) mapped the ROM with
  splat, wrote the asset-format notes in `docs/`, and named many functions and globals.
- **Oct - Nov 2026**: the build was made to link and match, the SN compiler toolchain and the `modern-asn64.py`
  assembler shim were set up, and matching began file by file.
- **26-28 Nov 2026**: a multi-agent **breadth pass** (one worker per file, sweeping the small functions) and the
  start of a **depth pass** (near-miss drafts, the permuter, mid-sized functions). Both are run from
  [`docs/matching/`](docs/matching/HANDOFF.md).
- **28 Nov 2026**: a **port pass** brought C over from the `build-check` branch of
  [MikeSemicolonD's fork](https://github.com/MikeSemicolonD/rogue_squadron64), keeping only what matches in this build
  (logged in [`docs/HISTORY.md`](docs/HISTORY.md)).
- **29 Nov - 1 Dec 2026**: the roadmap's cleanup phases, then **giants**. Waves of four agent workers, one function
  over 800 instructions each, matched 36 giants, most in 10 to 75 minutes and mostly without the permuter. About half
  started from the fork's C, with its symbol aliases, barriers and register pins replaced by plain C. What decided
  each match is collected in the "Giants" sections of [the worker brief](docs/matching/WORKER_BRIEF.md) and
  [the hand-off](docs/matching/HANDOFF.md); each wave is logged in [`docs/HISTORY.md`](docs/HISTORY.md).
- **1-3 Dec 2026**: a **relocation drain** (`reloc_addrs.txt` lines for drafts whose code was already identical),
  permuter batches over every draft, and depth waves 13 to 15. Together they matched 64 functions, 8 of them giants,
  taking the asm count from 111 to 47 and the giants from 15 to 7. Two lessons carried the waves: read the
  compiler's RTL dumps (`.sched`, `.lreg`) before editing blind, and port the fork's version of a function first.
  Original-game bugs are now reproduced with a comment where the target shows them (listed in
  [`docs/code_audit/ISSUES.md`](docs/code_audit/ISSUES.md)).
- **3-4 Dec 2026**: depth waves 16 to 20, a round of owner decisions and a **MusyX wave**. They matched 29 functions,
  six of them giants, and moved 14 hand-written functions to `hasm` segments, taking the asm count from 47 to 4.
  `mission_overlay` and `menu_overlay` are now entirely C. The owner approved a non-volatile `sqrt.s` helper
  (`sqrtfAsmMovable`), an identical-arms branch on a real field, an always-false NULL check, and renaming
  `u64DivU64` to libgcc's `__udivdi3`. The audio code is Factor 5's MusyX, and the decompiled GameCube MusyX
  ([AxioDL/musyx](https://github.com/AxioDL/musyx)) gave `allocateSynthVoice` its original shape without any trick
  (its plan and results are in [`docs/HISTORY.md`](docs/HISTORY.md)).
- **6 Dec 2026**: the **last-four pass** matched `load_cutscene` and left three drafts; the C files that were named
  by ROM offset got descriptive names (the mapping is in [`docs/HISTORY.md`](docs/HISTORY.md)); and the **second
  code audit** ran: audit scripts in `tools/audit/`, a host sanitizer run on the ROM's own data, the message-struct
  sweep, an inventory of every matching trick (all `__asm__` aliases removed; two tricks kept with the owner's
  `TODO(revisit)`), one declaration per original object for the split structs, and every open "needs investigation"
  item settled against the shipped data. The findings are in
  [`docs/code_audit/ISSUES.md`](docs/code_audit/ISSUES.md). The owner booted the ROM in an emulator.
- **7-12 Dec 2026**: the **last three functions** matched. `macHandleActive` and `destroyCutsceneEntryEmitter` took
  owner-approved tricks built on a union-constructor clobber. `mat3x3InverseInto` took none: the open MusyX source
  has the same routine with a plain `-(a - b)`, which showed that the math file was never built with `-ffast-math`.
  Every function in the C files is now C.
- **12-14 Dec 2026**: all game data and bss moved into C, the data blob is unpacked and repacked by the build, and
  `tools/convert_images.py` writes the game's images as PNG.
- **20 Dec 2026**: the native port moved to
  [its own repository](https://github.com/KramerJeff/rogue_squadron64_port).
- **23 Dec 2026**: a **simplification pass** removed duplicate declarations, dead headers and finished tooling.

---

## Getting started

The build runs on Linux, or WSL on Windows. The commands below assume Ubuntu 24.04.

### Requirements

```sh
sudo apt install make wget python3 python3-venv binutils-mips-linux-gnu cpp-mips-linux-gnu
python3 -m venv ~/venvs/rogue_squadron64
~/venvs/rogue_squadron64/bin/pip install "splat64<0.50" m2c pyyaml
```

- **splat must be below 0.50.** The project uses 0.41.1. From 0.50, splat's overlay vram-overlap check rejects this
  yaml, because three overlays share one vram region.
- m2c is only needed if a function goes back to assembly. `tools/m2c_func.py` runs it from
  `~/venvs/rogue_squadron64/bin/m2c`, so install it in that venv.
- On WSL, create the venv in your Linux home directory. pip fails inside `/mnt/c`.
- The first `make` downloads the two SN compilers and IDO 5.3 (for libultra, from
  [ido-static-recomp](https://github.com/decompals/ido-static-recomp)) into `tools/compilers/`, and
  [wibo](https://github.com/decompals/wibo), which runs the Windows `cc1n64.exe` on Linux.
- Optional, only for the permuter tools: clone [decomp-permuter](https://github.com/simonlindholm/decomp-permuter) to
  `~/decomp-permuter`.

### Setup

1. Clone with submodules (`ultralib`, `tools/asm-processor`):
   ```sh
   git clone --recursive <this repo>
   # or, in an existing clone:
   git submodule update --init
   ```
   `.gitmodules` uses SSH URLs. Without a GitHub SSH key, point them at HTTPS in your local config
   (`git config submodule.ultralib.url https://github.com/decompals/ultralib.git`, and the same for
   `tools/asm-processor`) rather than editing `.gitmodules`.
2. Copy your ROM to the repository root as **`rogue_squadron.z64`** and check its sha1. **Never commit it.**
   `.gitignore` lists it.
3. Split the ROM:
   ```sh
   ~/venvs/rogue_squadron64/bin/splat split roguesquadron.yaml
   git checkout -- roguesquadron.ld undefined_syms_auto.txt
   ```
   splat rewrites those two tracked files on every split, so restore them straight afterwards. `asm/` and `assets/`
   are generated and not in git: split again after pulling any change to `roguesquadron.yaml`, `symbol_files/` or
   `reloc_addrs.txt`, then delete `build/src` and `build/asm` before building (`make` does not track the `.s` files
   that C files include).
4. Build and check:
   ```sh
   make -j$(nproc)
   sha1sum build/tyler.z64        # ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d
   ```
   The first `make` also unpacks the data blob into `assets/blob/` (`tools/extract_assets.py`). `make` packs it back
   (`tools/pack_assets.py`) whenever a file under it changes. Edit a file under `assets/blob/files/` and `make`
   rebuilds the ROM with it; the packer moves everything after it and rewrites the manifest. Delete `assets/blob/` to
   unpack afresh.
   `python3 tools/convert_images.py` then writes the game's textures and images as PNG files to `assets/png/`.
5. Create the reference objects that the per-function checker compares against. Do this **only straight after the
   hash matched**:
   ```sh
   python3 tools/check_func.py --snapshot      # writes build/ref/
   bash tools/check_all.sh                     # every src/**/*.c against build/ref; expect "0 failing"
   ```

The ROM is `build/tyler.z64`, the linker map is `build/tyler.elf.map`.

### WSL on a Windows checkout

If the checkout lives on the Windows side and the tools run in WSL:

- Run git on the Windows side only. Inside WSL, git refuses `/mnt/c` with "dubious ownership".
- `chmod` and `utime` fail on `/mnt/c`. The Makefile already works around this. `sed -i` prints "preserving
  permissions" warnings but still writes.
- Keep LF line endings (`core.autocrlf=false`).

---

## How the build works

```
src/<seg>/<file>.c ──mips-linux-gnu-cpp──▶ .i ──wibo cc1n64.exe (SN GCC)──▶ .s ──modern-asn64.py + mips-linux-gnu-as──▶ .o ┐
ultralib/src/**/*.{c,s} ──IDO 5.3 cc──▶ .o ──set_o32abi_bit.py, strip, objcopy──▶ build/ultralib/**/*.o ────────────────┤
asm/**/*.s (hand-written asm, data) ──mips-linux-gnu-as──▶ .o ────────────────────────────────────────────────────────────┤
assets/**/*.bin ──ld -r -b binary──▶ .o ──────────────────────────────────────────────────────────────────────────────────┤
assets/blob/** ──pack_assets.py──▶ build/assets/the_data_blob.bin ──ld -r -b binary──▶ .o ──────────────────────────────────┤
                                                                                     provisional.ld ──ld──▶ build/tyler.elf ──objcopy──▶ build/tyler.z64
```

**Compilers.** The game was built with Psy-Q / SN Systems' N64 port of GCC. Two versions are used:

- **SN GCC 2.8.1** (`cc1n64.exe` from [sn64](https://github.com/marijnvdwerf/sn64)) at `-O2` is the default.
- **SN GCC 2.7.2** (`GCC272SN0001`, from [decompme/compilers](https://github.com/decompme/compilers)) for the files
  pinned to it in the `Makefile`: most of the audio engine, the threading and frame-sync code, the renderer
  (`main/display_list_builder`, also `-O3`), the math library (`main/math_vec_trig`) and all of zlib (`-O3`).

Every function in a file is built with the same compiler and flags. A function that does not match is never fixed by
changing its file's compiler.

**Common flags**: `-G0 -mips3 -mhard-float`, with `-I include -I ultralib/include`.

**libultra.** The SDK is libultra 2.0I's final-ROM build, compiled with IDO 5.3, as Nintendo shipped it. The
`Makefile` compiles each file the linker script names (`build/ultralib/<dir>/<file>.o`) from `ultralib/src` with
ultralib's flags for version I (`makefiles/ido.mk`: `-O1`, `-O3` for `libc` and `gu`, `-mips2`, `-mips3` for `ll`
and `exceptasm`) and `-DBUILD_VERSION=VERSION_I -D_FINALROM -DF3DEX_GBI`, then applies ultralib's modern-linker
fix-ups. The 2.0I sources match the ROM byte for byte apart from relocations. One difference is handled in
`provisional.ld`: 96 zero bytes after `gu/mtxutil`. splat still writes `asm/libultra` and `asm/data/libultra` as a
reference; the build does not assemble them.

**The assembler shim.** SN's toolchain assembled the compiler output with `asn64`, which reorders instructions and
expands macros differently from GNU `as`. [`tools/modern-asn64.py`](tools/modern-asn64.py) rewrites the compiler's
`.s` to reproduce asn64's output (delay-slot filling, indexed loads through `$at`, `multu` and `sqrt.s` placement,
and so on) before passing it to `mips-linux-gnu-as`. After changing it, run `python3 tools/test_modern_asn64.py`,
then the full build and hash check.

**Dependencies.** `make` tracks headers (`build/src/**/*.d`), so a header edit rebuilds the files that include it. It
also relinks when `provisional.ld`, `undefined_funcs_auto.txt` or `undefined_syms_auto.txt` changes. It does not track
the `.s` files that C files include: after a re-split, delete `build/src` and `build/asm`. `make clean` removes the
objects, libultra's included, but leaves `build/tyler.*` and `build/ref`.

**Assembly inside C files.** Two macros in [`include/include_asm.h`](include/include_asm.h) `.include` a file that splat
wrote under `asm/nonmatchings/<segment>/<file>/`:

- `INCLUDE_ASM(folder, name)` emits a function's original instructions. Only the `fake_func_*` alignment padding
  still uses it.
- `INCLUDE_RODATA(folder, name)` emits a read-only constant. Some are read by C through an `extern`; others are
  unreferenced or padding.

**Linker script.** The build links with **`provisional.ld`**, which is maintained by hand. Nothing in the build reads
`roguesquadron.ld`: it is the file splat writes its own script to. The tracked copy is not fresh splat output (it has
the hand-added `*_BASEROM_START` / `*_ROM_SIZE` overlay symbols, which a split drops), so restore it after every split.

**Native port.** The port (AYN Thor and desktop) lives in its own repository,
[rogue_squadron64_port](https://github.com/KramerJeff/rogue_squadron64_port), which builds on this decompilation. This
repository holds only the matching decompilation.

---

## Repository layout

| Path | What it holds |
|---|---|
| `src/<segment>/<name>.c` | Game source, one file per original translation unit, named for what it mostly contains. Segments are `main`, `zlib`, `mission_overlay`, `menu_overlay` and `cinematic_overlay`. Until 2026-12-06 most files were named by ROM offset; the "File renames" section of [`docs/HISTORY.md`](docs/HISTORY.md) maps every new name to its offset. |
| `include/<segment>/<file>.h` | Prototypes and local types for each source file. |
| `include/*.h` | Game-wide types and globals (`common_types.h`, `common_variables.h`, `player.h`, `hud.h`, `dat.h`, `hob.h`, `levels.h`...). `common.h` provides `INCLUDE_ASM` / `INCLUDE_RODATA`, so include `PR/ultratypes.h` and others yourself. `asm_helpers.h` holds the only three inline-assembly helpers. |
| `roguesquadron.yaml` | The splat config: every segment and subsegment boundary in the ROM. |
| `undefined_syms_auto.txt`, `undefined_funcs_auto.txt` | Addresses the linker assigns to names that no object defines. |
| `symbol_files/*.txt` | Names and addresses of functions and globals, one file per segment, plus `ignored_symbols.txt`. |
| `reloc_addrs.txt` | Relocation overrides for splat (for example to pair a `%hi`/`%lo` correctly). |
| `provisional.ld` | The hand-maintained linker script used by the build. |
| `Makefile` | The build, including the per-file compiler pins. |
| `tools/` | Build, check and asset tools (see [the tool table](#changing-code-and-keeping-the-match)). |
| `ultralib/` | Submodule: decompiled libultra. The build compiles libultra from its sources, and the game code uses its headers. |
| `docs/` | File-format and game-system notes, plus the matching-pass procedures. |
| `asm/`, `assets/` | **Generated** by splat. Not in git. Never edit by hand: fix the yaml or symbol files and split again. Game data and bss are defined in the C files; `asm/data` is built only for the hand-written segments and `main/381C0`. |
| `build/` | Build output. `build/ref/` holds the reference objects for `check_func.py`. |

---

## Code architecture of the game

### ROM and memory map

| ROM range | Segment | RAM (vram) | Contents |
|---|---|---|---|
| `0x000000` | header | | ROM header |
| `0x000040` | boot | `0xA4000040` | IPL3 boot code |
| `0x001000` | entry | `0x80000400` | entry point |
| `0x001040`-`0x0A5D30` | **main** | `0x80000440` | The resident code: engine, game systems, audio, zlib and libultra |
| `0x0A5D30`-`0x10C2D0` | **mission_overlay** | `0x800A5130` | In-mission gameplay |
| `0x10C2D0`-`0x1346C0` | **menu_overlay** | `0x800A5130` | Front end: menus, hangar, craft select, intro crawl |
| `0x137580`-`0x142D90` | **cinematic_overlay** | `0x800A5130` | Cutscene playback |
| `0x144340`-`0x1000000` | the data blob | | All assets (see [`docs/data_blob`](docs/data_blob/data_blob.md)) |
| | main bss | `0x8010D200`, size `0x47490` | Main segment's zero-initialised data |

The three overlays share one region of RAM directly after `main` (splat's `exclusive_ram_id: 800A5130_overlay`).
Only one is loaded at a time. `loadOverlay` in `main/overlay_loading` DMAs the requested overlay (0 = mission, 1 = menu,
2 = cinematic) from ROM and clears its bss, using the `*_BASEROM_START` / `*_ROM_SIZE` / `*_BSS_*` symbols from
`provisional.ld`. Overlay code calls into `main` freely. `main` calls overlay code through function pointers, for
example the NPC update functions that `setupNpcUpdateFunctions` (`0x800653B4`) installs, and the per-level objective
tables.

### Systems in `main`

`main` is laid out roughly by subsystem. Many files mix several jobs, so the table groups them by what they do.
Names describe behaviour, not the original source names, except where the code is a known SDK (libultra, zlib,
Factor 5's MusyX, the IJG JPEG decoder, GSM 06.10), which keeps the SDK's names. The naming waves of 2026-12-06/07
(`docs/HISTORY.md`) named nearly every global, function, parameter and header field; every `.c` file opens with a
comment saying what it does. A few file names are older than that and say less than the file's top comment: see the
notes below the tables.

| Area | Files (examples) | What is there |
|---|---|---|
| Boot, threads, video | `overlay_loading`, `boot_threads`, `vi_mode_timing`, `video_scheduler`, `main_game_loop` | Overlay loading, idle and video threads, VI mode, the retrace and SP task scheduler threads, frame sync, `mainGameLoop` |
| Memory and DMA | `main_heap`, `asset_dma_manifest`, `pi_dma_worker`, `service_workers`, `display_list_builder` (part) | The game's heap allocator, the eight DMA "slots" that stream data from ROM in chunks, the PI DMA worker, a registry of service threads |
| Assets | `asset_dma_manifest`, `dat_file_loading`, `asset_subchunk_loading`, `text_files`, `mesh_objects`, `resource_tracking`, `texture_loader` | Finding entries in the data blob manifest, loading and relocating assets, DAT level files, HMT textures and HOB models, text files, images, the texture lookup tables |
| Rendering | `display_list_builder` (gcc 2.7.2 `-O3`), `192E0` (asm), `math_vec_trig`, `matrix_frame_math`, `vec3_matrix_utils` | Scene graph nodes, mesh and material display lists, scene lights, the vertex cache, matrix and vector math, fast sin/atan approximations |
| Terrain and grid | `terrain_grid_raster`, `grid_layer`, `grid_cell_cache`, `grid_cell_mesh` | The HMP height-map tile grid: streaming grid cells by distance, LOD, triangle scan conversion |
| NPCs and objects | `npc_slots`, `npc_spawn_groups`, `sky`, `lookup_tables_asset_load`, `craft_npc_spawning`, `world_devastator`, `heavy_mech_effects`, `debris_npcs` | NPC slot allocation and dispatch, particle pools, lookup tables of display objects, craft records, specific NPC behaviours (vortex, shield generator, water spray) |
| Players and crafts | `effect_objects`, `player_struct_init`, `font_and_player_anim`, `level_config`, `craft_npc_spawning` | Player and vehicle state, character and craft animation channels, fonts and texture sets |
| Animation | `animation_phase_pools`, `model_animation`, `model_projection_helpers` | Animation phase pools, texture animation, model animation slots, easing helpers |
| Input | `controller_si_polling`, `controller_input`, `cheat_codes_crc` | Controller polling, the Rumble Pak, button state, cheat code entry (CRC32 based) |
| Save data | `save_eeprom_pak`, `game_settings_save` | Controller Pak, settings, high scores, account unlocks |
| Audio (MusyX) | `audio_listener_snd_load`, `speech_playback`, `musyx_synth`, `8F970` (asm), `song_sequencer`, `snd_file_parsing`, `streamed_voices_3d_audio`, `voice_pool`, `voice_decode` | Factor 5's MusyX engine: synth voices, the sound macro interpreter, the song sequencer, 3D emitters and the listener; speech streamed from ROM and decoded with GSM 06.10 (`voice_decode`), and voice subtitles (`voice_subtitles`) |
| Debug | `render_mode_profiler`, `debug_text` | A profiler bar overlay and a debug text renderer |
| Libraries | `string_utils`, `080E0`, `src/zlib/` | `rs_str*` string helpers, integer and float helpers, zlib inflate |

### `mission_overlay`: in-level gameplay

Flight physics (`player_craft_physics` and one file per player craft, `player_xwing` to `player_naboo_starfighter`), weapons and secondary weapons, targeting and turning (`npc_actor_helpers`), the HUD and
radar (`hud_and_pause_menu`, `radar_display`, `hud_targeting`), controller input and demo playback (`input_and_demo_playback`), the NPC types (`npc_*`), in-level music cues and music zones (`song_slots_cues`, `music_zones`),
mission flow and cleanup (`mission_flow`: a mode plus event-request bits), and mission objectives. Each level has its own objective script in
`level_objective_handling/lv_*.c` (`lv_0` Mos Eisley to `lv_k` the AT-ST level; functions `lvN_*`, globals `gLv<N>*`), reached through the
per-level `LevelObjectiveScript` table (see [`docs/mission_objectives`](docs/mission_objectives/mission_objectives.md), which lists the
level of each file and how to read a script).

### `menu_overlay`: the front end

The hangar and craft select (`hangar_scene`), the bridge level select (`bridge_level_select`), the menu screens
(`menu_screens`: main menu, settings, save slots and the letter wheel, the concert hall, credits, mission results), the
per-screen boot configs, unlocks and the level chooser (`menu_init_and_unlocks`), medals and rank (`medals_and_rank`),
the backdrop JPEG decode worker, screen fade and drop shadows (`format_text_elements`), the JFIF image decoder
(`jfif_handling`, with IJG names), and the mission intro crawl (`intro_crawl`). [`docs/menus`](docs/menus/menus.md)
describes them.

### `cinematic_overlay`: cutscenes

One file, `cutscene_player`: loading a cutscene file, spawning its objects, the per-frame loop, the X-wing wing moves,
particle emitters and the cutscene audio, plus two special cutscenes, the boot logos and the ending with its medal
tier. Cutscene files are described in [`docs/cutscenses`](docs/cutscenses/cutscenes.md).

### Assets

All assets are in one blob that the game reads through a manifest. It holds level DAT files (object placement and
level data), HMP height maps, HMT textures, HOB models, text, images, songs, and the `*_SND` sound banks. Many
entries are zlib-compressed, which is why zlib is in the game. The formats are documented in `docs/`; most of them
match the PC version that [ReRogue](https://github.com/dpethes/rerogue) describes.

---

## Changing code and keeping the match

Every function is in C, so the daily work is editing C without changing the ROM. The tools run in Linux or WSL.

**Check and build**

| Command | What it does |
|---|---|
| `python3 tools/check_func.py <file.c> [func ...]` | Compiles the file in a temp dir (never touches `build/`) with the Makefile's compiler and flags for it. Prints `MATCH`, `asm` or `DIFF score=N` per function, a diff for each function named, any `PROBLEM:` lines, then `OBJECT MATCH` or `OBJECT DIFFERS`. `-d` diffs every mismatch; `--cc 272\|281`, `--opt O2\|O3`, `--cflags=...` and `<func> --try-compilers` are for experiments |
| `python3 tools/check_func.py --snapshot` | Rewrites `build/ref/` from `build/`. Only straight after the hash matched |
| `bash tools/check_all.sh [file.c ...]` | `check_func.py` over every C file, 10 at once (`JOBS=N` changes that) |
| `python3 tools/data_queue.py --check` | Fails on a C-defined symbol that `undefined_syms_auto.txt` or `undefined_funcs_auto.txt` still assigns, and on a stale file in `asm/data`. Run it after a re-split or a change to data, symbols or the linker script |
| `python3 tools/audit/audit.py all\|warnings\|analyze\|gcc\|decls [file.c ...]` | The code audit's static passes (Clang warnings, the Clang analyzer, GCC `-Wmaybe-uninitialized`, declarations compared across files). Writes to `~/rs64_audit/`; see `docs/code_audit/ISSUES.md` section 10 |
| `bash tools/audit/host/run_host_sanitizers.sh` | Runs the portable C on the PC under ASan and UBSan ([its README](tools/audit/host/README.md)) |

**Names and assets**

| Command | What it does |
|---|---|
| `python3 tools/rename_symbols.py old=new ...` | Renames a global or function in the symbol files, source, headers and docs. How to apply one: [`docs/ROADMAP.md`](docs/ROADMAP.md#how-a-rename-is-applied) |
| `python3 tools/naming_progress.py [--top N] [--files <file.c ...>]` | Counts the names still generated (`D_*`, `func_*`, `unkXX`, `argN`) |
| `python3 tools/extract_assets.py`, `tools/pack_assets.py` | Unpack and pack the data blob. `make` runs both |
| `python3 tools/convert_images.py` | Writes the game's images to `assets/png/` |

**Tests**

| Command | Run it after changing |
|---|---|
| `python3 tools/test_modern_asn64.py` | `tools/modern-asn64.py` (then the full build and hash) |
| `python3 tools/test_check_func_data.py` | `tools/check_func.py` |
| `python3 tools/test_data_queue.py` | `tools/data_queue.py` |
| `python3 tools/test_assets.py` | `tools/extract_assets.py` or `tools/pack_assets.py` |
| `python3 tools/test_convert_images.py` | `tools/convert_images.py` |

**Only if a function goes back to assembly.** These have no input today.

| Command | What it does |
|---|---|
| `python3 tools/match_queue.py [file.c]` | Files with functions left, or one file's remaining functions, smallest first |
| `python3 tools/m2c_func.py <file.c> <func>` | First-draft C from [m2c](https://github.com/matt-kempster/m2c), using the file's own types as context |
| `python3 tools/depth_queue.py [--drafts\|--by-file]` | Near-miss drafts by score, and functions of 201-800 instructions with no draft |
| `python3 tools/try_enable_drafts.py <file.c>\|--all` | Switches on every draft that now matches, keeping it only if the file stays `OBJECT MATCH` |
| `python3 tools/permute_func.py <file.c> <func> --run 900 -j 2 --stop-on-zero` | [decomp-permuter](https://github.com/simonlindholm/decomp-permuter) on one function |
| `python3 tools/permute_drafts.py [file.c ...] --time 600 --parallel 6` | The permuter over every `NON_MATCHING` draft. Writes nothing into the repo |
| `python3 tools/permuter_best.py <func> [--diff]` | The best permuter candidate for a function |
| `python3 tools/audit/check_drafts.py` | Compiles every `NON_MATCHING` draft and checks the score in its comment |

The loop:

1. Read `docs/matching/reports/<file>.md` if there is one: it lists what was tried and the local structs.
2. Edit the C and run `check_func.py <file.c>`. The file is done when it ends in **`OBJECT MATCH`**.
3. After any change outside `src/` (headers, yaml, symbols, linker script, Makefile), run the full build, the hash
   check and `check_all.sh`.

Rules:

- **Declarations.** Declare a global or function once, in its owner's header, and include that header instead of
  repeating the line in a C file. To fix a header, re-check every file that includes it with `check_all.sh`. No shared
  header is known to be wrong today ([`docs/code_audit/ISSUES.md`](docs/code_audit/ISSUES.md) section 6).
- **No inline assembly** in C functions. The exceptions are `sqrtfAsm` and `sqrtfAsmMovable` (a bare `sqrt.s` without
  the NaN check, volatile or not) and `fabsfAsm`. They are defined once, in
  [`include/asm_helpers.h`](include/asm_helpers.h), and described in the worker brief. Never define symbols or data in
  an `__asm__` block to work around a relocation: that is a fix for the symbol files or yaml.
- **Wrong symbols or relocations** (an unpaired `%lo`, a symbol that should be `gPlayers + 4`) are fixed in
  `symbol_files/` or `reloc_addrs.txt` followed by a fresh split. Never edit `asm/` by hand.
- **Original-game bugs are reproduced, with a comment** (owner decision, 2026-12-01). When the target assembly shows
  that the original reads an unset value, skips a check or reads past a table, write C that does the same and say so:
  `// original game bug, kept to match: <what>`. This covers only behaviour you can point to in the target assembly.
  It does not allow reading an unset variable to steer register allocation, and it never allows inline assembly or
  `__asm__` aliases. List each one in `docs/code_audit/ISSUES.md` section 4.
- **Rodata.** Each file owns its read-only data. Write real literals (`0.5f`, `"fonts/%s"`) and real `switch`
  statements. If the compiler now emits something itself, delete its `INCLUDE_RODATA` line. `check_func.py` reports a
  `.rodata` size problem when this is wrong.
- Do not rename functions or globals in a matching change. Leave `fake_func_*` `INCLUDE_ASM` lines alone: they are
  alignment padding.

If a function has to go back to assembly, restore its `INCLUDE_ASM` line and keep the draft under it in exactly this
shape. The tools parse it, so use one comment line and no nested `#if`. Any `INCLUDE_RODATA` symbol that the assembly
references must stay too, with an `extern` for the C that uses it:

```c
INCLUDE_ASM("asm/nonmatchings/main/XXXXX", someFunction);

#if 0
// NON_MATCHING: score N - <what still differs>
void someFunction(void) { ... }
#endif
```

Matching tips for these compilers (register allocation, scheduling, inlining, `do { } while (0)`, gcc 2.7.2's
aliasing rules, rodata padding) are in [`docs/matching/WORKER_BRIEF.md`](docs/matching/WORKER_BRIEF.md). The hand-off
([`docs/matching/HANDOFF.md`](docs/matching/HANDOFF.md)) also lists what is known not to work.

### Commits

Work on a branch. Commit one file's matching work at a time, with its report if it has one, after `check_func.py`
gives `OBJECT MATCH`:

```
Match 9 NPC query and cue dispatch functions in main/npc_cues_emitters
```

---

## Coordinating work

- Large matching passes are run by an orchestrating session that hands one file to each worker agent. The procedure,
  prompt templates and costs are in [`docs/matching/HANDOFF.md`](docs/matching/HANDOFF.md). What is left to do is in
  [`docs/ROADMAP.md`](docs/ROADMAP.md).
- While anyone is editing source in the same checkout, do not run `make`, `splat`, `check_func.py --snapshot`,
  `try_enable_drafts.py` or the permuter batch. A half-edited file would be built into the ROM, or worse,
  snapshotted as the reference that every later check compares against.
- [`CLAUDE.md`](CLAUDE.md) holds the same rules in the form AI coding agents read.

---

## Documentation index

The notes in `docs/` come from reverse engineering the game. Read them before guessing at a struct layout. Many
folders also contain small C utilities for extracting the format they describe, or annotated m2c output of the
functions involved.

**File formats**

| Folder | Topic |
|---|---|
| [`data_blob`](docs/data_blob/data_blob.md) | The asset blob, its segment and block headers, the manifest, asset extraction |
| [`dat_files`](docs/dat_files/dat_file.md) | Level DAT files: spawn points, props, item names |
| [`hmp_files`](docs/hmp_files/hmp.md) | HMP terrain height maps, with a PNG converter |
| [`hmt_files`](docs/hmt_files/hmt_files.md) | HMT texture files |
| [`hob_files`](docs/hob_files/hob_files.md) | HOB model files, with annotated X-wing, radar dish and destroyed-building examples |
| [`image_files`](docs/image_files/image_files.md) | Images with full and partial headers |
| [`model_animations`](docs/model_animations/model_animations.md) | Model animation data |
| [`snd_files`](docs/snd_files/snd_files.md) | The `pool`, `proj`, `sdir` and `samp` sound banks |
| [`text_files`](docs/text_files/text_files.md) | Text files and their masking, with an unmasking script |
| [`cutscenses`](docs/cutscenses/cutscenes.md) | Cutscene files, with an annotated level 0 intro |

**Game systems**

| Folder | Topic |
|---|---|
| [`dma_slots`](docs/dma_slots/dma_slots.md), [`dma_linked_list`](docs/dma_linked_list/dma_linked_list.md) | How the game streams data from ROM |
| [`npc_stuff`](docs/npc_stuff/npc_stuff.md) | NPC contexts and their update functions |
| [`hud_stuff`](docs/hud_stuff/hud_stuff.md) | HUD element structs |
| [`menus`](docs/menus/menus.md) | Menu screens and their structs |
| [`mission_objectives`](docs/mission_objectives/mission_objectives.md) | Objective handles and the per-level objective tables |
| [`controller_stuff`](docs/controller_stuff/controller_stuff.md) | Controller settings |
| [`hand_written_asm`](docs/hand_written_asm/hand_written_asm.md) | The seven hand-written assembly blocks in `main` |
| [`save_data`](docs/save_data/save_data.md) | Save data and medal info |
| [`cheat_codes`](docs/cheat_codes/cheat_codes.md) | Cheat codes, their CRC32 check, and the Naboo Starfighter unlock |
| [`subtitles`](docs/subtitles/subtitles.md) | Voice subtitles |
| [`unsorted_thoughts`](docs/unsorted_thoughts/unsorted_thoughts.md) | Everything else |

**Process**

| Folder | Topic |
|---|---|
| [`ROADMAP.md`](docs/ROADMAP.md) | What is left to do, and the gate every wave passes |
| [`HISTORY.md`](docs/HISTORY.md) | What was done, wave by wave, with the lessons and the file-rename mapping |
| [`matching`](docs/matching/HANDOFF.md) | How to match a function (`WORKER_BRIEF.md`), how to run workers (`HANDOFF.md`), and a report per file in `reports/` |
| [`code_audit`](docs/code_audit/ISSUES.md) | Open code issues (C that matches the ROM but breaks C rules, bugs from the original game), with the audit reports |
| [`mips_to_c`](docs/mips_to_c/mips_to_c.md) | Notes on using m2c (from before `tools/m2c_func.py`) |

Some of the older notes predate the matching build and use address names such as `func_800653B4`. Search
`symbol_files/` for the address (`0x800653B4`) to find the current name (`setupNpcUpdateFunctions`).

---

## Notes on zlib

The game contains the **inflate** half of zlib only. It decompresses assets and never needs to compress anything.
All of it is now matched in `src/zlib/`, built with gcc 2.7.2 at `-O3`.

Which zlib release it came from is still unclear, because parts of the code point to different versions:

- `inflate_trees_free` has two `while` loops, as in zlib 0.99. Version 0.93 has one. So it can't be earlier
  than 0.99.
- `zcalloc` lacks an `if` statement that zlib 0.99 added. So it can't be later than 0.95.
- `inflate_blocks_reset` has been inlined heavily: there are far fewer calls to it than the zlib source would
  produce.
- The version string in the ROM, which `inflateInit2_` checks the caller's against, is `"f5"` rather than a zlib
  version number. Factor 5 seems to have kept its own copy.

---

## History and acknowledgements

The project was started in November 2024 by **Taggerung**, who split the ROM with splat, worked out most of the
asset formats in `docs/`, and named a large part of the code. Their original README, written before the build
could match, is in the git history.

[Michael Frye](https://github.com/MikeSemicolonD) contributed function names from
[his fork](https://github.com/MikeSemicolonD/rogue_squadron64), and is also working on a
[recompilation of the game](https://github.com/MikeSemicolonD/RogueSquadron64Recomp). See
[CONTRIBUTORS.md](CONTRIBUTORS.md).

Tools and resources this project depends on:

- [**ReRogue**](https://github.com/dpethes/rerogue): specifications of the game's file formats (images, models,
  text, terrain), written for the PC version. Its `doc/` spec files are close enough to the N64 data to have been
  invaluable.
- [**splat**](https://github.com/ethteck/splat): splits the ROM into code, data and assets.
- [**m2c**](https://github.com/matt-kempster/m2c): the MIPS-to-C decompiler that produced first drafts.
- [**decomp-permuter**](https://github.com/simonlindholm/decomp-permuter): randomly rewrites near-miss C to find
  matching register allocation and scheduling.
- [**ultralib**](https://github.com/decompals/ultralib): the decompiled libultra. The build compiles libultra from
  its sources; it also provides the headers.
- [**ido-static-recomp**](https://github.com/decompals/ido-static-recomp): IDO 5.3 for Linux, which compiles
  libultra.
- [**sn64**](https://github.com/marijnvdwerf/sn64) and [**decompme/compilers**](https://github.com/decompme/compilers):
  the SN GCC 2.8.1 and 2.7.2 compilers.
- [**wibo**](https://github.com/decompals/wibo): runs the Windows-only compilers on Linux.
- [**asm-processor**](https://github.com/simonlindholm/asm-processor): included as a submodule.
- [**Project64**](https://www.pj64-emu.com/) and its debugger and memory viewer: used heavily while working out how
  the game behaves.
- [**pigz**](https://zlib.net/pigz/): compresses and decompresses raw zlib streams, which is essential for
  extracting assets.
- [**spng**](https://libspng.org/): used by the small C utilities in `docs/` that write PNGs. The
  [PNG specification](https://www.w3.org/TR/png-3/) covers what `tools/convert_images.py` writes itself.
