// The main() of every app test program (rty_unit_test() adds it to those labelled app): runs the tests that
// RTY_APP_TEST registered, or with -n the one named.
#include <unistd.h>
#include <atomic>
#include <thread>
#include "app_test.h"

static std::atomic<ULONGLONG> g_started{0};  // when the test running now started

// Ends the program when one test takes too long, whatever it waits for: Unity can't leave a test from outside.
static void watch() {
    while (GetTickCount64() - g_started < app_test::TEST_LIMIT_MS) Sleep(500);
    std::printf("%s:%d:%s:FAIL: not done after %d s\n", Unity.TestFile, (int)Unity.CurrentTestLineNumber,
                Unity.CurrentTestName, app_test::TEST_LIMIT_MS / 1000);
    std::fflush(stdout);
    app_test::end_hung_app();
    _exit(1);
}

// The test's port before its first command: else a ping before start_app() reaches the user's app on 47800 (#197).
void setUp(void) {
    g_started = GetTickCount64();
    ipc_set_port(app_test::port());
}
void tearDown(void) { app_test::stop_app(); }

int main(int argc, char** argv) {
    if (UnityParseOptions(argc, argv) != 0) return 2;
    g_started = GetTickCount64();
    std::thread(watch).detach();
    UNITY_BEGIN();
    for (auto& t : app_test::tests()) {
        Unity.TestFile = t.file;
        Unity.CurrentTestName = t.name;
        if (UnityTestMatches()) UnityDefaultTestRun(t.run, t.name, t.line);
    }
    return UNITY_END();
}
