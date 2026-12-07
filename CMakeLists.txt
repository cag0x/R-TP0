cmake_minimum_required(VERSION 3.21)
project(rty-translate LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(rty-translate WIN32 src/main.cpp src/ipc.cpp src/logging.cpp src/render.cpp src/color.cpp src/debug_window.cpp src/color_picker.cpp src/screenshot.cpp
    src/app.rc)
target_compile_definitions(rty-translate PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
target_link_libraries(rty-translate PRIVATE user32 gdi32 shell32 ws2_32 comctl32 gdiplus dwmapi uxtheme advapi32)
# Static runtime: the .exe must not need MinGW DLLs next to it.
target_link_options(rty-translate PRIVATE -static -municode)

enable_testing()
add_executable(test_render tests/test_render.cpp src/render.cpp src/color.cpp)
target_link_libraries(test_render PRIVATE gdi32 gdiplus)
target_link_options(test_render PRIVATE -static)
add_test(NAME render COMMAND test_render)
add_executable(test_color tests/test_color.cpp src/color.cpp)
target_link_options(test_color PRIVATE -static)
add_test(NAME color COMMAND test_color)
# Drives the real app over IPC. Runs from WSL: the .exe is launched on the Windows desktop.
add_test(NAME smoke COMMAND bash ${CMAKE_SOURCE_DIR}/tests/smoke.sh $<TARGET_FILE:rty-translate>)
