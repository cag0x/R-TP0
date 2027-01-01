# The whisper engine plugin: whisper.cpp (submodule, pinned) with ggml's Vulkan backend, built into one DLL.
#
# The Vulkan prerequisites and ggml's options are in cmake/Ggml.cmake. The models are not built in: the catalog
# (whisper_engine.cpp) says where `--fetch` gets them.
include(${RTY_ROOT}/cmake/Ggml.cmake)
set(WHISPER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_SERVER OFF CACHE BOOL "" FORCE)
set(WHISPER_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
add_subdirectory(whisper.cpp EXCLUDE_FROM_ALL)

rty_add_plugin(whisper-engine KIND engine VERSION 1.9.6 LICENSE MIT
    DISPLAY_NAME "Whisper speech model"
    DESCRIPTION "Turns speech into text, in 99 languages."
    ICON E720
    SHIPPED
    SOURCES whisper_engine.cpp
)
target_link_libraries(whisper-engine PRIVATE whisper)

rty_plugin_tests()
