// The ready-made setups in the real app (issue #80): IPC `setup`/`setups`, the tray's Setup submenu, and Meetings
// saving to a file again after a restart. With the shipped plugins (the transcriber and the VRChat chatbox).
#include <filesystem>
#include <fstream>
#include <sstream>
#include "app_test.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

// The text of the first .txt file in dir; "" if there's none.
static std::string read_txt(const std::string& dir) {
    std::error_code ec;
    for (auto& f : std::filesystem::directory_iterator(rty::widen(dir), ec))
        if (f.path().extension() == L".txt") {
            std::ifstream in(f.path(), std::ios::binary);
            std::stringstream s;
            s << in.rdbuf();
            return s.str();
        }
    return "";
}

RTY_APP_TEST(test_setups) {
    start_app("setups", false, L"plugins");
    std::string dir = tmp("setup-transcripts");
    std::error_code ec;
    std::filesystem::remove_all(rty::widen(dir), ec);
    EXPECT("ok games", "setup");  // a fresh install is Games and videos
    EXPECT("ok *games Games and videos: ", "setups");
    EXPECT_HAS("| custom My own settings: ", "setups");
    EXPECT_HAS(
        "| [x] Subtitles on screen | Move subtitles | Use R-TP0 for > [(o) Games and videos, VRChat, Meetings and "
        "calls, -, "
        "~My own settings~] | - |",
        "tray menu");
    EXPECT("ok vrchat", "setup vrchat");
    EXPECT_HAS("vrchat-osc 1.0.0 running", "outputs");
    EXPECT("err no setup named nope", "setup nope");
    EXPECT("err no tray menu entry setup:custom", "tray menu setup:custom");  // greyed out
    EXPECT("ok folder=" + dir, "plugin-setting transcriber folder " + dir);
    EXPECT("ok", "tray menu setup:meetings");
    EXPECT("ok badge=none tip=R-TP0: off balloon=Meetings and calls: no subtitle on screen; what's said is saved in " +
               dir + ".",
           "tray");
    EXPECT_HAS("visible=0", "state");
    EXPECT("ok meetings", "setup");
    EXPECT_HAS("vrchat-osc 1.0.0 off", "outputs");
    EXPECT("ok recording=true", "plugin-setting transcriber recording");
    EXPECT("ok post_ms=1000", "plugin-setting listening post_ms");
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(10000), "quits cleanly");
    std::filesystem::remove_all(rty::widen(dir), ec);  // the first run's recording, empty: no speech came

    start_app("setups", true, L"plugins");  // Saving starts off after a restart; Meetings turns it on again
    EXPECT("ok meetings", "setup");
    EXPECT("ok recording=true", "plugin-setting transcriber recording");
    EXPECT("ok", "result final Said in the meeting.");
    EXPECT("ok recording=false", "plugin-setting transcriber recording false");
    std::string written = "ok";  // the writer is on its own thread
    for (int i = 0; i < 40 && (written = send("debug-log-has recording stopped: 1 cues")) != "ok"; ++i) Sleep(50);
    ASSERT_STR("ok", written);
    ASSERT_STR("Said in the meeting.\n", read_txt(dir));
    EXPECT("ok meetings", "setup");  // Saving turned off by hand: still Meetings
    EXPECT("ok post_ms=700", "plugin-setting listening post_ms 700");
    EXPECT("ok custom", "setup");
    EXPECT_HAS("~(o) My own settings~", "tray menu");
}

// Home's "Use R-TP0 for" shows the setup the settings match at all times, whichever page changed them (greta, S-g).
RTY_APP_TEST(test_home_follows_the_setup) {
    start_app("home-setup", false, L"plugins");
    EXPECT("ok", "settings show");
    EXPECT("ok page=home", "settings-page home");
    EXPECT("ok games", "setup");
    EXPECT("ok Games and videos", "home-setup");
    EXPECT("ok post_ms=900", "plugin-setting listening post_ms 900");  // speech detection, with Home shown
    EXPECT("ok custom", "setup");
    EXPECT("ok My own settings", "home-setup");
    EXPECT("ok post_ms=1000", "plugin-setting listening post_ms 1000");
    EXPECT("ok Games and videos", "home-setup");
    EXPECT("ok on-screen off", "output on-screen off");  // an output
    EXPECT("ok custom", "setup");
    EXPECT("ok My own settings", "home-setup");
    EXPECT("ok on-screen running", "output on-screen on");
    EXPECT("ok Games and videos", "home-setup");
    EXPECT("ok", "theme dark");  // a theme isn't part of a setup
    EXPECT("ok Games and videos", "home-setup");
}

// Text while someone talks (issue #16) came with a pause of 1 s: a saved 0.5 s, a setup's own until then, moves once.
RTY_APP_TEST(test_saved_clip_lengths_move_once) {
    start_app("pause");
    std::wstring ini = app_test::g_settings + L"\\settings.ini";
    auto restart = [&](const std::string& settings) {  // with these settings, or its own if there are none
        app_test::stop_app();
        if (!settings.empty()) TEST_ASSERT_TRUE(app_test::write_file(ini, settings));
        start_app("pause", true);
    };
    // As 1.0.1 saves them at its first start, untouched.
    restart("[listening]\nmin_level_db=-50\nmax_ms=5000\nmin_speech_ms=300\nbacklog_ms=1000\npost_ms=500\n");
    EXPECT("ok post_ms=1000", "plugin-setting listening post_ms");
    EXPECT("ok max_ms=25000", "plugin-setting listening max_ms");
    EXPECT("ok games", "setup");
    EXPECT("ok post_ms=500", "plugin-setting listening post_ms 500");  // the user's own choice from now on
    EXPECT("ok max_ms=5000", "plugin-setting listening max_ms 5000");
    restart("");
    EXPECT("ok post_ms=500", "plugin-setting listening post_ms");
    EXPECT("ok max_ms=5000", "plugin-setting listening max_ms");
    restart("[listening]\npost_ms=700\nmax_ms=8000\n");
    EXPECT("ok post_ms=700", "plugin-setting listening post_ms");
    EXPECT("ok max_ms=8000", "plugin-setting listening max_ms");
}
