"""Answers questions about sound files and the bench's runs in a few lines of text, measured as the app's speech
detector measures (issue #193): the band 300-3400 Hz, 20 ms cells, 16 kHz.

    tools/signals.py levels <file.wav> [--csv <out.csv>]
    tools/signals.py cover <run.jsonl> --truth <truth.tsv>
    tools/signals.py trace <file.trace.json> [--truth <clean.wav | truth.tsv>]
    tools/signals.py mix <speech.wav> <sound.wav> --snr <dB> -o <out.wav> [--pauses <talk s>,<pause s>] [--truth-out <tsv>]
    tools/signals.py scale <file.wav> --loud <dBFS> -o <out.wav>
    tools/signals.py compare <before.wav> <after.wav> [--truth <clean.wav | truth.tsv>]

levels  the band's level per cell: loud parts (95th percentile), speech (the median of the cells within 25 dB of the
        loud parts), floor (5th percentile), the share of cells over -50 dBFS (the detector's default minimum), peak,
        clipped samples, and one number per second
cover   how much of the speech r-tp0-bench's clips hold, per file and in all; for a file without speech the seconds of
        clips per minute; the longest stretches of speech no clip holds
trace   what the detector did (r-tp0-bench --trace): where it found speech, and where it missed speech of the truth,
        by how much the power stayed under the threshold, and the debug marks per track

mix     speech with a sound behind it, the speech's loud cells <dB> over the sound's mean power, both in the band;
        the sound runs on from the start (or --start) and repeats if it is shorter. With --pauses, the speech comes in
        pieces with silence between them while the sound runs on, and --truth-out writes where the speech is
scale   a file made louder or quieter, so that its loud parts lie at a level
compare what lies between two files of the same sound, such as before and after a filter: the delay, the level
        change in the speech and in the pauses (the speech: the cells of the first file within 25 dB of its loud
        parts, or --truth's), per octave band, and how much of the second file is the first one (the signal to
        difference ratio)

truth.tsv, one line each: `<id> <TAB> <clean.wav>` (its speech: the cells within 25 dB of its loud parts) or
`<id> <TAB> <from s> <TAB> <to s>` (several lines for several stretches). The id is the bench's (its --list).

Needs numpy and soundfile (build/venv, from bootstrap.sh). `signals.py --self-test` checks it.
"""

import argparse
import csv
import json
import sys
from pathlib import Path

import numpy as np
import soundfile as sf

RATE = 16000  # the app's
CELL_MS = 20  # listening.cell_ms's default
LOW_HZ, HIGH_HZ = 300, 3400  # the detector's band filter: second-order Butterworth high and low pass
MIN_LEVEL_DB = -50  # listening.min_level_db's default
SPEECH_DB = 25  # a cell this close to the loud parts counts as speech, in a clean recording
QUIET_DB = -70  # never speech: digital silence and hum


