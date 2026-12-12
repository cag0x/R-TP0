#!/usr/bin/env bash
# r-tp0-bench, the pipeline without the GUI: options, JSON output, and (with a model) whisper on the JFK sample.
set -u
exe="$1"
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$(dirname "$exe")"
fail=0
win() { wslpath -w "$1"; }
jfk="$(win "$root/plugins/whisper/whisper.cpp/samples/jfk.wav")"
settings="$(win "$build/tmp/bench-settings")"
run() { "$exe" --settings-dir "$settings" "$@" 2>&1; }
check() {  # check <description> <condition result: 0 = pass> [<output to show on failure>]
    if [[ "$2" == 0 ]]; then echo "pass: $1"; else echo "FAIL: $1"; [[ -n "${3:-}" ]] && echo "  $3"; fail=1; fi
}

# Echo engine: no GPU needed. It answers "echo <n> samples" per clip.
echo_dir="$(win "$build/test-plugins")"
out="$(run --plugin-dir "$echo_dir" --engine echo-engine --model none "$jfk")"; code=$?
check "runs a file (exit 0)" "$code" "$out"
python3 -I -c '
import json, sys
r = json.loads(sys.argv[1])
assert r["audio_ms"] == 11000, r["audio_ms"]
assert len(r["clips"]) >= 3, r["clips"]
for c in r["clips"]:
    assert c["text"].startswith("echo "), c
    assert c["start_ms"] < c["speech_end_ms"] <= c["end_ms"], c
    assert c["emit_ms"] >= c["end_ms"], c  # text comes after its audio
last = r["clips"][-1]
assert last["speech_end_ms"] > 10000, last  # the talk running to the end of the file still closes its clip
t = r["timeline"]  # the subtitle after each clip: finals only, so it only grows
assert [s[0] for s in t] == [c["emit_ms"] for c in r["clips"]], t
assert all(b[1].startswith(a[1] + " ") for a, b in zip(t, t[1:])) and t[-1][1] == r["text"], t
' "$out" && check "JSON: clips, times, timeline, the last words kept" 0 || check "JSON: clips, times, timeline, the last words kept" 1 "$out"

rm -rf "$build/tmp/bench-trace" && mkdir -p "$build/tmp/bench-trace"
run --plugin-dir "$echo_dir" --engine echo-engine --model none --trace "$(win "$build/tmp/bench-trace")" "$jfk" >/dev/null
python3 -I -c '
import glob, json, sys
t = json.load(open(glob.glob(sys.argv[1] + "/*.trace.json")[0]))
assert t["cell_ms"] == 20 and len(t["cells"]) == 550, len(t["cells"])  # 11 s, every cell decided
assert any(c[2] for c in t["cells"]) and len(t["clips"]) >= 3, t["clips"]
ups = [m for m in t["marks"] if m[0] == "cfar" and m[3] == "up"]
assert ups and all(m[2] is None for m in ups), t["marks"][:5]  # threshold crossings, as events
first = t["clips"][0]  # starts backlog_ms (1 s) before the first crossing, or at the start of the file
assert abs(first["start_ms"] - max(0, ups[0][1] - 1000)) <= 40, (ups[0], first)
' "$build/tmp/bench-trace" && check "--trace: every cell and the clips" 0 || check "--trace: every cell and the clips" 1

out="$(run --plugin-dir "$echo_dir" --engine echo-engine --model none --set listening.post_ms=900 --set echo-engine.x=1 "$jfk")"; code=$?
[[ $code == 2 && "$out" == *"no setting echo-engine.x"* ]]; check "unknown setting refused" $? "$out"
out="$(run --plugin-dir "$echo_dir" --engine echo-engine --model none --set listening.post_ms=99999 "$jfk")"; code=$?
[[ $code == 2 && "$out" == *"listening.post_ms must be a whole number from 0 to 5000"* ]]; check "bad value refused" $? "$out"
out="$(run --plugin-dir "$echo_dir" --engine echo-engine "$jfk")"; code=$?
[[ $code == 2 && "$out" == *"--model is needed"* ]]; check "model required" $? "$out"
out="$(run --plugin-dir "$echo_dir" --engine nope --model none "$jfk")"; code=$?
[[ $code == 2 && "$out" == *"no engine plugin named nope"* ]]; check "unknown engine" $? "$out"
printf 'jfk\t%s\nmissing\t%s\n' "$jfk" "$(win "$build")\\nope.wav" > "$build/tmp/bench-list.tsv"
out="$(run --plugin-dir "$echo_dir" --engine echo-engine --model none --list "$(win "$build/tmp/bench-list.tsv")")"; code=$?
[[ $code == 1 && "$out" == *'"id":"jfk","audio_ms"'* && "$out" == *'"id":"missing","error"'* ]]
check "--list: ids, a missing file is an error line" $? "$out"

