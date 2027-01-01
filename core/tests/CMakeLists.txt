# The core's tests (cross-module ones are in tests/). `ctest --test-dir build` runs them all; `-L unit` only the fast
# unit tests, `-L app` the ones that start the app on the Windows desktop (one at a time: it's single-instance),
# `-L gpu` the ones that need a Vulkan GPU, `-L device` the ones that need a real audio device. rty_unit_test() is in cmake/RtyTest.cmake.

rty_unit_test(render)
rty_unit_test(color)
rty_unit_test(anchors)
rty_unit_test(place)
rty_unit_test(download ws2_32)
rty_unit_test(fields rty_plugins)
rty_unit_test(loader rty_plugins)
rty_unit_test(translation rty_pipeline)
rty_unit_test(commands rty_app)
rty_unit_test(outputs rty_app)
rty_unit_test(audio_file)
rty_unit_test(device_watch)
rty_unit_test(capture_worker)
rty_unit_test(cfar)
rty_unit_test(clips)
rty_unit_test(glue)
rty_unit_test(graph_store rty_graphs)
target_compile_options(test_graph_store PRIVATE -Wno-mismatched-new-delete)  # its counting operator new is malloc
rty_unit_test(settings)
rty_unit_test(lang)
rty_unit_test(presets)
rty_unit_test(setups rty_app)
rty_unit_test(find rty_app)
rty_unit_test(pill rty_app)
rty_unit_test(warnings rty_app)
rty_unit_test(tray_status rty_app)
rty_unit_test(plotter rty_graphs)
rty_unit_test(hotkey)
rty_unit_test(prompt rty_bench)
rty_unit_test(report rty_app)
rty_unit_test(overlay rty_app)
rty_unit_test(page rty_app comctl32 dwmapi uxtheme)
rty_unit_test(pipeline rty_app)

# The IPC server and client on the app's port, without the app (issue #52: a refused connection's reply).
rty_unit_test(ipc rty_app ws2_32)

add_subdirectory(plugins)

# The app driven over IPC (app_test.h): it finds r-tp0.exe and test-plugins next to build\tests.
rty_unit_test(app rty_app ws2_32 oleacc oleaut32 ole32 LABELS app DEVICE test_capture_loopback test_devices_by_driver test_listening_and_lost_device)
# Model downloads in the app, from a test server inside the test (http_server.h).
rty_unit_test(app_download rty_app ws2_32 LABELS app)
# Ready-made setups in the app, with the shipped plugins.
rty_unit_test(app_setups rty_app ws2_32 LABELS app)
# The first run, walked over IPC.
rty_unit_test(app_firstrun rty_app ws2_32 LABELS app)

# Scripts that drive the real app over IPC. They run from WSL: the .exe is launched on the Windows desktop.
# crash.sh stays a script: it checks the crash report with the Linux toolchain (addr2line, tools/readdump.py).
add_test(NAME crash COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/crash.sh $<TARGET_FILE:r-tp0>)
set_tests_properties(crash PROPERTIES RUN_SERIAL TRUE LABELS app)  # starts the single-instance app
