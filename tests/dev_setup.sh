#!/usr/bin/env bash
# Tests the developer setup: every make target, what it builds, and what each clean deletes and keeps.
# Usage: tests/dev_setup.sh [build-dir]   (default build/tmp/dev-setup; a full build, whisper included, so it is slow)
# It ends with make distclean on that folder. CI runs it in a fresh checkout after ./bootstrap.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
B="${1:-build/tmp/dev-setup}"
m() { make --no-print-directory BUILD="$B" "$@"; }
pass=0
ok() { echo "ok: $*"; pass=$((pass + 1)); }
fail() { echo "FAIL: $*" >&2; exit 1; }
has() { for f; do [[ -e "$B/$f" ]] || fail "$B/$f is missing"; done; }
gone() { for f; do [[ ! -e "$B/$f" ]] || fail "$B/$f is still there"; done; }
refuses() { if m "$@" >/dev/null 2>&1; then fail "make $* should fail"; fi; }

APP=(r-tp0.exe r-tp0-bench.exe librty_core.a core/src/rty/app/librty_app.a tests/test_cfar.exe test-plugins/echo-output.dll
    example-plugins/hello-world.dll)
WHISPER=(plugins/whisper-engine.dll plugins/whisper/whisper.cpp/ggml/src/ggml-base.a)

m build
has "${APP[@]}" "${WHISPER[@]}" build.ninja
ok "make build builds the app, the tests and whisper"

# bootstrap.sh ran make venv: a second run, and make setup, have nothing left to do.
m venv >/dev/null
[[ $(m venv) == *"Nothing to be done"* ]] || fail "make venv installed again with no requirements file changed"
m setup >/dev/null
ok "make venv and make setup leave a set-up checkout as it is"

# clang comes with ./bootstrap.sh --dev only, which CI leaves out.
if command -v clang++ >/dev/null; then
    m sanitize >/dev/null || fail "make sanitize failed"
    has sanitize/core/tests/test_cfar
    ok "make sanitize builds and passes the unit tests with ASan and UBSan"
else
    echo "skipped: make sanitize (no clang++; ./bootstrap.sh --dev)"
fi

mkdir -p "$B/tmp" "$B/venv" && touch "$B/tmp/keep" "$B/venv/keep"
# Plugins link against rty_core, so their DLLs relink after make clean (seconds); their own libraries must not rebuild.
stamp=$(stat -c %Y "$B/plugins/whisper/whisper.cpp/ggml/src/ggml-base.a")
m clean
gone "${APP[@]}"
has "${WHISPER[@]}" build.ninja tmp/keep
ok "make clean removes the app and the tests, keeps the plugins"

m build
has "${APP[@]}"
[[ $(stat -c %Y "$B/plugins/whisper/whisper.cpp/ggml/src/ggml-base.a") == "$stamp" ]] ||
    fail "make build after make clean rebuilt whisper.cpp"
ok "make build after make clean rebuilds the app and only relinks the plugins"

m plugin examples/hello-world
has plugins/hello-world.dll plugin-builds/hello-world/build.ninja
m clean-plugin examples/hello-world
gone plugins/hello-world.dll plugin-builds/hello-world
ok "make plugin / clean-plugin <path> builds and removes an out-of-tree plugin"

m clean-plugin whisper
gone "${WHISPER[@]}"
has "${APP[@]}"
m plugin whisper
has "${WHISPER[@]}"
ok "make clean-plugin whisper removes only whisper; make plugin whisper brings it back"

refuses plugin
refuses clean-plugin
refuses plugin no-such-plugin
refuses clean-plugin no-such-plugin
refuses distclean BUILD=/tmp
refuses distclean BUILD=..
ok "missing or unknown names, and a distclean outside the repository, are refused"

m plugin examples/hello-world
m clean-all
gone "${APP[@]}" "${WHISPER[@]}" plugins/hello-world.dll plugin-builds sanitize
has build.ninja CMakeCache.txt tmp/keep venv/keep
ok "make clean-all removes everything built, keeps the configuration, tmp and venv"

probe=tests/dev_setup_format_probe.py
trap 'rm -f "$probe"' EXIT
printf 'x=1\n' >"$probe"
make --no-print-directory format >/dev/null
[[ "$(cat "$probe")" == "x = 1" ]] || fail "make format did not fix the branch's new file $probe"
rm "$probe"
ok "make format fixes the branch's files (an untracked one here)"

tree=$(git status --porcelain)
make --no-print-directory format-all >/dev/null
[[ "$(git status --porcelain)" == "$tree" ]] || fail "make format-all changed files the hooks accept"
ok "make format-all leaves a tree the hooks accept as it is"

for target in format format-all; do
    if said=$(m "$target" PRE_COMMIT="$B/no-such-tool" 2>&1); then fail "make $target should fail without pre-commit"; fi
    [[ "$said" == *./bootstrap.sh* ]] || fail "make $target does not say how to get pre-commit: $said"
done
ok "make format and format-all fail without their tools and say how to get them"

m distclean
[[ ! -e "$B" ]] || fail "$B is still there"
ok "make distclean deletes the build folder"

echo "dev setup: $pass checks passed"
