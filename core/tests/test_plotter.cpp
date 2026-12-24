// Unit test for rty::graphs' plotter: what is drawn, and where, without a desktop.
#include "rty/graphs/plotter.h"
#include <cmath>
#include <memory>
#include "rty/graphs/store.h"
#include "rty_test.h"

using namespace rty::graphs;
using Kind = Shape::Kind;
using Shapes = std::vector<Shape>;

static const Colors C = colors(false);
static const Size SIZE{400, 100};  // 0 to 4 s: 100 pixels a second

static Point at(double t, float value, bool joined = true) { return {t, value, value, joined}; }
static Plot plot_of(const View& view, Scale scale = {false, 0, 1}) {
    Plot p;
    p.to = 4;
    p.scale = scale;
    p.curves = {{&view}};
    p.lost = "data lost";
    return p;
}
static Shapes of(const Shapes& all, Kind kind, rty::color::Rgba color) {
    Shapes out;
    for (auto& s : all)
        if (s.kind == kind && s.color == color) out.push_back(s);
    return out;
}
// The texts, joined with |.
static std::string texts(const Shapes& all) {
    std::string out;
    for (auto& s : all)
        if (s.kind == Kind::Text) out += (out.empty() ? "" : "|") + s.text;
    return out;
}
static void expect(float x, float y, const Pixel& p) {
    TEST_ASSERT_FLOAT_WITHIN(0.01f, x, p.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, y, p.y);
}
static bool finite(const Shapes& all) {
    for (auto& s : all)
        for (auto& p : s.points)
            if (!std::isfinite(p.x) || !std::isfinite(p.y)) return false;
    return true;
}

static void test_line_through_the_values() {
    View v{{at(0, 0, false), at(1, 1), at(2, 0.25f), at(3, 7)}, {}};
    auto lines = of(draw(plot_of(v), SIZE, C), Kind::Line, C.saved);
    TEST_ASSERT_EQUAL(1, lines.size());
    TEST_ASSERT_EQUAL(4, lines[0].points.size());
    expect(0, 100, lines[0].points[0]);
    expect(100, 0, lines[0].points[1]);
    expect(200, 75, lines[0].points[2]);
    expect(300, 0, lines[0].points[3]);  // above the range: at the edge
}

static void test_two_runs_differ_without_color() {
    View v{{at(-1, 0, false), at(1.25, 1), at(4, 1)}, {}};
    Plot p = plot_of(v);
    p.curves = {{&v, Ink::Saved}, {&v, Ink::Trial}};
    auto shapes = draw(p, SIZE, C);
    TEST_ASSERT_EQUAL(0, of(shapes, Kind::Dot, C.saved).size());
    auto dots = of(shapes, Kind::Dot, C.trial);
    TEST_ASSERT_EQUAL(8, dots.size());  // every half second, on the line
    expect(0, 55.56f, dots[0].points[0]);
    expect(50, 33.33f, dots[1].points[0]);
    expect(150, 0, dots[3].points[0]);
}

// Values far outside a deep zoom: the line is cut at the edges, and the dots take no time.
static void test_cut_at_the_edges() {
    View v{{at(0, 0, false), at(1e8, 1)}, {}};
    Plot p = plot_of(v);
    p.from = 5e7, p.to = 5e7 + 0.001;
    p.curves = {{&v, Ink::Trial}};
    auto shapes = draw(p, SIZE, C);
    auto lines = of(shapes, Kind::Line, C.trial);
    TEST_ASSERT_EQUAL(1, lines.size());
    TEST_ASSERT_EQUAL(2, lines[0].points.size());
    expect(0, 50, lines[0].points[0]);
    expect(400, 50, lines[0].points[1]);
    TEST_ASSERT_LESS_THAN(20, of(shapes, Kind::Dot, C.trial).size());

    v.points = {at(-3, 0, false), at(-2, 1), at(-1, 0), at(1, 1), at(5, 0), at(6, 1), at(7, 1, false)};
    p.from = 0, p.to = 4;
    shapes = draw(p, SIZE, C);
    lines = of(shapes, Kind::Line, C.trial);
    TEST_ASSERT_EQUAL(1, lines.size());
    TEST_ASSERT_EQUAL(3, lines[0].points.size());
    expect(0, 50, lines[0].points[0]);
    expect(100, 0, lines[0].points[1]);
    expect(400, 75, lines[0].points[2]);
}

