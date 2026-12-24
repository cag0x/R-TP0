# R-TP0 {#mainpage}

R-TP0 is a live subtitle translator for Windows. It listens to an audio device, finds speech by its loudness (a CFAR
detector) or with a voice model, transcribes and translates it with Whisper on the GPU, and shows the result as an
always-on-top subtitle. Speech engines, outputs, speech detectors and noise filters are plugin DLLs.

This is the developer documentation: guides first, then the API reference, where every class, function and member is
documented.

<h2>Guides</h2>

- @ref getting_started "Getting started": set up the build, run the app, the tests and the checks.
- @ref writing_a_plugin "Writing a plugin": the hello-world example plugin, built and run step by step.
- @ref plugin_reference "Plugin reference": what a plugin exports, what the app checks, and the rules of each call.
- @ref architecture "Architecture": the modules, the path from sound to subtitle, the threads, where data lives.
- @ref texts "Texts": where the words on screen come from, how to add one, values and plurals.
- @ref testing "Testing": unit, app and build tests, where each goes, and what CI runs.
- @ref ipc "IPC": every command for driving the app, and how to add one.
- @ref debugging "Debugging": the log, saved clips, the detector's trace viewer, crash dumps.
- @ref releasing "Releasing": from a merge into main to a published release.

<h2>API reference</h2>

- [Topics](topics.html): the API sorted by what it does (core library, plugin API, host, app, bench, plugins).
- [Namespaces](namespaces.html) and [classes](annotated.html).
- [Files](files.html): the sources, as they are laid out in the repository.
- [whisper.cpp](whisper/index.html): the part of whisper.cpp's and ggml's API the whisper plugin calls, with
  whisper.cpp's own comments; whisper_* and ggml_* names in ours link there.

For using the app rather than changing it, see the README on GitHub. Contributing: @ref md_CONTRIBUTING.
