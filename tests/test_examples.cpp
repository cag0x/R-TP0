// The example plugins (examples/) loaded and run in the real app, so that a change of the plugin interface that breaks
// one fails here. No GPU, model or audio device: the results come over IPC.
#include <windows.h>
#include <tlhelp32.h>
#include <chrono>
#include "app_test.h"

using app_test::send;

static void start_examples(const std::string& name, bool keep = false) {
    app_test::start_app("examples-" + name, keep, L"example-plugins");
}

// Waits up to 5 s for a reply or a file's text.
template <class Get>
static void wait_for(const std::string& want, Get get) {
    auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    std::string got;
    while ((got = get()) != want && std::chrono::steady_clock::now() < end) Sleep(20);
    ASSERT_STR(want, got);
}

// The steps of the guide (docs/pages/writing_a_plugin.md, "Try it"), in its order; then off, and a restart.
static void test_hello_world() {
    start_examples("hello-world");
    EXPECT_HAS("hello-world output 1.0", "plugins");
    EXPECT("ok hello-world running", "output hello-world on");
    EXPECT("ok", "debug-log-has Hello, world");  // start() had the default greeting
    EXPECT("ok", "result final Testing one two");
    EXPECT("ok", "debug-log-has Hello: Testing one two");
    EXPECT("ok greeting=Hi", "plugin-setting hello-world greeting Hi");
    EXPECT("ok", "result partial not settled yet");
    EXPECT("ok", "result final Testing three");
    EXPECT("ok", "debug-log-has Hi: Testing three");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("Hi: not settled yet"), "a partial result was logged");
    EXPECT("ok", "output hello-world off");
    EXPECT("ok", "debug-log-has goodbye");
    EXPECT("ok", "result final Nobody hears this");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("Hi: Nobody hears this"), "a result while the output is off");
    app_test::stop_app();
    start_examples("hello-world", true);  // the greeting was saved
    EXPECT("ok hello-world running", "output hello-world on");
    EXPECT("ok", "debug-log-has Hi, world");
}

// As if the shortcut the plugin registered was pressed: Windows posts WM_HOTKEY to the thread that registered it. No
// key is pressed for real, so nothing reaches whatever the user is typing in.
static void press_plugin_shortcut() {
    HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 t{};
    t.dwSize = sizeof t;
    for (BOOL more = Thread32First(all, &t); more; more = Thread32Next(all, &t))
        if (t.th32OwnerProcessID == app_test::g_proc.dwProcessId) PostThreadMessageW(t.th32ThreadID, WM_HOTKEY, 1, 0);
    CloseHandle(all);
}

