// Unit test for rty::app::Overlay: its picture, its clicks, and that it never takes the focus. The pictures are empty
// and far off every screen.
#include "rty/app/overlay.h"
#include "rty_test.h"

using rty::app::Overlay;

static const POINT FAR_OFF{-30000, -30000};

static rty::render::Image picture(int width, int height) {
    BITMAPINFO bi{};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    rty::render::Image image;
    image.bitmap = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    image.width = width;
    image.height = height;
    return image;
}
static LONG_PTR style(const Overlay& o) { return GetWindowLongPtrW(o.hwnd(), GWL_EXSTYLE); }

static void test_shows_and_hides() {
    Overlay o;
    TEST_ASSERT_FALSE(o.visible());
    o.hide();                        // nothing there yet
    o.show(picture(4, 4), FAR_OFF);  // not opened: the picture is dropped
    TEST_ASSERT_NULL(o.picture().bitmap);
    o.open({});
    TEST_ASSERT_FALSE(o.visible());
    HWND first = o.hwnd(), front = GetForegroundWindow();
    o.open({});  // it's there already
    TEST_ASSERT_EQUAL_PTR(first, o.hwnd());
    o.show(picture(40, 20), FAR_OFF);
    TEST_ASSERT_TRUE(o.visible());
    TEST_ASSERT_TRUE(GetForegroundWindow() != o.hwnd() || front == o.hwnd());
    RECT r;
    GetWindowRect(o.hwnd(), &r);
    TEST_ASSERT_EQUAL(FAR_OFF.x, r.left);
    TEST_ASSERT_EQUAL(FAR_OFF.y, r.top);
    TEST_ASSERT_EQUAL(40, r.right - r.left);  // the window takes the picture's size
    TEST_ASSERT_EQUAL(20, r.bottom - r.top);
    o.show({}, {0, 0});  // a picture that couldn't be drawn: the last one stays
    TEST_ASSERT_EQUAL(40, o.picture().width);
    TEST_ASSERT_EQUAL(FAR_OFF.x, o.pos().x);
    o.hide();
    TEST_ASSERT_FALSE(o.visible());
    TEST_ASSERT_NOT_NULL(o.picture().bitmap);
}

// Each new picture frees the one before.
static void test_frees_old_pictures() {
    Overlay o;
    o.open({});
    o.show(picture(4, 4), FAR_OFF);
    DWORD before = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (int i = 0; i < 50; ++i) o.show(picture(4, 4), FAR_OFF);
    TEST_ASSERT_LESS_THAN(before + 10, GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS));
}

static void test_click_through() {
    Overlay o;
    o.open({});
    TEST_ASSERT_TRUE(style(o) & WS_EX_TRANSPARENT);
    TEST_ASSERT_TRUE(style(o) & WS_EX_NOACTIVATE);
    TEST_ASSERT_TRUE(style(o) & WS_EX_TOPMOST);
    o.set_through(false);
    TEST_ASSERT_FALSE(style(o) & WS_EX_TRANSPARENT);
    o.set_through(true);
    TEST_ASSERT_TRUE(style(o) & WS_EX_TRANSPARENT);
}

// On top of everything, or just below a window (the anchor lines, under the subtitle). Other programs' windows may lie
// in between, so it looks further down than the next one.
static void test_goes_below_a_window() {
    auto is_below = [](const Overlay& low, const Overlay& high) {
        HWND w = high.hwnd();
        while (w && w != low.hwnd()) w = GetWindow(w, GW_HWNDNEXT);
        return w != nullptr;
    };
    Overlay subtitle, lines;
    subtitle.open({});
    lines.open({});
    subtitle.show(picture(4, 4), FAR_OFF);
    lines.show(picture(4, 4), FAR_OFF);
    TEST_ASSERT_TRUE(is_below(subtitle, lines));
    lines.show(picture(4, 4), FAR_OFF, subtitle.hwnd());
    TEST_ASSERT_TRUE(is_below(lines, subtitle));
    TEST_ASSERT_TRUE(style(lines) & WS_EX_TOPMOST);  // still above the game
}

// A press and a release arrive at the picture's pixels; a press that counts keeps the mouse until the release.
static void test_press_and_release() {
    Overlay o;
    std::string got;
    bool counts = false;
    Overlay::Options options;
    options.name = L"rty-test-overlay";
    options.through = false;
    options.press = [&](int x, int y) {
        got += "press " + std::to_string(x) + "," + std::to_string(y) + " ";
        return counts;
    };
    options.release = [&](int x, int y) { got += "release " + std::to_string(x) + "," + std::to_string(y) + " "; };
    o.open(options);
    TEST_ASSERT_FALSE(style(o) & WS_EX_TRANSPARENT);
    o.show(picture(40, 20), FAR_OFF);
    SendMessageW(o.hwnd(), WM_LBUTTONDOWN, 0, MAKELPARAM(3, 5));
    TEST_ASSERT_NULL(GetCapture());
    SendMessageW(o.hwnd(), WM_LBUTTONUP, 0, MAKELPARAM(3, 5));
    counts = true;
    SendMessageW(o.hwnd(), WM_LBUTTONDOWN, 0, MAKELPARAM(7, 8));
    TEST_ASSERT_EQUAL_PTR(o.hwnd(), GetCapture());
    SendMessageW(o.hwnd(), WM_LBUTTONUP, 0, MAKELPARAM(-2, 30));  // dragged off it
    TEST_ASSERT_NULL(GetCapture());
    ASSERT_STR("press 3,5 release 3,5 press 7,8 release -2,30 ", got);
    TEST_ASSERT_EQUAL(MA_NOACTIVATE, SendMessageW(o.hwnd(), WM_MOUSEACTIVATE, 0, 0));
}

RTY_TESTS(RUN_TEST(test_shows_and_hides); RUN_TEST(test_frees_old_pictures); RUN_TEST(test_click_through);
          RUN_TEST(test_goes_below_a_window); RUN_TEST(test_press_and_release);)
