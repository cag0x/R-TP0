#!/usr/bin/env python3
"""Checks a plugin's make rules against the plugin.mk convention (the root Makefile includes them):

- They live in <plugin folder>/plugin.mk; a plugin ships no Makefile of its own.
- Every target is <folder>-<what> (e.g. whisper-models); .PHONY may only list such targets.
- Every variable it sets is <FOLDER>_<NAME>, the folder in capitals with - as _ (e.g. ECHO_OUTPUT_OUT).
- Every target has a `## <target>: <what it does>` line right above it (`make help` lists them).
- Only rules, variables, comments, recipes and conditionals: no include, export, override or vpath.

Usage: check_plugin_mk.py <file>...   (the pre-commit hook passes plugin folders' make files)
"""

import re
import sys
from pathlib import Path

ASSIGN = re.compile(r"^([A-Za-z0-9_.-]+)\s*(?:::=|:=|\?=|\+=|!=|=)")
RULE = re.compile(r"^([^:#=\s][^:=]*?)\s*::?(?!=)")
CONDITIONAL = re.compile(r"^(ifeq|ifneq|ifdef|ifndef|else|endif)\b")
FORBIDDEN = re.compile(r"^-?(include|sinclude|export|unexport|override|vpath|define|undefine)\b")


def problems(path, text):
    """Returns the convention problems in one make file, as `path:line: problem` strings."""
    path = Path(path)
    folder = path.parent.name
    var_prefix = re.sub(r"[^A-Za-z0-9]", "_", folder).upper() + "_"
    out = []
    if path.name != "plugin.mk":
        return [f"{path}: a plugin's make rules go in {path.parent}/plugin.mk, not {path.name}"]
    prev, continued = "", False
    for n, line in enumerate(text.splitlines(), 1):
        where = f"{path}:{n}"
        if continued or line.startswith("\t") or not line.strip() or line.lstrip().startswith("#"):
            pass
        elif FORBIDDEN.match(line):
            out.append(f"{where}: `{line.split()[0]}` is not allowed in a plugin.mk")
        elif CONDITIONAL.match(line):
            pass
        elif m := ASSIGN.match(line):
            if not m.group(1).startswith(var_prefix):
                out.append(f"{where}: variable {m.group(1)} must start with {var_prefix}")
        elif m := RULE.match(line):
            targets = m.group(1).split()
            if targets == [".PHONY"]:
                targets = line.split(":", 1)[1].split()
            else:
                desc = re.match(r"^## (\S+)", prev)
                if not desc or desc.group(1).rstrip(":") not in targets:
                    out.append(f"{where}: target {targets[0]} needs a `## {targets[0]}: <what it does>` line above it")
            out += [
                f"{where}: target {t} must be named {folder}-<what>" for t in targets if not t.startswith(folder + "-")
            ]
        else:
            out.append(f"{where}: not a rule, variable, comment or conditional: {line.strip()}")
        continued = line.endswith("\\")
        if line.strip():
            prev = line
    return out


def main(argv):
    found = [p for f in argv[1:] for p in problems(f, Path(f).read_text(encoding="utf-8"))]
    for p in found:
        print(p, file=sys.stderr)
    if found:
        print("see the plugin.mk convention at the top of the root Makefile", file=sys.stderr)
    return 1 if found else 0


if __name__ == "__main__":
    good = "X_Y_OUT ?= a\n\n## x_y-check: checks\nx_y-check: dep\n\techo $(X_Y_OUT)\n.PHONY: x_y-check\n"
    assert problems("p/x_y/plugin.mk", good) == []
    assert problems("p/x_y/Makefile", good)
    assert problems("p/x_y/plugin.mk", "BUILD = here\n")
    assert problems("p/x_y/plugin.mk", "## build: no\nbuild:\n\ttrue\n")
    assert problems("p/x_y/plugin.mk", "x_y-check:\n\ttrue\n")  # no ## line
    assert problems("p/x_y/plugin.mk", ".PHONY: clean\n")
    assert problems("p/x_y/plugin.mk", "include other.mk\n")
    assert problems("p/x_y/plugin.mk", "override X_Y_A = 1\n")
    sys.exit(main(sys.argv))
