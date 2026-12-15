// Unit test for the subtitle text rules and the output router.
#include "rty/outputs/on_screen.h"
#include "rty/outputs/router.h"
#include "rty_test.h"

using namespace rty;
using namespace rty::models;

static Result res(uint32_t flags, const std::string& text) {
    Result r;
    r.flags = flags;
    r.text = text;
    return r;
}

static void test_partial_shows_and_replaces() {
    outputs::SubtitleText t(2);
    t.apply(res(RESULT_PARTIAL, "hel"));
    ASSERT_STR("hel", t.text());
    t.apply(res(RESULT_PARTIAL, "hello wor"));
    ASSERT_STR("hello wor", t.text());
    t.apply(res(RESULT_FINAL, "Hello world."));
    ASSERT_STR("Hello world.", t.text());  // final commits
    t.apply(res(RESULT_FINAL, "How are you? Fine."));
    ASSERT_STR("How are you?\nFine.", t.text());  // the newest 2 whole sentences
}
static void test_partial_after_open_sentence() {
    outputs::SubtitleText lines(3);
    lines.apply(res(RESULT_FINAL, "Done. Still"));
    lines.apply(res(RESULT_PARTIAL, "going"));
    ASSERT_STR("Done.\nStill going", lines.text());  // continues the open sentence on its line
    lines.apply(res(RESULT_FINAL, "going."));
    lines.apply(res(RESULT_PARTIAL, "Next"));
    ASSERT_STR("Done.\nStill going.\nNext", lines.text());  // after a full stop, a new line
}
static void test_open_sentence_continued() {
    outputs::SubtitleText open(2);
    open.apply(res(RESULT_FINAL, "And so my fellow"));
    open.apply(res(RESULT_FINAL, "Americans. Ask not"));
    ASSERT_STR("And so my fellow Americans.\nAsk not", open.text());
    open.apply(res(RESULT_FINAL, "what your country can do for you."));
    ASSERT_STR("And so my fellow Americans.\nAsk not what your country can do for you.", open.text());
    open.apply(res(RESULT_FINAL, "Thanks!"));
    ASSERT_STR("Ask not what your country can do for you.\nThanks!", open.text());  // the oldest out, whole
}
static void test_sentence_ends() {
    outputs::SubtitleText one(1);
    std::string long_sentence(300, 'a');
    one.apply(res(RESULT_FINAL, long_sentence + "."));
    ASSERT_STR(long_sentence + ".", one.text());  // a long sentence stays whole
    one.apply(res(RESULT_FINAL, "It costs 3.5 dollars, e.g.x today."));
    ASSERT_STR("It costs 3.5 dollars, e.g.x today.", one.text());  // 3.5 and e.g.x aren't ends
    one.apply(res(RESULT_FINAL, "Wait\xE2\x80\xA6 what?!"));
    ASSERT_STR("what?!", one.text());  // the ellipsis and ?! are
}
static void test_paragraphs_drop_and_clear() {
    outputs::SubtitleText p(3);
    p.apply(res(RESULT_FINAL, "One."));
    p.apply(res(RESULT_FINAL | RESULT_NEW_PARAGRAPH, "Two."));
    ASSERT_STR("One.\nTwo.", p.text());
    TEST_ASSERT_TRUE(p.drop_oldest());
    ASSERT_STR("Two.", p.text());
    TEST_ASSERT_TRUE(p.drop_oldest());
    ASSERT_STR("", p.text());
    TEST_ASSERT_FALSE(p.drop_oldest());
    TEST_ASSERT_FALSE(p.apply(res(RESULT_PARTIAL, "")));  // no change reported
    p.apply(res(RESULT_FINAL, "x."));
    p.apply(res(RESULT_CLEAR, ""));
    ASSERT_STR("", p.text());
    p.apply(res(0, "no flags"));
    ASSERT_STR("no flags", p.text());  // no flags = final
}
// Linger: with no new text, one sentence goes per linger time.
static void test_linger() {
    render::Style style;
    style.sentences = 2;
    style.linger_ms = 3000;
    int64_t now = 0;
    std::string shown;
    outputs::OnScreenOutput screen([&](const std::string& s) { shown = s; }, [](bool) {}, style, [&] { return now; });
    screen.on_result(res(RESULT_FINAL, "First. Second."));
    now = 2999;
    screen.tick();
    ASSERT_STR("First.\nSecond.", shown);
    now = 3000;
    screen.tick();
    ASSERT_STR("Second.", shown);
    now = 4000;
    screen.tick();
    ASSERT_STR("Second.", shown);  // the next one waits its own linger time
    now = 6000;
    screen.tick();
    ASSERT_STR("", shown);
    style.linger_ms = 0;
    screen.on_result(res(RESULT_FINAL, "Stays."));
    now = 100000;
    screen.tick();
    ASSERT_STR("Stays.", shown);  // linger 0: never times out
}

