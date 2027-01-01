# Releasing {#releasing}

A release is a merge of `dev` into `main`. GitHub Actions does the rest and leaves a draft for a maintainer to
publish.

## Branches

`main` is the stable branch: it only changes when `dev` is released. `dev` is the next version: pull requests from
forks go there. Both are protected by rulesets: changes come only through a pull request with passing checks and
signed commits; no force-push, no deleting.

## Making a release

1. On `dev`, the version in `CMakeLists.txt` (`project(r-tp0 VERSION x.y.z ...)`) is the one to release; bump it in
   a pull request if the last release already used it. A version that is already released stops the release.
2. Open a pull request from `dev` into `main` and merge it once CI passes.
3. `.github/workflows/release.yml` runs on the push to `main`: it builds from scratch (no cache) in Debian, packages,
   runs the build tests (`ctest -L build`) there, then the core's, the plugins' and the app tests on Windows as CI
   does. If they pass, it drafts a GitHub release "R-TP0 <version>", tagged `release/v<version>`, with notes that
   GitHub writes from the merged pull requests, sorted by their release labels (`.github/release.yml`: New, Fixed,
   Docs and tests; `internal` is left out, a pull request without a label lands under Other) and with each title's
   scopes cut off, and:
   - `r-tp0-<version>-setup.exe`, the installer (NSIS, `installer/r-tp0.nsi`): per user, into
     `%LOCALAPPDATA%\Programs\R-TP0`, with a Start-menu entry and an uninstaller; no admin rights;
   - `r-tp0-<version>-win64.zip`: the app, `r-tp0-bench`, the shipped plugins, the Python scripts for results over IPC
     in `scripts/` (@ref ipc "IPC"), `LICENSE`, the README and `THIRD_PARTY_NOTICES.txt`; the installer holds the
     same files;
   - `r-tp0-<version>-win64-symbols.zip`: the unstripped binaries (the app, `r-tp0-bench` and every shipped plugin),
     for reading users' crash dumps (see @ref debugging "Debugging").
4. A maintainer checks the draft (install it, run it) and publishes it.
5. Publishing it runs `.github/workflows/docs.yml`: it builds this documentation from the release's tag
   (`make docs-build`) and puts it on the `doc-deploy` branch at `v<version>/docs/`, which GitHub Pages serves at
   https://cag0x.github.io/R-TP0/ (the root opens the newest version). Its `versions.json` lists every published
   version, newest first: the versions menu at the bottom of the sidebar reads it, and an older version's pages say
   which one is newest. `doc-deploy` holds only the site. It is built in Debian with Doxygen 1.9.8 and
   doxygen-awesome-css 2.3.4, as `bootstrap.sh` installs them: the look is made for those, and the Makefile warns
   about another Doxygen (CI refuses one).

## Issues fixed in a release

GitHub closes the issues a pull request names (`Closes #<n>`) only on a merge into `main`, so for pull requests
into `dev` the workflows do it:

- `.github/workflows/issues.yml`: when a pull request into `dev` merges, each issue its description names on a line
  that starts with `Closes`, `Fixes` or `Resolves #<n>`, as the template's `Closes #` line, gets the
  `awaiting release` label and a comment, and stays open. "Part of #<n>" leaves the issue alone.
- `release.yml`: after drafting the release, it closes every open `awaiting release` issue with a comment naming
  `release/v<version>` and removes the label.

Models are never part of a release: users download them from the app.

## Building the packages yourself

```sh
cmake --build build --target package       # build/r-tp0-<version>-win64.zip
cmake --build build --target installer     # build/r-tp0-<version>-setup.exe
```

`THIRD_PARTY_NOTICES.txt` is built from the licenses of every library in the binaries (`cmake/Package.cmake`). A new
dependency adds its notice there, its line in `bootstrap.sh` and in the README.

The app icon is made from the logo in `assets/logo/` when building (`cmake/Icon.cmake`, with `rsvg-convert` from
librsvg, a build tool only), and so are the installer's welcome and header images (`cmake/Package.cmake`, also with
Pillow). Without `makensis` there is no `installer` target. The app, `r-tp0-bench` and the installer carry their
version from `CMakeLists.txt` (Properties › Details); the plugins don't.

The shipped plugins are those whose `rty_add_plugin()` says `SHIPPED` (`cmake/RtyPlugin.cmake`): the zip, the
installer and the symbols take them from there. A new shipped plugin says `SHIPPED` and is added in
`plugins/CMakeLists.txt`. The whisper engine and the voice model (`silero`, built on whisper.cpp) are shipped only
when they are built (`RTY_WHISPER`, on by default). `rty-llama.dll`, which
`r-tp0-bench --text-model` loads, isn't shipped: build it to use that option.
