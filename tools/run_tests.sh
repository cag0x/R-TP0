#!/usr/bin/env bash
# Runs the tests a test folder's build lists (rty_unit_test writes the lists from the tests' labels): ci-tests.txt, the
# headless test programs, or ci-app-tests.txt, the app tests without a GPU or device, one "<program> -n <test>" a line.
# CI's Windows test jobs use it for the core, each plugin, the cross-module tests and the app tests.
# Usage: tools/run_tests.sh <folder with the list and the test programs> [list, default ci-tests.txt]
set -u
dir="${1:?usage: tools/run_tests.sh <folder> [list]}"
list="${2:-ci-tests.txt}"
[[ -f "$dir/$list" ]] || { echo "no $list in $dir"; exit 1; }
fail=0 ran=0
while read -r t args; do
    [[ -n "$t" ]] || continue
    echo "== $t $args"
    # shellcheck disable=SC2086  # args: the test's own options, split on purpose
    "$dir/$t" $args </dev/null || fail=1
    ran=$((ran + 1))
done <"$dir/$list"
# An empty list tests nothing: say so and fail, or a job could pass without running a test (#211).
[[ $ran -gt 0 ]] || { echo "no tests in $dir/$list: nothing was tested"; exit 1; }
echo "$ran tests, $([[ $fail == 0 ]] && echo "all passed" || echo "some FAILED")"
exit $fail
