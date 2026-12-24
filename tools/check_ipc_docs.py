#!/usr/bin/env python3
"""Every IPC command the app registers has a row in docs/pages/ipc.md (#281).

check_ipc_docs.py <repository>: exit 0 if each command name registered in core/src/rty/app is the first word of a
`code` item in the first cell of one of ipc.md's table rows, else 1 with the names that have none.

A command is found by how every module registers one: `{"<name>", "<name> ...usage...", ...}`, a Command whose usage
starts with its name (rty::app::commands::Dispatcher::add()).
"""

import glob
import os
import re
import sys

COMMAND = re.compile(r'\{\s*"([a-z][a-z0-9-]*)",\s*"\1\b')
FIRST_CELL = re.compile(r"^\|((?:[^|\\]|\\.)*)\|", re.MULTILINE)  # `\|` inside a cell is part of it
CODE = re.compile(r"`([a-z][a-z0-9-]*)")


def registered(root):
    """The names of the commands the app's sources register."""
    names = set()
    for path in glob.glob(os.path.join(root, "core", "src", "rty", "app", "*.cpp")):
        with open(path, encoding="utf-8") as f:
            names.update(COMMAND.findall(f.read()))
    return names


def documented(text):
    """The commands ipc.md's tables have a row for: the first word of each `code` item in a row's first cell."""
    return {name for cell in FIRST_CELL.findall(text) for name in CODE.findall(cell)}


def self_test():
    assert COMMAND.findall('add({"ping", "ping", Stage::Window, ...}); add({"set", "set <key> <value>", ...});') == [
        "ping",
        "set",
    ]
    assert COMMAND.findall('{"text", "Prefix", Field::Type::Text}') == []  # a field, not a command
    rows = "| `get <key>`, `set <key> <value>` | a \\| b `nope` |\n| `ping` | `ok pong` |\n"
    assert documented(rows) == {"get", "set", "ping"}, documented(rows)


def main():
    self_test()
    root = sys.argv[1] if len(sys.argv) > 1 else "."
    names = registered(root)
    if not names:
        print("no registered commands found: has the way commands are registered changed?")
        return 1
    with open(os.path.join(root, "docs", "pages", "ipc.md"), encoding="utf-8") as f:
        missing = sorted(names - documented(f.read()))
    if missing:
        print("commands without a row in docs/pages/ipc.md: " + ", ".join(missing))
        return 1
    print(f"all {len(names)} registered commands have a row in docs/pages/ipc.md")
    return 0


if __name__ == "__main__":
    sys.exit(main())
