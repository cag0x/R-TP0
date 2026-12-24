// Unit test for the command dispatcher (#281): the rules every command shares, without a window or the app.
#include "rty/app/commands.h"
#include "rty_test.h"

using namespace rty::app::commands;

// A dispatcher with an echo that needs the plugins and a strict one that knows one argument.
static Dispatcher made() {
    Dispatcher d;
    TEST_ASSERT_TRUE(d.add(
        {"echo", "echo <text>", "says it back", Stage::Plugins, [](const std::string& arg) { return "ok " + arg; }}));
    TEST_ASSERT_TRUE(d.add({"strict", "strict on|off", "takes on or off", Stage::Window,
                            [](const std::string& arg) { return arg == "on" || arg == "off" ? "ok " + arg : USAGE; }}));
    return d;
}

static void test_runs_with_its_argument() {
    Dispatcher d = made();
    d.reached(Stage::Tray);
    ASSERT_STR("ok a b  c", d.dispatch("echo a b  c"));  // the rest of the line, as it is
    ASSERT_STR("ok ", d.dispatch("echo"));
}

static void test_unknown_name() { ASSERT_STR("err unknown command: nope", made().dispatch("nope x")); }

static void test_usage() {
    Dispatcher d = made();
    d.reached(Stage::Window);
    ASSERT_STR("ok on", d.dispatch("strict on"));
    ASSERT_STR("err usage: strict on|off", d.dispatch("strict maybe"));
}

// #222: a command isn't run before the stage it needs; stages only go forward.
static void test_still_starting() {
    Dispatcher d = made();
    ASSERT_STR("err still starting", d.dispatch("strict on"));
    d.reached(Stage::Window);
    ASSERT_STR("ok on", d.dispatch("strict on"));
    ASSERT_STR("err still starting", d.dispatch("echo x"));
    d.reached(Stage::Tray);
    d.reached(Stage::Window);  // ignored
    ASSERT_STR("ok x", d.dispatch("echo x"));
}

static void test_closing() {
    Dispatcher d = made();
    d.reached(Stage::Tray);
    d.closing();
    ASSERT_STR("err app is closing", d.dispatch("echo x"));
    ASSERT_STR("err app is closing", d.dispatch("nope"));
}

static void test_bad_names_refused() {
    Dispatcher d = made();
    auto ok = [](const std::string&) { return std::string("ok"); };
    TEST_ASSERT_FALSE(d.add({"echo", "echo", "", Stage::Window, ok}));  // taken: the first stays
    TEST_ASSERT_FALSE(d.add({"", "", "", Stage::Window, ok}));
    TEST_ASSERT_FALSE(d.add({"two words", "", "", Stage::Window, ok}));
    d.reached(Stage::Tray);
    ASSERT_STR("ok x", d.dispatch("echo x"));
}

static void test_help_sorted() {
    Dispatcher d = made();
    ASSERT_STR("ok echo <text> | strict on|off", d.dispatch("help"));  // before any stage, too
}

// Until every module has moved its commands, the old handler gets the rest (#281, steps 2 to 4).
static void test_fallback_gets_the_rest() {
    Dispatcher d = made();
    d.reached(Stage::Window);
    d.fallback([](const std::string& line) { return "ok old " + line; });
    ASSERT_STR("ok old nope x", d.dispatch("nope x"));
    ASSERT_STR("ok on", d.dispatch("strict on"));
}

RTY_TESTS(RUN_TEST(test_runs_with_its_argument); RUN_TEST(test_unknown_name); RUN_TEST(test_usage);
          RUN_TEST(test_still_starting); RUN_TEST(test_closing); RUN_TEST(test_bad_names_refused);
          RUN_TEST(test_help_sorted); RUN_TEST(test_fallback_gets_the_rest);)
