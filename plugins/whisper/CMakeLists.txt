# The whisper engine plugin: whisper.cpp (submodule, pinned) with ggml's Vulkan backend, built into one DLL.
#
# Prerequisites, declared here:
# - Vulkan headers, SPIR-V headers and glslc from Debian (bootstrap.sh installs them).
# - A MinGW import library for vulkan-1.dll, generated from the Windows Vulkan runtime that GPU drivers install, or,
#   without Windows (CI), from the exports of Debian's Vulkan loader: the same Khronos loader and entry points (the
#   plugin imports only vkGetInstanceProcAddr and a few others; the rest is looked up at run time).
# - The models are not built in: the catalog (whisper_engine.cpp) says where `--fetch` gets them.

set(RTY_VULKAN_DLL /mnt/c/Windows/System32/vulkan-1.dll CACHE FILEPATH "Windows' vulkan-1.dll, for its import library")
set(vulkan_lib ${CMAKE_CURRENT_BINARY_DIR}/libvulkan-1.a)
if(NOT EXISTS ${vulkan_lib})
    find_program(RTY_DLLTOOL x86_64-w64-mingw32-dlltool REQUIRED)
    if(EXISTS ${RTY_VULKAN_DLL})
        find_program(RTY_GENDEF gendef REQUIRED)
        execute_process(COMMAND ${RTY_GENDEF} - ${RTY_VULKAN_DLL} OUTPUT_FILE ${CMAKE_CURRENT_BINARY_DIR}/vulkan-1.def
                        RESULT_VARIABLE failed ERROR_QUIET)
    else()
        set(RTY_LINUX_VULKAN /usr/lib/x86_64-linux-gnu/libvulkan.so.1)  # not find_library: that searches MinGW's root
        if(NOT EXISTS ${RTY_LINUX_VULKAN})
            message(FATAL_ERROR "No ${RTY_VULKAN_DLL} and no Debian libvulkan: install a GPU driver with Vulkan on "
                                "Windows, or run ./bootstrap.sh --install")
        endif()
        message(STATUS "Vulkan import library from ${RTY_LINUX_VULKAN}'s exports (no ${RTY_VULKAN_DLL})")
        execute_process(COMMAND nm -D --defined-only ${RTY_LINUX_VULKAN} OUTPUT_VARIABLE symbols RESULT_VARIABLE failed)
        string(REGEX MATCHALL " T vk[A-Za-z0-9_]+" exports "${symbols}")
        list(TRANSFORM exports REPLACE " T " "")
        list(JOIN exports "\n" exports)
        file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/vulkan-1.def "LIBRARY vulkan-1.dll\nEXPORTS\n${exports}\n")
    endif()
    if(NOT failed)
        execute_process(COMMAND ${RTY_DLLTOOL} -d ${CMAKE_CURRENT_BINARY_DIR}/vulkan-1.def -l ${vulkan_lib}
                        RESULT_VARIABLE failed)
    endif()
    if(failed)
        message(FATAL_ERROR "Couldn't make the Vulkan import library from ${RTY_VULKAN_DLL}")
    endif()
endif()
# Debian's Vulkan and SPIR-V headers live in /usr/include, but that folder can't go on a MinGW include path: its
# Linux libc headers would replace MinGW's. So only their folders are linked into a staging include dir.
set(vk_include ${CMAKE_CURRENT_BINARY_DIR}/vk-include)
foreach(dir vulkan vk_video spirv)
    if(NOT EXISTS /usr/include/${dir})
        message(FATAL_ERROR "No /usr/include/${dir}: run ./bootstrap.sh --install")
    endif()
    file(MAKE_DIRECTORY ${vk_include})
    file(CREATE_LINK /usr/include/${dir} ${vk_include}/${dir} SYMBOLIC)
endforeach()
# ggml asks for SPIRV-Headers' CMake package, whose target would add /usr/include again: give it one on the staging dir.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/spirv/SPIRV-HeadersConfig.cmake
     "if(NOT TARGET SPIRV-Headers::SPIRV-Headers)\n"
     "  add_library(SPIRV-Headers::SPIRV-Headers INTERFACE IMPORTED)\n"
     "  set_target_properties(SPIRV-Headers::SPIRV-Headers PROPERTIES INTERFACE_INCLUDE_DIRECTORIES ${vk_include})\n"
     "endif()\n")
set(Vulkan_LIBRARY ${vulkan_lib} CACHE FILEPATH "" FORCE)
set(Vulkan_INCLUDE_DIR ${vk_include} CACHE PATH "" FORCE)
set(Vulkan_GLSLC_EXECUTABLE /usr/bin/glslc CACHE FILEPATH "" FORCE)
set(SPIRV-Headers_DIR ${CMAKE_CURRENT_BINARY_DIR}/spirv CACHE PATH "" FORCE)

set(GGML_VULKAN ON CACHE BOOL "" FORCE)
# Runs on other people's CPUs, not just the build machine's: x86-64-v3 (AVX2, FMA, F16C; CPUs from ~2013 on).
# whisper_engine.cpp refuses to load a model on a CPU without them rather than crash.
set(GGML_NATIVE OFF CACHE BOOL "" FORCE)
foreach(feature AVX AVX2 FMA F16C BMI2)
    set(GGML_${feature} ON CACHE BOOL "" FORCE)
endforeach()
set(GGML_OPENMP OFF CACHE BOOL "" FORCE)  # ggml's own thread pool: OpenMP would need libgomp-1.dll shipped
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_SERVER OFF CACHE BOOL "" FORCE)
set(WHISPER_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
add_subdirectory(whisper.cpp EXCLUDE_FROM_ALL)

rty_add_plugin(whisper-engine KIND engine VERSION 1.9.6 LICENSE MIT
    DISPLAY_NAME "Whisper speech model"
    DESCRIPTION "Turns speech into text, in 99 languages."
    ICON E720
    SOURCES whisper_engine.cpp)
target_link_libraries(whisper-engine PRIVATE whisper)

# Its own tests, in the main build only (`make plugin <path>` builds a plugin without the test helpers).
if(COMMAND rty_unit_test)
    add_subdirectory(tests)
endif()