# Detector and denoiser plugins (issue #61): the test plugins level-detector and delay-denoiser.
echo_run() { run --plugin-dir "$echo_dir" --engine echo-engine --model none "$@" "$jfk"; }
python3 -I -c '
import json, sys
plain, cfar, level, both, quiet = (json.loads(a) for a in sys.argv[1:6])
strip = lambda r: [{k: v for k, v in c.items() if k not in ("compute_ms", "emit_ms")} for c in r["clips"]]
assert strip(plain) == strip(cfar), "--detector cfar is the default"
assert level["clips"], "the level detector finds the speech, through the denoiser"
speech = lambda r: sum(c["speech_ms"] for c in r["clips"])
assert speech(both) >= max(speech(cfar), speech(level)), "speech where either says so"
assert not quiet["clips"], "a level nothing reaches: no clips"
' "$(echo_run)" "$(echo_run --detector cfar)" "$(echo_run --detector level-detector --denoiser delay-denoiser)" \
  "$(echo_run --detector cfar,level-detector)" "$(echo_run --detector level-detector --set level-detector.level=100)" \
  && check "--detector, --denoiser: plugins, combined, their settings" 0 \
  || check "--detector, --denoiser: plugins, combined, their settings" 1
out="$(echo_run --detector nope)"; code=$?
[[ $code == 2 && "$out" == *"no detector plugin named nope"* ]]; check "unknown detector" $? "$out"
out="$(echo_run --detector level-detector --parallel 2)"; code=$?
[[ $code == 2 && "$out" == *"need --parallel 1"* ]]; check "plugins need --parallel 1" $? "$out"

# Whisper on the GPU, when the model is there.
model="$root/models/ggml-small-q5_1.bin"
if [[ -f "$model" && -f "$build/plugins/whisper-engine.dll" ]]; then
    out="$(run --model "$(win "$model")" --log "$(win "$build/tmp/bench.log")" "$jfk")"; code=$?
    text="$(python3 -I -c 'import json,sys; print(json.loads(sys.argv[1])["text"])' "$out" 2>/dev/null)"
    words="$(tr -d '[:punct:]' <<<"${text,,}")"
    # Only the tool is checked here; quality is the baseline's job. (Known: the detector cuts before "country".)
    [[ $code == 0 && "$words" == *"ask not what your country can do for you"* ]]
    check "whisper: JFK: $text" $? "$out"
    first="$(python3 -I -c 'import json,sys; print(int(json.loads(sys.argv[1])["clips"][0]["compute_ms"]))' "$out" 2>/dev/null)"
    [[ -n "$first" && "$first" -lt 2000 ]]; check "warmed up: first clip took ${first} ms" $? ""
    # Two files at once on two transcription states: the same text as one at a time.
    printf 'a\t%s\nb\t%s\n' "$jfk" "$jfk" > "$build/tmp/bench-pair.tsv"
    out="$(run --model "$(win "$model")" --set whisper-engine.parallel_runs=2 --parallel 2 --list "$(win "$build/tmp/bench-pair.tsv")")"
    python3 -I -c '
import json, sys
rows = [json.loads(l) for l in sys.argv[1].splitlines() if l.startswith("{")]
assert len(rows) == 2 and rows[0]["text"] == rows[1]["text"] == sys.argv[2], rows
' "$out" "$text"; check "parallel: two at once give the same text" $? "$out"
else
    echo "skip: whisper (no model or plugin)"
fi
exit $fail
