# Shortcuts for the CMake build. CMake does the work; ./bootstrap.sh installs the tools first.
#   make build            the app, r-tp0-bench and the bundled plugins (configures build/ the first time)
#   make plugin <name>    one plugin: a folder in plugins/ (e.g. whisper) or the path to a plugin folder outside it
.PHONY: build plugin

build: build/build.ninja
	cmake --build build

build/build.ninja:
	cmake -B build -G Ninja --toolchain cmake/mingw-w64.cmake

# `make plugin whisper`: the word after `plugin` is its argument, not a goal of its own.
ifeq ($(firstword $(MAKECMDGOALS)),plugin)
NAME := $(word 2,$(MAKECMDGOALS))
ifneq ($(NAME),)
.PHONY: $(NAME)
$(eval $(NAME):;@:)
endif
endif

plugin: build/build.ninja
	@test -n "$(NAME)" || { echo "usage: make plugin <name>   (a folder in plugins/ or a plugin folder's path)"; exit 2; }
	@if [ -f "plugins/$(NAME)/CMakeLists.txt" ]; then \
	    target=$$(sed -n 's/^rty_add_plugin(\([^ ]*\).*/\1/p' "plugins/$(NAME)/CMakeLists.txt"); \
	    test -n "$$target" || { echo "plugins/$(NAME) has no rty_add_plugin()"; exit 2; }; \
	    cmake --build build --target "$$target"; \
	else ./build-plugin.sh "$(NAME)"; fi
