# Contributing to R-TP0

Thanks for helping. Bug reports, ideas and pull requests are all welcome.

## Reporting

- **Bugs and ideas:** open an issue. For a bug, **Report a problem** in the app (About and help, or the tray menu)
  fills the bug form for you. Say what you did, what you expected and what happened. Don't attach `run.log` or
  `crash.dmp` unless a developer asks: they can contain device names and folder paths.
- **Security problems:** please don't open an issue; see [SECURITY.md](SECURITY.md).

## Changing the code

1. Set up the build as in the README (`./bootstrap.sh --install`, then `make build`; `make help` lists the rest).
   This also installs the git hooks that check each commit and push, the same checks CI runs. They only
   report; `make format` fixes the formatting they complain about in your branch's files.
   `./bootstrap.sh --dev` adds the developer tools: clangd (go-to-definition and references through `.clangd`),
   clang for `make sanitize`, clang-tidy, cppcheck, ripgrep, universal-ctags and jq. A new git worktree needs
   `make setup` (submodules, `build/venv`, the build's configuration).
2. Fork the repository on GitHub and work in your fork, on a branch from `dev`, not `main`: `main` is the stable
   branch and only changes when `dev` is released. Branches can't be pushed to the main repository itself.
   Name the branch `<type>/<what>`, type `feat`, `fix`, `docs`, `ci`, `build`, `refactor` or `test`:
   `feat/vrchat-chatbox`, `fix/issue-12`. CI checks the name.
3. Keep each commit small and about one thing, with a message that says what changed and why. The subject, and the
   pull request's title, start with one or more scopes: `core::plugin: Plugins can mark settings as advanced`,
   `core::plugin, app::ipc: ...`. The scopes are in `.github/scopes.toml`; a git hook (on each commit message) and
   CI check them.
4. Run the tests your change touches: `ctest --test-dir build -R <name>` (see the testing guide), and the `gpu` or
   `device` ones if you changed what they test, since CI can't run those; CI runs every other test, the app tests
   included. If you changed the Makefile, `bootstrap.sh` or a `plugin.mk`, also `tests/dev_setup.sh`.
   Put a test next to the code it tests: `core/tests/` for the core, the plugin's folder for a plugin, and the
   top-level `tests/` only for tests that need the core and a plugin, or several plugins, together.
5. Open a pull request from your fork into `dev` and fill in its template: `Closes #<issue>`, **depends on** (the pull
   requests that must merge first, or none; one that needs another's code is based on that one's branch and stays a
   draft until it merges), what and why, one line per commit, **how to test** it (the steps a reviewer runs), and the
   **test results**: what you ran with its numbers, tests done outside the suite (in VRChat, with a real device,
   benchmarks), and what you didn't test. CI checks the format, builds, and runs the core's, each plugin's, the
   cross-module and the app tests on Windows; it has to pass. When it merges, the issue gets the `awaiting release` label; it closes
   when `dev` is released.
6. Give the pull request one release label: `enhancement` (something new), `bug` (a fix), `documentation`, `tests`
   or `internal` (refactoring, tools, CI, the build: left out of the release notes). The release notes list each pull
   request under its label, with its title after the scopes, so write the title as a user would want to read it. One
   that should run CI but not merge yet also gets `do not merge`; take it off when it is meant to merge. If you can't
   set labels on the repository, name the label in the description and a maintainer adds it.

The developer guides (building, writing a plugin, testing, IPC, debugging, releasing) and the API reference are in
the documentation: `make docs` builds it and serves it at http://localhost:8000.

The hooks show what is wrong and never edit your files. On each commit: formatting with clang-format (C and C++) and
ruff (Python); trailing spaces, line endings and the last line; merge-conflict markers, large files, YAML and
scripts' shebangs; a plugin's `plugin.mk` against the convention; new texts the user sees have an entry in
`core/lang/en.ini` (the texts guide); and that the documentation builds without a warning (`make docs-check`: every
symbol in a header documented). Commits straight to `main` are refused. On each commit message: its scopes. On each
push: the branch's name.
`make format` applies the fixes to the files your branch changed (since `origin/dev`, committed or not, and new ones);
`make format-all` to every file. To check everything by hand: `build/venv/bin/pre-commit run --all-files`.

## Rules of the project

- Prefer the operating system's APIs and established libraries to hand-written code.
- New dependencies must have a permissive license (MIT, BSD, Apache-2.0, zlib or similar); add them to
  `bootstrap.sh`, the README and the license notices in `cmake/Package.cmake`.
- Never commit binaries, models, recordings or test data; scripts download them.
- Plugins talk to the app only through `core/src/rty/plugins/plugin_api.h`. A plugin's own make rules go in its
  `plugin.mk` and follow the convention at the top of the root Makefile (checked by `tools/check_plugin_mk.py`).

By contributing, you agree that your contribution is licensed under the project's [MIT license](LICENSE).
