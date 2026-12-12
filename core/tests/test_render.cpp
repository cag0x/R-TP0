// Unit test for rty::render: wrap (each character is 10 px wide) and the close button.
#include "rty/core/render.h"
#include "rty_test.h"
#include <objidl.h>  // gdiplus.h needs IStream, which WIN32_LEAN_AND_MEAN leaves out
#include <gdiplus.h>

// GDI+ for the drawing tests, started once: a restart after GdiplusShutdown crashes in GDI+'s cached
// StringFormat::GenericTypographic().
static void start_gdiplus() {
    static ULONG_PTR token = [] {
        ULONG_PTR t;
        Gdiplus::GdiplusStartupInput input;
        Gdiplus::GdiplusStartup(&t, &input, nullptr);
        return t;
    }();
    (void)token;
}

using Paragraphs = std::vector<std::vector<std::wstring>>;

static std::string show(const Paragraphs& ps) {  // "| 'a b' 'c' | ''": paragraphs, then their lines
    std::string out;
    for (auto& p : ps) {
        out += out.empty() ? "|" : " |";
        for (auto& l : p) out += " '" + std::string(l.begin(), l.end()) + "'";
    }
    return out;
}
static void wraps(const wchar_t* text, int width, const Paragraphs& want) {
    auto measure = [](const std::wstring& s) { return (int)s.size() * 10; };
    ASSERT_STR(show(want), show(rty::render::wrap(text, width, measure)));
}

static void test_fits_on_one_line() { wraps(L"hello world", 200, {{L"hello world"}}); }
static void test_wraps_at_the_width() { wraps(L"aaa bbb ccc", 70, {{L"aaa bbb", L"ccc"}}); }
static void test_exact_fit_stays() { wraps(L"aaa bbb", 70, {{L"aaa bbb"}}); }
static void test_long_word_own_line() { wraps(L"a verylongword b", 50, {{L"a", L"verylongword", L"b"}}); }
static void test_newline_splits_paragraphs() { wraps(L"one\ntwo", 200, {{L"one"}, {L"two"}}); }
static void test_spaces_collapse() { wraps(L"  a   b  ", 200, {{L"a b"}}); }
static void test_empty_text_one_empty_line() { wraps(L"", 200, {{L""}}); }
static void test_empty_paragraph_kept() { wraps(L"a\n\nb", 200, {{L"a"}, {L""}, {L"b"}}); }

// The move bar: Done (accent) left of Reset, both inside the bar and apart; at 150 % everything is 1.5 times bigger.
static void test_move_bar() {
    start_gdiplus();
    rty::render::BarColors c{{251, 251, 251, 255}, {200, 200, 200, 255}, {26, 26, 26, 255},
                             {93, 93, 93, 255},    {0, 95, 184, 255},    {255, 255, 255, 255}};
    RECT done, reset;
    rty::render::Image image = rty::render::draw_move_bar(c, 1, done, reset);
    TEST_ASSERT_NOT_NULL(image.bitmap);
    TEST_ASSERT_TRUE(done.left > 150 && done.right < reset.left && reset.right < image.width);  // the hint first
    TEST_ASSERT_TRUE(done.top > 0 && done.bottom < image.height);
    DIBSECTION dib;
    GetObject(image.bitmap, sizeof dib, &dib);
    auto pixel = [&](int x, int y) { return ((const UINT32*)dib.dsBm.bmBits)[y * image.width + x]; };
    TEST_ASSERT_EQUAL_HEX32(0xFF005FB8, pixel(done.left + 4, done.top + 4));    // Done: the accent, opaque
    TEST_ASSERT_EQUAL_HEX32(0xFFFBFBFB, pixel(reset.left + 4, reset.top + 4));  // Reset: the surface
    int w = image.width;
    DeleteObject(image.bitmap);
    image = rty::render::draw_move_bar(c, 1.5f, done, reset);
    TEST_ASSERT_INT_WITHIN(4, w * 3 / 2, image.width);  // the hint's width rounds
    DeleteObject(image.bitmap);
}

