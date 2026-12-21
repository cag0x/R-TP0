// The app as a user drives it: started for real, driven over IPC, checked by its replies, run.log and files.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <thread>
#include <windows.h>
#include <commctrl.h>
#include "app_test.h"
#include "rty/core/audio_file.h"
#include "talk.h"
#include "rty/app/pill.h"
#include "rty/plugins/plugin_api.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

static int box_height() {
    std::smatch m;
    std::string state = send("state");
    if (!std::regex_search(state, m, std::regex(R"(rect=-?\d+,-?\d+,\d+,(\d+))"))) return -1;
    return std::atoi(m[1].str().c_str());
}

static bool is_png(const std::string& path) {
    return app_test::read_file(rty::widen(path)).rfind("\x89PNG\r\n\x1a\n", 0) == 0;
}

static void test_starts_with_plugins() {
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
    for (std::string want : {"echo-engine engine 1.0", "echo-output output 1.0", "level-detector detector 1.0",
                             "noise-gate denoiser 1.0", "bad-magic.dll REJECTED not an R-TP0 plugin (wrong magic)",
                             bad_abi.c_str(), "bad-compiler.dll REJECTED built with compiler \"some other compiler\"",
                             "no-export.dll REJECTED not an R-TP0 plugin (no rty_plugin_info export)",
                             "not-a-dll.dll REJECTED can't load it"})
        TEST_ASSERT_TRUE_MESSAGE(plugins.find(want) != std::string::npos, want.c_str());
    EXPECT("ok results=1 flags=2 language=en text=echo 16000 samples", "plugin-test echo-engine");
    EXPECT("err no loaded engine plugin named bad-magic", "plugin-test bad-magic");
    EXPECT_LOG(R"(rejected .*bad-magic\.dll: not an R-TP0 plugin)");
    EXPECT_LOG(R"(\[echo-engine\]\[Plugins\]\[App\] echo_engine\.cpp:\d+  created)");
    // A second copy finds the first, has it show its settings window and exits 3; the first keeps the log.
    TEST_ASSERT_EQUAL(3, app_test::launch(L"--settings-dir \"" + app_test::g_settings + L"\"", 10000));
    EXPECT_HAS("settings=visible", "state");
    EXPECT_LOG(R"(info  \[App\] main\.cpp:\d+  started)");
}

// The settings window (issue #77): its navigation, in #54's order; the debug window only with --debug.
static void test_settings_window() {
    start_app("window", false, L"test-plugins", L"");  // without --debug
    EXPECT("err no debug window: start R-TP0 with --debug", "debug show");
    EXPECT("err no debug window: start R-TP0 with --debug", "debug-log-has started");
    EXPECT("ok settings=visible cues=hidden", "settings show");  // no focus ring for mouse users
    EXPECT("ok page=home", "settings-page");
    EXPECT("ok", "settings-key down");  // the keyboard moves in the navigation and shows the focus ring
    EXPECT("ok page=subtitles", "settings-page");
    EXPECT("ok settings=hidden cues=shown", "settings hide");
    EXPECT("ok settings=visible cues=hidden", "settings show");  // reopening hides it again
    EXPECT("ok page=home", "settings-page home");
    // nav v4: six entries, each followed by the pages under it (plugin pages by their job)
    const std::string pages = send("settings-page list");
    auto listed = [](const std::string& plugins) {  // in the order the folder lists the plugins
        return "ok home | subtitles | where subtitles go | echo output | listening | speech model | " + plugins +
               " | shortcuts | plugins | about and help";
    };
    TEST_ASSERT_TRUE_MESSAGE(
        pages == listed("level detector | noise gate") || pages == listed("noise gate | level detector"),
        pages.c_str());
    EXPECT("ok page=subtitles", "settings-page next");  // Ctrl+Tab: the navigation's entries only
    EXPECT("ok page=listening", "settings-page next");
    EXPECT("ok page=subtitles", "settings-page prev");
    EXPECT("ok page=home", "settings-page prev");
    EXPECT("ok page=about and help", "settings-page prev");  // round the end
    EXPECT("ok page=plugins", "settings-page plugins");
    EXPECT_HAS("| *Settings* | - | Report a problem\u2026 | Quit R-TP0", "tray menu");  // no Debug window
    EXPECT("ok", "screenshot settings " + tmp("app-window-plugins.png"));
    EXPECT("ok settings=hidden", "settings hide");
}

// nav v4 (B2): a page under another shows its path with the parent as a link, ← Back goes back the way it came, and
// a plugin's page says which plugin it's from.
static void test_navigation() {
    start_app("nav");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=home", "settings-page");
    EXPECT("ok path=Home | back=off | from=-", "settings-page path");
    EXPECT("err no page to go back to", "settings-page back");
    EXPECT("err this page has no parent", "settings-page up");
    EXPECT_HAS("Where subtitles go: link", "page subtitles");  // Subtitles leads to its pages
    EXPECT_HAS("ok Speech model: link | ", "page listening");  // Listening to the speech model, at the top
    std::string rows = send("page listening");
    TEST_ASSERT_TRUE_MESSAGE(rows.find("Speech model", 4) == std::string::npos, rows.c_str());  // once (ada)
    EXPECT("ok page=echo output", "settings-page echo output");
    EXPECT("ok path=Subtitles \u203a Echo output | back=on | from=Echo ", "settings-page path");  // output: Subtitles
    EXPECT("ok", "screenshot settings " + tmp("app-nav-plugin-page.png"));
    EXPECT("ok page=subtitles", "settings-page up");  // the path's link
    EXPECT("ok page=echo output", "settings-page back");
    EXPECT("ok page=home", "settings-page back");
    EXPECT("err no page to go back to", "settings-page back");
    EXPECT("ok page=level detector", "settings-page listening \u203a level detector");                // by its path
    EXPECT("ok path=Listening \u203a Level detector | back=on | from=Level ", "settings-page path");  // a detector
    EXPECT("ok page=where subtitles go", "settings-page where subtitles go");
    EXPECT("ok path=Subtitles \u203a Where subtitles go | back=on | from=-", "settings-page path");
    EXPECT("ok page=listening", "settings-page speech detection");  // the old name still works (#120, #121)
    EXPECT("ok settings=hidden", "settings hide");
}

/// Waits up to 3 s for the subtitle's state to contain what's wanted: the buttons wait 500 ms for the mouse to rest,
/// then fade in on 15 ms timers, which a busy machine stretches.
/// @param want What the reply to `subtitle` must contain.
static void wait_subtitle(const std::string& want) {
    std::string got;
    for (int i = 0; i < 30 && (got = send("subtitle")).find(want) == std::string::npos; ++i) Sleep(100);
    TEST_ASSERT_TRUE_MESSAGE(got.find(want) != std::string::npos, ("want " + want + " in " + got).c_str());
}

// The Windows 10 paths (SPEC §5b), forced on any Windows with --compat win10: Segoe UI, MDL2 Assets, a flat frame.
static void test_compat_win10() {
    start_app("win10", false, L"test-plugins", L"--compat win10");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok text_font=Segoe UI | icon_font=Segoe MDL2 Assets | frame=flat", "shell");
    EXPECT("ok", "screenshot settings " + tmp("app-win10.png"));
    EXPECT("ok", "pill clear");  // the start hint
    EXPECT("ok", "pill progress 0.42 Downloading the speech model · 42% · about 2 minutes left");
    // With Settings in front the pill leaves progress out (it shows it itself), but Windows won't let a test bring
    // a window to the front: that's a human step. Hidden, the pill shows it.
    EXPECT_HAS("ok settings=hidden", "settings hide");
    Sleep(700);  // the pill looks at the window in front twice a second
    EXPECT_HAS("progress=42% shown=1", "pill");
    EXPECT("ok", "screenshot pill " + tmp("pill-progress-win10.png"));
    EXPECT("ok", "text Hello there");
    EXPECT("ok", "subtitle hover settings");  // the buttons in Segoe MDL2 Assets
    wait_subtitle("buttons=shown hot=settings");
    Sleep(300);
    EXPECT("ok", "screenshot buttons " + tmp("buttons-win10.png"));
}

// The message pill above the subtitle (SPEC §5): each kind in both themes, for the PR's screenshots; info doesn't
// replace a young warning; a warning also goes to the tray; progress stays until it ends.
static void test_message_pill() {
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
static void test_tray() {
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
static void test_lang() {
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

// A place saved before the app was DPI aware is in pixels at 100 %: scaled once to real ones (here 150 %, --dpi 144).
static void test_place_migrates() {
    std::wstring dir = app_test::build_dir() + L"\\tmp\\app-migrate";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir, ec);
    app_test::write_file(dir + L"\\settings.ini", "[subtitle]\nx=100\ny=200\nwidth=400\n");
    start_app("migrate", true, L"test-plugins", L"--dpi 144");
    EXPECT_HAS("x=150 y=300 width=600", "subtitle");
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(10000));
    start_app("migrate", true, L"test-plugins", L"--dpi 144");  // once only
    EXPECT_HAS("x=150 y=300 width=600", "subtitle");
}

static void test_ipc_token() {
    start_app("token");
    std::wstring file = app_test::local_dir() + L"\\ipc-token" + app_test::suffix();
    std::string token = app_test::read_file(file);
    TEST_ASSERT_EQUAL(64, token.size());  // 256 random bits, in hex
    app_test::write_file(file, "wrong");
    std::string reply = send("ping");
    app_test::write_file(file, token);
    ASSERT_STR("err bad token", reply);
    EXPECT("ok pong", "ping");
    EXPECT_LOG("a connection without the right token was refused");
}

// Issue #124: a second copy on its own IPC port runs beside the first; both answer, --send reaches each, and the second
// keeps its own token and log. Everything about the second copy is read before any check, so a failed check (which
// leaves the test) never leaves it running.
static void test_second_copy_on_its_own_port() {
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
    for (int i = 0; i < 100 && send("ping") != "ok pong"; ++i) Sleep(100);
    std::string pong = send("ping");
    DWORD sent = app_test::launch(L"--ipc-port " + b + L" --send ping", 10000);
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
    TEST_ASSERT_EQUAL(64, token.size());
    TEST_ASSERT_TRUE_MESSAGE(log.find("IPC on 127.0.0.1:" + std::to_string(port)) != std::string::npos,
                             "the second copy's run log");
    EXPECT("ok pong", "ping");  // the first copy, on its own port
    TEST_ASSERT_TRUE(app_test::log_has("IPC on 127.0.0.1:" + std::to_string(app_test::port())));
}

static void test_capture_loopback() {
    start_app("capture");
    EXPECT("ok recording", "capture start");  // the default output, silent or not
    Sleep(1000);
    std::string got = send("capture take echo-engine");
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(got, std::regex(R"(seconds=(0\.[89]|1\.\d).*text=echo 1\d{4} samples)")),
                             got.c_str());
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("text=echo"), "run.log keeps what was heard at info");
    EXPECT("ok stopped", "capture stop");
    EXPECT("ok recording", "capture start");
    Sleep(1000);
    EXPECT("ok seconds=1", "capture save " + tmp("app-capture.wav"));
    EXPECT("ok stopped", "capture stop");
    EXPECT("err usage: capture", "capture sideways");
}

static void test_devices_by_driver() {
    start_app("drivers");
    std::string got = send("devices");
    TEST_ASSERT_TRUE_MESSAGE(got.find(" | WASAPI: Output: ") != std::string::npos, got.c_str());
    // Grouped: every WASAPI source, then DirectSound, then MME, each driver's microphone opened through it.
    const char* drivers[] = {"WASAPI", "DirectSound", "MME"};
    bool recorded[3] = {};
    size_t last_group = 0;
    std::regex source(R"( \| (\w+): (Output|Microphone): ([^|]*[^ |]))");
    std::smatch m;
    for (auto it = got.cbegin(); std::regex_search(it, got.cend(), m, source); it = m[0].second) {
        size_t group = std::find(drivers, drivers + 3, m[1].str()) - drivers;
        TEST_ASSERT_TRUE_MESSAGE(group < 3 && group >= last_group, got.c_str());
        last_group = group;
        if (m[2] != "Microphone" || recorded[group]) continue;
        recorded[group] = true;  // the first microphone of each driver records through it
        EXPECT("ok recording", "capture start " + m[1].str() + ": Microphone: " + m[3].str());
        Sleep(1500);
        EXPECT("ok seconds=1", "capture save " + tmp("app-capture-" + m[1].str() + ".wav"));
    }
    EXPECT("ok stopped", "capture stop");
    EXPECT("err no source MME: Microphone: nothing", "capture start MME: Microphone: nothing");
}

static void test_listening_and_lost_device() {
    start_app("listen");
    EXPECT("ok |", "devices");
    EXPECT("ok source=Default output", "plugin-setting input source");
    EXPECT("ok engine=echo-engine", "plugin-setting input engine");
    EXPECT("ok listen=false", "plugin-setting input listen");
    if (send("plugin-setting input model").find(".bin") != std::string::npos) {  // a model file to listen with
        EXPECT("ok listen=true", "plugin-setting input listen true");
        Sleep(500);
        EXPECT("ok running=1", "live state");
        EXPECT("ok", "live heard");
        EXPECT("ok listen=false", "plugin-setting input listen false");
        Sleep(500);
        EXPECT("ok running=0", "live state");
    }
    // A device that goes away (unplugged, disabled): listening waits and carries on by itself when it's back.
    EXPECT("ok running=1 waiting=0", "live start echo-engine");
    EXPECT("ok running=1", "live lose");
    Sleep(1500);
    EXPECT("ok running=1 waiting=0", "live state");
    EXPECT_HAS(" wait_p99=", "live state");  // how long audio waits for the detector
    EXPECT_LOG("the default output is gone: waiting for it");
    EXPECT_LOG("the default output is back: listening again");
    EXPECT("ok running=0", "live stop");
}

