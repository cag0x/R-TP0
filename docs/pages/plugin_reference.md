# Plugin reference {#plugin_reference}

The rules every plugin follows: what it exports, what the app checks, and what each call may and may not do. The
@ref writing_a_plugin "plugin guide" walks through an example; the API itself is in the @ref plugin_api topic.

## Loading

The app loads every `*.dll` in `plugins\` next to `r-tp0.exe`, then in `%LOCALAPPDATA%\R-TP0\plugins` (the user's
own); `--plugin-dir <folder>` replaces both. `r-tp0-bench` loads `plugins\` next to it, or its own `--plugin-dir`.

A DLL is **rejected**, and never called, when:

| Reason in `plugins` and the log | What happened |
|---|---|
| not an R-TP0 plugin (no rty_plugin_info export) | the DLL wasn't built with rty_add_plugin() |
| not an R-TP0 plugin (wrong magic) | its Info doesn't start with `RTYPLUG` |
| built for plugin ABI `<n>` | it was built against another rty::plugins::ABI_VERSION: rebuild it |
| built with compiler `"<x>"` | another compiler built it: C++ types would not match; rebuild it with this toolchain |
| unknown plugin kind | its Info's kind is neither engine nor output |
| a plugin named `<name>` is already loaded | two DLLs share a name: the first one found wins |

The ABI version goes up whenever `plugin_api.h`, `engine.h`, `output.h` or the logger change shape, so a plugin is
rebuilt for each such release.

## What a plugin defines

| Symbol | Who | What |
|---|---|---|
| rty_plugin_create() | every plugin | makes the object: an rty::models::Engine* or rty::outputs::Output*, by kind |
| rty_plugin_destroy() | every plugin | frees what create made: only the plugin frees what it allocated |
| rty_plugin_models, rty_plugin_model_count | engines | the model catalog (rty::models::ModelInfo) |
| `rty_plugin_info` | generated | rty::plugins::Info: magic, ABI, compiler, kind, name, version, license, the above |

`rty_add_plugin()` (`cmake/RtyPlugin.cmake`) generates the Info from its arguments: `KIND`, `VERSION` and `LICENSE`
(an SPDX id), and the name of the DLL.

## Rules for every call

- **No exception leaves a plugin.** Catch everything at the plugin's edge and log it; the app treats a throw as a
  crash.
- **Return quickly** from anything the UI thread calls: on_change, and every Output call.
- **Text is UTF-8** everywhere in the API (rty::widen() and rty::narrow() convert for Windows' wide API), paths
  are `std::wstring`.
- **Log through the Host's logger** (`LOG_INFO(log, ...)`, printf-style), or a child of it:
  `rty::logging::Logger mine("Part", host.log())` prints `[Part][plugin-name][Plugins][App]`.

## The Host

rty::plugins::Host is valid from create() until destroy().

| Call | What | Thread |
|---|---|---|
| log() | the plugin's logger | any |
| register_settings_page() | shows its settings tab; once, from create() | create() |
| setting(), set_setting() | its own `settings.ini` (`%APPDATA%\R-TP0\plugins\<name>`), saved at once | any |
| set_field() | sets a field on its page as if the user had: shown, saved, on_change called later on the UI thread (a toggle flipped by its own shortcut) | any |
| data_dir() | that folder, for its other files | any |
| subtitle() | the subtitle's sentence count and linger time, to show what it shows (with rty::outputs::SubtitleText) | UI thread |
| tracing(), trace_value(), trace_event() | debug marks on the audio's timeline (see @ref debugging "Debugging") | during an app call |

## Settings pages

A page (rty::plugins::SettingsPage) is a title, its fields and an `on_change` callback. Each rty::plugins::Field
has a key (its name in `settings.ini` and in on_change), a label, a type and a default:

| Type | Control | Values |
|---|---|---|
| Text | a text box | any UTF-8 text |
| Int | a number box | from `min` to `max` |
| Bool | a check box | `true`, `false` |
| Choice | a drop-down | one of `choices` |
| Color | a color button and picker | `#RRGGBBAA` |
| Hotkey | a shortcut box | `Ctrl+Alt+U`, or empty for none |

`advanced = true` hides a field until the page's "Show advanced settings" is ticked. The app checks a page when it
is registered (rty::plugins::check_page()): a bad one (an empty key, a default that isn't valid for its type) is
logged and dropped. A saved value that is no longer valid is skipped and the default used.

`on_change` runs on the UI thread: once per field at startup, with its saved value, then on every change.

## Outputs

rty::outputs::Output gets each rty::models::Result while the user has it on (the Outputs tab, or IPC
`output <name> on`):

- start(): when turned on; return false if it can't start (the reason goes in the log, and the Outputs tab shows it
  failed).
- on_result(): each result. `flags` says what it is: rty::models::RESULT_PARTIAL (may still change; the next one
  replaces it), RESULT_FINAL (settled), RESULT_CLEAR (clear what is shown), RESULT_NEW_PARAGRAPH. Bits 16-31 are
  the engine's own; bits 4-15 are reserved.
- stop(): when turned off, and when the app exits.

All on the UI thread. `language`, `confidence`, `start_ms` and `end_ms` are filled in when the engine knows them.

## Engines

rty::models::Engine turns clips of speech into results:

- load(): loads a model file, before any process(); on any thread. Returns false if it can't (log why).
- process(): one clip, 16 kHz mono float samples; append the results to `out`. It runs on the pipeline's thread
  (or r-tp0-bench's), one clip at a time, and may take as long as the model needs: the app measures it.

The catalog's rty::models::ModelInfo entries are what the Input page offers to download: a name, an HTTPS URL, the
file's SHA-256 (checked after the download), the model's license, its size and about how much GPU memory it needs.
Files the user puts in `%LOCALAPPDATA%\R-TP0\models` are offered too.
