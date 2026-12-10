// Unit test for rty::render: wrap (each character is 10 px wide) and the close button.
#include "rty/core/render.h"
#include "rty_test.h"
#include <objidl.h>  // gdiplus.h needs IStream, which WIN32_LEAN_AND_MEAN leaves out
#include <gdiplus.h>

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

// The button stays clear of the 8 px resize edge; its x is the background color, opaque, on a text-colored disc.
static void test_close_button() {
    ULONG_PTR token;
    Gdiplus::GdiplusStartupInput input;
    Gdiplus::GdiplusStartup(&token, &input, nullptr);
    rty::render::Style style;  // white text on a translucent black box
    {
        rty::render::Image image = rty::render::draw(L"hi", 300, style);
        TEST_ASSERT_NOT_NULL(image.bitmap);
        RECT r = rty::render::close_button(image.width);
        TEST_ASSERT_TRUE(r.right <= image.width - 8 && r.left >= 0 && r.bottom <= image.height);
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
    Gdiplus::GdiplusShutdown(token);
}

RTY_TESTS(RUN_TEST(test_close_button); RUN_TEST(test_fits_on_one_line); RUN_TEST(test_wraps_at_the_width);
          RUN_TEST(test_exact_fit_stays); RUN_TEST(test_long_word_own_line); RUN_TEST(test_newline_splits_paragraphs);
          RUN_TEST(test_spaces_collapse); RUN_TEST(test_empty_text_one_empty_line);
          RUN_TEST(test_empty_paragraph_kept);)