// The engine is in the middle of a long clip: the app still answers at once, the clip's text never shows, and
// listening again, loading a model and quitting don't hang on it.
static void test_stop_while_transcribing() {
    auto quick = [](const std::string& command) {
        ULONGLONG t = GetTickCount64();
        std::string reply = send(command);
        TEST_ASSERT_LESS_THAN_MESSAGE(2000, (int)(GetTickCount64() - t), command.c_str());
        return reply;
    };
    std::string wav = tmp("app-talk.wav"), why;
    auto feed = [&] {
        EXPECT("ok running=1", "live feed " + wav);
        for (int i = 0; i < 50 && send("live state").find("clips=1") == std::string::npos; ++i) Sleep(100);
        EXPECT_HAS("clips=1 results=0", "live state");
    };
    SetEnvironmentVariableA("RTY_ECHO_DELAY_MS", "6000");
    start_app("stop-busy");  // makes the tmp folder
    TEST_ASSERT_TRUE_MESSAGE(rty::audio::write_wav(rty::widen(wav), talk(), why), why.c_str());
    SetEnvironmentVariableA("RTY_ECHO_DELAY_MS", nullptr);
    EXPECT("ok running=1", "live start echo-engine");
    feed();
    ASSERT_STR("ok running=0", quick("live stop").substr(0, 12).c_str());
    EXPECT_LOG("stopped; the engine finishes its clip");
    ASSERT_STR("ok running=1", quick("live start echo-engine").substr(0, 12).c_str());
    Sleep(7000);  // past the first clip's end
    EXPECT_HAS("results=0", "live state");
    TEST_ASSERT_TRUE_MESSAGE(send("state").find("echo") == std::string::npos, "the stopped clip's text is shown");
    feed();
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL_MESSAGE(0, app_test::wait_exit(4500), "quitting waits for the engine");
    EXPECT_LOG("exiting without waiting for the engine");
}

// Quitting while a model loads doesn't wait for the load either.
static void test_quit_while_loading() {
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

// The subtitle's text once it contains part, polled (results from a proxy arrive later); "" if it never does.
static std::string subtitle_has(const std::string& part) {
    std::string state;
    for (int i = 0; i < 40; ++i, Sleep(50))
        if ((state = send("state")).find(part) != std::string::npos) return state;
    return "";
}

static void test_results_over_ipc() {
    start_app("results");
    std::string line;
    uintptr_t listener = ipc_open("results listen");
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    ASSERT_STR("ok", line);
    EXPECT("ok", "result final plain");  // no proxy: straight to the outputs and the listener
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("flags":["final"])") != std::string::npos, line.c_str());
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("text":"plain")") != std::string::npos, line.c_str());

    uintptr_t proxy = ipc_open("results proxy 1500");
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    ASSERT_STR("ok", line);
    uintptr_t second = ipc_open("results proxy");
    TEST_ASSERT_TRUE(ipc_read(second, line, 2000));
    ASSERT_STR("err a proxy is already connected", line);
    ipc_close(second);

    EXPECT("ok", "result clear+final original");  // the proxy changes it
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("id":1)") != std::string::npos, line.c_str());
    TEST_ASSERT_TRUE(send("state").find("text=original") == std::string::npos);  // held: no output has it yet
    ipc_write(proxy, R"({"id":1,"text":"changed"})");
    TEST_ASSERT_FALSE(subtitle_has("text=changed").empty());
    TEST_ASSERT_TRUE(ipc_read(listener, line, 2000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("text":"changed")") != std::string::npos, line.c_str());

    EXPECT("ok", "result clear+final dropped");  // the proxy drops it
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    ipc_write(proxy, R"({"id":2,"drop":true})");
    EXPECT("ok", "result clear+final next");  // unanswered: passed on as it was after 1.5 s
    TEST_ASSERT_TRUE(ipc_read(proxy, line, 2000));
    TEST_ASSERT_TRUE(ipc_read(listener, line, 4000));
    TEST_ASSERT_TRUE_MESSAGE(line.find(R"("text":"next")") != std::string::npos, line.c_str());  // not "dropped"

    ipc_close(proxy);  // gone: results go straight on again
    Sleep(300);
    EXPECT("ok", "result clear+final direct");
    EXPECT_HAS("text=direct", "state");
    ipc_close(listener);
}

static void test_outputs_get_results() {
    start_app("outputs");
    EXPECT("ok on-screen built-in running | echo-output 1.0 off", "outputs");  // the subtitle on, plugins off
    EXPECT("ok", "result final hello from the app");
    EXPECT_HAS("text=hello from the app", "state");
    EXPECT("ok echo-output running", "output echo-output on");
    EXPECT("ok", "result final hello from the app");
    EXPECT("ok", "result partial and more");
    EXPECT_HAS("text=hello from the app hello from the app and more", "state");  // partial follows final
    EXPECT("ok", "result clear+final+paragraph fresh");
    EXPECT_HAS("text=fresh", "state");
    EXPECT("err usage: result", "result loud nope");
    EXPECT_LOG(
        R"(\[Sender\]\[echo-output\]\[Plugins\]\[App\] echo_output\.cpp:\d+  echo: got "hello from the app" flags=2)");
    EXPECT("ok on-screen off", "output on-screen off");
    EXPECT("ok visible=0", "state");
    EXPECT("ok on-screen running", "output on-screen on");
    EXPECT("ok visible=1", "state");
    EXPECT("err no output named nope", "output nope on");
    EXPECT("err usage: output <name> on|off", "output on-screen maybe");
    EXPECT("ok page=where subtitles go", "settings-page where subtitles go");
    EXPECT_HAS("ok Subtitles on screen: toggle link | ", "page outputs");  // plain names, not "on-screen"
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok", "theme dark");
    EXPECT("ok", "screenshot settings " + tmp("app-outputs-dark.png"));
}

static HWND app_window(const wchar_t* cls) {
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, cls, nullptr));) {
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        if (pid == app_test::g_proc.dwProcessId) return w;
    }
    return nullptr;
}

// #149: an output that can't start says so once, and a Folder setting without a folder isn't an empty row.
static void test_texts_without_folder() {
    start_app("no-folder");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=echo output", "settings-page echo output");
    EXPECT("ok folder=", "plugin-setting echo-output folder ");
    HWND page = nullptr, wnd = app_window(L"rty-settings");
    while ((page = FindWindowExW(wnd, page, L"rty-page", nullptr)) && !IsWindowVisible(page)) {}
    TEST_ASSERT_NOT_NULL(FindWindowExW(page, nullptr, L"STATIC", L"No folder chosen"));
    EXPECT("ok", "screenshot settings " + tmp("app-no-folder.png"));
    EXPECT("ok page=where subtitles go", "settings-page where subtitles go");
    EXPECT_HAS("err", "output echo-output on");
    EXPECT_HAS("echo-output 1.0 couldn't start, see the log", "outputs");
    EXPECT_HAS("ok info: Echo couldn't start. To see why, open the log folder in About and help.: | ", "page outputs");
    EXPECT("ok", "screenshot settings " + tmp("app-output-failed.png"));
}

// Themes (issue #80): built-in Light and Dark, theme files in the settings folder's themes\ (a 3-line one, a bad
// one, one that tries to set the window font), the pick kept across a restart.
static void test_themes() {
    std::wstring dir = app_test::build_dir() + L"\\tmp\\app-themes";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir + L"\\themes", ec);
    app_test::write_file(dir + L"\\themes\\Ocean.ini", "[theme]\nname=Ocean\ndark=true\n[window]\naccent=#00aacc\n");
    app_test::write_file(dir + L"\\themes\\broken.ini", "[theme]\nno equals sign\n");
    app_test::write_file(dir + L"\\themes\\big.ini", "[theme]\nname=Big\n[window]\nfont=Comic Sans MS\nbg=nope\n");
    start_app("themes", true);
    EXPECT("ok *system=Follow Windows* | light=Light | dark=Dark | big=Big | ocean=Ocean", "themes");
    EXPECT_LOG(R"(theme .*broken\.ini skipped: can't read line 2)");
    EXPECT_LOG(R"(theme big: bg "nope" isn't a color, ignored)");
    EXPECT_LOG(R"(theme big: font can't be set by a theme, ignored)");
    EXPECT("err no theme nope (see `themes`)", "theme nope");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=subtitles", "settings-page subtitles");
    EXPECT("ok theme=light name=Light dark=false", "theme light");
    EXPECT("ok", "screenshot settings " + tmp("app-theme-light.png"));
    EXPECT("ok theme=dark name=Dark dark=true", "theme dark");
    EXPECT("ok", "screenshot settings " + tmp("app-theme-dark.png"));
    EXPECT("ok theme=ocean name=Ocean dark=true", "theme ocean");
    EXPECT("ok", "screenshot settings " + tmp("app-theme-ocean.png"));
    app_test::stop_app();
    start_app("themes", true);  // the pick is kept
    EXPECT("ok theme=ocean name=Ocean dark=true", "theme");
    EXPECT_HAS("*ocean=Ocean*", "themes");
}

// Subtitle styles (issue #80): the built-in ones, "custom" after a change by hand, "From the theme" following the
// theme, screenshots of the subtitle and the Subtitles page's preview in each, the pick kept across a restart.
static void test_style_presets() {
    std::wstring dir = app_test::build_dir() + L"\\tmp\\app-styles";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir + L"\\themes", ec);
    app_test::write_file(dir + L"\\themes\\teal.ini", "[theme]\nname=Teal\n[subtitle]\ntext_color=#00FFFFFF\n");
    start_app("styles", true);
    EXPECT("ok", "text This is how your subtitles will look.");
    EXPECT("ok *theme=From the theme* | classic=Classic box | outline=Outline, no box | contrast=High contrast",
           "subtitle-styles");
    for (const char* id : {"theme", "classic", "outline", "contrast"}) {
        EXPECT(std::string("ok subtitle-style=") + id, std::string("subtitle-style ") + id);
        EXPECT("ok", "screenshot subtitle " + tmp(std::string("app-style-") + id + ".png"));
        EXPECT("ok", "screenshot preview " + tmp(std::string("app-preview-") + id + ".png"));
    }
    EXPECT("ok text_border=false", "get text_border");  // High contrast: a framed box, no outline
    EXPECT("ok background_border=true", "get background_border");
    EXPECT("err no subtitle style nope (see `subtitle-styles`)", "subtitle-style nope");
    EXPECT("ok background_border_width=5", "set background_border_width 5");  // by hand
    EXPECT("ok subtitle-style=custom", "subtitle-style");
    EXPECT_HAS("*custom=Custom*", "subtitle-styles");
    // From the theme follows the theme; a picked style doesn't.
    EXPECT("ok subtitle-style=theme", "subtitle-style theme");
    EXPECT("ok theme=teal", "theme teal");
    EXPECT("ok text_color=#00FFFFFF", "get text_color");
    EXPECT("ok subtitle-style=theme", "subtitle-style");
    EXPECT("ok", "screenshot preview " + tmp("app-preview-teal.png"));
    EXPECT("ok subtitle-style=outline", "subtitle-style outline");
    EXPECT("ok theme=dark", "theme dark");
    EXPECT("ok text_color=#FFFFFFFF", "get text_color");
    EXPECT("ok subtitle-style=outline", "subtitle-style");
    app_test::stop_app();
    start_app("styles", true);  // the pick and its details are kept
    EXPECT("ok subtitle-style=outline", "subtitle-style");
    EXPECT("ok text_border=true", "get text_border");
}

static void test_subtitle_style() {
    start_app("style");
    EXPECT("ok", "text héllo wörld, 你好");
    EXPECT_HAS("text=héllo wörld, 你好", "state");  // UTF-8 round-trips
    int h1 = box_height();
    EXPECT("ok font_size=28", "get font_size");
    EXPECT("ok font_size=40", "set font_size 40");
    EXPECT("err font_size must be 8-144", "set font_size 999");
    EXPECT("err font_size must be 8-144", "set font_size 12abc");
    EXPECT("err unknown setting: colour", "get colour");
    EXPECT("ok font=Consolas", "set font Consolas");
    EXPECT("ok line_spacing=150", "set line_spacing 150");
    EXPECT("ok paragraph_spacing=30", "set paragraph_spacing 30");
    int h2 = box_height();
    TEST_ASSERT_GREATER_THAN_MESSAGE(h1, h2, "a bigger font grows the box");
    EXPECT("ok", "text first paragraph\\nsecond paragraph");
    TEST_ASSERT_GREATER_THAN_MESSAGE(h2, box_height(), "a second paragraph grows the box");
    EXPECT("ok settings=visible", "settings");
    EXPECT("ok page=subtitles", "settings-page subtitles");
    EXPECT("err unknown page: foo", "settings-page foo");
    EXPECT("ok font_size=40", "settings-control font_size");  // IPC `set` reached the Settings page
    EXPECT("ok font=Consolas", "settings-control font");
    EXPECT("ok font_size=32", "settings-control font_size 32");  // typing into the Settings page...
    EXPECT("ok font_size=32", "get font_size");                  // ...changes the style
    EXPECT("ok font=Arial", "settings-control font Arial");
    EXPECT("ok font=Arial", "get font");
    EXPECT("err can't set control font_size to 999", "settings-control font_size 999");  // past the slider's end
    EXPECT("ok font_size=32", "get font_size");                                          // ...the style keeps it
    EXPECT("err unknown control: colour", "settings-control colour");
    EXPECT("ok text_color=#FFFFFFFF", "get text_color");
    EXPECT("ok background_color=#000000C8", "get background_color");
    EXPECT("ok text_color=#FFD700FF", "set text_color #ffd700");
    EXPECT("err text_color must be #RRGGBB or #RRGGBBAA", "set text_color gold");
    EXPECT("ok text_color=#FFD700FF", "settings-control text_color");                        // reached the swatch
    EXPECT("ok background_color=#10203080", "settings-control background_color #10203080");  // as if picked...
    EXPECT("ok background_color=#10203080", "get background_color");                         // ...changes the style
    EXPECT("err can't set control background_color to blue", "settings-control background_color blue");
    EXPECT("ok", "debug-log-has background_color = #10203080");
}

