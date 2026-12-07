#!/usr/bin/env bash
# Transcribes whisper.cpp's JFK sample with the whisper plugin, on the GPU and the CPU, and checks the VRAM guard.
# Needs models/ggml-small-q5_1.bin (skipped without it) and a Vulkan GPU.
set -u
exe="$1"
root="$(cd "$(dirname "$0")/.." && pwd)"
model="$root/models/ggml-small-q5_1.bin"
[[ -f "$model" ]] || { echo "skip: no $model"; exit 77; }
fail=0
log="$(wslpath "$(cd /mnt/c && cmd.exe /c 'echo %LOCALAPPDATA%' | tr -d '\r')")/rty-translate/run.log"
send() { "$exe" --send "$@" | tr -d '\r'; }
expect() {
    local want="$1"; shift
    local got; got="$(send "$@")"
    if [[ "$got" == "$want"* ]]; then echo "pass: $* -> $got"; else echo "FAIL: $* -> '$got' (want '$want...')"; fail=1; fi
}
check_log() { grep -qE "$2" "$log" && echo "pass: run.log $1" || { echo "FAIL: run.log $1 (pattern: $2)"; fail=1; }; }
jfk_ok() {  # jfk_ok <description> <reply>
    shopt -s nocasematch
    local words; words="$(tr -d '[:punct:]' <<<"$2")"  # clip boundaries add punctuation: compare words
    [[ "$words" == *"ask not what your country can do for you"* ]] && echo "pass: $1: ${2#ok }" || { echo "FAIL: $1: $2"; fail=1; }
    shopt -u nocasematch
}

rm -rf "$(dirname "$exe")/tmp/whisper-settings"
"$exe" --settings-dir "$(wslpath -w "$(dirname "$exe")/tmp/whisper-settings")" & pid=$!
for _ in $(seq 50); do [[ "$(send ping)" == "ok pong" ]] && break; sleep 0.1; done
for _ in $(seq 50); do [[ "$(send plugins)" != "err still starting" ]] && break; sleep 0.1; done
expect "ok log-level=debug"              log-level debug
wmodel="$(wslpath -w "$model")"
wjfk="$(wslpath -w "$root/plugins/whisper/whisper.cpp/samples/jfk.wav")"

# The VRAM guard: asking to keep more free than the card has must refuse the GPU load.
expect "ok vram_reserve_mb=16384"        plugin-setting whisper-engine vram_reserve_mb 16384
expect "err not loaded"                  model whisper-engine "$wmodel"
check_log "refuses when VRAM is short"   'not loading on .*kept free'
expect "ok vram_reserve_mb=1024"         plugin-setting whisper-engine vram_reserve_mb 1024

expect "ok loaded"                       model whisper-engine "$wmodel"
check_log "lists the Vulkan GPU"         'device Vulkan0: .*MB free of [0-9]+ MB'
check_log "auto picks the discrete GPU" 'using .*: needs'
check_log "measures its VRAM"           'VRAM used by the model: [0-9]+ MB'
check_log "loaded on the GPU"            'loaded .*ggml-small-q5_1\.bin on the GPU'
start=$(date +%s%N)
jfk_ok "GPU transcript" "$(send transcribe whisper-engine "$wjfk")"
check_log "tracks the language"          "language: clip says en [0-9]+%, tracked en [0-9]+% -> en"
echo "GPU: $(( ($(date +%s%N) - start) / 1000000 )) ms for 11 s of audio"
jfk_ok "MP3, decoded and resampled by miniaudio" "$(send transcribe whisper-engine "$(wslpath -w "$root/plugins/whisper/whisper.cpp/samples/jfk.mp3")")"
# The detector's mechanism; 800 ms post keeps JFK's phrases together (200 ms splits them).
expect "ok post_ms=800"                  plugin-setting listening post_ms 800
jfk_ok "CFAR clips (OS 25%, post 800 ms) transcribed" \
    "$(send detect whisper-engine "$wjfk" | sed -E 's/ \| [0-9.]+s \+[0-9.]+s speech=[0-9]+ms( cont)?://g')"
expect "ok post_ms=500"                  plugin-setting listening post_ms 500
expect "err can't decode it"             transcribe whisper-engine "$(wslpath -w "$root/CMakeLists.txt")"

# The user's choice of device: the second GPU, if this PC has one.
second="$(grep -oE 'device Vulkan1: [^,]+' "$log" | head -1 | sed 's/^device //')"
if [[ -n "$second" ]]; then
    expect "ok device=$second"           plugin-setting whisper-engine device "$second"
    expect "ok loaded"                   model whisper-engine "$wmodel"
    grep -qF "using ${second#Vulkan1: }: needs" "$log" && grep -q 'whisper_backend_init_gpu: using Vulkan1 backend' "$log" &&
        echo "pass: loaded on the chosen GPU" || { echo "FAIL: not loaded on $second"; fail=1; }
    jfk_ok "transcript on $second" "$(send transcribe whisper-engine "$wjfk")"
else
    echo "skip: only one GPU, can't test choosing another"
fi
expect "err device must be one of: auto cpu" plugin-setting whisper-engine device "Vulkan9: no such card"
expect "ok device=cpu"                   plugin-setting whisper-engine device cpu
expect "ok loaded"                       model whisper-engine "$wmodel"
check_log "freed the GPU model first"    'model unloaded, its memory freed'
check_log "loaded on the CPU"            'loaded .*ggml-small-q5_1\.bin on the CPU'
start=$(date +%s%N)
jfk_ok "CPU transcript" "$(send transcribe whisper-engine "$wjfk")"
echo "CPU: $(( ($(date +%s%N) - start) / 1000000 )) ms for 11 s of audio"

expect "ok" quit
wait $pid
check_log "freed the model at exit"      'model unloaded, its memory freed'
grep -E 'device Vulkan|using |VRAM used|whisper_backend_init_gpu: using' "$log" | sed 's/^.*\]  */  /' | head -8
exit $fail
