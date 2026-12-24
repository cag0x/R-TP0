// The first run in the real app (issue #81): walked over IPC `firstrun`, closed, and marked done.
// The Model step downloads from http_server.h on 127.0.0.1 (--catalog-url) into its own --models-dir, as in
// test_app_download.cpp: no internet, nothing in the user's folders.
#include <regex>
#include "app_test.h"
#include "http_server.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

// A fresh models folder for a test, holding the given model files (empty: nothing loads them in these tests).
static std::wstring models_dir(const std::string& name, std::initializer_list<const char*> files) {
    std::wstring dir = app_test::build_dir() + L"\\tmp\\app-" + rty::widen(name) + L"-models";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir, ec);
    for (auto* f : files) app_test::write_file(dir + L"\\" + rty::widen(f), "");
    return dir;
}

RTY_APP_TEST(test_walk_and_skip) {
    // --settings-dir: not shown by itself. echo-tiny on disk: the Model step goes on without downloading.
    start_app("firstrun", false, L"test-plugins",
              L"--debug --models-dir \"" + models_dir("firstrun", {"echo-tiny.bin"}) + L"\"");
    EXPECT("ok visible=0", "firstrun");
    EXPECT("err the first run isn't shown", "firstrun next");
    EXPECT("ok visible=1 step=1/6 title=Subtitles for everything you hear | buttons=Skip setup,Get started",
           "firstrun show");
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-1.png"));
    // The setups (#100), then Something else; picking applies one. Something else keeps the settings as they are.
    EXPECT("ok visible=1 step=2/6 title=What do you want to do? | buttons=Skip setup,Back,Next | ", "firstrun next");
    EXPECT_HAS(
        "| picked=1 | Games and videos: radio | VRChat: radio | Meetings and calls: radio | "
        "Something else: radio",
        "firstrun");
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-2.png"));
    // The test plugins have neither vrchat-osc nor the transcriber Meetings saves with: each says what it couldn't set.
    EXPECT_HAS("info=Part of this setup couldn't be set: ", "firstrun pick 2");
    EXPECT_HAS("info=Part of this setup couldn't be set: outputs transcriber", "firstrun pick 3");
    std::string got = send("firstrun pick 4");
    TEST_ASSERT_TRUE_MESSAGE(got.find("| picked=4") != std::string::npos && got.find("info=") == std::string::npos,
                             got.c_str());
    EXPECT("ok custom", "setup");  // Meetings' changes are kept
    EXPECT("ok visible=1 step=1/6", "firstrun back");
    EXPECT_HAS("| picked=4", "firstrun next");  // still Something else
    EXPECT("ok visible=1 step=3/6 title=Where do the voices come from? | buttons=Skip setup,Back,Next | ",
           "firstrun next");
    EXPECT_HAS("| picked=1 | meters=", "firstrun");  // Sound on this PC; the outputs are metered
    EXPECT_HAS("| Sound on this PC: radio badge drawn", "firstrun");
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-3.png"));
    EXPECT("err no card 99 on this step", "firstrun pick 99");
    EXPECT_HAS("| picked=1", "firstrun pick 1");
    EXPECT("ok source=Default output (what you hear)", "plugin-setting input source");
    // A card per model the catalog names: echo's one.
    EXPECT("ok visible=1 step=5/6 title=Download the speech model | buttons=Skip setup,Back,Next | ", "firstrun next");
    EXPECT_HAS("| model=echo-tiny | info=", "firstrun");
    EXPECT_HAS("| Test model: radio badge drawn", "firstrun");
    EXPECT("ok model=echo-tiny.bin", "plugin-setting input model");  // the file on disk, picked
    EXPECT("ok visible=1 step=6/6 title=Try it | buttons=Back,Finish | ", "firstrun next");
    EXPECT_HAS("| start=on", "firstrun");
    EXPECT_HAS("Ready: accent", "firstrun");
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-6.png"));
    EXPECT_HAS("Good to know › Start and stop anywhere, also in games: drawn", "firstrun");
    EXPECT_HAS("Good to know › Find R-TP0 again: drawn", "firstrun");
    EXPECT("err no Skip setup on the last step", "firstrun skip");
    EXPECT("ok visible=1 step=5/6", "firstrun back");
    EXPECT("ok visible=1 step=3/6", "firstrun back");
    EXPECT("ok visible=1 step=2/6", "firstrun back");
    EXPECT("ok visible=1 step=1/6", "firstrun back");
    EXPECT("ok visible=1 step=1/6", "firstrun back");  // nothing before Welcome
    EXPECT("ok visible=0", "firstrun skip");
    EXPECT("ok", "debug-log-has First run skipped");
    TEST_ASSERT_TRUE(app_test::read_file(app_test::g_settings + L"\\settings.ini").find("first_run=done") !=
                     std::string::npos);
    EXPECT("ok visible=1 step=1/6", "firstrun show");  // again, as from About and help
    EXPECT("ok visible=1 step=2/6", "firstrun next");
    EXPECT("ok visible=1 step=3/6", "firstrun next");
    EXPECT("ok visible=1 step=5/6", "firstrun next");
    EXPECT("ok visible=1 step=6/6", "firstrun next");
    EXPECT("ok visible=0", "firstrun next");  // Finish
    EXPECT("ok", "debug-log-has First run finished");
    EXPECT("err usage: firstrun", "firstrun sideways");
}

