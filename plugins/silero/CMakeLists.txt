# The voice detector plugin (#65): Silero VAD decides what is speech, so a voice is heard however loud the sound behind
# it (#173). It runs on whisper.cpp's VAD code, on the processor (about 0.3 % of one core).
rty_add_plugin(silero KIND detector VERSION 6.2.0 LICENSE MIT DISPLAY_NAME "Voice model"
    DESCRIPTION "Hears voices, also under loud game sound or music." ICON EFA9 SOURCES plugin.cpp detector.cpp)
target_link_libraries(silero PRIVATE whisper)
# Its model, Silero VAD v6.2.0 (0.9 MB, MIT), built into the DLL. "for-tests" is only whisper.cpp's name for its copy:
# it is the full model.
set(voice_model ${CMAKE_SOURCE_DIR}/plugins/whisper/whisper.cpp/models/for-tests-silero-v6.2.0-ggml.bin)
target_compile_definitions(silero PRIVATE RTY_VOICE_MODEL="${voice_model}")
set_property(SOURCE detector.cpp APPEND PROPERTY OBJECT_DEPENDS ${voice_model})

# Its own tests, in the main build only (`make plugin <path>` builds a plugin without the test helpers).
if(COMMAND rty_unit_test)
    add_subdirectory(tests)
endif()
