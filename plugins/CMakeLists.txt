# Shipped plugins, built into build/plugins next to the app. The whisper engine needs a Vulkan GPU driver on Windows.
# A plugin is shipped, in the zip and the installer, when its rty_add_plugin() says SHIPPED.
option(RTY_WHISPER "Build the whisper engine plugin (whisper.cpp + Vulkan; slow first build)" ON)
if(RTY_WHISPER)
    add_subdirectory(whisper)
    add_subdirectory(silero)  # the voice model: built on whisper.cpp
endif()
option(RTY_LLAMA "Build rty-llama.dll (llama.cpp + Vulkan), for r-tp0-bench --text-model; needs RTY_WHISPER" ON)
if(RTY_LLAMA AND RTY_WHISPER)
    add_subdirectory(llama)
endif()
add_subdirectory(vrchat-osc)  # the VRChat chatbox output
add_subdirectory(transcriber)  # the transcript as files
