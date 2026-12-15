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

`rty_add_plugin(<name> KIND engine|output|detector|denoiser VERSION <v> LICENSE <SPDX id> SOURCES <files>)` builds `<name>.dll` and
generates its `rty_plugin_info()` export: the magic, the ABI version and the compiler that the app checks when it
loads the DLL, so you never write them yourself. `DISPLAY_NAME` and `DESCRIPTION` say in plain words what the
plugin is and does; the Plugins page shows them (and `ICON`, see @ref plugin_reference "the reference").

## The code

@include hello-world/hello_world.cpp

What to notice:

- **One include.** `rty/plugins/plugin_api.h` brings the rty::plugins::Host, the settings fields, the
  rty::outputs::Output and rty::models::Engine interfaces, the logger and the UTF-8 helpers. Nothing else from the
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
`build/plugins`; installed copies also load the user's own from `%LOCALAPPDATA%\R-TP0\plugins`. Then drive it over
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

## Make it yours

- **Copy the folder** to any place, rename the plugin in `rty_add_plugin()` and delete `plugin.mk` (its target belongs
  to hello-world). Then build it with `make plugin <path to your folder>`. Its name is how the app, the settings and
  the logs know it: lowercase, with dashes.
- **An engine** instead of an output: `KIND engine`, and the object is an rty::models::Engine with load() and
  process(). An engine also defines its model catalog, `rty_plugin_models[]` and `rty_plugin_model_count`, which the
  Speech model page offers for download. `plugins/whisper` is the real one; the @ref plugin_reference "reference" lists
  what each call must do.
- **A detector or a denoiser**: `KIND detector` (an rty::audio::Detector: where the speech is) or `KIND denoiser`
  (an rty::audio::Denoiser: cleaner audio for the detectors). The test plugins `core/tests/plugins/level_detector`
  and `delay_denoiser` are the smallest ones.
- **Make targets** of your own go in `plugin.mk` (fetching data, a check): the root Makefile includes the ones in this
  repository's `plugins/` and `examples/`, and `make help` lists their targets. The rules: targets named
  `<folder>-<what>`, variables `<FOLDER>_<NAME>`, a `## <target>: <what>` line above each target, no `include`, `export` or `override`;
  `tools/check_plugin_mk.py` checks them. The example's `hello-world-check` builds it and checks the DLL; ctest's
  `build_plugin` test runs it.
- **Inside this repository** a plugin goes in `plugins/<name>/`, with its tests in `plugins/<name>/tests/`, written with
  rty_unit_test() (see @ref testing "Testing"); CI runs them in a job of their own. rty_unit_test() exists only in the
  repository's own build, so add that folder as `plugins/vrchat-osc/CMakeLists.txt` does, or `make plugin` fails.
- **Give it to others:** they put the DLL in `%LOCALAPPDATA%\R-TP0\plugins` and restart R-TP0. It loads only in an
  R-TP0 with the plugin ABI and the compiler it was built with (see @ref plugin_reference "Loading").
- **License:** a plugin shipped with R-TP0 must be under a permissive license (MIT, BSD, Apache-2.0, zlib), and so
  must everything it links. Its models may have their own license, listed in its catalog.
