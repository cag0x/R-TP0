// The example plugins (examples/) loaded and run in the real app, so that a change of the plugin interface that breaks
// one fails here. No GPU, model or audio device: the results come over IPC.
#include "app_test.h"

using app_test::send;

static void start_examples(const std::string& name, bool keep = false) {
    app_test::start_app("examples-" + name, keep, L"example-plugins");
}

// The steps of the guide (docs/pages/writing_a_plugin.md, "Try it"), in its order; then off, and a restart.
static void test_hello_world() {
    start_examples("hello-world");
    EXPECT_HAS("hello-world output 1.0", "plugins");
    EXPECT("ok hello-world running", "output hello-world on");
    EXPECT("ok", "debug-log-has Hello, world");  // start() had the default greeting
    EXPECT("ok", "result final Testing one two");
    EXPECT("ok", "debug-log-has Hello: Testing one two");
    EXPECT("ok greeting=Hi", "plugin-setting hello-world greeting Hi");
    EXPECT("ok", "result partial not settled yet");
    EXPECT("ok", "result final Testing three");
    EXPECT("ok", "debug-log-has Hi: Testing three");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("Hi: not settled yet"), "a partial result was logged");
    EXPECT("ok", "output hello-world off");
    EXPECT("ok", "debug-log-has goodbye");
    EXPECT("ok", "result final Nobody hears this");
    TEST_ASSERT_FALSE_MESSAGE(app_test::log_has("Hi: Nobody hears this"), "a result while the output is off");
    app_test::stop_app();
    start_examples("hello-world", true);  // the greeting was saved
    EXPECT("ok hello-world running", "output hello-world on");
    EXPECT("ok", "debug-log-has Hi, world");
}

RTY_APP_TESTS(RUN_TEST(test_hello_world);)
