# The transcriber's own tests: cue timing and the file formats (transcript.h), without files or threads.
rty_unit_test(transcript)
target_sources(test_transcript PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../transcript.cpp)
target_link_libraries(test_transcript PRIVATE rty::inja)
target_link_libraries(test_transcript PRIVATE transcriber_miniz)

# In the real app over IPC (app_test.h), with the shipped plugins; rty_unit_test puts it in build\tests, by r-tp0.exe.
rty_unit_test(transcriber_app ws2_32 LABELS app)
target_sources(test_transcriber_app PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/ipc.cpp)
