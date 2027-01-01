# The release: cmake --build build --target package -> build/r-tp0-<version>-win64.zip, holding the app,
# r-tp0-bench, the shipped plugins, LICENSE, README.md and THIRD_PARTY_NOTICES.txt. Models are not included: users
# download them (see the README).

# THIRD_PARTY_NOTICES.txt: the license of every library built into the binaries, from the libraries' own files. The
# MinGW-w64 runtime (CRT and winpthreads, linked statically) is covered by the toolchain's Debian copyright file.
# GCC's libstdc++ and libgcc are linked statically under the GCC Runtime Library Exception, which needs no notice.
set(RTY_MINGW_COPYRIGHT
    /usr/share/doc/mingw-w64-x86-64-dev/copyright
    CACHE FILEPATH
    "The MinGW-w64 runtime's license file, for THIRD_PARTY_NOTICES.txt"
)
set(notices ${CMAKE_BINARY_DIR}/THIRD_PARTY_NOTICES.txt)
set(text "R-TP0 ${PROJECT_VERSION} includes the following third-party software.\n")
macro(rty_notice title file)
    if(NOT EXISTS ${file})
        message(FATAL_ERROR "THIRD_PARTY_NOTICES: ${file} is missing (run ./bootstrap.sh)")
    endif()
    file(READ ${file} body)
    string(
        APPEND text
        "\n\n==============================================================================\n"
        "${title}\n==============================================================================\n\n${body}"
    )
endmacro()
if(RTY_WHISPER)
    rty_notice("whisper.cpp and ggml (whisper engine plugin), MIT" ${CMAKE_SOURCE_DIR}/plugins/whisper/whisper.cpp/LICENSE)
    rty_notice("Silero VAD, the voice model (silero plugin), MIT" ${CMAKE_SOURCE_DIR}/plugins/silero/licenses/silero-vad.txt)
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
get_property(RTY_SHIPPED_PLUGINS GLOBAL PROPERTY RTY_SHIPPED_PLUGINS) # rty_add_plugin(... SHIPPED)
install(TARGETS ${RTY_SHIPPED_PLUGINS} RUNTIME DESTINATION plugins)
# Python scripts for results over IPC (docs/pages/ipc.md): the client and its examples.
install(
    FILES
        ${CMAKE_SOURCE_DIR}/tools/results/r_tp0_results.py
        ${CMAKE_SOURCE_DIR}/tools/results/uppercase_proxy.py
        ${CMAKE_SOURCE_DIR}/tools/results/word_transcript.py
    DESTINATION scripts
)
install(FILES ${CMAKE_SOURCE_DIR}/LICENSE ${CMAKE_SOURCE_DIR}/README.md ${notices} DESTINATION .)

set(CPACK_STRIP_FILES ON) # debug info stays in the build's binaries, for tools/symbolize.sh on users' crash dumps
set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_FILE_NAME r-tp0-${PROJECT_VERSION}-win64)
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)

# The installer: cmake --build build --target installer -> build/r-tp0-<version>-setup.exe (installer/r-tp0.nsi):
# per user, into %LOCALAPPDATA%\Programs\R-TP0, with a Start-menu entry and an uninstaller. The same files as the zip.
find_program(MAKENSIS makensis)
if(MAKENSIS)
    # The welcome/finish and header images, from assets/logo/ at twice their size (the installer scales them to the
    # DPI): rsvg-convert renders PNG, Pillow (python3-pil, a build tool only) writes the 24-bit BMP NSIS needs.
    set(images)
    foreach(image welcome:328:628 header:300:114)
        string(REPLACE ":" ";" image ${image})
        list(GET image 0 name)
        list(GET image 1 w)
        list(GET image 2 h)
        set(png ${CMAKE_BINARY_DIR}/generated/installer/${name}.png)
        set(bmp ${CMAKE_BINARY_DIR}/generated/installer/${name}.bmp)
        add_custom_command(
            OUTPUT ${bmp}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/generated/installer
            COMMAND ${RSVG_CONVERT} -w ${w} -h ${h} -o ${png} ${CMAKE_SOURCE_DIR}/assets/logo/${name}-c2.svg
            COMMAND
                ${Python3_EXECUTABLE} -I -c
                "import sys; from PIL import Image; Image.open(sys.argv[1]).convert('RGB').save(sys.argv[2])" ${png}
                ${bmp}
            DEPENDS ${CMAKE_SOURCE_DIR}/assets/logo/${name}-c2.svg
            COMMENT "Making the installer's ${name} image"
            VERBATIM
        )
        list(APPEND images ${bmp})
    endforeach()
    add_custom_target(installer-images DEPENDS ${images})
    execute_process(COMMAND ${Python3_EXECUTABLE} -I -c "import PIL" RESULT_VARIABLE no_pil OUTPUT_QUIET ERROR_QUIET)
    if(no_pil)
        message(
            FATAL_ERROR
            "Pillow not found for ${Python3_EXECUTABLE}: the installer's images need it "
            "(run ./bootstrap.sh --install)"
        )
    endif()
    set(stage ${CMAKE_BINARY_DIR}/stage)
    add_custom_target(
        installer
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${stage}
        COMMAND ${CMAKE_COMMAND} --install ${CMAKE_BINARY_DIR} --prefix ${stage} --strip
        COMMAND
            ${MAKENSIS} -V2 -DVERSION=${PROJECT_VERSION} -DSTAGE=${stage} -DICON=${RTY_ICON}
            -DWELCOME_BMP=${CMAKE_BINARY_DIR}/generated/installer/welcome.bmp
            -DHEADER_BMP=${CMAKE_BINARY_DIR}/generated/installer/header.bmp
            -DOUT=${CMAKE_BINARY_DIR}/r-tp0-${PROJECT_VERSION}-setup.exe ${CMAKE_SOURCE_DIR}/installer/r-tp0.nsi
        COMMENT "Building r-tp0-${PROJECT_VERSION}-setup.exe"
        VERBATIM
    )
    add_dependencies(
        installer
        r-tp0
        r-tp0-bench
        icon
        installer-images
        ${RTY_SHIPPED_PLUGINS}
    )
else()
    message(WARNING "makensis not found: no installer target (run ./bootstrap.sh --install)")
endif()