def read(path):
    """A file's samples at RATE, mono (channels averaged, as the app mixes them)."""
    x, rate = sf.read(path, dtype="float32", always_2d=True)
    x = x.mean(axis=1)
    if rate != RATE:  # in the frequency domain: exact for whole files, and numpy has no resampler
        n = round(len(x) * RATE / rate)
        x = np.fft.irfft(np.fft.rfft(x)[: n // 2 + 1], n) * n / len(x)
    return x.astype(np.float32)


def need(x, path):
    """Stops the command if a file holds less than one cell (an empty or cut-off file)."""
    if len(x) < RATE * CELL_MS // 1000:
        sys.exit(f"{path}: too short for one cell")
    return x


def levels(x, cell_ms=CELL_MS):
    """dBFS per cell in the detector's band: the filters' gains, applied in the frequency domain to the whole file.
    Their phase is left out, which changes the power per cell only at sudden changes. Under one cell: none."""
    n = RATE * cell_ms // 1000
    if len(x) < n:
        return np.zeros(0)
    f = np.fft.rfftfreq(len(x), 1 / RATE) + 1e-9
    gain = 1 / np.sqrt(1 + (LOW_HZ / f) ** 4) / np.sqrt(1 + (f / HIGH_HZ) ** 4)
    y = np.fft.irfft(np.fft.rfft(x) * gain, len(x))
    return 10 * np.log10(np.mean(y[: len(y) // n * n].reshape(-1, n) ** 2, axis=1) + 1e-12)


def speech_cells(db):
    """Which cells of a clean recording are speech: within SPEECH_DB of its loud parts."""
    if not len(db):
        return np.zeros(0, bool)
    return db > max(np.percentile(db, 95) - SPEECH_DB, QUIET_DB)


def cells_of(spans_ms, n, cell_ms=CELL_MS):
    """A mask of n cells, set where the spans ([from ms, to ms)) lie."""
    m = np.zeros(n, bool)
    for a, b in spans_ms:
        m[max(0, int(a // cell_ms)) : max(0, int(-(-b // cell_ms)))] = True
    return m


def runs(mask):
    """The runs of set cells, as (first cell, the cell after), longest first."""
    edges = np.flatnonzero(np.diff(np.concatenate([[0], mask.astype(np.int8), [0]])))
    return sorted(zip(edges[::2].tolist(), edges[1::2].tolist()), key=lambda r: r[0] - r[1])


def stretches(mask, cell_ms=CELL_MS):
    """The runs of set cells, as (from s, to s), longest first."""
    return [(a * cell_ms / 1000, b * cell_ms / 1000) for a, b in runs(mask)]


def read_truth(path):
    """truth.tsv: {id: clean file (Path)} or {id: [(from s, to s), ...]}; a .wav is the truth of every id."""
    if str(path).lower().endswith(".wav"):
        return {None: Path(path)}
    out = {}
    for line in Path(path).read_text(encoding="utf-8").splitlines():
        parts = line.rstrip("\r\n").split("\t")
        if not parts[0] or parts[0].startswith("#"):
            continue
        if len(parts) == 2:
            out[parts[0]] = Path(parts[1])
        else:
            out.setdefault(parts[0], []).append((float(parts[1]), float(parts[2])))
    return out


def truth_mask(truth, id, n):
    """The truth's speech for an id over n cells, or None if the truth doesn't know the id."""
    t = truth.get(id, truth.get(None))
    if t is None:
        return None
    if isinstance(t, Path):
        m = speech_cells(levels(read(t)))
        return np.pad(m, (0, max(0, n - len(m))))[:n]
    return cells_of([(a * 1000, b * 1000) for a, b in t], n)


def write(path, x, what):
    """Writes 16 kHz float WAV, scaled down into -1..1 if needed (said, with by how much).
    Returns the gain in dB: 0, or what it was turned down by."""
    peak = float(np.max(np.abs(x))) if len(x) else 0
    if peak > 1:
        x = x / peak
        print(f"{what}: turned down by {20 * np.log10(peak):.1f} dB, it would have clipped")
    sf.write(path, x.astype(np.float32), RATE, subtype="FLOAT")
    return -20 * np.log10(peak) if peak > 1 else 0.0


def power(db):
    """The mean power of cells in dB, as dB."""
    return 10 * np.log10(np.mean(10 ** (db / 10))) if len(db) else float("nan")


def cmd_mix(args):
    x, y = need(read(args.speech), args.speech), need(read(args.sound), args.sound)
    spans = [(0, len(x))]
    if args.pauses:
        talk, pause = (int(float(v) * RATE) for v in args.pauses.split(","))
        parts = [x[i : i + talk] for i in range(0, len(x), talk)]
        x = np.concatenate([np.concatenate([np.zeros(pause, np.float32), p]) for p in parts])
        spans = [(k * (talk + pause) + pause, k * (talk + pause) + pause + len(p)) for k, p in enumerate(parts)]
    q = levels(x)
    speech = power(q[speech_cells(q)])
    start = int(args.start * RATE) % max(1, len(y))
    y = np.resize(np.roll(y, -start), len(x))
    sound = power(levels(y))
    gain = 10 ** ((speech - sound - args.snr) / 20)
    down = write(args.out, x + gain * y, args.out)
    print(
        f"{args.out}: {len(x) / RATE:.1f} s; speech {speech + down:.1f} dBFS, the sound {speech + down - args.snr:.1f}"
    )
    if args.truth_out:
        id = Path(args.out).stem
        with open(args.truth_out, "a", encoding="utf-8") as f:
            f.writelines(f"{id}\t{a / RATE:.3f}\t{b / RATE:.3f}\n" for a, b in spans)
    return 0


def cmd_scale(args):
    x = need(read(args.file), args.file)
    gain = 10 ** ((args.loud - np.percentile(levels(x), 95)) / 20)
    down = write(args.out, x * gain, args.out)
    print(f"{args.out}: {20 * np.log10(gain) + down:+.1f} dB, loud parts at {args.loud + down:.1f} dBFS")
    return 0


def delay(a, b, most):
    """By how many samples b comes later than a (cross-correlation, at most `most` either way)."""
    n = 1 << int(np.ceil(np.log2(len(a) + len(b))))
    c = np.fft.irfft(np.fft.rfft(b, n) * np.conj(np.fft.rfft(a, n)), n)
    c = np.concatenate([c[-most:], c[: most + 1]])
    return int(np.argmax(c)) - most


def cmd_compare(args):
    a, b = need(read(args.before), args.before), need(read(args.after), args.after)
    d = delay(a, b, min(RATE, len(a), len(b)) - 1)
    cut = max(0, -d)  # samples cut off the start of the first file
    if d > 0:
        b = b[d:]
    else:
        a = a[cut:]
    n = min(len(a), len(b))
    a, b = a[:n], b[:n]
    print(f"{args.after} against {args.before}: {n / RATE:.1f} s, later by {1000 * d / RATE:.1f} ms")
    qa, qb = levels(a), levels(b)
    sp = None
    if args.truth:  # laid over the first file as it was, then cut as it was (#231)
        shift = round(cut / (RATE * CELL_MS // 1000))
        sp = truth_mask(read_truth(args.truth), Path(args.before).stem, len(qa) + shift)
        sp = None if sp is None else sp[shift:]
    sp = speech_cells(qa) if sp is None else sp
    change = [
        f"{what} {power(qb[m]) - power(qa[m]):+.1f} dB" for what, m in (("speech", sp), ("pauses", ~sp)) if m.any()
    ]
    print(f"band level change: {', '.join(change)}, all {power(qb) - power(qa):+.1f} dB")
    if sp.all() or not sp.any():
        print("no pauses told apart from speech: give --truth (the first file is too noisy for the 25 dB rule)")
    g = float(np.dot(a, b) / (np.dot(a, a) + 1e-20))  # the gain that leaves the least difference
    diff = np.sum((b - g * a) ** 2) + 1e-20
    print(f"signal to difference: {10 * np.log10(np.sum((g * a) ** 2) / diff + 1e-20):.1f} dB, at a gain of {g:.3f}")
    fa, fb = np.abs(np.fft.rfft(a)) ** 2, np.abs(np.fft.rfft(b)) ** 2
    f = np.fft.rfftfreq(n, 1 / RATE)
    bands = []
    for mid in (63, 125, 250, 500, 1000, 2000, 4000, 8000):
        m = (f >= mid / np.sqrt(2)) & (f < min(mid * np.sqrt(2), RATE / 2))
        if m.any():
            bands.append(
                f"{mid if mid < 1000 else str(mid // 1000) + 'k'} {10 * np.log10((fb[m].sum() + 1e-20) / (fa[m].sum() + 1e-20)):+.1f}"
            )
    print("per octave (Hz dB):", ", ".join(bands))
    return 0


def cmd_levels(args):
    x = read(args.file)
    db = levels(x)
    sp = speech_cells(db)
    peak = float(np.max(np.abs(x))) if len(x) else 0
    print(f"{args.file}: {len(x) / RATE:.1f} s, band {LOW_HZ}-{HIGH_HZ} Hz in {CELL_MS} ms cells")
    if not len(db):
        print("too short for one cell")
        return 0
    print(
        f"loud {np.percentile(db, 95):.1f} dBFS, speech {np.median(db[sp]) if sp.any() else float('nan'):.1f}, "
        f"floor {np.percentile(db, 5):.1f}; over {MIN_LEVEL_DB} dBFS: {100 * np.mean(db > MIN_LEVEL_DB):.0f} % of cells"
    )
    print(
        f"peak {20 * np.log10(peak + 1e-12):.1f} dBFS, clipped samples {int(np.sum(np.abs(x) >= 0.999))}, "
        f"whole band RMS {10 * np.log10(np.mean(x.astype(np.float64) ** 2) + 1e-12):.1f} dBFS"
    )
    per_s = 1000 // CELL_MS
    seconds = [10 * np.log10(np.mean(10 ** (db[i : i + per_s] / 10))) for i in range(0, len(db), per_s)]
    print("per second (dBFS):", " ".join(f"{v:.0f}" for v in seconds[:120]) + (" ..." if len(seconds) > 120 else ""))
    if args.csv:
        with open(args.csv, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["from_s", "band_dbfs", "speech"])
            w.writerows(
                [round(i * CELL_MS / 1000, 3), round(float(v), 2), int(s)] for i, (v, s) in enumerate(zip(db, sp))
            )
    return 0


def cmd_cover(args):
    truth = read_truth(args.truth)
    lines = [json.loads(line) for line in Path(args.run).read_text(encoding="utf-8").splitlines() if line.strip()]
    failed = [r["id"] for r in lines if "error" in r]  # the bench couldn't read these files
    runs = [r for r in lines if "error" not in r]
    print(f"{'file':32} {'speech s':>8} {'in clips':>8} {'missed s':>8}  longest missed       clips s/min outside")
    total_speech = total_in = 0
    quiet_ms = quiet_clips = 0
    unknown, files = [], 0
    seen = {r["id"] for r in lines} | {None}
    for r in runs:
        n = int(-(-r["audio_ms"] // CELL_MS))
        sp = truth_mask(truth, r["id"], n)
        if sp is None:
            unknown.append(r["id"])
            continue
        clips = cells_of([(c["start_ms"], c["end_ms"]) for c in r["clips"]], n)
        missed = stretches(sp & ~clips)
        outside = (clips & ~sp).sum() * CELL_MS / 1000
        minutes = (~sp).sum() * CELL_MS / 60000
        longest = f"{missed[0][0]:.1f}-{missed[0][1]:.1f} s" if missed else "-"
        held = f"{100 * (sp & clips).sum() / sp.sum():.0f} %" if sp.any() else "-"
        print(
            f"{r['id'][:32]:32} {sp.sum() * CELL_MS / 1000:8.1f} {held:>8} {(sp & ~clips).sum() * CELL_MS / 1000:8.1f}"
            f"  {longest:20} {outside / minutes if minutes else 0:6.1f}"
        )
        files += 1
        total_speech += sp.sum()
        total_in += (sp & clips).sum()
        if not sp.any():
            quiet_ms += r["audio_ms"]
            quiet_clips += sum(c["end_ms"] - c["start_ms"] for c in r["clips"])
    if total_speech:
        print(
            f"all: {100 * total_in / total_speech:.1f} % of {total_speech * CELL_MS / 1000:.1f} s of speech in clips, "
            f"{files} file{'s' if files != 1 else ''}"
            + (f"; {len(set(truth) - seen)} more in the truth, not in the run" if set(truth) - seen else "")
        )
    if quiet_ms:
        print(f"files without speech: {quiet_clips / quiet_ms * 60:.1f} s of clips a minute")
    if unknown:
        print(f"not in the truth, left out: {', '.join(unknown)}")
    if failed:
        print(f"missing, the bench failed on them: {', '.join(failed)}")
    return 0


def cmd_trace(args):
    t = json.loads(Path(args.file).read_text(encoding="utf-8"))
    cell = t.get("cell_ms", CELL_MS)
    cells = np.array(t["cells"], dtype=float).reshape(-1, 3)
    power, threshold, alarm = cells[:, 0], cells[:, 1], cells[:, 2] > 0
    n = len(power)
    print(f"{t['id']}: {n * cell / 1000:.1f} s in {n} cells of {cell} ms")
    if not n:
        return 0
    clips = cells_of([(c["start_ms"], c["end_ms"]) for c in t["clips"]], n, cell)
    print(
        f"speech found in {100 * alarm.mean():.0f} % of the cells; {len(t['clips'])} clips, "
        f"{clips.sum() * cell / 1000:.1f} s"
    )
    if args.truth:
        sp = truth_mask(read_truth(args.truth), t["id"], n)
        if sp is None:
            print(f"the truth doesn't know {t['id']}")
        elif sp.any():
            miss = sp & ~alarm
            m = threshold[miss] - power[miss]
            blocked = (m <= 0).sum()  # over the threshold, under the minimum level
            print(
                f"truth: {sp.sum() * cell / 1000:.1f} s of speech; the detector missed {miss.sum() * cell / 1000:.1f} s "
                f"({100 * miss.sum() / sp.sum():.0f} %), outside clips {(sp & ~clips).sum() * cell / 1000:.1f} s"
            )
            if miss.any():
                print(
                    f"missed cells under the threshold by: < 3 dB {100 * np.mean((m > 0) & (m < 3)):.0f} %, "
                    f"3-6 dB {100 * np.mean((m >= 3) & (m < 6)):.0f} %, more {100 * np.mean(m >= 6):.0f} %; "
                    f"over it but under the minimum level {100 * blocked / miss.sum():.0f} %"
                )
                for i, j in runs(miss)[:5]:  # cells, not seconds: those would round to the next cell down (#232)
                    print(
                        f"  missed {i * cell / 1000:.2f}-{j * cell / 1000:.2f} s: power {np.median(power[i:j]):.1f} dBFS, "
                        f"threshold {np.median(threshold[i:j]):.1f}"
                    )
    tracks = {}
    for track, _ms, value, _text in t.get("marks", []):
        kind = tracks.setdefault(track, [0, 0])
        kind[value is None] += 1
    for track, (values, events) in sorted(tracks.items()):
        print(f"marks {track}: {values} values, {events} events")
    return 0


def _self_test():
    import tempfile

    rng = np.random.default_rng(1)
    s = np.arange(RATE) / RATE
    # A 1 kHz tone of amplitude a has a power of a²/2 in the band; 100 Hz falls 19 dB (second order at 300 Hz).
    db = levels(0.1 * np.sin(2 * np.pi * 1000 * s))
    assert abs(np.median(db) - 10 * np.log10(0.01 / 2)) < 0.2, np.median(db)
    low = levels(0.1 * np.sin(2 * np.pi * 100 * s))
    assert abs(np.median(db) - np.median(low) - 19.1) < 0.5, np.median(low)
    # Half a second of tone in noise 40 dB under it: speech is that half second.
    x = 0.001 * rng.standard_normal(2 * RATE).astype(np.float32)
    x[RATE // 2 : RATE] += 0.1 * np.sin(2 * np.pi * 1000 * s[: RATE // 2])
    sp = speech_cells(levels(x))
    assert stretches(sp) == [(0.5, 1.0)], stretches(sp)
    assert cells_of([(10, 50)], 5).tolist() == [True, True, True, False, False]
    assert stretches(np.array([1, 1, 0, 1, 1, 1, 0], bool)) == [(0.06, 0.12), (0.0, 0.04)]
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        sf.write(d / "clean.wav", x, RATE)
        t = np.arange(2 * 48000) / 48000  # the same at 48 kHz, louder, in stereo: the same speech
        y = 0.002 * rng.standard_normal(len(t)) + 0.2 * np.sin(2 * np.pi * 1000 * t) * ((t >= 0.5) & (t < 1))
        sf.write(d / "loud.wav", np.stack([y, y], 1).astype(np.float32), 48000)
        assert np.array_equal(speech_cells(levels(read(d / "loud.wav"))), sp)
        (d / "truth.tsv").write_text(f"a\t{d / 'clean.wav'}\nb\t0.5\t1.0\n", encoding="utf-8")
        truth = read_truth(d / "truth.tsv")
        assert truth_mask(truth, "a", 100).sum() == 25 and truth_mask(truth, "b", 100).sum() == 25
        assert truth_mask(truth, "c", 100) is None
        run = {"id": "b", "audio_ms": 2000, "clips": [{"start_ms": 600, "end_ms": 1500}]}
        (d / "run.jsonl").write_text(json.dumps(run) + "\n", encoding="utf-8")
        cells = [[-80.0, -60.0, 0]] * 100
        for i in range(25, 50):
            cells[i] = [-40.0, -42.0, 1] if i >= 30 else [-44.0, -42.0, 0]  # the first 0.1 s missed, by 2 dB
        trace = {"id": "b", "cell_ms": 20, "cells": cells, "clips": run["clips"], "marks": [["cfar", 600, None, "on"]]}
        (d / "b.trace.json").write_text(json.dumps(trace), encoding="utf-8")
        import contextlib
        import io

        def say(*argv):
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                main(list(argv))
            return out.getvalue()

        noise = 0.05 * rng.standard_normal(3 * RATE).astype(np.float32)
        sf.write(d / "noise.wav", noise, RATE)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            main(["mix", str(d / "clean.wav"), str(d / "noise.wav"), "--snr", "5", "-o", str(d / "mix.wav")])
            main(
                ["mix", str(d / "clean.wav"), str(d / "noise.wav"), "--snr", "0", "-o", str(d / "gaps.wav")]
                + ["--pauses", "0.4,1", "--truth-out", str(d / "gaps.tsv")]
            )
            main(["scale", str(d / "noise.wav"), "--loud", "-30", "-o", str(d / "quiet.wav")])
        behind = read(d / "mix.wav") - x  # the sound alone
        q = levels(x)
        assert abs(power(q[speech_cells(q)]) - power(levels(behind)) - 5) < 0.05
        assert len(read(d / "gaps.wav")) == 2 * RATE + 5 * RATE, len(read(d / "gaps.wav"))  # 5 pieces, 1 s before each
        assert (d / "gaps.tsv").read_text().splitlines()[1] == "gaps\t2.400\t2.800", (d / "gaps.tsv").read_text()
        assert abs(np.percentile(levels(read(d / "quiet.wav")), 95) + 30) < 0.01
        # A filter that halves the sound, 10 ms later, and takes 10 dB more off in the pauses. The pauses are noise
        # 30 dB under the tone: in cleaner ones the band filter's spread of the tone's sudden ends would count.
        z = 0.003 * rng.standard_normal(2 * RATE).astype(np.float32)
        z[RATE // 2 : RATE] += 0.1 * np.sin(2 * np.pi * 1000 * s[: RATE // 2])
        sf.write(d / "before.wav", z, RATE)
        y = 0.5 * np.concatenate([np.zeros(160, np.float32), z])
        y[160 : 160 + RATE // 2] *= 10 ** (-10 / 20)
        y[160 + RATE :] *= 10 ** (-10 / 20)
        sf.write(d / "after.wav", y, RATE)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            main(["compare", str(d / "before.wav"), str(d / "after.wav")])
        said = out.getvalue()
        assert "later by 10.0 ms" in said and "speech -6.0 dB" in said and "per octave (Hz dB): 63 -" in said, said
        assert abs(float(said.split("pauses ")[1].split(" dB")[0]) + 16) < 1, said  # the tone's ends spread a little
        # The second file 0.2 s earlier: the truth (the first file's speech at 0.5-1.0 s) moves with it (#231).
        y = z[RATE // 5 :].copy()
        y[: int(0.3 * RATE)] *= 10 ** (-10 / 20)
        y[int(0.8 * RATE) :] *= 10 ** (-10 / 20)
        sf.write(d / "earlier.wav", y, RATE)
        (d / "before.tsv").write_text("before\t0.5\t1.0\n", encoding="utf-8")
        said = say("compare", str(d / "before.wav"), str(d / "earlier.wav"), "--truth", str(d / "before.tsv"))
        assert "later by -200.0 ms" in said and abs(float(said.split("speech ")[1].split(" dB")[0])) < 0.3, said
        assert abs(float(said.split("pauses ")[1].split(" dB")[0]) + 10) < 1, said
        # A bench error line is listed as missing, and the rest reported (#230).
        bad = json.dumps({"id": "x", "error": "can't read"})
        (d / "failed.jsonl").write_text(json.dumps(run) + "\n" + bad + "\n", encoding="utf-8")
        said = say("cover", str(d / "failed.jsonl"), "--truth", str(d / "truth.tsv"))
        assert "all: 80.0 %" in said and "missing, the bench failed on them: x" in said, said
        # One missed cell at 4.00 s: its own power, not the cell before it or none (#232).
        one = [[-80.0, -60.0, 0]] * 300
        one[200] = [-44.0, -42.0, 0]
        (d / "one.trace.json").write_text(json.dumps({**trace, "id": "one", "cells": one, "clips": []}), "utf-8")
        (d / "one.tsv").write_text("one\t4.0\t4.02\n", encoding="utf-8")
        said = say("trace", str(d / "one.trace.json"), "--truth", str(d / "one.tsv"))
        assert "missed 4.00-4.02 s: power -44.0 dBFS" in said, said
        # A WAV with no samples: said, not a traceback, in every command that measures (#248).
        sf.write(d / "none.wav", np.zeros(0, np.float32), RATE)
        assert "too short for one cell" in say("levels", str(d / "none.wav"))
        for argv in (
            ["mix", "none.wav", "noise.wav", "--snr", "5", "-o", "m.wav"],
            ["scale", "none.wav", "--loud", "-30"] + ["-o", "m.wav"],
            ["compare", "clean.wav", "none.wav"],
        ):
            try:
                say(*[str(d / v) if v.endswith(".wav") else v for v in argv])
                raise AssertionError(argv)
            except SystemExit as e:
                assert "none.wav: too short for one cell" in str(e), e
        for argv, want in [
            (
                ["cover", str(d / "run.jsonl"), "--truth", str(d / "truth.tsv")],
                "all: 80.0 % of 0.5 s of speech in clips, 1 file; 1 more in the truth, not in the run",
            ),
            (["trace", str(d / "b.trace.json"), "--truth", str(d / "truth.tsv")], "missed 0.50-0.60 s: power -44.0"),
            (["trace", str(d / "b.trace.json"), "--truth", str(d / "truth.tsv")], "< 3 dB 100 %"),
            (["levels", str(d / "clean.wav")], "loud -23.1 dBFS, speech -23.1"),
        ]:
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                main(argv)
            assert want in out.getvalue(), (argv[0], out.getvalue())
    print("signals.py: self-test passed")


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    p.add_argument("--self-test", action="store_true", help="check this tool and stop")
    sub = p.add_subparsers(dest="command")
    a = sub.add_parser("levels", help="the band's levels")
    a.add_argument("file")
    a.add_argument("--csv", help="every cell's level into this file")
    a = sub.add_parser("cover", help="how much speech the clips hold")
    a.add_argument("run", help="r-tp0-bench's output, one JSON line per file")
    a.add_argument("--truth", required=True)
    a = sub.add_parser("mix", help="speech with a sound behind it")
    a.add_argument("speech")
    a.add_argument("sound")
    a.add_argument("--snr", type=float, required=True, help="dB of the speech's loud cells over the sound")
    a.add_argument("-o", "--out", required=True)
    a.add_argument("--start", type=float, default=0, help="where in the sound to begin, s")
    a.add_argument("--pauses", help="<talk s>,<pause s>: the speech in pieces, with silence between them")
    a.add_argument("--truth-out", help="adds where the speech is to this truth.tsv")
    a = sub.add_parser("scale", help="a file at another level")
    a.add_argument("file")
    a.add_argument("--loud", type=float, required=True, help="the loud parts' level, dBFS in the band")
    a.add_argument("-o", "--out", required=True)
    a = sub.add_parser("compare", help="two files of the same sound")
    a.add_argument("before")
    a.add_argument("after")
    a.add_argument("--truth", help="where the speech is: a clean recording, or truth.tsv by the first file's name")
    a = sub.add_parser("trace", help="what the detector did")
    a.add_argument("file", help="a .trace.json from r-tp0-bench --trace")
    a.add_argument("--truth")
    args = p.parse_args(argv)
    if args.self_test:
        _self_test()
        return 0
    if not args.command:
        p.print_help()
        return 2
    commands = {"levels": cmd_levels, "cover": cmd_cover, "trace": cmd_trace, "mix": cmd_mix, "scale": cmd_scale}
    return {**commands, "compare": cmd_compare}[args.command](args)


if __name__ == "__main__":
    sys.exit(main())
