# The app icon, build/generated/r-tp0.ico, made from the logo (assets/logo/) when building; no binaries in git.
# rsvg-convert renders c2-16.svg (drawn for 16 px) at 16 and c2.svg at the other sizes; tools/make_ico.py packs them.
# core/src/rty/app/app.rc holds it, and the installer and uninstaller use it (installer/r-tp0.nsi).
# The tray icon's states (warning, error, update; greta's #54 "Status on the tray icon") get one .ico each,
# r-tp0-<state>.ico: c2-16-<state>.svg at 16 px, c2-24-<state>.svg (with the sign) at 20, 24 and 32 px.
find_program(RSVG_CONVERT rsvg-convert REQUIRED) # librsvg2-bin: a build tool only (bootstrap.sh)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(logo ${CMAKE_SOURCE_DIR}/assets/logo)

# Makes an .ico: svg16 rendered at 16 px, svg at the other sizes, packed by tools/make_ico.py.
function(rty_ico ico name svg16 svg)
    set(pngs)
    set(cmds)
    foreach(size ${ARGN})
        set(from ${svg})
        if(size EQUAL 16)
            set(from ${svg16})
        endif()
        set(png ${CMAKE_BINARY_DIR}/generated/icon/${name}-${size}.png)
        list(APPEND pngs ${png})
        list(
            APPEND cmds
            COMMAND
            ${RSVG_CONVERT}
            -w
            ${size}
            -h
            ${size}
            -o
            ${png}
            ${from}
        )
    endforeach()
    get_filename_component(file ${ico} NAME)
    add_custom_command(
        OUTPUT ${ico}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/generated/icon ${cmds}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/make_ico.py ${ico} ${pngs}
        DEPENDS ${svg} ${svg16} ${CMAKE_SOURCE_DIR}/tools/make_ico.py
        COMMENT "Making ${file} from assets/logo"
        VERBATIM
    )
endfunction()

set(RTY_ICON ${CMAKE_BINARY_DIR}/generated/r-tp0.ico)
set(RTY_ICON_SIZES
    16
    20
    24
    32
    40
    48
    64
    256
)
rty_ico(${RTY_ICON} app ${logo}/c2-16.svg ${logo}/c2.svg ${RTY_ICON_SIZES})
add_custom_target(icon DEPENDS ${RTY_ICON})

set(RTY_TRAY_ICONS)
foreach(state warning error update)
    set(ico ${CMAKE_BINARY_DIR}/generated/r-tp0-${state}.ico)
    rty_ico(${ico} ${state} ${logo}/c2-16-${state}.svg ${logo}/c2-24-${state}.svg 16 20 24 32)
    list(APPEND RTY_TRAY_ICONS ${ico})
endforeach()
