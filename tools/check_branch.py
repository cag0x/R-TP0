#!/usr/bin/env python3
"""Checks a branch name: <type>/<what>, type feat, fix, docs, ci, build, refactor or test (feat/vrchat-chatbox,
fix/issue-12). main, dev and Dependabot's branches pass as they are.

Usage: check_branch.py [branch]   (default: the current branch; the git pre-push hook and CI's source job)
"""

import re
import subprocess
import sys

TYPES = ("feat", "fix", "docs", "ci", "build", "refactor", "test")
NAME = re.compile(rf"^({'|'.join(TYPES)})/[a-z0-9][a-z0-9._-]*$")


def problem(branch):
    """Returns what is wrong with a branch name, or None."""
    if branch in ("main", "dev") or branch.startswith("dependabot/") or NAME.match(branch):
        return None
    return f"branch '{branch}': name it <type>/<what> in lowercase, type one of {', '.join(TYPES)}"


if __name__ == "__main__":
    assert problem("feat/dev-tooling") is None and problem("fix/issue-1") is None and problem("dev") is None
    assert problem("dependabot/github_actions/x") is None
    assert problem("dev-tooling") and problem("feature/x") and problem("feat/") and problem("feat/Big")
    branch = (
        sys.argv[1]
        if len(sys.argv) > 1
        else subprocess.run(["git", "rev-parse", "--abbrev-ref", "HEAD"], capture_output=True, text=True).stdout.strip()
    )
    why = problem(branch)
    if why:
        print(why, file=sys.stderr)
    sys.exit(1 if why else 0)
