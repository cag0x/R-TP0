"""Scores r-tp0-bench results against the references: one Markdown table row per set.

score.py <results dir> [<set>...]                  results dir: <set>.jsonl files from run.sh
score.py --compare <dir A> <dir B> [<set>...]      run B against run A on the same utterances

[a, b]  a 95% confidence interval: the range the number would likely fall in on other utterances like these,
        from 1000 bootstrap resamples of the set's utterances (stats.py, fixed seed). Wide with few utterances.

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

The second table is the WER of each utterance (a file of the set) on its own: mean, standard deviation, median and
90th percentile, to see whether errors are spread out or come from a few utterances.
--compare: B minus A for WER (and BLEU, chrF) and the median delay, on the utterances both runs have, with a
paired 95% interval (the same resamples for both runs) and how often B is lower in the resamples: near 100%, B
is lower on utterances like these; near 50%, no difference shows.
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
from stats import bootstrap, paired, pooled, ratio, summary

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
    listed = results_dir / f"{name}.list"  # run.sh's files: with PART, only part of the set
    if listed.exists():
        ran = {line.split("\t", 1)[0] for line in listed.read_text(encoding="utf-8").splitlines()}
        refs = {uid: ref for uid, ref in refs.items() if uid in ran}
    runs = {}
    for line in (results_dir / f"{name}.jsonl").read_text(encoding="utf-8").splitlines():
        r = json.loads(line)
        runs[r["id"]] = r
    missing = [uid for uid in refs if uid not in runs or "error" in runs[uid]]
    ids = [uid for uid in refs if uid not in missing]
    hyps = [runs[uid]["text"] for uid in ids]
    utt_delays = [[c["emit_ms"] - c["speech_end_ms"] for c in runs[uid]["clips"] if c["glued"]] for uid in ids]
    delays = [d for u in utt_delays for d in u]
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
        "delay_p50_ci": bootstrap(len(ids), pooled(utt_delays, 50)),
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
    row["utts"] = [{"id": uid, "delays": d} for uid, d in zip(ids, utt_delays)]
    if name.startswith("fleurs"):
        for u, uid, h in zip(row["utts"], ids, hyps):
            u.update(ref=refs[uid], hyp=h)  # for --compare's paired BLEU and chrF
        bleu, chrf = translation_stats([refs[uid] for uid in ids], hyps)
        every = list(range(len(ids)))
        row["bleu"], row["chrf"] = bleu(every), chrf(every)
        row["bleu_ci"], row["chrf_ci"] = bootstrap(len(ids), bleu), bootstrap(len(ids), chrf)
    else:
        ref_n = [normalize(refs[uid]) for uid in ids]
        hyp_n = [normalize(h) for h in hyps]
        for u, r, h in zip(row["utts"], ref_n, hyp_n):
            if r.strip():  # an empty reference has no WER
                o = jiwer.process_words(r, h)
                u.update(words=len(r.split()), sub=o.substitutions, dele=o.deletions, ins=o.insertions)
        scored = [u for u in row["utts"] if "words" in u]
        errors = [u["sub"] + u["dele"] + u["ins"] for u in scored]
        words = [u["words"] for u in scored]
        row.update(
            wer=100 * sum(errors) / sum(words) if sum(words) else float("nan"),
            wer_ci=tuple(100 * v for v in bootstrap(len(scored), ratio(errors, words))),
            utt_wer=summary([100 * e / w for e, w in zip(errors, words)]),
            sub=sum(u["sub"] for u in scored),
            dele=sum(u["dele"] for u in scored),
            ins=sum(u["ins"] for u in scored),
            words=sum(words),
        )
    return row


def translation_stats(refs, hyps):
    """BLEU and chrF of the drawn utterances, as stats for bootstrap()."""

    def bleu(idx):
        return sacrebleu.corpus_bleu([hyps[i] for i in idx], [[refs[i] for i in idx]]).score

    def chrf(idx):
        return sacrebleu.corpus_chrf([hyps[i] for i in idx], [[refs[i] for i in idx]]).score

    return bleu, chrf


def ms(row, name):
    """A metric's p50 / p90 in ms, or "none" when nothing was measured (e.g. no word replaced)."""
    p50, p90 = row[f"{name}_p50"], row[f"{name}_p90"]
    return "none" if np.isnan(p50) else f"{p50:.0f} / {p90:.0f}"


def ci(interval, digits=1):
    """A 95% interval as " [a, b]", or "" when there is none."""
    a, b = interval
    return "" if np.isnan(a) else f" [{a:.{digits}f}, {b:.{digits}f}]"


