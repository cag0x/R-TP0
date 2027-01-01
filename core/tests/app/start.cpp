// Starting, quitting and running beside other copies; the log and what outlives the app.
#include <thread>

#include "app_test.h"
#include "rty/plugins/plugin_api.h"

using app_test::send;
using app_test::start_app;

RTY_APP_TEST(test_starts_with_plugins) {
    EXPECT("err no running instance", "ping");
    start_app("start");
    EXPECT("ok " RTY_VERSION, "version");
    EXPECT("ok visible=1 topmost=1", "state");
    EXPECT_HAS("settings=hidden", "state");
    // First start: the hint, on the pill above the subtitle; the subtitle stays empty.
    EXPECT_HAS("ok kind=info text=R-TP0 is running. Press Ctrl+Alt+U to open Settings.", "pill");
    std::string state = send("state");
    TEST_ASSERT_TRUE_MESSAGE(state.size() >= 5 && state.compare(state.size() - 5, 5, "text=") == 0, state.c_str());
    EXPECT("ok page=home", "settings-page");  // opens on the user's settings, not the log
    std::string plugins = send("plugins");
    using rty::plugins::ABI_VERSION;  // bad-abi is built for the next one
    std::string bad_abi = "bad-abi.dll REJECTED built for plugin ABI " + std::to_string(ABI_VERSION + 1) +
                          ", this app needs " + std::to_string(ABI_VERSION);
    for (std::string want :
         {"echo-engine engine 1.0", "echo-output output 1.0", "level-detector detector 1.0", "noise-gate denoiser 1.0",
          "echo-translator translator 1.0", "bad-magic.dll REJECTED not an R-TP0 plugin (wrong magic)", bad_abi.c_str(),
          "bad-compiler.dll REJECTED built with compiler \"some other compiler\"",
          "no-export.dll REJECTED not an R-TP0 plugin (no rty_plugin_info export)",
          "not-a-dll.dll REJECTED can't load it"})
        TEST_ASSERT_TRUE_MESSAGE(plugins.find(want) != std::string::npos, want.c_str());
    EXPECT("ok results=1 flags=2 language=en text=echo 16000 samples", "plugin-test echo-engine");
    EXPECT("ok text=[de] Hello (1 before) why=", "plugin-test echo-translator");
    EXPECT_HAS("err no loaded engine or translator plugin named bad-magic", "plugin-test bad-magic");
    EXPECT_LOG(R"(rejected .*bad-magic\.dll: not an R-TP0 plugin)");
    EXPECT_LOG(R"(\[echo-engine\]\[Plugins\]\[App\] echo_engine\.cpp:\d+  created)");
    // A second copy finds the first, has it show its settings window and exits 3; the first keeps the log.
    TEST_ASSERT_EQUAL(3, app_test::launch(L"--settings-dir \"" + app_test::g_settings + L"\"", 10000));
    EXPECT_HAS("settings=visible", "state");
    EXPECT_LOG(R"(info  \[App\] main\.cpp:\d+  started)");
}

RTY_APP_TEST(test_ipc_token) {
    start_app("token");
    std::wstring file = app_test::local_dir() + L"\\ipc-token" + app_test::suffix();
    std::string token = app_test::read_file(file);
    TEST_ASSERT_EQUAL(64, token.size());  // 256 random bits, in hex
    app_test::write_file(file, "wrong");
    std::string reply = send("ping");
    // Another Windows user's copy holds the port (issue #216): its token isn't ours, so a second start doesn't take it
    // for its own copy but says why it can't start, in a box, and exits 4
    std::wstring box_text;
    std::thread closer([&box_text] {
        for (int i = 0; i < 1200; ++i, Sleep(50)) {  // a busy PC starts slowly
            HWND box = FindWindowW(L"#32770", L"R-TP0");
            if (!box && !box_text.empty()) break;         // pressed: gone
            if (!box || !IsWindowVisible(box)) continue;  // found while it's made: its text comes with WM_INITDIALOG
            wchar_t text[1024] = L"";
            if (box_text.empty() && GetDlgItemTextW(box, 0xFFFF, text, 1024)) box_text = text;  // a message box's text
            if (!box_text.empty()) PostMessageW(box, WM_CLOSE, 0, 0);  // its one button, OK, has Cancel's id: Close
        }
    });
    PROCESS_INFORMATION first = app_test::g_proc;
    DWORD code = app_test::launch(L"--settings-dir \"" + app_test::g_settings + L"\"", 70000);
    closer.join();
    if (code == STILL_ACTIVE) {  // launch() took it for the running app: end it, keep the first
        TerminateProcess(app_test::g_proc.hProcess, 1);
        CloseHandle(app_test::g_proc.hProcess);
        app_test::g_proc = first;
    }
    app_test::write_file(file, token);
    ASSERT_STR("err bad token", reply);
    TEST_ASSERT_EQUAL_MESSAGE(4, code, ("box: " + rty::narrow(box_text)).c_str());
    TEST_ASSERT_TRUE_MESSAGE(box_text.find(L"already running for another person signed in") != std::wstring::npos,
                             rty::narrow(box_text).c_str());
    EXPECT("ok pong", "ping");
    EXPECT_LOG("a connection without the right token was refused");
}

