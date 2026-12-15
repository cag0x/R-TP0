# Test plugins, kept out of build/plugins so the app in build/ doesn't load them unless told to.
set(RTY_PLUGIN_OUTPUT_DIR ${CMAKE_BINARY_DIR}/test-plugins)
add_subdirectory(echo_engine)
add_subdirectory(echo_output)
add_subdirectory(level_detector)
add_subdirectory(delay_denoiser)

add_library(no-export SHARED no_export/no_export.cpp)
set_target_properties(no-export PROPERTIES PREFIX "" RUNTIME_OUTPUT_DIRECTORY ${RTY_PLUGIN_OUTPUT_DIR})
file(WRITE ${RTY_PLUGIN_OUTPUT_DIR}/not-a-dll.dll "this is text, not a DLL\n")
