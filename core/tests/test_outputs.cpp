// Unit test for the subtitle text rules and the output router.
#include <algorithm>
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
// Long talk's provisional text takes no more sentences than settled text does, so the subtitle doesn't grow and shrink.
static void test_long_partial_keeps_the_newest() {
    outputs::SubtitleText t(2);
    t.apply(res(RESULT_FINAL, "One. Two"));
    t.apply(res(RESULT_PARTIAL, "more. Three. Fo"));
    ASSERT_STR("Three.\nFo", t.text());
    t.apply(res(RESULT_PARTIAL, "more."));  // the model changed its mind: what was hidden is back
    ASSERT_STR("One.\nTwo more.", t.text());
    t.apply(res(RESULT_FINAL, "more. Three. Four."));
    ASSERT_STR("Three.\nFour.", t.text());
}
// How unsure provisional words are: in the flags' reserved bits.
static void test_unsure() {
    Result r = res(RESULT_PARTIAL | 1u << 12 | 1u << 20, "x");
    TEST_ASSERT_EQUAL(0, unsure(r));
    for (int v : {1, 200, 255, 0}) {
        set_unsure(r, v);
        TEST_ASSERT_EQUAL(v, unsure(r));
        TEST_ASSERT_EQUAL_HEX32(RESULT_PARTIAL | 1u << 12 | 1u << 20, r.flags & ~(uint32_t)RESULT_UNSURE);
    }
    set_unsure(r, 999);
    TEST_ASSERT_EQUAL(255, unsure(r));
    outputs::SubtitleText t(2);
    t.apply(r);
    ASSERT_STR("x", t.text());  // the other bits change nothing
}
// Which part is settled: the rest is drawn paler, up to the moment it's final, also when no word changes then.
static void test_settled_part() {
    outputs::SubtitleText t(2);
    auto sure = [&] {
        size_t n = 99;
        std::string all = t.text(&n);
        return all.substr(0, n);
    };
    ASSERT_STR("", sure());
    t.apply(res(RESULT_PARTIAL, "One."));
    ASSERT_STR("", sure());
    TEST_ASSERT_TRUE(t.apply(res(RESULT_FINAL, "One.")));  // the same words, now settled: a change to show
    ASSERT_STR("One.", sure());
    TEST_ASSERT_FALSE(t.apply(res(RESULT_FINAL, "")));
    t.apply(res(RESULT_FINAL, "Two"));
    t.apply(res(RESULT_PARTIAL, "more. Thr"));
    ASSERT_STR("Two more.\nThr", t.text());
    ASSERT_STR("Two", sure());
    t.apply(res(RESULT_PARTIAL, "more. Three. Four"));
    ASSERT_STR("", sure());  // only provisional sentences are left on screen
}
// Provisional words get paler the less sure their clip is (issue #296), along the curve of #278; unknown counts as
// sure.
static void test_fades_with_certainty() {
    render::Style style;
    double fade = -1;
    outputs::OnScreenOutput screen([&](const std::string&, size_t, double f) { fade = f; }, [](bool) {}, style,
                                   [] { return (int64_t)0; });
    auto partial = [&](float confidence) {
        Result r = res(RESULT_PARTIAL, "maybe this");
        r.confidence = confidence;
        screen.on_result(r);
        return fade;
    };
    TEST_ASSERT_EQUAL_DOUBLE(0, partial(-1));
    TEST_ASSERT_DOUBLE_WITHIN(1e-6, 0, partial(1));
    TEST_ASSERT_DOUBLE_WITHIN(1e-6, 1, partial(0));
    TEST_ASSERT_DOUBLE_WITHIN(1e-6, (outputs::unsure_stretch(0.7, 0.5, 8) - 1) / 2, partial(0.7f));
}

