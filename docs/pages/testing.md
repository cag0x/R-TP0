# Testing {#testing}

Every feature can be checked without a person: unit tests for the code, app tests that start R-TP0 and drive it over
@ref ipc "IPC", and build tests. All of them run through ctest; only the developer setup's check
(`tests/dev_setup.sh`, below) runs on its own.

## Running them

```sh
ctest --test-dir build -L unit            # headless unit tests
ctest --test-dir build -L app             # start the app and drive it; close your own copy first
ctest --test-dir build -L gpu             # need a GPU and models (models/ggml-small-q5_1.bin; any models/*.gguf)
ctest --test-dir build -L device          # app tests that need a real audio device (an output to record)
ctest --test-dir build -L build           # build something, like the example plugin on its own; Python self-tests
ctest --test-dir build                    # all of them
ctest --test-dir build -R cfar            # by name: each test case is its own ctest test, <file>.<function>
```

`make sanitize` builds the unit tests that need no Windows (the detector, clips, glue, graphs, colors...) natively
with clang's AddressSanitizer and UBSan into `build/sanitize` and runs them: memory errors and undefined behavior
stop a test there. Its list is `SAN_TESTS` in the Makefile; `bootstrap.sh --dev` installs clang.

The `app` tests run one at a time: the app is single-instance, so they fail if your own copy runs. Each starts its
own app with a settings folder in `build/tmp/app-<name>`, never your real settings, and with `--debug` (the debug window's Log
page). `--dpi 144` checks the layout at 150 % on a 100 % screen and `--compat win10` the Windows 10 fonts and frame (see @ref ipc "IPC", developer flags).

To run the app beside another copy (your own, or a screenshot run), start it with `--ipc-port <n>` and its own
`--settings-dir`: it then has no global shortcuts, makes no sound and keeps its own token and log (see @ref ipc "IPC",
several copies). The app tests use the default port unless `RTY_IPC_PORT` is set: then every app test and
`crash.sh` start the app on that port (and read its `run-<port>.log`), so several test runs can go at once, each on
its own port; the second-copy test uses that port + 100.

An app that hangs fails its test: a command without a reply for 2 minutes, or a test that takes 5. The test ends the
app and keeps its log and a dump of its threads as `build/tmp/hang-<test>.log` and `.dmp`, which CI uploads;
`tools/readdump.py <dump> <build>` names where each thread was, with the build it came from: for CI's, the dump is
in the run's `app-tests-output` artifact and the build in its `app-tests` artifact.

## Where tests go

| Folder | What | Built into |
|---|---|---|
| `core/tests/` | the core's unit tests, its app tests (`app/`, a file per area, and `test_app_*.cpp`), `crash.sh`, and the loader's fixture plugins (`plugins/`: an echo engine and output, three copies of the engine stamped wrong for the loader to refuse (`bad-magic`, `bad-abi`, `bad-compiler`), a DLL without the plugin export, a text file named `.dll`, and copies of two examples, built into `build/test-plugins`) | `build/tests` |
| `plugins/<name>/tests/` | one plugin's own tests, without the app | `build/plugins/<name>/tests` |
| `tests/` | only what needs several modules: the core with a plugin, the whole repository (`test_whisper`, `test_text_model`, `test_vrchat_osc`, the example plugins in `test_examples`, `bench.sh`, `results_client.py`, `dev_setup.sh`, `build_plugin`) | `build/cross-tests` |

## Writing a unit test

Tests use [Unity](https://github.com/ThrowTheSwitch/Unity). A test file `test_<name>.cpp` has `test_*` functions
and ends with `RTY_TESTS(...)`:

```cpp
#include "rty_test.h"

static void test_empty_is_silence() { TEST_ASSERT_TRUE(is_silence({})); }
static void test_loud_is_not() { TEST_ASSERT_FALSE(is_silence({0.5f})); }

RTY_TESTS(RUN_TEST(test_empty_is_silence); RUN_TEST(test_loud_is_not);)
```

and is registered in its folder's `CMakeLists.txt`:

```cmake
rty_unit_test(silence)                          # test_silence.cpp, labelled unit
rty_unit_test(app ws2_32 LABELS app)            # with libraries, and labels other than unit
rty_unit_test(app ws2_32 LABELS app DEVICE test_capture_loopback)  # these functions also get the label device
```

`rty_unit_test()` (`cmake/RtyTest.cmake`) builds `test_<name>.cpp`, or every `.cpp` in the folder `<name>/` if there
is one (as `core/tests/app/`), and makes each `RUN_TEST`, and each app test, a ctest test named `<name>.<function>`.
Unity's `-n` matches substrings, so no function name may contain another's: the build stops if one does. New tests
show up on the next build.

## App tests

`core/tests/app_test.h` starts the real app and talks to it: `start_app()`, then `send("command")` and checks on the
reply; the app is quit after each test, even after a failed check. A test registers itself where it is written, so
there is no list to add it to and no `main()` to write. The app's own tests are in `core/tests/app/`, one file per area
(`subtitle.cpp`, `pages.cpp`, `dropdowns.cpp`...). Put a new one beside the test it is closest to, not simply at the end
of the file: two pull requests that add at the same spot still conflict. A new file there is found by the next build.

```cpp
RTY_APP_TEST(test_text_shows) {
    start_app("text-shows");
    EXPECT("ok", "text Hello");
    EXPECT_HAS("text=Hello", "state");
}
```

A new feature gets an IPC command and an app test that uses it, as those do for the subtitle, the settings window and
the plugins. `test_app_download.cpp` drives model downloads: `http_server.h` serves the echo engine's catalog model from
inside the test (slowed down, with byte ranges, with one byte changed, or as another version of the file), and the app
gets it through `--catalog-url` into its own `--models-dir`.

## What CI runs

Every push to `dev` or `main` and every pull request runs the git hooks (`pre-commit run --all-files`, with
`make docs-check`); a pull request also has its branch name and its title and commit subjects checked
(`tools/check_branch.py`, `tools/check_commit_msg.py`), and one into `main` must come from `dev`.

CI builds once on Debian, runs the `build` tests, then on Windows runs the headless tests: the core's and each plugin's
(one job per plugin with tests), the tests labelled `unit`; each test folder's build lists their programs in
`ci-tests.txt`, which `tools/run_tests.sh <folder>` runs. An empty list fails, so that a job never passes without a
test. The cross-module tests all start the app, so they run with the app tests. The `app-tests` job starts the app on
the runner's desktop and runs every app test that needs neither a GPU (`gpu`) nor a real audio device (`device`;
the runners have none), one at a time: `ci-app-tests.txt` lists them as `<program> -n <test>`, and
`tools/run_tests.sh <folder> ci-app-tests.txt` runs them. A plugin's app tests are built into `build/tests`, next to
the core's, since they find `r-tp0.exe` in their folder's parent. `crash.sh` (it reads the dump with the Linux
toolchain), the `gpu` and the `device` tests run on developers' machines. So locally, run only the tests your change
touches (`ctest -R <name>`); CI runs the rest. The Debian jobs compile through ccache, cached between runs, and a newer push
cancels the older run: to a pull request, its run; to dev or main, that branch's (a release run is never cancelled).