RTY_APP_TEST(test_first_start_shows_it) {
    start_app("firstrun-start", false, L"test-plugins", L"--debug --first-run");
    EXPECT("ok visible=1 step=1/6", "firstrun");
}

// The Languages step, with the shipped Whisper engine: its drop-downs set the engine's settings; Try it names all
// three choices: the source, the languages as the engine's page names them, the model.
RTY_APP_TEST(test_summary_names_the_languages) {
    // The shipped Whisper engine; Balanced on disk, so the Model step picks it and doesn't download.
    start_app("firstrun-summary", false, L"plugins",
              L"--debug --models-dir \"" + models_dir("firstrun-summary", {"ggml-small-q5_1.bin"}) + L"\"");
    EXPECT("ok visible=1 step=1/6", "firstrun show");
    EXPECT("ok visible=1 step=2/6", "firstrun next");
    EXPECT("ok visible=1 step=3/6", "firstrun next");
    EXPECT("ok visible=1 step=4/6 title=Which languages? | buttons=Skip setup,Back,Next | ", "firstrun next");
    EXPECT_HAS("| People speak: dropdown | Show subtitles in: dropdown", "firstrun");
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-4.png"));
    // Esc closes an open list and keeps the choice; only then does it skip the setup.
    HWND wnd = nullptr, page = nullptr;
    DWORD pid = 0;
    do {
        wnd = FindWindowExW(nullptr, wnd, L"rty-first-run", nullptr);
        GetWindowThreadProcessId(wnd, &pid);
    } while (wnd && pid != app_test::g_proc.dwProcessId);
    while ((page = FindWindowExW(wnd, page, L"rty-page", nullptr)) && !IsWindowVisible(page)) {}
    HWND box = FindWindowExW(page, nullptr, L"ComboBox", nullptr);
    TEST_ASSERT_NOT_NULL(box);
    SendMessageW(box, CB_SHOWDROPDOWN, TRUE, 0);
    PostMessageW(box, WM_KEYDOWN, VK_ESCAPE, 1);
    for (int i = 0; i < 100 && SendMessageW(box, CB_GETDROPPEDSTATE, 0, 0); ++i) Sleep(20);
    TEST_ASSERT_FALSE(SendMessageW(box, CB_GETDROPPEDSTATE, 0, 0));
    EXPECT("ok visible=1 step=4/6", "firstrun");
    EXPECT("ok visible=1 step=5/6 title=Download the speech model", "firstrun next");
    // The pills: a size or ✓ Downloaded on each, and Recommended (a badge after the name) on the model the advice
    // picked, which follows the graphics card (Balanced on a gaming PC, Fast on CI's runner without one).
    std::string step = send("firstrun");
    TEST_ASSERT_TRUE_MESSAGE(
        std::regex_search(step, std::regex(R"(We picked ([A-Za-z ]+) for you\..*\| \1: radio badge drawn)")),
        step.c_str());
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(step, std::regex(R"(\| Balanced: radio (badge )?drawn)")), step.c_str());
    EXPECT_HAS("| model=small-q5_1", "firstrun");  // on disk: picked, whatever the graphics card
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-5.png"));
    EXPECT_HAS(" | summary=Sound on this PC · Find out by itself → English · Balanced model", "firstrun next");
    EXPECT("ok visible=1 step=5/6", "firstrun back");
    EXPECT("ok visible=1 step=4/6", "firstrun back");
    EXPECT("ok visible=1 step=4/6", "firstrun choose language ja");
    EXPECT("ok visible=1 step=4/6", "firstrun choose translate false");
    EXPECT("err no klingon for language", "firstrun choose language klingon");
    EXPECT("ok language=ja", "plugin-setting whisper-engine language");  // set as the engine's page sets it
    EXPECT("ok visible=1 step=5/6", "firstrun next");
    EXPECT_HAS(" | summary=Sound on this PC · 日本語 · Japanese ·", "firstrun next");
}

