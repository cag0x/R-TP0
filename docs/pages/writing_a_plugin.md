# Writing a plugin {#writing_a_plugin}

A plugin is a DLL that gives R-TP0 an engine (speech in, text out), an output (text in, sent somewhere), a detector
(where the speech is) or a denoiser (cleaner audio for the detectors). This guide builds the example in
`examples/hello-world`, an output that writes each subtitle line to the log, and then says what changes for your own.
Every rule of the API is in the @ref plugin_reference "plugin reference".

You need the build set up (@ref getting_started "Getting started"): a plugin is built with R-TP0's own toolchain
and core, because C++ types cross the line between the app and the plugin.

## The files

A plugin is a folder anywhere, with a `CMakeLists.txt` and its sources:

```
examples/hello-world/
    CMakeLists.txt     the build: one rty_add_plugin() call
    hello_world.cpp    the plugin
    plugin.mk          optional: the plugin's own make targets
```

The whole build is one call:

@include hello-world/CMakeLists.txt

`rty_add_plugin(<name> KIND engine|output|detector|denoiser VERSION <v> LICENSE <SPDX id> SOURCES <files>)` builds `<name>.dll` (the name: 1 to 40
lowercase letters, digits and `-`, starting with a letter; not `input`, `listening` or `shortcuts`) and generates its `rty_plugin_info()` export: the magic, the ABI version and the compiler that the app checks when it
loads the DLL, so you never write them yourself. `DISPLAY_NAME` and `DESCRIPTION` say in plain words what the
plugin is and does; the Plugins page shows them (and `ICON`, see @ref plugin_reference "the reference").

## The code

@include hello-world/hello_world.cpp

What to notice:

- **One include.** `rty/plugins/plugin_api.h` brings the rty::plugins::Host, the settings fields, the
  rty::outputs::Output, rty::models::Engine, rty::audio::Detector and rty::audio::Denoiser interfaces, the logger and
  the UTF-8 helpers. Nothing else from the
  app is part of the API.
- **Two functions.** `rty_plugin_create()` makes the plugin's object, an Output here, and `rty_plugin_destroy()`
  frees it. The app calls them once per run; the object lives until the app exits.
- **The Host** is the plugin's way to the app: its logger (tagged `[hello-world][Plugins][App]`), its own settings,
  a folder for its files, and its settings page.
- **The settings page** becomes a page in the settings window, drawn like the app's own. The app keeps the values in
  the plugin's own `settings.ini` and calls `on_change` with each saved value before start(), then on every change.
  It only ever passes valid values: an Int within its range, a Choice from its list.
- **Threads.** An output's calls and `on_change` all come on the app's UI thread, so they need no lock, but they must
  return quickly: no network or file waits in on_result(). Send from a thread of your own if you need to.

## Build it

```sh
make plugin examples/hello-world
```

This configures and builds the folder on its own, as anyone outside the repository would, into `build/plugins`
next to the app (`PLUGIN_OUT=<folder>` for another place). `make clean-plugin examples/hello-world` removes it
again. `make build` builds the examples too, into `build/example-plugins`, where the app doesn't look: they are there
for their tests (`tests/test_examples.cpp`) and never part of a release.

The app loads plugins only when it starts, and Windows doesn't let a build replace a DLL that is in use. So for the
first build and after every change: quit the app (`build/r-tp0.exe --send quit`), build, and start it again.

## Try it

Start the app with your trial settings and `--debug` (see @ref getting_started "Getting started"). It loads every DLL in
`build/plugins`, then the user's own from `%LOCALAPPDATA%\R-TP0\plugins`; `--plugin-dir <folder>` loads that
folder instead of both. Then drive it over
@ref ipc "IPC":

```sh
build/r-tp0.exe --send plugins                          # ok ... | hello-world output 1.0 | ...
build/r-tp0.exe --send "output hello-world on"          # ok hello-world running
build/r-tp0.exe --send "result final Testing one two"   # as if the engine had said it
build/r-tp0.exe --send "debug-log-has Hello: Testing one two"    # ok
build/r-tp0.exe --send "plugin-setting hello-world greeting Hi"  # ok greeting=Hi
```

The settings window (Ctrl+Alt+U) has a "Hello world" page with the greeting: on the Subtitles page, open "Where
subtitles go", which also turns the output on and off, and click Hello world; the Plugins page leads there too. If the
plugin doesn't show up, `plugins` lists it as `REJECTED` with the reason, and so does the log.

The greeting is saved: to go through the commands a second time, set it back to Hello first.

## Which example shows what

The other examples are in `examples/` too. Each is about one subject, short enough to read in one go, and starts with
what to change first. Build one with `make plugin examples/<name>`.

