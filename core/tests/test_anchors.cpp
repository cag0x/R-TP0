// Unit test for rty::anchors: the grid of fifths, snapping and the settings text.
#include "rty/core/anchors.h"
#include "rty_test.h"

using namespace rty::anchors;

// 16:9 has 9 columns (5 x 16/9 = 8.9) and 5 rows, each with 0, 1 and the center.
static void test_lines_follow_the_aspect() {
    Lines l = lines(1920, 1080);
    TEST_ASSERT_EQUAL(11, (int)l.x.size());  // 0/9..9/9 and 0.5
    TEST_ASSERT_EQUAL(7, (int)l.y.size());   // 0/5..5/5 and 0.5
    TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.5, l.x[5]);
    TEST_ASSERT_DOUBLE_WITHIN(1e-9, 1.0 / 9, l.x[1]);
    TEST_ASSERT_EQUAL(13, (int)lines(2560, 1080).x.size());  // 21:9: 12 columns, the center one of them
    TEST_ASSERT_EQUAL(7, (int)lines(1080, 1080).x.size());   // square: 5 columns
}

// The center snaps to the screen's center within reach, and only then.
static void test_center_snaps() {
    std::vector<double> mid{0.5};
    Anchor a = nearest(655, 600, 0, 1920, mid, 10);  // center at 955, 5 px off 960
    TEST_ASSERT_TRUE(a.set);
    TEST_ASSERT_EQUAL(5, a.delta);
    TEST_ASSERT_TRUE(a.part == Part::center);
    TEST_ASSERT_FALSE(nearest(640, 600, 0, 1920, mid, 10).set);  // 20 px off
    TEST_ASSERT_FALSE(nearest(655, 600, 0, 1920, mid, 0).set);   // reach 0: only an exact fit
    TEST_ASSERT_TRUE(nearest(660, 600, 0, 1920, mid, 0).set);
}

// Edges snap too, on a monitor that doesn't start at 0, and the nearest part wins.
static void test_edges_snap() {
    Anchor a = nearest(1920 + 3, 500, 1920, 1920, {0, 0.5, 1}, 10);  // left edge 3 px right of the second monitor's
    TEST_ASSERT_TRUE(a.set && a.part == Part::start);
    TEST_ASSERT_EQUAL(-3, a.delta);
    a = nearest(800, 200, 0, 1080, {0.8}, 10);  // the line at 864: top 64, center 36, bottom 136 px away
    TEST_ASSERT_FALSE(a.set);
    a = nearest(660, 200, 0, 1080, {0.8}, 10);  // bottom at 860, 4 px over 864
    TEST_ASSERT_TRUE(a.set && a.part == Part::end);
    TEST_ASSERT_EQUAL(4, a.delta);
}

// A place saved against a line comes back at the same offset from it, wherever the line is now.
static void test_saved_text() {
    ASSERT_STR("0.500000 -300", format(0.5, -300));
    double line = 0;
    int offset = 0;
    TEST_ASSERT_TRUE(parse("0.500000 -300", line, offset));
    TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.5, line);
    TEST_ASSERT_EQUAL(-300, offset);
    TEST_ASSERT_EQUAL(2560 + 1280 - 300, pixel(line, 2560, 2560) + offset);  // centered on a wider monitor
    TEST_ASSERT_FALSE(parse("", line, offset));
    TEST_ASSERT_FALSE(parse("0.5", line, offset));
    TEST_ASSERT_FALSE(parse("0.5 x", line, offset));
    TEST_ASSERT_FALSE(parse("0.5 3x", line, offset));
    TEST_ASSERT_FALSE(parse("2 0", line, offset));
}

RTY_TESTS(RUN_TEST(test_lines_follow_the_aspect); RUN_TEST(test_center_snaps); RUN_TEST(test_edges_snap);
          RUN_TEST(test_saved_text);)
