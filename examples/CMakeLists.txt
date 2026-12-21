# The example plugins (docs/pages/writing_a_plugin.md), built with the app so that tests/test_examples.cpp can run
# them: into build/example-plugins, where the app doesn't look, and never shipped. Each also builds on its own, as an
# outside author would: `make plugin examples/<name>`.
set(RTY_PLUGIN_OUTPUT_DIR ${CMAKE_BINARY_DIR}/example-plugins)
add_subdirectory(hello-world)
add_subdirectory(settings-tour)
add_subdirectory(subtitle-file)
add_subdirectory(fixed-text-engine)
add_subdirectory(level-detector)
add_subdirectory(noise-gate)
