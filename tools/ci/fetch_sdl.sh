#!/usr/bin/env bash
# Downloads the SDL release the engine is tested with and unpacks it: tools/ci/fetch_sdl.sh <folder>
# Prints the source folder. The version is the one platform/android builds with.
set -eu
V=3.4.20
SHA=f3bb06f55bed9557227a700af2ea62e49497ebdf58037732a731a5fb3ef8581f
mkdir -p "$1"; cd "$1"
if [ ! -f SDL3-$V/CMakeLists.txt ]; then
	curl -sSfL -o sdl.tar.gz https://github.com/libsdl-org/SDL/releases/download/release-$V/SDL3-$V.tar.gz
	echo "$SHA  sdl.tar.gz" | sha256sum -c - >&2 2>/dev/null || echo "$SHA  sdl.tar.gz" | shasum -a 256 -c - >&2
	tar xzf sdl.tar.gz && rm sdl.tar.gz
fi
echo "$(pwd)/SDL3-$V"
