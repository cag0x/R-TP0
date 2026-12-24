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
t = r["timeline"]  # the subtitle each time it changed: after each clip, and the text while talking in between
at = dict((s[0], s[1]) for s in t)
finals = [at.get(c["emit_ms"]) for c in r["clips"]]  # after each clip it shows the finals so far: it only grows
assert None not in finals and all(b.startswith(a + " ") for a, b in zip(finals, finals[1:])), (finals, t)
assert t[-1][1] == r["text"] == finals[-1], t
assert r["updates"] and len(t) > len(r["clips"]), t  # the text while talking (update_ms, #16) is in it too
' "$out" && check "JSON: clips, times, timeline, the last words kept" 0 || check "JSON: clips, times, timeline, the last words kept" 1 "$out"

# A relative --plugin-dir (#214): Windows loads a plugin only from a full path, so the loader makes it one.
out="$(cd "$build" && run --plugin-dir test-plugins --engine echo-engine --model none "$jfk")"; code=$?
check "a relative --plugin-dir loads its plugins" "$code" "$out"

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

# Detector and denoiser plugins (issue #61): the example plugins level-detector and noise-gate.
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
' "$(echo_run)" "$(echo_run --detector cfar)" "$(echo_run --detector level-detector --denoiser noise-gate)" \
  "$(echo_run --detector cfar,level-detector)" "$(echo_run --detector level-detector --set level-detector.level=100)" \
  && check "--detector, --denoiser: plugins, combined, their settings" 0 \
  || check "--detector, --denoiser: plugins, combined, their settings" 1
out="$(echo_run --detector nope)"; code=$?
[[ $code == 2 && "$out" == *"no detector plugin named nope"* ]]; check "unknown detector" $? "$out"
out="$(echo_run --detector level-detector --parallel 2)"; code=$?
[[ $code == 2 && "$out" == *"need --parallel 1"* ]]; check "plugins need --parallel 1" $? "$out"

# Whisper's "Speech detector model" never worked and is gone (#186): the bench refuses it as an unknown setting.
if [[ -f "$build/plugins/whisper-engine.dll" ]]; then
    out="$(run --model none --set whisper-engine.vad_model=x "$jfk")"; code=$?
    [[ $code == 2 && "$out" == *"no setting whisper-engine.vad_model"* ]]; check "no vad_model setting (#186)" $? "$out"
fi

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

# The second step (issue #107): a language model on every clip's text, or on a list of texts without sound.
prompt="$build/tmp/bench-prompt.txt"
printf '%s\n' '{before}Before:' '{each}{text} = {answer}' '{/each}' '{/before}The capital of {text} is' > "$prompt"
out="$(run --plugin-dir "$echo_dir" --engine echo-engine --model none --text-model x.gguf "$jfk")"; code=$?
[[ $code == 2 && "$out" == *"--text-model and --text-prompt belong together"* ]]; check "a text model needs a prompt" $? "$out"
out="$(run --text-model x.gguf --text-prompt "$(win "$prompt")" --text-list x --text-tokens 0)"; code=$?
[[ $code == 2 && "$out" == *"--text-tokens is a number from 1"* ]]; check "no answer of 0 tokens" $? "$out"
out="$(run --text-model x.gguf --text-prompt "$(win "$prompt")" --text-list x "$jfk")"; code=$?
[[ $code == 2 && "$out" == *"--text-list takes no --model and no audio files"* ]]; check "a text list goes alone" $? "$out"
text_model="$(ls "$root"/models/*.gguf 2>/dev/null | head -1)"
if [[ -n "$text_model" && -f "$build/rty-llama.dll" ]]; then
    printf 'a\tFrance\na\tItaly\nb\tItaly\n' > "$build/tmp/bench-texts.tsv"
    out="$(run --text-model "$(win "$text_model")" --text-prompt "$(win "$prompt")" --text-context 2 --text-tokens 5 \
        --text-list "$(win "$build/tmp/bench-texts.tsv")")"; code=$?
    [[ $code == 0 ]] && python3 -I -c '
import json, sys
rows = [json.loads(l) for l in sys.argv[1].splitlines() if l.startswith("{")]
a, b, alone = (r["answer"] for r in rows)
assert "Paris" in a["text"] and "Rom" in b["text"] and "Rom" in alone["text"], rows
assert [r["id"] for r in rows] == ["a", "a", "b"] and all(x["new_tokens"] <= 5 and x["ms"] > 0 for x in (a, b)), rows
assert b["prompt_tokens"] > alone["prompt_tokens"], "the sentence before is in the prompt, but not for another id"
assert all(r["gpu_bytes"] > 5e8 for r in rows), "the model is on the graphics card"
' "$out"; check "--text-list: answers, with the sentences before" $? "$out"
    out="$(run --plugin-dir "$echo_dir" --engine echo-engine --model none --text-model "$(win "$text_model")" \
        --text-prompt "$(win "$prompt")" --text-tokens 5 "$jfk")"; code=$?
    [[ $code == 0 ]] && python3 -I -c '
import json, sys
r = [json.loads(l) for l in sys.argv[1].splitlines() if l.startswith("{")][0]
shown = 0
for c in r["clips"]:
    a = c["answer"]
    assert abs(a["emit_ms"] - (max(shown, c["emit_ms"]) + a["ms"])) < 0.3, c  # after its text and the answer before
    shown = a["emit_ms"]
' "$out"; check "--text-model: an answer for every clip, and when it shows" $? "$out"
    # An answer cut after any number of tokens is still whole characters, and a sentence that is
    # too long only with the one before fails alone: the next one doesn't get that context again.
    printf '%s\n' '{each}{text}{/each}Repeat: 😀🦊漢字𠮷 {text}' > "$build/tmp/bench-cut.txt"
    python3 -I -c 'for n in (3700, 500, 500): print("a\t" + "word " * n)' > "$build/tmp/bench-long.tsv"
    good=0
    for n in 1 2 3 4 5 6 7 8; do
        "$exe" --settings-dir "$settings" --text-model "$(win "$text_model")" \
            --text-prompt "$(win "$build/tmp/bench-cut.txt")" --text-context 2 --text-tokens $n \
            --text-list "$(win "$build/tmp/bench-long.tsv")" 2>/dev/null > "$build/tmp/bench-cut.jsonl"
        [[ $? == 1 ]] && python3 -I -c '
import json, sys
a = [json.loads(l)["answer"] for l in open(sys.argv[1], encoding="utf-8")]  # strict: a broken character stops it
assert "text" in a[0] and "error" in a[1] and "text" in a[2], a
' "$build/tmp/bench-cut.jsonl" && good=$((good + 1))
    done
    [[ $good == 8 ]]; check "whole characters when cut, and one failed sentence fails alone" $? "$good of 8"
    out="$(run --text-model "$(win "$prompt")" --text-prompt "$(win "$prompt")" --text-list "$(win "$prompt")")"; code=$?
    [[ $code == 1 && "$out" == *"the text model didn't load"* ]]; check "a file that isn't a model" $? "$out"
else
    echo "skip: a text model (no models/*.gguf or rty-llama.dll)"
fi
exit $fail
