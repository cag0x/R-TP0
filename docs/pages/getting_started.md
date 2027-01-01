# Getting started {#getting_started}

From a fresh clone to a running app, passing tests and a commit the checks accept.

## What you need

- Linux or WSL (Debian or Ubuntu). The app is a Windows program cross-compiled with MinGW-w64; under WSL the `.exe`
  files run directly through WSL interop. The documentation is made for Doxygen 1.9 (Debian's): with another one the
  Makefile warns, and CI refuses it.
- To run it: Windows 10 or 11 and a GPU with a Vulkan driver (it runs on the CPU too, slowly).

## Set up

```sh
git clone --recursive https://github.com/cag0x/R-TP0
cd R-TP0
./bootstrap.sh --install
```

`bootstrap.sh` is the list of build dependencies: it checks them (`--install` installs the missing ones with apt;
`--dev` also the developer tools: clangd, clang for `make sanitize`, clang-tidy, cppcheck, ripgrep, universal-ctags,
jq), fetches the submodules (whisper.cpp, llama.cpp, miniaudio, inih, libcurl, nlohmann/json, inja, miniz, Unity),
makes the Python venv in `build/venv` (`make venv`: the Python tools and pre-commit) and installs the git hooks if
they aren't there yet, and configures CMake into `build/`. Without `--install` it stops at the first step and says
what is missing.

In a second worktree of the same clone, `make setup` does the rest without apt: the submodules, the venv and the
configuring. The configuring writes `build/compile_commands.json`, which clangd reads with the repository's
`.clangd`.

To contribute, fork the repository on GitHub, clone your fork instead, and work on a branch from `dev`
(see @ref md_CONTRIBUTING).

## Build

```sh
make build
```

The first build compiles whisper.cpp and llama.cpp too and takes a while; later ones are quick. For work on the
windows and pages, `make build PRESET=quick BUILD=build-quick` leaves both out (`CMakePresets.json`; `cmake -B build
-DRTY_LLAMA=OFF` leaves only llama.cpp out). The result is
`build/r-tp0.exe` (the app), `build/r-tp0-bench.exe` (the pipeline without the GUI) and the plugins in
`build/plugins/`. `make help` lists every target: one plugin on its own (`make plugin whisper`), the cleans, the
formatter and the docs.

## Run

```sh
mkdir -p build/tmp/try
build/r-tp0.exe --debug --settings-dir "$(wslpath -w build/tmp/try)" &
```

`--settings-dir` keeps your trial settings away from the real ones in `%APPDATA%\R-TP0`; `--debug` adds the debug
window with the log. Press Ctrl+Alt+U for the settings window and press Start on its Home page (Ctrl+Alt+L): a
speech model is downloaded into `%LOCALAPPDATA%\R-TP0\models` first if none is there. Then play something with speech
in it. (The first start's window, Set up R-TP0, doesn't open by itself with `--settings-dir`; add `--first-run` to see
it.)

The app is single-instance. A second start, or another command, talks to the running one over its IPC port:

```sh
build/r-tp0.exe --send ping          # ok pong
build/r-tp0.exe --send text Hello    # shows "Hello" in the subtitle
build/r-tp0.exe --send quit
```

The log is `%LOCALAPPDATA%\R-TP0\run.log`. To run it beside your own copy, give it `--ipc-port <n>` too, and the same
`--ipc-port <n>` before `--send`; that copy keeps its own log, `run-<n>.log` (see @ref ipc "IPC").

## Test

```sh
ctest --test-dir build -L unit       # the headless tests
ctest --test-dir build -L app        # start the app and drive it over IPC; close your own copy first
ctest --test-dir build               # everything, the GPU tests included
```

Tests live next to what they test: the core's in `core/tests/`, a plugin's in `plugins/<name>/tests/`, and only
tests that need several modules together in the top-level `tests/`. If you change the Makefile, `bootstrap.sh` or a
`plugin.mk`, also run `tests/dev_setup.sh` (a full build of its own; slow). `make sanitize` builds the unit tests
that need no Windows with clang's AddressSanitizer and UBSan, on Linux, and runs them (`bootstrap.sh --dev` installs
clang).

## Check and commit

The git hooks check every commit: formatting (clang-format, ruff), whitespace, the documentation (`make docs-check`),
plugins' make rules, texts written into the code instead of `core/lang/en.ini` (@ref texts "Texts"), large files,
and the scopes in the commit subject (`core::plugin: ...`, from `.github/scopes.toml`); no commit goes to `main`
directly. On push they check the branch name (`<type>/<what>`). They
only report; `make format` applies the formatting fixes to your branch's files (`make format-all` to every file). CI runs the same checks, so this tells you beforehand
whether it will pass:

```sh
build/venv/bin/pre-commit run --all-files
```

Every symbol in a header needs a `///` comment, with `@param` and `@return`: `make docs-check`, and with it
the hook, fails on anything undocumented. `make docs` checks, builds and serves these pages at http://localhost:8000.

## Where the code is

| Folder | What |
|---|---|
| `core/src/rty/core` | rty_core: logging, settings, the texts by ID, audio, the CFAR detector, clips and gluing their texts, rendering, themes, hotkeys, downloads |
| `core/lang` | the texts the user sees, `en.ini` (@ref texts "Texts") |
| `core/src/rty/models`, `core/src/rty/outputs` | the engine and output interfaces; the on-screen subtitle and the router that sends results to the outputs |
| `core/src/rty/plugins`, `core/src/rty/pipeline` | rty_plugins: the plugin API and loader, settings fields; rty_pipeline: the Listening settings and the offline runner |
| `core/src/rty/graphs` | rty_graphs: graphs over time, without a window: their data and their drawing |
| `core/src/rty/app` | rty_app and `r-tp0.exe`: windows, pages, IPC, crash dumps; the parts that need no window (the commands, Find a setting, setups...) are tested without the app |
| `core/src/rty/bench` | `r-tp0-bench` |
| `plugins/<name>` | a plugin, with its own tests (`plugins/whisper`: the Whisper engine, `plugins/silero`: the voice model that finds speech, `plugins/vrchat-osc`: the VRChat chatbox, `plugins/transcriber`: the transcript as files). `plugins/llama` isn't one yet: llama.cpp for `r-tp0-bench` |
| `examples/<name>` | the example plugins of @ref writing_a_plugin "Writing a plugin"; never shipped |
| `tests/` | cross-module tests |
| `tools/` | the checks the hooks run, benchmarks (`tools/baseline`), signal questions (`signals.py`), the trace viewer (`tools/viewer`), the results client (`tools/results`), crash dump readers, `make_ico.py` |
| `assets/logo` | the logo as SVG: the source of the app icon and the tray icon's badges (`c2-16-<state>.svg`, `c2-24-<state>.svg`; `cmake/Icon.cmake`), the installer's and the docs' |
| `installer/` | the NSIS installer script |

Includes start at `core/src`: `#include "rty/core/logging.h"`.
