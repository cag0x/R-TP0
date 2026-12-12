# The hello-world example's own make rules (the plugin.mk convention: targets hello-world-<what>, variables
# HELLO_WORLD_<NAME>, a `##` line per target; tools/check_plugin_mk.py checks it).
HELLO_WORLD_OUT ?= $(BUILD)/tmp/ext-plugins

## hello-world-check: builds the example plugin on its own, as an outside author would, and checks it is a stamped plugin DLL
hello-world-check:
	rm -rf "$(HELLO_WORLD_OUT)"
	$(MAKE) --no-print-directory plugin examples/hello-world PLUGIN_OUT="$(HELLO_WORLD_OUT)" >/dev/null
	@test -f "$(HELLO_WORLD_OUT)/hello-world.dll" || { echo "FAIL: hello-world.dll not built"; exit 1; }
	@x86_64-w64-mingw32-objdump -p "$(HELLO_WORLD_OUT)/hello-world.dll" | grep -q rty_plugin_info || \
	    { echo "FAIL: no rty_plugin_info export"; exit 1; }
	@grep -aq RTYPLUG "$(HELLO_WORLD_OUT)/hello-world.dll" || { echo "FAIL: no magic"; exit 1; }
	@echo "pass: hello-world.dll exports rty_plugin_info and carries the magic"
