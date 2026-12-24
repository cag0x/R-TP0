"""Issue #51's tables from matrix.sh's runs: WER per set, the detector's speech passed and false alarms, and speed.

    summary.py <model name, e.g. ggml-small-q5_1> [--per-set] [<run suffix>...]

--per-set prints one table per set instead, a row per run and a column per metric (see per_set()).

Reads build/tmp/baseline/results/<model>-<run>/scores.json (score.py) and denoise/<denoiser>/speed.json (denoise.py);
prints Markdown. Runs: orig (the sets as they are), <denoiser>-cfar-only (the CFAR hears the denoised audio, Whisper
the original), <denoiser>-both (both hear it), vad-<orig|denoiser> (no CFAR: the whole file to Whisper, with no speech detection; the
name is from a VAD setting that never worked, #186).
"""

import json
import math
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


def fmt(v, spec, nan=""):
    return nan if v is None or math.isnan(v) else format(v, spec)


def pair(r, key, whole):
    """A metric's median / 90th percentile, or n/a for a whole-file run."""
    return "n/a" if whole else f"{fmt(r[key + '_p50'], '.0f', '-')} / {fmt(r[key + '_p90'], '.0f', '-')}"


def per_set(all_runs):
    """A table per set: every metric score.py has, a row per run. VAD runs are one clip per file: no delay or lag."""
    print(
        "Per set, each run: WER % (lower is better) and its substituted / deleted / inserted words, of the reference's;"
        " BLEU and chrF (FLEURS, higher is better); speech passed = reference speech inside the detector's clips and"
        " false = seconds of clips with no speech (LibriSpeech only); delay = end of speech to its text, median / 90th"
        " percentile ms; RTF = Whisper's time / audio time; changes/min = shown words later replaced, per minute; lag ="
        " a word's spoken end to its final text, median / 90th percentile ms. Whole-file VAD runs have no delay or lag"
        " (their text comes at the end of the file).\n"
    )
    for name in SETS:
        rows = [(run, r[name]) for run, r in all_runs.items() if name in r]
        if not rows:
            continue
        fleurs = name.startswith("fleurs")
        libri = name.startswith("libri")
        head = ["run", "BLEU", "chrF"] if fleurs else ["run", "WER %", "sub", "del", "ins"]
        head += ["passed", "false s"] if libri else []
        head += ["delay p50/p90", "RTF", "changes/min", "lag p50/p90"]
        words = "" if fleurs else f", {rows[0][1].get('words', '?')} reference words"
        print(f"**{name}**{words}\n")
        print("| " + " | ".join(head) + " |\n|" + "---|" * len(head))
        for run, r in rows:
            whole = run.startswith("vad")
            cells = [run]
            cells += (
                [fmt(r.get("bleu"), ".1f"), fmt(r.get("chrf"), ".1f")]
                if fleurs
                else [fmt(r.get("wer"), ".1f"), str(r.get("sub", "")), str(r.get("dele", "")), str(r.get("ins", ""))]
            )
            if libri:
                cells += (
                    [
                        f"{100 * r['passed_s'] / r['speech_s']:.0f}% ({r['passed_s']:.0f} of {r['speech_s']:.0f} s)",
                        f"{r['false_s']:.1f}",
                    ]
                    if "passed_s" in r
                    else ["n/a", "n/a"]
                )
            cells += [
                pair(r, "delay", whole),
                fmt(r["rtf"], ".3f"),
                "n/a" if whole else fmt(r["changes_per_min"], ".1f"),
                pair(r, "lag", whole),
            ]
            print("| " + " | ".join(cells) + " |")
        print()


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    model = sys.argv[1]
    args = sys.argv[2:]
    if "--per-set" in args:
        args.remove("--per-set")
        return per_set(runs(model, args))
    all_runs = runs(model, args)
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
