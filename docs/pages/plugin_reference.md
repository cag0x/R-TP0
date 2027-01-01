# Plugin reference {#plugin_reference}

The rules every plugin follows: what it exports, what the app checks, and what each call may and may not do. The
@ref writing_a_plugin "plugin guide" walks through an example; the API itself is in the @ref plugin_api topic.

## Loading

The app loads every `*.dll` in `plugins\` next to `r-tp0.exe`, then in `%LOCALAPPDATA%\R-TP0\plugins` (the user's
own); `--plugin-dir <folder>` replaces both. `r-tp0-bench` loads `plugins\` next to it, or its own `--plugin-dir`.

A DLL is **rejected**, and never called, when:

| Reason in `plugins` and the log | What happened |
|---|---|
| can't load it (Windows error, its number and words) | Windows couldn't load the DLL: often a DLL it needs is missing |
| not an R-TP0 plugin (no rty_plugin_info export) | the DLL wasn't built with rty_add_plugin() |
| not an R-TP0 plugin (wrong magic) | its Info doesn't start with `RTYPLUG` |
| built for plugin ABI `<n>` | it was built against another rty::plugins::ABI_VERSION: rebuild it |
| built with compiler `"<x>"` | another compiler built it: C++ types would not match; rebuild it with this toolchain |
| unknown plugin kind | its Info's kind is none of engine, output, detector, denoiser |
| it has no name, its name `"<name>"` isn't 1 to 40 lowercase letters... | the name goes into folder names and IPC commands: 1 to 40 lowercase letters, digits and `-`, starting with a letter |
| its name `<name>` is one of the app's own settings pages | `input`, `listening` and `shortcuts` are the app's own |
| a plugin named `<name>` is already loaded | two DLLs share a name: the first one found wins |

The three reasons about the name are in the app's language (`[loader]` in `core/lang/en.ini`); the others stay in
English.

The ABI version goes up whenever `plugin_api.h`, `engine.h`, `output.h`, `speech.h`, `translator.h` or the logger change shape, so a plugin is
rebuilt for each such release.

### ABI versions {#abi_versions}

| ABI | R-TP0 | What changed |
|---|---|---|
| 9 | next | Kind: Translator, with `translator.h` (#87). Result: `original`, the words as said when `text` is a translation. Info: `models` for translators too. |
| 8 | 1.1.0 | Within ABI 8: the result flags RESULT_LATE (#175) and RESULT_RESTART (#226). An older output that shows text live shows late text too, and one that keeps times ignores the restart, as before. |
| 8 | 1.0.1 | Field: `description`, `group`, `choice_labels`, `unit`, `style` (number box or slider), `depends_on`, `primary`, `filter`, the types Folder and File, Int with `choices` as named steps (#78). Info: `display_name`, `description`, `icon` (#78). Kind: Detector, Denoiser (#61). |
| 7 | 0.1.0 | the first release: Host::set_field() |

## What a plugin defines

| Symbol | Who | What |
|---|---|---|
| rty_plugin_create() | every plugin | makes the object, by kind: an rty::models::Engine*, rty::outputs::Output*, rty::audio::Detector*, rty::audio::Denoiser* or rty::models::Translator* |
| rty_plugin_destroy() | every plugin | frees what create made: only the plugin frees what it allocated |
| rty_plugin_models, rty_plugin_model_count | engines, translators | the model catalog (rty::models::ModelInfo) |
| `rty_plugin_info` | generated | rty::plugins::Info: magic, ABI, compiler, kind, name, version, license, the above, display name, description, icon |

`rty_add_plugin()` (`cmake/RtyPlugin.cmake`) generates the Info from its arguments: `KIND`, `VERSION` and `LICENSE`
(an SPDX id), and the name of the DLL; optionally `DISPLAY_NAME` (its name in plain words, "VRChat chatbox"),
`DESCRIPTION` (one plain sentence: what it does) and `ICON` (a glyph of Segoe Fluent Icons, 4 hex digits: `E8BD`),
which the Plugins page shows: a row per plugin with its icon, name and description, the engines first, then the
detectors, the outputs and the denoisers. An output's row adds "Settings: Subtitles › Where subtitles go", has its on/off
(the same switch as on that page) and leads to its own settings page if it registered one. An engine's row adds
"Settings: Listening › Speech model", says "In use" or "Not in use" and leads to Speech model; a detector's or
denoiser's names its own page and leads there (the voice model's names Listening › Find speech by, where its setting is); it says "Can't be used yet" (choosing them for live listening is #66),
except the voice model's (`silero`), which says "In use" while Listening's "Find speech by" is set to it and "Not in
use" otherwise.
Themes in the plugin's `themes` folder get a row each. A plugin that didn't load is named in plain words at the top;
the loader's reason, the version and the DLL are in Details, under Show advanced settings.

## Rules for every call

- **No exception leaves a plugin.** Catch everything at the plugin's edge and log it; the app treats a throw as a
  crash.
- **Return quickly** from anything the UI thread calls: on_change, and every Output call.
- **Text is UTF-8** everywhere in the API (rty::widen() and rty::narrow() convert for Windows' wide API), paths
  are `std::wstring`.
- **What was said is private**: log it at trace only, never at info (@ref debugging "Debugging").
- **Log through the Host's logger** (`LOG_INFO(log, ...)`, printf-style), or a child of it:
  `rty::logging::Logger mine("Part", host.log())` prints `[Part][plugin-name][Plugins][App]`.

## The Host

rty::plugins::Host is valid from create() until destroy().

| Call | What | Thread |
|---|---|---|
| log() | the plugin's logger | any |
| register_settings_page() | shows its settings page (under Plugins); once, from create() | create() |
| setting(), set_setting() | its own `settings.ini` (`%APPDATA%\R-TP0\plugins\<name>`), saved at once | any |
| set_field() | sets a field on its page as if the user had: shown, saved, on_change called later on the UI thread (a toggle flipped by its own shortcut) | any |
| data_dir() | that folder, for its other files | any |
| subtitle() | the subtitle's sentence count and linger time, to show what it shows (with rty::outputs::SubtitleText); 3 sentences and 3 seconds while the subtitle shows as many as fit and follows reading speed | UI thread |
| tracing(), trace_value(), trace_event() | debug marks on the audio's timeline (see @ref debugging "Debugging") | during an app call |

## Settings pages

A page (rty::plugins::SettingsPage) is a title, its fields, an `on_change` callback and an optional `description`,
a line under the title. Each rty::plugins::Field
has a key (its name in `settings.ini` and in on_change), a label, a type and a default:

| Type | Control | Values |
|---|---|---|
| Text | a text box | any UTF-8 text |
| Int | a number box | from `min` to `max` |
| Bool | a check box | `true`, `false` |
| Choice | a drop-down | one of `choices` |
| Color | a color button and picker | `#RRGGBBAA` |
| Hotkey | a shortcut box | `Ctrl+Alt+U`, or empty for none |
| Folder | a folder with Open and Change | a full path |
| File | a file with Choose file (`filter`: `"Jinja template\|*.jinja;*.txt"`) | a full path, or empty for none |