// The Subtitles page (#79): the style cards follow the style ("Custom" only after a hand change), the time and count
// drop-downs take their steps (and a value set by hand besides), sliders stop at their ends.
/// Find a setting (issue #79, SPEC section 1a): Ctrl+F, hits from every page, everyday words, no results, Esc twice,
/// and opening a hit: its page, the advanced settings on, its row flashed.
static void test_find_a_setting() {
    start_app("find-a-setting");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok focus=elsewhere", "find focus");
    EXPECT("ok", "settings-key ctrl+f");
    EXPECT("ok focus=box", "find focus");
    EXPECT("ok 0 ", "find m");                                          // one letter: no list
    EXPECT_HAS(" Subtitles | Size (Subtitles › Text) |", "find size");  // an everyday word first, then a name
    EXPECT("ok 1 Shortcuts | 1 setting · ↑↓ choose · Enter opens · Esc clears", "find hotkey");  // not Home's link too
    EXPECT("ok 0 No settings match \"qwzx\". Try a shorter word, like \"sound\" or \"size\".", "find qwzx");
    EXPECT_HAS("Line spacing (Subtitles › Spacing · advanced) |", "find line spa");
    EXPECT("ok advanced=off", "advanced subtitles");
    EXPECT_HAS("ok subtitles row=", "find open 1");  // Enter's way: the page, the row flashed
    EXPECT("ok advanced=on", "advanced subtitles");
    EXPECT("ok 0 ", "find");  // the box is cleared, the list closed
    EXPECT_HAS("ok 1 Frame color (Subtitles › Box behind the text) |", "find frame co");
    EXPECT("ok", "settings-key down");
    EXPECT("ok", "settings-key enter");
    EXPECT("ok page=subtitles", "settings-page");
    EXPECT("ok", "settings-key ctrl+e");
    EXPECT_HAS(" Sound (Home › What to listen to) |", "find mic");
    EXPECT("ok", "settings-key esc");  // Esc clears the box...
    EXPECT("ok focus=box", "find focus");
    EXPECT("ok 0 ", "find");
    EXPECT("ok", "settings-key esc");  // ...a second Esc goes back to the page
    EXPECT("ok focus=elsewhere", "find focus");
}

static void test_subtitles_page() {
    start_app("subtitles-page");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=subtitles", "settings-page subtitles");
    EXPECT_HAS("| Style › cards: From the theme* | Classic box | Outline, no box | High contrast | Text ›",
               "page subtitles");
    EXPECT_HAS("block: Subtitle preview", "page subtitles");
    EXPECT("ok font_size=40", "set font_size 40");  // not part of a style: still From the theme
    EXPECT_HAS("| Style › cards: From the theme* |", "page subtitles");
    EXPECT("ok text_color=#FF0000FF", "set text_color #ff0000");  // a hand change: Custom shows, picked
    EXPECT_HAS("| High contrast | Custom* |", "page subtitles");
    EXPECT("ok subtitle-style=classic", "subtitle-style classic");  // a style again: Custom goes
    EXPECT_HAS("| Classic box* | Outline, no box | High contrast | Text ›", "page subtitles");
    EXPECT("ok linger_ms=5000", "settings-control linger_ms 5000");  // "5 seconds"
    EXPECT("ok linger_ms=5000", "get linger_ms");
    EXPECT("err can't set control linger_ms to 4000", "settings-control linger_ms 4000");  // not a step...
    EXPECT("ok linger_ms=4000", "set linger_ms 4000");                                     // ...but set by hand,
    EXPECT("ok linger_ms=4000", "settings-control linger_ms");                             // it's offered too
    TEST_ASSERT_TRUE(send("page subtitles").find("Share of the speaking time") == std::string::npos);
    EXPECT("ok linger_ms=-1", "settings-control linger_ms -1");  // "Longer for longer lines"
    EXPECT_HAS("  Timing › Share of the speaking time: slider", "page subtitles");
    EXPECT("ok linger_percent=80", "settings-control linger_percent 82");  // in steps of 5
    EXPECT("ok linger_ms=3000", "settings-control linger_ms 3000");
    TEST_ASSERT_TRUE(send("page subtitles").find("Share of the speaking time") == std::string::npos);
    EXPECT("ok linger_percent=80", "get linger_percent");  // kept for when it's picked again
    EXPECT("ok sentences=3", "settings-control sentences 3");
    EXPECT("err can't set control sentences to 7", "settings-control sentences 7");  // 1-5 on the page
    EXPECT("ok text_border=true", "settings-control text_border true");
    EXPECT_HAS("  Text › Outline color: drawn button", "page subtitles");  // nested under the toggle
    EXPECT("ok background_color=#000000C8", "get background_color");
    EXPECT("ok advanced=off", "advanced subtitles");
    EXPECT("ok advanced=on", "advanced subtitles on");
    EXPECT_HAS("Spacing › Outline thickness: slider", "page subtitles");
    EXPECT("ok", "screenshot settings " + tmp("app-subtitles-page.png"));
}

// Borders around the text and the box: off by default, each with its width and color, over IPC and on the Settings
// page; in move mode the mouse over the subtitle highlights its frame, even with the borders off.
static void test_subtitle_borders() {
    start_app("borders");
    EXPECT("ok", "text Borders");
    EXPECT("ok text_border=false", "get text_border");
    EXPECT("ok background_border=false", "get background_border");
    EXPECT("ok", "screenshot subtitle " + tmp("app-borders-off.png"));
    EXPECT("ok text_border=true", "set text_border true");
    EXPECT("err text_border must be true or false", "set text_border yes");
    EXPECT("ok text_border_width=3", "set text_border_width 3");
    EXPECT("err text_border_width must be 1-10", "set text_border_width 11");
    EXPECT("ok text_border_color=#202060FF", "set text_border_color #202060");
    EXPECT("ok background_border=true", "set background_border true");
    EXPECT("ok background_border_width=4", "set background_border_width 4");
    EXPECT("ok background_border_color=#FFD700FF", "set background_border_color #ffd700");
    EXPECT("ok", "screenshot subtitle " + tmp("app-borders-on.png"));
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=subtitles", "settings-page subtitles");
    EXPECT("ok text_border=true", "settings-control text_border");                     // IPC `set` reached the checkbox
    EXPECT("ok background_border=false", "settings-control background_border false");  // as if unticked...
    EXPECT("ok background_border=false", "get background_border");                     // ...changes the style
    EXPECT("ok background_border_color=#FFD700FF", "settings-control background_border_color");
    EXPECT("ok", "screenshot settings " + tmp("app-borders-settings.png"));
    EXPECT_HAS("highlight=0", "subtitle");
    EXPECT_HAS("editing=1", "subtitle move");
    EXPECT_HAS("highlight=1", "subtitle hover");  // move mode: the frame lights up at once, borders on or off
    EXPECT("ok", "screenshot subtitle " + tmp("app-borders-hover.png"));
    EXPECT_HAS("highlight=0", "subtitle leave");
    EXPECT_HAS("editing=0", "subtitle done");
    EXPECT_HAS("highlight=0", "subtitle hover");  // not out of move mode
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(10000));
    start_app("borders", true);
    EXPECT("ok text_border=true", "get text_border");  // kept
    EXPECT("ok text_border_width=3", "get text_border_width");
    EXPECT("ok background_border=false", "get background_border");
}

static void test_color_picker() {
    start_app("picker");
    EXPECT("ok text_color=#FFD700FF", "set text_color #ffd700");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=subtitles", "settings-page subtitles");
    EXPECT("err no picker open", "picker state");
    EXPECT("ok picker=text_color", "picker open text_color");
    EXPECT("ok mode=hsv color=#FFD700FF", "picker state");
    EXPECT("ok mode=hsv color=#FF0000FF h=0 s=100 v=100 a=100", "picker type hex #FF0000");
    EXPECT("ok mode=hsv color=#800000FF h=0 s=100 v=50", "picker type v 50");
    EXPECT("ok mode=hsl", "picker mode hsl");
    EXPECT("ok mode=hsl color=#800000FF h=0 s=100 l=25", "picker state");
    EXPECT("ok mode=hsl color=#000000FF h=0 s=100 l=0", "picker type l 0");    // black, but HSL keeps saturation...
    EXPECT("ok mode=hsl color=#FF0000FF h=0 s=100 l=50", "picker type l 50");  // ...so red comes back
    EXPECT("ok mode=rgb", "picker mode rgb");
    EXPECT("ok mode=rgb color=#FFFF00FF r=255 g=255 b=0", "picker type g 255");
    EXPECT("ok mode=rgb color=#FFFF0080 r=255 g=255 b=0 a=50", "picker type a 50");
    EXPECT("ok text_color=#FFFF0080", "get text_color");            // live preview while the picker is open
    EXPECT("ok mode=rgb color=#FFFFFF80", "picker click 150 170");  // centre of the circle: no saturation
    EXPECT("ok mode=rgb color=#FF000080", "picker click 270 170");  // right edge: hue 0, full saturation
    EXPECT("ok mode=rgb color=#FF000080", "picker type hex nope");  // not a color yet: ignored
    EXPECT("err usage: picker type", "picker type h 10");           // no H box in RGB mode
    EXPECT("ok", "screenshot picker " + tmp("app-picker.png"));
    TEST_ASSERT_TRUE_MESSAGE(is_png(tmp("app-picker.png")), "the screenshot is a PNG");
    EXPECT("ok text_color=#FFD700FF", "picker cancel");  // back to where it started
    EXPECT("ok text_color=#FFD700FF", "get text_color");
    EXPECT("err no picker open", "picker state");
    EXPECT("ok picker=background_color", "picker open background_color");
    EXPECT("ok mode=hsv color=#00FF0040", "picker type hex #00ff0040");
    EXPECT("ok background_color=#00FF0040", "picker ok");
    EXPECT("ok background_color=#00FF0040", "get background_color");
    EXPECT("ok", "debug-log-has background_color = #00FF0040");
    EXPECT("ok", "debug-log-has [Settings][App]");
}

static void test_theme_follows_windows() {
    start_app("theme");
    DWORD light = 1, size = sizeof light;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    std::string system = std::string("ok theme=system ") + (light ? "name=Light dark=false" : "name=Dark dark=true");
    EXPECT(system, "theme");
    EXPECT("ok theme=light name=Light dark=false", "theme light");
    EXPECT("ok theme=dark name=Dark dark=true", "theme dark");
    EXPECT("err no theme purple (see `themes`)", "theme purple");
    EXPECT(system, "theme system");
}

