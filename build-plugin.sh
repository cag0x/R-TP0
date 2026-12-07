#!/usr/bin/env bash
# Builds a plugin folder (one whose CMakeLists.txt calls rty_add_plugin) with this repo's toolchain.
# Usage: ./build-plugin.sh <plugin-folder>
# The DLL goes to build/plugins, where the app in build/ loads it; set RTY_PLUGIN_OUTPUT_DIR to change that.
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
dir="$(cd "${1:?usage: ./build-plugin.sh <plugin-folder>}" && pwd)"
out_dir="${RTY_PLUGIN_OUTPUT_DIR:-$root/build/plugins}"
build="$root/build/plugin-builds/$(basename "$dir")"

cmake -S "$root/cmake/plugin-host" -B "$build" -G Ninja --toolchain "$root/cmake/mingw-w64.cmake" \
      -DRTY_PLUGIN_DIR="$dir" -DRTY_PLUGIN_OUTPUT_DIR="$out_dir" >/dev/null
cmake --build "$build"
echo "built into $out_dir"
