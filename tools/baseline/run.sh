#!/usr/bin/env bash
# Runs every baseline set through r-tp0-bench with one model, then scores it.
#   tools/baseline/run.sh <model file> [<label>] [-- <r-tp0-bench options, e.g. --set listening.post_ms=300>]
# Results: build/tmp/baseline/results/<label>/<set>.jsonl and scores.json; the table is printed.
# Needs: cmake --build build, tools/baseline/fetch.sh, build/venv/bin/python tools/baseline/prepare.py.
# SETS=<dir> runs other copies of the sets (e.g. denoised, tools/baseline/denoise); ENGINE_SETS=<dir> gives the engine
# that dir's copy of each file while the detector hears SETS' (r-tp0-bench --list's third column). Scored against
# build/tmp/baseline/sets' references either way.
# PART=tune|test runs only that part of each set (split.py: tuning looks at tune, a change is accepted on test);
# SAMPLE=<n> SEED=<s> with it runs a random n of the part per set, the seed in the results' part.txt.
set -euo pipefail
shopt -s nullglob  # a set without .wav files is empty, not the pattern itself
root="$(cd "$(dirname "$0")/../.." && pwd)"
model="$1"; shift
label="$(basename "$model" .bin)"
[[ $# -gt 0 && $1 != -- ]] && { label="$1"; shift; }
[[ ${1:-} == -- ]] && shift
sets="${SETS:-$root/build/tmp/baseline/sets}" engine_sets="${ENGINE_SETS:-}" out="$root/build/tmp/baseline/results/$label"
[[ -d $sets ]] || { echo "no sets: run fetch.sh and prepare.py first" >&2; exit 1; }
mkdir -p "$out"
[[ -z ${PART:-} ]] || echo "part=$PART sample=${SAMPLE:-all} seed=${SEED:-0}" > "$out/part.txt"
failed=()
for dir in "$sets"/*/; do
    name="$(basename "$dir")"
    list="$out/$name.list"
    : > "$list"
    if [[ -n ${PART:-} ]]; then
        # Not mapfile < <(...): bash ignores a process substitution's exit status, and a failing split.py would
        # look like an empty part (#209).
        ids="$("$root/build/venv/bin/python" -I "$root/tools/baseline/split.py" "$dir" "$PART" \
            ${SAMPLE:+"$SAMPLE" "${SEED:-0}"})"
        wavs=()
        [[ -z $ids ]] || mapfile -t wavs < <(sed "s|^|$dir|; s|$|.wav|" <<< "$ids")
    else
        wavs=("$dir"*.wav)
    fi
    if [[ ${#wavs[@]} -eq 0 ]]; then  # its results of an earlier run go too, or score.py would score them as new
        echo "$label: $name has no ${PART:+$PART }files, skipped" >&2
        rm -f "$list" "$out/$name.jsonl"
        continue
    fi
    for wav in "${wavs[@]}"; do
        printf '%s\t%s' "$(basename "$wav" .wav)" "$(wslpath -w "$wav")" >> "$list"
        [[ -z $engine_sets ]] || printf '\t%s' "$(wslpath -w "$engine_sets/$name/$(basename "$wav")")" >> "$list"
        printf '\n' >> "$list"
    done
    extra=()
    [[ $name == fleurs_* ]] || extra=(--set whisper-engine.language=en)  # English speech: no language guessing
    echo "$label: $name" >&2
    # The bench exits 1 if a file failed, after the others, with an error line for it: score.py counts that file as
    # missing. So the other sets and the table go on (#208).
    "$root/build/r-tp0-bench.exe" --model "$(wslpath -w "$model")" --settings-dir "$(wslpath -w "$out/settings")" \
        --log "$(wslpath -w "$out/$name.log")" "${extra[@]}" "$@" --list "$(wslpath -w "$list")" > "$out/$name.jsonl" ||
        failed+=("$name")
done
"$root/build/venv/bin/python" -I "$root/tools/baseline/score.py" "$out"
[[ ${#failed[@]} -eq 0 ]] || { echo "$label: the bench failed on files of ${failed[*]}: see their .jsonl and .log" >&2; exit 1; }