static void test_no_data() {
    View none;
    Plot p = plot_of(none);
    auto shapes = draw(p, SIZE, C);
    ASSERT_STR("0.0|0.5|1.0", texts(shapes));  // the axes stay
    TEST_ASSERT_EQUAL(0, of(shapes, Kind::Line, C.saved).size() + of(shapes, Kind::Dot, C.saved).size());
    p.curves = {{nullptr}};
    TEST_ASSERT_EQUAL(shapes.size(), draw(p, SIZE, C).size());
}

static void test_one_value_is_a_dot() {
    View v{{at(1, 0.5f, false)}, {}};
    auto dots = of(draw(plot_of(v), SIZE, C), Kind::Dot, C.saved);
    TEST_ASSERT_EQUAL(1, dots.size());
    expect(100, 50, dots[0].points[0]);
}

static void test_band_between_smallest_and_largest() {
    View v{{{0, -0.5f, 0.5f, false}, {1, 0, 0, true}, {2, -1, 1, true}}, {}};
    Plot p = plot_of(v, {false, -1, 1});
    auto bands = of(draw(p, SIZE, C), Kind::Polygon, C.saved);
    TEST_ASSERT_EQUAL(1, bands.size());
    auto& c = bands[0].points;  // along the top, back along the bottom
    TEST_ASSERT_EQUAL(6, c.size());
    expect(0, 25, c[0]);
    expect(100, 50, c[1]);
    expect(200, 0, c[2]);
    expect(200, 100, c[3]);
    expect(100, 50, c[4]);
    expect(0, 75, c[5]);

    // A line through its middle, so that it's never thinner than one, not where it jumps either.
    auto lines = of(draw(p, SIZE, C), Kind::Line, C.saved);
    TEST_ASSERT_EQUAL(1, lines.size());
    TEST_ASSERT_EQUAL(3, lines[0].points.size());
    expect(0, 50, lines[0].points[0]);

    p.curves[0].dashed = true;  // a threshold stays a line
    TEST_ASSERT_EQUAL(0, of(draw(p, SIZE, C), Kind::Polygon, C.saved).size());
    lines = of(draw(p, SIZE, C), Kind::Line, C.saved);
    TEST_ASSERT_EQUAL(1, lines.size());
    TEST_ASSERT_TRUE(lines[0].dashed);
    expect(0, 50, lines[0].points[0]);

    v.points.resize(1);  // alone: from the smallest to the largest
    p.curves[0].dashed = false;
    lines = of(draw(p, SIZE, C), Kind::Line, C.saved);
    TEST_ASSERT_EQUAL(1, lines.size());
    expect(0, 25, lines[0].points[0]);
    expect(0, 75, lines[0].points[1]);
}

static void test_gaps() {
    View v{{at(0, 0, false), at(1, 1), at(2, 1, false), at(2.5, 1), at(3.5, 0, false)}, {{1, 2, 0}, {2.5, 3.5, 320}}};
    auto shapes = draw(plot_of(v), SIZE, C);
    TEST_ASSERT_EQUAL(2, of(shapes, Kind::Line, C.saved).size());
    TEST_ASSERT_EQUAL(1, of(shapes, Kind::Dot, C.saved).size());
    auto hatched = of(shapes, Kind::Hatched, C.muted);  // a pause stays empty, lost data is shown
    TEST_ASSERT_EQUAL(1, hatched.size());
    expect(250, 0, hatched[0].points[0]);
    expect(350, 100, hatched[0].points[1]);
    ASSERT_STR("data lost|0.0|0.5|1.0", texts(shapes));

    for (auto& s : shapes)
        if (s.text == "data lost") expect(300, 50, s.points[0]);  // in the gap's middle

    v.gaps = {{-5, 9, 1}};  // all of the graph
    hatched = of(draw(plot_of(v), SIZE, C), Kind::Hatched, C.muted);
    expect(0, 0, hatched[0].points[0]);
    expect(400, 100, hatched[0].points[1]);

    v.gaps = {{2, 2.5, 1}};  // too narrow for the text
    ASSERT_STR("0.0|0.5|1.0", texts(draw(plot_of(v), SIZE, C)));
}