// Issue #124: a second copy on its own IPC port runs beside the first; both answer, --send reaches each, and the second
// keeps its own token and log. Everything about the second copy is read before any check, so a failed check (which
// leaves the test) never leaves it running.
RTY_APP_TEST(test_second_copy_on_its_own_port) {
    start_app("port-a");
    PROCESS_INFORMATION first = app_test::g_proc;
    unsigned short port = (unsigned short)(app_test::port() + 100);  // still clear of another test run's port
    std::wstring b = std::to_wstring(port);
    std::wstring dir = app_test::build_dir() + L"\\tmp\\app-port-b";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    ipc_set_port(port);
    bool taken = send("ping") != "err no running instance";  // someone else's copy: never drive or quit it
    ipc_set_port(app_test::port());
    if (taken) TEST_IGNORE_MESSAGE("another R-TP0 answers on the second copy's port");
    DWORD started = app_test::launch(L"--ipc-port " + b + L" --plugin-dir \"" + app_test::build_dir() +
                                         L"\\test-plugins\" --settings-dir \"" + dir + L"\"",
                                     0);
    PROCESS_INFORMATION second = app_test::g_proc;
    app_test::g_proc = first;
    ipc_set_port(port);
    for (ULONGLONG t = GetTickCount64(); GetTickCount64() - t < app_test::START_MS && send("ping") != "ok pong";)
        Sleep(100);
    std::string pong = send("ping");
    DWORD sent = app_test::launch(L"--ipc-port " + b + L" --send ping", 10000);
    // #203: after --send, `--ipc-port` is the command's own words; --send with no command is an error, not an app.
    DWORD words = app_test::launch(L"--ipc-port " + b + L" --send text use --ipc-port 0", 10000);
    DWORD bare = app_test::launch(L"--ipc-port " + b + L" --send", 10000);
    std::string token = app_test::read_file(app_test::local_dir() + L"\\ipc-token-" + b);
    std::string log = app_test::read_file(app_test::local_dir() + L"\\run-" + b + L".log");
    send("quit");
    ipc_set_port(app_test::port());
    if (second.hProcess) {
        if (WaitForSingleObject(second.hProcess, 10000) != WAIT_OBJECT_0) TerminateProcess(second.hProcess, 1);
        CloseHandle(second.hProcess);
    }
    TEST_ASSERT_EQUAL_MESSAGE(STILL_ACTIVE, started, "the second copy didn't start");
    ASSERT_STR("ok pong", pong.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(0, sent, "--ipc-port <port> --send ping");
    TEST_ASSERT_EQUAL_MESSAGE(0, words, "--send text use --ipc-port 0: the text, not a port");
    TEST_ASSERT_EQUAL_MESSAGE(1, bare, "--send with no command");
    TEST_ASSERT_EQUAL(64, token.size());
    TEST_ASSERT_TRUE_MESSAGE(log.find("IPC on 127.0.0.1:" + std::to_string(port)) != std::string::npos,
                             "the second copy's run log");
    EXPECT("ok pong", "ping");  // the first copy, on its own port
    TEST_ASSERT_TRUE(app_test::log_has("IPC on 127.0.0.1:" + std::to_string(app_test::port())));
}

// Quitting while a model loads doesn't wait for the load either.
RTY_APP_TEST(test_quit_while_loading) {
    std::wstring models = app_test::build_dir() + L"\\tmp\\app-quit-loading-models";
    std::filesystem::create_directories(models);
    TEST_ASSERT_TRUE(app_test::write_file(models + L"\\echo-tiny.bin", "x"));
    SetEnvironmentVariableA("RTY_ECHO_DELAY_MS", "15000");
    start_app("quit-loading", false, L"test-plugins", L"--models-dir \"" + models + L"\"");
    SetEnvironmentVariableA("RTY_ECHO_DELAY_MS", nullptr);
    EXPECT("ok model=echo-tiny.bin", "plugin-setting input model echo-tiny.bin");
    EXPECT("ok listen=true", "plugin-setting input listen true");
    Sleep(500);  // applied a moment later; the log line below says that it was loading
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(4500), "quitting waits for the load");
    EXPECT_LOG("exiting without waiting for the engine");
}

