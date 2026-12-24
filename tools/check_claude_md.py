#!/usr/bin/env python3
"""Checks that CLAUDE.md doesn't go stale: every path it names exists, and every `make <target>` is a target (of the Makefile or a plugin.mk).

Paths are the `quoted` words with a slash and no placeholder in them; build/ is skipped, since it is made by building.
Usage: check_claude_md.py [repository]; exits 1 and lists what is wrong.
"""

import re
import sys
from pathlib import Path

root = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent)
text = (root / "CLAUDE.md").read_text(encoding="utf-8")
makefiles = [root / "Makefile", *root.glob("plugins/*/plugin.mk"), *root.glob("examples/*/plugin.mk")]
makefile = "\n".join(p.read_text(encoding="utf-8") for p in makefiles)  # make help lists the plugin.mk targets too
wrong = []

for word in re.findall(r"`([^`\s]+)`", text):
    if "/" not in word or re.search(r"[<>*{}$\\%]", word) or word.startswith("build/"):
        continue
    path = word.split("#")[0]
    if not (root / path).exists() and not (root / "core/src" / path).exists():  # includes start at core/src
        wrong.append(f"no such path: {word}")

code = " ".join(re.findall(r"```.*?```|`[^`]+`", text, re.DOTALL))
for target in set(re.findall(r"\bmake ([a-z][\w-]*)", code)):
    if not re.search(rf"^(## )?{re.escape(target)}[ :].*", makefile, re.MULTILINE):
        wrong.append(f"no such make target: {target}")

print("\n".join(wrong) or "CLAUDE.md: every path and make target exists")
sys.exit(1 if wrong else 0)
