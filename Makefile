# The one entry point for building R-TP0: CMake and Ninja do the work; ./bootstrap.sh installs the tools first.
# `make help` lists every target, the core's and the plugins'. Each target has a `## <target>: <what>` line above it.
#
# Plugins may add their own rules in plugins/<folder>/plugin.mk (examples/<folder>/plugin.mk for the example plugins,
# core/tests/plugins/<folder>/plugin.mk for the core's test plugins), which this file includes. Their targets are named <folder>-<what>, their variables <FOLDER>_<NAME>, and each target
# has a `##` line; tools/check_plugin_mk.py checks that on every commit and in CI.
#
# Variables: BUILD=<dir> another build folder inside the repository (tests/dev_setup.sh uses one);
#            PRESET=<name> how BUILD is configured the first time, from CMakePresets.json: default (everything) or
#            quick (no whisper.cpp or llama.cpp: `make build PRESET=quick BUILD=build-quick`);
#            PLUGIN_OUT=<dir> where `make plugin <path>` puts an out-of-tree plugin's DLL (default $(BUILD)/plugins);
#            DOCS_PORT=<port> where `make docs-host` serves the documentation (default 8000).
BUILD ?= build
PRESET ?= default
PLUGIN_OUT ?= $(BUILD)/plugins
DOCS_PORT ?= 8000
.PHONY: help build plugin clean clean-plugin clean-all distclean format format-all docs docs-check docs-build docs-host \
        setup submodules venv sanitize

## help: lists the targets, the core's and the plugins'
help:
	@sed -n 's/^## //p' $(MAKEFILE_LIST)

## build: the app, r-tp0-bench, the tests, the plugins in plugins/ and the examples (configures BUILD the first time)
build: $(BUILD)/build.ninja
	cmake --build $(BUILD)

$(BUILD)/build.ninja:
	cmake --preset $(PRESET) -B $(BUILD)

## setup: a new clone or worktree, ready to build: submodules, venv, then configures BUILD (./bootstrap.sh --install gets the packages)
setup:
	@$(MAKE) --no-print-directory submodules venv && $(MAKE) --no-print-directory $(BUILD)/build.ninja
	@echo "set up. build with: make build"

## submodules: fetches the pinned third-party sources (whisper.cpp, llama.cpp, ...), which a new worktree lacks
submodules:
	git submodule update --init

VENV_REQUIREMENTS = tools/requirements-dev.txt tools/viewer/requirements.txt tools/baseline/requirements.txt

## venv: build/venv with the Python tools' packages (tools/signals.py, baseline, viewer, pre-commit); again when a requirements file changes
venv: build/venv/.installed
# The git hooks are shared by every worktree and run the venv they were installed from, so they are installed only if
# missing: installing them from a worktree would tie every worktree's commits to that worktree's venv.
build/venv/.installed: $(VENV_REQUIREMENTS)
	@[ -x build/venv/bin/python ] || python3 -m venv build/venv
	build/venv/bin/pip install -q -r tools/viewer/requirements.txt -r tools/requirements-dev.txt
	@if hook=$$(git rev-parse --git-path hooks/pre-commit 2>/dev/null) && [ ! -f "$$hook" ]; then \
	    build/venv/bin/pre-commit install; fi
	@touch $@

# `make plugin whisper`, `make clean-plugin whisper`: the word after the goal is its argument, not a goal of its own.
ifneq ($(filter plugin clean-plugin,$(firstword $(MAKECMDGOALS))),)
NAME := $(word 2,$(MAKECMDGOALS))
ifneq ($(NAME),)
.PHONY: $(NAME)
$(eval $(NAME):;@:)
endif
endif
# The CMake target of a plugin in plugins/, from its rty_add_plugin(); empty for a folder outside plugins/.
TARGET = $(shell sed -n 's/^rty_add_plugin.\([^ ]*\).*/\1/p' "plugins/$(NAME)/CMakeLists.txt" 2>/dev/null)
NEED_NAME = @test -n "$(NAME)" || { echo "usage: make $@ <name>   (a folder in plugins/ or a plugin folder's path)"; exit 2; }
OUT_OF_TREE = $(BUILD)/plugin-builds/$(notdir $(abspath $(NAME)))

