#pragma once
// Tests that start the real app and drive it over IPC, as a user would (ctest label app). Each test case starts its
// own app (start_app) and tearDown quits it, also after a failed check (Unity leaves the test with longjmp, so no
// destructor would). The app is single-instance per IPC port: these run one at a time, and fail if the user's own copy
// is up; with RTY_IPC_PORT set they use that port instead (port()), so several test runs can go at once.
#include <windows.h>
#include <dbghelp.h>
#include <cstdio>
#include <filesystem>
#include <regex>
#include <string>
#include <vector>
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
// The app's IPC port for these tests: RTY_IPC_PORT if set, else the default; launch() and start_app() use it.
inline unsigned short port() {
    const char* v = getenv("RTY_IPC_PORT");
    int n = v ? atoi(v) : 0;
    return n > 0 && n < 65536 ? (unsigned short)n : IPC_PORT;
}
// What the app adds to its file names off the default port: run-<port>.log, ipc-token-<port>.
inline std::wstring suffix() { return port() == IPC_PORT ? L"" : L"-" + std::to_wstring(port()); }
inline std::string tmp(const std::string& name) { return rty::narrow(build_dir()) + "\\tmp\\" + name; }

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
inline std::string run_log() { return read_file(local_dir() + L"\\run" + suffix() + L".log"); }
inline bool log_has(const std::string& pattern) { return std::regex_search(run_log(), std::regex(pattern)); }

inline constexpr ULONGLONG START_MS = 60000;  // how long an app may take to answer: a busy PC once took 23 s
inline PROCESS_INFORMATION g_proc{};
inline std::wstring g_settings;  // the running app's settings folder

constexpr int REPLY_LIMIT_MS = 2 * 60 * 1000;  // no command of the app tests takes nearly that long
constexpr int TEST_LIMIT_MS = 5 * 60 * 1000;   // nor does a whole test
constexpr int QUIT_LIMIT_MS = 30 * 1000;       // quitting takes 2 s at most, more on a busy PC

// Ends an app that hangs (issue #162), and keeps what tells why: its log and a dump of its threads, in
// build\tmp\hang-<test>.log and .dmp. CI uploads both.
inline void end_hung_app() {
    if (!g_proc.hProcess) return;
    std::wstring to = build_dir() + L"\\tmp\\hang-" + rty::widen(Unity.CurrentTestName);
    CopyFileW((local_dir() + L"\\run" + suffix() + L".log").c_str(), (to + L".log").c_str(), FALSE);
    HANDLE file = CreateFileW((to + L".dmp").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        MiniDumpWriteDump(g_proc.hProcess, g_proc.dwProcessId, file, MiniDumpNormal, nullptr, nullptr, nullptr);
        CloseHandle(file);
    }
    TerminateProcess(g_proc.hProcess, 1);
    WaitForSingleObject(g_proc.hProcess, 10000);
    CloseHandle(g_proc.hProcess);
    g_proc = {};
}

// Sends the app a command. An app that doesn't reply in time hangs: it's ended, so the test fails here, not in CI's
// time limit hours later, and the reply names the command.
inline std::string send(const std::string& line, int limit_ms = REPLY_LIMIT_MS) {
    std::string reply;
    if (!ipc_send(line, reply, limit_ms)) return "err no running instance";
    if (reply.rfind("err no reply to ", 0) == 0) end_hung_app();
    return reply;
}

// Sends a command again and again until its reply passes ok, for ms at most; returns the last reply.
template <class Ok>
std::string wait_reply(const std::string& command, Ok ok, int ms) {
    ULONGLONG end = GetTickCount64() + ms;
    std::string got;
    while (!ok(got = send(command)) && GetTickCount64() < end) Sleep(20);
    return got;
}

// wait_reply() until the reply contains text.
inline std::string wait_reply_has(const std::string& command, const std::string& text, int ms) {
    return wait_reply(command, [&](const std::string& got) { return got.find(text) != std::string::npos; }, ms);
}

// Runs the app, on port() unless args name a port, in English unless they name a language; returns its exit code if it
// ends within ms, else STILL_ACTIVE (it's then the running app).
inline DWORD launch(const std::wstring& args, DWORD ms) {
    bool own = port() != IPC_PORT && args.rfind(L"--ipc-port ", 0) != 0;
    bool english = args.find(L"--lang ") == std::wstring::npos && args.find(L"--send ") == std::wstring::npos;
    std::wstring line = L"\"" + build_dir() + L"\\r-tp0.exe\" " +
                        (own ? L"--ipc-port " + std::to_wstring(port()) + L" " : L"") + args +
                        (english ? L" --lang en" : L"");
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
    ipc_set_port(port());
    // Never drive (or, in tearDown, quit) a copy this test didn't start: the user's own, or another test run's.
    if (!g_proc.hProcess)
        TEST_ASSERT_EQUAL_STRING_MESSAGE("err no running instance", send("ping").c_str(),
                                         "another R-TP0 answers on this port: quit it, or set RTY_IPC_PORT");
    TEST_ASSERT_EQUAL_MESSAGE(STILL_ACTIVE,
                              launch(L"--plugin-dir \"" + build_dir() + L"\\" + plugins + L"\" --settings-dir \"" +
                                         g_settings + L"\" " + extra,
                                     0),
                              "the app didn't start");
    auto alive = [] { return g_proc.hProcess && WaitForSingleObject(g_proc.hProcess, 0) == WAIT_TIMEOUT; };
    std::string reply;
    for (ULONGLONG t = GetTickCount64();
         GetTickCount64() - t < START_MS && alive() && (reply = send("ping")) != "ok pong";)
        Sleep(100);
    if (reply.rfind("err no reply to ", 0) == 0) TEST_FAIL_MESSAGE(("starting: " + reply).c_str());
    // It ended at once (its port taken): nothing more is sent, so no other copy is driven or quit.
    if (!alive()) {
        CloseHandle(g_proc.hProcess);
        g_proc = {};
        TEST_FAIL_MESSAGE("the app ended at once: is another copy on this port?");
    }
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

// Quits the running app (tearDown). One that doesn't end hangs, and fails the test.
inline void stop_app() {
    if (!g_proc.hProcess) return;
    std::string reply = send("quit");
    if (reply.rfind("err no reply to ", 0) == 0) TEST_FAIL_MESSAGE(reply.c_str());
    if (wait_exit(QUIT_LIMIT_MS) != STILL_ACTIVE) return;
    end_hung_app();
    TEST_FAIL_MESSAGE("the app didn't end after `quit`");
}

// What RTY_APP_TEST registered, in all of the program's files.
struct Test {
    void (*run)();
    const char* name;
    const char* file;
    int line;
};
inline std::vector<Test>& tests() {
    static std::vector<Test> all;
    return all;
}
inline bool add_test(const Test& t) { return tests().push_back(t), true; }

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

// An app test, registered where it's written: RTY_APP_TEST(test_x) { ... }. app_main.cpp runs them, and tearDown quits
// the app a test started. There is no list to add it to.
#define RTY_APP_TEST(func)                                                                                   \
    static void func();                                                                                      \
    [[maybe_unused]] static const bool func##_added = app_test::add_test({func, #func, __FILE__, __LINE__}); \
    static void func()
