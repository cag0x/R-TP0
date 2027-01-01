# Debugging {#debugging}

Where to look when R-TP0 misbehaves: the log, the saved clips, the detector's trace, and crash dumps.
`tests/debugging.sh` runs this page's bench, viewer and signals samples (`ctest --test-dir build -R debugging_docs`).

## The log

`%LOCALAPPDATA%\R-TP0\run.log`, also on the debug window's Log page (start the app with `--debug`). Each line is tagged by who wrote it, child
first: `[Pipeline][App]`, `[whisper-engine][Plugins][App]`. Change how much it says while the app runs:

```sh
build/r-tp0.exe --send "log-level debug"     # trace, debug, info (default), warn, error, off
build/r-tp0.exe --send "verbosity 3"         # 0 the message, 1 + time and level, 2 + [tags], 3 + file:line
```

**Privacy:** at `info` and above the log holds no recognized or translated text, only each clip's numbers. At `trace`
it holds what was heard (every clip's text) and at `debug` the IPC replies, which can include the subtitle's text, so
share such a log only if that's fine. `run.log` is overwritten each time the app starts.

At `trace`, the live pipeline also saves every clip it sends to the engine as
`%LOCALAPPDATA%\R-TP0\clips\clip-NNN.wav` (NNN wraps at 1000), so you can replay exactly what the engine heard:

```sh
build/r-tp0.exe --send "transcribe whisper-engine C:\Users\you\AppData\Local\R-TP0\clips\clip-007.wav"
```

## Without the GUI: r-tp0-bench

`r-tp0-bench.exe` runs the same pipeline as the app (detector, engine, glue) over audio files, on a simulated clock
so the delays match live use, and prints one JSON line per file:

```sh
build/r-tp0-bench.exe --model models/ggml-small-q5_1.bin speech.wav
build/r-tp0-bench.exe --model ... --set listening.post_ms=300 --log-level debug --log bench.log speech.wav
```

`--set <page>.<key>=<value>` overrides a setting (`<page>` is `listening` or a plugin's name), `--settings-dir` uses another settings folder, `--list <file>`
reads the audio files from a list (one per line, or `<id>\t<file>`, or `<id>\t<file>\t<engine file>`: the detector
hears the first and the engine the second, cut at the same times), `--parallel <n>` runs several at once, and
`--detector none` sends each whole file to the engine as one clip, without the detector (Whisper keeps only its last
30 s). `--detector` also takes detector plugins and `cfar`,
comma-separated (`--detector cfar,level-detector`: speech where either says so). The bench detects with the CFAR
unless told otherwise; the app's default is the voice model, `--detector silero` (the bench doesn't follow "Find
speech by"); `--denoiser <name>` puts a denoiser
plugin in front of the detectors, and `--denoise all` gives the engine its cleaned audio too (by default only the
detectors hear it). Detector and denoiser plugins run one file at a time (`--parallel 1`).

### A language model on the text

`--text-model <file.gguf>` gives each clip's text to a language model after the engine, for example to translate it, in
the prompt from `--text-prompt <file>`:

```sh
build/r-tp0-bench.exe --model ... --text-model translator.gguf --text-prompt prompt.txt --text-context 3 speech.wav
build/r-tp0-bench.exe --text-model translator.gguf --text-prompt prompt.txt --text-list sentences.tsv
```

Each clip gets an `answer` with its text, the time it took and when it would show, and the line says how much graphics
memory the process uses (`gpu_bytes`). `--text-context <n>` also gives the model the `n` clips before, with its answers;
`--text-tokens <n>` cuts an answer (300). The second form needs no sound: `--text-list` has one `<id>\t<text>` per line,
and lines with the same id in a row are one talk (all at 0 ms, so `emit_ms` adds up the answers' times). `emit_ms`
assumes that the engine and the language model don't slow each other down; live they share the graphics card. The prompt file goes to the model as it is, with the model's own chat
markers; rty::bench::Prompt describes its gaps.

`--translator <plugin> --target <language>` runs that step through a translator plugin instead, as the app does (#87):
the plugin loads `--text-model` with its own prompt, so there is no `--text-prompt`, and the answers' token counts are 0.

```sh
build/r-tp0-bench.exe --model ... --translator llama-translator --target en --text-model gemma-4-E2B-it-Q4_K_M.gguf --text-context 3 speech.wav
```

## What the detector did: the trace viewer

```sh
build/r-tp0-bench.exe --model ... --trace build/tmp/trace speech.wav
build/venv/bin/python tools/viewer/view.py build/tmp/trace/speech.wav.trace.json --wav speech.wav
```

The bench writes one `<id>.trace.json` per file into the `--trace` folder; a file's id is its name as given on the
command line, or its id in `--list`.

The viewer shows, on one time axis, the waveform, a spectrogram, the detector's power per cell with its threshold,
the clips and the text each one gave, and plays the audio under a moving marker. `--png <file>` saves the picture
instead. A plugin can put its own marks on that timeline with rty::plugins::Host::trace_value() and
rty::plugins::Host::trace_event(); they show as extra rows.

## Questions about signals: tools/signals.py

`tools/signals.py` answers questions about a sound file or a bench run in a few lines of text, measured as the
detector measures (the band 300-3400 Hz, 20 ms cells):

```sh
build/venv/bin/python tools/signals.py levels speech.wav                    # loud parts, speech, floor, clipping, per second
build/venv/bin/python tools/signals.py cover run.jsonl --truth truth.tsv    # how much of the speech the clips hold
build/venv/bin/python tools/signals.py trace build/tmp/trace/speech.wav.trace.json --truth clean.wav  # where speech was missed, and by how much
build/venv/bin/python tools/signals.py mix speech.wav traffic.wav --snr 5 -o mixed.wav   # the traffic 5 dB under the speech
build/venv/bin/python tools/signals.py compare noisy.wav denoised.wav --truth clean.wav    # what a filter did, in speech and pauses
```

`mix --pauses 12,10` puts 10 s of the sound alone before every 12 s of speech and `--truth-out` writes where the speech
is, for `cover`; `scale --loud` sets a file's loud parts to a level. Levels and SNR are in the band, as above. `cover`
names the files the bench couldn't read (its error lines) last. A file shorter than one cell is too short: `levels`
says so, and the other commands stop.

The truth is a clean recording of the same speech (its speech: the cells within 25 dB of its loud parts) or the
stretches of speech in seconds, one file per line of `truth.tsv` (see the script's help). Its levels differ from the
detector's own by less than 1 dB in 95 % of the cells: it leaves out the band filters' phase.

## Crashes

The app's crash handler writes the reason and a stack trace to the log and a minidump to
`%LOCALAPPDATA%\R-TP0\crash.dmp`, instead of Windows' "stopped working" box. To read them, with the matching build's
binaries (a release ships them unstripped as its symbols):

```sh
tools/symbolize.sh run.log build/            # names the frames of the stack trace in the log
tools/readdump.py crash.dmp build/           # the exception, the modules, and a stack scan of the crashed thread
```

`core/tests/crash.sh` crashes the app on purpose (`--send crash`, `--send "crash cpp"`) and checks all of this.

## Plugins

`--send plugins` lists every DLL found, with the reason for any it rejected; the @ref plugin_reference "plugin
reference" explains each reason. A plugin's own log lines carry its name as their first tag.
