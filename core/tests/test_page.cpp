// Unit test for the rty::app::Page calls the pages change their controls with: no callback runs, and a drop-down is
// filled again only when its items change. The window is hidden.
#include "rty/app/controls.h"
#include "rty/core/utf8.h"
#include "rty_test.h"

using rty::app::Page;

static HWND parent() {
    static HWND p = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 400, 300, nullptr, nullptr, nullptr, nullptr);
    return p;
}

static void test_dropdown() {
    rty::app::Fonts fonts;
    Page page(GetModuleHandleW(nullptr), parent(), fonts, rty::app::Palette{});
    int picked = 0;
    HWND d = page.add_dropdown(page.row(L"Device", L""), {L"One", L"Two"}, 1, [&](int) { ++picked; });
    TEST_ASSERT_FALSE(page.set_items(d, {L"One", L"Two"}));  // the same: nothing to do
    TEST_ASSERT_EQUAL(1, (int)SendMessageW(d, CB_GETCURSEL, 0, 0));
    TEST_ASSERT_TRUE(page.set_items(d, {L"One", L"Three"}));  // a text changed, not the count
    TEST_ASSERT_TRUE(page.set_items(d, {L"One", L"Three", L"Four"}));
    TEST_ASSERT_EQUAL(3, (int)SendMessageW(d, CB_GETCOUNT, 0, 0));
    page.select(d, 2);
    TEST_ASSERT_EQUAL(2, (int)SendMessageW(d, CB_GETCURSEL, 0, 0));
    page.select(d, -1);
    TEST_ASSERT_EQUAL(-1, (int)SendMessageW(d, CB_GETCURSEL, 0, 0));
    TEST_ASSERT_EQUAL(0, picked);
}

static void test_toggle_slider_text() {
    rty::app::Fonts fonts;
    Page page(GetModuleHandleW(nullptr), parent(), fonts, rty::app::Palette{});
    int flips = 0, moves = 0;
    HWND t = page.add_toggle(page.row(L"On", L""), false, [&](bool) { ++flips; });
    page.set_on(t, true);
    TEST_ASSERT_EQUAL(BST_CHECKED, (int)SendMessageW(t, BM_GETCHECK, 0, 0));
    TEST_ASSERT_EQUAL(0, flips);  // from code: no callback
    page.click(t);                // as the user: the callback runs
    TEST_ASSERT_EQUAL(1, flips);
    HWND s = page.add_slider(
        page.row(L"Size", L""), 0, 100, 10, [](int v) { return std::to_wstring(v) + L" px"; }, [&](int) { ++moves; });
    page.set_value(s, 42);
    TEST_ASSERT_EQUAL(42, (int)SendMessageW(s, TBM_GETPOS, 0, 0));
    TEST_ASSERT_EQUAL(0, moves);
    HWND b = page.add_button(page.row(L"Go", L""), L"Start", [] {});
    page.set_text(b, L"Stop");
    TEST_ASSERT_EQUAL_STRING("Stop", rty::narrow(Page::text_of(b)).c_str());
}

RTY_TESTS(RUN_TEST(test_dropdown); RUN_TEST(test_toggle_slider_text);)