| Example | Kind | Shows |
|---|---|---|
| `hello-world` | output | the smallest plugin: an object, a setting, the log |
| `settings-tour` | output | a settings page with every type of field and every option (slider, unit, groups, names for choices, nested, advanced, file filter); the plugin's own data: setting(), set_setting(), data_dir(); a switch its own shortcut flips: set_field() |
| `subtitle-file` | output | showing what the subtitle shows: subtitle(), rty::outputs::SubtitleText, partial results; slow work on a thread of its own; a start() that fails with a reason |
| `fixed-text-engine` | engine | a model catalog, a load() that can fail, results, a setting on Home (`primary`), debug marks for tools/viewer: tracing(), trace_value(), trace_event() |
| `level-detector` | detector | one answer per cell of audio, from blocks of any size; a setting shared by two threads |
| `noise-gate` | denoiser | sound in, as much sound out, a fixed delay late |

The last three can be tried together in `r-tp0-bench`, without a graphics card or a download. For now it's also the
only program that uses any detector and denoiser plugin: the app loads them and shows their pages, but live listening
uses only its own detector and the voice model (the shipped `silero` plugin, while Listening's "Find speech by" says
so). Choosing others for live listening is issue #66.

```sh
make build  # puts every example into build/example-plugins
printf 'Hello there.\nThis text is always the same.\n' > build/fixed-text-demo.bin
build/r-tp0-bench.exe --plugin-dir "$(wslpath -w build/example-plugins)" \
    --engine fixed-text-engine --model "$(wslpath -w build/fixed-text-demo.bin)" \
    --detector level-detector --denoiser noise-gate "$(wslpath -w plugins/whisper/whisper.cpp/samples/jfk.wav)"
```

Not with `make plugin`: that puts the engine into `build/plugins`, where it comes before Whisper's, so the app and the
bench may take it as their default until `make clean-plugin examples/fixed-text-engine` removes it.

What no example shows, and where to look instead:

| Not in an example | Look at |
|---|---|
| Network | `plugins/vrchat-osc` |
| Linking other libraries | `plugins/transcriber`, `plugins/whisper` |
| The graphics card; a `device` setting that makes the app load the model again | `plugins/whisper` |
| A detector that runs a model | `plugins/silero` |
| Several models, and those without a title (More models) | `plugins/whisper` |
| RESULT_CLEAR, RESULT_NEW_PARAGRAPH and an engine's own flags (bits 16 to 31) | @ref plugin_reference "the reference"; IPC `result` makes the first two |
| A theme in the plugin's `themes` folder | @ref themes |

## Make it yours

- **Copy the folder** to any place, rename the plugin in `rty_add_plugin()` and delete `plugin.mk` (its target belongs
  to hello-world). Then build it with `make plugin <path to your folder>`. Its name is how the app, the settings and
  the logs know it: lowercase, with dashes.
- **An engine** instead of an output: `KIND engine`, and the object is an rty::models::Engine with load() and
  process(). An engine also defines its model catalog, `rty_plugin_models[]` and `rty_plugin_model_count`, which the
  Speech model page offers for download. Start from `examples/fixed-text-engine`; `plugins/whisper` is the real one; the
  @ref plugin_reference "reference" lists what each call must do.
- **A detector or a denoiser**: `KIND detector` (an rty::audio::Detector: where the speech is) or `KIND denoiser`
  (an rty::audio::Denoiser: cleaner audio for the detectors). Start from `examples/level-detector` or
  `examples/noise-gate`.
- **Don't log what was said.** It's private, and people share their logs: the examples do it because it's all they do,
  but a real plugin logs text at trace only (LOG_TRACE).
- **Make targets** of your own go in `plugin.mk` (fetching data, a check): the root Makefile includes the ones in this
  repository's `plugins/` and `examples/`, and `make help` lists their targets. The rules: targets named
  `<folder>-<what>`, variables `<FOLDER>_<NAME>`, a `## <target>: <what>` line above each target, no `include`,
  `export` or `override`; `tools/check_plugin_mk.py` checks them. The example's `hello-world-check` builds it and checks
  the DLL; ctest's `build_plugin` test runs it.
- **Inside this repository** a plugin goes in `plugins/<name>/`, with its tests in `plugins/<name>/tests/`, written with
  rty_unit_test() (see @ref testing "Testing"); CI runs them in a job of their own. rty_unit_test() exists only in the
  repository's own build, so add that folder as `plugins/vrchat-osc/CMakeLists.txt` does, or `make plugin` fails.
- **Give it to others:** they put the DLL in `%LOCALAPPDATA%\R-TP0\plugins` and restart R-TP0. It loads only in an
  R-TP0 with the plugin ABI and the compiler it was built with (see @ref plugin_reference "Loading").
- **License:** a plugin shipped with R-TP0 must be under a permissive license (MIT, BSD, Apache-2.0, zlib), and so
  must everything it links. Its models may have their own license, listed in its catalog.
