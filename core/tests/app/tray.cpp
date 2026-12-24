// The tray icon and the message pill.
#include "app_test.h"
#include "window.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

// #222: a box shown while starting (here: the log can't be written) runs a message loop, so commands arrive before the
// plugins and the tray are there. Those that need them say "err still starting" instead of crashing the app.
RTY_APP_TEST(test_commands_while_starting) {
    std::wstring log = app_test::local_dir() + L"\\run" + app_test::suffix() + L".log";
    std::error_code ec;
    std::filesystem::remove(log, ec);              // the app wipes it at every start anyway
    std::filesystem::create_directories(log, ec);  // a folder there: "Can't write the log file" stays open
    ipc_set_port(app_test::port());
    TEST_ASSERT_EQUAL_STRING("err no running instance", send("ping").c_str());
    TEST_ASSERT_EQUAL(STILL_ACTIVE,
                      app_test::launch(L"--plugin-dir \"" + app_test::build_dir() + L"\\test-plugins\"", 0));
    std::string reply;
    for (ULONGLONG t = GetTickCount64(); GetTickCount64() - t < 10000 && (reply = send("ping")) != "ok pong";)
        Sleep(100);
    std::string tray = send("tray"), open = send("tray open"), models = send("models");
    std::string after = send("ping");                // still alive
    TerminateProcess(app_test::g_proc.hProcess, 0);  // the box would wait for good
    WaitForSingleObject(app_test::g_proc.hProcess, 5000);
    CloseHandle(app_test::g_proc.hProcess);
    app_test::g_proc = {};
    std::filesystem::remove(log, ec);
    ASSERT_STR("ok pong", reply);
    ASSERT_STR("err still starting", tray);
    ASSERT_STR("err still starting", open);
    ASSERT_STR("err still starting", models);
    ASSERT_STR("ok pong", after);
}

// The message pill above the subtitle (SPEC §5): each kind in both themes, for the PR's screenshots; info doesn't
// replace a young warning; a warning also goes to the tray; progress stays until it ends.
RTY_APP_TEST(test_message_pill) {
    start_app("pill");
    // As the subtitle, within limits: 20 px text at the default 28 pt, 14 px (the least) at the smallest, 8 pt.
    // Each pill and the subtitle under it are saved for the PR, to be put together as they show.
    EXPECT("ok", "text Hello there");
    int heights[2];
    for (int size : {28, 8}) {
        EXPECT("ok font_size=" + std::to_string(size), "set font_size " + std::to_string(size));
        std::string at = tmp("pill-over-" + std::to_string(size));
        EXPECT("ok", "screenshot subtitle " + at + "-subtitle.png");
        for (std::string show :
             {"info Speech model ready", "progress 0.42 Downloading the speech model · 42% · about 2 minutes left"}) {
            EXPECT("ok", "pill clear");
            EXPECT("ok", "pill " + show);
            std::string state = send("pill"), kind = show.substr(0, show.find(' '));
            heights[size == 8] = std::stoi(state.substr(state.find("height=") + 7));
            EXPECT("ok", "screenshot pill " + at + "-" + kind + ".png");
        }
    }
    TEST_ASSERT_LESS_THAN(heights[0], heights[1]);
    EXPECT("ok font_size=28", "set font_size 28");
    const char* warning = "Ctrl+Alt+L is taken by another app. Pick other keys for Start or stop listening.";
    for (const char* theme : {"light", "dark"}) {
        EXPECT_HAS(std::string("ok theme=") + theme, std::string("theme ") + theme);
        auto shot = [&](const std::string& kind, const std::string& show) {
            EXPECT("ok", "pill clear");
            EXPECT("ok", "pill " + show);
            EXPECT_HAS("ok kind=" + kind + " text=", "pill");
            EXPECT("ok", "screenshot pill " + tmp("pill-" + kind + "-" + theme + ".png"));
        };
        shot("info", "info Speech model ready");
        shot("progress", "progress 0.42 Downloading the speech model · 42% · about 2 minutes left");
        shot("warning", std::string("warning ") + warning);
    }
    EXPECT_HAS(" balloon=", "tray");  // no balloon: the tray's badge is the lasting sign (a warning's state)
    TEST_ASSERT_TRUE(send("tray").find(warning) == std::string::npos);
    EXPECT("ok", "pill info hint");  // the warning is under 4 s old: it stays
    EXPECT_HAS("ok kind=warning", "pill");
    EXPECT("ok", "pill progress 0.5 Downloading");
    Sleep(15200);                                                          // the warning ends...
    EXPECT_HAS("ok kind=progress text=Downloading progress=50%", "pill");  // ...and the progress comes back
    EXPECT("ok", "pill end");
    EXPECT("ok none", "pill");
    EXPECT("err usage: pill", "pill sideways");
    EXPECT("err usage: pill progress", "pill progress soon");
}

