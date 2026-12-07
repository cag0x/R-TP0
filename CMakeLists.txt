cmake_minimum_required(VERSION 3.21)
project(rty-translate LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
# Static runtime: nothing we build may need MinGW DLLs next to it.
add_link_options(-static)

# Shared by the app, the unit tests and (later) plugins: logging, colors, subtitle rendering.
add_library(rty_core STATIC src/core/logging.cpp src/core/render.cpp src/core/color.cpp)
target_include_directories(rty_core PUBLIC src)
target_link_libraries(rty_core PUBLIC gdi32 gdiplus)

add_executable(rty-translate WIN32
    src/app/main.cpp src/app/ipc.cpp src/app/debug_window.cpp src/app/color_picker.cpp src/app/screenshot.cpp
    src/app/app.rc)
target_link_libraries(rty-translate PRIVATE rty_core user32 shell32 ws2_32 comctl32 dwmapi uxtheme advapi32)
target_link_options(rty-translate PRIVATE -municode)

enable_testing()
foreach(name render color)
    add_executable(test_${name} tests/test_${name}.cpp)
    target_link_libraries(test_${name} PRIVATE rty_core)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()
# Drives the real app over IPC. Runs from WSL: the .exe is launched on the Windows desktop.
add_test(NAME smoke COMMAND bash ${CMAKE_SOURCE_DIR}/tests/smoke.sh $<TARGET_FILE:rty-translate>)