// While someone talks the next update is about a second away: however short the time, the line doesn't blink.
static void test_stays_while_someone_talks() {
    render::Style style;
    style.linger_ms = 500;
    int64_t now = 0;
    std::string shown;
    outputs::OnScreenOutput screen([&](const std::string& s, size_t, double) { shown = s; }, [](bool) {}, style,
                                   [&] { return now; });
    screen.on_result(res(RESULT_FINAL, "One."));
    screen.on_result(res(RESULT_PARTIAL, "Two"));
    now = 1500;
    screen.tick();
    ASSERT_STR("One.\nTwo", shown);
    screen.on_result(res(RESULT_FINAL, "Two."));
    now = 2000;
    screen.tick();
    ASSERT_STR("Two.", shown);  // settled: its own time again
}
// Late text, said before listening stopped (#175), is for the records: nothing new shows after Stop.
static void test_late_text_isnt_shown() {
    std::string shown = "none";
    outputs::OnScreenOutput screen([&](const std::string& s, size_t, double) { shown = s; }, [](bool) {},
                                   render::Style(), [] { return (int64_t)0; });
    screen.on_result(res(RESULT_FINAL | RESULT_LATE, "Said before Stop."));
    ASSERT_STR("none", shown);
    screen.on_result(res(RESULT_FINAL, "Said after Start."));
    ASSERT_STR("Said after Start.", shown);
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
    outputs::OnScreenOutput screen([&](const std::string& s, size_t, double) { shown = s; }, [](bool) {}, style,
                                   [&] { return now; });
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

// Issue #278: the curve from certainty to extra time, and how words are counted.
static void test_extra_time_and_words() {
    TEST_ASSERT_EQUAL_DOUBLE(1, outputs::unsure_stretch(1, 0.5, 8));
    TEST_ASSERT_EQUAL_DOUBLE(3, outputs::unsure_stretch(0, 0.5, 8));
    TEST_ASSERT_DOUBLE_WITHIN(1e-9, 2, outputs::unsure_stretch(0.5, 0.5, 8));
    TEST_ASSERT_DOUBLE_WITHIN(0.01, 1.21, outputs::unsure_stretch(0.75, 0.5, 8));  // the table on #278
    TEST_ASSERT_DOUBLE_WITHIN(1e-9, 1.5, outputs::unsure_stretch(0.75, 0.5, 0));   // a straight line
    TEST_ASSERT_EQUAL_DOUBLE(3, outputs::unsure_stretch(-2, 0.5, 8));              // brought within
    TEST_ASSERT_EQUAL_DOUBLE(3, outputs::count_words("Hello there,  world."));
    TEST_ASSERT_EQUAL_DOUBLE(
        2, outputs::count_words("\xD0\xBA\xD0\xBD\xD0\xB8\xD0\xB3\xD0\xB0 \xD0\xBD\xD0\xB0"));  // книга на
    TEST_ASSERT_EQUAL_DOUBLE(
        2, outputs::count_words("\xE3\x81\x93\xE3\x82\x8C\xE3\x81\xAF\xE6\x9C\xAC\xE3\x80\x82"));  // これは本。
    TEST_ASSERT_EQUAL_DOUBLE(0, outputs::count_words(" "));
}

static Result sure_as(const std::string& text, float confidence, uint32_t flags = RESULT_FINAL) {
    Result r = res(flags, text);
    r.confidence = confidence;
    return r;
}
// Issue #278: by reading speed each sentence stays for its words, longer if unsure; one after the other, and not while
// it is still being said.
static void test_stays_by_reading_speed() {
    render::Style style;
    style.sentences = render::SENTENCES_FIT;
    style.linger_ms = -300;  // fast: 200 ms a word
    int64_t now = 0;
    std::string shown;
    outputs::OnScreenOutput screen([&](const std::string& s, size_t, double) { shown = s; }, [](bool) {}, style,
                                   [&] { return now; });
    auto gone_at = [&](int64_t ms, const std::string& before, const std::string& after) {
        now = ms - 1;
        screen.tick();
        ASSERT_STR(before, shown);
        now = ms;
        screen.tick();
        ASSERT_STR(after, shown);
    };
    const std::string ten = "One two three four five six seven eight nine ten.";
    screen.tick();
    screen.on_result(sure_as(ten, 1));
    for (now = 0; now < 1900; now += 700) screen.tick();  // ticks come unevenly: the time runs steadily
    gone_at(2000, ten, "");
    screen.on_result(sure_as(ten, 0));  // not sure at all: 3 times as long
    gone_at(2000 + 6000, ten, "");
    screen.on_result(sure_as("Yes.", 1));
    gone_at(8000 + outputs::READING_SHORTEST_MS, "Yes.", "");
    screen.on_result(sure_as(ten + " " + ten, 1));  // two sentences: the second waits for the first
    gone_at(9500 + 2000, ten + "\n" + ten, ten);
    gone_at(11500 + 2000, ten, "");
    screen.on_result(sure_as("Being said one two three four five six seven eight nine", 1));  // no end yet
    screen.on_result(sure_as("still", 1, RESULT_PARTIAL));
    now = 60000;
    screen.tick();
    ASSERT_STR("Being said one two three four five six seven eight nine still", shown);  // doesn't run down
    screen.on_result(sure_as("ten.", 1));                                                // the end: 12 words now
    gone_at(60000 + 2400, "Being said one two three four five six seven eight nine ten.", "");
    screen.on_result(sure_as("No end and nobody talks", 1));  // an open sentence runs down once nobody talks
    gone_at(62400 + outputs::READING_SHORTEST_MS, "No end and nobody talks", "");
    screen.on_result(sure_as(ten, 1));
    screen.on_result(sure_as("someone talks", 1, RESULT_PARTIAL));  // an ended sentence goes while someone talks
    gone_at(63900 + 2000, ten + "\nsomeone talks", "someone talks");
    outputs::SubtitleText t(0);
    for (int i = 0; i < 8; ++i) t.apply(sure_as(ten + " " + ten, 1));
    const std::string all = t.text();
    TEST_ASSERT_EQUAL(16, std::count(all.begin(), all.end(), '\n') + 1);  // 0: no limit
    std::string long_one;
    for (int i = 0; i < 150; ++i) long_one += "word ";
    outputs::SubtitleText one(0);
    one.apply(sure_as(long_one + "end.", 1));
    TEST_ASSERT_EQUAL(outputs::READING_LONGEST_MS, one.oldest_reading_ms(300, 0.5, 8));  // 151 words: at most 20 s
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
          RUN_TEST(test_open_sentence_continued); RUN_TEST(test_long_partial_keeps_the_newest); RUN_TEST(test_unsure);
          RUN_TEST(test_settled_part); RUN_TEST(test_stays_while_someone_talks); RUN_TEST(test_late_text_isnt_shown);
          RUN_TEST(test_sentence_ends); RUN_TEST(test_paragraphs_drop_and_clear); RUN_TEST(test_linger);
          RUN_TEST(test_extra_time_and_words); RUN_TEST(test_stays_by_reading_speed);
          RUN_TEST(test_fades_with_certainty); RUN_TEST(test_router); RUN_TEST(test_warns_only_on_failure);
          RUN_TEST(test_proxy_and_observe);)
