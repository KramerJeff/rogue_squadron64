#!/bin/bash
set -euo pipefail

VERSION=2.30.12
SHA256=ac356ea55e8b9dd0b2d1fa27da40ef7e238267ccf9324704850d5d47375b48ea
NAME=SDL2-$VERSION
URL=https://github.com/libsdl-org/SDL/releases/download/release-$VERSION/$NAME.tar.gz

root=$(cd "$(dirname "$0")/../.." && pwd)
out=$root/build/sdl2
archive=$out/$NAME.tar.gz
mkdir -p "$out"

if [ ! -f "$archive" ] || ! echo "$SHA256  $archive" | sha256sum -c --status; then
    rm -f "$archive.part"
    curl -fL --retry 3 -o "$archive.part" "$URL"
    mv "$archive.part" "$archive"
fi

if ! echo "$SHA256  $archive" | sha256sum -c --status; then
    echo "sha256 mismatch for $archive" >&2
    rm -f "$archive"
    exit 1
fi
echo "sha256 ok"

rm -rf "$out/$NAME"
tar -xzf "$archive" -C "$out"
echo "unpacked $out/$NAME"
