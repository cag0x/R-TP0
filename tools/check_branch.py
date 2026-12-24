#!/usr/bin/env python3
"""Checks a branch name: <type>/<what>, type feat, fix, docs, ci, build, refactor or test (feat/vrchat-chatbox,
fix/issue-12). main, dev and Dependabot's branches pass as they are.

Usage: check_branch.py [branch]   (CI's source job gives it; the git pre-push hook checks the branch pushed to, which
pre-commit gives in PRE_COMMIT_REMOTE_BRANCH; else the current branch)
"""

import os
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


def pushed(ref):
    """The branch a pushed ref names: "" for a tag or other ref, which has no branch name to check."""
    return ref.removeprefix("refs/heads/") if ref.startswith("refs/heads/") else ""


if __name__ == "__main__":
    assert problem("feat/dev-tooling") is None and problem("fix/issue-1") is None and problem("dev") is None
    assert problem("dependabot/github_actions/x") is None
    assert problem("dev-tooling") and problem("feature/x") and problem("feat/") and problem("feat/Big")
    assert pushed("refs/heads/fix/x") == "fix/x" and pushed("refs/tags/v1") == ""
    ref = os.environ.get("PRE_COMMIT_REMOTE_BRANCH", "")
    if len(sys.argv) > 1:
        branch = sys.argv[1]
    elif ref:  # a push: the name it gets there, not the one here (#265)
        branch = pushed(ref)
        if not branch:
            sys.exit(0)
    else:
        git = ["git", "rev-parse", "--abbrev-ref", "HEAD"]
        branch = subprocess.run(git, capture_output=True, text=True).stdout.strip()
    why = problem(branch)
    if why:
        print(why, file=sys.stderr)
    sys.exit(1 if why else 0)