## plugin <name>: one plugin: a folder in plugins/ (make plugin whisper) or a plugin folder's path, built on its own
plugin:
	$(NEED_NAME)
	@if [ -f "plugins/$(NAME)/CMakeLists.txt" ]; then \
	    test -n "$(TARGET)" || { echo "plugins/$(NAME) has no rty_add_plugin()"; exit 2; }; \
	    $(MAKE) --no-print-directory $(BUILD)/build.ninja && cmake --build $(BUILD) --target "$(TARGET)"; \
	elif [ -f "$(NAME)/CMakeLists.txt" ]; then \
	    cmake -S cmake/plugin-host -B "$(OUT_OF_TREE)" -G Ninja --toolchain $(CURDIR)/cmake/mingw-w64.cmake \
	          -DRTY_PLUGIN_DIR="$(abspath $(NAME))" -DRTY_PLUGIN_OUTPUT_DIR="$(abspath $(PLUGIN_OUT))" >/dev/null && \
	    cmake --build "$(OUT_OF_TREE)" && echo "built into $(PLUGIN_OUT)"; \
	else echo "no plugin $(NAME): not a folder in plugins/ nor a folder with a CMakeLists.txt"; exit 2; fi

# The app's own outputs: the programs, and whatever the build puts in tests/, cross-tests/, test-plugins/ and
# example-plugins/ (the test programs, the tests' fixture plugins and the example plugins), as Ninja lists them.
CORE = r-tp0.exe r-tp0-bench.exe \
       $(shell ninja -C $(BUILD) -t targets all 2>/dev/null | grep -oE '^((cross-)?tests/[^/:]*\.exe|(test|example)-plugins/[^/:]*\.dll)')

## clean: the app, r-tp0-bench and the tests; plugins keep their libraries (and only relink)
clean:
	@test -f $(BUILD)/build.ninja || { echo "nothing to clean: $(BUILD) is not configured"; exit 0; }; \
	ninja -C $(BUILD) -t clean $(CORE)

# What a plugin in plugins/ owns: every output under BUILD/plugins/<folder>/ and its DLL. Not `ninja -t clean
# <target>`: that follows the plugin's link to rty_core and would delete the core too.
PLUGIN_FILES = $(shell ninja -C $(BUILD) -t targets all 2>/dev/null | grep -oE '^(plugins/$(NAME)/[^:]*|[^:]*/$(TARGET)\.dll)')

## clean-plugin <name>: one plugin and the libraries only it uses (for whisper: whisper.cpp and ggml)
clean-plugin:
	$(NEED_NAME)
	@if [ -f "plugins/$(NAME)/CMakeLists.txt" ]; then \
	    test -n "$(TARGET)" || { echo "plugins/$(NAME) has no rty_add_plugin()"; exit 2; }; \
	    cd $(BUILD) && n=0 && for f in $(PLUGIN_FILES); do [ -f "$$f" ] && rm -f "$$f" && n=$$((n + 1)); done; \
	    echo "removed $$n files of plugin $(NAME)"; \
	elif [ -d "$(OUT_OF_TREE)" ]; then \
	    ninja -C "$(OUT_OF_TREE)" -t clean && rm -rf "$(OUT_OF_TREE)"; \
	else echo "no plugin $(NAME): not in plugins/ and not built from a folder of that name"; exit 2; fi

