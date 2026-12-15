# The app icon, build/generated/r-tp0.ico, made from the logo (assets/logo/) when building; no binaries in git.
# rsvg-convert renders c2-16.svg (drawn for 16 px) at 16 and c2.svg at the other sizes; tools/make_ico.py packs them.
# core/src/rty/app/app.rc holds it, and the installer and uninstaller use it (installer/r-tp0.nsi).
# The tray icon's states (warning, error, update; greta's #54 "Status on the tray icon") get one .ico each,
# r-tp0-<state>.ico: c2-16-<state>.svg at 16 px, c2-24-<state>.svg (with the sign) at 20, 24 and 32 px.
find_program(RSVG_CONVERT rsvg-convert REQUIRED)  # librsvg2-bin: a build tool only (bootstrap.sh)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(RTY_ICON ${CMAKE_BINARY_DIR}/generated/r-tp0.ico)
set(logo ${CMAKE_SOURCE_DIR}/assets/logo)
set(pngs)
set(cmds)
set(RTY_ICON_SIZES 16 20 24 32 40 48 64 256)
foreach(size ${RTY_ICON_SIZES})
    set(svg ${logo}/c2.svg)
    if(size EQUAL 16)
        set(svg ${logo}/c2-16.svg)
    endif()
    set(png ${CMAKE_BINARY_DIR}/generated/icon/${size}.png)
    list(APPEND pngs ${png})
    list(APPEND cmds COMMAND ${RSVG_CONVERT} -w ${size} -h ${size} -o ${png} ${svg})
endforeach()
add_custom_command(OUTPUT ${RTY_ICON}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/generated/icon
    ${cmds}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/make_ico.py ${RTY_ICON} ${pngs}
    DEPENDS ${logo}/c2.svg ${logo}/c2-16.svg ${CMAKE_SOURCE_DIR}/tools/make_ico.py
    COMMENT "Making r-tp0.ico from assets/logo"
    VERBATIM)
add_custom_target(icon DEPENDS ${RTY_ICON})

set(RTY_TRAY_ICONS)
foreach(state warning error update)
    set(ico ${CMAKE_BINARY_DIR}/generated/r-tp0-${state}.ico)
    set(pngs)
    set(cmds)
    foreach(size 16 20 24 32)
        set(svg ${logo}/c2-24-${state}.svg)
        if(size EQUAL 16)
            set(svg ${logo}/c2-16-${state}.svg)
        endif()
        set(png ${CMAKE_BINARY_DIR}/generated/icon/${state}-${size}.png)
        list(APPEND pngs ${png})
        list(APPEND cmds COMMAND ${RSVG_CONVERT} -w ${size} -h ${size} -o ${png} ${svg})
    endforeach()
    add_custom_command(OUTPUT ${ico}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/generated/icon
        ${cmds}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/make_ico.py ${ico} ${pngs}
        DEPENDS ${logo}/c2-16-${state}.svg ${logo}/c2-24-${state}.svg ${CMAKE_SOURCE_DIR}/tools/make_ico.py
        COMMENT "Making r-tp0-${state}.ico from assets/logo"
        VERBATIM)
    list(APPEND RTY_TRAY_ICONS ${ico})
endforeach()
add_custom_target(tray_icons DEPENDS ${RTY_TRAY_ICONS})