An Int with `choices` (whole numbers from `min` to `max`) takes only those values and shows as a drop-down of named
steps: `choices = {"1000", "1500"}`, `choice_labels = {"1 second", "1.5 seconds"}`.

How the page describes a field, all optional (the words follow the UI spec: plain words, no units in labels):

| Member | What |
|---|---|
| `description` | one plain sentence under the label: what it does, what changes if you change it |
| `group` | the heading it sits under; empty for the page's first group |
| `choice_labels` | Choice and Int steps: what each choice shows as, one per choice ("日本語 · Japanese" for `ja`) |
| `unit` | Int: shown after the number ("ms", "MB", "%") |
| `style` | Int: `Number` (a box) or `Slider` |
| `depends_on` | the key of a Bool field above it: shown nested under it while that one is on. The Bool comes first on the page: not `primary`, not advanced unless this field is, and in this field's group or one that comes before it |
| `primary` | the speech model engine's Choice fields shown on Home and in the first run (the languages) instead of the engine's own page; any other primary field stays on its plugin's page |
| `filter` | File: the file types offered |

Members are added at the end of Field, so `{key, label, type, default, min, max, choices, advanced, description,
group}` initializes the common ones in order; set the rest by name.

How each type is drawn: Bool a toggle; Int a number box with its unit after it, or a slider (`style`), or a
drop-down of its `choices`; Choice a drop-down; Text a text box; Color a swatch with Change…; Hotkey key chips with
Change (the user presses the new keys); Folder the path with Open and Change…; File the path with Choose file…
(`filter`). Fields sit in groups by `group`, in the order the groups first come; each field's `description` is
under its label.

