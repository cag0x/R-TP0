// What the windows paint: no stale pixels, no flicker, nothing painted for nothing.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <functional>
#include <thread>
#include <vector>
#include <windows.h>
#include <commctrl.h>
#include "app_test.h"
#include "window.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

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
// It ends 150 ms after the last change, or after the command if nothing changed.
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
    std::atomic<bool> acted{false};
    std::thread user([&] { act(), acted = true; });
    bool seen = false;
    for (double changed = 0; ms() < 1500 && (!seen || ms() - changed < 150);) {
        if (!seen && acted) seen = true, changed = ms();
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
RTY_APP_TEST(test_pages_change_without_flicker) {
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

// Opening, scrolling, resizing a page and showing its advanced settings repaint all of it, in both themes.
RTY_APP_TEST(test_pages_repaint) {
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
RTY_APP_TEST(test_other_windows_repaint) {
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
RTY_APP_TEST(test_picking_the_open_page_repaints_nothing) {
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

// A link row's focus ring goes around the whole row, not a small box around its arrow (UI audit, finding 6): the row's
// left edge, far from the arrow, changes when the keyboard comes to it.
RTY_APP_TEST(test_link_row_focus_ring) {
    start_app("link-ring");
    EXPECT("ok settings=visible", "settings show");
    EXPECT("ok page=listening", "settings-page listening");
    HWND wnd = app_window(L"rty-settings");
    std::string focus;
    // The reply goes on with ` | in_view=<0|1>` (#244): compare its start.
    auto on_link = [&] { return focus.rfind("ok focus=Speech model |", 0) == 0; };
    for (int i = 0; i < 60 && (focus = send("settings-focus"), !on_link()); ++i) EXPECT("ok", "settings-key tab");
    TEST_ASSERT_TRUE_MESSAGE(on_link(), focus.c_str());
    GUITHREADINFO info{sizeof info};
    TEST_ASSERT_TRUE(GetGUIThreadInfo(GetWindowThreadProcessId(wnd, nullptr), &info));
    RECT link;
    GetWindowRect(info.hwndFocus, &link);
    MapWindowPoints(nullptr, wnd, (POINT*)&link, 2);
    auto row_line = [&] {  // the pixels left of the arrow, across its middle
        finish_painting(wnd);
        int w = 0, h = 0;
        std::vector<COLORREF> px = window_pixels(wnd, w, h);
        int y = (link.top + link.bottom) / 2;
        return std::vector<COLORREF>(px.begin() + (size_t)y * (size_t)w,
                                     px.begin() + (size_t)y * (size_t)w + link.left);
    };
    std::vector<COLORREF> focused = row_line();
    EXPECT("ok", "settings-key tab");  // the keyboard moves on
    focus = send("settings-focus");
    TEST_ASSERT_FALSE_MESSAGE(on_link(), focus.c_str());
    TEST_ASSERT_TRUE_MESSAGE(row_line() != focused, "the row looks the same with and without the focus");
}

// Saves pixels as a BMP, to look at what a test saw.
static void save_bmp(const std::string& path, const std::vector<COLORREF>& px, int w, int h) {
    BITMAPINFOHEADER bi = {sizeof bi, w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    BITMAPFILEHEADER fh = {0x4d42, (DWORD)(sizeof fh + sizeof bi + px.size() * 4), 0, 0,
                           (DWORD)(sizeof fh + sizeof bi)};
    if (FILE* f = fopen(path.c_str(), "wb")) {
        fwrite(&fh, sizeof fh, 1, f);
        fwrite(&bi, sizeof bi, 1, f);
        fwrite(px.data(), 4, px.size(), f);
        fclose(f);
    }
}

// A fast mouse wheel on Home (#362): every picture shown while it scrolls is the page as drawn at rest at some
// position, never a mix of two.
RTY_APP_TEST(test_fast_scroll_draws_whole_pages) {
    start_app("fast-scroll");
    EXPECT("ok settings=visible", "settings show");
    HWND wnd = app_window(L"rty-settings");
    TEST_ASSERT_NOT_NULL(wnd);
    SetWindowPos(wnd, nullptr, 0, 0, 1000, 480, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    EXPECT("ok page=home", "settings-page home");
    HWND page = nullptr;
    while ((page = FindWindowExW(wnd, page, L"rty-page", nullptr)) && !IsWindowVisible(page)) {}
    TEST_ASSERT_NOT_NULL(page);
    auto wheel = [&](int notches) { PostMessageW(page, WM_MOUSEWHEEL, MAKEWPARAM(0, -notches * WHEEL_DELTA), 0); };
    int w = 0, h = 0;
    std::vector<std::vector<COLORREF>> rest;  // the page at rest, a notch further down each
    EXPECT("ok", "scroll top");
    for (int i = 0; i < 40; ++i) {
        finish_painting(wnd);
        auto px = window_pixels(page, w, h);
        if (!rest.empty() && px == rest.back()) break;  // the end
        rest.push_back(std::move(px));
        wheel(1);
    }
    TEST_ASSERT_TRUE_MESSAGE(rest.size() > 3, "Home doesn't scroll at this size");
    std::string bad;
    for (const int gap_us : {0, 2000, 8000}) {  // all at once, a touchpad, a fast wheel
        EXPECT("ok", "scroll top");
        finish_painting(wnd);
        std::atomic<bool> done{false};
        std::thread user([&] {
            for (int dir : {1, -1})
                for (size_t i = 0; i + 1 < rest.size(); ++i) {
                    wheel(dir);
                    for (auto t = std::chrono::steady_clock::now();
                         std::chrono::steady_clock::now() - t < std::chrono::microseconds(gap_us);) {}
                }
            finish_painting(wnd);
            done = true;
        });
        int frames = 0, wrong = 0;
        std::vector<COLORREF> last;
        while (!done) {
            auto px = window_pixels(page, w, h);
            if (px == last) continue;
            ++frames;
            if (std::find(rest.begin(), rest.end(), px) == rest.end() && !wrong++)
                save_bmp(tmp("fast-scroll-" + std::to_string(gap_us) + ".bmp"), px, w, h);
            last = std::move(px);
        }
        user.join();
        if (wrong)
            bad += "\n" + std::to_string(gap_us) + " us apart: " + std::to_string(wrong) + " of " +
                   std::to_string(frames) + " pictures mixed";
    }
    TEST_ASSERT_TRUE_MESSAGE(bad.empty(), bad.c_str());
}
