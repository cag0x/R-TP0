#!/usr/bin/env bash
# Issue #51's runs for one model: the sets as they are, then for each denoiser (denoise.py's output) the detector
# hearing it with the engine on the original (cfar-only) or on it too (both), and whisper's own VAD on the whole file
# (--detector none, the original and each denoiser's). One run at a time (the GPU).
#   tools/baseline/denoise/matrix.sh <model file> [<denoiser>...]   default: rnnoise deepfilternet gtcrn dtln
# Results: build/tmp/baseline/results/<model>-<run>/; each run's table is printed.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)" root="$(cd "$(dirname "$0")/../../.." && pwd)"
model="$1"; shift
denoisers=("${@:-rnnoise deepfilternet gtcrn dtln}"); read -ra denoisers <<< "${denoisers[*]}"
m="$(basename "$model" .bin)" base="$root/build/tmp/baseline" vad="$(wslpath -w "$root/build/tmp/baseline/denoise/tools/ggml-silero-v5.1.2.bin")"
run() { echo "## $1" >&2; "$here/../run.sh" "$model" "$m-$1" -- "${@:2}"; }
[[ -f $base/results/$m-orig/scores.json ]] || run orig
[[ -f $base/results/$m-vad-orig/scores.json ]] || run vad-orig --detector none --set "whisper-engine.vad_model=$vad"
for d in "${denoisers[@]}"; do
    dn="$base/denoise/$d/sets"
    [[ -f $base/denoise/$d/speed.json ]] || { echo "$d: not denoised yet (denoise.py $d)" >&2; continue; }
    [[ -f $base/results/$m-$d-cfar-only/scores.json ]] || SETS="$dn" ENGINE_SETS="$base/sets" run "$d-cfar-only"
    [[ -f $base/results/$m-$d-both/scores.json ]] || SETS="$dn" run "$d-both"
    [[ -f $base/results/$m-vad-$d/scores.json ]] ||
        SETS="$dn" run "vad-$d" --detector none --set "whisper-engine.vad_model=$vad"
done
