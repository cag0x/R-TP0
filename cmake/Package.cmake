# The release: cmake --build build --target package -> build/rty-translate-<version>-win64.zip, holding the app,
# rty-bench, the shipped plugins, LICENSE, README.md and THIRD_PARTY_NOTICES.txt. Models are not included: users
# download them (see the README).

# THIRD_PARTY_NOTICES.txt: the license of every library built into the binaries, from the libraries' own files. The
# MinGW-w64 runtime (CRT and winpthreads, linked statically) is covered by the toolchain's Debian copyright file.
# GCC's libstdc++ and libgcc are linked statically under the GCC Runtime Library Exception, which needs no notice.
set(RTY_MINGW_COPYRIGHT /usr/share/doc/mingw-w64-x86-64-dev/copyright CACHE FILEPATH
    "The MinGW-w64 runtime's license file, for THIRD_PARTY_NOTICES.txt")
set(notices ${CMAKE_BINARY_DIR}/THIRD_PARTY_NOTICES.txt)
set(text "rty-translate ${PROJECT_VERSION} includes the following third-party software.\n")
macro(rty_notice title file)
    if(NOT EXISTS ${file})
        message(FATAL_ERROR "THIRD_PARTY_NOTICES: ${file} is missing (run ./bootstrap.sh)")
    endif()
    file(READ ${file} body)
    string(APPEND text "\n\n==============================================================================\n"
                       "${title}\n==============================================================================\n\n${body}")
endmacro()
if(RTY_WHISPER)
    rty_notice("whisper.cpp and ggml (whisper engine plugin), MIT" ${CMAKE_SOURCE_DIR}/plugins/whisper/whisper.cpp/LICENSE)
endif()
rty_notice("miniaudio, public domain or MIT No Attribution" ${CMAKE_SOURCE_DIR}/third_party/miniaudio/LICENSE)
rty_notice("inih, BSD-3-Clause" ${CMAKE_SOURCE_DIR}/third_party/inih/LICENSE.txt)
rty_notice("MinGW-w64 runtime (CRT, winpthreads), as packaged by Debian" ${RTY_MINGW_COPYRIGHT})
file(WRITE ${notices} "${text}")

install(TARGETS rty-translate rty-bench RUNTIME DESTINATION .)
if(RTY_WHISPER)
    install(TARGETS whisper-engine RUNTIME DESTINATION plugins)
endif()
install(FILES ${CMAKE_SOURCE_DIR}/LICENSE ${CMAKE_SOURCE_DIR}/README.md ${notices} DESTINATION .)

set(CPACK_STRIP_FILES ON)  # debug info stays in the build's binaries, for tools/symbolize.sh on users' crash dumps
set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_FILE_NAME rty-translate-${PROJECT_VERSION}-win64)
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)