// The tray icon (issue #77): always there, its menu follows the app, double-click opens the settings, and the first
// close of the settings window says the app still runs.
RTY_APP_TEST(test_tray) {
    start_app("tray");
    EXPECT("ok badge=none tip=R-TP0: off balloon=", "tray");
    EXPECT("ok", "tray icon " + tmp("tray-none.png"));
    EXPECT(
        "ok Start listening (Ctrl+Alt+L) | [x] Subtitles on screen | Move subtitles | Use R-TP0 for > [(o) Games and "
        "videos, VRChat, Meetings and calls, -, ~My own settings~] | - | *Settings* | Debug window | - | "
        "Report a problem\u2026 | Quit R-TP0",
        "tray menu");
    // Its state (greta's #54 "Status on the tray icon"): one badge, error > warning > update; the problem's line
    // first in the menu, opening Home with its bar; the badge stays until the problem is fixed, closed bar or not.
    EXPECT("ok", "tray update 0.2.0");
    EXPECT("ok badge=update tip=R-TP0: version 0.2.0 is out balloon=", "tray");
    EXPECT("ok", "tray icon " + tmp("tray-update.png"));
    EXPECT_HAS("ok shortcut:listen",
               "warning set shortcut:listen|Ctrl+Alt+L is taken by another app|Pick another.|Change shortcut");
    EXPECT("ok badge=warning tip=R-TP0: Ctrl+Alt+L is taken by another app balloon=", "tray");
    EXPECT("ok", "tray icon " + tmp("tray-warning.png"));
    EXPECT_HAS("ok Ctrl+Alt+L is taken by another app… | Update to 0.2.0… | - | Start listening", "tray menu");
    EXPECT("ok", "tray menu open");
    Sleep(300);
    EXPECT("ok", "screenshot menu " + tmp("tray-menu-warning.png"));
    EXPECT("ok", "tray menu close");
    // The menu takes the app's theme, not only Windows' (UI audit, finding 5): its mean brightness, text included.
    for (const char* theme : {"dark", "light"}) {
        EXPECT_HAS("ok theme=" + std::string(theme), std::string("theme ") + theme);
        EXPECT("ok", "tray menu open");
        HWND menu = nullptr;
        for (int i = 0; i < 50 && !(menu = app_window(L"#32768")); ++i) Sleep(20);
        TEST_ASSERT_NOT_NULL_MESSAGE(menu, theme);
        finish_painting(menu);
        // A menu is drawn by DWM: GetDC reads it black, PrintWindow (as `screenshot` does) draws it.
        RECT rc;
        GetWindowRect(menu, &rc);
        const int w = rc.right - rc.left, h = rc.bottom - rc.top;
        BITMAPINFO bi{};
        bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        void* bits = nullptr;
        HDC dc = CreateCompatibleDC(nullptr);
        HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        HGDIOBJ old = SelectObject(dc, bmp);
        TEST_ASSERT_TRUE_MESSAGE(PrintWindow(menu, dc, PW_RENDERFULLCONTENT), theme);
        GdiFlush();
        double sum = 0;
        for (int i = 0; i < w * h; ++i) sum += GetGValue(((const COLORREF*)bits)[i]);
        const double mean = w * h ? sum / (double)(w * h) : 0;
        SelectObject(dc, old);
        DeleteObject(bmp);
        DeleteDC(dc);
        const std::string why = std::string(theme) + ": mean green " + std::to_string((int)mean) + " of " +
                                std::to_string(w) + "x" + std::to_string(h);
        TEST_ASSERT_TRUE_MESSAGE(*theme == 'd' ? mean < 110 : mean > 170, why.c_str());
        EXPECT("ok", "tray menu close");
    }
    EXPECT_HAS("ok listen", "warning set listen|Couldn't start listening|The sound device isn't there.|Try again");
    EXPECT_HAS("ok badge=error tip=R-TP0: Couldn't start listening", "tray");
    EXPECT("ok", "tray icon " + tmp("tray-error.png"));
    EXPECT_HAS("ok", "warning close");  // Home's ✕ hides the bar only
    EXPECT_HAS("ok badge=error", "tray");
    EXPECT("ok", "tray menu problem");
    EXPECT_HAS("settings=visible", "state");
    EXPECT("ok page=home", "settings-page");
    EXPECT("ok settings=hidden", "settings hide");
    EXPECT_HAS("ok", "warning clear listen");  // fixed: the warning before it shows again
    EXPECT_HAS("ok badge=warning", "tray");
    EXPECT_HAS("ok", "warning clear shortcut:listen");
    EXPECT("ok", "tray update none");
    EXPECT("ok badge=none tip=R-TP0: off balloon=", "tray");
    EXPECT("ok", "tray menu subtitle");  // subtitles off: the app shows only the tray icon
    EXPECT_HAS("visible=0", "state");
    EXPECT_HAS("| Subtitles on screen |", "tray menu");
    EXPECT("ok", "tray menu subtitle");
    EXPECT_HAS("visible=1", "state");
    EXPECT("ok", "tray open");  // a double-click
    EXPECT_HAS("settings=visible", "state");
    EXPECT("ok settings=hidden", "settings close");
    EXPECT(
        "ok badge=none tip=R-TP0: off balloon=R-TP0 is still running. Double-click its icon here to open the settings.",
        "tray");
    EXPECT("ok", "tray menu settings");
    EXPECT_HAS("settings=visible", "state");
    EXPECT("ok", "tray menu debug");
    EXPECT("ok debug=visible", "debug show");
    EXPECT("err no tray menu entry nope", "tray menu nope");
    EXPECT("ok", "tray menu quit");
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(10000), "Quit R-TP0 exits cleanly");
    start_app("tray", true);  // the close hint was shown once: not again
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok settings=hidden", "settings close");
    EXPECT("ok badge=none tip=R-TP0: off balloon=", "tray");
}

