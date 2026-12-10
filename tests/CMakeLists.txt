# Tests. `ctest --test-dir build` runs them all; `-L unit` only the fast unit tests, `-L app` the ones that start the
# app on the Windows desktop (one at a time: it's single-instance), `-L gpu` the ones that need a Vulkan GPU.

# Unity (third_party/unity, MIT): the unit tests' framework. Command-line args let ctest run one test with -n.
add_library(unity STATIC ${CMAKE_SOURCE_DIR}/third_party/unity/src/unity.c)
target_include_directories(unity PUBLIC ${CMAKE_SOURCE_DIR}/third_party/unity/src ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(unity PUBLIC UNITY_USE_COMMAND_LINE_ARGS UNITY_INCLUDE_DOUBLE)

# rty_unit_test(<name> [libraries...] [LABELS <labels...>]): builds test_<name>.cpp and registers each of its
# RUN_TEST(...) as the ctest test <name>.<function>, labelled unit unless LABELS says otherwise (tests labelled app
# run one at a time). Unity's -n matches substrings, so no function name may contain another's.
function(rty_unit_test name)
    cmake_parse_arguments(T "" "" "LABELS" ${ARGN})
    if(NOT T_LABELS)
        set(T_LABELS unit)
    endif()
    set(src ${CMAKE_CURRENT_SOURCE_DIR}/test_${name}.cpp)
    add_executable(test_${name} ${src})
    target_link_libraries(test_${name} PRIVATE unity rty_core ${T_UNPARSED_ARGUMENTS})
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${src})  # new tests register on the next build
    file(STRINGS ${src} runs REGEX "RUN_TEST\\([A-Za-z0-9_]+\\)")
    set(names "")
    foreach(line IN LISTS runs)
        string(REGEX MATCH "RUN_TEST\\(([A-Za-z0-9_]+)\\)" _ "${line}")
        list(APPEND names ${CMAKE_MATCH_1})
    endforeach()
    if(NOT names)
        message(FATAL_ERROR "test_${name}.cpp has no RUN_TEST")
    endif()
    foreach(a IN LISTS names)
        foreach(b IN LISTS names)
            string(FIND "${b}" "${a}" at)
            if(NOT a STREQUAL b AND at GREATER -1)
                message(FATAL_ERROR "test_${name}.cpp: ${b} contains ${a}, so -n ${a} would run both")
            endif()
        endforeach()
        add_test(NAME ${name}.${a} COMMAND test_${name} -n ${a})
        set_tests_properties(${name}.${a} PROPERTIES LABELS "${T_LABELS}")
        if("app" IN_LIST T_LABELS)
            set_tests_properties(${name}.${a} PROPERTIES RUN_SERIAL ON)
        endif()
    endforeach()
endfunction()

rty_unit_test(render)
rty_unit_test(color)
rty_unit_test(download)
rty_unit_test(fields rty_host)
rty_unit_test(outputs)
target_sources(test_outputs PRIVATE ${CMAKE_SOURCE_DIR}/src/outputs/on_screen.cpp ${CMAKE_SOURCE_DIR}/src/outputs/router.cpp)
rty_unit_test(audio_file)
rty_unit_test(cfar)
rty_unit_test(glue)
rty_unit_test(settings)
rty_unit_test(hotkey)

add_subdirectory(plugins)

# The app driven over IPC (app_test.h): it finds r-tp0.exe and test-plugins next to build\tests.
rty_unit_test(app ws2_32 LABELS app)
target_sources(test_app PRIVATE ${CMAKE_SOURCE_DIR}/src/app/ipc.cpp)
target_compile_definitions(test_app PRIVATE RTY_VERSION="${PROJECT_VERSION}")

# Scripts that drive the real app over IPC. They run from WSL: the .exe is launched on the Windows desktop.
# crash.sh stays a script: it checks the crash report with the Linux toolchain (addr2line, tools/readdump.py).
add_test(NAME crash COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/crash.sh $<TARGET_FILE:r-tp0>)
set_tests_properties(crash PROPERTIES RUN_SERIAL TRUE LABELS app)  # starts the single-instance app
if(RTY_WHISPER)  # needs models\ggml-small-q5_1.bin (its cases are ignored without it) and a Vulkan GPU
    rty_unit_test(whisper ws2_32 LABELS app gpu)
    target_sources(test_whisper PRIVATE ${CMAKE_SOURCE_DIR}/src/app/ipc.cpp)
endif()
add_test(NAME bench COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/bench.sh $<TARGET_FILE:r-tp0-bench>)
set_tests_properties(bench PROPERTIES LABELS gpu)
# A plugin built on its own with `make plugin <path>`, as an outside plugin author would (tests/plugins/echo_output/plugin.mk).
add_test(NAME build_plugin COMMAND make -C ${CMAKE_SOURCE_DIR} --no-print-directory BUILD=${CMAKE_BINARY_DIR}
         echo_output-check)
set_tests_properties(build_plugin PROPERTIES LABELS build)
