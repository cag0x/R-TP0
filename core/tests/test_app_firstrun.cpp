// The first run in the real app (issue #81): walked over IPC `firstrun`, closed, and marked done.
#include "app_test.h"

using app_test::send;
using app_test::start_app;
using app_test::tmp;

static void test_walk_and_skip() {
    start_app("firstrun");  // --settings-dir: not shown by itself
    EXPECT("ok visible=0", "firstrun");
    EXPECT("err the first run isn't shown", "firstrun next");
    EXPECT("ok visible=1 step=1/6 title=Subtitles for everything you hear | buttons=Skip setup,Get started",
           "firstrun show");
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-1.png"));
    EXPECT("ok visible=1 step=3/6 title=Where do the voices come from? | buttons=Skip setup,Back,Next | ",
           "firstrun next");
    EXPECT_HAS("| picked=1 | meters=", "firstrun");  // Sound on this PC; the outputs are metered
    EXPECT_HAS("| Sound on this PC: radio drawn", "firstrun");
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-3.png"));
    EXPECT("err no card 99 on this step", "firstrun pick 99");
    EXPECT_HAS("| picked=1", "firstrun pick 1");
    EXPECT("ok source=Default output (what you hear)", "plugin-setting input source");
    EXPECT("ok visible=1 step=6/6 title=Try it | buttons=Back,Finish | ", "firstrun next");
    EXPECT_HAS("Ready: accent", "firstrun");
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-6.png"));
    EXPECT_HAS("Good to know › Start and stop anywhere, also in games: drawn", "firstrun");
    EXPECT_HAS("Good to know › Find R-TP0 again: drawn", "firstrun");
    EXPECT("err no Skip setup on the last step", "firstrun skip");
    EXPECT("ok visible=1 step=3/6", "firstrun back");
    EXPECT("ok visible=1 step=1/6", "firstrun back");
    EXPECT("ok visible=1 step=1/6", "firstrun back");  // nothing before Welcome
    EXPECT("ok visible=0", "firstrun skip");
    EXPECT("ok", "debug-log-has First run skipped");
    TEST_ASSERT_TRUE(app_test::read_file(app_test::g_settings + L"\\settings.ini").find("first_run=done") !=
                     std::string::npos);
    EXPECT("ok visible=1 step=1/6", "firstrun show");  // again, as from About and help
    EXPECT("ok visible=1 step=3/6", "firstrun next");
    EXPECT("ok visible=1 step=6/6", "firstrun next");
    EXPECT("ok visible=0", "firstrun next");  // Finish
    EXPECT("ok", "debug-log-has First run finished");
    EXPECT("err usage: firstrun", "firstrun sideways");
}

static void test_first_start_shows_it() {
    start_app("firstrun-start", false, L"test-plugins", L"--debug --first-run");
    EXPECT("ok visible=1 step=1/6", "firstrun");
}

// The Languages step, with the shipped Whisper engine: its drop-downs set the engine's settings; Try it names all
// three choices: the source, the languages as the engine's page names them, the model.
static void test_summary_names_the_languages() {
    start_app("firstrun-summary", false, L"plugins");  // the shipped Whisper engine
    EXPECT("ok visible=1 step=1/6", "firstrun show");
    EXPECT("ok visible=1 step=3/6", "firstrun next");
    EXPECT("ok visible=1 step=4/6 title=Which languages? | buttons=Skip setup,Back,Next | ", "firstrun next");
    EXPECT_HAS("| People speak: dropdown | Show subtitles in: dropdown", "firstrun");
    EXPECT("ok", "screenshot firstrun " + tmp("firstrun-4.png"));
    EXPECT_HAS(" | summary=Sound on this PC · Find out by itself → English", "firstrun next");
    EXPECT("ok visible=1 step=4/6", "firstrun back");
    EXPECT("ok visible=1 step=4/6", "firstrun choose language ja");
    EXPECT("ok visible=1 step=4/6", "firstrun choose translate false");
    EXPECT("err no klingon for language", "firstrun choose language klingon");
    EXPECT("ok language=ja", "plugin-setting whisper-engine language");  // set as the engine's page sets it
    EXPECT_HAS(" | summary=Sound on this PC · 日本語 · Japanese ·", "firstrun next");
}

RTY_APP_TESTS(RUN_TEST(test_walk_and_skip); RUN_TEST(test_first_start_shows_it);
              RUN_TEST(test_summary_names_the_languages);)
