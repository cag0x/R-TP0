cmake_minimum_required(VERSION 3.21)
project(rty-translate LANGUAGES C CXX RC)

include(cmake/RtyCore.cmake)    # shared settings and the rty_core library
include(cmake/RtyPlugin.cmake)  # rty_add_plugin()

# What the app and rty-bench share: plugin loading, settings fields, the Listening page, the offline pipeline.
add_library(rty_host STATIC
    src/plugins/loader.cpp src/plugins/fields.cpp src/pipeline/listening.cpp src/pipeline/offline.cpp)
target_link_libraries(rty_host PUBLIC rty_core)

add_executable(rty-translate WIN32
    src/app/main.cpp src/app/ipc.cpp src/app/debug_window.cpp src/app/color_picker.cpp src/app/screenshot.cpp src/app/crash.cpp src/app/plugin_page.cpp src/app/pipeline.cpp
    src/outputs/on_screen.cpp src/outputs/router.cpp
    src/app/app.rc)
target_link_libraries(rty-translate PRIVATE rty_host user32 shell32 ws2_32 comctl32 dwmapi uxtheme advapi32 dbghelp)
target_link_options(rty-translate PRIVATE -municode)

# The pipeline without the GUI, for benchmarks: a console program (see src/bench/main.cpp).
add_executable(rty-bench src/bench/main.cpp)
target_link_libraries(rty-bench PRIVATE rty_host)
target_link_options(rty-bench PRIVATE -municode)

# Shipped plugins, built into build/plugins next to the app. The whisper engine needs a Vulkan GPU driver on Windows.
option(RTY_WHISPER "Build the whisper engine plugin (whisper.cpp + Vulkan; slow first build)" ON)
if(RTY_WHISPER)
    add_subdirectory(plugins/whisper)
endif()

enable_testing()
foreach(name render color fields outputs audio_file cfar glue settings hotkey)
    add_executable(test_${name} tests/test_${name}.cpp)
    target_link_libraries(test_${name} PRIVATE rty_core)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
target_link_libraries(test_fields PRIVATE rty_host)
target_sources(test_outputs PRIVATE src/outputs/on_screen.cpp src/outputs/router.cpp)
add_subdirectory(tests/plugins)
# Drives the real app over IPC. Runs from WSL: the .exe is launched on the Windows desktop.
add_test(NAME smoke COMMAND bash ${CMAKE_SOURCE_DIR}/tests/smoke.sh $<TARGET_FILE:rty-translate>)
add_test(NAME crash COMMAND bash ${CMAKE_SOURCE_DIR}/tests/crash.sh $<TARGET_FILE:rty-translate>)
if(RTY_WHISPER)
    add_test(NAME whisper COMMAND bash ${CMAKE_SOURCE_DIR}/tests/whisper.sh $<TARGET_FILE:rty-translate>)
    set_tests_properties(whisper PROPERTIES SKIP_RETURN_CODE 77 RUN_SERIAL TRUE)
endif()
set_tests_properties(smoke crash PROPERTIES RUN_SERIAL TRUE)  # both start the single-instance app
add_test(NAME bench COMMAND bash ${CMAKE_SOURCE_DIR}/tests/bench.sh $<TARGET_FILE:rty-bench>)
# A plugin built on its own with build-plugin.sh, as an outside plugin author would.
add_test(NAME build_plugin COMMAND bash ${CMAKE_SOURCE_DIR}/tests/build_plugin.sh ${CMAKE_BINARY_DIR}/tmp/ext-plugins)
