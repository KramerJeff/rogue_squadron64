#!/bin/bash
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
ndk=${ANDROID_NDK:-$HOME/android/android-ndk-r30}
sdl=$root/build/sdl2/SDL2-2.30.12
sdl_build=$root/build/android-sdl2
out=$root/build/android-check/lib/arm64-v8a
clang=$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android33-clang

if [ ! -d "$sdl" ]; then
    bash "$root/tools/port/fetch_sdl2.sh"
fi

cmake -S "$sdl" -B "$sdl_build" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-33 \
    -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF
cmake --build "$sdl_build"

mkdir -p "$out"
cp "$sdl_build/libSDL2.so" "$out/libSDL2.so"
"$clang" -shared -fPIC -O2 -Wall -Wextra -Werror \
    -I "$sdl/include" \
    -o "$out/libmain.so" "$here/jni/check.c" \
    -L "$out" -lSDL2 -llog -Wl,-soname,libmain.so
echo "built $out/libSDL2.so $out/libmain.so"