static void test_not_a_number() {
    View v{{at(0, 0, false), at(1, 1), at(1.5, NAN), at(2, INFINITY), at(3, 0), at(4, 1)}, {}};
    auto shapes = draw(plot_of(v), SIZE, C);
    TEST_ASSERT_TRUE(finite(shapes));
    TEST_ASSERT_EQUAL(2, of(shapes, Kind::Line, C.saved).size());
    Plot p = plot_of(v);
    p.events = {{NAN, "x"}};
    p.ranges = {{NAN, 2}, {3, 1}};
    p.limit = Limit{NAN, "x"};
    TEST_ASSERT_EQUAL(shapes.size(), draw(p, SIZE, C).size());
}

static void test_decibels() {
    View v{{at(0, 1, false), at(1, -0.1f), at(2, 0), at(3, 0.001f)}, {}};
    Plot p = plot_of(v, {true, -80, 0});
    p.unit = "dBFS";
    auto shapes = draw(p, SIZE, C);
    auto lines = of(shapes, Kind::Line, C.saved);
    TEST_ASSERT_EQUAL(1, lines.size());
    expect(0, 0, lines[0].points[0]);
    expect(100, 25, lines[0].points[1]);   // -20 dB, whatever the sign
    expect(200, 100, lines[0].points[2]);  // silence: at the bottom
    expect(300, 75, lines[0].points[3]);
    ASSERT_STR(
        "\xE2\x88\x92"
        "80|"
        "\xE2\x88\x92"
        "60|"
        "\xE2\x88\x92"
        "40|"
        "\xE2\x88\x92"
        "20|0 dBFS",
        texts(shapes));

    v.points = {{0, -0.1f, 0.01f, false}, {1, 0.01f, 0.1f, true}};
    auto bands = of(draw(p, SIZE, C), Kind::Polygon, C.saved);
    TEST_ASSERT_EQUAL(1, bands.size());
    expect(0, 25, bands[0].points[0]);  // sound swings through 0: only its peak
    expect(0, 25, bands[0].points[3]);
    expect(100, 50, bands[0].points[2]);
}

static void test_ranges_events_and_limit() {
    View none;
    Plot p = plot_of(none);
    p.ranges = {{1, 2}, {3, INFINITY, Ink::Trial}, {7, 8}};
    p.events = {{0.5, "open"}, {0.6, "open"}, {9, "later"}};
    p.limit = Limit{0.25, "level 0.25"};
    auto shapes = draw(p, SIZE, C);
    auto bars = of(shapes, Kind::Area, C.saved);
    TEST_ASSERT_EQUAL(1, bars.size());
    expect(100, 93, bars[0].points[0]);
    expect(200, 98, bars[0].points[1]);
    bars = of(shapes, Kind::Area, C.trial);  // still going on: to the right edge
    expect(300, 87, bars[0].points[0]);
    expect(400, 92, bars[0].points[1]);
    TEST_ASSERT_EQUAL(2, of(shapes, Kind::Polygon, C.own).size());  // the flags
    ASSERT_STR("open|0.0|0.5|1.0|level 0.25", texts(shapes));       // no room for the first one's text
    auto line = of(shapes, Kind::Line, C.muted);
    expect(0, 75, line[0].points[0]);
    expect(400, 75, line[0].points[1]);
}