// Every kind of field is on the page and takes a value, the values do what the page says, the shortcut flips the Pause
// switch, and the plugin's own data is kept.
static void test_settings_tour() {
    start_examples("settings-tour");
    EXPECT("ok", "debug-log-has start number 1");
    EXPECT("ok shortcut=", "plugin-setting settings-tour shortcut");  // none by default: it can't clash with a game's
    TEST_ASSERT_EQUAL_STRING("ok shortcut=", send("plugin-setting settings-tour shortcut").c_str());
    EXPECT_HAS("type=int | label=Repeat", "plugin-field settings-tour repeat");
    EXPECT_HAS("unit=× | style=slider", "plugin-field settings-tour repeat");
    EXPECT_HAS("depends_on=numbered", "plugin-field settings-tour first");
    EXPECT_HAS("advanced=1", "plugin-field settings-tour least_sure");
    EXPECT_HAS("labels=As they are;Capitals", "plugin-field settings-tour letters");
    EXPECT_HAS("filter=Text file|*.txt;*.md", "plugin-field settings-tour file");

    EXPECT("ok settings-tour running", "output settings-tour on");
    EXPECT("ok", "debug-log-has color = \"#FFFFFFFF\"");
    EXPECT("ok", "result final plain");
    EXPECT("ok", "debug-log-has Heard: plain");
    for (std::string set : {"prefix Now", "letters upper", "repeat 2", "longest 40", "numbered true", "color #FF8000C0",
                            "folder C:\\", "file C:\\notes.txt", "least_sure 50"})
        EXPECT("ok", "plugin-setting settings-tour " + set);
    EXPECT("ok", "result final \xC3\xA9t\xC3\xA9 and everything after it, which is too long for one line");
    EXPECT("ok", "debug-log-has 1. Now: \xC3\x89T\xC3\x89 AND EVERYTHING AFTER IT, WHICH IS TO");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("WHICH IS TOO"), "the longest line is 40 letters");

    EXPECT("ok shortcut=Ctrl+Alt+Shift+F24", "plugin-setting settings-tour shortcut Ctrl+Alt+Shift+F24");
    press_plugin_shortcut();
    wait_for("ok paused=true", [] { return send("plugin-setting settings-tour paused"); });
    EXPECT("ok", "result final Nobody logs this");
    press_plugin_shortcut();
    wait_for("ok paused=false", [] { return send("plugin-setting settings-tour paused"); });
    EXPECT("ok", "result final the end");
    EXPECT("ok", "debug-log-has 2. Now: THE END");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("NOBODY"), "logged while paused");

    EXPECT("ok", "output settings-tour off");  // keeps the last line in its own folder
    ASSERT_STR("2. Now: THE END\r\n",
               app_test::read_file(app_test::g_settings + L"\\plugins\\settings-tour\\last-line.txt"));
    app_test::stop_app();
    start_examples("settings-tour", true);
    EXPECT("ok", "debug-log-has start number 2");
    EXPECT("ok letters=upper", "plugin-setting settings-tour letters");
}

// The file holds what the subtitle shows, follows the subtitle's settings, and is gone when the output is off. Without
// a folder, or with a file that's already there, the output doesn't start, says why, and leaves that file alone.
static void test_subtitle_file() {
    start_examples("subtitle-file");
    EXPECT("err", "output subtitle-file on");
    EXPECT("ok", "debug-log-has no folder yet: choose one");
    EXPECT_HAS("subtitle-file 1.0 couldn't start, see the log", "outputs");

    std::wstring dir = app_test::g_settings + L"\\obs", path = dir + L"\\subtitle.txt";
    std::filesystem::create_directory(dir);
    EXPECT("ok", "plugin-setting subtitle-file folder " + rty::narrow(dir));
    TEST_ASSERT_TRUE(app_test::write_file(path, "the user's own"));
    EXPECT("err", "output subtitle-file on");
    EXPECT("ok", "debug-log-has subtitle.txt is already there: delete it, or choose another name");
    ASSERT_STR("the user's own", app_test::read_file(path));
    std::filesystem::remove(path);

    EXPECT("ok sentences=2", "set sentences 2");
    EXPECT("ok linger_ms=0", "set linger_ms 0");  // sentences stay
    EXPECT("ok subtitle-file running", "output subtitle-file on");
    auto file = [&] { return app_test::read_file(path); };
    EXPECT("ok", "result final One. Two.");
    wait_for("One.\nTwo.", file);
    EXPECT("ok", "result partial and thr");  // partial results show too
    wait_for("One.\nTwo.\nand thr", file);
    EXPECT("ok", "result final Three.");  // the newest two, and nothing left of the longer text before
    wait_for("Two.\nThree.", file);
    EXPECT("ok linger_ms=500", "set linger_ms 500");
    EXPECT("ok", "result final Four.");
    wait_for("Four.", file);  // the oldest goes first...
    wait_for("", file);       // ...then the last
    EXPECT("ok", "output subtitle-file off");
    TEST_ASSERT_FALSE_MESSAGE(std::filesystem::exists(path), "the file is still there");
}

RTY_APP_TESTS(RUN_TEST(test_hello_world); RUN_TEST(test_settings_tour); RUN_TEST(test_subtitle_file);)
