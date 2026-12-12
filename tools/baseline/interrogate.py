"""The TTS test, live: the running app is interrogated through your speakers.

  interrogate.py <model file> [--min 80]

Starts R-TP0 (test settings in build/tmp/interrogate), listening to the default output. Each exchange of
tts_script.tsv (a question and its answer) is spoken with Windows' voices and played; what the app heard is read
back over IPC (`live heard`) and scored. The score is word accuracy (100 - WER) over every exchange so far. When it
falls below --min the interrogator says so and the test fails; a last line of the script is the passing verdict.
Exit code: 0 within tolerance, 1 off baseline.
"""

import argparse
import subprocess
import sys
import time
from pathlib import Path

import jiwer
import soundfile as sf
from whisper_normalizer.english import EnglishTextNormalizer

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
EXE = ROOT / "build/r-tp0.exe"
WORK = ROOT / "build/tmp/interrogate"
FAIL_LINE = ("Zira", "You're not even close to baseline.")
normalize = EnglishTextNormalizer()


def win(path):
    return subprocess.run(["wslpath", "-w", str(path)], capture_output=True, text=True, check=True).stdout.strip()


def send(*command):
    out = subprocess.run([str(EXE), "--send", " ".join(command)], capture_output=True, text=True).stdout.strip()
    if not out.startswith("ok"):
        sys.exit(f"{' '.join(command)}: {out}")
    return out[3:]


def speak(rows, name):
    """rows: [(voice, text)] -> a WAV in WORK, spoken by tts.ps1."""
    script, wav = WORK / f"{name}.tsv", WORK / f"{name}.wav"
    script.write_text("".join(f"{v}\t{t}\n" for v, t in rows), encoding="utf-8")
    subprocess.run(
        [
            "powershell.exe",
            "-NoProfile",
            "-ExecutionPolicy",
            "Bypass",
            "-File",
            win(HERE / "tts.ps1"),
            win(script),
            win(wav),
        ],
        check=True,
    )
    return wav


def play(wav):
    """Plays wav on the default output and returns what the app heard of it."""
    send("live", "heard")  # drop anything heard before
    send("play", win(wav))
    time.sleep(sf.info(wav).duration + 2.5)  # the clip ends after post-recording, then the engine runs
    return send("live", "heard")


def main():
    args = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    args.add_argument("model")
    args.add_argument("--min", type=float, default=80, help="lowest word accuracy %% that passes (default 80)")
    args = args.parse_args()

    rows = [tuple(r.split("\t", 1)) for r in (HERE / "tts_script.tsv").read_text(encoding="utf-8").splitlines() if r]
    exchanges = [rows[i : i + 2] for i in range(0, len(rows) - 1, 2)]
    verdict = rows[-1:] if len(rows) % 2 else [("Zira", "You're within tolerance. You can go.")]

    WORK.mkdir(parents=True, exist_ok=True)
    if subprocess.run([str(EXE), "--send", "ping"], capture_output=True, text=True).stdout.startswith("ok"):
        sys.exit("R-TP0 is already running: close it first")
    subprocess.Popen(
        [str(EXE), "--settings-dir", win(WORK / "settings")], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
    )
    for _ in range(50):
        time.sleep(0.2)
        if subprocess.run([str(EXE), "--send", "ping"], capture_output=True, text=True).stdout.startswith("ok"):
            break
    words = errors = 0
    passed = True
    try:
        send("model", "whisper-engine", win(args.model))
        send("plugin-setting", "whisper-engine", "language", "en")
        send("live", "start", "whisper-engine")
        for n, exchange in enumerate(exchanges, 1):
            wav = speak(exchange, f"exchange-{n}")
            heard = play(wav)
            said = " ".join(t for _, t in exchange)
            out = jiwer.process_words(normalize(said), normalize(heard) or "<nothing>")
            words += len(normalize(said).split())
            errors += out.substitutions + out.deletions + out.insertions
            score = 100 * (1 - errors / words)
            print(f"{n:2}. {score:5.1f}%  said:  {said}\n            heard: {heard}", flush=True)
            if score < args.min:
                passed = False
                break
        print("\n" + ("PASS" if passed else "FAIL") + f": {score:.1f}% word accuracy (minimum {args.min:g}%)")
        play(speak(verdict if passed else [FAIL_LINE], "verdict"))
    finally:
        subprocess.run([str(EXE), "--send", "quit"], capture_output=True)
    sys.exit(0 if passed else 1)


if __name__ == "__main__":
    main()
