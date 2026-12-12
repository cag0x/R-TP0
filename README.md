# R-TP0

A real-time protocol droid for your PC: live subtitles for Windows. (The name is a nod to a certain golden droid,
fluent in over six million forms of communication; this one is still learning.) R-TP0 listens to what your PC plays
(a game, a call, a video) or to a microphone, turns the speech into text, translates it to English and shows it as
an always-on-top subtitle.

It was made with VRChat in mind, but works with any audio. Everything runs locally on your own GPU: no audio or
text leaves your PC, and there is no account, subscription or cloud service.

> **Status: early development.** It works end to end, but expect rough edges. The recognition pipeline is being
> reworked for lower latency and better accuracy.

## Features

- **Any audio source:** the default output, any output device (WASAPI loopback) or any microphone.
- **Speech to English:** [Whisper](https://github.com/openai/whisper) via
  [whisper.cpp](https://github.com/ggml-org/whisper.cpp) on the GPU (Vulkan), from about 99 languages.
- **Speech detection** with a radar-style CFAR detector, so the GPU only works when someone talks.
- **Readable subtitles:** whole sentences that fade out one at a time; lines you are reading never move.
- **Language tracking:** short, uncertain clips keep the language the conversation is in.
- **Global shortcuts**, also while a game has focus (all changeable):

  | Shortcut | Action |
  |---|---|
  | Ctrl+Alt+U | Show/hide the settings window |
  | Ctrl+Alt+L | Start/stop listening |
  | Ctrl+Alt+S | Show/hide the subtitle |
  | Ctrl+Alt+X | Clear the subtitle |

- **VRChat chatbox:** the subtitle's text in VRChat's chatbox over OSC, kept short and steady (turn it on under
  **Outputs**; VRChat's OSC must be on).
- **Save to a file (transcriber):** while saving (Ctrl+Alt+R, or its **Save to a file** tab), the transcript as files in a folder you
  pick: SRT, WebVTT and ASS subtitles, plain text, JSON lines, reStructuredText, a Word document, and your own text
  templates (inja, Jinja-style). Turn it on under **Outputs**.
- **Scripts:** Python scripts can listen to the results, or change and drop them before the outputs get them, over
  the app's local connection (`scripts\` next to the app, `tools/results/` in the source; see the IPC guide).
- **Plugins:** speech engines and outputs are DLLs with their own settings pages.
- **Settings** are kept per user in `%APPDATA%\R-TP0\settings.ini`.

## Requirements

- Windows 10 or 11.
- A GPU with a Vulkan driver (NVIDIA, AMD or Intel). It runs on the CPU too, but slowly.
- A Whisper model in ggml format from [ggerganov/whisper.cpp on Hugging Face](https://huggingface.co/ggerganov/whisper.cpp),
  in `%LOCALAPPDATA%\R-TP0\models` or a `models` folder next to the app. Good choices:

  | Model | File | Size | Notes |
  |---|---|---|---|
  | small | `ggml-small-q5_1.bin` | 190 MB | Fast, fine for clear speech |
  | medium | `ggml-medium-q5_0.bin` | 539 MB | Recommended: clearly more accurate |
  | large-v3 | `ggml-large-v3-q5_0.bin` | 1.1 GB | Most accurate, slower |

## Installing

Run `r-tp0-<version>-setup.exe` from the releases. It installs for you only, with no admin rights: the program goes
to `%LOCALAPPDATA%\Programs\R-TP0`, with an entry in the Start menu and in Windows' "Installed apps". Everything
R-TP0 keeps is in your AppData: settings in `%APPDATA%\R-TP0`, logs and crash dumps in `%LOCALAPPDATA%\R-TP0`.
Uninstalling (from "Installed apps") removes the program and its entries, and asks whether to delete your
settings, logs and models too. The zip from the releases is the same program without an installer: unpack it
anywhere.

## Getting started

1. Install it (or build it, see below), and run R-TP0 from the Start menu (or `r-tp0.exe`). The subtitle box
   appears in the lower part of the screen; the first time it says how to open the settings. Starting R-TP0 again
   while it runs opens its settings window.
2. Press **Ctrl+Alt+U** to open the settings window. It opens on the **Input** tab: choose what to listen to and
   the model. Models marked "download" (with their size and license) are fetched into
   `%LOCALAPPDATA%\R-TP0\models` when you turn Listening on, checked against their SHA-256, and listening starts
   when they're in; model files you put there yourself (or in `models\` next to `r-tp0.exe`) are listed too.
   While the window is open, drag the subtitle where you want it, and drag its sides to change its width.
3. Tick **Listening**, or press **Ctrl+Alt+L**. If the device goes away (unplugged, disabled), the subtitle says it's
   waiting, and listening carries on by itself when it's back.

Other tabs: **Whisper** the spoken language and the GPU, **Settings** the subtitle's look, **Outputs** where results
go, **Shortcuts** the hotkeys, **Listening** speech detection; **Log** and **About** (version, licenses) come last.
Technical settings are behind **Show advanced settings** on their page.

## Building

The app is cross-compiled from Linux or WSL with MinGW-w64:

```sh
git clone --recursive https://github.com/cag0x/R-TP0
cd R-TP0
./bootstrap.sh --install   # build tools (Debian/Ubuntu), submodules, CMake configure
make build                 # or: cmake --build build
```

The result is `build/r-tp0.exe` with `build/plugins/`. `bootstrap.sh` lists every build dependency.

`make` is the one entry point; `make help` lists every target:

| Target | What it does |
|---|---|
| `make build` | the app, `r-tp0-bench`, the tests and the plugins (configures `build/` the first time) |
| `make plugin <name>` | one plugin: a folder in `plugins/` (`make plugin whisper`) or a plugin folder's path, built on its own |
| `make clean` | the app, `r-tp0-bench` and the tests; plugins keep their libraries and only relink |
| `make clean-plugin <name>` | one plugin and the libraries only it uses (for whisper: whisper.cpp and ggml) |
| `make clean-all` | everything built, packages and docs included; keeps the configuration, `build/tmp` (test data) and `build/venv` |
| `make format` | fixes what the git hooks report (clang-format, ruff, whitespace, final newlines) in the branch's files: changed since `origin/dev`, uncommitted or untracked |
| `make format-all` | the same fixes in every file of the repository |
| `make docs` | `docs-check`, `docs-build` and `docs-host` in turn |
| `make docs-check` | fails on any Doxygen warning: an undocumented symbol, parameter or return value, a broken link |
| `make docs-build` | the documentation's HTML into `build/docs/html`, whisper.cpp's API in `html/whisper` (fails on warnings too) |
| `make docs-host` | serves `build/docs/html` at http://localhost:8000 (`DOCS_PORT=<port>` for another); Ctrl+C stops it |
| `make distclean` | deletes `build/` entirely, test data and the Python venv too; run `./bootstrap.sh` again after it |

## Development

- Layout: `core/` is everything that isn't a plugin: `core/src/rty/` (`core` the library, `plugins` the plugin host
  and API, `pipeline`, `outputs`, `models`, `app` the GUI, `bench`; included as `#include "rty/core/logging.h"`, so
  our headers never clash with another library's) and `core/tests/` (its unit and app tests and the
  fixture plugins that test the loader). Each plugin is a folder in `plugins/` with its own tests. The top-level
  `tests/` holds only cross-module tests: the core with a plugin, several plugins, or the whole repository.
- `ctest --test-dir build` runs the tests, all on Unity with one ctest test per case; `-L unit` only the unit
  tests, `-L app` the ones that start the app and drive it through its IPC port (`core/tests/app_test.h`; one at a time,
  with the app's own copy closed), `-L gpu` the ones that need a GPU, `-L build` the ones that build something.
  `rty_unit_test()` (`cmake/RtyTest.cmake`) registers a test; a plugin's own tests go in `plugins/<name>/tests/`.
- CI runs in stages: one build on Debian (and the `-L build` tests, with `dev-setup` next to it); then on Windows the
  core's tests and each plugin's tests (a matrix, one job per plugin with tests); then the cross-module tests. Each
  stage runs the previous one's artifacts. Only headless tests (labelled `unit`) run there: each test folder's build
  lists them in `ci-tests.txt`, which `tools/run_tests.sh` runs. A final `tests` job passes only if all of them did.
  The Debian jobs compile through ccache, cached between runs, so only changed files compile again; a newer push to a
  pull request cancels its older run.
- `r-tp0-bench.exe` is the pipeline without the GUI: audio files in, JSON results out, for benchmarks.
- `tools/baseline/` measures accuracy and delay on public test sets (LibriSpeech, DEMAND, AMI, FLEURS; all
  CC-BY-4.0): `fetch.sh` downloads and checks them, `prepare.py` mixes the noisy sets, `run.sh <model>` runs and
  scores them. The data is downloaded by each developer, never committed. Besides WER and delay, the score has jank
  metrics (`jank.py`) from the subtitle's timeline: words changed while shown per minute, how long a replaced word
  was on screen, and each word's lag from being spoken to taking its final form.
  The "TTS test" (`tts_baseline`) speaks `tts_script.tsv` with Windows' own voices: two speakers, an exact
  transcript, no download. `interrogate.py <model>` plays it to the running app through the speakers, one
  exchange at a time, and keeps a running score of what the app heard; below the minimum (`--min`, 80%) the
  interrogator tells it it's not even close to baseline and the test fails.
- `tools/viewer/view.py` shows what the speech detector did with a file (`r-tp0-bench --trace <dir>`): waveform,
  spectrogram, band power and threshold per cell, clips and their text on one time axis, with playback (space,
  arrows, drag, slower and faster).
- `tools/readdump.py` and `tools/symbolize.sh` read crash dumps (`crash.dmp` next to the log in
  `%LOCALAPPDATA%\R-TP0`).
- The code's identifiers keep the prefix `rty` (`rty::`, `RTY_`, the plugin magic `RTYPLUG`) from the project's first
  name; only user-facing names say R-TP0.
- Writing a plugin: see the plugin-development guide in the documentation ([online](https://cag0x.github.io/R-TP0/)
  for the latest release, or `make docs`) and the example in
  `examples/hello-world`; `make plugin <path>` builds a plugin folder on its own, as an
  outside author would. A plugin may add make rules in `<folder>/plugin.mk`, which the root Makefile includes:
  targets named `<folder>-<what>`, variables `<FOLDER>_<NAME>`, a `## <target>: <what>` line above each target, no
  `include`/`export`/`override`. `tools/check_plugin_mk.py` checks it on each commit and in CI;
  `examples/hello-world/plugin.mk` is an example.
- `tests/dev_setup.sh` tests the developer setup: every make target and what each clean deletes and keeps, in its
  own build folder (`build/tmp/dev-setup`; a full build, so it is slow). CI runs it on every pull request.
- Branches: `main` is the stable branch and `dev` the next version; both are protected. Work happens in a fork, on a
  branch from `dev`, and comes back as a pull request into `dev`; merging `dev` into `main` makes a release.
- Git hooks (installed by `bootstrap.sh`; see `.pre-commit-config.yaml`) check C and C++ formatting with
  clang-format (`.clang-format`), Python with ruff (`ruff.toml`), whitespace and final newlines, refuse large files
  and commits straight to `main`, and check the documentation (`make docs-check`) and plugins' make rules (on
  commit), commit subjects' scopes (on commit message) and the branch name (on push). They only report, with a
  diff; they never change your files. `make format` applies the fixes to your branch's files (`make format-all` to
  every file). Run the checks on everything with `build/venv/bin/pre-commit run --all-files`. CI's lint job runs
  the same hooks, so a check that passes locally passes there; every rule is in one script, used by both.

Contributions are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md). Test data and models are downloaded by scripts and
never committed; please keep binary files out of pull requests.

## Releases

`cmake --build build --target installer` makes `build/r-tp0-<version>-setup.exe` (NSIS, `installer/r-tp0.nsi`);
`cmake --build build --target package` makes `build/r-tp0-<version>-win64.zip`: the app, `r-tp0-bench`, the
plugins, `LICENSE`, this README and `THIRD_PARTY_NOTICES.txt` (the licenses of the libraries built in). Models are
downloaded separately. The app icon and the installer's images are made from `assets/logo/` when building
(`cmake/Icon.cmake`, `cmake/Package.cmake`) with `rsvg-convert` (librsvg) and Pillow (HPND), build tools only that
nothing ships; the binaries and the installer carry their version from `CMakeLists.txt` (Properties › Details).

A release is a merge of `dev` into `main`; bump the version in `CMakeLists.txt` on `dev` first (a version already
released stops the release). GitHub Actions then builds, runs the tests on Windows and drafts a GitHub release,
tag `release/v<version>`, with the installer, the zip and the unstripped binaries (for reading crash dumps); a
maintainer checks the draft and publishes it. Publishing it puts that version's documentation on
[the documentation site](https://cag0x.github.io/R-TP0/) (`v<version>/docs/` on the `doc-deploy` branch). Every push to `main` or `dev` and every pull request is checked, built
and tested the same way.

## How this project uses AI

Being open about this matters, so here is exactly how AI is involved.

**In the app:** speech recognition and translation are done by OpenAI's Whisper, a machine learning model that runs
on your own computer. Like any such model it makes mistakes: it can mishear words, translate wrongly, or produce
text nobody said, especially with noisy or very short audio. Treat the subtitles as a helpful aid, not as an exact
record of what was said.

**In making it:** most of the code, tests, tools, commit messages and this README were written by
[Claude](https://www.anthropic.com/claude) (Anthropic's AI model, through Claude Code), working under the direction of
the maintainer:

- **The maintainer** decides what to build and how: the features, the design (for example the CFAR speech detection
  and the subtitle behaviour), the licensing, and what is good enough. They review every commit and test the app on
  their own hardware.
- **Claude** writes the code and tests to that direction, runs the builds and tests, debugs, researches libraries,
  datasets and licenses, and proposes designs for the maintainer to accept or change.
- Commits made with Claude carry a `Co-Authored-By: Claude` line, so the history shows which work involved AI.
- Claude's working notes (design notes and plans) are kept outside the repository.

AI-written code can contain mistakes that look plausible. The project counts on tests, review and real use to catch
them; if you find a problem, please open an issue.

## License

MIT, see [LICENSE](LICENSE).

Third-party code (git submodules): whisper.cpp and ggml (MIT), miniaudio (public domain or MIT-0), inih
(BSD-3-Clause), libcurl (curl license, MIT-like); in the transcriber plugin, nlohmann/json (MIT), inja (MIT) and
miniz (MIT); for the tests only, Unity (MIT). The Whisper model weights are released by OpenAI under the MIT license.
