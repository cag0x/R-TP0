#pragma once
// Tests that start the real app and drive it over IPC, as a user would (ctest label app). Each test case starts its
// own app (start_app) and tearDown quits it, also after a failed check (Unity leaves the test with longjmp, so no
// destructor would). The app is single-instance: these run one at a time, and fail if the user's own copy is up.
#include <windows.h>
#include <cstdio>
#include <filesystem>
#include <regex>
#include <string>
#include "rty/app/ipc.h"
#include "rty/core/utf8.h"
#include "rty_test.h"

namespace app_test {

inline std::wstring parent(const std::wstring& path) { return std::filesystem::path(path).parent_path(); }
inline std::wstring exe_dir() {
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    return parent(exe);
}
inline std::wstring build_dir() { return parent(exe_dir()); }   // test exes are in build\tests
inline std::wstring root_dir() { return parent(build_dir()); }  // the build folder is in the checkout (build\)
inline std::wstring local_dir() {
    const wchar_t* local = _wgetenv(L"LOCALAPPDATA");
    return std::wstring(local ? local : L".") + L"\\R-TP0";
}
inline std::string tmp(const std::string& name) { return rty::narrow(build_dir()) + "\\tmp\\" + name; }

inline std::string send(const std::string& line) {
    std::string reply;
    return ipc_send(line, reply) ? reply : "err no running instance";
}

inline std::string read_file(const std::wstring& path) {
    std::string out;
    if (FILE* f = _wfopen(path.c_str(), L"rb")) {
        char buf[4096];
        for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) out.append(buf, n);
        fclose(f);
    }
    return out;
}
inline bool write_file(const std::wstring& path, const std::string& text) {
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    fwrite(text.data(), 1, text.size(), f);
    return fclose(f) == 0;
}
inline std::string run_log() { return read_file(local_dir() + L"\\run.log"); }
inline bool log_has(const std::string& pattern) { return std::regex_search(run_log(), std::regex(pattern)); }

inline PROCESS_INFORMATION g_proc{};
inline std::wstring g_settings;  // the running app's settings folder

// Runs the app; returns its exit code if it ends within ms, else STILL_ACTIVE (it's then the running app).
inline DWORD launch(const std::wstring& args, DWORD ms) {
    std::wstring line = L"\"" + build_dir() + L"\\r-tp0.exe\" " + args;
    STARTUPINFOW si{sizeof si};
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return 9999;
    CloseHandle(pi.hThread);
    DWORD code = STILL_ACTIVE;
    if (WaitForSingleObject(pi.hProcess, ms) == WAIT_OBJECT_0) {
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hProcess);
    } else {
        g_proc = pi;
    }
    return code;
}

// Starts the app with the plugins in build\<plugins> (the echo test plugins by default) and its own settings folder
// build\tmp\app-<name> (fresh unless keep), and waits until it answers and has loaded its plugins. extra: more
// arguments; by default --debug, so the debug window's Log page is there for debug-log-has.
inline void start_app(const std::string& name, bool keep = false, const std::wstring& plugins = L"test-plugins",
                      const std::wstring& extra = L"--debug") {
    g_settings = build_dir() + L"\\tmp\\app-" + rty::widen(name);
    std::error_code ec;
    if (!keep) std::filesystem::remove_all(g_settings, ec);
    std::filesystem::create_directory(build_dir() + L"\\tmp", ec);
    TEST_ASSERT_EQUAL_MESSAGE(STILL_ACTIVE,
                              launch(L"--plugin-dir \"" + build_dir() + L"\\" + plugins + L"\" --settings-dir \"" +
                                         g_settings + L"\" " + extra,
                                     0),
                              "the app didn't start");
    for (int i = 0; i < 100 && send("ping") != "ok pong"; ++i) Sleep(100);
    for (int i = 0; i < 100 && send("plugins") == "err still starting"; ++i) Sleep(100);
    TEST_ASSERT_EQUAL_STRING_MESSAGE("ok pong", send("ping").c_str(), "the app doesn't answer (is another copy up?)");
}

// The app's exit code once it ends (within ms), or STILL_ACTIVE.
inline DWORD wait_exit(DWORD ms) {
    if (!g_proc.hProcess) return 0;
    DWORD code = STILL_ACTIVE;
    if (WaitForSingleObject(g_proc.hProcess, ms) == WAIT_OBJECT_0) GetExitCodeProcess(g_proc.hProcess, &code);
    if (code != STILL_ACTIVE) CloseHandle(g_proc.hProcess), g_proc = {};
    return code;
}

// Quits the running app (tearDown): asks, then forces it after 10 s.
inline void stop_app() {
    if (!g_proc.hProcess) return;
    send("quit");
    if (wait_exit(10000) == STILL_ACTIVE) {
        TerminateProcess(g_proc.hProcess, 1);
        CloseHandle(g_proc.hProcess);
        g_proc = {};
    }
}

inline bool starts_with(const std::string& s, const std::string& prefix) { return s.rfind(prefix, 0) == 0; }

}  // namespace app_test

// EXPECT("ok pong", "ping"): the reply to the command starts with want.
#define EXPECT(want, command)                                                                                    \
    do {                                                                                                         \
        std::string got_ = app_test::send(command);                                                              \
        if (!app_test::starts_with(got_, want))                                                                  \
            TEST_FAIL_MESSAGE((std::string(command) + " -> '" + got_ + "' (want '" + (want) + "...')").c_str()); \
    } while (0)
// EXPECT_HAS("text=fresh", "state"): the reply contains part.
#define EXPECT_HAS(part, command)                                                                             \
    do {                                                                                                      \
        std::string got_ = app_test::send(command);                                                           \
        if (got_.find(part) == std::string::npos)                                                             \
            TEST_FAIL_MESSAGE(                                                                                \
                (std::string(command) + " -> '" + got_ + "' (want it to contain '" + (part) + "')").c_str()); \
    } while (0)
#define EXPECT_LOG(pattern) TEST_ASSERT_TRUE_MESSAGE(app_test::log_has(pattern), "run.log lacks: " pattern)

// Like RTY_TESTS, but tearDown quits the app a test case started.
#define RTY_APP_TESTS(...)                                \
    void setUp(void) {}                                   \
    void tearDown(void) { app_test::stop_app(); }         \
    int main(int argc, char** argv) {                     \
        if (UnityParseOptions(argc, argv) != 0) return 2; \
        UNITY_BEGIN();                                    \
        __VA_ARGS__                                       \
        return UNITY_END();                               \
    }
