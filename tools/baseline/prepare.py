"""Builds the baseline test sets from the fetched data (run fetch.sh first). Same output on every run (fixed seed).
A set whose data wasn't fetched is skipped.

Each set is a folder under build/tmp/baseline/sets/ with 16 kHz mono WAV files and refs.tsv (id <TAB> reference).

  libri_clean        one speaker, high SNR: LibriSpeech test-clean, ~90 s sessions of one speaker each
  libri_babble_{10,0}  the same sessions in babble of 6 other speakers, at 10 and 0 dB SNR
  libri_cafe_{10,0}    the same sessions in DEMAND cafeteria noise, at 10 and 0 dB SNR
  ami_close          several speakers, high SNR: AMI meetings, headset mix, 3-minute windows
  ami_far            several speakers, low SNR: the same windows from a far-field room microphone
  fleurs_af          Afrikaans speech, English references (and refs_src.tsv: the Afrikaans), for translation
  fleurs_tr          Turkish talks with English references: FLEURS sentences, mostly unrelated, ~60 s each
  tts_baseline       two voices in turn (Windows' built-in Hazel and Zira) speaking tts_script.tsv; exact references

SNR is speech power (over the speech only, not the gaps) against noise power.
"""

import csv
import random
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

import numpy as np
import soundfile as sf

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT / "build/tmp/baseline"
DATA, DL, SETS = BASE / "data", BASE / "download", BASE / "sets"
RATE = 16000
SEED = 1234

SESSION_S = 90  # LibriSpeech session length per speaker
SPEAKERS = 10  # target speakers (the other 30 make the babble)
AMI_WINDOWS = [(300, 480), (600, 780)]  # seconds into each meeting
AMI_MEETINGS = ["ES2004a", "EN2002a"]
FLEURS_COUNT = 60
TALK_S = 60  # a Turkish talk's length


def write_set(name, items, refs, extra_refs=None):
    """items: [(id, samples)], refs: {id: text}."""
    out = SETS / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    for uid, audio in items:
        sf.write(out / f"{uid}.wav", np.clip(audio, -1, 1).astype(np.float32), RATE, subtype="FLOAT")
    for fname, table in [("refs.tsv", refs)] + ([("refs_src.tsv", extra_refs)] if extra_refs else []):
        with open(out / fname, "w", encoding="utf-8", newline="") as f:
            for uid, _ in items:
                f.write(f"{uid}\t{table[uid]}\n")
    print(f"{name}: {len(items)} files, {sum(len(a) for _, a in items) / RATE / 60:.1f} min")


def power(x):
    return float(np.mean(np.square(x, dtype=np.float64))) + 1e-12


