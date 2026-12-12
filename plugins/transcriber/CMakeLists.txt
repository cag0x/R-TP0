# The transcriber output plugin: while recording, the transcript as files (subtitles, text, documents).
# miniz (third_party/miniz, MIT) zips the .docx. Its own CMake makes miniz_export.h; static, nothing to export.
set(MINIZ ${RTY_ROOT}/third_party/miniz)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/miniz/miniz_export.h "#pragma once\n#define MINIZ_EXPORT\n")
add_library(transcriber_miniz STATIC ${MINIZ}/miniz.c ${MINIZ}/miniz_tdef.c ${MINIZ}/miniz_tinfl.c ${MINIZ}/miniz_zip.c)
target_include_directories(transcriber_miniz PUBLIC ${MINIZ} ${CMAKE_CURRENT_BINARY_DIR}/miniz)
set_target_properties(transcriber_miniz PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(transcriber_miniz PRIVATE -w)  # third-party code: its warnings aren't ours to fix

rty_add_plugin(transcriber KIND output VERSION 1.0.0 LICENSE MIT
    DISPLAY_NAME "Save to a file"
    DESCRIPTION "Writes everything said to a file, with times."
    ICON E8A5
    SOURCES transcriber.cpp transcript.cpp)
target_include_directories(transcriber PRIVATE ${RTY_ROOT}/third_party/json/single_include ${RTY_ROOT}/third_party/inja/single_include)
target_link_libraries(transcriber PRIVATE transcriber_miniz shell32 ole32 uuid)

# Its own tests, in the main build only (`make plugin <path>` builds a plugin without the test helpers).
if(COMMAND rty_unit_test)
    add_subdirectory(tests)
endif()
