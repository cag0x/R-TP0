// Unit test for rty::render: wrap (each character is 10 px wide), the buttons on the subtitle.
#include "rty/core/render.h"
#include "rty/core/presets.h"
#include "rty_test.h"
#include <algorithm>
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
// The message pill: one line 36 px tall at 16 px text; a warning's long text wraps to two lines (7 + 2 × 22 + 7 px)
// and no further, with the round corners of one line (the top-left corner pixel stays transparent).
static void test_pill_wraps() {
    start_gdiplus();
    rty::render::PillLook look{
        {251, 251, 251, 255}, {200, 200, 200, 255}, {26, 26, 26, 255}, {157, 93, 0, 255}, {0, 95, 184, 255}};
    std::wstring longer =
        L"Can't reach the download site. Check the internet connection. A work or school network "
        L"may block it. Then try again.";
    auto pill = [&](const std::wstring& text, int lines) {
        rty::render::Image image = rty::render::draw_pill(text, 0xE7BA, -1, 400, look, lines);
        TEST_ASSERT_NOT_NULL(image.bitmap);
        DeleteObject(image.bitmap);
        return image;
    };
    rty::render::Image one = pill(L"Speech model ready", 2);
    TEST_ASSERT_EQUAL_INT(36, one.height);  // short: one line, even when two may be used
    TEST_ASSERT_TRUE(one.width < 400);
    rty::render::Image cut = pill(longer, 1);
    TEST_ASSERT_EQUAL_INT(36, cut.height);  // one line: cut with "…"
    TEST_ASSERT_EQUAL_INT(400, cut.width);
    rty::render::Image two = pill(longer, 2);
    TEST_ASSERT_EQUAL_INT(58, two.height);
    TEST_ASSERT_TRUE(two.width > 300 && two.width <= 400);                              // as wide as its widest line
    TEST_ASSERT_EQUAL_INT(58, pill(longer + L" " + longer + L" " + longer, 2).height);  // never a third line
    rty::render::Image taken = rty::render::draw_pill(
        L"Ctrl+Alt+L is taken by another app. Pick other keys for Start or stop listening.", 0xE7BA, -1, 600, look, 2);
    TEST_ASSERT_EQUAL_INT(58, taken.height);  // "listening." alone on line 2: the pill is as wide as line 1
    TEST_ASSERT_TRUE(taken.width < 600);
    DeleteObject(taken.bitmap);
    rty::render::Image image = rty::render::draw_pill(longer, 0xE7BA, -1, 400, look, 2);
    DIBSECTION dib;
    GetObject(image.bitmap, sizeof dib, &dib);
    auto alpha = [&](int x, int y) { return ((const UINT32*)dib.dsBm.bmBits)[y * image.width + x] >> 24; };
    TEST_ASSERT_EQUAL_UINT32(0, alpha(1, 1));                                 // a round corner
    TEST_ASSERT_EQUAL_UINT32(255, alpha(image.width / 2, image.height / 2));  // the ground, opaque
    TEST_ASSERT_EQUAL_UINT32(255, alpha(3, 12));  // inside the 18 px corner; a 29 px one (a stadium) leaves it clear
    DeleteObject(image.bitmap);
}

// The pill's lines (10 px a character): at spaces only, so "R-TP0" never breaks at its hyphen; past max_lines the
// last line keeps what fits with "…".
static void pill_lines(const wchar_t* text, int width, int lines, const std::vector<std::wstring>& want) {
    auto measure = [](const std::wstring& s) { return (int)s.size() * 10; };
    ASSERT_STR(show({want}), show({rty::render::pill_lines(text, width, lines, measure)}));
}
static void test_pill_lines() {
    pill_lines(L"Install R-TP0 again", 110, 2, {L"Install", L"R-TP0 again"});  // "Install R-" would fit
    pill_lines(L"one two three four", 100, 2, {L"one two", L"three four"});
    pill_lines(L"aa bb cc dd ee ff", 50, 2, {L"aa bb", L"cc\u2026"});     // line 2: what fits with "…"
    pill_lines(L"aa bb. cc dd. ee", 70, 2, {L"aa bb.", L"cc dd\u2026"});  // not "cc dd.…"
    pill_lines(L"aa bb cc", 50, 1, {L"aa\u2026"});
    pill_lines(L"short", 200, 2, {L"short"});
    pill_lines(L"", 200, 2, {L""});
}