static void test_plugin_settings_page() {
    start_app("plugin-page");
    EXPECT("ok page=echo output", "settings-page Echo output");
    // #79: the fields as rows of the page kit, by group; the advanced ones after "Show advanced settings"
    EXPECT(
        "ok Prefix: edit | Loud: toggle | Mood: dropdown | Pause: dropdown | Tint: drawn button | Folder: path button "
        "button | Echo \u203a Repeat: slider | Show advanced settings: toggle",
        "page echo-output");
    // B1: drop-downs are still combo boxes, drawn as the kit: a 32 px box, 36 px items, 10 before the list scrolls;
    // their items stay readable (CBS_HASSTRINGS) and a setting changed elsewhere shows in the box
    EXPECT("ok box=32 item=36 visible=10 owner-drawn picked=Calm", "dropdown mood");
    EXPECT("ok mood=happy", "plugin-setting echo-output mood happy");
    EXPECT("ok box=32 item=36 visible=10 owner-drawn picked=Happy", "dropdown Mood");
    EXPECT("ok mood=calm", "plugin-setting echo-output mood calm");
    EXPECT("err no drop-down on row Loud", "dropdown Loud");
    EXPECT("ok advanced=on", "advanced echo-output on");
    EXPECT("ok loud=false", "plugin-setting echo-output loud false");  // Volume is nested under Loud: hidden
    EXPECT(
        "ok Prefix: edit | Loud: toggle | Mood: dropdown | Pause: dropdown | Tint: drawn button | Folder: path "
        "button button | Echo \u203a Repeat: slider | Show advanced settings: toggle",
        "page echo-output");
    EXPECT("ok loud=true", "plugin-setting echo-output loud true");
    EXPECT(
        "ok Prefix: edit | Loud: toggle | Mood: dropdown | Pause: dropdown | Tint: drawn button | Folder: path "
        "button button | Echo \u203a Repeat: slider | Show advanced settings: toggle |   Advanced \u203a "
        "Volume: number",
        "page echo-output");
    EXPECT("ok advanced=off", "advanced echo-output off");
    EXPECT("err no settings page for plugin nope", "page nope");
    EXPECT("ok repeat=1", "plugin-setting echo-output repeat");
    EXPECT("ok repeat=3", "plugin-setting echo-output repeat 3");
    EXPECT("err repeat must be a whole number from 1 to 5", "plugin-setting echo-output repeat 9");
    EXPECT("ok repeat=3", "plugin-setting echo-output repeat");
    EXPECT("ok prefix=hi there", "plugin-setting echo-output prefix hi there");
    EXPECT("ok loud=true", "plugin-setting echo-output loud true");
    EXPECT("err loud must be true or false", "plugin-setting echo-output loud yes");
    EXPECT("ok mood=grumpy", "plugin-setting echo-output mood grumpy");
    EXPECT("err mood must be one of: calm happy grumpy", "plugin-setting echo-output mood sad");
    EXPECT("ok tint=#FF8000C0", "plugin-setting echo-output tint #ff8000c0");
    EXPECT("err no field nope", "plugin-setting echo-output nope 1");
    EXPECT("err no settings page for plugin echo-engine", "plugin-setting echo-engine x");
    // ABI 8: how a field is described, and what the plugin is called
    EXPECT(
        "ok type=int | label=Repeat | description=How often each line is logged | group=Echo | unit=times | "
        "style=slider | depends_on= | primary=0 | advanced=0 | choices= | labels= | filter=",
        "plugin-field echo-output repeat");
    EXPECT(
        "ok type=int | label=Pause | description= | group= | unit= | style=number | depends_on= | primary=0 | "
        "advanced=0 | choices=0;1500;3000 | labels=Never;1.5 seconds;3 seconds | filter=",
        "plugin-field echo-output pause_ms");
    EXPECT("ok pause_ms=1500", "plugin-setting echo-output pause_ms 1500");  // a step: drawn as a drop-down
    EXPECT("err pause_ms must be one of: 0 1500 3000", "plugin-setting echo-output pause_ms 1000");
    EXPECT(
        "ok type=int | label=Volume | description= | group= | unit= | style=number | depends_on=loud | "
        "primary=0 | advanced=1 | choices= | labels= | filter=",
        "plugin-field echo-output volume");
    EXPECT(
        "ok type=folder | label=Folder | description= | group= | unit= | style=number | depends_on= | "
        "primary=0 | advanced=0 | choices= | labels= | filter=",
        "plugin-field echo-output folder");
    EXPECT("err no field nope", "plugin-field echo-output nope");
    EXPECT("err usage: plugin-field <plugin> <key>", "plugin-field echo-output");
    EXPECT("ok display_name=Echo | description=Logs every result. | icon=E8BD", "plugin-info echo-output");
    EXPECT("ok display_name= | description= | icon=", "plugin-info echo-engine");  // none given: empty
    EXPECT("err no loaded plugin named nope", "plugin-info nope");
    EXPECT("ok", "debug-log-has [echo-output][Settings][App]");
    EXPECT("ok", "debug-log-has setting repeat = 3");
    EXPECT("ok echo-output running", "output echo-output on");
    EXPECT("ok", "result final hello from the app");
    EXPECT("ok", "debug-log-has hi there: got");
    EXPECT("ok", "result final set-field mood happy");  // the plugin sets its own field (Host::set_field)
    std::string mood;
    for (int i = 0; i < 40 && (mood = send("plugin-setting echo-output mood")) != "ok mood=happy"; ++i) Sleep(50);
    TEST_ASSERT_EQUAL_STRING("ok mood=happy", mood.c_str());
    EXPECT("ok", "debug-log-has on_change mood = happy");
    // The folder/file dialogs run on their own single-threaded COM thread; the main thread must stay out of that mode,
    // or a lost audio device can't be reopened (test_listening_and_lost_device). Never shown: no dialog waits for a
    // human.
    std::string dialog = send("dialog-check");
    TEST_ASSERT_TRUE_MESSAGE(std::regex_match(dialog, std::regex("ok dialog=made thread=sta main=(mta|none)")),
                             dialog.c_str());
    std::string log = app_test::run_log();
    size_t lines = 0;
    for (size_t at = 0; (at = log.find("hi there: got \"hello from the app\"", at)) != std::string::npos; ++at) ++lines;
    TEST_ASSERT_EQUAL_MESSAGE(3, lines, "repeat=3 gives 3 lines");
    EXPECT_LOG("on_change repeat = 1");  // the plugin got its defaults at start
    EXPECT("ok settings=visible", "settings show");
    for (const char* theme : {"dark", "light"}) {
        EXPECT("ok", std::string("theme ") + theme);
        EXPECT("ok", "screenshot settings " + tmp(std::string("app-plugin-page-") + theme + ".png"));
    }
    EXPECT("ok", "theme system");
    EXPECT("ok settings=hidden", "settings hide");
    EXPECT("err the settings window is hidden", "screenshot settings " + tmp("app-hidden.png"));
}

