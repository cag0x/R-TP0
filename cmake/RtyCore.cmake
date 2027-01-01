# Settings and the rty_core library shared by the app, tests and plugins. Included once per build.
include_guard(GLOBAL)
get_filename_component(RTY_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

# Release unless the configure asks for another: ours, not the default a submodule sets when it's empty (whisper.cpp
# did, so a build without it was unoptimized). -g below keeps the symbols in every build type.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
# Debug info in every build, so tools/symbolize.sh can name the frames of a crash's stack trace.
add_compile_options(-g)
# Static runtime: nothing we build may need MinGW DLLs next to it.
add_link_options(-static)

# libcurl (third_party/curl, curl license): the model downloads (download.cpp). Static, HTTP(S) only, TLS through
# Windows' Schannel, so there is no DLL or certificate bundle to ship. Its options are set in a function, so they stay
# out of the rest of the build.
enable_language(C) # here, not in the function below: curl's project() would enable it in the function's scope only
function(rty_add_curl)
    foreach(
        off
        BUILD_SHARED_LIBS
        BUILD_CURL_EXE
        BUILD_TESTING
        BUILD_EXAMPLES
        BUILD_LIBCURL_DOCS
        BUILD_MISC_DOCS
        ENABLE_CURL_MANUAL
        CURL_USE_LIBPSL
        CURL_USE_LIBSSH2
        CURL_ZLIB
        CURL_BROTLI
        CURL_ZSTD
        USE_NGHTTP2
        USE_LIBIDN2
        ENABLE_UNIX_SOCKETS
    )
        set(${off} OFF)
    endforeach()
    foreach(on BUILD_STATIC_LIBS CURL_DISABLE_INSTALL HTTP_ONLY CURL_USE_SCHANNEL)
        set(${on} ON)
    endforeach()
    add_subdirectory(${RTY_ROOT}/third_party/curl ${CMAKE_BINARY_DIR}/third_party/curl EXCLUDE_FROM_ALL)
endfunction()
rty_add_curl()

# The texts of core/lang/<language>.ini, built into rty_core, so English is always there (rty/core/lang.h).
file(GLOB lang_files CONFIGURE_DEPENDS ${RTY_ROOT}/core/lang/*.ini)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${lang_files})
set(RTY_LANG_FILES "")
foreach(file IN LISTS lang_files)
    cmake_path(GET file STEM language)
    file(READ ${file} ini)
    string(APPEND RTY_LANG_FILES "        {\"${language}\", R\"ini(${ini})ini\"},\n")
endforeach()
configure_file(${RTY_ROOT}/cmake/lang.cpp.in ${CMAKE_BINARY_DIR}/generated/lang_files.cpp @ONLY)

# Header-only libraries as targets: link rty::json or rty::inja instead of repeating their include paths.
add_library(rty_json INTERFACE)
target_include_directories(rty_json INTERFACE ${RTY_ROOT}/third_party/json/single_include)
add_library(rty::json ALIAS rty_json)
add_library(rty_inja INTERFACE)
target_include_directories(rty_inja INTERFACE ${RTY_ROOT}/third_party/inja/single_include)
target_link_libraries(rty_inja INTERFACE rty::json) # inja is built on nlohmann/json
add_library(rty::inja ALIAS rty_inja)

# Logging, texts, colors, subtitle rendering, audio file decoding (miniaudio).
# Our warnings, on every target that builds on rty_core (modules, programs, plugins, tests), not on third-party code.
# Fields left out of a braced initializer are value-initialized on purpose, so that warning is off.
add_library(rty_warnings INTERFACE)
target_compile_options(rty_warnings INTERFACE -Wall -Wextra -Wno-missing-field-initializers)
add_library(rty::warnings ALIAS rty_warnings)

add_library(
    rty_core
    STATIC
    ${RTY_ROOT}/core/src/rty/core/logging.cpp
    ${RTY_ROOT}/core/src/rty/core/lang.cpp
    ${CMAKE_BINARY_DIR}/generated/lang_files.cpp
    ${RTY_ROOT}/core/src/rty/core/render.cpp
    ${RTY_ROOT}/core/src/rty/core/anchors.cpp
    ${RTY_ROOT}/core/src/rty/core/place.cpp
    ${RTY_ROOT}/core/src/rty/core/color.cpp
    ${RTY_ROOT}/core/src/rty/outputs/subtitle_text.cpp
    ${RTY_ROOT}/core/src/rty/core/audio_file.cpp
    ${RTY_ROOT}/core/src/rty/core/audio_capture.cpp
    ${RTY_ROOT}/core/src/rty/core/device_watch.cpp
    ${RTY_ROOT}/core/src/rty/core/capture_worker.cpp
    ${RTY_ROOT}/core/src/rty/core/cfar.cpp
    ${RTY_ROOT}/core/src/rty/core/clips.cpp
    ${RTY_ROOT}/core/src/rty/core/glue.cpp
    ${RTY_ROOT}/core/src/rty/core/trace.cpp
    ${RTY_ROOT}/core/src/rty/core/audio_play.cpp
    ${RTY_ROOT}/core/src/rty/core/settings.cpp
    ${RTY_ROOT}/core/src/rty/core/presets.cpp
    ${RTY_ROOT}/core/src/rty/core/hotkey.cpp
    ${RTY_ROOT}/core/src/rty/core/download.cpp
    ${RTY_ROOT}/core/src/rty/core/gpu.cpp
    ${RTY_ROOT}/third_party/inih/ini.c
    ${RTY_ROOT}/core/src/rty/core/miniaudio_impl.c
)
target_include_directories(
    rty_core
    PUBLIC ${RTY_ROOT}/core/src
    PRIVATE ${RTY_ROOT}/third_party/miniaudio ${RTY_ROOT}/third_party/inih
)
# inih: no inline comments (values may hold ; or #), no continuation lines, lines up to 64 KiB.
target_compile_definitions(
    rty_core
    PRIVATE INI_ALLOW_INLINE_COMMENTS=0 INI_ALLOW_MULTILINE=0 INI_USE_STACK=0 INI_ALLOW_REALLOC=1 INI_MAX_LINE=65536
)
target_link_libraries(
    rty_core
    PUBLIC gdi32 gdiplus shell32 bcrypt winhttp dxgi $<BUILD_INTERFACE:rty::warnings>
    PRIVATE CURL::libcurl rty::json
)
