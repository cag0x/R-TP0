#!/usr/bin/env bash
# Builds the echo output plugin with build-plugin.sh into a scratch dir and checks it's a stamped plugin DLL.
set -eu
out="$1"
root="$(cd "$(dirname "$0")/.." && pwd)"
rm -rf "$out"
RTY_PLUGIN_OUTPUT_DIR="$out" "$root/build-plugin.sh" "$root/tests/plugins/echo_output" >/dev/null
dll="$out/echo-output.dll"
[[ -f "$dll" ]] || { echo "FAIL: $dll not built"; exit 1; }
x86_64-w64-mingw32-objdump -p "$dll" | grep -q 'rty_plugin_info' && echo "pass: exports rty_plugin_info" ||
    { echo "FAIL: no rty_plugin_info export"; exit 1; }
grep -aq RTYPLUG "$dll" && echo "pass: carries the magic" || { echo "FAIL: no magic"; exit 1; }