## clean-all: everything built, packages and docs included; keeps the configuration, BUILD/tmp (test data) and BUILD/venv
clean-all:
	@if [ -f $(BUILD)/build.ninja ]; then ninja -C $(BUILD) -t clean; fi
	@for d in $(BUILD)/plugin-builds/*/; do [ -f "$$d/build.ninja" ] && ninja -C "$$d" -t clean; done; true
	rm -rf $(BUILD)/plugin-builds $(BUILD)/stage $(BUILD)/_CPack_Packages $(BUILD)/symbols $(BUILD)/r-tp0-*.zip \
	       $(BUILD)/r-tp0-*-setup.exe $(BUILD)/docs $(BUILD)/docs-check $(BUILD)/sanitize

## distclean: deletes BUILD entirely, test data, the Python venv and the git hooks' tools too (then ./bootstrap.sh)
# The guard keeps a stray BUILD=/ or BUILD=.. from deleting anything outside the repository.
distclean:
	@case "$(abspath $(BUILD))" in "$(CURDIR)"/?*) ;; *) echo "refusing: BUILD=$(BUILD) is not inside $(CURDIR)"; exit 2;; esac
	rm -rf "$(abspath $(BUILD))"
	@echo "deleted $(BUILD). Set up again with ./bootstrap.sh (the git hooks need its venv)."

FIX_HOOKS = clang-format-fix gersemi-fix ruff-check-fix ruff-format-fix trailing-whitespace end-of-file-fixer
PRE_COMMIT = build/venv/bin/pre-commit
NEED_PRE_COMMIT = @test -x $(PRE_COMMIT) || { echo "make $@: no $(PRE_COMMIT) (get it with ./bootstrap.sh)" >&2; exit 1; }

## format: fixes what the git hooks report (clang-format, gersemi, ruff, whitespace, final newlines) in the branch's files only: changed since origin/dev, uncommitted or untracked
format:
	$(NEED_PRE_COMMIT)
	@base=$$(git merge-base origin/dev HEAD) || { echo "make format: no origin/dev to compare with (git fetch origin)" >&2; exit 1; }; \
	 for hook in $(FIX_HOOKS); do \
	    { git diff -z --name-only --diff-filter=d "$$base" --; git ls-files -z --others --exclude-standard; } | \
	    xargs -0r $(PRE_COMMIT) run --hook-stage manual "$$hook" --files >/dev/null || true; done
	@git status --short

## format-all: the same fixes in every file of the repository, not only the branch's
format-all:
	$(NEED_PRE_COMMIT)
	@for hook in $(FIX_HOOKS); do \
	    $(PRE_COMMIT) run --hook-stage manual --all-files "$$hook" >/dev/null || true; done
	@git status --short

# `make sanitize`: the core files that build on Linux too, natively with clang's AddressSanitizer and
# UndefinedBehaviorSanitizer, and the unit tests that use only them. A test that needs windows.h can't be in it.
SAN = $(BUILD)/sanitize
SAN_FLAGS = -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -MMD \
            -DUNITY_INCLUDE_DOUBLE -DUNITY_USE_COMMAND_LINE_ARGS -Icore/src -Icore/tests -Ithird_party/unity/src \
            -Ithird_party/miniaudio -Ithird_party/json/single_include
SAN_SOURCES = $(addprefix core/src/rty/core/,anchors.cpp audio_file.cpp cfar.cpp clips.cpp color.cpp device_watch.cpp \
                                            glue.cpp place.cpp trace.cpp miniaudio_impl.c) \
              core/src/rty/outputs/subtitle_text.cpp core/src/rty/pipeline/offline.cpp \
              core/src/rty/graphs/plotter.cpp core/src/rty/graphs/store.cpp core/src/rty/app/pill.cpp \
              core/src/rty/app/report.cpp core/src/rty/bench/prompt.cpp \
              third_party/unity/src/unity.c
SAN_TESTS = $(addprefix core/tests/test_,anchors audio_file cfar clips color device_watch glue graph_store pill \
                                         plotter prompt report) \
            plugins/whisper/tests/test_speech_filter

## sanitize: the unit tests that build on Linux too, built with clang's AddressSanitizer and UBSan into BUILD/sanitize, and run
sanitize: $(addprefix $(SAN)/,$(SAN_TESTS))
	@cd $(SAN) && fail=0; for t in $(SAN_TESTS); do \
	    if out=$$(./$$t 2>&1); then echo "$$t: $$(echo "$$out" | tail -1)"; else echo "$$out"; echo "$$t: FAILED"; fail=1; fi; \
	 done; exit $$fail

$(SAN)/%.o: %.cpp
	@mkdir -p $(@D)
	clang++ -std=c++17 $(SAN_FLAGS) -c $< -o $@
$(SAN)/%.o: %.c
	@mkdir -p $(@D)
	clang $(SAN_FLAGS) -c $< -o $@
# An archive, so each test links only the files it uses.
$(SAN)/rty.a: $(addprefix $(SAN)/,$(addsuffix .o,$(basename $(SAN_SOURCES))))
	ar rcs $@ $^
$(SAN)/%: $(SAN)/%.o $(SAN)/rty.a
	clang++ -fsanitize=address,undefined $^ -o $@
.SECONDARY: $(addprefix $(SAN)/,$(addsuffix .o,$(SAN_TESTS)))  # kept, so a second run compiles nothing
-include $(shell find $(SAN) -name '*.d' 2>/dev/null)

# Doxygen (docs/Doxyfile) reads the version and the output folder from the environment.
DOXYGEN = RTY_VERSION=$(shell sed -n 's/^project.r-tp0 VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt) \
          RTY_DOCS_OUT=$(abspath $(BUILD))/docs doxygen
# The theme (Debian's doxygen-awesome-css 2.3.4) and docs/header.html, footer.html and DoxygenLayout.xml are made for
# Doxygen 1.9 (bootstrap.sh installs 1.9.8); later ones change the HTML and break the look. Another Doxygen gets a
# warning, and an error with DOCS_STRICT=1, which CI sets.
DOXYGEN_FOUND = $(shell doxygen --version 2>/dev/null)
DOXYGEN_WRONG = Doxygen $(or $(DOXYGEN_FOUND),missing); the docs are made for 1.9 (./bootstrap.sh installs it)
CHECK_DOXYGEN = $(if $(filter 1.9.%,$(DOXYGEN_FOUND)),,$(if $(DOCS_STRICT),$(error $(DOXYGEN_WRONG)),$(warning $(DOXYGEN_WRONG))))
# The look both sites share (docs/Doxyfile, docs/whisper.Doxyfile).
DOCS_LOOK = docs/header.html docs/footer.html docs/rtd.css docs/rtd.js assets/logo/c2.svg assets/logo/c2-16.svg
# whisper.cpp's API (docs/whisper.Doxyfile), which ours links into through its tag file; rebuilt when its headers or
# the look change.
WHISPER_TAG = $(BUILD)/docs/html/whisper/whisper.tag
WHISPER_HEADERS = $(addprefix plugins/whisper/whisper.cpp/,include/whisper.h ggml/include/ggml.h ggml/include/ggml-backend.h)
$(WHISPER_TAG): docs/whisper.Doxyfile docs/whisper_main.md $(DOCS_LOOK) $(WHISPER_HEADERS)
	$(CHECK_DOXYGEN)
	@mkdir -p $(BUILD)/docs/html
	@RTY_WHISPER_HEADERS="$(WHISPER_HEADERS)" $(DOXYGEN) docs/whisper.Doxyfile

## docs: builds the documentation, failing on warnings like docs-check, and serves it (docs-build, docs-host)
docs:
	@$(MAKE) --no-print-directory docs-build && $(MAKE) --no-print-directory docs-host

## docs-check: fails on any Doxygen warning (an undocumented symbol, a parameter or return value, a broken link)
# Into a folder it then deletes: with GENERATE_HTML = NO, Doxygen skips the member docs and misses their warnings.
docs-check: $(WHISPER_TAG)
	$(CHECK_DOXYGEN)
	@rm -rf $(BUILD)/docs-check && mkdir -p $(BUILD)/docs-check
	@{ cat docs/Doxyfile; echo "OUTPUT_DIRECTORY = $(abspath $(BUILD))/docs-check"; } | $(DOXYGEN) - && \
	 rm -rf $(BUILD)/docs-check && echo "docs: no warnings"

## docs-build: the HTML into BUILD/docs/html; fails on warnings like docs-check
docs-build: $(WHISPER_TAG)
	$(CHECK_DOXYGEN)
	@mkdir -p $(BUILD)/docs
	$(DOXYGEN) docs/Doxyfile
	@echo "built $(BUILD)/docs/html/index.html"

## docs-host: serves BUILD/docs/html at http://localhost:DOCS_PORT (Ctrl+C stops it; WSL forwards it to Windows)
docs-host:
	@test -f $(BUILD)/docs/html/index.html || { echo "no documentation built yet: make docs-build"; exit 2; }
	@echo "serving http://localhost:$(DOCS_PORT)/ (Ctrl+C stops)"
	@python3 -m http.server $(DOCS_PORT) --bind 127.0.0.1 --directory $(BUILD)/docs/html

# Plugins' own rules, last, so `make` with no goal still means `make help`.
include $(wildcard plugins/*/plugin.mk examples/*/plugin.mk core/tests/plugins/*/plugin.mk)