// Enter presses the button the keyboard is on; on anything else, such as a card, it's Next. It never skips the setup.
RTY_APP_TEST(test_enter_goes_on) {
    start_app("firstrun-enter", false, L"test-plugins",
              L"--debug --models-dir \"" + models_dir("firstrun-enter", {"echo-tiny.bin"}) + L"\"");
    EXPECT("ok visible=1 step=1/6", "firstrun show");
    HWND wnd = nullptr;
    DWORD pid = 0;
    do {
        wnd = FindWindowExW(nullptr, wnd, L"rty-first-run", nullptr);
        GetWindowThreadProcessId(wnd, &pid);
    } while (wnd && pid != app_test::g_proc.dwProcessId);
    TEST_ASSERT_NOT_NULL(wnd);
    auto enter = [&](const char* want) {
        GUITHREADINFO info{sizeof info};
        TEST_ASSERT_TRUE(GetGUIThreadInfo(GetWindowThreadProcessId(wnd, nullptr), &info));
        PostMessageW(info.hwndFocus, WM_KEYDOWN, VK_RETURN, 1);
        std::string got = app_test::wait_reply_has("firstrun", want, 2000);
        TEST_ASSERT_TRUE_MESSAGE(got.find(want) != std::string::npos, got.c_str());
    };
    enter("visible=1 step=2/6");  // the keyboard starts on Next
    HWND page = nullptr;
    while ((page = FindWindowExW(wnd, page, L"rty-page", nullptr)) && !IsWindowVisible(page)) {}
    HWND card = FindWindowExW(page, nullptr, L"Button", L"Something else");
    TEST_ASSERT_NOT_NULL(card);
    SendMessageW(card, BM_CLICK, 0, 0);  // the keyboard is on it now
    enter("visible=1 step=3/6");
    enter("visible=1 step=5/6");  // the card is gone: the keyboard is on Next
    SendMessageW(FindWindowExW(wnd, nullptr, L"Button", L"Back"), BM_CLICK, 0, 0);
    EXPECT("ok visible=1 step=3/6", "firstrun");
    enter("visible=1 step=2/6");
    enter("visible=1 step=1/6");
    enter("visible=1 step=2/6");  // the first step has no Back: on Next again
    // Enter held down: one step, not all of them.
    HWND next = FindWindowExW(wnd, nullptr, L"Button", L"Next");
    SendMessageW(next, BM_CLICK, 0, 0);
    EXPECT("ok visible=1 step=3/6", "firstrun");
    PostMessageW(next, WM_KEYDOWN, VK_RETURN, 0x40000001);
    enter("visible=1 step=5/6");  // handled after the held one, so that one did nothing
    EXPECT("ok visible=1 step=5/6", "firstrun");
}

// The Model step's download: Next starts it and the step shows it; Cancel stops it; Try it's Start waits for it;
// closing the window doesn't stop it. echo-tiny, 16 MiB over 8 connections of 512 KiB/s: about 4 s.
RTY_APP_TEST(test_model_download) {
    test_http::Server server(16 << 20, 512 << 10);
    start_app("firstrun-model", false, L"test-plugins",
              L"--debug --catalog-url http://127.0.0.1:" + std::to_wstring(server.port) + L" --models-dir \"" +
                  models_dir("firstrun-model", {}) + L"\"");
    EXPECT("ok visible=1 step=1/6", "firstrun show");
    EXPECT("ok visible=1 step=2/6", "firstrun next");
    EXPECT("ok visible=1 step=3/6", "firstrun next");
    EXPECT("ok visible=1 step=5/6", "firstrun next");
    EXPECT("err no download on this step", "firstrun cancel");
    EXPECT_HAS("| buttons=Skip setup,Back,Download | ", "firstrun");   // not on disk
    EXPECT_HAS("| buttons=Skip setup,Back,Next | ", "firstrun next");  // starts it: the same step, with its row
    EXPECT_HAS("| downloading", "firstrun");
    EXPECT_HAS("Downloading Test model: drawn button", "firstrun");
    std::string got = app_test::wait_reply_has("fetch", "% of 16 MB, ", 5000);
    Sleep(600);  // the step shows it twice a second
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-5-download.png"));
    EXPECT_HAS("step=5/6", "firstrun cancel");
    EXPECT("ok cancelled", "fetch");
    got = send("firstrun");
    TEST_ASSERT_TRUE_MESSAGE(got.find("| downloading") == std::string::npos, got.c_str());
    TEST_ASSERT_TRUE_MESSAGE(got.find("Back,Download | ") != std::string::npos, got.c_str());
    // Again; on to Try it while it runs: Start waits. Skip setup closes the window; the download goes on.
    EXPECT_HAS("| downloading", "firstrun next");
    EXPECT_HAS("step=6/6", "firstrun next");
    got = app_test::wait_reply_has("firstrun", "| start=waiting", 2000);
    TEST_ASSERT_TRUE_MESSAGE(got.find("| start=waiting") != std::string::npos, got.c_str());
    EXPECT("ok visible=1 step=5/6", "firstrun back");
    EXPECT("ok visible=0", "firstrun skip");
    got = app_test::wait_reply_has("fetch", "ok done echo-tiny", 20000);
    TEST_ASSERT_EQUAL_STRING("ok done echo-tiny, verified (SHA-256)", got.c_str());
    EXPECT("ok listen=false", "plugin-setting input listen");  // downloading didn't start listening
    // Shown again: the model is in, ticked and picked.
    EXPECT("ok visible=1 step=1/6", "firstrun show");
    EXPECT("ok visible=1 step=2/6", "firstrun next");
    EXPECT("ok visible=1 step=3/6", "firstrun next");
    EXPECT_HAS("| model=echo-tiny", "firstrun next");
    EXPECT_HAS("| start=on", "firstrun next");
}

