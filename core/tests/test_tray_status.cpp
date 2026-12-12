// Unit test for the tray icon's state (greta's #54 "Status on the tray icon"): one badge, error > warning > update.
#include "rty/app/tray_status.h"
#include "rty_test.h"

using namespace rty::app;

static std::string text(const std::wstring& w) { return std::string(w.begin(), w.end()); }  // ASCII and "…" only

static void test_plain() {
    TrayStatus s = tray_status(false, nullptr, L"");
    TEST_ASSERT_TRUE(s.badge == Badge::None);
    ASSERT_STR("R-TP0: off", text(s.tip));
    ASSERT_STR("R-TP0: listening", text(tray_status(true, nullptr, L"").tip));
    TEST_ASSERT_TRUE(s.problem.empty() && s.update.empty());
}

// A warning outranks an update, an error a warning; both menu lines show.
static void test_one_badge() {
    TrayStatus s = tray_status(true, nullptr, L"0.2.0");
    TEST_ASSERT_TRUE(s.badge == Badge::Update);
    ASSERT_STR("R-TP0: version 0.2.0 is out", text(s.tip));
    TEST_ASSERT_TRUE(s.update == L"Update to 0.2.0…");
    Warning taken{"shortcut:listen", L"Ctrl+Alt+L is taken by another app", L"", L""};
    s = tray_status(true, &taken, L"0.2.0");
    TEST_ASSERT_TRUE(s.badge == Badge::Warning);
    ASSERT_STR("R-TP0: Ctrl+Alt+L is taken by another app", text(s.tip));
    TEST_ASSERT_TRUE(s.problem == L"Ctrl+Alt+L is taken by another app…" && !s.update.empty());
    Warning cant{"listen", L"Couldn't start listening", L"", L""};
    TEST_ASSERT_TRUE(tray_status(false, &cant, L"").badge == Badge::Error);
    Warning model{"model", L"The speech model didn't load", L"", L""};
    TEST_ASSERT_TRUE(tray_status(false, &model, L"").badge == Badge::Error);
}

// The tooltip fits NOTIFYICONDATA's 128 characters.
static void test_long_tip() {
    Warning w{"download", std::wstring(200, L'x'), L"", L""};
    TEST_ASSERT_EQUAL(127, (int)tray_status(true, &w, L"").tip.size());
}

static void test_update_setter() {
    TEST_ASSERT_TRUE(update_available().empty());
    set_update_available(L"0.2.0");
    TEST_ASSERT_TRUE(update_available() == L"0.2.0");
    set_update_available(L"");
}

RTY_TESTS(RUN_TEST(test_plain); RUN_TEST(test_one_badge); RUN_TEST(test_long_tip); RUN_TEST(test_update_setter);)
