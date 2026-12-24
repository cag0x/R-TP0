// The message pill's rules (rty/app/pill.h): kinds, times, and which message may replace which.
#include "rty/app/pill.h"
#include "rty_test.h"

using rty::app::Pill;
using rty::app::PillKind;

// The text showing at now, or "" when hidden.
static std::string at(const Pill& p, int64_t now) {
    auto m = p.current(now);
    return m ? m->text : "";
}

static void test_times_by_kind() {
    Pill p;
    p.show({PillKind::Info, "hint"}, 0);
    ASSERT_STR("hint", at(p, Pill::INFO_MS - 1));
    ASSERT_STR("", at(p, Pill::INFO_MS));
    p.show({PillKind::Info, "ready"}, 10000, Pill::SHORT_MS);
    TEST_ASSERT_EQUAL(Pill::SHORT_MS, p.next_change(10000));
    ASSERT_STR("", at(p, 10000 + Pill::SHORT_MS));
    TEST_ASSERT_EQUAL(-1, p.next_change(10000 + Pill::SHORT_MS));
    p.show({PillKind::Warning, "broke"}, 30000);
    ASSERT_STR("broke", at(p, 30000 + Pill::WARNING_MS - 1));
    ASSERT_STR("", at(p, 30000 + Pill::WARNING_MS));
}

// A download starts or ends: a message about the one before goes, any other stays.
static void test_download_news_ends() {
    Pill p;
    p.show({PillKind::Info, "Download cancelled", -1, true}, 0, Pill::SHORT_MS);
    p.end_download_news();
    ASSERT_STR("", at(p, 0));
    p.show({PillKind::Warning, "Microphone gone"}, 0);
    p.end_download_news();
    ASSERT_STR("Microphone gone", at(p, 0));
}

// A short message over a download's progress doesn't end it; ending it hides the pill.
static void test_progress_comes_back() {
    Pill p;
    p.show({PillKind::Progress, "Downloading · 10%", 0.1f}, 0);
    TEST_ASSERT_EQUAL(-1, p.next_change(0));  // stays
    p.show({PillKind::Info, "The speech model is already downloading"}, 1000, Pill::SHORT_MS);
    ASSERT_STR("The speech model is already downloading", at(p, 1000));
    p.show({PillKind::Progress, "Downloading · 20%", 0.2f}, 2000);  // its updates don't push the info away
    ASSERT_STR("The speech model is already downloading", at(p, 2000));
    ASSERT_STR("Downloading · 20%", at(p, 1000 + Pill::SHORT_MS));
    TEST_ASSERT_EQUAL_FLOAT(0.2f, p.current(1000 + Pill::SHORT_MS)->progress);
    p.end_progress();
    ASSERT_STR("", at(p, 1000 + Pill::SHORT_MS));
}

// Info doesn't replace a warning in its first WARNING_HOLD_MS; after that it does; a warning replaces anything.
static void test_warning_holds_against_info() {
    Pill p;
    p.show({PillKind::Warning, "Couldn't download"}, 0);
    TEST_ASSERT_FALSE(p.show({PillKind::Info, "Speech model ready"}, Pill::WARNING_HOLD_MS - 1));
    ASSERT_STR("Couldn't download", at(p, Pill::WARNING_HOLD_MS - 1));
    p.show({PillKind::Warning, "Shortcut taken"}, 200);
    TEST_ASSERT_TRUE(p.show({PillKind::Info, "hint"}, 200 + Pill::WARNING_HOLD_MS));
    ASSERT_STR("hint", at(p, 200 + Pill::WARNING_HOLD_MS));
}

RTY_TESTS(RUN_TEST(test_download_news_ends); RUN_TEST(test_times_by_kind); RUN_TEST(test_progress_comes_back);
          RUN_TEST(test_warning_holds_against_info);)
