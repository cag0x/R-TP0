# R-TP0

Live subtitles for any sound on a Windows PC: it listens to an audio device, finds speech and shows what was said in a
window over everything, offline, on the GPU. The users are Windows 10 and 11 users with little technical knowledge
(issue #54): texts they see are plain words, the main task needs no settings, errors say what to do next.

A change must never make sound nobody asked for, use the network beyond what the user turned on (model downloads,
update checks, plugins like the VRChat chatbox), or do slow work on the audio thread or the UI thread.

## The code

C++17, cross-compiled on Linux or WSL with MinGW-w64 into Windows programs; under WSL the `.exe` files run directly.
Details: `docs/pages/architecture.md` (modules, threads, where data lives), `docs/pages/getting_started.md`.

| Where | What |
|---|---|
| `core/src/rty/core` | rty_core: logging, settings.ini, audio, the CFAR detector, rendering, downloads. No GUI, no plugins |
| `core/src/rty/plugins`, `core/src/rty/pipeline` | rty_plugins: the plugin loader and settings fields; rty_pipeline: the listening pipeline, the offline runner |
| `core/src/rty/graphs` | rty_graphs: graphs over time (#22), no window yet: Store keeps what is plotted, draw() makes lines from it |
| `core/src/rty/app` | rty_app and `r-tp0.exe` (its `main.cpp`): the windows, the settings pages, IPC, the crash handler. Win32 only; its parts without a window (the command dispatcher, setups, find, the pill's rules, warnings, the tray's status) are tested without a desktop |
| `core/src/rty/bench` | `r-tp0-bench.exe`: the pipeline without windows, audio files in, JSON out |
| `plugins/<name>` | shipped plugins: `whisper` (engine), `vrchat-osc`, `transcriber` (outputs); `llama` is llama.cpp: the translator plugin (not shipped yet) and the bench's second step |
| `examples/<name>` | example plugins to start from; never shipped |
| `core/tests`, `plugins/<name>/tests`, `tests/` | tests, next to the code; `tests/` only for several modules together |
| `tools/` | the hooks' checks, benchmarks, the trace viewer, crash dump readers |
| `docs/pages/` | the developer guides; `make docs` builds and serves them |

Sound to subtitle: capture (WASAPI, 16 kHz mono) > detection (an optional denoiser, then detectors: by default the
silero plugin's voice model, else the CFAR's loudness, Listening's "Find speech by"; speech is cut into clips) > the engine (clip to text) > glue (drops words that overlapping clips repeat) > the router on the UI
thread > the on-screen subtitle and the output plugins. Plugins plug into that chain: denoiser > detectors > engine >
outputs.

Threads: the capture thread runs the detector on each block as it arrives and must never wait for the engine; the
engine runs on the pipeline thread; outputs, settings pages and every IPC command run on the UI thread, so they need
no locks but must not block. Anything the pipeline thread shares with the others is behind a mutex.
Windows' audio service can take seconds or hang: the device list (`DeviceWatch`) and opening and closing a device
(`audio::CaptureWorker`) run on threads of their own that nobody waits for, quitting included.

Names: the code says `rty` (`rty::`, `RTY_`), users see R-TP0. Includes start at `core/src`:
`#include "rty/core/logging.h"`.

## Plugins

A plugin is a DLL that includes only `core/src/rty/plugins/plugin_api.h`; it talks to the app through it and nothing
else. Kinds: output, engine, detector, denoiser, translator. When `plugin_api.h`, `engine.h`, `output.h`, `speech.h`, `translator.h` or the
logger change shape, raise `ABI_VERSION` in `plugin_api.h` and add a row to `docs/pages/plugin_reference.md#abi_versions`. Settings pages are
built by the app from the plugin's fields, not drawn by the plugin. Start from an example: `docs/pages/writing_a_plugin.md`
says which one shows what; `make plugin examples/<name>` (or `make plugin whisper`) builds one on its own, `make hello-world-check` checks the
example is a loadable plugin DLL. Reference: `docs/pages/plugin_reference.md`.

## Build, test, format

```sh
./bootstrap.sh --install      # the packages the build needs (--dev: also clangd, clang, clang-tidy...)
make setup                    # a new clone or worktree: submodules, build/venv, configures build/
make build                    # build/r-tp0.exe, build/r-tp0-bench.exe, build/plugins/, tests; make help lists all
make build PRESET=quick BUILD=build-quick   # the same without whisper.cpp and llama.cpp (CMakePresets.json)
ctest --test-dir build -L unit             # headless tests
ctest --test-dir build -R '^cfar\.test_alpha_ca$'   # one case: test_cfar.cpp's test_alpha_ca()
ctest --test-dir build -L app              # start the real app and drive it over IPC
make format                   # fixes what the hooks report, in your branch's files
make docs-check               # every symbol in a header needs a /// comment with @param and @return
make sanitize                 # the unit tests that build on Linux, with AddressSanitizer and UBSan
```

Labels: `unit`, `app`, `build`, `gpu` and `device` (these two need a GPU with models, or a real audio device; CI can't
run them). CI runs everything else. Write a test next to the code it tests (`docs/pages/testing.md`); a new feature
gets an IPC command and an app test that uses it (`docs/pages/ipc.md`). If you change the Makefile, `bootstrap.sh`
or a `plugin.mk`, also run `tests/dev_setup.sh`.

The Python tools run from `build/venv` (`build/venv/bin/python -I tools/...`), which `make venv` makes or updates;
without it the `signals` test doesn't run. clangd works from the root `.clangd` once the build is configured.

## Which tool for which question

| Question | Tool |
|---|---|
| How well does the pipeline hear a file, how fast? | `r-tp0-bench.exe` (`docs/pages/debugging.md`) |
| Word error rate and delay on public test sets, before and after a change | `tools/baseline/run.sh` (`docs/pages/testing.md`) |
| What did the detector do, cell by cell? | `tools/viewer/view.py` on a trace |
| Levels, speech and clipping in a file; how much speech the clips held | `tools/signals.py` |
| What does the running app do? | IPC: `r-tp0.exe --send <command>` (`docs/pages/ipc.md`) |
| The app's results as they come, or changed before they show | `tools/results/r_tp0_results.py` (IPC `results`) |
| Where did it crash or hang? | `tools/readdump.py <dump> <build folder>` |

## Traps

- **A missing submodule.** After pulling a `dev` that added one (llama.cpp did), run
  `make submodules` before building.
- **App tests start the real app.** It is single-instance on IPC port 47800: close your own copy first, or give the
  tests their own port with `RTY_IPC_PORT=<port>`. Run the app beside another with `--ipc-port <port>` and its own
  `--settings-dir <folder>`, so it never touches the real settings in `%APPDATA%\R-TP0`.
- **No sound, no downloads in tests.** IPC `play` plays aloud: use `detect <engine> <file>`. Pressing Start with no
  model downloads one: give `--models-dir` a folder with a model in it, or serve the catalog locally with
  `--catalog-url` (the download tests do).
- **Windows paths.** The `.exe` files are Windows programs: give them Windows paths (`"$(wslpath -w build/tmp/x)"`).
  Only `core/src/rty/app` makes windows; keep window code out of rty_core, rty_plugins, rty_pipeline and rty_graphs,
  so their tests run without a desktop.
- **settings.ini** (`core/src/rty/core/settings.h`) is UTF-8 `[section]` and `key=value` lines read with inih.
  Values with spaces at either end, quotes or line breaks are written quoted with escapes; comments in a
  hand-edited file are lost when the app saves it. Keys can't hold `=`, `:` or a line break, or start with `[`, `;`
  or `#`.
- **Texts users see** go into `core/lang/en.ini` and are shown by ID (`docs/pages/texts.md`); `tools/check_texts.py`
  fails on new texts written in the code. Plugins can't use it yet: their texts are English.

## Commits and pull requests

From `CONTRIBUTING.md`: a branch `<type>/<what>` from `dev`; small commits whose subject starts with scopes from
`.github/scopes.toml` (`core::plugin: Plugins can mark settings as advanced`); a pull request into `dev` with its
template filled in, test results with numbers included, and one release label (`enhancement`, `bug`, `documentation`,
`tests` or `internal`; `do not merge` while it shouldn't merge yet). The git hooks check formatting, docs, scopes and
the branch name: never skip them. New dependencies need a permissive license. Never commit binaries, models,
recordings or test data.
