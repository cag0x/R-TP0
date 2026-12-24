#!/usr/bin/env bash
# The samples of docs/pages/debugging.md, run as the page shows them: r-tp0-bench with --trace, the trace viewer's
# --png and every tools/signals.py command, on whisper.cpp's JFK sample as speech.wav. The echo engine stands in for
# the speech model, so no GPU is needed.
# debugging.sh <r-tp0-bench.exe> <python with numpy, soundfile and matplotlib>
set -u
exe="$1" py="$2"
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$(dirname "$exe")"
d="$build/tmp/debugging"
rm -rf "$d" && mkdir -p "$d/trace" && cd "$d" || exit 1
fail=0
win() { wslpath -w "$1"; }
check() {  # check <what the page says> <0: it does> <output, shown when it doesn't>
    if [[ "$2" == 0 ]]; then echo "pass: $1"; else echo "FAIL: $1"; echo "  $3" | head -20; fail=1; fi
}
bench() { "$exe" --settings-dir "$(win "$d/settings")" --plugin-dir "$(win "$build/test-plugins")" \
    --engine echo-engine --model none "$@" 2>&1; }
signals() { "$py" -I "$root/tools/signals.py" "$@" 2>&1; }

cp "$root/plugins/whisper/whisper.cpp/samples/jfk.wav" speech.wav
"$py" -I -c '
import numpy as np, soundfile as sf
sf.write("traffic.wav", np.random.default_rng(1).normal(0, 0.05, 16000 * 4).astype(np.float32), 16000)
sf.write("clean.wav", sf.read("speech.wav")[0], 16000)
'

# Without the GUI: one JSON line per file; --set, --log-level and --log.
out="$(bench speech.wav)"
[[ "$out" == '{"id":"speech.wav","audio_ms":11000'* ]]; check "bench: one JSON line per file" $? "$out"
out="$(bench --set listening.post_ms=300 --log-level debug --log bench.log speech.wav)"
[[ $? == 0 && -s bench.log ]]; check "bench: --set, --log-level, --log" $? "$out"
printf 'speech\tspeech.wav\nmissing\tnope.wav\n' >list.tsv
bench --list list.tsv >run.jsonl
grep -q '"id":"missing","error"' run.jsonl; check "bench: --list, a file it can't read is an error line" $? "$(cat run.jsonl)"
out="$(bench --detector none speech.wav)"
[[ "$out" == *'"clips":[{'* && "$(grep -o '"start_ms"' <<<"$out" | wc -l)" == 1 ]]
check "bench: --detector none sends the whole file as one clip" $? "$out"

# The trace and its viewer: <id>.trace.json, the id being the file as given.
bench --trace "$(win "$d/trace")" speech.wav >/dev/null
[[ -s trace/speech.wav.trace.json ]]; check "bench: --trace writes speech.wav.trace.json" $? "$(ls trace)"
out="$("$py" -I "$root/tools/viewer/view.py" trace/speech.wav.trace.json --wav speech.wav --png view.png 2>&1)"
[[ -s view.png ]]; check "viewer: --png saves the picture" $? "$out"

# Questions about signals.
out="$(signals levels speech.wav)"
[[ "$out" == *loud* && "$out" == *floor* && "$out" == *clipped* ]]; check "signals levels" $? "$out"
printf 'speech\tclean.wav\n' >truth.tsv
out="$(signals cover run.jsonl --truth truth.tsv)"
[[ "$out" == *"% of "*"s of speech in clips"* && "$out" == *"missing, the bench failed on them: missing"* ]]
check "signals cover: how much speech the clips hold, and the files the bench failed on" $? "$out"
out="$(signals trace trace/speech.wav.trace.json --truth clean.wav)"
[[ $? == 0 && -n "$out" ]]; check "signals trace" $? "$out"
out="$(signals mix speech.wav traffic.wav --snr 5 -o mixed.wav)"
[[ -s mixed.wav && "$out" == "mixed.wav: "*"speech "*" dBFS, the sound "* ]]; check "signals mix --snr" $? "$out"
out="$(signals mix speech.wav traffic.wav --snr 5 -o paused.wav --pauses 4,2 --truth-out paused.tsv)"
[[ "$(wc -l <paused.tsv)" == 3 ]]; check "signals mix --pauses --truth-out: where the speech is" $? "$(cat paused.tsv)"
out="$(signals compare mixed.wav speech.wav --truth clean.wav)"
[[ "$out" == *"later by "*" ms"* && "$out" == *"speech "*"dB"* ]]; check "signals compare --truth" $? "$out"
out="$(signals scale speech.wav --loud -30 -o quiet.wav)"
[[ -s quiet.wav ]]; check "signals scale --loud" $? "$out"

cd / && rm -rf "$d"
exit $fail
