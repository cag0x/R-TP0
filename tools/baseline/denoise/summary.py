"""Issue #51's tables from matrix.sh's runs: WER per set, the detector's speech passed and false alarms, and speed.

    summary.py <model name, e.g. ggml-small-q5_1> [<run suffix>...]

Reads build/tmp/baseline/results/<model>-<run>/scores.json (score.py) and denoise/<denoiser>/speed.json (denoise.py);
prints Markdown. Runs: orig (the sets as they are), <denoiser>-cfar-only (the CFAR hears the denoised audio, Whisper
the original), <denoiser>-both (both hear it), vad-<orig|denoiser> (no CFAR: Whisper's own VAD on the whole file).
"""

import json
import sys
from pathlib import Path

BASE = Path(__file__).resolve().parents[3] / "build/tmp/baseline"
DENOISERS = ["rnnoise", "deepfilternet", "gtcrn", "dtln"]
SETS = [
    "libri_clean",
    "libri_babble_10",
    "libri_babble_0",
    "libri_cafe_10",
    "libri_cafe_0",
    "ami_close",
    "ami_far",
    "tts_baseline",
    "fleurs_af",
]


def runs(model, wanted):
    names = wanted or (
        ["orig"]
        + [f"{d}-{m}" for m in ("cfar-only", "both") for d in DENOISERS]
        + ["vad-orig"]
        + [f"vad-{d}" for d in DENOISERS]
    )
    out = {}
    for n in names:
        f = BASE / "results" / f"{model}-{n}" / "scores.json"
        if f.exists():
            out[n] = {r["set"]: r for r in json.loads(f.read_text())}
    return out


def cell(r, key):
    if not r:
        return ""
    if key == "wer" and "wer" in r:
        return f"{r['wer']:.1f} ({r['sub']}/{r['dele']}/{r['ins']})"
    if key == "bleu" and "bleu" in r:
        return f"{r['bleu']:.1f}"
    if key == "passed":
        return f"{100 * r['passed_s'] / r['speech_s']:.0f}% ({r['passed_s']:.0f} s)" if "passed_s" in r else ""
    if key == "false":
        return f"{r['false_s']:.1f}" if "false_s" in r else ""
    return ""


def table(all_runs, key, sets):
    lines = ["| run | " + " | ".join(sets) + " |", "|---|" + "---|" * len(sets)]
    for name, rows in all_runs.items():
        lines.append(f"| {name} | " + " | ".join(cell(rows.get(s), key) for s in sets) + " |")
    return "\n".join(lines)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    model = sys.argv[1]
    all_runs = runs(model, sys.argv[2:])
    words = [s for s in SETS if s != "fleurs_af"]
    libri = [s for s in SETS if s.startswith("libri")]
    print("WER % (substituted / deleted / inserted words); lower is better:\n")
    print(table(all_runs, "wer", words))
    print("\nBLEU, FLEURS Afrikaans -> English; higher is better:\n")
    print(table(all_runs, "bleu", ["fleurs_af"]))
    print("\nSpeech passed by the detector: reference speech inside its clips, of all of it; higher is better:\n")
    print(table({k: v for k, v in all_runs.items() if not k.startswith("vad")}, "passed", libri))
    print("\nFalse alarms: seconds of clips with no reference speech; lower is better:\n")
    print(table({k: v for k, v in all_runs.items() if not k.startswith("vad")}, "false", libri))
    print("\nDenoiser speed (denoise.py, one CPU thread, all sets):\n")
    print("| denoiser | audio s | work s | real-time factor |\n|---|---|---|---|")
    for d in DENOISERS:
        f = BASE / "denoise" / d / "speed.json"
        if f.exists():
            s = json.loads(f.read_text())
            print(f"| {d} | {s['audio_s']:.0f} | {s['work_s']:.0f} | {s['rtf']:.4f} |")


if __name__ == "__main__":
    main()