static void test_two_runs_are_not_shaded() {
    View none;
    Plot p = plot_of(none);
    p.ranges = {{1, 2}, {3, 4}};
    auto shaded = [&] {
        int n = 0;
        for (auto& s : draw(p, SIZE, C)) n += s.color.a > 0 && s.color.a < 100;
        return n;
    };
    TEST_ASSERT_EQUAL(2, shaded());
    p.ranges[1].ink = Ink::Trial;
    TEST_ASSERT_EQUAL(0, shaded());  // their bars stay
    TEST_ASSERT_EQUAL(1, of(draw(p, SIZE, C), Kind::Area, C.trial).size());
}

static void test_event_beside_the_numbers() {
    View none;
    Plot p = plot_of(none);
    p.unit = "FS";
    p.events = {{0.1, "open"}, {2, "open"}};
    auto shapes = draw(p, SIZE, C);
    ASSERT_STR("open|0.0|0.5|1.0 FS", texts(shapes));  // the first one's text would touch "1.0 FS"
    TEST_ASSERT_EQUAL(2, of(shapes, Kind::Polygon, C.own).size());
}

static void test_number_on_the_limit() {
    View none;
    Plot p = plot_of(none);
    p.limit = Limit{0.52, "limit"};
    ASSERT_STR("0.0|1.0|limit", texts(draw(p, SIZE, C)));
}

static void test_times() {
    const Size strip{400, 20};
    ASSERT_STR("0 s|1 s|2 s|3 s|4 s", texts(draw_times(0, 4, strip, C)));
    ASSERT_STR(
        "\xE2\x88\x92"
        "1 s|0 s|1 s",
        texts(draw_times(-1.2, 1.4, {200, 20}, C)));
    ASSERT_STR("12.3400 s|12.3402 s|12.3404 s|12.3406 s|12.3408 s|12.3410 s",
               texts(draw_times(12.34, 12.341, strip, C)));  // a very short stretch
    ASSERT_STR("0 s|20000 s|40000 s|60000 s|80000 s", texts(draw_times(0, 86400, strip, C)));
    auto shapes = draw_times(0, 4, strip, C);  // all of a text is inside
    TEST_ASSERT_GREATER_THAN(5, shapes[1].points[0].x);
    TEST_ASSERT_LESS_THAN(395, shapes.back().points[0].x);
}

static void test_odd_sizes_and_stretches() {
    View v{{at(0, 0, false), at(1, 1)}, {{1, 2, 5}}};
    Plot p = plot_of(v);
    p.events = {{1, "event"}};
    p.ranges = {{0, 1}};
    p.limit = Limit{0.5, "limit"};
    TEST_ASSERT_EQUAL(0, draw(p, {0, 100}, C).size());
    TEST_ASSERT_EQUAL(0, draw(p, {100, -1}, C).size());
    TEST_ASSERT_EQUAL(0, draw_times(0, 1, {0, 0}, C).size());
    for (float side : {1.f, 7.f, 15.f}) {  // tiny: no texts, but nothing breaks
        auto shapes = draw(p, {side, side}, C);
        ASSERT_STR("", texts(shapes));
        TEST_ASSERT_TRUE(finite(shapes));
    }
    for (auto [from, to] : {std::pair{1.0, 1.0}, {2.0, 1.0}, {NAN, 1.0}, {0.0, INFINITY}, {-1e308, 1e308}}) {
        p.from = from, p.to = to;
        TEST_ASSERT_EQUAL(1, draw(p, SIZE, C).size());  // only the background
        TEST_ASSERT_EQUAL(1, draw_times(from, to, SIZE, C).size());
    }
    p.from = 1e17, p.to = 1e17 + 64;  // lines too close to tell apart as numbers
    TEST_ASSERT_TRUE(finite(draw(p, SIZE, C)));
    p.from = 0, p.to = 4;
    for (Scale s : {Scale{false, 1, 1}, {false, 1, 0}, {false, NAN, 1}, {true, -INFINITY, 0}}) {
        p.scale = s;
        TEST_ASSERT_TRUE(finite(draw(p, SIZE, C)));
    }
}

