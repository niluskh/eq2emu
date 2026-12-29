#!/bin/bash
# Resolve installer paths offline, without package installation or server access.
set -eu
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
checkout="$PWD/renamed checkout"
mkdir -p "$checkout/source/WorldServer" "$checkout/source/LoginServer"
touch "$checkout/CMakeLists.txt"
# Use an isolated PATH so a regression cannot launch sudo, git or package tools.
mkdir -p bin
for cmd in dirname realpath; do ln -s "$(command -v "$cmd")" "bin/$cmd"; done
run() { env -i PATH="$PWD/bin" "$@" /bin/bash "$checkout/$installer" --print-paths; }
for installer in linux_compile.sh linux_compile_cmake.sh; do
    cp "$root/$installer" "$checkout/"
    paths="$(run)"
    grep -Fxq "Source: $checkout" <<< "$paths"
    grep -Fxq "Runtime: $checkout/server" <<< "$paths"
    grep -Fxq "fmt: $PWD/fmt" <<< "$paths"
    paths="$(run EQ2_SOURCE_DIR='another server' EQ2EMU_HOME_DIR='shared deps' EQ2_MAPS_DIR='local maps')"
    grep -Fxq "Runtime: $PWD/another server/server" <<< "$paths"
    grep -Fxq "Recast: $PWD/shared deps/recastnavigation" <<< "$paths"
    grep -Fxq "Maps: $PWD/local maps" <<< "$paths"
done
# The single-file installer must also accept a caller-selected clone name.
cp "$checkout/linux_compile_cmake.sh" .
paths="$(env -i PATH="$PWD/bin" EQ2SOURCE_GIT=https://example.invalid/custom.git /bin/bash ./linux_compile_cmake.sh --print-paths)"
grep -Fxq "Source: $PWD/custom" <<< "$paths"