RTY_APP_TEST(test_log_levels) {
    start_app("log");
    EXPECT("err unknown command: bogus", "bogus");
    EXPECT("ok log-level=info", "log-level");
    EXPECT("ok log-level=debug", "log-level debug");
    EXPECT("ok", "debug-log-has [Ipc][App]");
    EXPECT("err not in the Log page: zzz", "debug-log-has zzz");
    EXPECT("err unknown log level: loud", "log-level loud");
    EXPECT("ok log-level=debug", "log-level");
    EXPECT("ok verbosity=3", "verbosity");
    EXPECT("ok verbosity=2", "verbosity 2");
    EXPECT("err verbosity must be 0-3", "verbosity 9");
    EXPECT("ok verbosity=3", "verbosity 3");
    EXPECT_LOG(R"(debug \[Ipc\]\[App\] ipc\.cpp:\d+  log-level  ->  ok log-level=debug)");
    EXPECT_LOG(R"(\n[\d:.]+ debug \[Ipc\]\[App\] verbosity 2  ->  ok verbosity=2)");
}

// Settings outlive the app, in settings.ini and each plugin's own folder.
RTY_APP_TEST(test_settings_are_kept) {
    start_app("kept");
    EXPECT("ok font_size=33", "set font_size 33");
    EXPECT("ok repeat=4", "plugin-setting echo-output repeat 4");
    EXPECT("ok post_ms=700", "plugin-setting listening post_ms 700");
    EXPECT("ok debug=Ctrl+Alt+F11", "plugin-setting shortcuts debug alt+ctrl+f11");
    EXPECT("ok echo-output running", "output echo-output on");
    EXPECT("err unknown command: key", "key esc");  // Esc never quits: only the tray's Quit does (greta)
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(10000), "quit exits cleanly");
    EXPECT("err no running instance", "ping");

    std::wstring ini = app_test::g_settings + L"\\settings.ini";
    std::string text = app_test::read_file(ini);
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(text, std::regex("\nfont_size=33")), "settings.ini has the font size");
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(text, std::regex("\necho-output=true")), "settings.ini has the output");
    TEST_ASSERT_TRUE_MESSAGE(
        std::regex_search(app_test::read_file(app_test::g_settings + L"\\plugins\\echo-output\\settings.ini"),
                          std::regex("\nrepeat=4")),
        "the plugin's settings are in its folder");
    app_test::write_file(ini, std::regex_replace(text, std::regex("min_speech_ms=[^\r\n]*"), "min_speech_ms=lots"));
    start_app("kept", true);
    EXPECT("ok font_size=33", "get font_size");
    TEST_ASSERT_TRUE_MESSAGE(send("state").find("Press") == std::string::npos, "the hint is for the first start only");
    EXPECT("ok debug=Ctrl+Alt+F11", "plugin-setting shortcuts debug");
    EXPECT("ok repeat=4", "plugin-setting echo-output repeat");
    EXPECT("ok post_ms=700", "plugin-setting listening post_ms");
    EXPECT("ok min_speech_ms=300", "plugin-setting listening min_speech_ms");  // a bad saved value: the default
    EXPECT("ok listen=false", "plugin-setting input listen");                  // never kept
    EXPECT_HAS("echo-output 1.0 running", "outputs");
    EXPECT_LOG(R"(saved listening\.min_speech_ms "lots" ignored)");
}

// #162: an app that doesn't answer fails the test with the command's name and is ended, its log and threads kept.
RTY_APP_TEST(test_a_frozen_app_is_noticed) {
    start_app("frozen");
    auto suspend = (LONG(NTAPI*)(HANDLE))(void*)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtSuspendProcess");
    TEST_ASSERT_EQUAL(0, suspend(app_test::g_proc.hProcess));
    TEST_ASSERT_EQUAL_STRING("err no reply to `state` within 500 ms", send("state", 500).c_str());
    TEST_ASSERT_NULL(app_test::g_proc.hProcess);
    EXPECT("err no running instance", "ping");  // nothing waits for it any more
    for (const char* kept : {".log", ".dmp"}) {
        std::string file = app_test::tmp("hang-test_a_frozen_app_is_noticed") + kept;
        TEST_ASSERT_TRUE_MESSAGE(std::filesystem::file_size(file) > 0, file.c_str());
        std::filesystem::remove(file);  // CI would upload it as a real hang's
    }
}
