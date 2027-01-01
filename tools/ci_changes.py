#!/usr/bin/env python3
"""Which CI jobs a pull request needs, from its changed files (#358): one path a line on stdin, GitHub outputs out.

- build: false when only docs changed (docs/, Markdown files, the README's pictures, the PR and issue templates).
- app: false when only docs or plugins changed; the app tests run for everything else.
- plugins: the plugins whose tests run, as JSON: every plugin with tests ("all"), or only those changed.
Any other path counts as code and runs everything: when unsure, run it.

Usage: git diff --name-only <base>...<head> | ci_changes.py   (CI's changes job; prints key=value lines)
       ci_changes.py --self-test
"""

import fnmatch
import json
import sys

DOCS = ("docs/*", "*.md", "assets/readme/*", ".github/ISSUE_TEMPLATE/*")


def needs(paths):
    """Returns (build, app, plugins): plugins is "all" or the sorted names of the plugins that changed."""
    paths = [p for p in paths if p]
    code = [p for p in paths if not any(fnmatch.fnmatch(p, d) for d in DOCS)]
    if not code:
        return False, False, []
    plugins = {p.split("/")[1] for p in code if p.startswith("plugins/") and p.count("/") >= 2}
    if all(p.startswith("plugins/") and p.count("/") >= 2 for p in code):
        return True, False, sorted(plugins)
    return True, True, "all"


def self_test():
    assert needs([]) == (False, False, [])
    assert needs(["README.md", "docs/pages/ipc.md", "assets/readme/home-dark.png", "CLAUDE.md"]) == (False, False, [])
    assert needs([".github/pull_request_template.md", "docs/Doxyfile"]) == (False, False, [])
    assert needs(["plugins/whisper/whisper.cpp"]) == (True, False, ["whisper"])  # a submodule bump
    assert needs(["plugins/silero/silero.cpp", "plugins/whisper/README.md", "plugins/transcriber/t.cpp"]) == (
        True,
        False,
        ["silero", "transcriber"],
    )
    assert needs(["plugins/whisper/x.cpp", "core/src/rty/plugins/plugin_api.h"]) == (True, True, "all")
    assert needs(["docs/pages/ipc.md", ".github/workflows/ci.yml"]) == (True, True, "all")
    assert needs(["CMakeLists.txt"]) == (True, True, "all")
    assert needs(["some/new/place.txt"]) == (True, True, "all")  # unknown counts as code
    assert needs(["plugins/README"]) == (True, True, "all")  # not inside one plugin
    print("ci_changes: self-test passed")


def main():
    if sys.argv[1:] == ["--self-test"]:
        self_test()
        return
    build, app, plugins = needs(sys.stdin.read().splitlines())
    print(f"build={str(build).lower()}")
    print(f"app={str(app).lower()}")
    print(f"plugins={json.dumps(plugins)}")


if __name__ == "__main__":
    main()
