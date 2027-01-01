# Cross-module tests: the core with a plugin, several plugins, or the whole repository. A module's own tests live with
# it (core/tests, plugins/<name>). rty_unit_test() and Unity come from core/tests/CMakeLists.txt.
if(RTY_WHISPER)  # needs models\ggml-small-q5_1.bin (its cases are ignored without it) and a Vulkan GPU
    rty_unit_test(whisper ws2_32 LABELS app gpu)
    target_sources(test_whisper PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/ipc.cpp)
endif()
if(TARGET rty-llama)  # whisper.cpp and llama.cpp in one process; needs models of both (ignored without) and the GPU
    rty_unit_test(text_model rty_host LABELS gpu)
endif()
rty_unit_test(vrchat_osc ws2_32 LABELS app)  # the chatbox plugin in the app, packets caught on a local port
target_sources(test_vrchat_osc PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/ipc.cpp
                                       ${CMAKE_SOURCE_DIR}/plugins/vrchat-osc/chatbox.cpp)
rty_unit_test(examples ws2_32 LABELS app)  # the example plugins (examples/) in the app
target_sources(test_examples PRIVATE ${CMAKE_SOURCE_DIR}/core/src/rty/app/ipc.cpp)
add_test(NAME bench COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/bench.sh $<TARGET_FILE:r-tp0-bench>)
set_tests_properties(bench PROPERTIES LABELS gpu)
# The example plugin built on its own with `make plugin <path>`, as an outside plugin author would (examples/hello-world/plugin.mk).
add_test(NAME build_plugin COMMAND make -C ${CMAKE_SOURCE_DIR} --no-print-directory BUILD=${CMAKE_BINARY_DIR}
         hello-world-check)
set_tests_properties(build_plugin PROPERTIES LABELS build)
# The jank metrics' self-test (python3 only, no GPU): unit for `-L unit`, build so CI's Linux build job runs it.
add_test(NAME jank COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tools/baseline/jank.py)
set_tests_properties(jank PROPERTIES LABELS "unit;build")
# The baseline's distributions and bootstrap intervals (tools/baseline/stats.py, standard library only), likewise.
add_test(NAME baseline_stats COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tools/baseline/stats.py)
set_tests_properties(baseline_stats PROPERTIES LABELS "unit;build")
# The baseline's fixed tuning / test split (tools/baseline/split.py), likewise.
add_test(NAME baseline_split COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tools/baseline/split.py --self-test)
set_tests_properties(baseline_split PROPERTIES LABELS "unit;build")
# The signal tools (tools/signals.py), with numpy and soundfile from build/venv (bootstrap.sh), likewise.
add_test(NAME signals COMMAND ${CMAKE_BINARY_DIR}/venv/bin/python -I ${CMAKE_SOURCE_DIR}/tools/signals.py --self-test)
set_tests_properties(signals PROPERTIES LABELS "unit;build")
# The samples of docs/pages/debugging.md: the bench, its trace, the viewer and tools/signals.py (unit only: it runs
# r-tp0-bench.exe, so not in CI's Linux build).
add_test(NAME debugging_docs COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/debugging.sh $<TARGET_FILE:r-tp0-bench>
                                     ${CMAKE_BINARY_DIR}/venv/bin/python)
set_tests_properties(debugging_docs PROPERTIES LABELS unit)
# The Python client for results (tools/results) closes its connection when it ends, likewise.
add_test(NAME results_client COMMAND python3 -I ${CMAKE_CURRENT_SOURCE_DIR}/results_client.py)
set_tests_properties(results_client PROPERTIES LABELS "unit;build")
# CLAUDE.md names only paths and make targets that exist (tools/check_claude_md.py), likewise.
add_test(NAME claude_md COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tools/check_claude_md.py ${CMAKE_SOURCE_DIR})
set_tests_properties(claude_md PROPERTIES LABELS "unit;build")
# Every IPC command the app registers has a row in docs/pages/ipc.md (tools/check_ipc_docs.py, #281), likewise.
add_test(NAME ipc_docs COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tools/check_ipc_docs.py ${CMAKE_SOURCE_DIR})
set_tests_properties(ipc_docs PROPERTIES LABELS "unit;build")
# Which CI jobs a pull request's changed files need (tools/ci_changes.py, #358), likewise.
add_test(NAME ci_changes COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tools/ci_changes.py --self-test)
set_tests_properties(ci_changes PROPERTIES LABELS "unit;build")
# The app icon holds every size the design asks for (cmake/Icon.cmake, tools/make_ico.py).
add_test(NAME icon COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tools/make_ico.py --check ${RTY_ICON} ${RTY_ICON_SIZES})
set_tests_properties(icon PROPERTIES LABELS "unit;build")
