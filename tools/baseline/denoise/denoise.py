"""Writes a denoised copy of every baseline set with one noise-reduction network (issue #51).

    denoise.py <rnnoise|deepfilternet|gtcrn|dtln> [<sets dir>] [<out dir>]

Reads <sets dir>/<set>/*.wav (16 kHz mono, default build/tmp/baseline/sets) and writes <out dir>/<set>/*.wav (default
build/tmp/baseline/denoise/<name>/sets), aligned with the input (each network's delay taken out), then
<out dir>/../speed.json: audio seconds, processing seconds and their ratio (the real-time factor, lower is faster;
the ONNX networks run frame by frame from Python, so theirs includes Python's overhead per frame).
Needs tools/baseline/denoise/fetch.sh and its requirements.txt.
"""

import json
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

ROOT = Path(__file__).resolve().parents[3]
TOOLS = ROOT / "build/tmp/baseline/denoise/tools"
RATE = 16000


def fit(y, n):
    """The first n samples of y, zero-padded: the 48 kHz tools write whole frames only."""
    return np.pad(y, (0, max(0, n - len(y))))[:n]


def rnnoise(x):
    """RNNoise runs at 48 kHz on 480-sample frames: up, denoise, down; its one-frame delay taken out."""
    up = np.clip(resample_poly(x, 3, 1) * 32768, -32768, 32767).astype("<i2")
    with tempfile.TemporaryDirectory() as tmp:
        src, dst = Path(tmp, "in.raw"), Path(tmp, "out.raw")
        up.tofile(src)
        subprocess.run([TOOLS / "rnnoise/examples/rnnoise_demo", src, dst], check=True, capture_output=True)
        y = np.fromfile(dst, "<i2").astype(np.float32) / 32768
    y = np.concatenate([y[480:], np.zeros(480, np.float32)])
    return fit(resample_poly(y, 1, 3), len(x))


def deepfilternet(x):
    """DeepFilterNet 3 runs at 48 kHz; deep-filter --compensate-delay aligns its output."""
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp, "in.wav")
        sf.write(src, resample_poly(x, 3, 1), 48000, subtype="FLOAT")
        subprocess.run(
            [TOOLS / "deep-filter", "--compensate-delay", "-o", tmp + "/out", src], check=True, capture_output=True
        )
        y, _ = sf.read(Path(tmp, "out/in.wav"), dtype="float32")
    return fit(resample_poly(y, 1, 3), len(x))


def onnx(name):
    import onnxruntime

    opts = onnxruntime.SessionOptions()
    opts.intra_op_num_threads = 1  # one stream, as live
    return onnxruntime.InferenceSession(str(TOOLS / name), opts, providers=["CPUExecutionProvider"])


def gtcrn(x):
    """GTCRN's streaming model: STFT 512/256 with a square-root Hann window, one frame per call, caches carried."""
    session = onnx("gtcrn_simple.onnx")
    n, hop = 512, 256
    window = np.sqrt(np.hanning(n + 1)[:n]).astype(np.float32)  # periodic, as torch.hann_window
    padded = np.pad(x, (hop, hop + n))
    frames = (len(padded) - n) // hop + 1
    caches = {
        "conv_cache": np.zeros([2, 1, 16, 16, 33], np.float32),
        "tra_cache": np.zeros([2, 3, 1, 1, 16], np.float32),
        "inter_cache": np.zeros([2, 1, 33, 16], np.float32),
    }
    out = np.zeros(len(padded), np.float32)
    norm = np.zeros(len(padded), np.float32)
    for i in range(frames):
        spec = np.fft.rfft(padded[i * hop : i * hop + n] * window)
        mix = np.stack([spec.real, spec.imag], -1).astype(np.float32)[None, :, None, :]
        enh, caches["conv_cache"], caches["tra_cache"], caches["inter_cache"] = session.run(
            None, {"mix": mix, **caches}
        )
        frame = np.fft.irfft(enh[0, :, 0, 0] + 1j * enh[0, :, 0, 1], n) * window
        out[i * hop : i * hop + n] += frame
        norm[i * hop : i * hop + n] += window**2
    return (out / np.maximum(norm, 1e-8))[hop : hop + len(x)]


def dtln(x):
    """DTLN: 512-sample blocks every 128 samples through its two models (the repo's real_time_processing_onnx.py)."""
    s1, s2 = onnx("dtln_1.onnx"), onnx("dtln_2.onnx")
    names1, names2 = [i.name for i in s1.get_inputs()], [i.name for i in s2.get_inputs()]
    state = {
        s: {i.name: np.zeros([d if isinstance(d, int) else 1 for d in i.shape], np.float32) for i in s.get_inputs()}
        for s in (s1, s2)
    }
    n, shift = 512, 128
    padded = np.concatenate([x, np.zeros(n, np.float32)])
    out = np.zeros(len(padded), np.float32)
    inb, outb = np.zeros(n, np.float32), np.zeros(n, np.float32)
    for b in range(-(-(n - shift + len(x)) // shift)):  # up to the end of the slice returned, not short of it (#233)
        inb[:-shift], inb[-shift:] = inb[shift:], padded[b * shift : b * shift + shift]
        spec = np.fft.rfft(inb)
        state[s1][names1[0]] = np.abs(spec).reshape(1, 1, -1).astype(np.float32)
        mask, state[s1][names1[1]] = s1.run(None, state[s1])
        block = np.fft.irfft(np.abs(spec) * mask[0, 0] * np.exp(1j * np.angle(spec)))
        state[s2][names2[0]] = block.reshape(1, 1, -1).astype(np.float32)
        y, state[s2][names2[1]] = s2.run(None, state[s2])
        outb[:-shift], outb[-shift:] = outb[shift:], 0
        outb += y[0, 0]
        out[b * shift : b * shift + shift] = outb[:shift]
    return out[n - shift : n - shift + len(x)]  # the block's delay taken out


def main():
    name = sys.argv[1]
    fn = {"rnnoise": rnnoise, "deepfilternet": deepfilternet, "gtcrn": gtcrn, "dtln": dtln}[name]
    sets = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "build/tmp/baseline/sets"
    out = Path(sys.argv[3]) if len(sys.argv) > 3 else ROOT / f"build/tmp/baseline/denoise/{name}/sets"
    audio_s = work_s = 0.0
    for wav in sorted(sets.glob("*/*.wav")):
        dst = out / wav.parent.name / wav.name
        x, rate = sf.read(wav, dtype="float32")
        assert rate == RATE and x.ndim == 1, f"{wav}: not 16 kHz mono"
        t0 = time.perf_counter()
        y = fn(x)
        work_s += time.perf_counter() - t0
        audio_s += len(x) / RATE
        assert len(y) == len(x), f"{wav}: {len(y)} samples out for {len(x)} in"
        dst.parent.mkdir(parents=True, exist_ok=True)
        sf.write(dst, np.clip(y, -1, 1), RATE, subtype="PCM_16")
    speed = {"audio_s": round(audio_s, 1), "work_s": round(work_s, 1), "rtf": round(work_s / max(audio_s, 1e-9), 4)}
    (out.parent / "speed.json").write_text(json.dumps(speed) + "\n")
    print(name, speed)


if __name__ == "__main__":
    main()
