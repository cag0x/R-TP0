"""Jank metrics: how the subtitle feels, from the timeline r-tp0-bench writes ([ms, whole subtitle text] per change).

changes/min     words replaced or removed while shown, per minute of audio; lower is better
shown p50/p90   how long each later-replaced word was on screen (ms); under ~200 ms is barely seen
lag p50/p90     from a word's spoken end to when it took its final form (ms); lower is better

Run it directly for its self-test.
"""

from difflib import SequenceMatcher


def replay(timeline):
    """Replays a timeline word by word.

    Returns the last words shown, the ms each took that form, and the screen times (ms) of the words replaced or
    removed on the way.
    """
    words, since, gone = [], [], []
    for ms, text in timeline:
        new, times = text.split(), []
        for op, a0, a1, b0, b1 in SequenceMatcher(None, words, new, autojunk=False).get_opcodes():
            if op == "equal":
                times += since[a0:a1]
            else:
                gone += [ms - t for t in since[a0:a1]]
                times += [ms] * (b1 - b0)
        words, since = new, times
    return words, since, gone


def spoken_ends(clips):
    """Estimated spoken end (ms) of each committed word, in order.

    shortcut: a clip's words are spread evenly from its start to its speech end, and the glue drops leading words;
    use the engine's per-word timestamps once it reports them.
    """
    ends = []
    for c in clips:
        n, kept = len(c["text"].split()), len(c["glued"].split())
        step = (c["speech_end_ms"] - c["start_ms"]) / n if n else 0
        ends += [c["start_ms"] + step * (k + 1) for k in range(n - kept, n)]
    return ends


def jank(run):
    """One bench result line's jank: (screen times of replaced words, word lags), both in ms."""
    _, since, gone = replay(run.get("timeline", []))
    return gone, [t - end for t, end in zip(since, spoken_ends(run["clips"]))]  # committed words lead the text


def _self_test():
    tl = [[1000, "hello word"], [1300, "hello world how"], [2000, "hello world how are you"]]
    words, since, gone = replay(tl)
    assert words == ["hello", "world", "how", "are", "you"], words
    assert since == [1000, 1300, 1300, 2000, 2000], since
    assert gone == [300], gone  # "word" was shown 300 ms before "world" replaced it
    assert replay([[5, "a b"], [9, "a"]])[2] == [4]  # a removed word counts too
    clips = [
        {"start_ms": 0, "speech_end_ms": 900, "text": "one two three", "glued": "one two three"},
        {"start_ms": 600, "speech_end_ms": 1400, "text": "three four", "glued": "four"},
    ]
    assert spoken_ends(clips) == [300, 600, 900, 1400], spoken_ends(clips)
    run = {"clips": clips, "timeline": [[1000, "one two three"], [1500, "one two three four maybe"]]}
    assert jank(run) == ([], [700, 400, 100, 100]), jank(run)  # the provisional "maybe" has no clip: no lag
    print("jank.py: self-test passed")


if __name__ == "__main__":
    _self_test()
