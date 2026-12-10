# The echo output test plugin's own make rules (the plugin.mk convention: targets echo_output-<what>, variables
# ECHO_OUTPUT_<NAME>, a `##` line per target; tools/check_plugin_mk.py checks it).
ECHO_OUTPUT_OUT ?= $(BUILD)/tmp/ext-plugins

## echo_output-check: builds this plugin on its own, as an outside author would, and checks it is a stamped plugin DLL
echo_output-check:
	rm -rf "$(ECHO_OUTPUT_OUT)"
	$(MAKE) --no-print-directory plugin core/tests/plugins/echo_output PLUGIN_OUT="$(ECHO_OUTPUT_OUT)" >/dev/null
	@test -f "$(ECHO_OUTPUT_OUT)/echo-output.dll" || { echo "FAIL: echo-output.dll not built"; exit 1; }
	@x86_64-w64-mingw32-objdump -p "$(ECHO_OUTPUT_OUT)/echo-output.dll" | grep -q rty_plugin_info || \
	    { echo "FAIL: no rty_plugin_info export"; exit 1; }
	@grep -aq RTYPLUG "$(ECHO_OUTPUT_OUT)/echo-output.dll" || { echo "FAIL: no magic"; exit 1; }
	@echo "pass: echo-output.dll exports rty_plugin_info and carries the magic"