struct FakeOutput : outputs::Output {
    bool can_start = true;
    int starts = 0, stops = 0;
    std::vector<std::string> got;
    bool start() override { return ++starts, can_start; }
    void on_result(const Result& r) override { got.push_back(r.text); }
    void stop() override { ++stops; }
};
static void test_router() {
    logging::set_level(logging::Level::Off);
    outputs::Router router(logging::Logger("Test"));
    FakeOutput a, b;
    b.can_start = false;
    router.add("a", "1", &a);
    router.add("b", "1", &b);
    router.send(res(RESULT_FINAL, "nobody"));
    TEST_ASSERT_TRUE(a.got.empty());  // outputs start off
    TEST_ASSERT_EQUAL(0, a.starts);
    TEST_ASSERT_TRUE(router.set_enabled("a", true));
    ASSERT_STR("running", router.find("a")->status);
    TEST_ASSERT_TRUE(router.set_enabled("a", true));
    TEST_ASSERT_EQUAL(1, a.starts);  // enabled twice, started once
    TEST_ASSERT_FALSE(router.set_enabled("b", true));
    TEST_ASSERT_FALSE(router.find("b")->running);
    ASSERT_STR("couldn't start, see the log", router.find("b")->status);
    TEST_ASSERT_FALSE(router.set_enabled("c", true));  // unknown output
    router.send(res(RESULT_FINAL, "x"));
    TEST_ASSERT_EQUAL(1, a.got.size());  // only running outputs get results
    TEST_ASSERT_TRUE(b.got.empty());
    router.stop_all();
    TEST_ASSERT_EQUAL(1, a.stops);
    TEST_ASSERT_EQUAL(0, b.stops);
    ASSERT_STR("off", router.find("a")->status);
}
static std::vector<std::string> warnings;
// The test's log level lets only warnings through.
static void keep_warnings(const std::string& line) { warnings.push_back(line); }
static void test_warns_only_on_failure() {
    logging::set_level(logging::Level::Warn);
    logging::set_sink(keep_warnings);
    outputs::Router router(logging::Logger("Test"));  // no on_switch, as at the app's start
    FakeOutput a, b;
    b.can_start = false;
    router.add("a", "1", &a);
    router.add("b", "1", &b);
    TEST_ASSERT_TRUE(router.set_enabled("a", true));
    TEST_ASSERT_EQUAL(0, warnings.size());
    TEST_ASSERT_FALSE(router.set_enabled("b", true));
    TEST_ASSERT_EQUAL(1, warnings.size());
    logging::set_sink(nullptr);
    logging::set_level(logging::Level::Off);
}
static void test_proxy_and_observe() {
    logging::set_level(logging::Level::Off);
    outputs::Router router(logging::Logger("Test"));
    FakeOutput a;
    router.add("a", "1", &a);
    router.set_enabled("a", true);
    std::vector<std::string> seen, taken;
    router.observe = [&](const Result& r) { seen.push_back(r.text); };
    router.send(res(RESULT_FINAL, "straight"));  // no proxy: delivered at once
    router.proxy = [&](const Result& r) { return taken.push_back(r.text), true; };
    router.send(res(RESULT_FINAL, "held"));
    TEST_ASSERT_EQUAL(1, a.got.size());                  // the proxy has it: nobody else yet
    router.deliver(res(RESULT_FINAL, "changed"));        // what the proxy hands back
    router.proxy = [](const Result&) { return false; };  // a proxy that passes
    router.send(res(RESULT_FINAL, "passed"));
    ASSERT_STR("straight changed passed", a.got[0] + " " + a.got[1] + " " + a.got[2]);
    ASSERT_STR("straight changed passed", seen[0] + " " + seen[1] + " " + seen[2]);
    ASSERT_STR("held", taken[0]);
}

RTY_TESTS(RUN_TEST(test_partial_shows_and_replaces); RUN_TEST(test_partial_after_open_sentence);
          RUN_TEST(test_open_sentence_continued); RUN_TEST(test_sentence_ends);
          RUN_TEST(test_paragraphs_drop_and_clear); RUN_TEST(test_linger); RUN_TEST(test_router);
          RUN_TEST(test_warns_only_on_failure); RUN_TEST(test_proxy_and_observe);)
