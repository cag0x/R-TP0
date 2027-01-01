# Test plugins, kept out of build/plugins so the app in build/ doesn't load them unless told to.
set(RTY_PLUGIN_OUTPUT_DIR ${CMAKE_BINARY_DIR}/test-plugins)
add_subdirectory(echo_engine)
add_subdirectory(echo_output)
add_subdirectory(echo_translator)
# The detector and the denoiser are the example plugins (examples/, built before this folder), copied here.
foreach(example level-detector noise-gate)
    add_custom_command(
        OUTPUT ${RTY_PLUGIN_OUTPUT_DIR}/${example}.dll
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${example}> ${RTY_PLUGIN_OUTPUT_DIR}/${example}.dll
        DEPENDS ${example}
    )
    list(APPEND copies ${RTY_PLUGIN_OUTPUT_DIR}/${example}.dll)
endforeach()
add_custom_target(test-plugin-copies ALL DEPENDS ${copies})

add_library(no-export SHARED no_export/no_export.cpp)
set_target_properties(no-export PROPERTIES PREFIX "" RUNTIME_OUTPUT_DIRECTORY ${RTY_PLUGIN_OUTPUT_DIR})
file(WRITE ${RTY_PLUGIN_OUTPUT_DIR}/not-a-dll.dll "this is text, not a DLL\n")
