# rty_app: all of r-tp0.exe but main.cpp, as a library, so that the tests link what they test instead of compiling
# app sources again. Its parts without a window (setups, find, pill, warnings, tray_status, commands) need no desktop.
add_library(rty_app STATIC
    setups.cpp
    find.cpp
    pill.cpp
    warnings.cpp
    tray_status.cpp
    commands.cpp
    ipc.cpp
    ipc_results.cpp
    settings_window.cpp
    report_window.cpp
    report.cpp
    about_page.cpp
    plugins_page.cpp
    first_run.cpp
    debug_window.cpp
    shell.cpp
    tray.cpp
    overlay.cpp
    color_picker.cpp
    screenshot.cpp
    crash.cpp
    controls.cpp
    home_page.cpp
    model_page.cpp
    plugin_page.cpp
    subtitles_page.cpp
    outputs_page.cpp
    find_box.cpp
    pipeline.cpp
    pipeline_commands.cpp
    plugin_commands.cpp
    ../outputs/on_screen.cpp  # the on-screen subtitle and the router: the app's own outputs (plugins are DLLs)
    ../outputs/router.cpp
)
target_link_libraries(rty_app PUBLIC rty_pipeline rty_graphs rty::version
    rty::json  # IPC result streams speak JSON
    user32 shell32 ws2_32 comctl32 dwmapi uxtheme advapi32 dbghelp ole32 uuid)