static void test_log_levels() {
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

// #79: Home shows the "input" page's fields on the kit, and follows them whoever changes them.
static void test_home_page() {
    start_app("home");
    EXPECT(
        "ok R-TP0 is off: accent | What it's for \u203a Use R-TP0 for: dropdown | What to listen to \u203a Sound: "
        "dropdown | "
        "More \u203a Listening: link | "
        "More \u203a Speech model: link | More \u203a Shortcuts: link",
        "page home");
    EXPECT("ok listen=true", "plugin-setting input listen true");  // as the shortcut or the tray would
    EXPECT("ok Listening: accent", "page home");
    EXPECT("ok listen=false", "plugin-setting input listen false");
    EXPECT("ok R-TP0 is off: accent", "page home");
    EXPECT("ok page=listening", "settings-page speech detection");  // its old name still opens it
    // Speech model: a card per model, with what it costs; picking one sets the "input" page's model.
    // Home's Sound shows devices by their Windows name, not "WASAPI: Microphone: <name>" (greta)
    std::string field = send("plugin-field input source");
    TEST_ASSERT_TRUE_MESSAGE(field.find(" | labels=Sound on this PC (what you hear)") != std::string::npos,
                             field.c_str());
    TEST_ASSERT_TRUE_MESSAGE(field.substr(field.find(" | labels=")).find("WASAPI") == std::string::npos, field.c_str());
    EXPECT("ok intro: The model turns speech into text", "page speech model");  // greta, D8
    EXPECT_HAS("| Model \u203a Test model: radio badge", "page speech model");  // Recommended after the name (D10)
    EXPECT("ok page=speech model", "settings-page speech model");
    EXPECT("ok scrolled=model", "scroll model");  // IPC scroll: a group's heading
    EXPECT("err no row", "scroll nothing like it");
}

// #79: a warning shows on Home until it's fixed or closed; an older one comes back; its button fixes it.
static void test_home_warning() {
    start_app("home-warning");
    EXPECT("ok none", "warning");
    EXPECT("ok R-TP0 is off", "page home");
    EXPECT("ok model |", "warning set model|The speech model didn't load|Pick another model.|Try again");
    EXPECT("ok shortcut:listen |", "warning set shortcut:listen|Ctrl+Alt+L is taken|Another program.|Change shortcut");
    EXPECT("ok info: Ctrl+Alt+L is taken \u00b7 Another program.: Change shortcut close | R-TP0 is off", "page home");
    EXPECT("ok model |", "warning close");  // closed: the older one is back
    EXPECT("ok none", "warning clear model");
    EXPECT("ok R-TP0 is off", "page home");
    EXPECT("ok shortcut:listen |", "warning set shortcut:listen|Ctrl+Alt+L is taken|Another program.|Change shortcut");
    EXPECT("ok shortcut:listen |", "warning click");  // Change shortcut: to the Shortcuts page
    EXPECT("ok page=shortcuts", "settings-page");
    EXPECT("ok none", "warning clear shortcut:listen");
    // greta's messages: the technical reason folded away under Details
    EXPECT("ok listen |",
           "warning set listen|There's no speech model yet|R-TP0 needs one.|Open Speech model|"
           "No model file was found.");
    EXPECT_HAS("ok info: There's no speech model yet \u00b7 R-TP0 needs one.: Open Speech model close details |",
               "page home");
    // Ben: the bar comes first on the keyboard, before Start: its button, Details, its ✕
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=home", "settings-page home");
    EXPECT("ok", "settings-key tab");
    EXPECT("ok focus=Open Speech model", "settings-focus");
    EXPECT("ok", "settings-key tab");
    EXPECT("ok focus=Details", "settings-focus");
    EXPECT("ok", "settings-key tab");
    EXPECT("ok focus=Close: There's no speech model yet", "settings-focus");
    EXPECT("ok listen |", "warning details");
    EXPECT_HAS(
        "ok info: There's no speech model yet \u00b7 R-TP0 needs one.: Open Speech model close details: No model "
        "file was found. |",
        "page home");
    EXPECT("ok none", "warning clear listen");
    EXPECT("ok model |", "warning set model|The speech model didn't start|Pick a smaller one.|Open Speech model");
    EXPECT("err no such button on Home's warning bar", "warning details");  // no details: no fold
    EXPECT("ok none", "warning clear model");
}

static void test_shortcuts_page() {
    start_app("shortcuts");
    EXPECT("ok debug=Ctrl+Alt+U", "plugin-setting shortcuts debug");
    EXPECT("ok debug=Ctrl+Alt+F11", "plugin-setting shortcuts debug alt+ctrl+f11");
    EXPECT("err debug needs Ctrl, Alt or Win", "plugin-setting shortcuts debug U");
    EXPECT("ok clear=", "plugin-setting shortcuts clear ");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=shortcuts", "settings-page shortcuts");
    EXPECT("ok", "screenshot settings " + tmp("app-shortcuts.png"));
    // #79: key chips with Change: Esc keeps the shortcut, Backspace clears it. One page line, listening first (D14,
    // D15)
    EXPECT(
        "ok intro: These keys work everywhere, also inside games | Start or stop listening: keys button | Open or "
        "close Settings: keys button | Show or hide subtitles on screen: keys button | Clear the subtitles: keys "
        "button",
        "page shortcuts");
    if (send("plugin-setting transcriber shortcut").rfind("ok", 0) == 0)  // a plugin's shortcut is listed too (N6)
        EXPECT_HAS("| Save to a file \u203a Start or stop saving: keys button", "page shortcuts");
    EXPECT("ok capturing button=Cancel", "keys shortcuts debug");
    EXPECT("ok", "settings-key esc");
    EXPECT("ok debug=Ctrl+Alt+F11", "plugin-setting shortcuts debug");
    EXPECT("ok capturing button=Cancel", "keys shortcuts debug");
    EXPECT("ok", "settings-key back");
    EXPECT("ok debug=", "plugin-setting shortcuts debug");
    EXPECT("err no shortcut nope", "keys shortcuts nope");
    EXPECT("ok settings=hidden", "settings hide");
    EXPECT("ok subtitle", "shortcut subtitle");
    EXPECT("ok on-screen built-in off", "outputs");
    EXPECT("ok subtitle", "shortcut subtitle");
    EXPECT("ok on-screen built-in running", "outputs");
    EXPECT("ok clear", "shortcut clear");
    EXPECT("err no shortcut nope", "shortcut nope");
}

static void test_advanced_and_about() {
    start_app("advanced");
    EXPECT("ok advanced=off", "advanced listening");  // technical settings wait behind the page's checkbox
    EXPECT("ok advanced=on", "advanced listening on");
    EXPECT("ok advanced=off", "advanced listening off");
    EXPECT("err input has no advanced settings", "advanced input");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=about and help", "settings-page about and help");
    EXPECT("ok", "screenshot settings " + tmp("app-about.png"));
    EXPECT("ok page=listening", "settings-page listening");
    EXPECT("ok", "screenshot settings " + tmp("app-listening-basic.png"));
    EXPECT("ok advanced=on", "advanced listening on");
    EXPECT("ok advanced=on", "advanced listening bottom");  // scrolled to the end
    EXPECT("ok", "screenshot settings " + tmp("app-listening-advanced.png"));
}

// The Run value under a key of HKCU, or "" if there's none.
static std::wstring run_value(const wchar_t* key) {
    wchar_t buf[1024];
    DWORD size = sizeof buf;
    return RegGetValueW(HKEY_CURRENT_USER, key, L"R-TP0", RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS
               ? std::wstring(buf)
               : std::wstring();
}

// About and help (issue #79): its rows, where its links lead (opening nothing), Start with Windows in a test key
// (never Windows' own Run key), and Copy details' text: nothing that can name the user.
static void test_about_page() {
    const wchar_t* real_run = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    const wchar_t* test_run = L"Software\\R-TP0\\test\\Run";
    std::wstring real_before = run_value(real_run);
    RegDeleteKeyValueW(HKEY_CURRENT_USER, test_run, L"R-TP0");
    start_app("about");
    EXPECT("ok R-TP0 " RTY_VERSION
           ": button | Help › Set up again: button | Help › Something doesn't work: button button | Help › Open log "
           "folder: link | Help › Guide: link | Privacy › Everything runs on this PC: | Starting › Start with Windows: "
           "toggle | Licenses › Third-party software: link",
           "about");
    EXPECT("ok https://github.com/cag0x/R-TP0/releases", "about link whats-new");
    EXPECT("err no link report", "about link report");  // Report a problem opens its window now
    EXPECT("ok https://github.com/cag0x/R-TP0#first-start", "about link guide");
    EXPECT_HAS("THIRD_PARTY_NOTICES.txt", "about link notices");
    EXPECT_HAS("\\R-TP0", "about link log-folder");
    EXPECT("err no link nope", "about link nope");

    EXPECT("ok autostart=off", "about autostart");
    EXPECT("ok autostart=on", "about autostart on");
    std::wstring value = run_value(test_run);
    TEST_ASSERT_TRUE_MESSAGE(value.size() > 2 && value.front() == L'"' && value.back() == L'"',
                             "the Run value is the exe's quoted path, as the installer writes it");
    TEST_ASSERT_TRUE_MESSAGE(value.find(L"r-tp0.exe") != std::wstring::npos, "it starts this exe");
    EXPECT("ok autostart=off", "about autostart off");
    TEST_ASSERT_TRUE_MESSAGE(run_value(test_run).empty(), "off removes the value");
    TEST_ASSERT_TRUE_MESSAGE(run_value(real_run) == real_before, "tests never touch Windows' Run key");

    EXPECT("ok visible=0", "firstrun");
    EXPECT("ok", "about run-setup");  // Set up again opens the first run at Welcome
    EXPECT_HAS("ok visible=1 step=1/6", "firstrun");
    EXPECT("ok visible=0", "firstrun skip");

    // Report a problem's URL: the bug form filled in by field id, percent-encoded, Copy details' text as Details.
    std::string url = send("report url \"It stopped & came back\"");
    EXPECT_HAS(
        "ok https://github.com/cag0x/R-TP0/issues/new?template=bug.yml&title=It%20stopped%20%26%20came%20back"
        "&version=" RTY_VERSION "&what=It%20stopped%20%26%20came%20back&details=R-TP0%20" RTY_VERSION,
        "report url \"It stopped & came back\"");
    TEST_ASSERT_TRUE_MESSAGE(url.find("%3A%5C") == std::string::npos, "no Windows path in the report");
    TEST_ASSERT_TRUE_MESSAGE(url.find("input.source") == std::string::npos, "no device in the report");
    TEST_ASSERT_TRUE_MESSAGE(url.size() < 6200, "under the length cap");

    // The Report a problem window: Continue and Copy the report wait for text; the details fold; it opens nothing in
    // a test.
    EXPECT("ok visible=0", "report");
    EXPECT(
        "ok visible=1 continue=off | info: Your report goes to GitHub, where anyone can read it. It never includes "
        "what was said, your files or your devices' names. Posting needs a free GitHub account. No account? Press "
        "Copy the report and give it to someone who has one.: | What went wrong?: area | What's sent with it: "
        "expander | : button button accent",
        "report show");
    EXPECT("err nothing to copy yet", "report copy");
    // Opened: exactly the text that goes into Details, read-only, under its one-line summary (greta).
    EXPECT_HAS("| What's sent with it: expander |   : area |", "report expand on");
    EXPECT_HAS("ok visible=1 continue=on", "report type \"The subtitle froze\"");
    EXPECT_HAS("ok https://github.com/cag0x/R-TP0/issues/new?template=bug.yml&title=The%20subtitle%20froze",
               "report url");
    // Copy the report, for those without a GitHub account (Ada): a line under the buttons says so, until the text
    // changes. What it copies is test_report's.
    const std::string copied = "| Copied. Anyone with a GitHub account can post it for you, a friend for example.";
    EXPECT_HAS(copied, "report copy");
    TEST_ASSERT_TRUE_MESSAGE(send("report type \"The subtitle froze twice\"").find(copied) == std::string::npos,
                             "a change takes the line away");
    // Too long for the link: the line says to copy it and paste it on GitHub; copied, it says that's done.
    std::string lots;
    for (int i = 0; i < 1100; ++i) lots += "\xC3\xBC ";  // ü: 9 bytes in the URL with its space
    EXPECT_HAS(
        "| Your report is too long for GitHub to receive all at once: only the beginning arrives. Press Copy the "
        "report, then on GitHub replace the text under \"What happened\" with it.:",
        "report type \"" + lots + "\"");
    EXPECT_HAS(
        "| Copied, all of it. Now press Continue on GitHub and replace the text under \"What happened\" with it.:",
        "report copy");
    EXPECT("ok", "screenshot report " + tmp("app-report-copied.png"));
    EXPECT("ok", "screenshot report " + tmp("app-report.png"));
    EXPECT("ok visible=0", "report close");
    EXPECT("ok", "tray menu report");  // the tray's entry opens it too
    EXPECT_HAS("ok visible=1 continue=off", "report");
    EXPECT("ok visible=0", "report close");

    std::string details = send("about details");
    for (std::string want : {"ok R-TP0 " RTY_VERSION " | ", "Windows", "Graphics card: ", "Plugins:",
                             "echo-output output 1.0", "bad-abi.dll REJECTED", "Settings:", "style.font_size="})
        TEST_ASSERT_TRUE_MESSAGE(details.find(want) != std::string::npos, want.c_str());
    for (std::string never : {rty::narrow(app_test::g_settings), std::string("input.source"), std::string(":\\")})
        TEST_ASSERT_TRUE_MESSAGE(details.find(never) == std::string::npos, ("details hold " + never).c_str());

    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=about and help", "settings-page about and help");
    EXPECT("ok", "screenshot settings " + tmp("app-about.png"));
}

// The Plugins page (issue #79): a row per plugin leading to its settings, plugins that didn't load in plain words,
// the themes plugins bring (not the user's own), and outputs switched as on Where subtitles go.
static void test_plugins_page() {
    std::wstring plugin_themes = app_test::build_dir() + L"\\test-plugins\\echo-output\\themes";
    std::error_code ec;
    std::filesystem::create_directories(plugin_themes, ec);
    app_test::write_file(plugin_themes + L"\\Sunset.ini", "[theme]\nname=Sunset\ndark=false\n");
    std::wstring dir = app_test::build_dir() + L"\\tmp\\app-plugins-page";
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir + L"\\themes", ec);
    app_test::write_file(dir + L"\\themes\\Ocean.ini", "[theme]\nname=Ocean\ndark=true\n");
    start_app("plugins-page", true);
    std::filesystem::remove_all(plugin_themes, ec);  // read at start: the build's plugins folder stays as it was

    EXPECT(
        "ok intro: Plugins add what R-TP0 can do: speech models, places to send subtitles, speech detectors, noise "
        "filters, and themes | ",
        "plugins-page");
    EXPECT_HAS("| Echo: toggle link |", "plugins-page");       // an output: its plain name, on/off, its page
    EXPECT_HAS("| echo-engine: text link |", "plugins-page");  // the engine in use
    EXPECT_HAS("| Level: text link |", "plugins-page");        // a detector: "Can't be used yet" until #66
    EXPECT_HAS("| Sunset: text link |", "plugins-page");       // a plugin's theme
    std::string rows = send("plugins-page");
    TEST_ASSERT_TRUE_MESSAGE(rows.find("Ocean") == std::string::npos, "the user's own themes aren't plugins");
    TEST_ASSERT_TRUE_MESSAGE(rows.find("Details") == std::string::npos, "file names wait behind advanced");

    EXPECT("ok 5 plugins couldn't start | ", "plugins-page info");  // several: a count, then a line each
    EXPECT_HAS("| \u2022 bad-abi.dll: made for another version of R-TP0. Look for a newer version.",
               "plugins-page info");
    EXPECT_HAS("| \u2022 bad-magic.dll: not an R-TP0 plugin.", "plugins-page info");
    EXPECT_HAS("| \u2022 not-a-dll.dll: couldn't load. Turn on Show advanced settings at the bottom of this page",
               "plugins-page info");

    EXPECT("ok echo output", "plugins-page link echo-output");
    EXPECT("ok speech model", "plugins-page link echo-engine");
    EXPECT("ok level detector", "plugins-page link level-detector");
    EXPECT("ok subtitles", "plugins-page link theme:Sunset");
    EXPECT_HAS("test-plugins", "plugins-page link folder");
    EXPECT("err no link for nope", "plugins-page link nope");

    EXPECT("ok", "plugins-page toggle echo-output on");
    EXPECT_HAS("echo-output 1.0 running", "outputs");  // the same router as Where subtitles go
    EXPECT("ok", "plugins-page toggle echo-output off");
    EXPECT_HAS("echo-output 1.0 off", "outputs");
    EXPECT("err no toggle for echo-engine", "plugins-page toggle echo-engine on");

    EXPECT("ok", "plugins-page advanced on");
    EXPECT_HAS("Details › echo-output 1.0:", "plugins-page");
    EXPECT_HAS("Details › bad-abi.dll:", "plugins-page");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=plugins", "settings-page plugins");
    EXPECT("ok", "screenshot settings " + tmp("app-plugins.png"));
}

static void test_moving_the_subtitle() {
    start_app("place");
    EXPECT("ok settings=hidden", "settings hide");
    std::smatch m;
    std::string place = send("subtitle");
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(place, m, std::regex(R"(x=(-?\d+) y=(-?\d+) width=(\d+))")),
                             place.c_str());
    int x = std::atoi(m[1].str().c_str()), y = std::atoi(m[2].str().c_str()), w = std::atoi(m[3].str().c_str());
    auto hit = [](int hx, int hy) { return "subtitle hit " + std::to_string(hx) + " " + std::to_string(hy); };
    EXPECT("ok through", hit(x + w / 2, y + 10));  // locked: a click goes to the window below
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok through", hit(x + w / 2, y + 10));  // the settings window alone doesn't unlock it
    EXPECT_HAS("editing=1", "subtitle move");      // the Subtitles page's Move, the tray's "Move subtitles"
    EXPECT_HAS("keys=1", "subtitle");              // it holds Esc and Enter while moving...
    EXPECT("ok move", hit(x + w / 2, y + 10));
    EXPECT("ok left", hit(x + 2, y + 10));
    EXPECT("ok right", hit(x + w - 2, y + 10));
    EXPECT("ok", "screenshot subtitle " + tmp("app-move-mode.png"));
    EXPECT("ok", "screenshot movebar " + tmp("app-move-bar.png"));
    EXPECT("err width under 200", "subtitle place 100 100 50");
    EXPECT_HAS("x=120 y=140 width=640", "subtitle place 120 140 640");
    EXPECT_HAS("x=" + std::to_string(x) + " y=" + std::to_string(y) + " ", "subtitle key esc");  // Esc: back...
    EXPECT_HAS("editing=0", "subtitle");  // ...where move mode began, and out of it
    EXPECT_HAS("keys=0", "subtitle");     // ...and lets them go
    EXPECT("err the movebar window is hidden", "screenshot movebar " + tmp("app-move-bar.png"));
    EXPECT("ok", "tray menu move");
    EXPECT_HAS("editing=1", "subtitle");
    EXPECT_HAS("x=120 y=140 width=640", "subtitle place 120 140 640");
    EXPECT_HAS("editing=0", "subtitle key enter");  // Enter: Done, the new place kept
    EXPECT_HAS("x=120 y=140 width=640", "subtitle");
    EXPECT_HAS("editing=1", "subtitle move");
    EXPECT_HAS("x=" + std::to_string(x) + " y=" + std::to_string(y) + " ", "subtitle reset");  // the first place...
    EXPECT_HAS("x=120 y=140 width=640", "subtitle cancel");  // ...undone by Esc, like any move
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(10000));
    start_app("place", true);
    EXPECT("ok x=120 y=140 width=640", "subtitle");  // kept
}

