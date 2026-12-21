// Unit test for rty::place: where the subtitle comes back on other screens, resolutions and scalings.
#include "rty/core/place.h"
#include <filesystem>
#include "rty_test.h"

using namespace rty::place;
using rty::settings::Store;

static const int MIN_WIDTH = 200, HEIGHT = 80;
static const rty::logging::Logger LOG("test");

static const Screen MAIN{"\\\\.\\DISPLAY1", {0, 0, 1920, 1080}, {0, 0, 1920, 1032}, true};
static const Screen LEFT{"\\\\.\\DISPLAY2", {-2560, -200, 0, 1240}, {-2560, -200, 0, 1192}, false};

// A new, empty settings file; each ctest test is a process of its own, so each has its own name.
static Store store(const char* name) {
    std::filesystem::path file =
        std::filesystem::temp_directory_path() / ("rty-test-place-" + std::string(name) + ".ini");
    std::error_code ec;
    std::filesystem::remove(file, ec);
    return Store(file.wstring(), LOG);
}
static void set_place(Store& s, const char* x, const char* y, const char* width) {
    s.set("subtitle", "x", x);
    s.set("subtitle", "y", y);
    s.set("subtitle", "width", width);
}
static void expect(int left, int top, int width, const Rect& r) {
    TEST_ASSERT_EQUAL(left, r.left);
    TEST_ASSERT_EQUAL(top, r.top);
    TEST_ASSERT_EQUAL(width, r.width());
    TEST_ASSERT_EQUAL(HEIGHT, r.height());
}
static Rect load(const Store& s, const std::vector<Screen>& screens) {
    return load(s, screens, MIN_WIDTH, HEIGHT, LOG);
}

// 60 % of the main screen, centered, its top at 3/4, whichever screen comes first.
static void test_first_place() {
    Store s = store("first");
    expect(384, 810, 1152, load(s, {MAIN}));
    expect(384, 810, 1152, load(s, {LEFT, MAIN}));
}

// A free place, on a screen left of and above the main one, comes back as it was.
static void test_saved_place_comes_back() {
    Store s = store("saved");
    save(s, {MAIN, LEFT}, {-1999, 333, -1366, 413}, LOG);
    ASSERT_STR("", s.get("subtitle", "anchor_x", "none"));
    ASSERT_STR(LEFT.name, s.get("subtitle", "monitor", ""));
    expect(-1999, 333, 633, load(s, {MAIN, LEFT}));
}

// Its screen is unplugged: a free place falls back to the first one.
static void test_unplugged_screen() {
    Store s = store("unplugged");
    save(s, {MAIN, LEFT}, {-1999, 333, -1366, 413}, LOG);
    expect(384, 810, 1152, load(s, {MAIN}));
}

// ...while a place on lines goes to the same lines of the main screen.
static void test_lines_move_to_the_main_screen() {
    Store s = store("lines");
    save(s, {MAIN, LEFT}, {-1580, 376, -980, 456}, LOG);  // centered at -1280; the top on 2/5 of 1440, from -200
    ASSERT_STR("0.500000 -300", s.get("subtitle", "anchor_x", ""));
    ASSERT_STR("0.400000 0", s.get("subtitle", "anchor_y", ""));
    expect(-1580, 376, 600, load(s, {MAIN, LEFT}));
    expect(660, 432, 600, load(s, {MAIN}));
    s.set("subtitle", "anchor_y", "");  // only x on a line: y stays where it was
    s.set("subtitle", "y", "333");
    expect(660, 333, 600, load(s, {MAIN}));
}

// Another resolution: the line counts, not the pixels saved with it.
static void test_other_resolution() {
    Store s = store("resolution");
    save(s, {MAIN}, {660, 432, 1260, 512}, LOG);
    Screen now = MAIN;
    now.area = {0, 0, 3840, 2160};
    expect(1620, 864, 600, load(s, {now}));
    Store left = store("resolution-left");  // a screen that starts left of 0
    save(left, {MAIN, LEFT}, {-1580, 376, -980, 456}, LOG);
    now = LEFT;
    now.area = {-1920, 0, 0, 1080};
    expect(-1260, 432, 600, load(left, {MAIN, now}));
}

// Values that can't be used: not numbers, too narrow, just outside the screen.
static void test_unusable_places() {
    Store s = store("unusable");
    set_place(s, "10", "20px", "600");
    expect(384, 810, 1152, load(s, {MAIN}));
    set_place(s, "10", "20", "199");
    expect(384, 810, 1152, load(s, {MAIN}));
    set_place(s, "1920", "20", "600");
    expect(384, 810, 1152, load(s, {MAIN}));
    set_place(s, "1919", "20", "600");  // one pixel still shows
    expect(1919, 20, 600, load(s, {MAIN}));
}

// A place in pixels at 100 % is scaled once.
static void test_scaling_happens_once() {
    Store s = store("scaling");
    migrate(s, 1.5, LOG);
    TEST_ASSERT_FALSE(s.has("subtitle", "units"));  // nothing saved yet: nothing to do
    set_place(s, "100", "200", "400");
    s.set("subtitle", "anchor_x", "0.500000 -201");
    for (int i = 0; i < 2; ++i) {
        migrate(s, 1.5, LOG);
        ASSERT_STR("150", s.get("subtitle", "x", ""));
        ASSERT_STR("300", s.get("subtitle", "y", ""));
        ASSERT_STR("600", s.get("subtitle", "width", ""));
        ASSERT_STR("0.500000 -302", s.get("subtitle", "anchor_x", ""));  // -301.5, rounded away from 0
    }
    Store left = store("scaling-left");  // on a screen left of the main one
    set_place(left, "-1333", "-101", "400");
    migrate(left, 1.5, LOG);
    ASSERT_STR("-2000", left.get("subtitle", "x", ""));
    ASSERT_STR("-152", left.get("subtitle", "y", ""));
}

// The center decides the screen; off all of them, the nearest one.
static void test_screen_of_a_rectangle() {
    std::vector<Screen> both{MAIN, LEFT};
    ASSERT_STR(LEFT.name, screen_of(both, {-400, 100, 200, 180}).name);
    ASSERT_STR(MAIN.name, screen_of(both, {-200, 100, 400, 180}).name);
    ASSERT_STR(MAIN.name, screen_of(both, {-300, 100, 300, 180}).name);  // center at 0, the main one's first pixel
    ASSERT_STR(MAIN.name, screen_of(both, {5000, 100, 5600, 180}).name);
    ASSERT_STR(LEFT.name, screen_of(both, {-900, 3000, -300, 3080}).name);
}

RTY_TESTS(RUN_TEST(test_first_place); RUN_TEST(test_saved_place_comes_back); RUN_TEST(test_unplugged_screen);
          RUN_TEST(test_lines_move_to_the_main_screen); RUN_TEST(test_other_resolution); RUN_TEST(test_unusable_places);
          RUN_TEST(test_scaling_happens_once); RUN_TEST(test_screen_of_a_rectangle);)
