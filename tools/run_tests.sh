#!/usr/bin/env bash
# Runs the headless test programs a test folder's build lists in ci-tests.txt (rty_unit_test writes it from the
# tests' labels). CI's Windows test jobs use it for the core, each plugin, and the cross-module tests.
# Usage: tools/run_tests.sh <folder with ci-tests.txt and the test programs>
set -u
dir="${1:?usage: tools/run_tests.sh <folder>}"
[[ -f "$dir/ci-tests.txt" ]] || { echo "no ci-tests.txt in $dir"; exit 1; }
fail=0 ran=0
while read -r t; do
    [[ -n "$t" ]] || continue
    echo "== $t"
    "$dir/$t" || fail=1
    ran=$((ran + 1))
done <"$dir/ci-tests.txt"
echo "$ran test programs, $([[ $fail == 0 ]] && echo "all passed" || echo "some FAILED")"
exit $fail