// #241: a download cancelled and another started between two looks of the Model step: the row names the new model.
RTY_APP_TEST(test_download_changes_between_looks) {
    test_http::Server server(16 << 20, 256 << 10);
    start_app("firstrun-change", false, L"test-plugins",
              L"--debug --catalog-url http://127.0.0.1:" + std::to_wstring(server.port) + L" --models-dir \"" +
                  models_dir("firstrun-change", {}) + L"\"");
    EXPECT("ok visible=1 step=1/6", "firstrun show");
    EXPECT("ok visible=1 step=2/6", "firstrun next");
    EXPECT("ok visible=1 step=3/6", "firstrun next");
    EXPECT("ok visible=1 step=5/6", "firstrun next");
    EXPECT_HAS("| buttons=Skip setup,Back,Next | ", "firstrun next");  // starts echo-tiny
    app_test::wait_reply_has("fetch", "% of 16 MB", 5000);
    EXPECT_HAS("Downloading Test model:", "firstrun");
    EXPECT("ok cancelled", "fetch cancel");  // both within one look (every 500 ms)
    EXPECT("ok downloading echo-other", "fetch start echo-other");
    std::string got = app_test::wait_reply_has("firstrun", "Downloading Other test model:", 3000);
    TEST_ASSERT_TRUE_MESSAGE(got.find("Downloading Other test model:") != std::string::npos, got.c_str());
}

// Every step in the light theme, for the PR's screenshots and to see the theme reach every step; then the Model step
// as Windows 10 draws it (--compat win10: Segoe UI, Segoe MDL2 Assets, a flat frame).
RTY_APP_TEST(test_light_and_windows_10) {
    for (bool win10 : {false, true}) {
        std::string name = win10 ? "firstrun-win10" : "firstrun-light";
        if (win10) app_test::stop_app();  // one copy runs at a time: the next start would hand over to it
        // Windows 10 with Whisper's cards (Balanced on disk); the light walk with the test engine, which has no
        // language settings: no step 4.
        start_app(name, false, win10 ? L"plugins" : L"test-plugins",
                  std::wstring(L"--debug ") + (win10 ? L"--compat win10 " : L"") + L"--models-dir \"" +
                      models_dir(name, {win10 ? "ggml-small-q5_1.bin" : "echo-tiny.bin"}) + L"\"");
        EXPECT_HAS("ok theme=light", "theme light");
        EXPECT("ok visible=1 step=1/6", "firstrun show");
        if (win10) EXPECT_HAS("frame=flat", "shell");
        for (int step : win10 ? std::vector<int>{1, 2, 3, 4, 5} : std::vector<int>{1, 2, 3, 5, 6}) {
            if (step > 1) EXPECT_HAS("step=" + std::to_string(step) + "/6", "firstrun next");
            if (win10 && step != 5) continue;
            EXPECT("ok", "screenshot firstrun " + tmp("firstrun-" + std::to_string(step) + "-" +
                                                      (win10 ? "light-win10" : "light") + ".png"));
        }
    }
}