// The buttons on the subtitle (#54): the subtitle never takes the focus and lets clicks through; resting on it
// 500 ms ghosts Move, Settings and the eye; only a press and a release on a button shown in full click it; the eye
// is the tray's "Subtitles on screen", and its spot stays while they're hidden; move mode untouched for 30 s
// cancels.
static void test_subtitle_buttons() {
    start_app("buttons");
    EXPECT("ok settings=hidden", "settings hide");
    EXPECT("ok", "text Hello there");
    std::smatch m;
    std::string place = send("subtitle");
    TEST_ASSERT_TRUE_MESSAGE(
        std::regex_search(place, m, std::regex(R"(x=(-?\d+) y=(-?\d+) width=(\d+).* box=(\d+)-(\d+))")), place.c_str());
    // The button sits at the box's corner (the box hugs the text, #54 S5); the window's edge stays the resize edge.
    int x = std::atoi(m[1].str().c_str()), y = std::atoi(m[2].str().c_str()), w = std::atoi(m[3].str().c_str());
    int box_right = std::atoi(m[5].str().c_str());
    TEST_ASSERT_TRUE_MESSAGE(box_right > 0 && box_right <= w, place.c_str());
    auto at = [](int px, int py) { return std::to_string(px) + " " + std::to_string(py); };
    // The row sits right of the box, top-aligned, 8 px away (greta): Move's middle.
    std::string middle = at(x + w / 2, y + 16), move = at(x + box_right + 8 + 16, y + 16);
    EXPECT_HAS("through=1 noactivate=1", "subtitle");  // a click neither activates it nor stops at it
    EXPECT("ok through", "subtitle hit " + middle);
    TEST_ASSERT_TRUE_MESSAGE(send("subtitle under " + middle).rfind("ok rty-", 0) != 0,
                             "a click over the subtitle reaches the window below");
    EXPECT_HAS("buttons=hidden hot=- side=right", "subtitle hover");
    EXPECT("ok through", "subtitle hit " + move);  // not before 500 ms: a click there still goes to the game
    EXPECT("ok ignored", "subtitle press move");
    wait_subtitle("buttons=shown hot=-");
    EXPECT("ok", "screenshot buttons " + tmp("buttons-ghost.png"));
    EXPECT("ok ignored", "subtitle click move");  // a ghost: nothing
    EXPECT_HAS("editing=0", "subtitle");
    EXPECT("ok Move or resize the subtitles", "subtitle tip move");
    EXPECT("ok Open settings", "subtitle tip settings");
    EXPECT("ok Hide subtitles", "subtitle tip eye");
    EXPECT_HAS("hot=move", "subtitle hover move");
    Sleep(300);  // Move fades to full in 100 ms
    EXPECT("ok move", "subtitle hit " + move);
    EXPECT("ok", "screenshot buttons " + tmp("buttons-move-full.png"));
    EXPECT("ok", "screenshot inplace " + tmp("buttons-short-in-place.png"));
    EXPECT("ok pressed", "subtitle press move");
    EXPECT("ok ignored", "subtitle release settings");  // a drag off the button: nothing
    EXPECT_HAS("editing=0", "subtitle");
    EXPECT("ok clicked", "subtitle click move");
    EXPECT_HAS("editing=1 highlight=1 buttons=hidden", "subtitle");  // move mode; the buttons give way
    EXPECT_HAS("through=0", "subtitle");                             // now the box takes the mouse
    EXPECT("ok rty-subtitle", "subtitle under " + middle);
    EXPECT_HAS("x=120 y=140", "subtitle place 120 140 640");
    EXPECT_HAS("editing=0", "subtitle idle");                                            // untouched 30 s: cancelled...
    EXPECT_HAS("x=" + std::to_string(x) + " y=" + std::to_string(y) + " ", "subtitle");  // ...and back
    EXPECT_LOG("move mode untouched for 30 s");
    EXPECT("ok", "subtitle hover settings");
    wait_subtitle("buttons=shown hot=settings");
    Sleep(300);
    EXPECT("ok clicked", "subtitle click settings");
    EXPECT_HAS("settings=visible", "state");
    EXPECT("ok settings=hidden", "settings hide");

    // The eye hides them, as the tray does; the first time ever, the pill says where they went.
    EXPECT("ok", "pill clear");
    EXPECT_HAS("hot=eye", "subtitle hover eye");
    Sleep(300);
    EXPECT("ok clicked", "subtitle click eye");
    EXPECT_HAS("visible=0", "state");
    EXPECT_HAS("| Subtitles on screen |", "tray menu");
    EXPECT(
        "ok kind=info text=Subtitles hidden. Bring them back with the eye in this corner or the R-TP0 tray icon. "
        "shown=1",
        "pill");
    EXPECT_HAS("buttons=hidden", "subtitle leave");
    EXPECT("ok through", "subtitle hit " + move);  // hidden: everything goes through...
    EXPECT("ok", "subtitle hover eye");            // ...but resting on the eye's spot shows it
    wait_subtitle("buttons=shown hot=eye");
    Sleep(300);
    EXPECT("ok", "screenshot buttons " + tmp("buttons-hidden-eye.png"));
    EXPECT("ok", "screenshot inplace " + tmp("buttons-hidden-in-place.png"));
    EXPECT("ok Show subtitles", "subtitle tip eye");
    EXPECT("ok clicked", "subtitle click eye");
    EXPECT_HAS("visible=1", "state");
    EXPECT_HAS("| [x] Subtitles on screen |", "tray menu");
    EXPECT("ok", "subtitle leave");
    EXPECT("ok", "pill clear");
    EXPECT("ok", "tray menu subtitle");  // hidden again, from the tray: no second pill
    EXPECT_HAS("visible=0", "state");
    EXPECT("ok none", "pill");
    EXPECT("ok", "tray menu subtitle");

    // A long line; then at the screen's right edge the row goes left of the box.
    EXPECT("ok", "text The quick brown fox jumps over the lazy dog, and then it runs far away again, past the river.");
    EXPECT("ok", "subtitle hover");
    wait_subtitle("buttons=shown hot=- side=right");
    EXPECT("ok", "screenshot inplace " + tmp("buttons-long-in-place.png"));
    int screen = 2 * x + w;  // default_place(): 60 % of the screen's width, centered
    EXPECT_HAS("width=640", "subtitle place " + std::to_string(screen - 640) + " 200 640");
    EXPECT_HAS("side=left", "subtitle");
    EXPECT("ok", "screenshot inplace " + tmp("buttons-left-in-place.png"));
    EXPECT("ok", "subtitle leave");
    EXPECT("err no button close", "subtitle click close");
}

// A drag snaps the subtitle's center and edges to the anchor lines and holds it there for SNAP_REACH (10 px); Alt
// (free) doesn't snap. A place on a line is saved against the line and comes back from it.
static void test_sticky_anchors() {
    start_app("anchors");
    EXPECT("ok settings=visible", "settings show");
    std::smatch m;
    std::string place = send("subtitle");
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(place, m, std::regex(R"(width=(\d+))")), place.c_str());
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN), w = std::atoi(m[1].str().c_str());
    int cx = (int)std::lround(sw * 0.5) - w / 2, top = (int)std::lround(sh * 0.4);  // centered, top on the 2/5 line
    auto drag = [](int x, int y, const char* extra = "") {
        return "subtitle drag " + std::to_string(x) + " " + std::to_string(y) + extra;
    };
    auto at = [](int x, int y) { return "ok x=" + std::to_string(x) + " y=" + std::to_string(y) + " "; };
    EXPECT(at(cx, top), drag(cx + 4, top - 3));  // pulled onto the center and the 2/5 line
    EXPECT_HAS("anchor_x=0.5000:center anchor_y=0.4000:start", "subtitle");
    EXPECT("ok", "screenshot anchors " + tmp("app-anchors.png"));
    EXPECT(at(cx, top), drag(cx + 6, top));  // sticky: a small pull stays (8 px reach at 100 %)
    // A slow pull, 1 px at a time, as the mouse sends it: it stays, then lets go past the reach (0.1.0 trapped it:
    // each step started from the snapped place, so it never got further than one step from the line).
    std::string last;
    for (int dx = 1; dx <= 30; ++dx) last = send(drag(cx + dx, top));
    TEST_ASSERT_EQUAL_STRING_MESSAGE(at(cx + 30, top).c_str(), last.substr(0, at(cx + 30, top).size()).c_str(),
                                     last.c_str());
    EXPECT(at(cx + 40, top), drag(cx + 40, top));  // a deliberate one leaves
    EXPECT_HAS("anchor_x=free", "subtitle");
    EXPECT(at(cx + 4, top), drag(cx + 4, top, " free"));  // Alt: no snapping
    EXPECT(at(cx, top), drag(cx + 4, top));
    EXPECT("ok", "subtitle drop");
    EXPECT("err the anchors window is hidden", "screenshot anchors " + tmp("app-anchors.png"));
    EXPECT("ok", "quit");
    TEST_ASSERT_EQUAL(0, app_test::wait_exit(10000));
    std::wstring ini = app_test::g_settings + L"\\settings.ini";
    std::string text = app_test::read_file(ini);
    TEST_ASSERT_TRUE_MESSAGE(std::regex_search(text, std::regex("\nanchor_x=0.500000 -" + std::to_string(w / 2))),
                             "settings.ini has the anchor");
    // A saved x that disagrees (another resolution) gives way to the line.
    app_test::write_file(ini, std::regex_replace(text, std::regex("\nx=[^\r\n]*"), "\nx=7"));
    start_app("anchors", true);
    EXPECT(at(cx, top), "subtitle");
}

