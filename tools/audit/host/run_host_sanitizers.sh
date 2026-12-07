#!/usr/bin/env bash
# Host-compiled sanitizer run (code audit phase 4, step 3). Run in WSL from anywhere:
#
#   bash tools/audit/host/run_host_sanitizers.sh [--out DIR] [--rom FILE] [--jobs N] [--quick] [--only SUITES]
#                                                   [--src DIR]
#
# Builds the game's portable C (zlib inflate, the asset loader, the JFIF decoder, string/CRC/math/RNG helpers,
# the image downscaler) as 32-bit x86 with clang -fsanitize=address,undefined, drives it with the ROM's assets
# and unit inputs, and writes everything under --out (default ~/rs64_audit/host). Nothing is written in the repo.
#
# SUITES (comma list for --only): zlib, fuzz, lookup, jfif, helpers, downscale. Default: all.
# --quick runs a sample of the zlib streams and JFIF configurations.
# --src DIR compiles the game files from DIR/src and DIR/include instead of the working tree (for example a
# `git archive HEAD src include` export, so the line numbers in the reports match a commit). Default: the repo.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../.." && pwd)"
OUT="${RS64_HOST_OUT:-$HOME/rs64_audit/host}"
ROM="$REPO/rogue_squadron.z64"
SRCROOT="$REPO"
JOBS="$(nproc)"
QUICK=0
ONLY="zlib,fuzz,lookup,jfif,helpers,downscale"
FUZZ_PER_STREAM="${RS64_FUZZ_PER_STREAM:-4}"

while [ $# -gt 0 ]; do
    case "$1" in
        --out) OUT="$2"; shift 2 ;;
        --rom) ROM="$2"; shift 2 ;;
        --jobs) JOBS="$2"; shift 2 ;;
        --quick) QUICK=1; shift ;;
        --only) ONLY="$2"; shift 2 ;;
        --src) SRCROOT="$(cd "$2" && pwd)"; shift 2 ;;
        *) echo "unknown argument $1" >&2; exit 2 ;;
    esac
done

mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd -P)"
REPO_REAL="$(cd "$REPO" && pwd -P)"
case "$OUT/" in
    "$REPO_REAL"/*) echo "refusing to write outputs inside the repository ($OUT)" >&2; exit 2 ;;
esac
want() { case ",$ONLY," in *",$1,"*) return 0 ;; *) return 1 ;; esac; }

BUILD="$OUT/build"
INPUTS="$OUT/inputs"
LOGS="$OUT/logs"
rm -rf "$BUILD" "$LOGS"
mkdir -p "$BUILD/obj" "$BUILD/gen" "$LOGS"

CLANG="${CLANG:-clang}"
RT="$("$CLANG" -print-resource-dir)/lib/linux"
LIB32=/usr/lib32
for f in "$RT/libclang_rt.asan-i386.a" "$LIB32/libc.so.6" "$LIB32/ld-linux.so.2"; do
    [ -e "$f" ] || { echo "missing $f: the i386 sanitizer runtime or 32-bit glibc is not installed" >&2; exit 1; }
done

# ---------------------------------------------------------------------------------------------------------------
# Flags
# Log and continue: every report is printed and the run goes on, so one bad read does not hide the next one or
# the output comparison. RS64_HALT=1 stops at the first ASan report instead.
SAN="-fsanitize=address,undefined -fsanitize-recover=address,undefined -fno-omit-frame-pointer"
COMMON="-m32 -O1 -g -fno-pic $SAN -fno-strict-aliasing -idirafter /usr/include/x86_64-linux-gnu -idirafter $HERE/crt32/include"
# Game files: the Makefile's include paths and defines, M2CTX so INCLUDE_ASM / INCLUDE_RODATA expand to nothing,
# the MIPS o32 type sizes ultratypes.h keys on, and no builtins (the game declares its own memcpy/strlen/rand).
GAME="$COMMON -std=gnu89 -DM2CTX -D_LANGUAGE_C -D_MIPS_SZLONG=32 -D_MIPS_SZINT=32 -D_MIPS_SZPTR=32 -fno-builtin \
  -I$SRCROOT/include -I$REPO/ultralib/include -Wno-int-conversion -Wno-implicit-function-declaration \
  -Wno-incompatible-pointer-types -Wno-incompatible-function-pointer-types -Wno-int-to-pointer-cast \
  -Wno-pointer-to-int-cast -Wno-return-type -Wno-unused-value -Wno-pointer-sign"
HOST="$COMMON -std=gnu11 -I$HERE/harness -Wall -Wno-unused-parameter"

export ASAN_OPTIONS="detect_leaks=1:abort_on_error=0:halt_on_error=${RS64_HALT:-0}:symbolize=1:print_summary=1:detect_stack_use_after_return=1"
export UBSAN_OPTIONS="print_stacktrace=1:report_error_type=1:halt_on_error=0"
export LSAN_OPTIONS="report_objects=1"

cc_game() { # src obj [extra flags...]
    local src="$1" obj="$2"; shift 2
    # Game sources go through hostify.py first: it replaces the MIPS-only inline assembly (sqrt.s / abs.s helpers,
    # file-scope data words) with host equivalents in a copy under build/gen and copies other files unchanged.
    # A #line directive keeps every report pointing at the original file and line.
    case "$src" in
        "$SRCROOT"/src/*)
            local gen="$BUILD/gen/$(echo "${src#"$SRCROOT"/src/}" | tr '/' '_')"
            python3 "$HERE/hostify.py" "$src" "$gen" || exit 1
            src="$gen" ;;
    esac
    "$CLANG" $GAME "$@" -c "$src" -o "$obj" 2> "$obj.warn" || { cat "$obj.warn" >&2; exit 1; }
}
cc_host() {
    local src="$1" obj="$2"; shift 2
    "$CLANG" $HOST "$@" -c "$src" -o "$obj" || exit 1
}
link32() { # out objs...
    local out="$1"; shift
    "$CLANG" -m32 -no-pie -nostartfiles -nostdlib -o "$out" \
        "$BUILD/obj/start.o" "$RT/clang_rt.crtbegin-i386.o" "$@" "$BUILD/obj/crt_shim.o" \
        -Wl,--whole-archive "$RT/libclang_rt.asan-i386.a" -Wl,--no-whole-archive \
        "$RT/libclang_rt.asan_static-i386.a" \
        "$LIB32/libc.so.6" "$LIB32/libm.so.6" "$LIB32/libpthread.so.0" "$LIB32/libdl.so.2" "$LIB32/librt.so.1" \
        "$LIB32/libgcc_s.so.1" "$LIB32/ld-linux.so.2" "$RT/libclang_rt.builtins-i386.a" \
        "$RT/clang_rt.crtend-i386.o" -Wl,-dynamic-linker,/lib/ld-linux.so.2 -Wl,--export-dynamic
}
stub_and_link() { # out objs...
    local out="$1"; shift
    python3 "$HERE/gen_stubs.py" "$BUILD/gen/$(basename "$out")_stubs.c" "$@" "$BUILD/obj/heap_shim.o" \
        "$BUILD/obj/host_util.o" > /dev/null
    cc_host "$BUILD/gen/$(basename "$out")_stubs.c" "$BUILD/obj/$(basename "$out")_stubs.o" -w
    link32 "$out" "$@" "$BUILD/obj/heap_shim.o" "$BUILD/obj/host_util.o" "$BUILD/obj/$(basename "$out")_stubs.o"
}

# ---------------------------------------------------------------------------------------------------------------
echo "== inputs"
python3 "$HERE/extract_rom_inputs.py" --rom "$ROM" --repo "$REPO" --out "$INPUTS"

echo "== build"
"$CLANG" -m32 -c "$HERE/crt32/start.S" -o "$BUILD/obj/start.o"
"$CLANG" -m32 -O1 -c "$HERE/crt32/crt_shim.c" -o "$BUILD/obj/crt_shim.o"
cc_host "$HERE/shim/heap_shim.c" "$BUILD/obj/heap_shim.o"
cc_host "$HERE/harness/host_util.c" "$BUILD/obj/host_util.o"
cc_game "$INPUTS/rodata.c" "$BUILD/obj/rodata.o"

# zlib + the asset loader (also needed by the lookup harness)
ZOBJS=()
if want zlib || want fuzz || want lookup; then
for f in "$SRCROOT"/src/zlib/*.c; do
    o="$BUILD/obj/zlib_$(basename "$f" .c).o"; cc_game "$f" "$o"; ZOBJS+=("$o")
done
# asset_dma_manifest.c declares memcpy with a u32 length; ultralib's memory.h (pulled in by compiler/gcc/string.h)
# declares it with size_t. -D_MEMORY_H skips memory.h so the file compiles as it is.
cc_game "$SRCROOT/src/main/asset_dma_manifest.c" "$BUILD/obj/asset_dma_manifest.o" -D_MEMORY_H
cc_game "$SRCROOT/src/main/string_utils.c" "$BUILD/obj/string_utils.o"
cc_game "$HERE/shim/os_shim.c" "$BUILD/obj/os_shim.o"
cc_game "$HERE/harness/zlib_glue.c" "$BUILD/obj/zlib_glue.o"
cc_host "$HERE/harness/zlib_main.c" "$BUILD/obj/zlib_main.o"
stub_and_link "$BUILD/zlib_harness" "$BUILD/obj/zlib_main.o" "$BUILD/obj/zlib_glue.o" "${ZOBJS[@]}" \
    "$BUILD/obj/asset_dma_manifest.o" "$BUILD/obj/string_utils.o" "$BUILD/obj/os_shim.o"

fi

# manifest lookup (find_manifest_entry and its callers)
if want lookup; then
cc_game "$HERE/harness/lookup_glue.c" "$BUILD/obj/lookup_glue.o"
cc_host "$HERE/harness/lookup_main.c" "$BUILD/obj/lookup_main.o"
stub_and_link "$BUILD/lookup_harness" "$BUILD/obj/lookup_main.o" "$BUILD/obj/lookup_glue.o" "${ZOBJS[@]}" \
    "$BUILD/obj/asset_dma_manifest.o" "$BUILD/obj/string_utils.o" "$BUILD/obj/os_shim.o"

fi

# JFIF
if want jfif; then
cc_game "$SRCROOT/src/menu_overlay/jfif_handling.c" "$BUILD/obj/jfif_handling.o"
cc_game "$HERE/harness/jfif_glue.c" "$BUILD/obj/jfif_glue.o"
cc_host "$HERE/harness/jfif_main.c" "$BUILD/obj/jfif_main.o"
cc_game "$SRCROOT/src/main/string_utils.c" "$BUILD/obj/string_utils.o"
stub_and_link "$BUILD/jfif_harness" "$BUILD/obj/jfif_main.o" "$BUILD/obj/jfif_glue.o" \
    "$BUILD/obj/jfif_handling.o" "$BUILD/obj/string_utils.o" "$BUILD/obj/rodata.o"

fi

# helpers: strings, CRC, RNG, math
if want helpers; then
cc_game "$SRCROOT/src/main/string_utils.c" "$BUILD/obj/string_utils.o"
cc_game "$SRCROOT/src/main/math_vec_trig.c" "$BUILD/obj/math_vec_trig.o" -include "$HERE/shim/host_math.h"
cc_game "$SRCROOT/src/main/vec3_matrix_utils.c" "$BUILD/obj/vec3_matrix_utils.o"
cc_game "$SRCROOT/src/main/cheat_codes_crc.c" "$BUILD/obj/cheat_codes_crc.o"
# random_numbers.c defines rand(); rename it so it cannot interpose on libc's rand() inside the sanitizer runtime.
cc_game "$SRCROOT/src/main/random_numbers.c" "$BUILD/obj/random_numbers.o" -Drand=game_rand
cc_game "$HERE/shim/math_shim.c" "$BUILD/obj/math_shim.o"
cc_game "$HERE/harness/helpers_glue.c" "$BUILD/obj/helpers_glue.o" -Drand=game_rand
cc_host "$HERE/harness/helpers_main.c" "$BUILD/obj/helpers_main.o"
stub_and_link "$BUILD/helpers_harness" "$BUILD/obj/helpers_main.o" "$BUILD/obj/helpers_glue.o" \
    "$BUILD/obj/string_utils.o" "$BUILD/obj/cheat_codes_crc.o" "$BUILD/obj/random_numbers.o" \
    "$BUILD/obj/math_vec_trig.o" "$BUILD/obj/vec3_matrix_utils.o" "$BUILD/obj/math_shim.o" "$BUILD/obj/rodata.o"

fi

# image downscale
if want downscale; then
cc_game "$SRCROOT/src/main/image_downscale.c" "$BUILD/obj/image_downscale.o"
cc_game "$HERE/harness/downscale_glue.c" "$BUILD/obj/downscale_glue.o"
cc_host "$HERE/harness/downscale_main.c" "$BUILD/obj/downscale_main.o"
stub_and_link "$BUILD/downscale_harness" "$BUILD/obj/downscale_main.o" "$BUILD/obj/downscale_glue.o" \
    "$BUILD/obj/image_downscale.o"
fi

# ---------------------------------------------------------------------------------------------------------------
run_one() { # log-name command...  (one process per input, so an ASan abort only loses that input)
    local log="$1"; shift
    "$@" > "$log.out" 2> "$log.err" || echo "exit=$?" >> "$log.out"
}
export -f run_one

STREAMS="$INPUTS/zz_index.tsv"
list_streams() {
    if [ "$QUICK" = 1 ]; then awk -F'\t' 'NR % 20 == 1 {print $1}' "$STREAMS"; else cut -f1 "$STREAMS"; fi
}

if want zlib; then
    echo "== zlib: $(list_streams | wc -l) streams x 6 modes"
    mkdir -p "$LOGS/zlib"
    for mode in direct pieces loader loader-odd loader-tail loader-mid; do
        list_streams | awk -v m="$mode" -v L="$LOGS/zlib" -v I="$INPUTS/zz" -v B="$BUILD" '{
            n = $0; gsub("/", "__", n);
            print L "/" m "__" n "\t" B "/zlib_harness\t" m "\t" I "/" $0 ".zz\t" I "/" $0 ".ref"
        }'
    done | tr '\t\n' '\0\0' | xargs -0 -n 5 -P "$JOBS" bash -c 'run_one "$@"' _
fi

if want fuzz; then
    echo "== zlib fuzz: $FUZZ_PER_STREAM mutations per stream, direct + pieces"
    mkdir -p "$LOGS/fuzz"
    list_streams | awk -v L="$LOGS/fuzz" -v I="$INPUTS/zz" -v B="$BUILD" -v N="$FUZZ_PER_STREAM" '{
        n = $0; gsub("/", "__", n);
        print L "/" n "\t" B "/zlib_harness\tfuzz\t" I "/" $0 ".zz\t" I "/" $0 ".ref\t" NR "\t" N
    }' | tr '\t\n' '\0\0' | xargs -0 -n 7 -P "$JOBS" bash -c 'run_one "$@"' _
fi

if want lookup; then
    echo "== manifest lookup"
    mkdir -p "$LOGS/lookup"
    run_one "$LOGS/lookup/files" "$BUILD/lookup_harness" "$INPUTS" files
    run_one "$LOGS/lookup/variants" "$BUILD/lookup_harness" "$INPUTS" variants
    run_one "$LOGS/lookup/missing" "$BUILD/lookup_harness" "$INPUTS" missing
    run_one "$LOGS/lookup/dir" "$BUILD/lookup_harness" "$INPUTS" dir
    run_one "$LOGS/lookup/longcomponent" "$BUILD/lookup_harness" "$INPUTS" longcomponent
    run_one "$LOGS/lookup/longpath" "$BUILD/lookup_harness" "$INPUTS" longpath
fi

if want jfif; then
    mkdir -p "$LOGS/jfif" "$OUT/jfif_out"
    python3 "$HERE/jfif_configs.py" "$INPUTS" "$QUICK" > "$BUILD/jfif_jobs.tsv"
    echo "== jfif: $(wc -l < "$BUILD/jfif_jobs.tsv") decodes"
    awk -F'\t' -v L="$LOGS/jfif" -v O="$OUT/jfif_out" -v B="$BUILD" -v I="$INPUTS/jfif" '{
        print L "/" $1 "\t" B "/jfif_harness\t" I "/" $2 "\t" O "/" $1 ".pnm\t" $3 "\t" $4 "\t" $5 "\t" $6 "\t" $7 "\t" $8
    }' "$BUILD/jfif_jobs.tsv" | tr '\t\n' '\0\0' | xargs -0 -n 10 -P "$JOBS" bash -c 'run_one "$@"' _
    echo "== jfif reference decode and compare"
    python3 "$HERE/jpeg_compare.py" "$INPUTS" "$BUILD/jfif_jobs.tsv" "$OUT/jfif_out" "$OUT/jfif_ref" \
        > "$OUT/jfif_compare.txt" || true
    tail -n 12 "$OUT/jfif_compare.txt"
    # The game configurations again with the game's 16-byte heap rounding (RS64_HEAP_ROUND=1): a report that
    # persists reads past the rounded block too, not only into the rounding slack. Outputs are not compared.
    echo "== jfif with 16-byte heap rounding (game configurations)"
    mkdir -p "$LOGS/jfif_round" "$BUILD/jfif_round_out"
    awk -F'\t' -v L="$LOGS/jfif_round" -v O="$BUILD/jfif_round_out" -v B="$BUILD" -v I="$INPUTS/jfif" '$9 == "game" {
        print L "/" $1 "\t" B "/jfif_harness\t" I "/" $2 "\t" O "/" $1 ".pnm\t" $3 "\t" $4 "\t" $5 "\t" $6 "\t" $7 "\t" $8
    }' "$BUILD/jfif_jobs.tsv" | tr '\t\n' '\0\0' | RS64_HEAP_ROUND=1 xargs -0 -n 10 -P "$JOBS" bash -c 'run_one "$@"' _
fi

if want helpers; then
    echo "== helpers"
    mkdir -p "$LOGS/helpers"
    for t in strings crc rng math strncat-bound math-ub; do
        run_one "$LOGS/helpers/$t" "$BUILD/helpers_harness" "$t"
    done
fi

if want downscale; then
    echo "== downscale"
    mkdir -p "$LOGS/downscale"
    # every 24-bit RGB texture of every HMT file in the ROM, with its own pixels and format word
    grep -v '^#' "$INPUTS/hmt_rgb_index.tsv" | awk -F'\t' -v L="$LOGS/downscale" -v B="$BUILD" -v I="$INPUTS" '{
        n = $1; gsub("/", "__", n);
        print L "/" n "\t" B "/downscale_harness\t" $2 "\t" $3 "\t" $4 "\t" I "/" $1
    }' | tr '\t\n' '\0\0' | xargs -0 -n 6 -P "$JOBS" bash -c 'run_one "$@"' _
    # synthetic sizes: the h/2 == 2 and w/2 or h/2 < 2 corners, odd sizes, a wide strip
    for wh in 64x64 32x16 16x32 6x6 5x7 4x4 4x5 5x4 4x64 64x4 3x3 3x2 2x3 2x2 1x9 9x1 1x3 3x1 257x3; do
        run_one "$LOGS/downscale/synth_$wh" "$BUILD/downscale_harness" "${wh%x*}" "${wh#*x}" 0x0003
    done
    run_one "$LOGS/downscale/synth_flag8000" "$BUILD/downscale_harness" 8 8 0x8303
    run_one "$LOGS/downscale/synth_fmt2" "$BUILD/downscale_harness" 8 8 0x0002
fi

echo "== summary"
python3 "$HERE/summarize.py" "$LOGS" | tee "$OUT/summary.txt"
