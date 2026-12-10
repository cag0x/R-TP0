"""Scores r-tp0-bench results against the references: one Markdown table row per set.

score.py <results dir> [<set>...]     results dir: <set>.jsonl files from run.sh

WER     word error rate, corpus-wide, after OpenAI Whisper's English normaliser (case, punctuation, numbers,
        spelling, fillers like "um"); lower is better. Insertions count, so it can pass 100%.
BLEU    translation quality against the English reference (sacrebleu); higher is better. chrF likewise.
delay   from the end of a clip's speech to its text on the simulated clock: median and 90th percentile.
RTF     engine time / audio time; below 1 keeps up with live audio.
changes/min, shown, lag: how the subtitle feels (jank), see jank.py.
"""

import json
import sys
from pathlib import Path

import jiwer
import numpy as np
import sacrebleu
from whisper_normalizer.english import EnglishTextNormalizer

sys.path.insert(0, str(Path(__file__).parent))  # run with -I: jank.py beside it
from jank import jank

SETS = Path(__file__).resolve().parents[2] / "build/tmp/baseline/sets"
normalize = EnglishTextNormalizer()


def read_refs(path):
    return dict(line.rstrip("\n").split("\t", 1) for line in open(path, encoding="utf-8"))


def pct(values, q):
    return float(np.percentile(values, q)) if values else float("nan")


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
            "| changes/min | shown p50 / p90 (ms) | lag p50 / p90 (ms) |"
        ),
        "|---|---|---|---|---|---|---|---|---|",
    ]
    for r in rows:
        wer = f"{r['wer']:.1f} ({r['sub']}/{r['dele']}/{r['ins']} of {r['words']})" if "wer" in r else ""
        bleu = f"{r['bleu']:.1f}" if "bleu" in r else ""
        chrf = f"{r['chrf']:.1f}" if "chrf" in r else ""
        miss = f" ({r['missing']} missing)" if r["missing"] else ""
        lines.append(
            f"| {r['set']}{miss} | {wer} | {bleu} | {chrf} | "
            f"{ms(r, 'delay')} | {r['rtf']:.3f} | {r['changes_per_min']:.1f} | {ms(r, 'shown')} | {ms(r, 'lag')} |"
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