// The button stays clear of the 8 px resize edge; its x is the background color, opaque, on a text-colored disc.
static void test_close_button() {
    start_gdiplus();
    rty::render::Style style;  // white text on a translucent black box
    {
        rty::render::Image image = rty::render::draw(L"Where did you put the key?", 400, style);
        TEST_ASSERT_NOT_NULL(image.bitmap);
        TEST_ASSERT_TRUE(image.box_left > 0 && image.box_right < image.width);     // the box hugs the text (#54 S5)
        TEST_ASSERT_INT_WITHIN(1, image.width - image.box_right, image.box_left);  // centered
        RECT r = rty::render::close_button(image.box_right);  // at the box's corner, not the window's
        TEST_ASSERT_TRUE(r.right <= image.box_right - 8 && r.left >= image.box_left && r.bottom <= image.height);
        rty::render::draw_close_button(image, style);
        DIBSECTION dib;
        GetObject(image.bitmap, sizeof dib, &dib);
        auto pixel = [&](int x, int y) { return ((const UINT32*)dib.dsBm.bmBits)[y * image.width + x]; };
        int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
        TEST_ASSERT_EQUAL_HEX32(0xFF000000, pixel(cx, cy));          // the x: opaque black
        TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFF, pixel(cx, r.top + 3));   // the disc: white
        TEST_ASSERT_EQUAL_HEX32(0xC8000000, pixel(r.left - 3, cy));  // beside it: the box, untouched
        DeleteObject(image.bitmap);
    }
}

// At 150 % (Style::scale) the text, its padding and the close button grow with the scaling.
static void test_scales() {
    start_gdiplus();
    rty::render::Style style;
    rty::render::Image normal = rty::render::draw(L"hi", 600, style);
    style.scale = 1.5f;
    rty::render::Image big = rty::render::draw(L"hi", 600, style);
    TEST_ASSERT_INT_WITHIN(3, normal.height * 3 / 2, big.height);
    RECT r1 = rty::render::close_button(600), r2 = rty::render::close_button(600, 1.5f);
    TEST_ASSERT_EQUAL(33, r2.right - r2.left);  // 22 px at 100 %
    TEST_ASSERT_EQUAL(22, r1.right - r1.left);
    DeleteObject(normal.bitmap);
    DeleteObject(big.bitmap);
}

/// A style card's sample: the 2-stop scene, a box fitted to "Hello" (not the whole width), a smooth outline.
static void test_swatch() {
    start_gdiplus();
    auto pixels = [](const rty::render::Style& style, std::vector<UINT32>& out) {
        rty::render::Image image = rty::render::swatch(style, 120, 56);
        TEST_ASSERT_NOT_NULL(image.bitmap);
        DIBSECTION dib;
        GetObject(image.bitmap, sizeof dib, &dib);
        auto* px = (const UINT32*)dib.dsBm.bmBits;
        out.assign(px, px + 120 * 56);
        DeleteObject(image.bitmap);
    };
    std::vector<UINT32> boxed, outlined;
    rty::render::Style style;
    pixels(style, boxed);
    TEST_ASSERT_INT_WITHIN(4, 0x3b, (int)(boxed[0] >> 16 & 0xff));      // the scene's top left
    TEST_ASSERT_NOT_EQUAL(boxed[28 * 120 + 30], boxed[28 * 120 + 2]);   // the box behind "Hello"...
    TEST_ASSERT_INT_WITHIN(6, (int)(boxed[28 * 120 + 1] >> 16 & 0xff),  // ...fits it: the edge shows the scene
                           (int)(boxed[28 * 120 + 3] >> 16 & 0xff));
    style.background_color = {0, 0, 0, 0};  // "Outline, no box"
    style.text_border = true;
    pixels(style, outlined);
    int dark = 0, partly = 0;  // the outline's pixels: solid ones and anti-aliased ones at its edge
    for (UINT32 p : outlined) {
        int r = (int)(p >> 16 & 0xff);
        dark += r < 0x10;
        partly += r >= 0x10 && r < 0x30;
    }
    TEST_ASSERT_GREATER_THAN(20, dark);
    TEST_ASSERT_GREATER_THAN(10, partly);  // smooth: not a 1-bit mask
}

