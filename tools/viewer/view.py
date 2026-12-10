"""Shows what the speech detector did with a file, lined up with the audio, and plays it.

  build/venv/bin/python tools/viewer/view.py <file>.trace.json [--wav <file>] [--png <file> [--from s --to s]]

--png saves the plot instead of opening the player (no sound needed).

Traces come from `r-tp0-bench --trace <dir>`. Rows, on one time axis: the waveform; a spectrogram (20 ms frames);
the detector's band power per cell with its threshold (red where a cell is speech); the clips (grey: the clip's
audio, blue: its speech) with their text, placed when it would show (the dotted line from its speech's end); then,
if the trace has them, debug marks: events (one lane per track: the detector's threshold crossings, a plugin's
Host::trace_event) and values (Host::trace_value series).

  space          play / pause                   click, drag    move the play marker
  left / right   back / on a tenth of the view  shift + arrow  a whole view
  up / down      faster / slower (pitch moves)  home           back to the start
  f              the view follows the marker    the toolbar    zoom and pan
"""

import argparse
import json
import subprocess
import sys
from pathlib import Path

import matplotlib
import numpy as np
import soundfile as sf
from matplotlib.patches import Rectangle

SPEEDS = [0.25, 0.5, 0.75, 1.0, 1.5, 2.0]


def wsl_path(path):
    """A Windows path from r-tp0-bench as a path here."""
    if Path(path).exists():
        return Path(path)
    return Path(subprocess.run(["wslpath", "-u", path], capture_output=True, text=True, check=True).stdout.strip())


class Player:
    """Plays samples from `pos` (seconds) at `speed`; the marker reads `pos`."""

    def __init__(self, samples, rate):
        self.samples, self.rate = samples, rate
        self.pos, self.speed, self.playing = 0.0, 1.0, False
        import sounddevice as sd  # needs PortAudio (libportaudio2); only the player does

        self.stream = sd.OutputStream(samplerate=rate, channels=1, dtype="float32", callback=self.fill)
        self.stream.start()

    def fill(self, out, frames, _time, _status):
        if not self.playing:
            out.fill(0)
            return
        at = self.pos * self.rate + np.arange(frames) * self.speed
        out[:, 0] = np.interp(at, np.arange(len(self.samples)), self.samples, right=0)
        self.pos += frames * self.speed / self.rate
        if self.pos * self.rate >= len(self.samples):
            self.playing = False