def librispeech(rng):
    root = DATA / "LibriSpeech/test-clean"
    speakers = sorted(p.name for p in root.iterdir())
    targets = speakers[:: len(speakers) // SPEAKERS][:SPEAKERS]
    others = [s for s in speakers if s not in targets]

    def utterances(speaker):
        out = []
        for trans in sorted((root / speaker).glob("*/*.trans.txt")):
            for line in trans.read_text().splitlines():
                uid, text = line.split(" ", 1)
                out.append((trans.parent / f"{uid}.flac", text.lower()))
        return out

    sessions = []  # (id, audio, speech mask, reference)
    for speaker in targets:
        parts, mask, words = [np.zeros(RATE)], [np.zeros(RATE, bool)], []
        for path, text in utterances(speaker):
            audio, rate = sf.read(path, dtype="float32")
            assert rate == RATE
            gap = np.zeros(int(rng.uniform(0.3, 1.0) * RATE))
            parts += [audio, gap]
            mask += [np.ones(len(audio), bool), np.zeros(len(gap), bool)]
            words.append(text)
            if sum(len(p) for p in parts) >= SESSION_S * RATE:
                break
        parts.append(np.zeros(RATE))
        mask.append(np.zeros(RATE, bool))
        audio = np.concatenate(parts)
        audio += rng.normal(0, 10 ** (-70 / 20), len(audio))  # a faint floor, not digital silence
        sessions.append((f"libri-{speaker}", audio, np.concatenate(mask), " ".join(words)))
    refs = {uid: ref for uid, _, _, ref in sessions}
    write_set("libri_clean", [(uid, a) for uid, a, _, _ in sessions], refs)

    # Babble: 6 streams of other speakers' utterances, back to back, summed.
    pool = [path for s in others for path, _ in utterances(s)]

    def babble(n):
        mix = np.zeros(n)
        for _ in range(6):
            stream = []
            while sum(len(x) for x in stream) < n:
                stream.append(sf.read(rng.choice(pool), dtype="float32")[0])
            mix += np.concatenate(stream)[:n]
        return mix

    kinds = [("babble", babble)]
    if (DATA / "PCAFETER").is_dir():
        cafe = sf.read(DATA / "PCAFETER/ch01.wav", dtype="float32")[0]

        def cafeteria(n):
            start = int(rng.integers(0, len(cafe)))
            return np.resize(np.roll(cafe, -start), n)  # loops the 5-minute recording if needed

        kinds.append(("cafe", cafeteria))

    for kind, make in kinds:
        noises = [make(len(a)) for _, a, _, _ in sessions]
        for snr in (10, 0):
            items = []
            for (uid, audio, mask, _), noise in zip(sessions, noises):
                gain = np.sqrt(power(audio[mask]) / (power(noise) * 10 ** (snr / 10)))
                items.append((uid, audio + gain * noise))
            write_set(f"libri_{kind}_{snr}", items, refs)


def ami():
    for mic, name in [("Mix-Headset", "ami_close"), ("Array1-01", "ami_far")]:
        items, refs = [], {}
        for meeting in AMI_MEETINGS:
            audio = sf.read(DL / f"{meeting}.{mic}.wav", dtype="float32")[0]
            words = []
            for xml in sorted((DATA / "ami/words").glob(f"{meeting}.*.words.xml")):
                for w in ET.parse(xml).getroot():
                    if w.tag != "w" or w.get("punc") == "true" or w.get("starttime") is None:
                        continue
                    words.append((float(w.get("starttime")), float(w.get("endtime")), w.text or ""))
            words.sort()
            for start, end in AMI_WINDOWS:
                uid = f"{meeting}-{start}"
                items.append((uid, audio[start * RATE : end * RATE]))
                refs[uid] = " ".join(t for s, e, t in words if s >= start and e <= end)
        write_set(name, items, refs)


def table(path):
    with open(path, encoding="utf-8") as f:
        return list(csv.reader(f, delimiter="\t", quoting=csv.QUOTE_NONE))


def fleurs_english():
    """The English text of each FLEURS sentence, by its id."""
    english = {}
    for split in ("train", "dev", "test"):
        for row in table(DL / f"fleurs-en_us-{split}.tsv"):
            english.setdefault(row[0], row[2])
    return english


def fleurs_tr():
    english = fleurs_english()
    rows = {}
    for row in table(DL / "fleurs-tr_tr-dev.tsv"):
        if row[0] in english:
            rows.setdefault(int(row[0]), row)
    rng = np.random.default_rng(SEED)
    items, refs, src = [], {}, {}
    parts, ids = [], []
    for sid in sorted(rows):
        audio, rate = sf.read(DATA / "fleurs-tr/dev" / rows[sid][1], dtype="float32")
        assert rate == RATE
        parts += [audio, np.zeros(int(rng.uniform(0.3, 1.0) * RATE))]
        ids.append(sid)
        if sum(len(p) for p in parts) >= TALK_S * RATE or sid == max(rows):
            uid = f"fleurs-tr-{ids[0]}"
            talk = np.concatenate(parts)
            items.append((uid, talk + rng.normal(0, 10 ** (-70 / 20), len(talk))))
            refs[uid] = " ".join(english[str(i)] for i in ids)
            src[uid] = " ".join(rows[i][2] for i in ids)
            parts, ids = [], []
    write_set("fleurs_tr", items, refs, src)


def fleurs():
    english = fleurs_english()
    items, refs, src, seen = [], {}, {}, set()
    for row in table(DL / "fleurs-af_za-test.tsv"):
        sid, wav, text = row[0], row[1], row[2]
        if sid in seen or sid not in english:
            continue
        seen.add(sid)
        audio, rate = sf.read(DATA / "fleurs-af/test" / wav, dtype="float32")
        assert rate == RATE
        uid = f"fleurs-{sid}"
        items.append((uid, audio))
        refs[uid], src[uid] = english[sid], text
        if len(items) == FLEURS_COUNT:
            break
    write_set("fleurs_af", items, refs, src)


def tts():
    script = Path(__file__).with_name("tts_script.tsv")
    wav = BASE / "tts_baseline.wav"
    win = lambda p: subprocess.run(["wslpath", "-w", str(p)], capture_output=True, text=True, check=True).stdout.strip()
    subprocess.run(
        [
            "powershell.exe",
            "-NoProfile",
            "-ExecutionPolicy",
            "Bypass",
            "-File",
            win(Path(__file__).with_name("tts.ps1")),
            win(script),
            win(wav),
        ],
        check=True,
    )
    audio, rate = sf.read(wav, dtype="float32")
    assert rate == RATE
    lines = [row.split("\t", 1)[1] for row in script.read_text(encoding="utf-8").splitlines() if row]
    write_set("tts_baseline", [("tts-baseline", audio)], {"tts-baseline": " ".join(lines)})


def main():
    random.seed(SEED)
    sets = [
        ("LibriSpeech", lambda: librispeech(np.random.default_rng(SEED))),
        ("ami", ami),
        ("fleurs-af", fleurs),
        ("fleurs-tr", fleurs_tr),
    ]
    found = [make for data, make in sets if (DATA / data).is_dir()]
    if not found:
        sys.exit("no data: run tools/baseline/fetch.sh first")
    for make in found:
        make()
    tts()


if __name__ == "__main__":
    main()
