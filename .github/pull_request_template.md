<!-- Pull requests go into `dev`. The title starts with a scope, like the commits: `core::plugin: ...`. -->
<!-- Give it one release label: enhancement, bug, documentation, tests or internal (left out of the release notes).
     The release notes list it under that heading, with the title after its scopes, so write the title for users.
     One that should run CI but not merge yet also gets `do not merge`. Can't set labels? Name it here. -->

Closes #

**Depends on:** none <!-- or the PRs that must merge first, and why: `#33: uses its make docs-check`. A PR that
needs another's code is based on that PR's branch and stays a draft until it merges. -->

## What and why

## Commits

<!-- One line per commit: its scopes and what it does. -->
1.

## How to test

<!-- The steps a reviewer runs to see it work: commands (ctest -R ..., r-tp0.exe --send ..., a bench run), and for
     anything that needs a person, what to do and what to see. -->

## Test results

<!-- What you ran and what came out, with numbers. Update it when you push new commits. -->
- **Automated:** the tests the change touches (`ctest --test-dir build -R <name>`): N/N pass, and which; `-L gpu` or
  `-L device` if the change touches what they test (CI can't run them); hooks and `make docs-check` pass
- **External:** tests outside the suite (in VRChat, with a real device, r-tp0-bench WER/latency before and after,
  with the set and model), or "none"
- **Not tested:** what wasn't, and why