// Settings outlive the app, in settings.ini and each plugin's own folder.
static void test_settings_are_kept() {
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

// The settings window's pixels as they are on screen: read from the window, not drawn again as `screenshot` does.
static std::vector<COLORREF> window_pixels(HWND wnd, int& w, int& h) {
    RECT rc;
    GetClientRect(wnd, &rc);
    w = rc.right, h = rc.bottom;
    BITMAPINFO bi{};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    HDC from = GetDC(wnd), dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(dc, bmp);
    BitBlt(dc, 0, 0, w, h, from, 0, 0, SRCCOPY);
    GdiFlush();
    std::vector<COLORREF> out((COLORREF*)bits, (COLORREF*)bits + (size_t)w * (size_t)h);
    SelectObject(dc, old);
    DeleteObject(bmp);
    DeleteDC(dc);
    ReleaseDC(wnd, from);
    return out;
}

// Waits until the app has painted what's pending. WM_NULL is answered between two messages, so never halfway a paint.
static void finish_painting(HWND wnd) {
    for (int i = 0; i < 2; ++i) {
        SendMessageW(wnd, WM_NULL, 0, 0);
        RedrawWindow(wnd, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
    }
    SendMessageW(wnd, WM_NULL, 0, 0);
}

// After what's pending is painted, painting everything again changes no pixel: nothing stale is left on screen.
static std::string stale_pixels(HWND wnd) {
    int w = 0, h = 0;
    finish_painting(wnd);
    auto shown = window_pixels(wnd, w, h);
    RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    finish_painting(wnd);
    auto fresh = window_pixels(wnd, w, h);
    if (shown.size() != fresh.size()) return "the window changed size";
    RECT box = {w, h, 0, 0};
    int n = 0;
    for (int i = 0; i < (int)shown.size(); ++i)
        if ((shown[(size_t)i] ^ fresh[(size_t)i]) & 0xffffff) {
            ++n;
            box = {std::min<LONG>(box.left, i % w), std::min<LONG>(box.top, i / w),
                   std::max<LONG>(box.right, i % w + 1), std::max<LONG>(box.bottom, i / w + 1)};
        }
    if (!n) return "";
    return std::to_string(n) + " stale pixels in " + std::to_string(box.left) + "," + std::to_string(box.top) + " - " +
           std::to_string(box.right) + "," + std::to_string(box.bottom);
}

// What the window showed while a command changed it, read as fast as it goes: the frames that are neither the old
// picture nor the finished new one, the share of changing pixels that were neither at worst, and how long it took.
struct Change {
    int frames = 0, between = 0;
    double worst = 0, ms = 0;
};
static Change watch_change(HWND wnd, const std::function<void()>& act) {
    finish_painting(wnd);
    int w = 0, h = 0;
    std::vector<std::vector<COLORREF>> shown{window_pixels(wnd, w, h)};
    std::vector<double> at{0};
    LARGE_INTEGER hz, now, start;
    QueryPerformanceFrequency(&hz);
    QueryPerformanceCounter(&start);
    auto ms = [&] {
        return QueryPerformanceCounter(&now), (double)(now.QuadPart - start.QuadPart) * 1000 / (double)hz.QuadPart;
    };
    Change out;
    std::thread user(act);
    for (double changed = 0; ms() < 1500 && (shown.size() == 1 || ms() - changed < 150);) {
        auto px = window_pixels(wnd, w, h);
        ++out.frames;
        if (px == shown.back()) continue;
        changed = ms();
        at.push_back(changed);
        shown.push_back(std::move(px));
    }
    user.join();
    finish_painting(wnd);
    auto last = window_pixels(wnd, w, h);
    const auto& first = shown.front();
    size_t change = 0;
    for (size_t i = 0; i < last.size(); ++i) change += first[i] != last[i];
    for (size_t k = 1; k < shown.size(); ++k) {
        if (shown[k] == last) {
            out.ms = at[k] - at[1];
            break;
        }
        ++out.between;
        size_t neither = 0;
        for (size_t i = 0; i < last.size(); ++i) neither += shown[k][i] != first[i] && shown[k][i] != last[i];
        out.worst = std::max(out.worst,
                             100.0 * (double)neither /
                                 (double)std::max(change, last.size() / 100));  // a small change: of 1 % of the window
        out.ms = at[k] - at[1];
    }
    return out;
}

static Change watch_change(HWND wnd, const std::string& command) {
    return watch_change(wnd, [&] { send(command); });
}

// A change on screen goes from the old picture to the finished one: never a blank or half-drawn page in between.
static void test_pages_change_without_flicker() {
    start_app("flicker");
    EXPECT("ok settings=visible", "settings show");
    HWND wnd = app_window(L"rty-settings");
    TEST_ASSERT_NOT_NULL(wnd);
    SetWindowPos(wnd, nullptr, 0, 0, 1000, 700, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    EXPECT("ok", "settings-key down");  // focus rings show from here on: the sliders get their keys directly
    std::string bad, split;
    for (const char* theme : {"dark", "light"}) {
        EXPECT("ok", std::string("theme ") + theme);
        EXPECT("ok page=home", "settings-page home");
        // The menu's pages, one under another (its header is taller) and out of it again, and the samples. The menu,
        // the Back arrow, the title and its path change with the page, in the same picture.
        for (const std::string step :
             {"settings-page subtitles", "subtitle-style classic", "subtitle-style theme", "scroll bottom",
              "settings-page home", "settings-page echo output", "settings-page listening", "settings-page echo output",
              "settings-page back", "settings-page echo output", "settings-page up", "settings-page speech model",
              "settings-page home", "settings-page home"}) {
            Change c = watch_change(wnd, step);
            if (step.rfind("settings-page", 0) == 0 && c.between)
                split += "\n" + std::string(theme) + ", " + step + ": " + std::to_string(c.between) + " pictures early";
            char line[160];
            snprintf(line, sizeof line, "\n%s, %s: %.0f%% half-drawn, in %d pictures", theme, step.c_str(), c.worst,
                     c.between);
            if (c.worst > 15) bad += line;  // before one commit per page: 30 to 130 %; now up to 7 %, the title
        }
        // A slider moves and its value changes beside it, as one picture, and nothing stays of the old knob. On
        // Subtitles the samples follow too; a plugin's slider repaints by itself.
        for (const char* name : {"subtitles", "echo output"}) {
            EXPECT("ok", std::string("settings-page ") + name);
            HWND page = nullptr;
            while ((page = FindWindowExW(wnd, page, L"rty-page", nullptr)) && !IsWindowVisible(page)) {}
            HWND slider = FindWindowExW(page, nullptr, L"msctls_trackbar32", nullptr);
            TEST_ASSERT_NOT_NULL(slider);
            for (WPARAM key : {VK_RIGHT, VK_RIGHT, VK_LEFT, VK_LEFT}) {
                const LRESULT was = SendMessageW(slider, TBM_GETPOS, 0, 0);
                Change c = watch_change(wnd, [&] { SendMessageW(slider, WM_KEYDOWN, key, 0); });
                TEST_ASSERT_TRUE(SendMessageW(slider, TBM_GETPOS, 0, 0) != was);
                std::string wrong = stale_pixels(wnd);
                if (c.worst > 15) wrong += " " + std::to_string(c.worst) + " % half-drawn";
                if (!wrong.empty()) bad += std::string("\n") + theme + ", a slider on " + name + ": " + wrong;
            }
        }
        // Through the menu by keyboard: its row keeps the focus ring when the page changes with it.
        EXPECT("ok page=home", "settings-page home");
        for (const char* key : {"down", "down", "up"}) {
            EXPECT("ok", std::string("settings-key ") + key);
            const std::string stale = stale_pixels(wnd);
            if (!stale.empty()) bad += std::string("\n") + theme + ", menu key " + key + ": " + stale;
        }
    }
    bad += split;
    TEST_ASSERT_TRUE_MESSAGE(bad.empty(), bad.c_str());
}

// The drop-down Mood on echo output's page, its list and its window; its setting starts at calm.
struct Mood {
    HWND wnd = nullptr, box = nullptr, list = nullptr;
};
static Mood mood_dropdown() {
    Mood m;
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=echo output", "settings-page echo output");
    m.wnd = app_window(L"rty-settings");
    HWND page = nullptr;
    while ((page = FindWindowExW(m.wnd, page, L"rty-page", nullptr)) && !IsWindowVisible(page)) {}
    m.box = FindWindowExW(page, nullptr, L"ComboBox", nullptr);
    COMBOBOXINFO info{sizeof info};
    if (GetComboBoxInfo(m.box, &info)) m.list = info.hwndList;
    TEST_ASSERT_NOT_NULL(m.list);
    return m;
}
static bool soon(const std::function<bool()>& done) {  // posted keys go through the app's message loop
    for (ULONGLONG t = GetTickCount64(); GetTickCount64() - t < 2000; Sleep(5))
        if (done()) return true;
    return done();
}

// In an open list the keys only move the highlight; how it closes decides. Closed, they pick as ever.
static void test_dropdown_keys() {
    start_app("dropdown-keys");
    Mood m = mood_dropdown();
    auto open = [&] { return SendMessageW(m.box, CB_GETDROPPEDSTATE, 0, 0) != 0; };
    auto at = [&](int item) { return (int)SendMessageW(m.list, LB_GETCURSEL, 0, 0) == item; };
    auto key = [&](UINT vk) { PostMessageW(m.box, WM_KEYDOWN, vk, 1); };
    const LPARAM outside = MAKELPARAM(-300, -300);
    auto over = [&](int item) {
        RECT r{};  // the app's memory isn't ours: the rows are all as high as the first
        GetClientRect(m.list, &r);
        const int row = (int)SendMessageW(m.list, LB_GETITEMHEIGHT, 0, 0);
        return MAKELPARAM(r.right / 2, row * item + row / 2);
    };
    auto click = [&](LPARAM where) {
        SendMessageW(m.list, WM_LBUTTONDOWN, MK_LBUTTON, where);
        SendMessageW(m.list, WM_LBUTTONUP, 0, where);
    };
    const struct {
        const char *how, *mood;
        std::function<void()> close;
    } ways[] = {
        {"Enter", "happy", [&] { key(VK_RETURN); }},
        {"F4", "happy", [&] { key(VK_F4); }},
        {"Esc", "calm", [&] { key(VK_ESCAPE); }},
        {"Tab", "happy", [&] { key(VK_TAB); }},  // as Windows' own: what the keys moved to stays
        {"a click elsewhere", "happy", [&] { click(outside); }},
        {"a click on Grumpy", "grumpy", [&] { click(over(2)); }},
        {"a click on Calm", "calm", [&] { click(over(0)); }},
    };
    for (const char* theme : {"dark", "light"}) {
        EXPECT("ok", std::string("theme ") + theme);
        for (auto& way : ways) {
            EXPECT("ok mood=calm", "plugin-setting echo-output mood calm");
            SendMessageW(m.box, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(5, 5));  // opens it, with the keyboard in it
            SendMessageW(m.box, WM_LBUTTONUP, 0, MAKELPARAM(5, 5));
            TEST_ASSERT_TRUE_MESSAGE(open() && at(0), way.how);
            key(VK_DOWN);
            TEST_ASSERT_TRUE_MESSAGE(soon([&] { return at(1); }), way.how);
            SendMessageW(m.box, WM_NULL, 0, 0);
            TEST_ASSERT_TRUE_MESSAGE(open(), way.how);
            // The ring around the item the keys are on can be told from its fill, in both themes.
            int w = 0, h = 0;
            finish_painting(m.list);
            auto px = window_pixels(m.list, w, h);
            const int dpi = (int)GetDpiForWindow(m.list), row = (int)SendMessageW(m.list, LB_GETITEMHEIGHT, 0, 0);
            auto green = [&](int y) { return (int)(px[(size_t)(y * w + w / 2)] >> 8 & 0xff); };
            TEST_ASSERT_GREATER_THAN_MESSAGE(100, std::abs(green(row + 3 * dpi / 96) - green(row + 6 * dpi / 96)),
                                             way.how);
            EXPECT("ok mood=calm", "plugin-setting echo-output mood");
            EXPECT_HAS("picked=Calm", "dropdown mood");
            way.close();
            TEST_ASSERT_TRUE_MESSAGE(soon([&] { return !open(); }), way.how);
            const std::string want = std::string("ok mood=") + way.mood;
            TEST_ASSERT_TRUE_MESSAGE(soon([&] { return send("plugin-setting echo-output mood").rfind(want, 0) == 0; }),
                                     way.how);
            TEST_ASSERT_TRUE_MESSAGE(at(want == "ok mood=calm" ? 0 : want == "ok mood=happy" ? 1 : 2), way.how);
        }
    }
    EXPECT("ok mood=calm", "plugin-setting echo-output mood calm");
    SendMessageW(m.box, CB_SHOWDROPDOWN, TRUE, 0);
    for (auto [vk, item] : {std::pair<UINT, int>{VK_END, 2}, {VK_HOME, 0}, {VK_NEXT, 2}, {VK_PRIOR, 0}}) {
        key(vk);
        TEST_ASSERT_TRUE(soon([&, item = item] { return at(item); }));
    }
    PostMessageW(m.box, WM_CHAR, 'g', 1);
    TEST_ASSERT_TRUE(soon([&] { return at(2); }) && open());
    EXPECT("ok mood=calm", "plugin-setting echo-output mood");
    key(VK_ESCAPE);
    TEST_ASSERT_TRUE(soon([&] { return !open() && at(0); }));
    // Pages set their choices again whenever something changes, such as listening on Home: the highlight stays.
    SendMessageW(m.box, CB_SHOWDROPDOWN, TRUE, 0);
    key(VK_DOWN);
    TEST_ASSERT_TRUE(soon([&] { return at(1); }));
    SendMessageW(m.box, CB_SETCURSEL, 0, 0);
    TEST_ASSERT_TRUE_MESSAGE(at(1), "the same choice set again");
    key(VK_RETURN);
    TEST_ASSERT_TRUE(soon([] { return send("plugin-setting echo-output mood").rfind("ok mood=happy", 0) == 0; }));
    EXPECT("ok mood=calm", "plugin-setting echo-output mood calm");
    // The mouse over an item, then a click elsewhere: nothing was picked.
    SendMessageW(m.box, CB_SHOWDROPDOWN, TRUE, 0);
    SendMessageW(m.list, WM_MOUSEMOVE, 0, over(2));
    TEST_ASSERT_TRUE(at(2));
    click(outside);
    TEST_ASSERT_TRUE(!open() && at(0));
    EXPECT("ok mood=calm", "plugin-setting echo-output mood");
    key(VK_DOWN);  // closed: picks at once
    TEST_ASSERT_TRUE(soon([] { return send("plugin-setting echo-output mood").rfind("ok mood=happy", 0) == 0; }));
}

// A list opening under the mouse starts at the picked item; the highlight follows the mouse once it moves.
static void test_dropdown_under_a_resting_mouse() {
    start_app("dropdown-mouse");
    Mood m = mood_dropdown();
    auto at = [&] { return (int)SendMessageW(m.list, LB_GETCURSEL, 0, 0); };
    POINT mouse;
    TEST_ASSERT_TRUE(GetCursorPos(&mouse));
    SendMessageW(m.box, CB_SHOWDROPDOWN, TRUE, 0);
    RECT list, wnd;
    GetWindowRect(m.list, &list);
    GetWindowRect(m.wnd, &wnd);
    SendMessageW(m.box, CB_SHOWDROPDOWN, FALSE, 0);
    // The window goes where its list comes under the mouse, on the last item: the mouse stays where the user has it.
    SetWindowPos(m.wnd, nullptr, wnd.left + mouse.x - (list.left + list.right) / 2,
                 wnd.top + mouse.y - (list.bottom - (list.bottom - list.top) / 6), 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    SendMessageW(m.box, CB_SHOWDROPDOWN, TRUE, 0);
    GetWindowRect(m.list, &list);
    POINT now;
    GetCursorPos(&now);
    if (!PtInRect(&list, mouse) || now.x != mouse.x || now.y != mouse.y) TEST_IGNORE_MESSAGE("the mouse isn't on it");
    POINT in = mouse;
    ScreenToClient(m.list, &in);
    SendMessageW(m.list, WM_MOUSEMOVE, 0, MAKELPARAM(in.x, in.y));  // as Windows sends when a window comes under it
    TEST_ASSERT_EQUAL(0, at());
    PostMessageW(m.box, WM_KEYDOWN, VK_DOWN, 1);
    TEST_ASSERT_TRUE(soon([&] { return at() == 1; }));
    SendMessageW(m.list, WM_MOUSEMOVE, 0, MAKELPARAM(in.x, in.y));
    TEST_ASSERT_EQUAL(1, at());
    SendMessageW(m.list, WM_MOUSEMOVE, 0, MAKELPARAM(in.x + 1, in.y));
    TEST_ASSERT_TRUE(at() != 1);
    SendMessageW(m.box, CB_SHOWDROPDOWN, FALSE, 0);
}

// Back disables itself on the first page: the keyboard goes to the menu, not nowhere.
static void test_back_keeps_the_keyboard() {
    start_app("back-focus");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=subtitles", "settings-page subtitles");
    HWND back = nullptr, wnd = app_window(L"rty-settings");
    while ((back = FindWindowExW(wnd, back, L"Button", L"Back")) && !IsWindowEnabled(back)) {}
    TEST_ASSERT_NOT_NULL(back);
    // Pressed and released in one go: in between, any window on the desktop could take the mouse and cancel it.
    SendMessageW(back, BM_CLICK, 0, 0);
    EXPECT("ok page=home", "settings-page");
    TEST_ASSERT_FALSE(IsWindowEnabled(back));
    EXPECT("ok focus=Navigation", "settings-focus");
}

// A drop-down's list is there at once: with Windows' slide its outline shows first, and opening takes about 170 ms.
static void test_dropdown_opens_at_once() {
    start_app("dropdown-opens");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=subtitles", "settings-page subtitles");
    HWND page = nullptr, wnd = app_window(L"rty-settings");
    while ((page = FindWindowExW(wnd, page, L"rty-page", nullptr)) && !IsWindowVisible(page)) {}
    HWND box = FindWindowExW(page, nullptr, L"ComboBox", nullptr);
    TEST_ASSERT_NOT_NULL(box);
    COMBOBOXINFO info{sizeof info};
    TEST_ASSERT_TRUE(GetComboBoxInfo(box, &info));
    int slow = 0;  // every time, also again in the same place; a busy PC may slow one
    ULONGLONG slowest = 0;
    for (int i = 0; i < 30; ++i) {
        ULONGLONG t = GetTickCount64();
        SendMessageW(box, CB_SHOWDROPDOWN, TRUE, 0);
        const ULONGLONG took = GetTickCount64() - t;
        slowest = std::max(slowest, took);
        slow += took >= 100;
        TEST_ASSERT_TRUE(IsWindowVisible(info.hwndList));
        SendMessageW(box, CB_SHOWDROPDOWN, FALSE, 0);
        TEST_ASSERT_FALSE(IsWindowVisible(info.hwndList));
    }
    BOOL animated = FALSE;
    SystemParametersInfoW(SPI_GETCOMBOBOXANIMATION, 0, &animated, 0);
    std::printf("  %d of 30 slow, the slowest %d ms, Windows' slide is %s\n", slow, (int)slowest,
                animated ? "on" : "off");
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(1, slow, "openings of 100 ms or more");
}

// Opening, scrolling, resizing a page and showing its advanced settings repaint all of it, in both themes.
static void test_pages_repaint() {
    start_app("repaint");
    EXPECT("ok settings=visible", "settings show");
    HWND wnd = app_window(L"rty-settings");
    TEST_ASSERT_NOT_NULL(wnd);
    auto size = [&](int w, int h) {
        SetWindowPos(wnd, nullptr, 0, 0, w, h, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    };
    std::string stale;
    auto check = [&](const std::string& what) {
        std::string s = stale_pixels(wnd);
        if (!s.empty()) stale += "\n" + what + ": " + s;
    };
    const std::string list = send("settings-page list").substr(3);
    for (const char* theme : {"dark", "light"}) {
        EXPECT("ok", std::string("theme ") + theme);
        for (size_t at = 0; at < list.size();) {
            size_t bar = std::min(list.find(" | ", at), list.size());
            const std::string page = list.substr(at, bar - at), name = std::string(theme) + ", " + page;
            at = bar + 3;
            size(1000, 700);
            EXPECT("ok", "settings-page " + page);
            check(name + " opened");
            send("scroll bottom");  // an error on a page that isn't built on the page kit
            check(name + " scrolled");
            size(1300, 600);
            check(name + " resized");
        }
        for (const char* on : {"on", "off"}) {
            EXPECT("ok page=subtitles", "settings-page subtitles");
            EXPECT("ok advanced=", std::string("advanced subtitles ") + on);
            check(std::string(theme) + ", advanced settings " + on);
        }
    }
    TEST_ASSERT_TRUE_MESSAGE(stale.empty(), stale.c_str());
}

// The other windows built on the same pages: the first start, and Report a problem with its text box's hint.
static void test_other_windows_repaint() {
    std::wstring models = app_test::build_dir() + L"\\tmp\\app-repaint-models";  // a model on disk: no download
    std::filesystem::create_directories(models);
    app_test::write_file(models + L"\\echo-tiny.bin", "");
    start_app("repaint-others", false, L"test-plugins", L"--debug --models-dir \"" + models + L"\"");
    for (const char* theme : {"dark", "light"}) {
        EXPECT("ok", std::string("theme ") + theme);
        EXPECT("ok visible=1 step=1/6", "firstrun show");
        HWND first = app_window(L"rty-first-run");
        TEST_ASSERT_NOT_NULL(first);
        TEST_ASSERT_EQUAL_STRING("", stale_pixels(first).c_str());
        Change c = watch_change(first, "firstrun next");
        TEST_ASSERT_TRUE_MESSAGE(c.worst <= 15, ("half-drawn: " + std::to_string(c.worst) + " %").c_str());
        EXPECT("ok visible=1 step=2/6", "firstrun");
        TEST_ASSERT_EQUAL_STRING_MESSAGE("", stale_pixels(first).c_str(), "the setup cards");
        EXPECT("ok", "screenshot firstrun " + tmp(std::string("repaint-firstrun-") + theme + ".png"));
        EXPECT("ok visible=1", "report show");
        HWND report = app_window(L"rty-report");
        TEST_ASSERT_NOT_NULL(report);
        HWND page = FindWindowExW(report, nullptr, L"rty-page", nullptr);
        HWND text = FindWindowExW(page, nullptr, L"Edit", nullptr);
        TEST_ASSERT_NOT_NULL(text);
        SendMessageW(text, WM_KILLFOCUS, 0, 0);  // no blinking caret between the two pictures
        TEST_ASSERT_EQUAL_STRING_MESSAGE("", stale_pixels(report).c_str(), "the report");
        EXPECT("ok visible=0", "report close");
    }
}

// Picking the page that's already open repaints nothing: a mark drawn over its pixels stays.
static void test_picking_the_open_page_repaints_nothing() {
    start_app("same-page");
    EXPECT("ok settings=visible", "settings show");
    HWND wnd = app_window(L"rty-settings");
    TEST_ASSERT_NOT_NULL(wnd);
    for (const char* page : {"listening", "echo output"}) {  // in the navigation, and under another page
        EXPECT("ok", std::string("settings-page ") + page);
        EXPECT("ok", "scroll bottom");  // and it stays scrolled
        finish_painting(wnd);
        RECT rc;
        GetClientRect(wnd, &rc);
        HDC dc = GetDCEx(wnd, nullptr, DCX_CACHE);  // over the children too
        HBRUSH mark = CreateSolidBrush(RGB(255, 0, 255));
        for (int y = 0; y < rc.bottom; y += 8) {
            RECT line = {0, y, rc.right, y + 1};
            FillRect(dc, &line, mark);
        }
        GdiFlush();
        DeleteObject(mark);
        ReleaseDC(wnd, dc);
        int w = 0, h = 0;
        auto marked = window_pixels(wnd, w, h);
        TEST_ASSERT_EQUAL_HEX32(0xff00ff, marked[(size_t)(w * 8 * (h / 16) + w / 2)] & 0xffffff);
        for (int i = 0; i < 3; ++i) EXPECT(std::string("ok page=") + page, std::string("settings-page ") + page);
        finish_painting(wnd);
        TEST_ASSERT_TRUE_MESSAGE(window_pixels(wnd, w, h) == marked, page);
    }
}

/// The contrast of two pixels of window_pixels() (blue in the low byte; WCAG 2): 1 (the same) to 21.
static double contrast(COLORREF a, COLORREF b) {
    auto light = [](COLORREF c) {
        auto part = [](int v) { return v <= 10 ? v / 255.0 / 12.92 : std::pow((v / 255.0 + 0.055) / 1.055, 2.4); };
        return 0.2126 * part(c >> 16 & 255) + 0.7152 * part(c >> 8 & 255) + 0.0722 * part(c & 255);
    };
    double x = light(a), y = light(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}

// The search box's hint can be read in both themes, with and without the keyboard in it, and after typing.
static void test_hint_contrast() {
    start_app("hint");
    EXPECT("ok settings=visible", "settings show");
    HWND field = FindWindowExW(app_window(L"rty-settings"), nullptr, L"rty-find-field", nullptr);
    HWND edit = FindWindowExW(field, nullptr, L"Edit", nullptr);
    TEST_ASSERT_NOT_NULL(edit);
    std::string bad;
    for (const char* theme : {"dark", "light"}) {
        EXPECT("ok", std::string("theme ") + theme);
        auto check = [&](const std::string& state) {
            finish_painting(edit);
            SendMessageW(edit, WM_NULL, 0, 0);
            int w = 0, h = 0;
            auto px = window_pixels(edit, w, h);
            const COLORREF field_color = px.back();  // the bottom right corner: no text there
            GUITHREADINFO gui{sizeof gui};           // the caret's columns don't count: it inverts the field
            GetGUIThreadInfo(GetWindowThreadProcessId(edit, nullptr), &gui);
            const RECT caret = gui.hwndCaret == edit ? gui.rcCaret : RECT{};
            double best = 1;
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    if (x < caret.left || x >= caret.right)
                        best = std::max(best, contrast(px[(size_t)(y * w + x)], field_color));
            std::printf("  %s, %s: %.1f\n", theme, state.c_str(), best);
            if (best < 4.5) bad += std::string("\n") + theme + ", " + state + ": " + std::to_string(best);
        };
        check("at rest");
        SendMessageW(edit, WM_SETFOCUS, 0, 0);
        check("with the keyboard");
        for (UINT down : {WM_LBUTTONDOWN, WM_LBUTTONDBLCLK}) {
            SendMessageW(edit, down, MK_LBUTTON, MAKELPARAM(30, 8));
            SendMessageW(edit, WM_LBUTTONUP, 0, MAKELPARAM(30, 8));
            check(down == WM_LBUTTONDOWN ? "clicked" : "double-clicked");
        }
        SendMessageW(edit, WM_CHAR, 'x', 0);
        SendMessageW(edit, WM_CHAR, VK_BACK, 0);
        check("typed and deleted");
        SendMessageW(edit, WM_KILLFOCUS, 0, 0);
        check("left");
    }
    TEST_ASSERT_TRUE_MESSAGE(bad.empty(), bad.c_str());
}

// The mouse wheel over a page's control scrolls the page: it never changes a setting (a closed drop-down and a slider
// take the wheel themselves).
static void test_wheel_changes_no_setting() {
    start_app("wheel");
    EXPECT("ok settings=visible", "settings show");
    HWND wnd = app_window(L"rty-settings");
    TEST_ASSERT_NOT_NULL(wnd);
    SetWindowPos(wnd, nullptr, 0, 0, 1000, 480, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);  // the page has to scroll
    EXPECT("ok page=echo output", "settings-page echo output");
    auto settings = [] {
        std::string all;
        for (const char* key : {"prefix", "mood", "pause_ms", "repeat"})
            all += send(std::string("plugin-setting echo-output ") + key) + "\n";
        return all;
    };
    EXPECT("ok repeat=4", "plugin-setting echo-output repeat 4");  // off its end, so it could go either way
    const std::string before = settings();
    std::vector<HWND> controls;
    EnumChildWindows(
        wnd,
        [](HWND w, LPARAM out) {
            wchar_t cls[32] = L"", above[32] = L"";
            GetClassNameW(w, cls, 32);
            GetClassNameW(GetParent(w), above, 32);
            bool takes = !_wcsicmp(cls, L"ComboBox") || !_wcsicmp(cls, L"Edit") || !_wcsicmp(cls, L"msctls_trackbar32");
            if (takes && IsWindowVisible(w) && !wcscmp(above, L"rty-page")) ((std::vector<HWND>*)out)->push_back(w);
            return TRUE;
        },
        (LPARAM)&controls);
    TEST_ASSERT_EQUAL_MESSAGE(4, controls.size(), "the text box, two drop-downs and the slider");
    auto top = [](HWND w) {
        RECT r;
        GetWindowRect(w, &r);
        return r.top;
    };
    for (HWND w : controls) {
        EXPECT("ok", "scroll top");
        wchar_t cls[32] = L"";
        GetClassNameW(w, cls, 32);
        const std::string over = rty::narrow(cls);
        const LONG at = top(w);
        SendMessageW(w, WM_MOUSEWHEEL, MAKEWPARAM(0, -WHEEL_DELTA), 0);  // each way: one would undo the other
        TEST_ASSERT_EQUAL_STRING_MESSAGE(before.c_str(), settings().c_str(), over.c_str());
        TEST_ASSERT_TRUE_MESSAGE(top(w) < at, ("the page didn't scroll over " + over).c_str());
        SendMessageW(w, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0);
        TEST_ASSERT_EQUAL_STRING_MESSAGE(before.c_str(), settings().c_str(), over.c_str());
        TEST_ASSERT_EQUAL(at, top(w));
    }
}

// The title's path (design/nav): the parent page is muted, not blue and underlined as the links under it.
static void test_title_path() {
    start_app("path");
    EXPECT("ok settings=visible", "settings show");
    HWND wnd = app_window(L"rty-settings");
    TEST_ASSERT_NOT_NULL(wnd);
    struct Look {
        const char* theme;
        COLORREF muted, accent;  // as the pixels are: 0xRRGGBB
    };
    for (Look look : {Look{"dark", 0xc5c5c5, 0x60cdff}, Look{"light", 0x5d5d5d, 0x005fb8}}) {
        EXPECT("ok", std::string("theme ") + look.theme);
        EXPECT("ok page=echo output", "settings-page echo output");
        EXPECT("ok", std::string("screenshot settings ") + tmp(std::string("app-path-") + look.theme + ".png"));
        auto has = [&](const wchar_t* link, COLORREF color) {
            HWND button = FindWindowExW(wnd, nullptr, L"BUTTON", link);
            TEST_ASSERT_NOT_NULL(button);
            finish_painting(wnd);
            int w = 0, h = 0;
            auto pixels = window_pixels(button, w, h);
            return std::count_if(pixels.begin(), pixels.end(), [&](COLORREF p) { return (p & 0xffffff) == color; }) > 0;
        };
        TEST_ASSERT_TRUE_MESSAGE(has(L"Subtitles", look.muted), look.theme);
        TEST_ASSERT_FALSE_MESSAGE(has(L"Subtitles", look.accent), look.theme);
        TEST_ASSERT_TRUE_MESSAGE(has(L"See all plugins", look.accent), look.theme);
    }
}

RTY_APP_TESTS(RUN_TEST(test_starts_with_plugins); RUN_TEST(test_settings_window); RUN_TEST(test_navigation);
              RUN_TEST(test_compat_win10); RUN_TEST(test_message_pill); RUN_TEST(test_tray); RUN_TEST(test_lang);
              RUN_TEST(test_place_migrates); RUN_TEST(test_ipc_token); RUN_TEST(test_second_copy_on_its_own_port);
              RUN_TEST(test_capture_loopback); RUN_TEST(test_devices_by_driver);
              RUN_TEST(test_listening_and_lost_device); RUN_TEST(test_stop_while_transcribing);
              RUN_TEST(test_quit_while_loading); RUN_TEST(test_outputs_get_results);
              RUN_TEST(test_texts_without_folder); RUN_TEST(test_results_over_ipc); RUN_TEST(test_subtitle_style);
              RUN_TEST(test_themes); RUN_TEST(test_style_presets); RUN_TEST(test_subtitle_borders);
              RUN_TEST(test_subtitles_page); RUN_TEST(test_find_a_setting); RUN_TEST(test_color_picker);
              RUN_TEST(test_theme_follows_windows); RUN_TEST(test_plugin_settings_page); RUN_TEST(test_log_levels);
              RUN_TEST(test_home_page); RUN_TEST(test_home_warning); RUN_TEST(test_shortcuts_page);
              RUN_TEST(test_advanced_and_about); RUN_TEST(test_about_page); RUN_TEST(test_plugins_page);
              RUN_TEST(test_moving_the_subtitle); RUN_TEST(test_subtitle_buttons); RUN_TEST(test_sticky_anchors);
              RUN_TEST(test_settings_are_kept); RUN_TEST(test_dropdown_opens_at_once); RUN_TEST(test_dropdown_keys);
              RUN_TEST(test_dropdown_under_a_resting_mouse); RUN_TEST(test_back_keeps_the_keyboard);
              RUN_TEST(test_pages_repaint); RUN_TEST(test_other_windows_repaint); RUN_TEST(test_hint_contrast);
              RUN_TEST(test_wheel_changes_no_setting); RUN_TEST(test_title_path);
              RUN_TEST(test_picking_the_open_page_repaints_nothing); RUN_TEST(test_pages_change_without_flicker);)
