# Unit tests for the core, the plugins and the cross-module tests: Unity and rty_unit_test(). Included once by the root
# CMakeLists.txt, before any module, so a plugin's tests folder can use it too.
include_guard(GLOBAL)
# Unity (third_party/unity, MIT): the unit tests' framework. Command-line args let ctest run one test with -n.
add_library(unity STATIC ${CMAKE_SOURCE_DIR}/third_party/unity/src/unity.c)
target_include_directories(unity PUBLIC ${CMAKE_SOURCE_DIR}/third_party/unity/src ${CMAKE_SOURCE_DIR}/core/tests)  # rty_test.h, app_test.h
target_compile_definitions(unity PUBLIC UNITY_USE_COMMAND_LINE_ARGS UNITY_INCLUDE_DOUBLE)

# rty_unit_test(<name> [libraries...] [LABELS <labels...>]): builds test_<name>.cpp and registers each of its
# RUN_TEST(...) as the ctest test <name>.<function>, labelled unit unless LABELS says otherwise (tests labelled app
# run one at a time). Unity's -n matches substrings, so no function name may contain another's.
# Tests labelled only unit are headless; their programs are listed in ci-tests.txt in the folder's build directory,
# which is what CI's Windows test jobs run (tools/run_tests.sh).
function(rty_unit_test name)
    cmake_parse_arguments(T "" "" "LABELS" ${ARGN})
    if(NOT T_LABELS)
        set(T_LABELS unit)
    endif()
    set(src ${CMAKE_CURRENT_SOURCE_DIR}/test_${name}.cpp)
    add_executable(test_${name} ${src})
    target_link_libraries(test_${name} PRIVATE unity rty_core ${T_UNPARSED_ARGUMENTS})
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${src})  # new tests register on the next build
    file(READ ${src} source)
    string(REGEX MATCHALL "RUN_TEST\\([A-Za-z0-9_]+\\)" runs "${source}")  # every one, several to a line too
    set(names "")
    foreach(run IN LISTS runs)
        string(REGEX REPLACE "RUN_TEST\\(([A-Za-z0-9_]+)\\)" "\\1" run "${run}")
        list(APPEND names ${run})
    endforeach()
    get_directory_property(listed RTY_CI_LIST)
    if(NOT listed)  # first test of this folder: start its list afresh
        file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/ci-tests.txt "")
        set_directory_properties(PROPERTIES RTY_CI_LIST ON)
    endif()
    if(T_LABELS STREQUAL "unit")
        file(APPEND ${CMAKE_CURRENT_BINARY_DIR}/ci-tests.txt "test_${name}.exe\n")
    endif()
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