def table(rows):
    lines = [
        (
            "| set | WER % [95% CI] (sub/del/ins of words) | BLEU [95% CI] | chrF [95% CI] "
            "| delay p50 [95% CI] / p90 (ms) | RTF "
            "| changes/min | shown p50 / p90 (ms) | lag p50 / p90 (ms) | passed s (%) | false s |"
        ),
        "|---|---|---|---|---|---|---|---|---|---|---|",
    ]
    for r in rows:
        wer = (
            f"{r['wer']:.1f}{ci(r['wer_ci'])} ({r['sub']}/{r['dele']}/{r['ins']} of {r['words']})" if "wer" in r else ""
        )
        bleu = f"{r['bleu']:.1f}{ci(r['bleu_ci'])}" if "bleu" in r else ""
        chrf = f"{r['chrf']:.1f}{ci(r['chrf_ci'])}" if "chrf" in r else ""
        delay = (
            "none"
            if np.isnan(r["delay_p50"])
            else f"{r['delay_p50']:.0f}{ci(r['delay_p50_ci'], 0)} / {r['delay_p90']:.0f}"
        )
        miss = f" ({r['missing']} missing)" if r["missing"] else ""
        det = (
            f"{r['passed_s']:.0f} of {r['speech_s']:.0f} ({100 * r['passed_s'] / r['speech_s']:.0f}%) | {r['false_s']:.1f}"
            if "passed_s" in r
            else " | "
        )
        lines.append(
            f"| {r['set']}{miss} | {wer} | {bleu} | {chrf} | "
            f"{delay} | {r['rtf']:.3f} | {r['changes_per_min']:.1f} | {ms(r, 'shown')} | {ms(r, 'lag')} | {det} |"
        )
    per_utt = [r for r in rows if "utt_wer" in r]
    if per_utt:
        lines += [
            "",
            "| set | utterances | WER % per utterance: mean | sd | median | p90 |",
            "|---|---|---|---|---|---|",
        ]
        for r in per_utt:
            u = r["utt_wer"]
            lines.append(
                f"| {r['set']} | {u['n']} | {u['mean']:.1f} | {u['sd']:.1f} | {u['median']:.1f} | {u['p90']:.1f} |"
            )
    return "\n".join(lines)


def compare(a, b):
    """B minus A on the utterances both have, one row per metric: WER (or BLEU and chrF) and the median delay, each
    with its values for A and B, the difference, its paired 95% interval and how often B was lower."""
    ua, ub = {u["id"]: u for u in a["utts"]}, {u["id"]: u for u in b["utts"]}
    ids = [i for i in ua if i in ub and ("words" in ua[i]) == ("words" in ub[i])]
    pa, pb = [ua[i] for i in ids], [ub[i] for i in ids]
    stats = {}
    if "wer" in a and "wer" in b:
        # An utterance with an empty reference has no words in either run (score() leaves it out): it adds nothing
        # to the WER, but its delays still count.
        words = [u.get("words", 0) for u in pa]
        err = [[u.get("sub", 0) + u.get("dele", 0) + u.get("ins", 0) for u in p] for p in (pa, pb)]
        stats["WER %"] = [lambda idx, e=e: 100 * ratio(e, words)(idx) for e in err]
    if "bleu" in a and "bleu" in b:
        ta, tb = (translation_stats([u["ref"] for u in p], [u["hyp"] for u in p]) for p in (pa, pb))
        stats["BLEU"], stats["chrF"] = [ta[0], tb[0]], [ta[1], tb[1]]
    stats["delay p50 (ms)"] = [pooled([u["delays"] for u in p], 50) for p in (pa, pb)]
    every = list(range(len(ids)))
    out = []
    for metric, (sa, sb) in stats.items():
        diff, interval, lower = paired(len(ids), sa, sb)
        out.append(
            {
                "set": a["set"],
                "utts": len(ids),
                "metric": metric,
                "a": sa(every),
                "b": sb(every),
                "diff": diff,
                "ci": interval,
                "lower": lower,
            }
        )
    return out


def compare_table(rows, name_a, name_b):
    lines = [
        f"B = {name_b} against A = {name_a}: B minus A [paired 95% CI], and how often B was lower in the resamples.",
        "Lower is better for WER and delay, higher for BLEU and chrF.",
        "",
        "| set | utterances | metric | A | B | B - A [95% CI] | B lower |",
        "|---|---|---|---|---|---|---|",
    ]
    for r in rows:
        if np.isnan(r["diff"]):
            lines.append(f"| {r['set']} | {r['utts']} | {r['metric']} | none | none | | |")
            continue
        digits = 0 if r["metric"].startswith("delay") else 1
        lines.append(
            f"| {r['set']} | {r['utts']} | {r['metric']} | {r['a']:.{digits}f} | {r['b']:.{digits}f} "
            f"| {r['diff']:+.{digits}f}{ci(r['ci'], digits)} | {100 * r['lower']:.0f}% |"
        )
    return "\n".join(lines)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    if sys.argv[1] == "--compare":
        if len(sys.argv) < 4:
            sys.exit(__doc__)
        dir_a, dir_b = Path(sys.argv[2]), Path(sys.argv[3])
        names = sys.argv[4:] or sorted(p.stem for p in dir_a.glob("*.jsonl") if (dir_b / p.name).exists())
        pairs = [row for n in names for row in compare(score(dir_a, n), score(dir_b, n))]
        print(compare_table(pairs, dir_a.name, dir_b.name))
        return
    results = Path(sys.argv[1])
    names = sys.argv[2:] or sorted(p.stem for p in results.glob("*.jsonl"))
    rows = [score(results, n) for n in names]
    print(table(rows))
    (results / "scores.json").write_text(json.dumps(rows, indent=1))


if __name__ == "__main__":
    main()