`advanced = true` puts a field in the groups after the page's "Show advanced settings" toggle, shown only while it's
on; an advanced Int is always a number box. The app checks a page when it
is registered (rty::plugins::check_page()): a bad one is logged and dropped. It is bad without a title or an
`on_change`, with an empty key, or one with a space, `=`, `:` or a line break, or starting with `[`, `;` or `#`, two
fields with one key, an Int whose `min` is above its `max`, a Choice without choices, an Int choice that isn't a whole
number written plainly within `min` and `max`, a default that isn't valid for its type, `choice_labels` that don't
match `choices`, or a `depends_on` that isn't a Bool field the page shows before it. A saved value that is no longer valid is skipped and the default used.

`on_change` runs on the UI thread: once per field at startup, with its saved value, then on every change.

## Outputs

rty::outputs::Output gets each rty::models::Result while the user has it on (the "Where subtitles go" page, or IPC
`output <name> on`):

- start(): when turned on; return false if it can't start (log the reason: the "Where subtitles go" page only says
  to see the log).
- on_result(): each result. `flags` says what it is: rty::models::RESULT_PARTIAL (may still change; the next one
  replaces it), RESULT_FINAL (settled), RESULT_CLEAR (clear what is shown), RESULT_NEW_PARAGRAPH. Bits 4-11 say how
  unsure the words of a partial result are: read them with rty::models::unsure(), 0 not known, else 1 to 255. It is how much
  the text changed since the previous update of the same clip (1 nothing, 255 all of it, or the first update), not how
  sure the engine is. Words with a high score change more often, but the link is only moderate. Bits 16-31 are
  the engine's own; bits 12-15 are reserved. So test one flag with `&`, never compare `flags` as a whole.
  RESULT_LATE comes with RESULT_FINAL after listening stopped: the text of words said before the stop (#175). Outputs
  that keep a record (files, a log) add it; outputs that show text live (a subtitle, a chat box) skip it, since nothing
  new should appear after Stop. RESULT_RESTART comes with RESULT_CLEAR when the stream starts over (listening
  started again, or its device came back), after any late text of the run before: from then on `start_ms` and
  `end_ms` count from 0 again. An output that keeps times places the next result by the clock.
- stop(): when turned off, and when the app exits.

All on the UI thread. `language`, `confidence`, `start_ms` and `end_ms` are filled in when the engine knows them.

## Engines

rty::models::Engine turns clips of speech into results:

- load(): loads a model file, before any process(); on any thread. Returns false if it can't (log why). It is called
  again for another model, and when the engine's settings field with the key `device` changes (what the model runs on).
- process(): one clip, 16 kHz mono float samples; append the results to `out`. It runs on the pipeline's thread
  (or r-tp0-bench's), one clip at a time, and may take as long as the model needs: the app measures it. While someone
  talks it also gets the clip so far, about every second, and then the whole clip: each call stands on its own, so an engine
  that counts its calls or keeps something from one to the next sees a clip many times (up to about 25).

Live listening takes one clip's results as one text: it joins their texts and drops their flags. For the clip so
far it sends that text as RESULT_PARTIAL, with unsure() filled in by the core; for the whole clip, as RESULT_FINAL,
with the clip's place in the stream. The updates stop while the engine is slow (two runs in a row over a second) and
come back when it is fast again; Listening's "Show text while talking every" (1 second by default; 0 waits for the end) sets how often. So
don't return partial results for live listening yet: their text would show like the rest. `r-tp0-bench` lists them
apart (`partial`).

The catalog's rty::models::ModelInfo entries are what the Speech model page and the first run offer to download: a
name, an HTTPS URL, the file's SHA-256 (checked after the download), the model's license, its size and about how much
GPU memory it needs. A `title` ("Balanced") and a `description` ("Good for most games and videos") give a model a
card of its own; mark one `recommended`. Models without a title are listed by name under "Show advanced settings" as
More models. The engine's settings page is Speech model itself: the cards come first, then its fields.
Files the user puts in `%LOCALAPPDATA%\R-TP0\models` are offered too.

## Detectors and denoisers

They decide what the engine hears (`rty/core/speech.h`). For now only `r-tp0-bench` uses any of them (`--detector`,
`--denoiser`); the app loads them and shows their pages, but live listening uses only its own detector and the voice
model (the shipped `silero` detector, while Listening's "Find speech by" says so). Choosing others is issue #66.

A rty::audio::Chain runs them: a denoiser, if any, cleans
the audio the detectors hear; each detector decides every cell; a cell is speech when any detector says so; and the
core's clip rules (the Listening page: audio before and after, longest clip, overlap) cut the clips. Return the
object as the interface's pointer (`static_cast<rty::audio::Detector*>(new MyDetector(host))`), and cast back to it
in rty_plugin_destroy().

rty::audio::Detector (`KIND detector`): audio in, where the speech is out.

- reset(): a new stream starts, with cells `cell_ms` wide: forget everything heard. It's called before the first
  feed(), and again after a gap in the audio or a settings change.
- feed(): the next 16 kHz mono samples, in blocks of any size. Append one probability (0 to 1; 0.5 or more is
  speech) per cell you've decided, in order: the k-th value since reset() is for cell k. Deciding late is fine (a
  look-ahead, a model's frames): the chain waits for every detector before it uses a cell.

rty::audio::Denoiser (`KIND denoiser`): audio in, cleaner audio out.

- reset(): a new stream starts.
- delay_samples(): how far your output lags your input, fixed; the chain drops that much from the start of your
  output, so the cleaned audio lines up with the original.
- process(): append exactly as many samples as you got: the cleaned stream, delay_samples() behind.

The detectors always hear the cleaned audio; the clips get the original unless the chain is told to give them the
cleaned audio too (issue #51 found Whisper does worse on denoised audio, so the original is the default).
Both run on the audio's thread as it arrives: keep each call well under the block's length.

## Translators

rty::models::Translator (`KIND translator`, `rty/models/translator.h`): a sentence in, the same sentence in another
language out (#87). The app loads them, and its translation stage (`rty/pipeline/translation.h`) sits between the
glue and the outputs. It is off until turned on; for now only IPC does that (`translation <plugin> <language>`), a
setting for users comes later. A translator gets each settled sentence once, on the stage's own thread, never the
audio or the UI thread, so a call may take long. Provisional words and sentences already in the wanted language go
on untranslated.

- load(): the model the user picked from the plugin's catalog (`rty_plugin_models`, as for engines), or "" if the
  plugin has none. An online service checks its sign-in or API key here.
- translate(): the sentence, its language (empty if unknown), the wanted language and the sentences before it with
  their translations, oldest first, for a model that reads context. It returns a rty::models::Translation: `Ok` with
  the text; `Failed` with why, when this sentence didn't work; `NeedsAuthorization` when a service needs a sign-in or
  an API key, or refused the one it has. Send nothing anywhere until the user has turned the plugin on and given it
  what it needs: the app uses the network only for what the user turned on.

The translated result keeps what was said in `Result::original`, so an output can keep both.

`plugins/llama` is the first translator, `llama-translator`: a language model run by llama.cpp on the graphics card.
Its catalog holds the two models chosen in #160, Gemma 4 E2B and EuroLLM-9B, with the prompt measured there and the
sentences before as context; other models are prompted with their own chat template.

## Themes {#themes}

A theme is a plain INI file, not code: a plugin ships it in a `themes` folder inside a folder named after its DLL,
next to the DLL (`plugins\vrchat-osc.dll` reads `plugins\vrchat-osc\themes\*.ini`), and a user can drop one into
`%APPDATA%\R-TP0\themes\`. The settings window
lists it by its `name`; IPC `theme <file name without .ini>` picks it. A file needs only what it changes; everything
else comes from the built-in Light or Dark, whichever its `dark` says:

```ini
[theme]
name=Ocean
dark=true

[window]
accent=#00aacc

[subtitle]
text_color=#FFFFFFFF
background_color=#002233C0
```

| Section | Key | What it sets |
|---|---|---|
| `[theme]` | `name` | the name users see (required) |
| | `dark` | `true`: dark controls and title bar, and Dark's tokens for what the file leaves out |
| `[window]` | `bg`, `surface`, `surface-2`, `text`, `muted`, `accent`, `accent-text`, `selected`, `focus`, `ok`, `warn`, `error`, `border` | the window's colors, `#rrggbb` (the design's tokens; `border`, the lines of cards and rows, is optional; `ok` colors the sound level in the first run) |
| | `radius` | rounded corners, 0 to 32 pixels at 100 % |
| `[subtitle]` | `font`, `font_size`, `text_color`, `background_color`, `text_border`, `text_border_width`, `text_border_color`, `background_border`, `background_border_width`, `background_border_color` | the subtitle's look when its style is "From the theme"; the same keys and values as settings.ini's `[style]` (colors `#RRGGBBAA`) |

What a theme can't do: set the window's font or spacing (they'd change the layout; the window stays in Segoe UI
Variable, or Segoe UI on Windows 10). A file that can't be read, a name another theme has, a value that isn't valid,
or a subtitle font that isn't installed (it becomes Segoe UI) is reported once in the log when the app starts, and
the rest of the file still applies. Windows' high contrast mode replaces every theme's window colors with the
user's own.