/// A picture's pixels with ink in one color channel: the smallest box around them.
/// @param px The pixels (BGRA).
/// @param width The picture's width.
/// @param height Its height.
/// @param shift The channel: 16 red, 0 blue.
/// @return The box; empty (right <= left) without ink.
static RECT ink(const UINT32* px, int width, int height, int shift) {
    RECT r{width, height, 0, 0};
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            if ((px[y * width + x] >> shift & 0xff) > 40)
                r = {std::min<LONG>(r.left, x), std::min<LONG>(r.top, y), std::max<LONG>(r.right, x + 1),
                     std::max<LONG>(r.bottom, y + 1)};
    return r;
}

// The small icons over a game are whole: as wide and tall as the same glyph drawn on an empty page, at every scaling,
// and the pill's text starts to the right of its icon.
static void test_icons_whole() {
    start_gdiplus();
    const wchar_t* face =
        Gdiplus::FontFamily(L"Segoe Fluent Icons").IsAvailable() ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets";
    const rty::color::Rgba black{0, 0, 0, 255}, red{255, 0, 0, 255}, blue{0, 0, 255, 255}, none{0, 0, 0, 0};
    auto whole = [&](wchar_t icon, float size, const rty::render::Image& image, const std::string& what) {
        const int page = 200;
        Gdiplus::Bitmap free(page, page, PixelFormat32bppPARGB);
        {
            Gdiplus::Graphics g(&free);
            g.Clear(Gdiplus::Color(255, 0, 0, 0));
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
            Gdiplus::Font font(face, size, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
            Gdiplus::SolidBrush brush(Gdiplus::Color(255, 255, 0, 0));
            g.DrawString(&icon, 1, &font, Gdiplus::PointF(50, 50), Gdiplus::StringFormat::GenericTypographic(), &brush);
        }
        Gdiplus::BitmapData data;
        Gdiplus::Rect all(0, 0, page, page);
        free.LockBits(&all, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &data);
        RECT want = ink((const UINT32*)data.Scan0, page, page, 16);
        free.UnlockBits(&data);
        DIBSECTION dib;
        GetObject(image.bitmap, sizeof dib, &dib);
        const auto* px = (const UINT32*)dib.dsBm.bmBits;
        RECT got = ink(px, image.width, image.height, 16), text = ink(px, image.width, image.height, 0);
        DeleteObject(image.bitmap);
        TEST_ASSERT_TRUE_MESSAGE(want.right > want.left, "the glyph is in the font");
        TEST_ASSERT_INT_WITHIN_MESSAGE(1, want.right - want.left, got.right - got.left, (what + ": width").c_str());
        TEST_ASSERT_INT_WITHIN_MESSAGE(1, want.bottom - want.top, got.bottom - got.top, (what + ": height").c_str());
        if (text.right > text.left)
            TEST_ASSERT_TRUE_MESSAGE(got.right < text.left, (what + ": the text starts after it").c_str());
    };
    for (float scale : {1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f}) {
        std::string at = " at " + std::to_string((int)(scale * 100)) + " %";
        for (wchar_t icon : {0xE7BA, 0xE896, 0xE946}) {  // Warning, Download, Info
            rty::render::PillLook look{black, black, blue, red, none};
            look.icon_font = face;
            look.scale = scale;
            for (float text : {14.0f, 16.0f, 20.0f})
                for (int lines : {1, 2}) {
                    look.text_px = text;
                    whole(icon, std::round(std::max(16.0f, text) * scale),
                          rty::render::draw_pill(L"Speech model ready for the next game", icon, -1, (int)(200 * scale),
                                                 look, lines),
                          "pill icon " + std::to_string(icon) + at + ", " + std::to_string((int)text) + " px text, " +
                              std::to_string(lines) + " lines");
                }
        }
        for (wchar_t icon : {0xE7C2, 0xE713, 0xE890, 0xED1A}) {  // Move, Settings, View, Hide
            rty::render::ButtonsLook look{red, black, none, red, none};
            look.icon_font = face;
            look.scale = scale;
            whole(icon, 18 * scale, rty::render::draw_buttons({icon}, {1}, {1}, look),
                  "button " + std::to_string(icon) + at);
        }
    }
}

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

// The buttons on the subtitle: 32 px squares 4 px apart, each at its own strength; a solid plate with the icon
// dimmed, and the hot one gets its icon in full and a 2 px line inside the plate's edge (Ada).
static void test_buttons() {
    start_gdiplus();
    rty::render::ButtonsLook look{
        {255, 255, 255, 255}, {0, 0, 0, 200}, {0, 0, 0, 0}, {255, 255, 255, 255}, {255, 255, 255, 255}};
    rty::render::Image image = rty::render::draw_buttons({0xE7C2, 0xE713, 0xE890}, {1, 1, 0}, {0, 1, 0}, look);
    TEST_ASSERT_NOT_NULL(image.bitmap);
    TEST_ASSERT_EQUAL(3 * 32 + 2 * 4, image.width);
    TEST_ASSERT_EQUAL(32, image.height);
    DIBSECTION dib;
    GetObject(image.bitmap, sizeof dib, &dib);
    auto pixel = [&](int x, int y) { return ((const UINT32*)dib.dsBm.bmBits)[y * image.width + x]; };
    auto brightest = [&](int left) {  // the icon: the brightest pixel inside the button
        UINT32 most = 0;
        for (int y = 4; y < 28; ++y)
            for (int x = left + 4; x < left + 28; ++x) most = std::max(most, pixel(x, y) & 0xFF);
        return most;
    };
    TEST_ASSERT_INT_WITHIN(2, 200, pixel(1, 16) >> 24);      // a plate at full strength: the box's 78 %, no line
    TEST_ASSERT_TRUE(pixel(36 + 1, 16) >> 24 > 240);         // the hot one: its line
    TEST_ASSERT_INT_WITHIN(2, 200, pixel(36 + 5, 5) >> 24);  // inside the line, the plate isn't lightened
    TEST_ASSERT_TRUE(brightest(0) <= 255 * 55 / 100 + 2);    // the icon at 55 % at most
    TEST_ASSERT_TRUE(brightest(36) > brightest(0) + 60);     // the hot one's in full
    TEST_ASSERT_EQUAL(0, pixel(72 + 16, 16) >> 24);          // strength 0: not drawn
    TEST_ASSERT_EQUAL(0, pixel(33, 16) >> 24);               // the gap
    DeleteObject(image.bitmap);
    look.scale = 1.5f;
    image = rty::render::draw_buttons({0xE7C2}, {1}, {0}, look);
    TEST_ASSERT_EQUAL(48, image.width);  // scaled
    DeleteObject(image.bitmap);
}

// At 150 % (Style::scale) the text and its padding grow with the scaling.
static void test_scales() {
    start_gdiplus();
    rty::render::Style style;
    rty::render::Image normal = rty::render::draw(L"hi", 600, style);
    style.scale = 1.5f;
    rty::render::Image big = rty::render::draw(L"hi", 600, style);
    TEST_ASSERT_INT_WITHIN(3, normal.height * 3 / 2, big.height);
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

// Words that may still change (issue #16): paler, where they'll be once settled, and easy to read in every style.
static void test_provisional_words() {
    start_gdiplus();
    for (auto& p : rty::presets::builtin_styles()) {
        rty::render::Style style;
        for (auto& f : rty::render::COLOR_FIELDS) {
            std::string value;
            if (p.ini.get("subtitle", f.key, value)) TEST_ASSERT_TRUE(rty::color::parse(value, style.*f.field));
        }
        std::string border;
        style.text_border = p.ini.get("subtitle", "text_border", border) && border == "true";
        auto pale = rty::render::provisional_color(style);
        const int white = style.text_border ? 192 : 166;  // 25 % darker with an outline, else 35 %
        TEST_ASSERT_INT_WITHIN(1, white, pale.r);
        TEST_ASSERT_INT_WITHIN(1, style.text_color.b ? white : 0, pale.b);
        // Less sure, paler (issue #296), in 4 steps: a small change of certainty keeps the shade
        auto off = [&](rty::color::Rgba c) {
            return std::abs(c.r - style.text_color.r) + std::abs(c.g - style.text_color.g);
        };
        auto paler = [&](double fade) { return rty::render::provisional_color(style, fade); };
        TEST_ASSERT_EQUAL(off(pale), off(paler(0.1)));
        // never less pale; the same where the usual shade is already the faintest that reads (a see-through box)
        TEST_ASSERT_TRUE_MESSAGE(off(paler(0.4)) >= off(pale) && off(paler(1)) >= off(paler(0.4)), p.id.c_str());

        auto count = [&](size_t settled, rty::color::Rgba c, int* left) {  // pixels of one color, and the first's x
            rty::render::Image image = rty::render::draw(L"Hello there\nIIII", 400, style, settled);
            DIBSECTION dib;
            GetObject(image.bitmap, sizeof dib, &dib);
            auto* px = (const UINT32*)dib.dsBm.bmBits;
            const UINT32 want = 0xFF000000u | (UINT32)c.r << 16 | (UINT32)c.g << 8 | c.b;
            int n = 0;
            *left = image.width;
            for (int i = 0; i < image.width * image.height; ++i)
                if (px[i] == want) ++n, *left = std::min(*left, i % image.width);
            DeleteObject(image.bitmap);
            return n;
        };
        int x, all_x;
        const int edges = count(std::wstring::npos, pale, &x);  // the letters' soft edges pass through that color too
        const int all = count(std::wstring::npos, style.text_color, &all_x);
        const int rest = count(5, pale, &x), some = count(5, style.text_color, &x);
        TEST_ASSERT_EQUAL(all_x, x);  // the settled words didn't move
        TEST_ASSERT_GREATER_THAN(20, some);
        TEST_ASSERT_GREATER_THAN(edges, rest);
        TEST_ASSERT_LESS_THAN(all, some);
        TEST_ASSERT_EQUAL(0, count(0, style.text_color, &x));
        const int spacing = style.line_spacing;
        style.line_spacing = 50;  // the lines overlap: each keeps its color down to the last pixel
        TEST_ASSERT_EQUAL(0, count(0, style.text_color, &x));
        style.line_spacing = spacing;
        // Words don't move when they settle: every pixel of a letter is one in both.
        const std::wstring line = L"We could take the old road, but I am not sure it is";
        auto letters = [&](size_t settled) {
            rty::render::Image image = rty::render::draw(line, 1400, style, settled);
            DIBSECTION dib;
            GetObject(image.bitmap, sizeof dib, &dib);
            auto* px = (const UINT32*)dib.dsBm.bmBits;
            const UINT32 behind = px[4 * image.width + image.width / 2];  // above the letters
            std::vector<bool> on;
            for (int i = 0; i < image.width * image.height; ++i) on.push_back(px[i] != behind);
            DeleteObject(image.bitmap);
            return on;
        };
        const auto whole = letters(std::wstring::npos);
        for (size_t cut = 0; cut < line.size(); cut = line.find(L' ', cut + 1))
            TEST_ASSERT_TRUE_MESSAGE(letters(cut) == whole, p.id.c_str());
    }
    auto grey = [](int box_alpha) {  // white words on a black box, over whatever picture is behind it
        rty::render::Style style;
        style.background_color.a = (uint8_t)box_alpha;
        return (int)rty::render::provisional_color(style).r;
    };
    TEST_ASSERT_INT_WITHIN(1, 166, grey(255));
    TEST_ASSERT_INT_WITHIN(1, 230, grey(153));  // 40 % see-through: 10 %, or a bright game would drown them
    TEST_ASSERT_EQUAL(255, grey(127));          // half see-through: no paler, it's hard enough to read
    TEST_ASSERT_EQUAL(255, grey(0));
    auto faded = [](double fade) {  // white on an opaque black box: the faintest still reads at 4.5:1
        rty::render::Style style;
        style.background_color.a = 255;
        return rty::render::provisional_color(style, fade);
    };
    const rty::color::Rgba black{0, 0, 0, 255};
    TEST_ASSERT_TRUE(rty::color::contrast(faded(1), black) >= 4.5);
    TEST_ASSERT_TRUE(
        rty::color::contrast({(uint8_t)(faded(1).r - 3), (uint8_t)(faded(1).g - 3), (uint8_t)(faded(1).b - 3), 255},
                             black) < 4.5);
    TEST_ASSERT_TRUE(faded(1).r < faded(0.5).r && faded(0.5).r < faded(0).r);
}

// In Arabic and Hebrew the first words are on the right, so the settled ones are drawn there, the provisional ones on
// the left (#284).
static void test_right_to_left_provisional() {
    start_gdiplus();
    rty::render::Style style;
    style.background_color.a = 255;
    const rty::color::Rgba pale = rty::render::provisional_color(style);
    auto middle = [&](const std::wstring& text, size_t settled, rty::color::Rgba c) {  // the mean x of one color
        rty::render::Image image = rty::render::draw(text, 900, style, settled);
        DIBSECTION dib;
        GetObject(image.bitmap, sizeof dib, &dib);
        auto* px = (const UINT32*)dib.dsBm.bmBits;
        const UINT32 want = 0xFF000000u | (UINT32)c.r << 16 | (UINT32)c.g << 8 | c.b;
        long long sum = 0, n = 0;
        for (int i = 0; i < image.width * image.height; ++i)
            if (px[i] == want) sum += i % image.width, ++n;
        DeleteObject(image.bitmap);
        TEST_ASSERT_GREATER_THAN(20, n);
        return (double)sum / (double)n;
    };
    const std::wstring
        arabic = L"\u0645\u0631\u062D\u0628\u0627 \u0628\u0643\u0645 \u0641\u064A \u0627\u0644\u0628\u064A\u062A",
        hebrew =
            L"\u05E9\u05DC\u05D5\u05DD \u05DC\u05DB\u05D5\u05DC\u05DD \u05DE\u05D4 "
            L"\u05E9\u05DC\u05D5\u05DE\u05DB\u05DD",
        english = L"Welcome to the house";
    for (auto* text : {&arabic, &hebrew})  // two words settled: on the right
        TEST_ASSERT_TRUE(middle(*text, text->find(L' ', text->find(L' ') + 1), style.text_color) >
                         middle(*text, text->find(L' ', text->find(L' ') + 1), pale));
    TEST_ASSERT_TRUE(middle(english, 10, style.text_color) < middle(english, 10, pale));  // on the left
}

RTY_TESTS(RUN_TEST(test_provisional_words); RUN_TEST(test_right_to_left_provisional); RUN_TEST(test_preview);
          RUN_TEST(test_pill_wraps); RUN_TEST(test_pill_lines); RUN_TEST(test_icons_whole); RUN_TEST(test_swatch);
          RUN_TEST(test_borders); RUN_TEST(test_buttons); RUN_TEST(test_move_bar); RUN_TEST(test_scales);
          RUN_TEST(test_fits_on_one_line); RUN_TEST(test_wraps_at_the_width); RUN_TEST(test_exact_fit_stays);
          RUN_TEST(test_long_word_own_line); RUN_TEST(test_newline_splits_paragraphs); RUN_TEST(test_spaces_collapse);
          RUN_TEST(test_empty_text_one_empty_line); RUN_TEST(test_empty_paragraph_kept);)
