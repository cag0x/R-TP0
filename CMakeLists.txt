cmake_minimum_required(VERSION 3.21)
project(rty-translate VERSION 0.1.0 LANGUAGES C CXX RC)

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

target_compile_definitions(rty-translate PRIVATE RTY_VERSION="${PROJECT_VERSION}")
target_compile_definitions(rty-bench PRIVATE RTY_VERSION="${PROJECT_VERSION}")

enable_testing()
add_subdirectory(tests)
include(cmake/Package.cmake)  # the release zip: cmake --build build --target package