// --lang (issue #132): longer English, a language from the settings folder's file, and a broken one, which is logged.
RTY_APP_TEST(test_lang) {
    start_app("lang", false, L"test-plugins", L"--lang long");
    EXPECT_HAS("| *Settings lon* | - | ", "tray menu");
    EXPECT("ok badge=none tip=R-TP0: off lon balloon=", "tray");
    app_test::stop_app();
    std::filesystem::create_directory(app_test::g_settings + L"\\languages");
    std::wstring file = app_test::g_settings + L"\\languages\\de.ini";
    TEST_ASSERT_TRUE(app_test::write_file(file, "[tray]\nstart_listening = Zuhören\ntip_update = {version} ist da\n"));
    start_app("lang", true, L"test-plugins", L"--lang de");
    EXPECT_HAS("ok Zuhören (Ctrl+Alt+L) | [x] Subtitles on screen | ", "tray menu");  // the rest from English
    EXPECT("ok", "tray update 0.2.0");
    EXPECT("ok badge=update tip=0.2.0 ist da balloon=", "tray");
    app_test::stop_app();
    TEST_ASSERT_TRUE(app_test::write_file(file, "[tray]\nquit = Beenden\nno equals sign\n"));
    start_app("lang", true, L"test-plugins", L"--lang de");
    EXPECT_HAS("| Quit R-TP0", "tray menu");
    EXPECT_LOG("--lang: can't read line 3 of .*de\\.ini");
}