static void test_scaling() {
    View v{{at(0, 0, false), at(4, 1)}, {}};
    auto once = draw(plot_of(v), SIZE, C), twice = draw(plot_of(v), {800, 200, 2}, C);
    TEST_ASSERT_EQUAL(once.size(), twice.size());
    ASSERT_STR(texts(once), texts(twice));
    for (size_t i = 0; i < once.size(); ++i) TEST_ASSERT_EQUAL_FLOAT(once[i].size * 2, twice[i].size);
}

// Numbers and texts can be read on the background of every theme (WCAG: 4.5 : 1), curves told from it (3 : 1).
using rty::color::contrast;
static void test_colors() {
    for (bool dark : {false, true}) {
        Colors c = colors(dark);
        TEST_ASSERT_TRUE(contrast(c.text, c.back) >= 4.5 && contrast(c.muted, c.back) >= 4.5);
        for (auto ink : {c.saved, c.trial, c.own}) {
            char why[60];
            std::snprintf(why, sizeof why, "%s %s: %.2f", dark ? "dark" : "light", rty::color::format(ink).c_str(),
                          contrast(ink, c.back));
            TEST_ASSERT_TRUE_MESSAGE(contrast(ink, c.back) >= 3, why);
        }
    }
    Colors system{{0, 0, 0}, {255, 255, 255}, {255, 255, 255}, {0, 128, 0}, {0, 255, 255}, {255, 255, 0}, {0, 255, 0}};
    View v{{at(0, 0, false), at(1, 1)}, {{1, 2, 5}}};
    Plot p = plot_of(v);
    p.ranges = {{0, 1}};
    p.limit = Limit{0.5, "limit"};
    for (auto& s : draw(p, SIZE, system)) {  // high contrast: only the colors that were given, some of them faded
        s.color.a = 255;
        TEST_ASSERT_TRUE(s.color == system.back || s.color == system.muted || s.color == system.grid ||
                         s.color == system.saved);
    }
}

// The graphs group's sample in the API reference (docs/pages/groups.dox): from the audio thread's values to shapes.
static void test_store_to_shapes() {
    //! [store to shapes]
    // Once, not on the audio thread: the stores under one memory limit, and a store for one curve.
    rty::graphs::Stores stores([] { return uint64_t(8) << 30; });  // the PC's free memory: 8 GB here
    std::unique_ptr<rty::graphs::Store> level = stores.add();      // null if there's no memory for it

    // On the audio thread, as the sound comes: 20 ms of a 16 kHz sound. plot() never waits, allocates or locks.
    std::vector<float> block(320, 0.5f);
    level->plot(0.0, block.data(), block.size(), 16000);

    // On one thread, about 30 times a second: what came into the store, then the first second as a 400 x 100 picture.
    stores.drain();
    rty::graphs::View view;
    level->read(0, 1, 400, view);
    rty::graphs::Plot plot;
    plot.to = 1;
    plot.curves = {{&view}};
    std::vector<rty::graphs::Shape> shapes = rty::graphs::draw(plot, {400, 100}, rty::graphs::colors(false));
    //! [store to shapes]
    TEST_ASSERT_NOT_NULL(level.get());
    TEST_ASSERT_EQUAL(1, (int)of(shapes, Kind::Line, C.saved).size());
}

RTY_TESTS(RUN_TEST(test_line_through_the_values); RUN_TEST(test_two_runs_differ_without_color);
          RUN_TEST(test_cut_at_the_edges); RUN_TEST(test_no_data); RUN_TEST(test_one_value_is_a_dot);
          RUN_TEST(test_band_between_smallest_and_largest); RUN_TEST(test_gaps); RUN_TEST(test_not_a_number);
          RUN_TEST(test_decibels); RUN_TEST(test_ranges_events_and_limit); RUN_TEST(test_two_runs_are_not_shaded);
          RUN_TEST(test_event_beside_the_numbers); RUN_TEST(test_number_on_the_limit); RUN_TEST(test_times);
          RUN_TEST(test_odd_sizes_and_stretches); RUN_TEST(test_scaling); RUN_TEST(test_colors);
          RUN_TEST(test_store_to_shapes);)
