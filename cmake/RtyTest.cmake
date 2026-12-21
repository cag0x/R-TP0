# Unit tests for the core, the plugins and the cross-module tests: Unity and rty_unit_test(). Included once by the root
# CMakeLists.txt, before any module, so a plugin's tests folder can use it too.
include_guard(GLOBAL)
# Unity (third_party/unity, MIT): the unit tests' framework. Command-line args let ctest run one test with -n.
add_library(unity STATIC ${CMAKE_SOURCE_DIR}/third_party/unity/src/unity.c)
target_include_directories(unity PUBLIC ${CMAKE_SOURCE_DIR}/third_party/unity/src ${CMAKE_SOURCE_DIR}/core/tests)  # rty_test.h, app_test.h
target_compile_definitions(unity PUBLIC UNITY_USE_COMMAND_LINE_ARGS UNITY_INCLUDE_DOUBLE)

# rty_unit_test(<name> [libraries...] [LABELS <labels...>] [DEVICE <functions...>]): builds test_<name>.cpp, or every
# .cpp in the folder <name>/ if there is one, and registers each of its RUN_TEST(...) and RTY_APP_TEST(...) as the ctest
# test <name>.<function>, labelled unit unless LABELS says otherwise (tests labelled app run one at a time, and get
# their main() from app_main.cpp); the DEVICE functions also get the label device (they need a real audio device).
# Unity's -n matches substrings, so no function name may contain another's.
# Tests labelled only unit are headless; their programs are listed in ci-tests.txt in the folder's build directory.
# App tests that need neither a GPU nor a device are listed in ci-app-tests.txt, one "<program> -n <function>" a line.
# CI's Windows test jobs run those lists (tools/run_tests.sh).
function(rty_unit_test name)
    cmake_parse_arguments(T "" "" "LABELS;DEVICE" ${ARGN})
    if(NOT T_LABELS)
        set(T_LABELS unit)
    endif()
    set(src ${CMAKE_CURRENT_SOURCE_DIR}/test_${name}.cpp)
    if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${name})
        file(GLOB src CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${name}/*.cpp)
    endif()
    add_executable(test_${name} ${src})
    target_link_libraries(test_${name} PRIVATE unity rty_core ${T_UNPARSED_ARGUMENTS})
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${src})  # new tests register on the next build
    set(runs "")
    foreach(file IN LISTS src)
        file(READ ${file} source)
        string(REGEX MATCHALL "(RUN_TEST|RTY_APP_TEST)\\([A-Za-z0-9_]+\\)" found "${source}")  # several to a line too
        list(APPEND runs ${found})
    endforeach()
    set(names "")
    foreach(run IN LISTS runs)
        string(REGEX REPLACE ".*\\((.+)\\)" "\\1" run "${run}")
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
    # App tests find r-tp0.exe in their folder's parent (app_test.h): a plugin's go to build\tests, and the
    # ci-app-tests.txt there lists them too.
    set(app_dir ${CMAKE_CURRENT_BINARY_DIR})
    if("app" IN_LIST T_LABELS)
        target_sources(test_${name} PRIVATE ${CMAKE_SOURCE_DIR}/core/tests/app_main.cpp)
        target_link_libraries(test_${name} PRIVATE dbghelp)  # app_test.h dumps an app that hangs
        cmake_path(GET app_dir PARENT_PATH up)
        if(NOT up STREQUAL CMAKE_BINARY_DIR)
            set(app_dir ${CMAKE_BINARY_DIR}/tests)
            set_target_properties(test_${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${app_dir})
        endif()
        string(MAKE_C_IDENTIFIER "RTY_CI_APP_${app_dir}" started)
        get_property(done GLOBAL PROPERTY ${started})
        if(NOT done)  # first app test listed there: start the list afresh
            file(WRITE ${app_dir}/ci-app-tests.txt "")
            set_property(GLOBAL PROPERTY ${started} ON)
        endif()
    endif()
    if(NOT names)
        message(FATAL_ERROR "test_${name} has no RUN_TEST or RTY_APP_TEST")
    endif()
    foreach(a IN LISTS names)
        foreach(b IN LISTS names)
            string(FIND "${b}" "${a}" at)
            if(NOT a STREQUAL b AND at GREATER -1)
                message(FATAL_ERROR "test_${name}: ${b} contains ${a}, so -n ${a} would run both")
            endif()
        endforeach()
        set(labels ${T_LABELS})
        if(a IN_LIST T_DEVICE)  # needs a real audio device: CI's runners have none
            list(APPEND labels device)
        endif()
        add_test(NAME ${name}.${a} COMMAND test_${name} -n ${a})
        set_tests_properties(${name}.${a} PROPERTIES LABELS "${labels}")
        if("app" IN_LIST labels)
            set_tests_properties(${name}.${a} PROPERTIES RUN_SERIAL ON)
            if(NOT "gpu" IN_LIST labels AND NOT "device" IN_LIST labels)  # CI's app-tests job runs these, one by one
                file(APPEND ${app_dir}/ci-app-tests.txt "test_${name}.exe -n ${a}\n")
            endif()
        endif()
    endforeach()
endfunction()