// Borders are off by default; on, the frame takes the box's edge and the outline puts its color around the letters.
// The Subtitles page's preview (issue #80): the scene, with the real subtitle over it.
static void test_preview() {
    start_gdiplus();
    auto pixels = [](const rty::render::Style& style, std::vector<UINT32>& out) {
        rty::render::Image image = rty::render::preview(style, 400, 200, 0.6f);
        TEST_ASSERT_NOT_NULL(image.bitmap);
        TEST_ASSERT_EQUAL(400, image.width);
        DIBSECTION dib;
        GetObject(image.bitmap, sizeof dib, &dib);
        auto* px = (const UINT32*)dib.dsBm.bmBits;
        out.assign(px, px + 400 * 200);
        DeleteObject(image.bitmap);
    };
    std::vector<UINT32> boxed, plain;
    pixels(rty::render::Style{}, boxed);
    auto close_to = [](UINT32 want, UINT32 got) {  // the gradient's ends, give or take its rounding
        for (int sh = 0; sh < 32; sh += 8) TEST_ASSERT_INT_WITHIN(4, (int)(want >> sh & 0xff), (int)(got >> sh & 0xff));
    };
    close_to(0xff3b5d7a, boxed[0]);                            // the mock's 160° gradient: blue at the top left...
    close_to(0xff2f3d2a, boxed[199 * 400 + 399]);              // ...dark green at the bottom right...
    TEST_ASSERT_NOT_EQUAL(boxed[20 * 400], boxed[100 * 400]);  // ...and soft: it changes, with no horizon in it
    for (int y = 1; y < 200; ++y)
        for (int sh = 0; sh < 24; sh += 8)
            TEST_ASSERT_INT_WITHIN(4, (int)(boxed[(y - 1) * 400] >> sh & 0xff), (int)(boxed[y * 400] >> sh & 0xff));
    rty::render::Style clear;
    clear.background_color = {0, 0, 0, 0};  // no box: only the letters
    pixels(clear, plain);
    int darker = 0;
    for (size_t i = 0; i < boxed.size(); ++i) darker += (boxed[i] & 0xff) < (plain[i] & 0xff);
    TEST_ASSERT_GREATER_THAN(2000, darker);  // the box darkens the scene behind the text
    TEST_ASSERT_NULL(rty::render::preview(rty::render::Style{}, 0, 100, 0.6f).bitmap);
}

static void test_borders() {
    start_gdiplus();
    auto count = [](const rty::render::Style& style, UINT32 argb, UINT32* corner) {
        rty::render::Image image = rty::render::draw(L"Hello", 300, style);
        TEST_ASSERT_NOT_NULL(image.bitmap);
        DIBSECTION dib;
        GetObject(image.bitmap, sizeof dib, &dib);
        auto* px = (const UINT32*)dib.dsBm.bmBits;
        int n = 0;
        for (int i = 0; i < image.width * image.height; ++i) n += px[i] == argb;
        *corner = px[image.height / 2 * image.width + image.box_left];  // the box's left edge: its corners are rounded
        DeleteObject(image.bitmap);
        return n;
    };
    rty::render::Style style;  // white text on translucent black; outline black, frame white
    UINT32 corner;
    TEST_ASSERT_EQUAL(0, count(style, 0xFF000000, &corner));  // no opaque black without the outline
    TEST_ASSERT_EQUAL_HEX32(0xC8000000, corner);              // the box, no frame
    style.text_border = true;
    TEST_ASSERT_GREATER_THAN(20, count(style, 0xFF000000, &corner));  // the outline
    style.background_border = true;
    count(style, 0xFF000000, &corner);
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFF, corner);  // the frame
}

RTY_TESTS(RUN_TEST(test_preview); RUN_TEST(test_swatch); RUN_TEST(test_borders); RUN_TEST(test_close_button);
          RUN_TEST(test_move_bar); RUN_TEST(test_scales); RUN_TEST(test_fits_on_one_line);
          RUN_TEST(test_wraps_at_the_width); RUN_TEST(test_exact_fit_stays); RUN_TEST(test_long_word_own_line);
          RUN_TEST(test_newline_splits_paragraphs); RUN_TEST(test_spaces_collapse);
          RUN_TEST(test_empty_text_one_empty_line); RUN_TEST(test_empty_paragraph_kept);)
