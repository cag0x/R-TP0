"""The baseline's tuning / test split: which utterances tuning may look at, and which are held out to accept a change.

split.py <set dir> [tune|test|all] [<sample size> <seed>]

Prints the set's utterance ids (its .wav files' names) in the part, one per line. The ids are ranked by a hash of
the id, and the first TEST_SHARE of them (rounded) are test: an exact share even in a set of 10, and a stable one,
since adding files to a set moves at most the utterance at the border. The noise copies of a file (libri_cafe_10's
libri-1089 is libri_clean's libri-1089) have the same id, so they're in the same part as the original: tuning never
hears a test recording with other noise. With a sample size and a seed, a random sample of the part (the seed
recorded with the run): each tuning run can look at other utterances, so no setting is fitted to the same few. Standard library only; python3 split.py --self-test checks it.
"""

import hashlib
import random
import sys
from pathlib import Path

TEST_SHARE = 0.3  # held out: 30% of each set, rounded
SALT = "r-tp0-split-1"  # changing it re-splits every set: only with a new results baseline


def rank(uid):
    """An id's place in the split order: its salted hash."""
    return hashlib.sha256(f"{SALT}:{uid}".encode()).digest()


def test_ids(all_ids):
    """The held-out ids of a set: the first TEST_SHARE of them by rank."""
    return set(sorted(all_ids, key=rank)[: round(TEST_SHARE * len(all_ids))])


def ids(set_dir, which="all", sample=0, seed=0):
    """The ids of a set's part, sorted; a seeded random sample of them if sample > 0."""
    found = sorted(p.stem for p in Path(set_dir).glob("*.wav"))
    test = test_ids(found)
    chosen = [u for u in found if which == "all" or (u in test) == (which == "test")]
    if 0 < sample < len(chosen):
        chosen = sorted(random.Random(seed).sample(chosen, sample))
    return chosen


def _self_test():
    names = [f"utt-{i}" for i in range(10)]
    test = test_ids(names)
    assert len(test) == 3, test  # exactly 30% of 10
    assert test == test_ids(list(reversed(names)))  # by id, not by order
    grown = test_ids(names + ["utt-new"])  # 11 files: still 3 held out, at most one of them changed
    assert len(grown) == 3 and len(grown & test) >= 2, (test, grown)
    assert test_ids(["only"]) == set()  # one file: it's all tuning
    many = [f"u{i}" for i in range(1000)]
    assert len(test_ids(many)) == 300
    assert sorted(random.Random(7).sample(many, 5)) == sorted(random.Random(7).sample(many, 5))  # a seed repeats
    print("split.py: self-test passed")


def main():
    if sys.argv[1:] == ["--self-test"]:
        return _self_test()
    if (
        not 2 <= len(sys.argv) <= 5
        or len(sys.argv) == 4
        or (len(sys.argv) > 2 and sys.argv[2] not in ("tune", "test", "all"))
    ):
        sys.exit(__doc__)
    which = sys.argv[2] if len(sys.argv) > 2 else "all"
    sample, seed = (int(sys.argv[3]), int(sys.argv[4])) if len(sys.argv) == 5 else (0, 0)
    print("\n".join(ids(sys.argv[1], which, sample, seed)))


if __name__ == "__main__":
    main()
