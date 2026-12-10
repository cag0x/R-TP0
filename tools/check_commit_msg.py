#!/usr/bin/env python3
"""Checks that a commit subject or pull request title starts with scopes: `<scope>[, <scope>...]: <what changed>`,
each scope `<name>[::<part>...]`, the names from .github/scopes.toml:

    core::plugin: Plugins can mark settings as advanced
    core::plugin, app::ipc: The IPC port lists the plugins

Usage: check_commit_msg.py <commit message file>   (the git commit-msg hook)
       check_commit_msg.py --text <subject>...     (CI: pull request titles and commit subjects)
       check_commit_msg.py --owners <title>        (prints the owners of the title's scopes, comma-separated)
"""

import re
import sys
import tomllib
from pathlib import Path

SCOPES = tomllib.loads((Path(__file__).resolve().parent.parent / ".github" / "scopes.toml").read_text("utf-8"))
SCOPE = r"[a-z][a-z0-9-]*(?:::[a-z0-9][a-z0-9_-]*)*"
SUBJECT = re.compile(rf"^({SCOPE}(?:, {SCOPE})*): \S")
# Messages git writes itself, and the autosquash markers.
EXEMPT = re.compile(r"^(Merge |Revert \"|fixup! |squash! |amend! )")


def scopes(subject):
    """The subject's scopes, or None if it has none in the right form."""
    m = SUBJECT.match(subject)
    return m.group(1).split(", ") if m else None


def problem(subject):
    """Returns what is wrong with a subject line, or None."""
    if EXEMPT.match(subject):
        return None
    found = scopes(subject)
    if found is None:
        return "needs the form `<scope>[, <scope>]: <what changed>`, e.g. `core::plugin: ...`"
    unknown = [s for s in found if s.split("::")[0] not in SCOPES]
    return f"unknown scope {', '.join(unknown)}" if unknown else None


def owners(subject):
    """The owners of every scope in the subject; each scope takes its most specific entry in scopes.toml."""
    out = []
    for scope in scopes(subject) or []:
        parts = scope.split("::")
        for n in range(len(parts), 0, -1):
            entry = SCOPES.get("::".join(parts[:n]))
            if entry:
                out += [o for o in entry.get("owners", []) if o not in out]
                break
    return out


def main(argv):
    if argv[1:2] == ["--owners"]:
        print(",".join(owners(argv[2])))
        return 0
    if argv[1:2] == ["--text"]:
        subjects = argv[2:]
    else:
        with open(argv[1], encoding="utf-8") as f:
            lines = [line for line in f.read().splitlines() if not line.startswith("#")]
        subjects = lines[:1]
    bad = [(s, p) for s in subjects if (p := problem(s))]
    for subject, why in bad:
        print(f"bad subject: {subject!r}: {why}", file=sys.stderr)
    if bad:
        print("scopes (.github/scopes.toml):", file=sys.stderr)
        for name, entry in SCOPES.items():
            print(f"  {name:10} {entry.get('about', '')}", file=sys.stderr)
    return 1 if bad else 0


if __name__ == "__main__":
    assert problem("core::plugin: Advanced settings") is None
    assert problem("plugin::whisper, app::ipc: Catalog") is None
    assert problem("ci: Lint job") is None
    assert problem("Merge pull request #3 from x/y") is None
    assert problem("Add a thing") and problem("core:plugin: x") and problem("nope: x") and problem("core::plugin:x")
    assert problem("core,app: x") and problem("core, nope: x")
    assert owners("core::plugin, ci: x") == ["cag0x"] and owners("no scope") == []
    sys.exit(main(sys.argv))
