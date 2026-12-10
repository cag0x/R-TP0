# The transcriber output plugin: while recording, the transcript as files (subtitles, text, documents).
rty_add_plugin(transcriber KIND output VERSION 1.0.0 LICENSE MIT SOURCES transcriber.cpp transcript.cpp)
target_include_directories(transcriber PRIVATE ${RTY_ROOT}/third_party/json/single_include)
target_link_libraries(transcriber PRIVATE shell32 ole32 uuid)

# Its own tests, in the main build only (`make plugin <path>` builds a plugin without the test helpers).
if(COMMAND rty_unit_test)
    add_subdirectory(tests)
endif()
