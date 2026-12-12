"""Scores r-tp0-bench results against the references: one Markdown table row per set.

score.py <results dir> [<set>...]     results dir: <set>.jsonl files from run.sh

WER     word error rate, corpus-wide, after OpenAI Whisper's English normaliser (case, punctuation, numbers,
        spelling, fillers like "um"); lower is better. Insertions count, so it can pass 100%.
BLEU    translation quality against the English reference (sacrebleu); higher is better. chrF likewise.
delay   from the end of a clip's speech to its text on the simulated clock: median and 90th percentile.
RTF     engine time / audio time; below 1 keeps up with live audio.
changes/min, shown, lag: how the subtitle feels (jank), see jank.py.
passed  LibriSpeech sets only: seconds of reference speech inside the detector's clips, of all of it; higher is
        better. The reference speech is the 20 ms cells of the libri_clean file (the noise sets mix noise into the
        same files) louder than its quiet floor (10th percentile) + 12 dB.
false   LibriSpeech sets only: seconds of clips with no reference speech in them (false alarms); lower is better.
        Neither is measured when the whole file is one clip (r-tp0-bench --detector none).
"""

import json
import sys
from pathlib import Path

import jiwer
import numpy as np
import sacrebleu
import soundfile as sf
from whisper_normalizer.english import EnglishTextNormalizer

sys.path.insert(0, str(Path(__file__).parent))  # run with -I: jank.py beside it
from jank import jank

SETS = Path(__file__).resolve().parents[2] / "build/tmp/baseline/sets"
normalize = EnglishTextNormalizer()


def read_refs(path):
    return dict(line.rstrip("\n").split("\t", 1) for line in open(path, encoding="utf-8"))


def pct(values, q):
    return float(np.percentile(values, q)) if values else float("nan")


CELL_MS = 20


def speech_cells(uid):
    """The clean file's speech: one bool per 20 ms cell (see passed in the module doc)."""
    x, rate = sf.read(SETS / "libri_clean" / f"{uid}.wav", dtype="float32")
    n = rate * CELL_MS // 1000
    db = 10 * np.log10(np.mean(x[: len(x) // n * n].reshape(-1, n) ** 2, axis=1) + 1e-12)
    return db > np.percentile(db, 10) + 12


def detection(runs, ids):
    """Seconds of reference speech, of it inside clips, and of clips without any (see passed / false)."""
    speech = passed = false = 0.0
    for uid in ids:
        cells = speech_cells(uid)
        inside = np.zeros(len(cells), bool)
        for c in runs[uid]["clips"]:
            a, b = c["start_ms"] // CELL_MS, min(c["end_ms"] // CELL_MS, len(cells))
            inside[a:b] = True
            if b > a and not cells[a:b].any():
                false += (b - a) * CELL_MS / 1000
        speech += cells.sum() * CELL_MS / 1000
        passed += (cells & inside).sum() * CELL_MS / 1000
    return speech, passed, false


def score(results_dir, name):
    refs = read_refs(SETS / name / "refs.tsv")
    runs = {}
    for line in (results_dir / f"{name}.jsonl").read_text(encoding="utf-8").splitlines():
        r = json.loads(line)
        runs[r["id"]] = r
    missing = [uid for uid in refs if uid not in runs or "error" in runs[uid]]
    ids = [uid for uid in refs if uid not in missing]
    hyps = [runs[uid]["text"] for uid in ids]
    delays = [c["emit_ms"] - c["speech_end_ms"] for uid in ids for c in runs[uid]["clips"] if c["glued"]]
    compute = sum(runs[uid]["compute_ms"] for uid in ids)
    audio = sum(runs[uid]["audio_ms"] for uid in ids)
    gone, lags = [], []
    for uid in ids:
        g, lag = jank(runs[uid])
        gone += g
        lags += lag
    row = {
        "set": name,
        "files": len(ids),
        "missing": len(missing),
        "delay_p50": pct(delays, 50),
        "delay_p90": pct(delays, 90),
        "rtf": compute / audio if audio else float("nan"),
        "changes_per_min": len(gone) / (audio / 60000) if audio else float("nan"),
        "shown_p50": pct(gone, 50),
        "shown_p90": pct(gone, 90),
        "lag_p50": pct(lags, 50),
        "lag_p90": pct(lags, 90),
    }
    whole = all(len(runs[u]["clips"]) == 1 and runs[u]["clips"][0]["start_ms"] == 0 for u in ids)
    if name.startswith("libri") and ids and not whole:
        row["speech_s"], row["passed_s"], row["false_s"] = detection(runs, ids)
    if name.startswith("fleurs"):
        row["bleu"] = sacrebleu.corpus_bleu(hyps, [[refs[uid] for uid in ids]]).score
        row["chrf"] = sacrebleu.corpus_chrf(hyps, [[refs[uid] for uid in ids]]).score
    else:
        ref_n = [normalize(refs[uid]) for uid in ids]
        hyp_n = [normalize(h) for h in hyps]
        out = jiwer.process_words(ref_n, hyp_n)
        row.update(
            wer=out.wer * 100,
            sub=out.substitutions,
            dele=out.deletions,
            ins=out.insertions,
            words=sum(len(r.split()) for r in ref_n),
        )
    return row


def ms(row, name):
    """A metric's p50 / p90 in ms, or "none" when nothing was measured (e.g. no word replaced)."""
    p50, p90 = row[f"{name}_p50"], row[f"{name}_p90"]
    return "none" if np.isnan(p50) else f"{p50:.0f} / {p90:.0f}"


def table(rows):
    lines = [
        (
            "| set | WER % (sub/del/ins of words) | BLEU | chrF | delay p50 / p90 (ms) | RTF "
            "| changes/min | shown p50 / p90 (ms) | lag p50 / p90 (ms) | passed s (%) | false s |"
        ),
        "|---|---|---|---|---|---|---|---|---|---|---|",
    ]
    for r in rows:
        wer = f"{r['wer']:.1f} ({r['sub']}/{r['dele']}/{r['ins']} of {r['words']})" if "wer" in r else ""
        bleu = f"{r['bleu']:.1f}" if "bleu" in r else ""
        chrf = f"{r['chrf']:.1f}" if "chrf" in r else ""
        miss = f" ({r['missing']} missing)" if r["missing"] else ""
        det = (
            f"{r['passed_s']:.0f} of {r['speech_s']:.0f} ({100 * r['passed_s'] / r['speech_s']:.0f}%) | {r['false_s']:.1f}"
            if "passed_s" in r
            else " | "
        )
        lines.append(
            f"| {r['set']}{miss} | {wer} | {bleu} | {chrf} | "
            f"{ms(r, 'delay')} | {r['rtf']:.3f} | {r['changes_per_min']:.1f} | {ms(r, 'shown')} | {ms(r, 'lag')} | {det} |"
        )
    return "\n".join(lines)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    results = Path(sys.argv[1])
    names = sys.argv[2:] or sorted(p.stem for p in results.glob("*.jsonl"))
    rows = [score(results, n) for n in names]
    print(table(rows))
    (results / "scores.json").write_text(json.dumps(rows, indent=1))


if __name__ == "__main__":
    main()
