// Unit test for the plugin loader's checks that need no DLL: which plugin names can be used (#246).
#include "rty/plugins/loader.h"
#include "rty_test.h"

using rty::plugins::valid_name;

static void test_names_of_our_plugins_pass() {
    std::string why;
    for (const char* name : {"whisper-engine", "vrchat-osc", "transcriber", "echo-engine", "bad-abi", "a", "x2"})
        TEST_ASSERT_TRUE_MESSAGE(valid_name(name, why), why.c_str());
}

// Into a folder name, an IPC command or a page lookup, these would reach something else.
static void test_unusable_names_refused() {
    for (const char* name : {"", "..", "Whisper", "foo bar", "a/b", "a\\b", "2fast", "-x", "a.b",
                             "a2345678901234567890123456789012345678901"}) {
        std::string why;
        TEST_ASSERT_FALSE_MESSAGE(valid_name(name, why), name);
        TEST_ASSERT_TRUE_MESSAGE(why.rfind("its name", 0) == 0 || why == "it has no name", why.c_str());
    }
    std::string why;
    TEST_ASSERT_FALSE(valid_name(nullptr, why));
    ASSERT_STR("it has no name", why);
}

static void test_app_page_names_refused() {
    for (const char* name : {"input", "listening", "shortcuts"}) {
        std::string why;
        TEST_ASSERT_FALSE_MESSAGE(valid_name(name, why), name);
        ASSERT_STR(std::string("its name ") + name + " is one of the app's own settings pages", why);
    }
}

RTY_TESTS(RUN_TEST(test_names_of_our_plugins_pass); RUN_TEST(test_unusable_names_refused);
          RUN_TEST(test_app_page_names_refused);)
