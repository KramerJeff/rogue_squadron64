#!/bin/bash
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
ndk=${ANDROID_NDK:-$HOME/android/android-ndk-r30}
build=$root/build/android
out=$root/build/rs64_app/lib/arm64-v8a
strip=$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip

if [ ! -d "$root/build/sdl2/SDL2-2.30.12" ]; then
    echo "no SDL2 source; run tools/port/fetch_sdl2.sh first" >&2
    exit 1
fi
if [ ! -f "$build/build.ninja" ]; then
    cmake -S "$root/port" -B "$build" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-33
fi
cmake --build "$build"
if [ ! -f "$build/librs64.so" ]; then
    echo "build/android has no librs64.so" >&2
    exit 1
fi

rm -rf "$out"
mkdir -p "$out"
"$strip" --strip-all -o "$out/librs64.so" "$build/librs64.so"
"$strip" --strip-all -o "$out/libSDL2.so" "$build/sdl2/libSDL2.so"
echo "native libraries in $out"
