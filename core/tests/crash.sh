#!/usr/bin/env bash
# Crashes the app on purpose (both kinds) and checks the crash handler's log, stack trace and minidump.
set -u
exe="$1"
fail=0
dir="$(wslpath "$(cd /mnt/c && cmd.exe /c 'echo %LOCALAPPDATA%' | tr -d '\r')")/R-TP0"
# RTY_IPC_PORT: run on that port (several test runs at once); the app then names its log and dump after it.
port=(); sfx=""
[[ -n "${RTY_IPC_PORT:-}" ]] && port=(--ipc-port "$RTY_IPC_PORT") && sfx="-$RTY_IPC_PORT"
send() { "$exe" "${port[@]}" --send "$@" | tr -d '\r'; }
check() { grep -qE "$2" "$dir/run$sfx.log" && echo "pass: $1" || { echo "FAIL: $1 (pattern: $2)"; fail=1; }; }

for kind in "" cpp; do
    rm -f "$dir/crash$sfx.dmp"
    "$exe" "${port[@]}" --settings-dir "$(wslpath -w "$(dirname "$exe")/tmp/crash-settings")" & pid=$!
    for ((end = SECONDS + 60; SECONDS < end;)); do [[ "$(send ping)" == "ok pong" ]] && break; sleep 0.1; done
    send crash $kind >/dev/null
    wait $pid; code=$?
    echo "crash ${kind:-av}: exit code $code"
    [[ $code -ne 0 ]] && echo "pass: exited with an error code" || { echo "FAIL: exit code 0"; fail=1; }
    if [[ -z "$kind" ]]; then check "logs the access violation" 'crashed: access violation writing 0x10'
    else check "logs the uncaught exception" 'crashed: uncaught C\+\+ exception'; fi
    check "logs stack frames" '#0 [^ ]+\+0x[0-9a-f]+'
    check "logs the dump path" 'minidump written to .*crash.*\.dmp'
    [[ "$(head -c4 "$dir/crash$sfx.dmp" 2>/dev/null)" == MDMP ]] && echo "pass: crash.dmp is a minidump" ||
        { echo "FAIL: no minidump"; fail=1; }
    trace="$("$(dirname "$0")/../../tools/symbolize.sh" "$dir/run$sfx.log" "$(dirname "$exe")")"
    echo "$trace"
    grep -q 'command' <<<"$trace" && echo "pass: symbolized trace reaches the IPC command handler" ||
        { echo "FAIL: trace not symbolized"; fail=1; }
    report="$("$(dirname "$0")/../../tools/readdump.py" "$dir/crash$sfx.dmp" "$(dirname "$exe")")"
    want="$([[ -z "$kind" ]] && echo 'access violation writing 0x10' || echo 'uncaught C++ exception')"
    grep -q "crash: $want" <<<"$report" && echo "pass: readdump finds: $want" || { echo "FAIL: readdump: $want"; fail=1; }
    # The command runs from the command dispatcher (#281): the crashing frame is in main.cpp, under Dispatcher::dispatch.
    grep -q 'at core/src/rty/app/main.cpp' <<<"$report" && grep -q 'Dispatcher::dispatch' <<<"$report" &&
        echo "pass: readdump names the crashing function and the dispatcher that ran it" ||
        { echo "FAIL: readdump trace"; echo "$report"; fail=1; }
    grep -q WARNING <<<"$report" && { echo "FAIL: readdump says the build differs"; fail=1; }
done
exit $fail
