// Unit test for rty::color: conversions and hex parsing.
#include "core/color.h"
#include <cstdio>
#include "rty_test.h"

using namespace rty::color;
static std::string hex(Rgba c) { return format(c); }

static void test_red_hsv() {
    Hsv red = to_hsv({255, 0, 0, 255});
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 0, red.h);
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 1, red.s);
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 1, red.v);
}
static void test_blue_hue_240() { TEST_ASSERT_DOUBLE_WITHIN(1e-3, 240, to_hsv({0, 0, 255, 255}).h); }
static void test_grey_hsl() {
    Hsl grey = to_hsl({128, 128, 128, 255});
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 0, grey.s);
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 128 / 255.0, grey.l);
}
static void test_from_hsv_green() { ASSERT_STR("#00FF00FF", hex(from_hsv({120, 1, 1}, 255))); }
static void test_from_hsl_yellow() { ASSERT_STR("#FFFF00FF", hex(from_hsl({60, 1, 0.5}, 255))); }
static void test_hue_360_wraps() { ASSERT_STR("#FF0000FF", hex(from_hsv({360, 1, 1}, 255))); }
static void test_alpha_passes() { TEST_ASSERT_EQUAL(77, from_hsv({0, 0, 1}, 77).a); }

// Every 8-bit color survives a round trip through both spaces (stepped, to stay quick).
static void round_trips(bool hsl) {
    for (int r = 0; r < 256; r += 5)
        for (int g = 0; g < 256; g += 5)
            for (int b = 0; b < 256; b += 5) {
                Rgba c{(uint8_t)r, (uint8_t)g, (uint8_t)b, 255};
                ASSERT_STR(hex(c), hex(hsl ? from_hsl(to_hsl(c), 255) : from_hsv(to_hsv(c), 255)));
            }
}
static void test_rgb_hsv_round_trip() { round_trips(false); }
static void test_rgb_hsl_round_trip() { round_trips(true); }

static void test_hsv_hsl_hsv_exact() {
    Hsv back = to_hsv(to_hsl(Hsv{210, 0.5, 0.8}));
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 210, back.h);
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 0.5, back.s);
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 0.8, back.v);
}
static void test_hsv_half_is_hsl_quarter() {
    Hsl l = to_hsl(Hsv{0, 1, 0.5});
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 1, l.s);
    TEST_ASSERT_DOUBLE_WITHIN(1e-3, 0.25, l.l);
}
static void test_hsl_and_hsv_agree() {
    ASSERT_STR(hex(from_hsv(Hsv{210, 0.5, 0.8}, 255)), hex(from_hsl(to_hsl(Hsv{210, 0.5, 0.8}), 255)));
}
static void test_parses_rrggbbaa() {
    Rgba c;
    TEST_ASSERT_TRUE(parse("#1e90FF80", c));
    ASSERT_STR("#1E90FF80", hex(c));
}
static void test_rrggbb_is_opaque() {
    Rgba c;
    TEST_ASSERT_TRUE(parse("#1E90FF", c));
    TEST_ASSERT_EQUAL(255, c.a);
}
static void test_formats_hex() { ASSERT_STR("#1E90FF80", format({0x1E, 0x90, 0xFF, 0x80})); }
static void test_bad_colors_rejected() {
    Rgba c;
    for (const char* bad : {"1E90FF", "#1E90F", "#1E90FFF", "#GG0000", "#12 456", "#+12345", "#-12345", "# 12345",
                            "#1E90FF8", "#1E90FF800", ""})
        TEST_ASSERT_FALSE_MESSAGE(parse(bad, c), bad);
}

RTY_TESTS(
    RUN_TEST(test_red_hsv);
    RUN_TEST(test_blue_hue_240);
    RUN_TEST(test_grey_hsl);
    RUN_TEST(test_from_hsv_green);
    RUN_TEST(test_from_hsl_yellow);
    RUN_TEST(test_hue_360_wraps);
    RUN_TEST(test_alpha_passes);
    RUN_TEST(test_rgb_hsv_round_trip);
    RUN_TEST(test_rgb_hsl_round_trip);
    RUN_TEST(test_hsv_hsl_hsv_exact);
    RUN_TEST(test_hsv_half_is_hsl_quarter);
    RUN_TEST(test_hsl_and_hsv_agree);
    RUN_TEST(test_parses_rrggbbaa);
    RUN_TEST(test_rrggbb_is_opaque);
    RUN_TEST(test_formats_hex);
    RUN_TEST(test_bad_colors_rejected);
)
