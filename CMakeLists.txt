cmake_minimum_required(VERSION 3.21)
project(r-tp0 VERSION 1.1.0 LANGUAGES C CXX RC)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # build/compile_commands.json, for clangd (.clangd)

include(cmake/RtyCore.cmake)    # shared settings and the rty_core library
include(cmake/RtyPlugin.cmake)  # rty_add_plugin()
enable_testing()
include(cmake/RtyTest.cmake)    # Unity and rty_unit_test(), for every module's tests

# The app's version for the programs and their tests: RTY_VERSION, and rty_version.h for the .rc files' VERSIONINFO.
configure_file(cmake/version.h.in ${CMAKE_BINARY_DIR}/generated/rty_version.h)
add_library(rty_version INTERFACE)
target_compile_definitions(rty_version INTERFACE RTY_VERSION="${PROJECT_VERSION}")
target_include_directories(rty_version INTERFACE ${CMAKE_BINARY_DIR}/generated)
add_library(rty::version ALIAS rty_version)

# The modules, each in its folder's CMakeLists.txt: core <- plugins <- pipeline <- bench, core <- graphs, and the app
# on pipeline and graphs. Only rty_app makes windows.
add_subdirectory(core/src/rty/plugins)
add_subdirectory(core/src/rty/pipeline)
add_subdirectory(core/src/rty/graphs)
add_subdirectory(core/src/rty/app)
add_subdirectory(core/src/rty/bench)

add_executable(r-tp0 WIN32
    core/src/rty/app/main.cpp
    core/src/rty/app/app.rc
)
target_link_libraries(r-tp0 PRIVATE rty_app)
target_link_options(r-tp0 PRIVATE -municode)

# The pipeline without the GUI, for benchmarks: a console program (see core/src/rty/bench/main.cpp).
add_executable(r-tp0-bench
    core/src/rty/bench/main.cpp
    core/src/rty/bench/bench.rc
)
target_link_libraries(r-tp0-bench PRIVATE rty_bench rty::version)
target_link_options(r-tp0-bench PRIVATE -municode)

# Shipped plugins, built into build/plugins next to the app. The whisper engine needs a Vulkan GPU driver on Windows.
# RTY_SHIPPED_PLUGINS: their targets, which the zip and the installer hold (cmake/Package.cmake): add a new one here.
option(RTY_WHISPER "Build the whisper engine plugin (whisper.cpp + Vulkan; slow first build)" ON)
set(RTY_SHIPPED_PLUGINS vrchat-osc transcriber)
if(RTY_WHISPER)
    add_subdirectory(plugins/whisper)
    add_subdirectory(plugins/silero)  # the voice model: built on whisper.cpp
    list(PREPEND RTY_SHIPPED_PLUGINS whisper-engine silero)
endif()
option(RTY_LLAMA "Build rty-llama.dll (llama.cpp + Vulkan), for r-tp0-bench --text-model; needs RTY_WHISPER" ON)
if(RTY_LLAMA AND RTY_WHISPER)
    add_subdirectory(plugins/llama)
endif()
add_subdirectory(plugins/vrchat-osc)  # the VRChat chatbox output
add_subdirectory(plugins/transcriber)  # the transcript as files
add_subdirectory(examples)  # the example plugins, for their tests only: never shipped

include(cmake/Icon.cmake)  # the app icon, made from assets/logo/ into build/generated (the .rc files hold it)
set_source_files_properties(core/src/rty/bench/bench.rc PROPERTIES OBJECT_DEPENDS ${RTY_ICON})
# app.rc also embeds app.manifest (DPI awareness): a change to it must rebuild the resource.
set_source_files_properties(core/src/rty/app/app.rc PROPERTIES OBJECT_DEPENDS
                            "${RTY_ICON};${RTY_TRAY_ICONS};${CMAKE_SOURCE_DIR}/core/src/rty/app/app.manifest")

# The core's own tests (core/tests), built into build/tests where the app tests expect them, then the cross-module
# tests (tests/: core with plugins, the whole repo), built into build/cross-tests.
add_subdirectory(core/tests tests)
add_subdirectory(tests cross-tests)
include(cmake/Package.cmake)  # the release zip: cmake --build build --target package
