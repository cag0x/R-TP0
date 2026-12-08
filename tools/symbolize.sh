#!/usr/bin/env bash
# Names the frames of a crash stack trace from run.log ("  #3 r-tp0.exe+0x1a2b").
# Usage: tools/symbolize.sh [run.log] [dir with the matching .exe/.dll builds, searched recursively; default build/]
set -eu
root="$(cd "$(dirname "$0")/.." && pwd)"
log="${1:-$(wslpath "$(cd /mnt/c && cmd.exe /c 'echo %LOCALAPPDATA%' | tr -d '\r')")/R-TP0/run.log}"
dir="${2:-$root/build}"
grep -oE '#[0-9]+ [^ ]+\+0x[0-9a-f]+' "$log" | tr -d '\r' | while read -r n frame; do
    module="${frame%+*}" offset="${frame##*+}"
    # Of several copies (a package's stage holds stripped ones), the largest: the one with debug info.
    file="$(find "$dir" -name "$module" -not -path '*/CMakeFiles/*' -printf '%s %p\n' | sort -nr | head -1 | cut -d' ' -f2-)"
    if [[ -z "$file" ]]; then echo "$n $frame  (Windows or not ours)"; continue; fi
    base="$(x86_64-w64-mingw32-objdump -p "$file" | awk '/^ImageBase/ {print $2}')"
    printf '%s %s  ' "$n" "$frame"
    x86_64-w64-mingw32-addr2line -f -C -i -p -e "$file" "$(printf '0x%x' $((0x$base + offset)))"
done
