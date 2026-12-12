# The release: cmake --build build --target package -> build/r-tp0-<version>-win64.zip, holding the app,
# r-tp0-bench, the shipped plugins, LICENSE, README.md and THIRD_PARTY_NOTICES.txt. Models are not included: users
# download them (see the README).

# THIRD_PARTY_NOTICES.txt: the license of every library built into the binaries, from the libraries' own files. The
# MinGW-w64 runtime (CRT and winpthreads, linked statically) is covered by the toolchain's Debian copyright file.
# GCC's libstdc++ and libgcc are linked statically under the GCC Runtime Library Exception, which needs no notice.
set(RTY_MINGW_COPYRIGHT /usr/share/doc/mingw-w64-x86-64-dev/copyright CACHE FILEPATH
    "The MinGW-w64 runtime's license file, for THIRD_PARTY_NOTICES.txt")
set(notices ${CMAKE_BINARY_DIR}/THIRD_PARTY_NOTICES.txt)
set(text "R-TP0 ${PROJECT_VERSION} includes the following third-party software.\n")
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
rty_notice("libcurl, curl license (MIT-like)" ${CMAKE_SOURCE_DIR}/third_party/curl/COPYING)
rty_notice("nlohmann/json (transcriber plugin), MIT" ${CMAKE_SOURCE_DIR}/third_party/json/LICENSE.MIT)
rty_notice("inja (transcriber plugin), MIT" ${CMAKE_SOURCE_DIR}/third_party/inja/LICENSE)
rty_notice("miniz (transcriber plugin), MIT" ${CMAKE_SOURCE_DIR}/third_party/miniz/LICENSE)
rty_notice("MinGW-w64 runtime (CRT, winpthreads), as packaged by Debian" ${RTY_MINGW_COPYRIGHT})
file(WRITE ${notices} "${text}")

install(TARGETS r-tp0 r-tp0-bench RUNTIME DESTINATION .)
if(RTY_WHISPER)
    install(TARGETS whisper-engine RUNTIME DESTINATION plugins)
endif()
install(TARGETS transcriber RUNTIME DESTINATION plugins)
# Python scripts for results over IPC (docs/pages/ipc.md): the client and its examples.
install(FILES ${CMAKE_SOURCE_DIR}/tools/results/r_tp0_results.py ${CMAKE_SOURCE_DIR}/tools/results/uppercase_proxy.py
              ${CMAKE_SOURCE_DIR}/tools/results/word_transcript.py DESTINATION scripts)
install(FILES ${CMAKE_SOURCE_DIR}/LICENSE ${CMAKE_SOURCE_DIR}/README.md ${notices} DESTINATION .)

set(CPACK_STRIP_FILES ON)  # debug info stays in the build's binaries, for tools/symbolize.sh on users' crash dumps
set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_FILE_NAME r-tp0-${PROJECT_VERSION}-win64)
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)

# The installer: cmake --build build --target installer -> build/r-tp0-<version>-setup.exe (installer/r-tp0.nsi):
# per user, into %LOCALAPPDATA%\Programs\R-TP0, with a Start-menu entry and an uninstaller. The same files as the zip.
find_program(MAKENSIS makensis)
if(MAKENSIS)
    set(stage ${CMAKE_BINARY_DIR}/stage)
    add_custom_target(installer
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${stage}
        COMMAND ${CMAKE_COMMAND} --install ${CMAKE_BINARY_DIR} --prefix ${stage} --strip
        COMMAND ${MAKENSIS} -V2 -DVERSION=${PROJECT_VERSION} -DSTAGE=${stage}
                -DOUT=${CMAKE_BINARY_DIR}/r-tp0-${PROJECT_VERSION}-setup.exe ${CMAKE_SOURCE_DIR}/installer/r-tp0.nsi
        COMMENT "Building r-tp0-${PROJECT_VERSION}-setup.exe"
        VERBATIM)
    add_dependencies(installer r-tp0 r-tp0-bench)
    if(RTY_WHISPER)
        add_dependencies(installer whisper-engine)
    endif()
else()
    message(WARNING "makensis not found: no installer target (run ./bootstrap.sh --install)")
endif()