def main():
    args = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    args.add_argument("trace")
    args.add_argument("--wav", help="the audio, if not where the trace says")
    args.add_argument("--png", help="save the plot to this file instead of playing")
    args.add_argument("--from", dest="start", type=float, default=0, help="--png: first second shown")
    args.add_argument("--to", dest="end", type=float, help="--png: last second shown")
    args = args.parse_args()
    if args.png:
        matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    trace = json.loads(Path(args.trace).read_text(encoding="utf-8"))
    samples, rate = sf.read(args.wav or wsl_path(trace["file"]), dtype="float32", always_2d=True)
    samples = samples.mean(axis=1)
    seconds = len(samples) / rate
    cell = trace["cell_ms"] / 1000
    cells = np.array(trace["cells"], dtype=float).reshape(-1, 3)
    t_cells = np.arange(len(cells)) * cell

    marks = trace.get("marks", [])
    event_tracks = sorted({m[0] for m in marks if m[2] is None})
    value_tracks = sorted({m[0] for m in marks if m[2] is not None})
    ratios = (
        [1, 1.5, 1.5, 1.2] + ([0.3 + 0.3 * len(event_tracks)] if event_tracks else []) + ([1.2] if value_tracks else [])
    )
    fig, axes = plt.subplots(
        len(ratios), 1, sharex=True, figsize=(14, 8 + 1.5 * (len(ratios) - 4)), gridspec_kw={"height_ratios": ratios}
    )
    wave, spec, cfar, clips = axes[:4]
    fig.canvas.manager.set_window_title(f"rty viewer: {trace['id']}")
    step = max(1, len(samples) // 20000)  # a min/max envelope keeps long files quick to draw
    env = samples[: len(samples) // step * step].reshape(-1, step)
    t_env = np.arange(len(env)) * step / rate
    wave.fill_between(t_env, env.min(axis=1), env.max(axis=1), color="0.3", lw=0)
    wave.set_ylabel("wave")
    spec.specgram(samples, NFFT=int(rate * 0.02), Fs=rate, noverlap=int(rate * 0.01), cmap="magma", vmin=-130)
    spec.set_ylim(0, 8000)
    spec.set_ylabel("Hz")
    cfar.plot(t_cells, cells[:, 0], lw=0.8, color="0.2", label="band power")
    cfar.plot(t_cells, np.where(cells[:, 1] > -120, cells[:, 1], np.nan), lw=0.8, color="tab:orange", label="threshold")
    alarm = cells[:, 2] > 0
    cfar.scatter(t_cells[alarm], cells[alarm, 0], s=4, color="tab:red", label="speech", zorder=3)
    cfar.set_ylabel("dBFS")
    cfar.legend(loc="upper right", fontsize=8)
    for i, c in enumerate(trace["clips"]):
        y = i % 3
        s, e, se = c["start_ms"] / 1000, c["end_ms"] / 1000, c["speech_end_ms"] / 1000
        clips.add_patch(Rectangle((s, y), e - s, 0.8, color="0.85"))
        clips.add_patch(Rectangle((s, y + 0.25), se - s, 0.3, color="tab:blue", alpha=0.5))
        emit = c["emit_ms"] / 1000
        clips.plot([se, emit], [y + 0.4, y + 0.4], ":", color="tab:green", lw=1)
        clips.text(emit, y + 0.4, " " + (c["glued"] or "(nothing)"), fontsize=7, va="center", clip_on=True)
    clips.set_ylim(-0.2, 3)
    clips.set_yticks([])
    clips.set_ylabel("clips")
    clips.set_xlim(0, seconds)
    extra = list(axes[4:])
    if event_tracks:
        events = extra.pop(0)
        for lane, track in enumerate(event_tracks):
            ms = [m[1] / 1000 for m in marks if m[0] == track]
            texts = [m[3] for m in marks if m[0] == track]
            up = [t == "up" for t in texts]  # the detector's crossings: up/down triangles
            if all(t in ("up", "down") for t in texts):
                events.scatter([x for x, u in zip(ms, up) if u], [lane] * sum(up), marker="^", s=12, color="tab:red")
                events.scatter(
                    [x for x, u in zip(ms, up) if not u],
                    [lane] * (len(up) - sum(up)),
                    marker="v",
                    s=12,
                    color="tab:blue",
                )
            else:
                events.vlines(ms, lane - 0.3, lane + 0.3, color="tab:purple", lw=1)
                for x, t in zip(ms, texts):
                    events.text(x, lane + 0.35, " " + t, fontsize=6, va="bottom", clip_on=True)
        events.set_yticks(range(len(event_tracks)), event_tracks, fontsize=7)
        events.set_ylim(-0.6, len(event_tracks) - 0.1 + 0.6)
    if value_tracks:
        values = extra.pop(0)
        for track in value_tracks:
            pts = [(m[1] / 1000, m[2]) for m in marks if m[0] == track]
            values.plot(*zip(*pts), ".-", lw=0.8, ms=3, label=track)
        values.legend(loc="upper right", fontsize=7)
        values.set_ylabel("values")
    axes[-1].set_xlabel("seconds")
    if args.png:
        clips.set_xlim(args.start, args.end or seconds)
        fig.tight_layout()
        fig.savefig(args.png, dpi=110)
        return

    player = Player(samples, rate)
    markers = [ax.axvline(0, color="tab:red", lw=1) for ax in axes]
    state = {"follow": True, "drag": False}

    def title():
        mode = "playing" if player.playing else "paused"
        fig.suptitle(
            f"{player.pos:7.2f} s  {mode}  x{player.speed:g}  {'follow' if state['follow'] else ''}",
            family="monospace",
            fontsize=10,
        )

    def seek(t):
        player.pos = float(np.clip(t, 0, seconds))

    def view_width():
        lo, hi = clips.get_xlim()
        return hi - lo

    def on_key(event):
        k = event.key
        if k == " ":
            if player.pos >= seconds:
                player.pos = 0
            player.playing = not player.playing
        elif k in ("left", "right", "shift+left", "shift+right"):
            jump = view_width() * (1 if k.startswith("shift") else 0.1)
            seek(player.pos + (jump if k.endswith("right") else -jump))
        elif k in ("up", "down"):
            i = SPEEDS.index(player.speed) + (1 if k == "up" else -1)
            player.speed = SPEEDS[int(np.clip(i, 0, len(SPEEDS) - 1))]
        elif k == "home":
            seek(0)
        elif k == "f":
            state["follow"] = not state["follow"]

    def on_press(event):
        if event.inaxes and event.button == 1 and not fig.canvas.toolbar.mode:
            state["drag"] = True
            seek(event.xdata)

    def on_motion(event):
        if state["drag"] and event.inaxes and event.xdata is not None:
            seek(event.xdata)

    def on_release(_event):
        state["drag"] = False

    def tick():
        for m in markers:
            m.set_xdata([player.pos, player.pos])
        if state["follow"] and player.playing:
            lo, hi = clips.get_xlim()
            if not lo <= player.pos <= hi:
                clips.set_xlim(player.pos - 0.1 * (hi - lo), player.pos + 0.9 * (hi - lo))
        title()
        fig.canvas.draw_idle()

    fig.canvas.mpl_connect("key_press_event", on_key)
    fig.canvas.mpl_connect("button_press_event", on_press)
    fig.canvas.mpl_connect("motion_notify_event", on_motion)
    fig.canvas.mpl_connect("button_release_event", on_release)
    for k in ("left", "right", "home", "f"):  # ours, not matplotlib's default keys
        for name, keys in plt.rcParams.items():
            if name.startswith("keymap.") and k in keys:
                keys.remove(k)
    timer = fig.canvas.new_timer(interval=40)
    timer.add_callback(tick)
    timer.start()
    fig.tight_layout()
    plt.show()
    player.stream.close()


if __name__ == "__main__":
    sys.exit(main())