A pull request runs only the jobs its changed files need (`tools/ci_changes.py`, the `changes` job): one that changes
only docs (`docs/`, Markdown files, the README's pictures, the PR and issue templates) builds and tests nothing beyond
the hooks and the doc checks (`check_claude_md.py`, `check_ipc_docs.py`); one that changes only plugins builds, runs
the core's tests and those plugins' tests, and skips the app tests. Any other file runs everything. A skipped job
counts as passed in `tests`, the check the branch rules require. Pushes to `dev` and `main`, and releases, run
everything.

## The developer setup

`tests/dev_setup.sh [build-dir]` checks every make target and what each clean removes and keeps, with a full build
of its own in `build/tmp/dev-setup` (slow), and ends with `make distclean` there. Run it when you change the Makefile,
`bootstrap.sh` or a `plugin.mk`; CI runs it in a fresh checkout on every push and pull request, beside the build.

## Accuracy and speed

Tests say whether something works; how well the speech pipeline works is measured with `r-tp0-bench` and
`tools/baseline/`: `fetch.sh` downloads public test sets (or only those named: `fetch.sh librispeech fleurs-tr
fleurs-en`), `prepare.py` (with `build/venv/bin/python`) makes them ready,
`run.sh <model> [<label>] [-- <r-tp0-bench options>]` runs them into `build/tmp/baseline/results/<label>/` and prints word error rate and delay per set, and the
jank metrics (`jank.py`, from the subtitle's timeline): words changed while shown per minute, how long a replaced word
was on screen, and each word's lag from being spoken to taking its final form. Run it before and after a change to the
detector or an engine, and put the numbers in the pull request. `ctest -R jank` runs `jank.py`'s self-test. On the
LibriSpeech sets the score also has the detector's share: seconds of speech inside its clips (measured against the
clean copy of each file) and seconds of clips with no speech (false alarms). Every score comes with a 95% confidence
interval from resampling the set's utterances (`stats.py`, bootstrap, `ctest -R baseline_stats` runs its self-test),
and a second table spreads the WER over the utterances (mean, sd, median, p90). To say whether a change helps, compare
the two runs on the same utterances:
`build/venv/bin/python -I tools/baseline/score.py --compare <results A> <results B>` prints B minus A (WER, BLEU and chrF where there are translations, and the median delay) with a paired interval;
put that table in the pull request. Every set is split once into a tuning part and a held-out test part (`split.py`:
30% test, by a hash of each file's id, so a file and its noise copies are always in the same part;
`ctest -R baseline_split`). Tune on `PART=tune run.sh <model>` (with `SAMPLE=<n> SEED=<s>`, a fresh random n files of
each set per run, so no setting fits the same few), and accept a change on `PART=test`, whose numbers go in the pull
request. `SETS=<dir> run.sh` runs other copies of the sets, and `ENGINE_SETS=<dir>` gives the engine those while the
detector hears `SETS`. `tools/baseline/denoise/` tries noise-reduction networks in front of the detector (issue #51):
`fetch.sh` gets them, `denoise.py <name>` writes a denoised copy of the sets, `matrix.sh <model>` runs every
combination and `summary.py <model>` prints the tables. Results and what they mean go in `tools/baseline/RESULTS.md`.

The TTS set (`tts_baseline`, which `prepare.py` makes) speaks `tools/baseline/tts_script.tsv` with Windows' own
voices: two speakers, an exact transcript, nothing to download. `interrogate.py <model>` plays it to the running app through the speakers, one
exchange at a time, and keeps a running score of what the app heard; below the minimum (`--min`, 80%) the test fails.
