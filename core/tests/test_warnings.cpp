// Unit test for the app's warnings (issue #79): the newest shows, fixed or closed ones step aside for older ones.
#include "rty/app/warnings.h"
#include "rty_test.h"

using namespace rty::app;

static std::string current() { return current_warning() ? current_warning()->id : "none"; }

static void test_newest_shows_and_older_ones_come_back() {
    int calls = 0;
    on_warnings([&calls] { ++calls; });
    ASSERT_STR("none", current());
    set_warning({"listen", L"Couldn't start listening", L"Plug it in.", L"Try again"});
    set_warning({"download", L"Couldn't download", L"Try again later.", L"Try again"});
    ASSERT_STR("download", current());
    clear_warning("download");  // fixed: the older one is back
    ASSERT_STR("listen", current());
    clear_warning("download");  // already gone: no change to tell
    TEST_ASSERT_EQUAL(3, calls);
    clear_warning("listen");
    ASSERT_STR("none", current());
}

static void test_closed_stays_hidden_until_it_happens_again() {
    set_warning({"shortcut:listen", L"Ctrl+Alt+L is taken", L"", L"Change shortcut"});
    set_warning({"model", L"The speech model didn't load", L"", L"Try again"});
    dismiss_warning("model");
    ASSERT_STR("shortcut:listen", current());
    dismiss_warning("shortcut:listen");
    ASSERT_STR("none", current());
    set_warning({"model", L"The speech model didn't load", L"", L"Try again"});  // again: shown again
    ASSERT_STR("model", current());
    clear_warning("model");
    ASSERT_STR("none", current());                        // the closed one stays closed
    ASSERT_STR("shortcut:listen", newest_warning()->id);  // the tray's badge stays until it's fixed
    clear_warning("shortcut:listen");
    TEST_ASSERT_NULL(newest_warning());
}

static void test_red_when_it_cant_listen() {  // as the tray's badge: red for can't listen, yellow for the rest
    TEST_ASSERT_TRUE(is_error("listen"));
    TEST_ASSERT_TRUE(is_error("model"));
    TEST_ASSERT_FALSE(is_error("download"));
    TEST_ASSERT_FALSE(is_error("shortcut:listen"));
}

static void test_details_never_name_the_account() {  // Ben: the account's name is often the person's
    _wputenv_s(L"LOCALAPPDATA", L"C:\\Users\\Ann\\AppData\\Local");
    _wputenv_s(L"USERPROFILE", L"C:\\Users\\Ann\\");
    TEST_ASSERT_TRUE(without_profile(L"Couldn't load c:\\users\\ann\\appdata\\local\\R-TP0\\x.bin.") ==
                     L"Couldn't load %LOCALAPPDATA%\\R-TP0\\x.bin.");
    TEST_ASSERT_TRUE(without_profile(L"C:\\Users\\Ann\\Music and C:\\Users\\Ann2\\x") ==
                     L"%USERPROFILE%\\Music and C:\\Users\\Ann2\\x");
    TEST_ASSERT_TRUE(without_profile(L"c:/users/ann/AppData/Local/R-TP0/x.bin") == L"%LOCALAPPDATA%/R-TP0/x.bin");
    set_warning({"model", L"The speech model didn't start", L"", L"", L"C:\\Users\\Ann\\models\\x.bin"});
    TEST_ASSERT_TRUE(current_warning()->details == L"%USERPROFILE%\\models\\x.bin");
    clear_warning("model");
}

RTY_TESTS(RUN_TEST(test_newest_shows_and_older_ones_come_back);
          RUN_TEST(test_closed_stays_hidden_until_it_happens_again); RUN_TEST(test_red_when_it_cant_listen);
          RUN_TEST(test_details_never_name_the_account);)
