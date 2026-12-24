// The settings pages, one by one.
#include "app_test.h"
#include "window.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

// #149: an output that can't start says so once, and a Folder setting without a folder isn't an empty row.
RTY_APP_TEST(test_texts_without_folder) {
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

// The Subtitles page (#79): the style cards follow the style ("Custom" only after a hand change), the time and count
// drop-downs take their steps (and a value set by hand besides), sliders stop at their ends.
RTY_APP_TEST(test_subtitles_page) {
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
    // Issue #278: "Unsure words stay longer" only with a reading speed, under the advanced settings
    EXPECT("ok advanced=on", "advanced subtitles on");
    TEST_ASSERT_TRUE(send("page subtitles").find("Middle point") == std::string::npos);
    EXPECT("ok linger_ms=-225", "settings-control linger_ms -225");  // "Normal reading (225 words a minute)"
    EXPECT_HAS("Unsure words stay longer › Middle point: slider", "page subtitles");
    EXPECT("ok unsure_middle=40", "settings-control unsure_middle 42");  // in steps of 5
    EXPECT("ok unsure_steepness=0", "settings-control unsure_steepness 0");
    EXPECT("ok linger_ms=3000", "settings-control linger_ms 3000");
    TEST_ASSERT_TRUE(send("page subtitles").find("Middle point") == std::string::npos);
    EXPECT("ok unsure_middle=40", "get unsure_middle");  // kept for when a reading speed is picked again
    EXPECT("ok advanced=off", "advanced subtitles off");
    EXPECT("ok sentences=0", "settings-control sentences 0");  // "As many as fit"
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

RTY_APP_TEST(test_plugin_settings_page) {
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
        "ok type=int | label=Pause | description= | group= | unit= | style=number | depends_on= | primary=1 | "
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
    std::string mood = app_test::wait_reply(
        "plugin-setting echo-output mood", [](const std::string& m) { return m == "ok mood=happy"; }, 2000);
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

// #79: Home shows the "input" page's fields on the kit, and follows them whoever changes them.
// #205: a number box takes its number when it's left, and text that isn't a valid number gives way to the value in use.
RTY_APP_TEST(test_number_box_when_left) {
    start_app("number-box");
    EXPECT("ok page=echo output", "settings-page Echo output");
    EXPECT("ok advanced=on", "advanced echo-output on");
    EXPECT("ok loud=true", "plugin-setting echo-output loud true");  // Volume (1 to 10) shows, nested under Loud
    EXPECT("ok volume=5", "plugin-setting echo-output volume");
    EXPECT("ok volume=8 box=8", "plugin-setting echo-output volume --type 8");
    EXPECT("ok volume=8 box=8", "plugin-setting echo-output volume --type 50");  // too big: the box shows 8 again
    EXPECT("ok volume=8 box=8", "plugin-setting echo-output volume --type 0");   // too small, likewise
    EXPECT("ok", "debug-log-has setting volume = 8");
    EXPECT("err mood has no box to type in", "plugin-setting echo-output mood --type x");  // a drop-down
}

RTY_APP_TEST(test_home_page) {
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
RTY_APP_TEST(test_home_warning) {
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

RTY_APP_TEST(test_shortcuts_page) {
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

    // Two of its own shortcuts on the same keys (issue #202): the warning names the other one, not "another app",
    // and the other keeps its keys
    EXPECT("ok subtitle=Ctrl+Alt+S", "plugin-setting shortcuts subtitle");
    EXPECT("ok listen=Ctrl+Alt+S", "plugin-setting shortcuts listen ctrl+alt+s");
    const char* own =
        "ok shortcut:listen | Ctrl+Alt+S is already the shortcut for Show or hide subtitles on screen | "
        "Pick other keys for Start or stop listening. | Change shortcut";
    TEST_ASSERT_EQUAL_STRING(own,
                             app_test::wait_reply_has("warning", "shortcut:listen", 5000).c_str());  // posted to Home
    EXPECT("ok listen=Ctrl+Alt+L", "plugin-setting shortcuts listen ctrl+alt+l");
    EXPECT("ok none", "warning");
    EXPECT("ok subtitle=", "plugin-setting shortcuts subtitle ");  // freed: listen can take them
    EXPECT("ok listen=Ctrl+Alt+S", "plugin-setting shortcuts listen ctrl+alt+s");
    EXPECT("ok none", "warning");
}

RTY_APP_TEST(test_advanced_and_about) {
    start_app("advanced");
    EXPECT("ok advanced=off", "advanced listening");  // technical settings wait behind the page's checkbox
    EXPECT("ok advanced=on", "advanced listening on");
    EXPECT("ok advanced=off", "advanced listening off");
    EXPECT("err input has no advanced settings", "advanced input");
    EXPECT("ok settings=visible", "settings show");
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
RTY_APP_TEST(test_about_page) {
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

    // Task Manager turned it off (issue #223): Run stays, StartupApproved says 03. It reads as off, and on clears that.
    const wchar_t* test_approved = L"Software\\R-TP0\\test\\StartupApproved\\Run";
    const BYTE off[12] = {3}, on[12] = {2};
    auto approved = [&](const BYTE* state) {
        RegSetKeyValueW(HKEY_CURRENT_USER, test_approved, L"R-TP0", REG_BINARY, state, sizeof off);
    };
    auto approved_gone = [&] {
        return RegGetValueW(HKEY_CURRENT_USER, test_approved, L"R-TP0", RRF_RT_REG_BINARY, nullptr, nullptr, nullptr) ==
               ERROR_FILE_NOT_FOUND;
    };
    EXPECT("ok autostart=on", "about autostart on");
    approved(off);
    EXPECT("ok autostart=off", "about autostart");
    EXPECT("ok autostart=on", "about autostart on");
    TEST_ASSERT_TRUE_MESSAGE(approved_gone(), "on takes Windows' \"off\" away, so Windows starts it again");
    approved(on);
    EXPECT("ok autostart=on", "about autostart");  // 02: Windows' own "on"
    EXPECT("ok autostart=off", "about autostart off");
    TEST_ASSERT_TRUE_MESSAGE(approved_gone(), "off leaves nothing behind");
    TEST_ASSERT_TRUE_MESSAGE(run_value(real_run) == real_before, "tests never touch Windows' Run key");

    EXPECT("ok visible=0", "firstrun");
    EXPECT("ok", "about run-setup");  // Set up again opens the first run at Welcome
    EXPECT_HAS("ok visible=1 step=1/6", "firstrun");
    EXPECT("ok visible=0", "firstrun skip");

    // Report a problem's URL: the bug form filled in by field id, percent-encoded, Copy details' text as Details.
    std::string url = send("report url \"It stopped & came back\"");
    const char* want =
        "ok https://github.com/cag0x/R-TP0/issues/new?template=bug.yml&title=It%20stopped%20%26%20came"
        "%20back&version=" RTY_VERSION "&what=It%20stopped%20%26%20came%20back&details=R-TP0%20" RTY_VERSION;
    TEST_ASSERT_TRUE_MESSAGE(url.find(want) != std::string::npos, url.c_str());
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
RTY_APP_TEST(test_plugins_page) {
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
