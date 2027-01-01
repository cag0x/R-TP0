# The voice detector with its real model. Label gpu only to keep it off CI: whatever holds whisper.cpp needs vulkan-1.dll
# to start, which comes with a graphics driver.
rty_unit_test(silero whisper LABELS unit gpu)
target_sources(test_silero PRIVATE ../detector.cpp)
target_compile_definitions(
    test_silero
    PRIVATE RTY_VOICE_MODEL="${voice_model}" JFK_WAV="${CMAKE_SOURCE_DIR}/plugins/whisper/whisper.cpp/samples/jfk.wav"
)
