# The core's tests (cross-module ones are in tests/). `ctest --test-dir build` runs them all; `-L unit` only the fast
# unit tests, `-L app` the ones that start the app on the Windows desktop (one at a time: it's single-instance),
# `-L gpu` the ones that need a Vulkan GPU, `-L device` the ones that need a real audio device. rty_unit_test() is in cmake/RtyTest.cmake.

rty_unit_test(render)
rty_unit_test(color)
rty_unit_test(anchors)
rty_unit_test(place)
rty_unit_test(download ws2_32)
rty_unit_test(fields rty_host)
rty_unit_test(loader rty_host)
rty_unit_test(commands rty_host)
rty_unit_test(outputs)
target_sources(test_outputs PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/outputs/on_screen.cpp ${CMAKE_SOURCE_DIR}/core/src/rty/outputs/router.cpp)
rty_unit_test(audio_file)
rty_unit_test(device_watch)
rty_unit_test(capture_worker)
rty_unit_test(cfar)
rty_unit_test(clips)
rty_unit_test(glue)
rty_unit_test(graph_store rty_host)
rty_unit_test(settings)
rty_unit_test(lang)
rty_unit_test(presets)
rty_unit_test(setups rty_host)
rty_unit_test(find rty_host)
rty_unit_test(pill rty_host)
rty_unit_test(warnings rty_host)
rty_unit_test(tray_status rty_host)
rty_unit_test(plotter rty_host)
rty_unit_test(hotkey)
rty_unit_test(prompt)
target_sources(test_prompt PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/bench/prompt.cpp)
rty_unit_test(report)
target_sources(test_report PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/report.cpp)
rty_unit_test(overlay)
target_sources(test_overlay PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/overlay.cpp)
rty_unit_test(page rty_host comctl32 dwmapi uxtheme)
target_sources(test_page PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/controls.cpp ${CMAKE_SOURCE_DIR}/core/src/rty/app/shell.cpp)
rty_unit_test(pipeline)
target_sources(test_pipeline PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/pipeline.cpp)

# The IPC server and client on the app's port, without the app (issue #52: a refused connection's reply).
rty_unit_test(ipc ws2_32)
target_sources(test_ipc PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/ipc.cpp)

add_subdirectory(plugins)

# The app driven over IPC (app_test.h): it finds r-tp0.exe and test-plugins next to build\tests.
rty_unit_test(app ws2_32 oleacc oleaut32 ole32 LABELS app DEVICE test_capture_loopback test_devices_by_driver test_listening_and_lost_device)
target_sources(test_app PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/ipc.cpp)
target_compile_definitions(test_app PRIVATE RTY_VERSION="${PROJECT_VERSION}")
# Model downloads in the app, from a test server inside the test (http_server.h).
rty_unit_test(app_download ws2_32 LABELS app)
target_sources(test_app_download PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/ipc.cpp)
# Ready-made setups in the app, with the shipped plugins.
rty_unit_test(app_setups ws2_32 LABELS app)
target_sources(test_app_setups PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/ipc.cpp)
# The first run, walked over IPC.
rty_unit_test(app_firstrun ws2_32 LABELS app)
target_sources(test_app_firstrun PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/ipc.cpp)

# Scripts that drive the real app over IPC. They run from WSL: the .exe is launched on the Windows desktop.
# crash.sh stays a script: it checks the crash report with the Linux toolchain (addr2line, tools/readdump.py).
add_test(NAME crash COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/crash.sh $<TARGET_FILE:r-tp0>)
set_tests_properties(crash PROPERTIES RUN_SERIAL TRUE LABELS app)  # starts the single-instance app
