// The settings pages' drop-downs: opening, the keys, the mouse.
#include <algorithm>
#include <functional>
#include "app_test.h"
#include "window.h"

using app_test::send;
using app_test::start_app;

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
RTY_APP_TEST(test_dropdown_keys) {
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
RTY_APP_TEST(test_dropdown_under_a_resting_mouse) {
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

// A drop-down's list is there at once: with Windows' slide its outline shows first, and opening takes about 170 ms.
RTY_APP_TEST(test_dropdown_opens_at_once) {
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
