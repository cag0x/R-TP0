# rty_add_plugin(<name> KIND engine|output|detector|denoiser|translator VERSION <v> LICENSE <l>
#                [DISPLAY_NAME <plain name>] [DESCRIPTION <one plain sentence>] [ICON <Segoe Fluent Icons glyph, hex>]
#                [SHIPPED] SOURCES <files...>)
# Builds <name>.dll into RTY_PLUGIN_OUTPUT_DIR (default: <build>/plugins) and generates its rty_plugin_info()
# export, stamped with the magic, ABI version and compiler, so plugin authors can't get them wrong.
# The plugin's sources define rty_plugin_create/destroy (and, for engines and translators,
# rty_plugin_models/model_count).
# SHIPPED puts it in the zip and the installer (global property RTY_SHIPPED_PLUGINS, read by cmake/Package.cmake).
include_guard(GLOBAL)
include(${CMAKE_CURRENT_LIST_DIR}/RtyCore.cmake)

function(rty_add_plugin name)
    # TEST_BREAK magic|abi|compiler: deliberately wrong stamps, for the loader's rejection tests only.
    cmake_parse_arguments(
        PARSE_ARGV 1
        P
        "SHIPPED"
        "KIND;VERSION;LICENSE;DISPLAY_NAME;DESCRIPTION;ICON;TEST_BREAK"
        "SOURCES"
    )
    if(
        NOT P_KIND MATCHES "^(engine|output|detector|denoiser|translator)$"
        OR NOT P_VERSION
        OR NOT P_LICENSE
        OR NOT P_SOURCES
    )
        message(
            FATAL_ERROR
            "rty_add_plugin(${name}): needs KIND engine|output|detector|denoiser|translator, VERSION, LICENSE and SOURCES"
        )
    endif()
    # As the loader's rty::plugins::valid_name(): it would reject the DLL.
    string(LENGTH "${name}" length)
    if(NOT name MATCHES "^[a-z][a-z0-9-]*$" OR length GREATER 40 OR name MATCHES "^(input|listening|shortcuts)$")
        message(
            FATAL_ERROR
            "rty_add_plugin(${name}): the name must be 1 to 40 lowercase letters, digits and -, starting with a letter, and not input, listening or shortcuts"
        )
    endif()
    foreach(text P_DISPLAY_NAME P_DESCRIPTION)
        if("${${text}}" MATCHES "[\"\\]")
            message(FATAL_ERROR "rty_add_plugin(${name}): ${text} may not hold \" or \\")
        endif()
    endforeach()
    if(P_ICON AND NOT P_ICON MATCHES "^[0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f]$")
        message(FATAL_ERROR "rty_add_plugin(${name}): ICON is a glyph code of 4 hex digits, e.g. E8BD")
    endif()
    set(RTY_DISPLAY_NAME ${P_DISPLAY_NAME})
    set(RTY_DESCRIPTION ${P_DESCRIPTION})
    set(RTY_ICON ${P_ICON})
    set(RTY_NAME ${name})
    set(RTY_VERSION ${P_VERSION})
    set(RTY_LICENSE ${P_LICENSE})
    string(SUBSTRING ${P_KIND} 0 1 first)
    string(TOUPPER ${first} first)
    string(SUBSTRING ${P_KIND} 1 -1 rest)
    set(RTY_KIND ${first}${rest}) # engine -> Engine, as in rty::plugins::Kind
    if(P_KIND MATCHES "^(engine|translator)$")
        set(RTY_HAS_MODELS 1)
    else()
        set(RTY_HAS_MODELS 0)
    endif()
    set(RTY_MAGIC "RTY_PLUGIN_MAGIC")
    set(RTY_ABI "rty::plugins::ABI_VERSION")
    set(RTY_COMPILER "__VERSION__")
    if(P_TEST_BREAK STREQUAL "magic")
        set(RTY_MAGIC "\"NOTRTY\"")
    elseif(P_TEST_BREAK STREQUAL "abi")
        set(RTY_ABI "rty::plugins::ABI_VERSION + 1")
    elseif(P_TEST_BREAK STREQUAL "compiler")
        set(RTY_COMPILER "\"some other compiler\"")
    endif()

    configure_file(${RTY_ROOT}/cmake/plugin_info.cpp.in ${CMAKE_CURRENT_BINARY_DIR}/${name}_info.cpp @ONLY)
    add_library(${name} SHARED ${P_SOURCES} ${CMAKE_CURRENT_BINARY_DIR}/${name}_info.cpp)
    target_link_libraries(${name} PRIVATE rty_core)
    if(NOT RTY_PLUGIN_OUTPUT_DIR)
        set(RTY_PLUGIN_OUTPUT_DIR ${CMAKE_BINARY_DIR}/plugins)
    endif()
    set_target_properties(${name} PROPERTIES PREFIX "" RUNTIME_OUTPUT_DIRECTORY ${RTY_PLUGIN_OUTPUT_DIR})
    if(P_SHIPPED)
        set_property(GLOBAL APPEND PROPERTY RTY_SHIPPED_PLUGINS ${name})
    endif()
endfunction()

# A plugin's own tests (its tests/ folder), in the main build only: `make plugin <path>` has no test helpers.
macro(rty_plugin_tests)
    if(COMMAND rty_unit_test)
        add_subdirectory(tests)
    endif()
endmacro()
