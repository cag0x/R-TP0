// The settings window around its pages: the menu, the path, Back, Find a setting, the mouse wheel.
#include <algorithm>
#include <vector>
#include <oleacc.h>
#include "app_test.h"
#include "window.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

// The settings window (issue #77): its navigation, in #54's order; the debug window only with --debug.
RTY_APP_TEST(test_settings_window) {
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
RTY_APP_TEST(test_navigation) {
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

/// Find a setting (issue #79, SPEC section 1a): Ctrl+F, hits from every page, everyday words, no results, Esc twice,
/// and opening a hit: its page, the advanced settings on, its row flashed.
RTY_APP_TEST(test_find_a_setting) {
    start_app("find-a-setting");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok focus=elsewhere", "find focus");
    EXPECT("ok", "settings-key ctrl+f");
    EXPECT("ok focus=box", "find focus");
    EXPECT("ok 0 ", "find m");  // one letter: no list
    // An everyday word first, saying why it was found (#207), then a name.
    EXPECT_HAS(" Subtitles (\"size\") | Size (Subtitles › Text) |", "find size");
    EXPECT("ok 1 Shortcuts (\"hotkey\") | 1 setting · ↑↓ choose · Enter opens · Esc clears",
           "find hotkey");  // not Home's link too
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
    EXPECT_HAS(" Sound (\"mic\" · Home › What to listen to) |", "find mic");
    EXPECT("ok", "settings-key esc");  // Esc clears the box...
    EXPECT("ok focus=box", "find focus");
    EXPECT("ok 0 ", "find");
    EXPECT("ok", "settings-key esc");  // ...a second Esc goes back to the page
    EXPECT("ok focus=elsewhere", "find focus");

    // Up right after typing picks the last hit, as Down picks the first (#206): here the advanced one, which turns the
    // advanced settings on; the old Up picked the first, which doesn't.
    EXPECT("ok", "settings-key ctrl+f");
    EXPECT_HAS("ok 2 Size (Subtitles › Text) | Outline thickness (Subtitles › Spacing · advanced) |", "find text size");
    EXPECT("ok advanced=off", "advanced subtitles off");  // on since `find open 1` above
    EXPECT("ok", "settings-key up");
    EXPECT("ok", "settings-key enter");
    EXPECT("ok page=subtitles", "settings-page");
    EXPECT("ok advanced=on", "advanced subtitles");

    // Words that name none of a setting's own words (the UI audit's suggestion 1).
    EXPECT_HAS("ok 1 See-through (\"transparent\" · Subtitles › Box behind the text) |", "find transparent");
    EXPECT_HAS(" Move or resize the subtitles (\"position\" · Subtitles ›", "find position");
    EXPECT_HAS(" Use R-TP0 for (\"discord\" · Home › What it's for) |", "find discord");
    EXPECT_HAS(" Theme (\"light mode\" · Subtitles) |", "find light mode");
}

// Back disables itself on the first page: the keyboard goes to the menu, not nowhere.
RTY_APP_TEST(test_back_keeps_the_keyboard) {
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

// #244: Tab keeps the focused control in view: the page scrolls to it, also past the part shown at first.
RTY_APP_TEST(test_tab_scrolls_to_the_focus) {
    start_app("tab-scrolls");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=subtitles", "settings-page subtitles");
    EXPECT("ok advanced=on", "advanced subtitles on");  // a long page
    for (int i = 0; i < 50; ++i) {
        EXPECT("ok", "settings-key tab");
        EXPECT_HAS("| in_view=1", "settings-focus");
    }
}

// Enter presses the button the keyboard is on, as Space does: on Back, on the links and on a page's own buttons.
RTY_APP_TEST(test_enter_presses_a_button) {
    start_app("enter-button");
    EXPECT("ok settings=visible", "settings show");
    HWND wnd = app_window(L"rty-settings");
    auto press = [&](const char* name, UINT vk) {
        std::string focus, want = std::string("ok focus=") + name + " | ";
        for (int i = 0; i < 60 && !app_test::starts_with(focus = send("settings-focus"), want); ++i)
            EXPECT("ok", "settings-key tab");
        TEST_ASSERT_TRUE_MESSAGE(app_test::starts_with(focus, want), focus.c_str());
        GUITHREADINFO info{sizeof info};
        TEST_ASSERT_TRUE(GetGUIThreadInfo(GetWindowThreadProcessId(wnd, nullptr), &info));
        PostMessageW(info.hwndFocus, WM_KEYDOWN, vk, 1);
        PostMessageW(info.hwndFocus, WM_KEYUP, vk, (LPARAM)0xC0000001);
    };
    const char* key = "";
    auto becomes = [&](const std::string& command, const std::string& want) {
        std::string got =
            app_test::wait_reply(command, [&](const std::string& g) { return g.rfind(want, 0) == 0; }, 2000);
        if (got.rfind(want, 0) != 0)
            TEST_FAIL_MESSAGE((std::string(key) + ", " + command + ": " + got + ", not " + want).c_str());
    };
    for (UINT vk : {VK_SPACE, VK_RETURN}) {
        key = vk == VK_SPACE ? "Space" : "Enter";
        EXPECT("ok page=subtitles", "settings-page subtitles");
        EXPECT("ok page=echo output", "settings-page echo output");
        press("Back", vk);
        becomes("settings-page", "ok page=subtitles");
        EXPECT("ok page=echo output", "settings-page echo output");
        press("Subtitles", vk);  // the path's link
        becomes("settings-page", "ok page=subtitles");
        EXPECT("ok page=echo output", "settings-page echo output");
        press("See all plugins", vk);
        becomes("settings-page", "ok page=plugins");
        EXPECT("ok page=shortcuts", "settings-page shortcuts");
        press("Change", vk);
        becomes("settings-focus", "ok focus=Ctrl");  // its keys wait for the new shortcut
        EXPECT("ok", "settings-key esc");
    }
    // Reached by a click, not by Tab: Windows hasn't made it the default button then.
    EXPECT("ok listen |", "warning set listen|No model|R-TP0 needs one.|Open Speech model|No file was found.");
    EXPECT("ok page=home", "settings-page home");
    HWND page = nullptr;
    while ((page = FindWindowExW(wnd, page, L"rty-page", nullptr)) && !IsWindowVisible(page)) {}
    HWND details = FindWindowExW(page, nullptr, L"Button", L"Details");
    TEST_ASSERT_NOT_NULL(details);
    SendMessageW(details, BM_CLICK, 0, 0);
    EXPECT_HAS("details: No file was found.", "page home");
    PostMessageW(details, WM_KEYDOWN, VK_RETURN, 1);
    std::string rows = app_test::wait_reply(
        "page home", [](const std::string& r) { return r.find("details: No file") == std::string::npos; }, 2000);
    TEST_ASSERT_TRUE_MESSAGE(rows.find("details: No file") == std::string::npos, rows.c_str());
}

// The mouse wheel over a page's control scrolls the page: it never changes a setting (a closed drop-down and a slider
// take the wheel themselves).
RTY_APP_TEST(test_wheel_changes_no_setting) {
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
RTY_APP_TEST(test_title_path) {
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

// The name a screen reader says for a window, asked from outside the app as a screen reader does (MSAA). MinGW's
// IID_IAccessible links to the wrong bytes (E_NOINTERFACE): __uuidof has the right one.
static std::string spoken_name(HWND wnd) {
    IAccessible* acc = nullptr;
    HRESULT hr = AccessibleObjectFromWindow(wnd, (DWORD)OBJID_CLIENT, __uuidof(IAccessible), (void**)&acc);
    char failed[48];
    snprintf(failed, sizeof failed, "(no object: 0x%08lx)", (unsigned long)hr);
    std::string out = failed;
    if (SUCCEEDED(hr) && acc) {
        VARIANT self;
        self.vt = VT_I4;
        self.lVal = CHILDID_SELF;
        BSTR name = nullptr;
        out = acc->get_accName(self, &name) == S_OK && name ? rty::narrow(name) : "";
        SysFreeString(name);
        acc->Release();
    }
    return out;
}

// The first window of a class among the settings window's, after the one with a text, or just the first one.
static HWND find_control(HWND top, const wchar_t* cls, const wchar_t* after = nullptr) {
    struct Look {
        const wchar_t* cls;
        const wchar_t* after;
        bool seen;
        HWND found;
    } look{cls, after, after == nullptr, nullptr};
    EnumChildWindows(
        top,
        [](HWND w, LPARAM lp) -> BOOL {
            Look& l = *(Look*)lp;
            wchar_t text[128] = L"", name[64] = L"";
            GetWindowTextW(w, text, 128);
            GetClassNameW(w, name, 64);
            if (!l.seen) {
                l.seen = wcscmp(text, l.after) == 0;
                return TRUE;
            }
            if (_wcsicmp(name, l.cls) != 0 || !IsWindowVisible(w)) return TRUE;
            l.found = w;
            return FALSE;
        },
        (LPARAM)&look);
    return look.found;
}

// A screen reader names a row's text box by its label, not by the description under it, and the Find box by what
// it's for (UI audit, finding 1).
RTY_APP_TEST(test_screen_reader_names) {
    start_app("spoken-names");
    CoInitialize(nullptr);  // as screen readers do
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=listening", "settings-page listening");
    HWND wnd = app_window(L"rty-settings");
    HWND level = find_control(wnd, L"Edit", L"Ignore sound quieter than");
    TEST_ASSERT_NOT_NULL(level);
    ASSERT_STR("Ignore sound quieter than", spoken_name(level));
    HWND field = find_control(wnd, L"rty-find-field");
    TEST_ASSERT_NOT_NULL(field);
    HWND find = find_control(field, L"Edit");
    TEST_ASSERT_NOT_NULL(find);
    ASSERT_STR("Find a setting", spoken_name(find));
}
