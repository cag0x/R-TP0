#!/usr/bin/env bash
# Names the frames of a crash stack trace from run.log ("  #3 rty-translate.exe+0x1a2b").
# Usage: tools/symbolize.sh [run.log] [dir with the matching .exe/.dll builds, searched recursively; default build/]
set -eu
root="$(cd "$(dirname "$0")/.." && pwd)"
log="${1:-$(wslpath "$(cd /mnt/c && cmd.exe /c 'echo %LOCALAPPDATA%' | tr -d '\r')")/rty-translate/run.log}"
dir="${2:-$root/build}"
grep -oE '#[0-9]+ [^ ]+\+0x[0-9a-f]+' "$log" | tr -d '\r' | while read -r n frame; do
    module="${frame%+*}" offset="${frame##*+}"
    file="$(find "$dir" -name "$module" -not -path '*/CMakeFiles/*' | head -1)"
    if [[ -z "$file" ]]; then echo "$n $frame  (Windows or not ours)"; continue; fi
    base="$(x86_64-w64-mingw32-objdump -p "$file" | awk '/^ImageBase/ {print $2}')"
    printf '%s %s  ' "$n" "$frame"
    x86_64-w64-mingw32-addr2line -f -C -i -p -e "$file" "$(printf '0x%x' $((0x$base + offset)))"
done
