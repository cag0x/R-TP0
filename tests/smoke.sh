#!/usr/bin/env bash
# Starts the app, drives it over IPC, checks the replies, quits it.
set -u
exe="$1"
fail=0
log="$(wslpath "$(cd /mnt/c && cmd.exe /c 'echo %LOCALAPPDATA%' | tr -d '\r')")/rty-translate/run.log"
send() { "$exe" --send "$@" | tr -d '\r'; }
expect() {  # expect <reply prefix> <command...>
    local want="$1"; shift
    local got; got="$(send "$@")"
    if [[ "$got" == "$want"* ]]; then echo "pass: $* -> $got"; else echo "FAIL: $* -> '$got' (want '$want...')"; fail=1; fi
}

expect "err no running instance" ping

"$exe" & pid=$!
for _ in $(seq 50); do [[ "$(send ping)" == "ok pong" ]] && break; sleep 0.1; done

expect "ok pong"                         ping
expect "ok visible=1 topmost=1"          state
expect "ok"                              text "héllo wörld, 你好"
expect "ok"                              state   # prints the rect for the log
[[ "$(send state)" == *"text=héllo wörld, 你好" ]] && echo "pass: UTF-8 text round-trips" || { echo "FAIL: text round-trip"; fail=1; }
expect "ok console=visible"              console
expect "ok console=hidden"               console
expect "err unknown command: bogus"      bogus
expect "ok log-level=info"               log-level
expect "ok log-level=debug"              log-level debug
expect "err unknown log level: loud"     log-level loud
expect "ok log-level=debug"              log-level
expect "ok verbosity=3"                  verbosity
expect "ok verbosity=2"                  verbosity 2
expect "err verbosity must be 0-3"       verbosity 9
expect "ok verbosity=3"                  verbosity 3
"$exe" ; [[ $? == 3 ]] && echo "pass: second instance exits 3" || { echo "FAIL: second instance"; fail=1; }
check_log() {  # check_log <description> <grep -E pattern>
    grep -qE "$2" "$log" && echo "pass: run.log $1" || { echo "FAIL: run.log $1 (pattern: $2)"; fail=1; }
}
check_log "kept by the second instance"  'info  \[App\] main\.cpp:[0-9]+  started'
check_log "has nested tags"              'debug \[Ipc\]\[App\] ipc\.cpp:[0-9]+  log-level  ->  ok log-level=debug'
check_log "honours verbosity 2"          '^[0-9:.]+ debug \[Ipc\]\[App\] verbosity 2  ->  ok verbosity=2'
expect "ok"                              quit

wait "$pid"; echo "app exit code: $?"
exit $fail
