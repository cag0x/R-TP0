# Architecture {#architecture}

How R-TP0 is put together: the modules, the path from sound to subtitle, the threads, and where data lives.

## Modules

```
r-tp0.exe: rty_app (core/src/rty/app)         r-tp0-bench.exe: rty_bench (core/src/rty/bench)
        |                 \                          /
  rty_graphs               rty_pipeline (core/src/rty/pipeline)
  (core/src/rty/graphs)          |
        |                  rty_plugins (core/src/rty/plugins)
         \                       /
          rty_core (core/src/rty/core)             <- plugin DLLs (plugins/<name>) build on it too
```

Each module is a static library made by its folder's `CMakeLists.txt` (`rty_core` by `cmake/RtyCore.cmake`, which
`make plugin` also uses); the programs are their `main.cpp` on top, and tests link the module they test.

- **rty_core** (`core/src/rty/core`) is what everything builds on, with no GUI and no knowledge of plugins: logging,
  settings.ini, audio capture and files, the audio device list (rty::audio::DeviceWatch) and opening devices
  (rty::audio::CaptureWorker), the CFAR speech detector and the clip rules, traces, gluing overlapping texts, rendering
  the subtitle, colors, hotkeys, the graphics card's name and memory, and model downloads; also rty::outputs::SubtitleText, the subtitle's text
  rules, so output plugins can show what the subtitle shows.
- **rty_plugins** (`core/src/rty/plugins`) loads plugins and keeps their settings; **rty_pipeline**
  (`core/src/rty/pipeline`) runs audio through the detector and an engine: the Listening settings and the offline
  runner.
- **rty_graphs** (`core/src/rty/graphs`) has the graphs, without a window: rty::graphs::Store keeps what is plotted,
  from the audio thread and under one memory limit for all, and rty::graphs::draw() turns it into a list of lines,
  areas and texts. Nothing shows it yet.
- **The plugin API** is `plugins/plugin_api.h`, the only header a plugin includes. It brings in `models/engine.h`,
  `outputs/output.h`, `core/speech.h` (detectors and denoisers), `models/translator.h`, `core/logging.h` and
  `core/utf8.h`; see the
  @ref plugin_reference "plugin reference".
- **The app** (`core/src/rty/app`, rty_app) is the subtitle window, the settings window and its pages, the debug window (`--debug`), the live pipeline, IPC
  and the crash handler. Its parts that need no window (the command dispatcher `app/commands.h`, the ready-made
  setups, finding a setting, the message pill's rules, the warnings and the tray icon's status) have tests that run
  without a desktop.
- **The bench** (`core/src/rty/bench`) is the same pipeline with no windows: audio files in, JSON out. It can also give each
  clip's text to a language model (`rty-llama.dll`, `plugins/llama`). whisper.cpp and llama.cpp
  are built with one ggml, whisper.cpp's, each DLL with its own copy: update the two submodules together, to versions
  with the same ggml (CMake refuses others).
- **Plugins** (`plugins/`), shipped: the whisper engine (`whisper`), whisper.cpp on the GPU through Vulkan; the
  voice model (`silero`, a detector); the VRChat chatbox output (`vrchat-osc`, OSC over UDP) and the transcriber output
  (`transcriber`, the transcript as files). Outputs are plugins too; the on-screen subtitle is the one built in.
  `plugins/llama` builds the bench's `rty-llama.dll` and the translator plugin `llama-translator` (#87), a language
  model on the GPU through Vulkan, with the same runner; neither is shipped yet. The example plugins (`examples/`) are built for their tests,
  never shipped either.

## From sound to subtitle

```
capture --> detector --> engine --> glue --> UI thread --> router --> on-screen subtitle
 WASAPI      CFAR        plugin    overlap   (posted)                 output plugins
 16 kHz      clips       results   words
```

1. **Capture** (rty::audio::Capture): the chosen device's sound through WASAPI, loopback for an output device or
   straight from a microphone, converted to 16 kHz mono floats.
