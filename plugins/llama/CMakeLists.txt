# rty-llama.dll: llama.cpp (submodule, pinned) for r-tp0-bench's second step (--text-model), built next to the bench,
# and llama-translator.dll, the translator plugin (#87). Neither is shipped yet.
#
# llama.cpp and whisper.cpp each bring ggml. Both are pinned to versions with the same ggml, so that it and its Vulkan
# shaders, the slow part of the build, are compiled once (by plugins/whisper) and linked into both DLLs. Each DLL still
# has a copy of its own, with its own state. Update the two submodules together; the check below compares their ggml.
if(NOT TARGET ggml)
    message(FATAL_ERROR "plugins/llama uses the ggml of plugins/whisper: turn RTY_WHISPER on, or RTY_LLAMA off")
endif()
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/llama.cpp/CMakeLists.txt)
    message(FATAL_ERROR "llama.cpp isn't checked out. Run:\n  git submodule update --init plugins/llama/llama.cpp")
endif()
file(GLOB_RECURSE ggml_files RELATIVE ${CMAKE_SOURCE_DIR}/plugins/whisper/whisper.cpp/ggml
     ${CMAKE_SOURCE_DIR}/plugins/whisper/whisper.cpp/ggml/include/*.h
     ${CMAKE_SOURCE_DIR}/plugins/whisper/whisper.cpp/ggml/src/*)
foreach(file IN LISTS ggml_files)
    file(SHA256 ${CMAKE_SOURCE_DIR}/plugins/whisper/whisper.cpp/ggml/${file} theirs)
    set(ours "")
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/llama.cpp/ggml/${file})
        file(SHA256 ${CMAKE_CURRENT_SOURCE_DIR}/llama.cpp/ggml/${file} ours)
    endif()
    if(NOT ours STREQUAL theirs)
        message(FATAL_ERROR "whisper.cpp and llama.cpp have different ggml versions (${file}): pin two that match")
    endif()
endforeach()

foreach(part COMMON TESTS TOOLS EXAMPLES SERVER APP UI)
    set(LLAMA_BUILD_${part} OFF CACHE BOOL "" FORCE)
endforeach()
set(LLAMA_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
add_subdirectory(llama.cpp EXCLUDE_FROM_ALL)

add_library(rty-llama SHARED llama_text.cpp runner.cpp)
target_link_libraries(rty-llama PRIVATE rty_core llama)
set_target_properties(rty-llama PROPERTIES PREFIX "" RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# The translator plugin (#87): the same runner, as a plugin of kind translator. Not shipped yet (the installer is
# part 3c); built into build/plugins, so the app finds it.
rty_add_plugin(llama-translator KIND translator VERSION 1.0.0 LICENSE MIT DISPLAY_NAME "Translation"
    DESCRIPTION "Translates what is said into another language, on this PC." ICON E8C1
    SOURCES translator.cpp prompt.cpp runner.cpp)
target_link_libraries(llama-translator PRIVATE llama)

if(COMMAND rty_unit_test)
    add_subdirectory(tests)
endif()
