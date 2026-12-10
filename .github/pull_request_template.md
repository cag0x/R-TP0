<!-- Pull requests go into `dev`. The title starts with a scope, like the commits: `core::plugin: ...`. -->

Closes #

## What and why

## Commits

<!-- One line per commit: its scopes and what it does. -->
1.

## How to test

<!-- The steps a reviewer runs to see it work: commands (ctest -R ..., r-tp0.exe --send ..., a bench run), and for
     anything that needs a person, what to do and what to see. -->

## Test results

<!-- What you ran and what came out, with numbers. Update it when you push new commits. -->
- **Automated:** `ctest --test-dir build -L unit`: N/N pass; `-L app` (if the app changed): N/N; hooks and
  `make docs-check` pass
- **External:** tests outside the suite (in VRChat, with a real device, r-tp0-bench WER/latency before and after,
  with the set and model), or "none"
- **Not tested:** what wasn't, and why