2. **Detection** (rty::audio, `cfar.h`, `clips.h`): a CFAR detector, as radar uses, compares each 20 ms cell's power
   with the noise around it and marks speech. The clip rules (rty::audio::ClipMaker) cut the speech into clips, with a
   little audio before and after, so the engine only works when someone talks. Its settings are the Listening tab.
   A rty::audio::Chain joins them: an optional denoiser (rty::audio::Denoiser) cleans what the detectors hear, any
   number of detectors (rty::audio::Detector) decide each cell, speech when any says so, and the clip rules cut the
   clips; the CFAR is one such detector (rty::audio::CfarDetector). Loudness alone takes speech under steady loud
   sound for background (#173), so by default the voice model decides instead: the `silero` detector plugin, Silero
   VAD v6.2.0 built into the DLL, on the processor. The Listening tab's "Find speech by" switches back to loudness;
   the one that doesn't decide still runs, and a debug line every second logs what both heard.
3. **The engine** (rty::models::Engine) turns each clip into results: text, the language, timing, a confidence.
   A clip ends after 1 s of silence or at 25 s, since an engine makes far fewer mistakes with whole sentences. So that
   text doesn't wait for that, the engine also hears the clip so far every second (`update_ms`): provisional text
   (rty::models::RESULT_PARTIAL) that the next update or the clip's final text replaces. An engine that needs more than
   half of that time gets it less often (rty::audio::Pace). Two runs in a row over 1 s end the updates (one alone
   happens on any PC; from an engine that was never fast, one over 4 s is enough), and three in a row within 0.5 s
   start them again. Without updates, also with `update_ms` 0, the engine gets finished clips only; they then end after
   0.5 s of silence or at 5 s, so that text doesn't come later than it needs to. That only holds for `post_ms` and
   `max_ms` at their defaults (1000, 25000): other values stay.
4. **Glue** (rty::text): clips overlap, so the words a clip repeats from the one before are dropped.
5. **The router** (rty::outputs::Router), on the UI thread, hands each result to every output that is on: the
   on-screen subtitle (rty::outputs::OnScreenOutput, which decides which sentences show and when they fade) and the
   output plugins (the VRChat chatbox mirrors the subtitle with the same rules, rty::plugins::Host::subtitle()).
   When translation is on (#87, rty::pipeline::Translation), each result goes to it first: it translates settled
   sentences on its own thread and hands everything back in order, the words as said in `Result::original`. Then a
   script connected over IPC as a proxy gets each result and may change or drop it; scripts listening get
   what the outputs get (@ref ipc_results "Results over IPC").

The **offline runner** (`pipeline/offline.h`) is the same path over a recorded file, on a simulated clock: each
engine run advances it by its measured time, so delays match live use while silence is skipped. `r-tp0-bench` and
the app's `detect` IPC command use it, so benchmarks measure what users get.

## Threads

| Thread | What runs there |
|---|---|
| UI thread | the windows and their messages, the router and every output, plugins' settings pages, every IPC command |
| capture | miniaudio's audio thread (MMCSS "Pro Audio" with WASAPI): the speech detector runs on each block as it arrives, never stalled by the engine, and queues finished clips, and the growing one when it is due (rty::app::Pipeline) |
| pipeline | the engine and the glue on the queued clips while Listening is on; results are posted to the UI thread. Stopping never waits for the engine: what was said before the stop (the clip in the engine, the queued ones, the one being made) is still finished here and posted as late text, for the records and not the screen (#175); at quit the outputs get it if it comes within 5 s; and the next run's clips or a model load wait for it |
| IPC listener | accepts connections, each on its own thread that hands its lines to the UI thread (SendMessage), waiting for the reply; a `results` connection's thread sends it results instead. On the UI thread the command dispatcher (`commands.h`) runs each line: every module registers its own commands with it (@ref ipc "IPC") |
| model load, download | loading a model and fetching one, so the windows stay responsive |
| translation | the translator, when translation is on: loads its model, translates each settled sentence and posts every result back to the UI thread in order (#87) |
| device list, device open | Windows' audio service can take seconds or hang, so listing the devices (rty::audio::DeviceWatch) and opening and closing one (rty::audio::CaptureWorker) run on threads of their own that nobody waits for, quitting included |

Since outputs and IPC both run on the UI thread, they need no locks; whatever the pipeline thread shares with the
UI or the capture thread (the Listening settings, the detector, the clip queue) is behind a mutex.

## Where data lives

| What | Where |
|---|---|
| the app's settings | `%APPDATA%\R-TP0\settings.ini` (rty::settings), or `--settings-dir <folder>` |
| a plugin's settings | `%APPDATA%\R-TP0\plugins\<name>\settings.ini` (in the `--settings-dir` folder with it) |
| models | `%LOCALAPPDATA%\R-TP0\models` (or `--models-dir <folder>`), or `models\` next to the app; tests serve the catalog's downloads from a local server with `--catalog-url <url>` |
| the user's own plugins | `%LOCALAPPDATA%\R-TP0\plugins` (shipped ones are in `plugins\` next to the app); `--plugin-dir <folder>` replaces both |
| the log, crash dumps, saved clips | `%LOCALAPPDATA%\R-TP0`: `run.log`, `crash.dmp`, `clips\`; a copy on its own port (`--ipc-port`) writes `run-<port>.log` and `crash-<port>.dmp` |
| the IPC token | `%LOCALAPPDATA%\R-TP0\ipc-token`, or `ipc-token-<port>` |

## Names

The project was first called rty: code keeps that prefix (`rty::`, `RTY_`, the plugin magic `RTYPLUG`), and only
what users see says R-TP0 (`r-tp0.exe`, the folders above). Includes start at `core/src`:
`#include "rty/core/logging.h"`.
