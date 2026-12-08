// Unit test for shortcut names.
#include "core/hotkey.h"
#include "rty_test.h"

using namespace rty::hotkey;
static std::string round(const char* text) {
    Combo c;
    std::string why;
    return parse(text, c, why) ? format(c) : "err " + why;
}

static void test_ctrl_alt_u() {
    Combo c;
    std::string why;
    TEST_ASSERT_TRUE(parse("Ctrl+Alt+U", c, why));
    TEST_ASSERT_EQUAL(MOD_CONTROL | MOD_ALT, c.mods);
    TEST_ASSERT_EQUAL('U', c.vk);
}
static void test_normal_form() { ASSERT_STR("Ctrl+Shift+U", round("shift+ctrl+u")); }
static void test_f_num_named_keys() {
    ASSERT_STR("Alt+F12", round("Alt+F12"));
    ASSERT_STR("Ctrl+Num5", round("Ctrl+Num5"));
    ASSERT_STR("Win+PageDown", round("Win+PageDown"));
}
static void test_f_key_alone() { ASSERT_STR("F9", round("F9")); }
static void test_empty_is_none() {
    Combo c;
    std::string why;
    TEST_ASSERT_TRUE(parse("", c, why));
    TEST_ASSERT_EQUAL(0, c.vk);
    ASSERT_STR("", format(c));
}
static void test_needs_a_modifier() {
    ASSERT_STR("err needs Ctrl, Alt or Win", round("U"));
    ASSERT_STR("err needs Ctrl, Alt or Win", round("Shift+U"));
}
static void test_unknown_key() { ASSERT_STR("err unknown key \"nope\"", round("Ctrl+Nope")); }
static void test_unknown_modifier() { ASSERT_STR("err \"hyper\" isn't Ctrl, Alt, Shift or Win", round("Hyper+U")); }
static void test_no_key() { ASSERT_STR("err unknown key \"\"", round("Ctrl+")); }
static void test_unnamed_key_formats_empty() { ASSERT_STR("", format(Combo{MOD_CONTROL, VK_OEM_1})); }

RTY_TESTS(
    RUN_TEST(test_ctrl_alt_u);
    RUN_TEST(test_normal_form);
    RUN_TEST(test_f_num_named_keys);
    RUN_TEST(test_f_key_alone);
    RUN_TEST(test_empty_is_none);
    RUN_TEST(test_needs_a_modifier);
    RUN_TEST(test_unknown_key);
    RUN_TEST(test_unknown_modifier);
    RUN_TEST(test_no_key);
    RUN_TEST(test_unnamed_key_formats_empty);
)
