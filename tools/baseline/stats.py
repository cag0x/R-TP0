"""The baseline's metrics as distributions: summaries, and bootstrap confidence intervals over utterances.

A set's score (its WER, its median delay) comes from a handful of utterances, so it moves when the utterances do.
bootstrap() resamples the utterances with replacement, recomputes the score each time and reports the middle 95% of
those scores: the range the score would likely fall in on other utterances like these. paired() does the same for
the difference between two runs on the same utterances, so "B is better than A" comes with how sure we are.
Standard library only (no numpy), so its self-test runs anywhere: python3 stats.py.
"""

import math
import random
import statistics

RESAMPLES = 1000  # bootstrap resamples: enough for a stable 95% interval
SEED = 56  # fixed, so the same results give the same intervals (issue #56)


def percentile(values, q):
    """The q-th percentile (0-100), linear between ranks as numpy's default; nan for no values."""
    if not values:
        return math.nan
    v = sorted(values)
    at = (len(v) - 1) * q / 100
    lo = math.floor(at)
    hi = min(lo + 1, len(v) - 1)
    return v[lo] + (v[hi] - v[lo]) * (at - lo)


def summary(values):
    """count, mean, standard deviation, median and 90th percentile of the values (nan where undefined)."""
    n = len(values)
    return {
        "n": n,
        "mean": statistics.fmean(values) if n else math.nan,
        "sd": statistics.stdev(values) if n > 1 else math.nan,
        "median": percentile(values, 50),
        "p90": percentile(values, 90),
    }


def _samples(n, resamples, seed):
    rng = random.Random(seed)
    for _ in range(resamples):
        yield [rng.randrange(n) for _ in range(n)]


def _interval(scores):
    scores = [s for s in scores if not math.isnan(s)]
    return (percentile(scores, 2.5), percentile(scores, 97.5)) if scores else (math.nan, math.nan)


def bootstrap(n, stat, resamples=RESAMPLES, seed=SEED):
    """A 95% interval for stat over n utterances: stat(indices) on resamples of range(n) with replacement."""
    if n == 0:
        return math.nan, math.nan
    return _interval([stat(idx) for idx in _samples(n, resamples, seed)])


def paired(n, stat_a, stat_b, resamples=RESAMPLES, seed=SEED):
    """Run B minus run A on the same n utterances: (difference, its 95% interval, share of resamples where B is
    lower). Both stats get the same resampled indices, so what the utterances share cancels out."""
    if n == 0:
        return math.nan, (math.nan, math.nan), math.nan
    every = list(range(n))
    diffs = [stat_b(idx) - stat_a(idx) for idx in _samples(n, resamples, seed)]
    kept = [d for d in diffs if not math.isnan(d)]
    lower = sum(d < 0 for d in kept) / len(kept) if kept else math.nan
    return stat_b(every) - stat_a(every), _interval(diffs), lower


def ratio(num, den):
    """A stat for bootstrap(): sum(num) / sum(den) over the drawn utterances, e.g. word errors / reference words."""

    def stat(idx):
        d = sum(den[i] for i in idx)
        return sum(num[i] for i in idx) / d if d else math.nan

    return stat


def pooled(per_utt, q):
    """A stat for bootstrap(): the q-th percentile of every value of the drawn utterances, e.g. clip delays."""
    return lambda idx: percentile([v for i in idx for v in per_utt[i]], q)


def _self_test():
    assert percentile([1, 2, 3, 4], 50) == 2.5
    assert percentile([10], 90) == 10
    assert math.isnan(percentile([], 50))
    s = summary([1, 2, 3, 4, 10])
    assert (s["n"], s["mean"], s["median"]) == (5, 4, 3), s
    assert abs(s["p90"] - 7.6) < 1e-9, s
    # Equal utterances: every resample is the same, so the interval is a point.
    errors, words = [1, 1, 1, 1], [10, 10, 10, 10]
    assert bootstrap(4, ratio(errors, words)) == (0.1, 0.1)
    # Varied utterances: the interval holds the whole set's value and is wider than a point.
    errors, words = [0, 5, 1, 9, 2, 0, 3, 7], [10, 10, 10, 10, 10, 10, 10, 10]
    lo, hi = bootstrap(8, ratio(errors, words))
    assert lo < 27 / 80 < hi, (lo, hi)
    assert bootstrap(8, ratio(errors, words)) == (lo, hi)  # fixed seed: the same interval every time
    # Paired: B makes one error fewer on every utterance, so it's lower in every resample.
    fewer = [max(e - 1, 0) for e in errors]
    diff, (dlo, dhi), share = paired(8, ratio(errors, words), ratio(fewer, words))
    assert math.isclose(diff, -6 / 80) and dhi < 0 and share == 1, (diff, dlo, dhi, share)
    # The same run against itself: no difference, never lower.
    assert paired(8, ratio(errors, words), ratio(errors, words)) == (0, (0, 0), 0)
    assert pooled([[100, 300], [200]], 50)([0, 1]) == 200
    print("stats.py: self-test passed")


if __name__ == "__main__":
    _self_test()
