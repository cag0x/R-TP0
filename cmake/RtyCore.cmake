# Settings and the rty_core library shared by the app, tests and plugins. Included once per build.
include_guard(GLOBAL)
get_filename_component(RTY_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
# Debug info in every build, so tools/symbolize.sh can name the frames of a crash's stack trace.
add_compile_options(-g)
# Static runtime: nothing we build may need MinGW DLLs next to it.
add_link_options(-static)

# Logging, colors, subtitle rendering, audio file decoding (miniaudio).
add_library(rty_core STATIC ${RTY_ROOT}/core/src/rty/core/logging.cpp ${RTY_ROOT}/core/src/rty/core/render.cpp ${RTY_ROOT}/core/src/rty/core/anchors.cpp
                            ${RTY_ROOT}/core/src/rty/core/color.cpp ${RTY_ROOT}/core/src/rty/outputs/subtitle_text.cpp
                            ${RTY_ROOT}/core/src/rty/core/audio_file.cpp ${RTY_ROOT}/core/src/rty/core/audio_capture.cpp ${RTY_ROOT}/core/src/rty/core/cfar.cpp ${RTY_ROOT}/core/src/rty/core/glue.cpp ${RTY_ROOT}/core/src/rty/core/trace.cpp ${RTY_ROOT}/core/src/rty/core/audio_play.cpp ${RTY_ROOT}/core/src/rty/core/settings.cpp ${RTY_ROOT}/core/src/rty/core/hotkey.cpp ${RTY_ROOT}/core/src/rty/core/download.cpp ${RTY_ROOT}/third_party/inih/ini.c
                            ${RTY_ROOT}/core/src/rty/core/miniaudio_impl.c)
target_include_directories(rty_core PUBLIC ${RTY_ROOT}/core/src PRIVATE ${RTY_ROOT}/third_party/miniaudio ${RTY_ROOT}/third_party/inih)
# inih: no inline comments (values may hold ; or #), no continuation lines, lines up to 64 KiB.
target_compile_definitions(rty_core PRIVATE INI_ALLOW_INLINE_COMMENTS=0 INI_ALLOW_MULTILINE=0 INI_USE_STACK=0
                           INI_ALLOW_REALLOC=1 INI_MAX_LINE=65536)
target_link_libraries(rty_core PUBLIC gdi32 gdiplus shell32 wininet bcrypt)
