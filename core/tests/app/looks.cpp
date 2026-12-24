// How it looks: themes, subtitle styles, borders and colors.
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include "app_test.h"
#include "window.h"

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

// Themes (issue #80): built-in Light and Dark, theme files in the settings folder's themes\ (a 3-line one, a bad
// one, one that tries to set the window font), the pick kept across a restart.
RTY_APP_TEST(test_themes) {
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
RTY_APP_TEST(test_style_presets) {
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

RTY_APP_TEST(test_subtitle_style) {
    start_app("style");
    EXPECT("ok", "text héllo wörld, 你好");
    EXPECT_HAS("text=héllo wörld, 你好", "state");  // UTF-8 round-trips
    int h1 = box_height();
    // At the default font: on CI's small screen the box stops at the space below it, too small at font 40
    EXPECT("ok", "text first paragraph\\nsecond paragraph");
    TEST_ASSERT_GREATER_THAN_MESSAGE(h1, box_height(), "a second paragraph grows the box");
    EXPECT("ok", "text héllo wörld, 你好");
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

// Words that may still change are drawn paler until they are settled (issue #16), also when no word changes then.
RTY_APP_TEST(test_provisional_words_are_paler) {
    start_app("provisional");
    auto drawn = [](const std::string& flags) {
        EXPECT("ok", "result clear");
        EXPECT("ok", "result " + flags + " The same words");
        std::string png = tmp("app-provisional.png");
        EXPECT("ok", "screenshot subtitle " + png);
        TEST_ASSERT_TRUE(is_png(png));
        return app_test::read_file(rty::widen(png));
    };
    std::string partial = drawn("partial"), settled = drawn("final");
    TEST_ASSERT_TRUE_MESSAGE(partial != settled, "provisional words look like settled ones");
    TEST_ASSERT_TRUE(settled == drawn("final"));  // the same text gives the same picture
}

// The message about a device that isn't there is no guess: it looks like settled words (issue #16).
RTY_APP_TEST(test_waiting_message_isnt_paler) {
    const std::wstring dir = app_test::build_dir() + L"\\tmp\\app-waiting", models = dir + L"-models";
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    std::filesystem::create_directories(dir);
    std::filesystem::create_directories(models);
    TEST_ASSERT_TRUE(app_test::write_file(models + L"\\echo-tiny.bin", "x"));
    TEST_ASSERT_TRUE(
        app_test::write_file(dir + L"\\settings.ini", "[input]\nsource=Nothing here\nmodel=echo-tiny.bin\n"));
    start_app("waiting", true, L"test-plugins", L"--debug --models-dir \"" + models + L"\"");
    EXPECT("ok listen=true", "plugin-setting input listen true");
    const std::string text = "Waiting for Nothing here...";
    for (int i = 0; i < 100 && send("state").find(text) == std::string::npos; ++i) Sleep(50);
    EXPECT_HAS("text=" + text, "state");
    const std::string png = tmp("app-waiting.png");
    EXPECT("ok", "screenshot subtitle " + png);
    const std::string waiting = app_test::read_file(rty::widen(png));
    EXPECT("ok listen=false", "plugin-setting input listen false");
    // Stopping may still clear the subtitle after the text comes: the same picture within 2 s
    bool same = false;
    for (int i = 0; i < 40 && !same; ++i) {
        if (i) Sleep(50);
        EXPECT("ok", "text " + text);
        EXPECT("ok", "screenshot subtitle " + png);
        same = waiting == app_test::read_file(rty::widen(png));
    }
    TEST_ASSERT_TRUE(is_png(png));
    TEST_ASSERT_TRUE_MESSAGE(same, "the message is drawn paler");
}

// Provisional words get paler the less sure they are (issue #296); final words stay full, however unsure (the user).
RTY_APP_TEST(test_unsure_words_fade) {
    start_app("fade");
    const std::string png = tmp("app-fade.png");
    auto shot = [&](const std::string& result) {
        EXPECT("ok", "result " + result);
        EXPECT("ok", "screenshot subtitle " + png);
        return app_test::read_file(rty::widen(png));
    };
    const std::string sure = shot("partial+sure=1 Maybe this is it"), unsure = shot("partial+sure=0 Maybe this is it");
    TEST_ASSERT_TRUE_MESSAGE(sure != unsure, "unsure provisional words are paler");
    TEST_ASSERT_TRUE_MESSAGE(sure == shot("partial+sure=0.95 Maybe this is it"), "a little less sure: the same shade");
    const std::string final_sure = shot("clear+final+sure=1 It is.");  // one at a time: == doesn't fix the order
    TEST_ASSERT_TRUE_MESSAGE(final_sure == shot("clear+final+sure=0 It is."), "final words stay full");
    EXPECT("err usage: result <partial|final|clear|paragraph|late|restart|sure=<0-1>, joined by +> [text]",
           "result partial+sure=2 x");
    EXPECT("err usage: result <partial|final|clear|paragraph|late|restart|sure=<0-1>, joined by +> [text]",
           "result partial+sure=x x");
}

// Borders around the text and the box: off by default, each with its width and color, over IPC and on the Settings
// page; in move mode the mouse over the subtitle highlights its frame, even with the borders off.
RTY_APP_TEST(test_subtitle_borders) {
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

RTY_APP_TEST(test_color_picker) {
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

// #210: the picker works without a mouse: the focus starts in it, Tab moves on, Esc cancels and Enter is OK.
RTY_APP_TEST(test_keyboard_in_the_color_picker) {
    start_app("picker-keys");
    EXPECT("ok text_color=#FFD700FF", "set text_color #ffd700");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=subtitles", "settings-page subtitles");
    EXPECT("ok picker=text_color", "picker open text_color");
    EXPECT_HAS("h=0 s=100 v=100", "picker type hex #FF0000");
    EXPECT("ok focus=0", "settings-focus");  // the first box, H
    EXPECT("ok", "settings-key tab");
    EXPECT("ok focus=100", "settings-focus");  // S
    for (int i = 0; i < 4; ++i) EXPECT("ok", "settings-key tab");
    EXPECT("ok focus=OK", "settings-focus");  // past V, A and the hex box
    EXPECT("ok", "settings-key esc");
    TEST_ASSERT_EQUAL_STRING("err no picker open", app_test::wait_reply_has("picker state", "err no", 2000).c_str());
    EXPECT("ok text_color=#FFD700FF", "get text_color");  // cancelled: back to where it started
    EXPECT("ok picker=text_color", "picker open text_color");
    EXPECT_HAS("color=#00FF00FF", "picker type hex #00FF00");
    EXPECT("ok", "settings-key enter");
    TEST_ASSERT_EQUAL_STRING("err no picker open", app_test::wait_reply_has("picker state", "err no", 2000).c_str());
    EXPECT("ok text_color=#00FF00FF", "get text_color");  // kept
}

RTY_APP_TEST(test_theme_follows_windows) {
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
RTY_APP_TEST(test_hint_contrast) {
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
